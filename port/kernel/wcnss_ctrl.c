// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2016, Linaro Ltd.
 * Copyright (c) 2015, Sony Mobile Communications Inc.
 *
 * G40 port tweaks (see port/kernel/apply_kernel_port.sh):
 *  - strip the 4-byte validity bitmap in front of the NV blob, like the
 *    downstream Android driver (wcnss_wlan.c) does: the firmware expects
 *    the blob to start at the 0xcafebabe magic
 *  - mark the last NV fragment with CAN_RECEIVE_CALDATA (bit 15) so the
 *    firmware knows the host is able to receive the cold-boot calibration
 *    data; otherwise it stays in "Apps did not indicate for cal data upload"
 *    and never sends WCNSS_CBC_COMPLETE_IND
 *  - implement WCNSS_CALDATA_UPLD_REQ (0x01000004) and reply with
 *    WCNSS_CALDATA_UPLD_RSP (0x01000005, one status byte) after the last cal
 *    fragment, mirroring extract_cal_data()/wcnss_send_cal_rsp()
 *  - send WCNSS_BUILD_VER_REQ after the version response and log the reply
 */
#include <linux/cleanup.h>
#include <linux/firmware.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/io.h>
#include <linux/bitops.h>
#include <linux/minmax.h>
#include <linux/spinlock.h>
#include <linux/workqueue.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/rpmsg.h>
#include <linux/soc/qcom/wcnss_ctrl.h>

#define WCNSS_REQUEST_TIMEOUT	(5 * HZ)
#define WCNSS_CBC_TIMEOUT	(15 * HZ)

#define WCNSS_ACK_DONE_BOOTING	1
#define WCNSS_ACK_COLD_BOOTING	2

#define NV_FRAGMENT_SIZE	3072
#define NVBIN_FILE		"wlan/prima/WCNSS_qcom_wlan_nv.bin"

/* NV download msg_flags */
#define NV_FLAG_LAST_FRAGMENT		BIT(0)
#define NV_FLAG_MESSAGE_TO_FOLLOW	BIT(1)
#define NV_FLAG_CAN_RECEIVE_CALDATA	BIT(15)

#define WCNSS_RESP_SUCCESS	1
#define WCNSS_RESP_FAIL		0
#define WCNSS_MAX_CAL_SIZE	(64 * 1024)

/* VBATT / VPH levels used by the downstream driver */
#define WCNSS_VBATT_THRESHOLD	3500000
#define WCNSS_VBATT_HIGH	3700000
#define WCNSS_VBATT_LOW		3300000

/*
 * Bring-up knobs (all can be changed at runtime through sysfs, then the
 * WCNSS remoteproc restarted):
 *  send_vbatt: 0 = do not send WCNSS_VBAT_LEVEL_IND after the NV download
 *              1 = report HIGH battery (3700 mV, threshold 3500 mV)
 *              2 = report LOW battery  (3300 mV, threshold 3500 mV)
 *  send_pm_config: 1 = send WCNSS_PM_CONFIG_REQ with pm_cfg[]
 *  early_populate: 1 = create the wcn36xx platform device right after the
 *                   NV download instead of waiting for CBC_COMPLETE_IND
 */
static int send_vbatt = 1;
module_param(send_vbatt, int, 0644);
static int send_pm_config;
module_param(send_pm_config, int, 0644);
static int pm_cfg[8] = { 11, 21, 1200, 1, 1 };
static int pm_cfg_num = 5;
module_param_array(pm_cfg, int, &pm_cfg_num, 0644);
static int early_populate;
module_param(early_populate, int, 0644);

/**
 * struct wcnss_ctrl - driver context
 * @dev:	device handle
 * @channel:	SMD channel handle
 * @ack:	completion for outstanding requests
 * @cbc:	completion for cbc complete indication
 * @ack_status:	status of the outstanding request
 * @probe_work: worker for uploading nv binary
 */
struct wcnss_ctrl {
	struct device *dev;
	struct rpmsg_endpoint *channel;

	struct completion ack;
	struct completion cbc;
	int ack_status;

	struct work_struct probe_work;

