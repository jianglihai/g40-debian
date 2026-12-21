#!/bin/sh
# Apply the GlocalMe G40 (QM215) port files onto a msm89x7-mainline/linux tree.
# Usage: apply_kernel_port.sh <linux-tree> <port/kernel dir>
set -eu

TREE="$1"
PORT="$2"

cp "$PORT/qm215-glocalme-g40.dts" "$TREE/arch/arm64/boot/dts/qcom/qm215-glocalme-g40.dts"
cp "$PORT/panel-chuangwei-ili9881c.c" "$TREE/drivers/gpu/drm/panel/msm89x7-generated/panel-chuangwei-ili9881c.c"

# WCNSS_CTRL: downstream-compatible NV download (skip 4-byte header, last
# fragment flagged CAN_RECEIVE_CALDATA) + calibrated-data upload reply.
cp "$PORT/wcnss_ctrl.c" "$TREE/drivers/soc/qcom/wcnss_ctrl.c"

# BAM-DMUX: QMAP support (net-next 2026-12-03 v1, Vishnu Santhosh)
# - qcom_bam_dmux.c: use DMA transfer size for RX packets (len 0xffff), enable
#   QMAP if the modem sets BAM_DMUX_OPEN_QMAP (BIT(1)) in its OPEN command.
cp "$PORT/qcom_bam_dmux.c" "$TREE/drivers/net/wwan/qcom_bam_dmux.c"

# - bam_dma.c: report residue for completed RX transfers via callback_result
if ! grep -q "bam_update_rx_result" "$TREE/drivers/dma/qcom/bam_dma.c"; then
	patch -p1 -d "$TREE" < "$PORT/bam_dma_qmap.patch"
fi

# WCNSS PIL (pronto-v3): keep IRIS regulators + XO clock + vddpx + power
# domains enabled after wcnss_start() until wcnss_stop(), like the downstream
# wcnss_vreg.c does (power on SUBSYS_PROXY_VOTE, off on UNVOTE), so the
# firmware can finish cold-boot calibration. Toggle: keep_iris_on (default 1).
cp "$PORT/qcom_wcnss.c" "$TREE/drivers/remoteproc/qcom_wcnss.c"

# Register the dtb in the qcom dts Makefile (after qm215-nokia-weeknd.dtb)
if ! grep -q "qm215-glocalme-g40.dtb" "$TREE/arch/arm64/boot/dts/qcom/Makefile"; then
	sed -i '/qm215-nokia-weeknd\.dtb/a dtb-$(CONFIG_ARCH_QCOM)\t+= qm215-glocalme-g40.dtb' \
		"$TREE/arch/arm64/boot/dts/qcom/Makefile"
fi

# Panel driver Kconfig entry (inserted before the final endmenu)
PK="$TREE/drivers/gpu/drm/panel/msm89x7-generated/Kconfig"
if ! grep -q "DRM_PANEL_CHUANGWEI_ILI9881C" "$PK"; then
	awk '
		{ lines[NR] = $0 }
		END {
			last = 0
			for (i = NR; i >= 1; i--) {
				if (lines[i] ~ /^endmenu/) { last = i; break }
			}
			for (i = 1; i <= NR; i++) {
				if (i == last) {
					print ""
					print "config DRM_PANEL_CHUANGWEI_ILI9881C"
					print "\ttristate \"GlocalMe G40 chuangwei ili9881c\""
					print "\tdefault DRM_PANEL_MSM89X7_GENERATED"
				}
				print lines[i]
			}
		}
	' "$PK" > "$PK.new"
	mv "$PK.new" "$PK"
fi

# Panel driver Makefile entry
PM="$TREE/drivers/gpu/drm/panel/msm89x7-generated/Makefile"
if ! grep -q "panel-chuangwei-ili9881c" "$PM"; then
	echo 'obj-$(CONFIG_DRM_PANEL_CHUANGWEI_ILI9881C) += panel-chuangwei-ili9881c.o' >> "$PM"
fi

# Merge config fragment into the defconfig used by the build
DC="$TREE/arch/arm64/configs/msm8916_defconfig"
cat "$PORT/g40.config" >> "$DC"

echo "port applied to $TREE"