	/* cal data upload runs in the SMD irq handler context */
	spinlock_t cal_lock;
	struct work_struct cal_rsp_work;
	u8 cal_status;
	u8 *cal_data;
	size_t cal_size;
	size_t cal_rcvd;
	u16 cal_next_frag;
};

/* message types */
enum {
	WCNSS_VERSION_REQ = 0x01000000,
	WCNSS_VERSION_RESP,
	WCNSS_DOWNLOAD_NV_REQ,
	WCNSS_DOWNLOAD_NV_RESP,
	WCNSS_UPLOAD_CAL_REQ,
	WCNSS_UPLOAD_CAL_RESP,
	WCNSS_DOWNLOAD_CAL_REQ,
	WCNSS_DOWNLOAD_CAL_RESP,
	WCNSS_VBAT_LEVEL_IND,
	WCNSS_BUILD_VERSION_REQ,
	WCNSS_BUILD_VERSION_RESP,
	WCNSS_PM_CONFIG_REQ,
	WCNSS_CBC_COMPLETE_IND,
};

/**
 * struct wcnss_msg_hdr - common packet header for requests and responses
 * @type:	packet message type
 * @len:	total length of the packet, including this header
 */
struct wcnss_msg_hdr {
	u32 type;
	u32 len;
} __packed;

/*
 * struct wcnss_version_resp - version request response
 */
struct wcnss_version_resp {
	struct wcnss_msg_hdr hdr;
	u8 major;
	u8 minor;
	u8 version;
	u8 revision;
} __packed;

/**
 * struct wcnss_download_nv_req - firmware fragment request
 * @hdr:	common packet wcnss_msg_hdr header
 * @seq:	fragment number (frag_number)
 * @last:	msg_flags: bit0 = last fragment, bit15 = can receive caldata
 * @frag_size:	length of this fragment (nvbin_buffer_size)
 * @fragment:	fragment data
 */
struct wcnss_download_nv_req {
	struct wcnss_msg_hdr hdr;
	u16 seq;
	u16 last;
	u32 frag_size;
	u8 fragment[] __counted_by(frag_size);
} __packed;

/**
 * struct wcnss_download_nv_resp - firmware download response
 * @hdr:	common packet wcnss_msg_hdr header
 * @status:	1 = done booting, 2 = cold booting (CBC indication to follow)
 */
struct wcnss_download_nv_resp {
	struct wcnss_msg_hdr hdr;
	u8 status;
} __packed;

/**
 * struct wcnss_cal_data_params - calibrated data upload header
 * @total_size:	total size of the calibrated data across all fragments
 * @frag_number: sequence number of this fragment
 * @msg_flags:	bit0 = last fragment, bit1 = message to follow
 * @frag_size:	size of the fragment payload following this header
 */
struct wcnss_cal_data_params {
	u32 total_size;
	u16 frag_number;
	u16 msg_flags;
	u32 frag_size;
} __packed;

/**
 * struct wcnss_cal_data_resp - calibrated data upload response
 * @hdr:	common packet wcnss_msg_hdr header
 * @status:	WCNSS_RESP_SUCCESS / WCNSS_RESP_FAIL
 */
struct wcnss_cal_data_resp {
	struct wcnss_msg_hdr hdr;
	u8 status;
} __packed;

struct wcnss_vbatt_msg {
	struct wcnss_msg_hdr hdr;
	u32 curr_volt;
	u32 threshold;
} __packed;

static int wcnss_send_vbatt(struct wcnss_ctrl *wcnss, u32 curr_volt,
			    u32 threshold)
{
	struct wcnss_vbatt_msg msg = {
		.hdr = {
			.type = WCNSS_VBAT_LEVEL_IND,
			.len = sizeof(msg),
		},
		.curr_volt = curr_volt,
		.threshold = threshold,
	};
	int ret;

	ret = rpmsg_send(wcnss->channel, &msg, sizeof(msg));
	if (ret < 0)
		dev_err(wcnss->dev, "failed to send vbat indication: %d\n", ret);
	else
		dev_info(wcnss->dev, "sent vbat ind: curr %u threshold %u\n",
			 curr_volt, threshold);
	return ret;
}

static int wcnss_send_pm_config(struct wcnss_ctrl *wcnss)
{
	u8 buf[sizeof(struct wcnss_msg_hdr) + sizeof(pm_cfg)];
	struct wcnss_msg_hdr *hdr = (struct wcnss_msg_hdr *)buf;
	int i, n, ret;

	n = clamp(pm_cfg_num, 0, (int)ARRAY_SIZE(pm_cfg));
	hdr->type = WCNSS_PM_CONFIG_REQ;
	hdr->len = sizeof(*hdr) + n * sizeof(u32);
	for (i = 0; i < n; i++) {
		u32 v = pm_cfg[i];

		memcpy(buf + sizeof(*hdr) + i * sizeof(u32), &v, sizeof(v));
	}

	dev_info(wcnss->dev, "sent pm config, size %u\n", hdr->len);
	ret = rpmsg_send(wcnss->channel, buf, hdr->len);
	if (ret < 0)
		dev_err(wcnss->dev, "failed to send pm config: %d\n", ret);
	return ret;
}

static void wcnss_send_cal_rsp(struct wcnss_ctrl *wcnss, u8 status)
{
	struct wcnss_cal_data_resp resp = {
		.hdr = {
			.type = WCNSS_UPLOAD_CAL_RESP,
			.len = sizeof(resp),
		},
		.status = status,
	};
	int ret;

	ret = rpmsg_send(wcnss->channel, &resp, sizeof(resp));
	if (ret < 0)
		dev_err(wcnss->dev, "failed to send cal data response: %d\n", ret);
}

static void wcnss_cal_rsp_work(struct work_struct *work)
{
	struct wcnss_ctrl *wcnss = container_of(work, struct wcnss_ctrl,
						cal_rsp_work);

	wcnss_send_cal_rsp(wcnss, wcnss->cal_status);
}

/**
 * wcnss_handle_cal_data() - collect calibrated data uploaded by the firmware
 * @wcnss:	driver context
 * @data:	packet payload following the common header
 * @len:	payload length
 */
static void wcnss_handle_cal_data(struct wcnss_ctrl *wcnss, const void *data,
				  int len)
{
	const struct wcnss_cal_data_params *p = data;
	struct wcnss_cal_data_params params;
	const u8 *frag;
	unsigned long flags;
	bool last;
	u8 status = WCNSS_RESP_FAIL;

	if (len < sizeof(params)) {
		dev_err(wcnss->dev, "incomplete cal header length %d\n", len);
		return;
	}

	memcpy(&params, p, sizeof(params));
	frag = data + sizeof(params);

	if (len != sizeof(params) + params.frag_size) {
		dev_err(wcnss->dev,
			"cal fragment size mismatch: len %d frag %u\n",
			len, params.frag_size);
		goto out;
	}

	spin_lock_irqsave(&wcnss->cal_lock, flags);

	if (params.frag_number == 0) {
		kfree(wcnss->cal_data);
		wcnss->cal_data = NULL;
		wcnss->cal_size = 0;
		wcnss->cal_rcvd = 0;
		wcnss->cal_next_frag = 0;

		if (params.total_size <= WCNSS_MAX_CAL_SIZE)
			wcnss->cal_data = kzalloc(params.total_size, GFP_ATOMIC);
		if (wcnss->cal_data)
			wcnss->cal_size = params.total_size;
	}

	if (params.frag_number != wcnss->cal_next_frag ||
	    !wcnss->cal_data ||
	    wcnss->cal_rcvd + params.frag_size > wcnss->cal_size) {
		spin_unlock_irqrestore(&wcnss->cal_lock, flags);
		dev_err(wcnss->dev,
			"unexpected cal fragment %u (expected %u)\n",
			params.frag_number, wcnss->cal_next_frag);
		goto out;
	}

	memcpy(wcnss->cal_data + wcnss->cal_rcvd, frag, params.frag_size);
	wcnss->cal_rcvd += params.frag_size;
	wcnss->cal_next_frag++;
	last = params.msg_flags & NV_FLAG_LAST_FRAGMENT;

	spin_unlock_irqrestore(&wcnss->cal_lock, flags);

	/* Like the downstream driver: only answer after the last fragment */
	if (last || wcnss->cal_rcvd == wcnss->cal_size) {
		dev_info(wcnss->dev,
			 "cal data collection completed (%zu/%zu bytes)\n",
			 wcnss->cal_rcvd, wcnss->cal_size);
		wcnss->cal_status = WCNSS_RESP_SUCCESS;
		schedule_work(&wcnss->cal_rsp_work);
	}
	return;

out:
	wcnss->cal_status = status;
	schedule_work(&wcnss->cal_rsp_work);
}

/**
 * wcnss_ctrl_smd_callback() - handler from SMD responses
 * @rpdev:	remote processor message device pointer
 * @data:	pointer to the incoming data packet
 * @count:	size of the incoming data packet
 * @priv:	unused
 * @addr:	unused
 *
 * Handles any incoming packets from the remote WCNSS_CTRL service.
 */
static int wcnss_ctrl_smd_callback(struct rpmsg_device *rpdev,
				   void *data,
				   int count,
				   void *priv,
				   u32 addr)
{
	struct wcnss_ctrl *wcnss = dev_get_drvdata(&rpdev->dev);
	const struct wcnss_download_nv_resp *nvresp;
	const struct wcnss_version_resp *version;
	const struct wcnss_msg_hdr *hdr = data;

	if (count < sizeof(*hdr))
		return 0;

	switch (hdr->type) {
	case WCNSS_VERSION_RESP:
		if (count != sizeof(*version)) {
			dev_err(wcnss->dev,
				"invalid size of version response\n");
			break;
		}

		version = data;
		dev_info(wcnss->dev, "WCNSS Version %d.%d %d.%d\n",
			 version->major, version->minor,
			 version->version, version->revision);

		complete(&wcnss->ack);
		break;
	case WCNSS_DOWNLOAD_NV_RESP:
		if (count != sizeof(*nvresp)) {
			dev_err(wcnss->dev,
				"invalid size of download response\n");
			break;
		}

		nvresp = data;
		dev_info(wcnss->dev, "NV download resp status %u\n",
			 nvresp->status);
		wcnss->ack_status = nvresp->status;
		complete(&wcnss->ack);
		break;
	case WCNSS_UPLOAD_CAL_REQ: {
		const struct wcnss_cal_data_params *params;
		struct wcnss_cal_data_params tmp;

		if (count < sizeof(*hdr) + sizeof(tmp)) {
			dev_err(wcnss->dev, "invalid size of cal request\n");
			break;
		}
		params = data + sizeof(*hdr);
		memcpy(&tmp, params, sizeof(tmp));
		dev_dbg(wcnss->dev,
			"cal upload req: total %u frag %u flags 0x%x size %u\n",
			tmp.total_size, tmp.frag_number, tmp.msg_flags,
			tmp.frag_size);
		wcnss_handle_cal_data(wcnss, data + sizeof(*hdr),
				      count - sizeof(*hdr));
		break;
	}
	case WCNSS_BUILD_VERSION_RESP: {
		const char *build = data + sizeof(*hdr);
		int len = count - sizeof(*hdr);

		if (len > 0)
			dev_info(wcnss->dev, "build version %.*s\n", len, build);
		break;
	}
	case WCNSS_CBC_COMPLETE_IND:
		dev_info(wcnss->dev, "cold boot complete\n");
		complete(&wcnss->cbc);
		break;
	default:
		dev_info(wcnss->dev, "unknown message type %d\n", hdr->type);
		break;
	}

	return 0;
}

/**
 * wcnss_request_version() - send a version request to WCNSS
 * @wcnss:	wcnss ctrl driver context
 */
static int wcnss_request_version(struct wcnss_ctrl *wcnss)
{
	struct wcnss_msg_hdr msg;
	int ret;

	msg.type = WCNSS_VERSION_REQ;
	msg.len = sizeof(msg);
	ret = rpmsg_send(wcnss->channel, &msg, sizeof(msg));
	if (ret < 0)
		return ret;

	ret = wait_for_completion_timeout(&wcnss->ack, WCNSS_CBC_TIMEOUT);
	if (!ret) {
		dev_err(wcnss->dev, "timeout waiting for version response\n");
		return -ETIMEDOUT;
	}

	/* Ask for the firmware build string, as the downstream driver does */
	msg.type = WCNSS_BUILD_VERSION_REQ;
	msg.len = sizeof(msg);
	ret = rpmsg_send(wcnss->channel, &msg, sizeof(msg));
	if (ret < 0)
		dev_warn(wcnss->dev, "failed to send build version request\n");

	return 0;
}

/**
 * wcnss_download_nv() - send nv binary to WCNSS
 * @wcnss:	wcnss_ctrl state handle
 * @expect_cbc:	indicator to caller that an cbc event is expected
 *
 * Returns 0 on success. Negative errno on failure.
 */
static int wcnss_download_nv(struct wcnss_ctrl *wcnss, bool *expect_cbc)
{
	const struct firmware *fw;
	struct device *dev = wcnss->dev;
	struct wcnss_download_nv_req *req;
	const char *nvbin = NVBIN_FILE;
	const void *data;
	size_t left;
	int ret;

	ret = of_property_read_string(dev->of_node, "firmware-name", &nvbin);
	if (ret < 0 && ret != -EINVAL)
		return ret;

	ret = request_firmware(&fw, nvbin, dev);
	if (ret < 0) {
		dev_err(dev, "Failed to load nv file %s: %d\n", nvbin, ret);
		return ret;
	}

	if (fw->size <= 4) {
		dev_err(dev, "nv file %s too small: %zu\n", nvbin, fw->size);
		release_firmware(fw);
		return -EINVAL;
	}

	/*
	 * First 4 bytes of the NV blob are a validity bitmap that the
	 * firmware does not want: downstream skips it as well.
	 */
	data = fw->data + 4;
	left = fw->size - 4;

	req = kzalloc_flex(*req, fragment, NV_FRAGMENT_SIZE);
	if (!req) {
		ret = -ENOMEM;
		goto release_fw;
	}

	req->frag_size = NV_FRAGMENT_SIZE;
	req->hdr.type = WCNSS_DOWNLOAD_NV_REQ;
	req->hdr.len = struct_size(req, fragment, NV_FRAGMENT_SIZE);

	req->last = 0;
	req->seq = 0;

	dev_info(dev, "nv download: %zu bytes, %zu fragments\n", left,
		 (left + NV_FRAGMENT_SIZE - 1) / NV_FRAGMENT_SIZE);

	do {
		size_t chunk = min(left, (size_t)NV_FRAGMENT_SIZE);

		req->frag_size = chunk;
		req->hdr.len = struct_size(req, fragment, chunk);

		if (left <= NV_FRAGMENT_SIZE) {
			req->last = NV_FLAG_LAST_FRAGMENT |
				    NV_FLAG_CAN_RECEIVE_CALDATA;
		} else {
			req->last = 0;
		}

		memcpy(req->fragment, data, chunk);

		ret = rpmsg_send(wcnss->channel, req, req->hdr.len);
		if (ret < 0) {
			dev_err(dev, "failed to send smd packet\n");
			goto release_req;
		}

		/* Increment for next fragment */
		req->seq++;

		data += chunk;
		left -= chunk;
	} while (left > 0);

	ret = wait_for_completion_timeout(&wcnss->ack, WCNSS_REQUEST_TIMEOUT);
	if (!ret) {
		dev_err(dev, "timeout waiting for nv upload ack\n");
		ret = -ETIMEDOUT;
	} else {
		*expect_cbc = wcnss->ack_status == WCNSS_ACK_COLD_BOOTING;
		ret = 0;
	}

release_req:
	kfree(req);
release_fw:
	release_firmware(fw);

	return ret;
}

/**
 * qcom_wcnss_open_channel() - open additional SMD channel to WCNSS
 * @wcnss:	wcnss handle, retrieved from drvdata
 * @name:	SMD channel name
 * @cb:		callback to handle incoming data on the channel
 * @priv:	private data for use in the call-back
 */
struct rpmsg_endpoint *qcom_wcnss_open_channel(void *wcnss, const char *name, rpmsg_rx_cb_t cb, void *priv)
{
	struct rpmsg_channel_info chinfo;
	struct wcnss_ctrl *_wcnss = wcnss;

	strscpy(chinfo.name, name, sizeof(chinfo.name));
	chinfo.src = RPMSG_ADDR_ANY;
	chinfo.dst = RPMSG_ADDR_ANY;

	return rpmsg_create_ept(_wcnss->channel->rpdev, cb, priv, chinfo);
}
EXPORT_SYMBOL_GPL(qcom_wcnss_open_channel);

static void wcnss_async_probe(struct work_struct *work)
{
	struct wcnss_ctrl *wcnss = container_of(work, struct wcnss_ctrl, probe_work);
	bool expect_cbc = false;
	bool populated = false;
	int ret;

	ret = wcnss_request_version(wcnss);
	if (ret < 0)
		return;

	ret = wcnss_download_nv(wcnss, &expect_cbc);
	if (ret < 0)
		return;

	/* Wait for pending cold boot completion if indicated by the nv downloader */
	if (expect_cbc) {
		if (send_vbatt)
			wcnss_send_vbatt(wcnss, send_vbatt == 2 ? WCNSS_VBATT_LOW :
					 WCNSS_VBATT_HIGH, WCNSS_VBATT_THRESHOLD);
		if (send_pm_config)
			wcnss_send_pm_config(wcnss);
		if (early_populate) {
			of_platform_populate(wcnss->dev->of_node, NULL, NULL,
					     wcnss->dev);
			populated = true;
		}
		ret = wait_for_completion_timeout(&wcnss->cbc, WCNSS_CBC_TIMEOUT);
		if (!ret)
			dev_err(wcnss->dev, "expected cold boot completion\n");
	}

	if (!populated)
		of_platform_populate(wcnss->dev->of_node, NULL, NULL, wcnss->dev);
}

static int wcnss_ctrl_probe(struct rpmsg_device *rpdev)
{
	struct wcnss_ctrl *wcnss;

	wcnss = devm_kzalloc(&rpdev->dev, sizeof(*wcnss), GFP_KERNEL);
	if (!wcnss)
		return -ENOMEM;

	wcnss->dev = &rpdev->dev;
	wcnss->channel = rpdev->ept;

	init_completion(&wcnss->ack);
	init_completion(&wcnss->cbc);
	spin_lock_init(&wcnss->cal_lock);
	INIT_WORK(&wcnss->cal_rsp_work, wcnss_cal_rsp_work);
	INIT_WORK(&wcnss->probe_work, wcnss_async_probe);

	dev_set_drvdata(&rpdev->dev, wcnss);

	schedule_work(&wcnss->probe_work);

	return 0;
}

static void wcnss_ctrl_remove(struct rpmsg_device *rpdev)
{
	struct wcnss_ctrl *wcnss = dev_get_drvdata(&rpdev->dev);

	cancel_work_sync(&wcnss->probe_work);
	cancel_work_sync(&wcnss->cal_rsp_work);
	kfree(wcnss->cal_data);
	wcnss->cal_data = NULL;
	of_platform_depopulate(&rpdev->dev);
}

static const struct of_device_id wcnss_ctrl_of_match[] = {
	{ .compatible = "qcom,wcnss", },
	{}
};
MODULE_DEVICE_TABLE(of, wcnss_ctrl_of_match);

static struct rpmsg_driver wcnss_ctrl_driver = {
	.probe = wcnss_ctrl_probe,
	.remove = wcnss_ctrl_remove,
	.callback = wcnss_ctrl_smd_callback,
	.drv  = {
		.name  = "qcom_wcnss_ctrl",
		.of_match_table = wcnss_ctrl_of_match,
	},
};

module_rpmsg_driver(wcnss_ctrl_driver);

MODULE_DESCRIPTION("Qualcomm WCNSS control driver");
MODULE_LICENSE("GPL v2");
