/* g40-data.c - single-process QMI sequence for G40 (QM215/PM8916) BAM-DMUX data
 * DPM OpenPort -> WDA raw-ip -> WDS BindMuxDataPort(BAM_DMUX,0,mux 0) -> WDS StartNetwork
 */
#include <libqmi-glib.h>
#include <libqrtr-glib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

static volatile sig_atomic_t stop_flag = 0;
static void on_sig(int sig) { (void)sig; stop_flag = 1; }

static guint32 g_ip, g_mask, g_d1, g_d2;

/* configure rmnet0 over wwan0 (QMAP mux 0) with the call's IPv4 address */
static void setup_rmnet0(void) {
    char cmd[1024];
    if (!g_ip) return;
    system("ip link del rmnet0 2>/dev/null");
    snprintf(cmd, sizeof(cmd), "ip link add link wwan0 name rmnet0 type rmnet mux_id 0 && "
             "ip link set wwan0 up && ip link set rmnet0 up && "
             "ip addr flush dev rmnet0 && "
             "ip addr add %u.%u.%u.%u/%u dev rmnet0 && "
             "ip route replace default dev rmnet0 metric 700",
             (g_ip>>24)&0xff,(g_ip>>16)&0xff,(g_ip>>8)&0xff,g_ip&0xff,
             __builtin_popcount(g_mask));
    if (system(cmd) != 0) {
        fprintf(stderr, "[g40-data] rmnet0 setup failed\n");
        return;
    }
    printf("[g40-data] rmnet0 configured: %u.%u.%u.%u/%u\n",
           (g_ip>>24)&0xff,(g_ip>>16)&0xff,(g_ip>>8)&0xff,g_ip&0xff,__builtin_popcount(g_mask));
    if (g_d1) {
        system("mkdir -p /etc/dnsmasq.d/g40-dns.d");
        FILE *f = fopen("/etc/dnsmasq.d/g40-dns.d/00-modem.conf", "w");
        if (f) {
            fprintf(f, "# written by g40-data --daemon\nserver=%u.%u.%u.%u\n",
                    (g_d1>>24)&0xff,(g_d1>>16)&0xff,(g_d1>>8)&0xff,g_d1&0xff);
            if (g_d2) fprintf(f, "server=%u.%u.%u.%u\n", (g_d2>>24)&0xff,(g_d2>>16)&0xff,(g_d2>>8)&0xff,g_d2&0xff);
            fclose(f);
            system("systemctl restart g40-usb-dns.service 2>/dev/null");
        }
    }
}

/* query packet service status; returns QmiWdsConnectionStatus or -1 on error */
static int query_pss(QmiClientWds *wds) {
    gboolean got = FALSE; GError *err = NULL;
    QmiMessageWdsGetPacketServiceStatusOutput *outp = NULL;
    struct { gboolean *got; QmiMessageWdsGetPacketServiceStatusOutput **o; GError **err; } c2 = { &got, &outp, &err };
    void cb(GObject *s, GAsyncResult *r, gpointer u) {
        struct { gboolean *got; QmiMessageWdsGetPacketServiceStatusOutput **o; GError **err; } *c = u;
        *c->o = qmi_client_wds_get_packet_service_status_finish(QMI_CLIENT_WDS(s), r, c->err);
        *c->got = TRUE;
    }
    qmi_client_wds_get_packet_service_status(wds, NULL, 10, NULL, cb, &c2);
    int guard = 0; while (!got && guard++ < 100) g_main_context_iteration(NULL, TRUE);
    int st = -1;
    if (outp) {
        QmiWdsConnectionStatus cs = QMI_WDS_CONNECTION_STATUS_UNKNOWN;
        qmi_message_wds_get_packet_service_status_output_get_connection_status(outp, &cs, NULL);
        st = (int)cs;
        qmi_message_wds_get_packet_service_status_output_unref(outp);
    }
    return st;
}

static GMainLoop *loop;
static GError *g_err;
static gboolean done;
static gboolean step_ok;

static gboolean on_timeout(gpointer data) { g_main_loop_quit(loop); return G_SOURCE_REMOVE; }

static void wait_done(int ms) {
    done = FALSE;
    GSource *src = g_timeout_source_new(ms);
    g_source_set_callback(src, on_timeout, NULL, NULL);
    g_source_attach(src, NULL);
    g_source_unref(src);
    if (!done) g_main_loop_run(loop);
}

static void print_err(const char *what, GError *err) {
    if (err) fprintf(stderr, "[g40-data] %s FAILED: %s\n", what, err->message);
    else fprintf(stderr, "[g40-data] %s FAILED: (no error)\n", what);
}

/* ---- generic async wait helpers ---- */
static void cb_void(GObject *src, GAsyncResult *res, gpointer user_data) { (void)src; (void)res; (void)user_data; done = TRUE; }

/* ---- raw QMI: WDS Bind Subscription (0x00AF) / Get Bind Subscription (0x00B0) ----
 * libqmi 1.36 on device has no typed API for these (added in 1.37).
 * Bind Subscription request: TLV 0x01 = Subscription Id (guint32 LE), result TLV 0x02.
 * Get Bind Subscription request: no TLVs; response TLV 0x10 = Subscription Id (guint32 LE).
 * QmiSubscriptionType: 0=default, 1=primary, 2=secondary, 3=tertiary, 255=any.
 */
static void raw_tlv_dump_cb(guint8 type, const guint8 *value, gsize length, gpointer user_data) {
    (void)user_data;
    printf("[g40-data]     tlv 0x%02x len=%zu:", type, length);
    for (gsize i = 0; i < length && i < 24; i++) printf(" %02x", value[i]);
    if (length > 24) printf(" ...");
    printf("\n");
}

static int raw_wds_bind_sub(QmiDevice *dev, QmiClientWds *wds, guint32 sub, int is_get) {
    guint16 msg_id = is_get ? 0x00B0 : 0x00AF;
    guint8 cid = qmi_client_get_cid(QMI_CLIENT(wds));
    guint16 tid = qmi_client_get_next_transaction_id(QMI_CLIENT(wds));
    QmiMessage *m = qmi_message_new(QMI_SERVICE_WDS, cid, tid, msg_id);
    GError *err = NULL;
    if (!m) { fprintf(stderr, "[g40-data] qmi_message_new failed\n"); return -1; }
    if (!is_get) {
        gsize off = qmi_message_tlv_write_init(m, 0x01, &err);
        if (!off) { print_err("tlv_write_init", err); qmi_message_unref(m); return -1; }
        qmi_message_tlv_write_guint32(m, QMI_ENDIAN_LITTLE, sub, &err);
        if (!qmi_message_tlv_write_complete(m, off, &err)) { print_err("tlv_write_complete", err); qmi_message_unref(m); return -1; }
    }
    gboolean got = FALSE;
    QmiMessage *resp = NULL;
    GError *cerr = NULL;
    struct { gboolean *got; QmiMessage **resp; GError **err; } c = { &got, &resp, &cerr };
    void cb(GObject *s, GAsyncResult *r, gpointer u) {
        struct { gboolean *got; QmiMessage **resp; GError **err; } *cc = u;
        *cc->resp = qmi_device_command_full_finish(QMI_DEVICE(s), r, cc->err);
        *cc->got = TRUE;
    }
    qmi_device_command_full(dev, m, NULL, 10, NULL, cb, &c);
    int guard = 0; while (!got && guard++ < 200) g_main_context_iteration(NULL, TRUE);
    int rc = -1;
    if (!resp) {
        print_err(is_get ? "wds_get_bind_subscription" : "wds_bind_subscription", cerr);
    } else {
        printf("[g40-data] %s response tid=%u msg=0x%04x\n", is_get ? "get_bind_subscription" : "bind_subscription",
               qmi_message_get_transaction_id(resp), qmi_message_get_message_id(resp));
        qmi_message_foreach_raw_tlv(resp, raw_tlv_dump_cb, NULL);
        guint16 rlen = 0;
        const guint8 *rtlv = qmi_message_get_raw_tlv(resp, 0x02, &rlen);
        if (rtlv && rlen >= 2) {
            guint16 rv = (guint16)rtlv[0] | ((guint16)rtlv[1] << 8);
            guint16 ec = rlen >= 4 ? (guint16)(rtlv[2] | (rtlv[3] << 8)) : 0;
            printf("[g40-data] %s result=0x%04x error=0x%04x\n", is_get ? "get_bind_subscription" : "bind_subscription", rv, ec);
            rc = (rv == 0) ? 0 : 1;
        } else { printf("[g40-data] no result TLV in response\n"); rc = 1; }
        qmi_message_unref(resp);
    }
    qmi_message_unref(m);
    return rc;
}

int main(int argc, char **argv) {
    const char *apn = "3gnet";
    guint8 profile = 4;
    int do_bind = 1, do_start = 1, do_stop = 0, use_profile = 1, set_apn = 1, set_auto = 1;
    int do_bind_sub = 0, do_get_sub = 0;
    int do_qmap = 0;
    int daemon_mode = 0;
    int hold_sec = 0;
    guint32 sub_id = 1;
    guint32 stop_handle = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--apn") && i + 1 < argc) apn = argv[++i];
        else if (!strcmp(argv[i], "--profile") && i + 1 < argc) profile = (guint8)atoi(argv[++i]);
        else if (!strcmp(argv[i], "--no-bind")) do_bind = 0;
        else if (!strcmp(argv[i], "--hold") && i + 1 < argc) hold_sec = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--bind-sub")) { do_bind_sub = 1; if (i + 1 < argc && argv[i+1][0] != '-') sub_id = (guint32)atoi(argv[++i]); }
        else if (!strcmp(argv[i], "--get-sub")) do_get_sub = 1;
        else if (!strcmp(argv[i], "--no-start")) do_start = 0;
        else if (!strcmp(argv[i], "--stop")) do_stop = 1;
        else if (!strcmp(argv[i], "--handle") && i + 1 < argc) stop_handle = (guint32)atoi(argv[++i]);
        else if (!strcmp(argv[i], "--no-profile")) use_profile = 0;
        else if (!strcmp(argv[i], "--no-apn")) set_apn = 0;
        else if (!strcmp(argv[i], "--no-auto")) set_auto = 0;
        else if (!strcmp(argv[i], "--qmap")) do_qmap = 1;
        else if (!strcmp(argv[i], "--daemon")) daemon_mode = 1;
    }
    if (daemon_mode) {
        signal(SIGTERM, on_sig);
        signal(SIGINT, on_sig);
        setvbuf(stdout, NULL, _IOLBF, 0);
    }
    loop = g_main_loop_new(NULL, FALSE);

    /* 1. QRTR bus + modem node (node 0? list nodes) */
    QrtrBus *bus = NULL;
    qrtr_bus_new(5000, NULL, NULL, NULL);
    /* qrtr_bus_new is async; use sync-ish: iterate until bus found */
    {
        gboolean got = FALSE;
        GError *err = NULL;
        /* callback via closure */
        struct { gboolean *got; QrtrBus **bus; GError **err; } ctx = { &got, &bus, &err };
        void cb(GObject *s, GAsyncResult *r, gpointer u) {
            struct { gboolean *got; QrtrBus **bus; GError **err; } *c = u;
            *c->bus = qrtr_bus_new_finish(r, c->err);
            *c->got = TRUE;
        }
        qrtr_bus_new(5000, NULL, cb, &ctx);
        int guard = 0;
        while (!got && guard++ < 100) g_main_context_iteration(NULL, TRUE);
        if (!bus) { print_err("qrtr_bus_new", err); return 1; }
        g_clear_error(&err);
    }
    GList *nodes = qrtr_bus_peek_nodes(bus);
    guint32 node_id = 0xffffffffu;
    gboolean have0 = FALSE, have1 = FALSE;
    printf("[g40-data] qrtr nodes:");
    for (GList *l = nodes; l; l = l->next) {
        QrtrNode *n = l->data;
        guint32 id = qrtr_node_get_id(n);
        printf(" %u", id);
        if (id == 0) have0 = TRUE;
        if (id == 1) have1 = TRUE;
    }
    /* modem is QRTR node 0 (node 7 is wcnss); fall back to node 1 */
    if (have0) node_id = 0; else if (have1) node_id = 1;
    if (node_id == 0xffffffffu) { fprintf(stderr, "[g40-data] no modem qrtr node (0/1) found\n"); return 1; }
    printf(" -> using node %u\n", node_id);
    QrtrNode *node = qrtr_bus_get_node(bus, node_id);
    if (!node) { fprintf(stderr, "[g40-data] qrtr_bus_get_node(%u) failed\n", node_id); return 1; }

    /* 2. QmiDevice */
    QmiDevice *dev = NULL;
    {
        gboolean got = FALSE; GError *err = NULL;
        struct { gboolean *got; QmiDevice **dev; GError **err; } ctx = { &got, &dev, &err };
        void cb(GObject *s, GAsyncResult *r, gpointer u) {
            struct { gboolean *got; QmiDevice **dev; GError **err; } *c = u;
            *c->dev = qmi_device_new_from_node_finish(r, c->err);
            *c->got = TRUE;
        }
        qmi_device_new_from_node(node, NULL, cb, &ctx);
        int guard = 0;
        while (!got && guard++ < 100) g_main_context_iteration(NULL, TRUE);
        if (!dev) { print_err("qmi_device_new_from_node", err); return 1; }
    }
    {
        gboolean got = FALSE; GError *err = NULL;
        struct { gboolean *got; GError **err; } ctx = { &got, &err };
        void cb(GObject *s, GAsyncResult *r, gpointer u) {
            struct { gboolean *got; GError **err; } *c = u;
            qmi_device_open_finish(QMI_DEVICE(s), r, c->err);
            *c->got = TRUE;
        }
        qmi_device_open(dev, QMI_DEVICE_OPEN_FLAGS_NONE, 10, NULL, cb, &ctx);
        int guard = 0;
        while (!got && guard++ < 100) g_main_context_iteration(NULL, TRUE);
        if (err) { print_err("qmi_device_open", err); return 1; }
        printf("[g40-data] device opened\n");
    }

    /* helper macro for allocate client */
#define ALLOC_CLIENT(svc, out) do { \
        gboolean got = FALSE; GError *err = NULL; \
        void *out_v = NULL; \
        struct { gboolean *got; void **out; GError **err; } ctx = { &got, &out_v, &err }; \
        void cb(GObject *s, GAsyncResult *r, gpointer u) { \
            struct { gboolean *got; void **out; GError **err; } *c = u; \
            *c->out = qmi_device_allocate_client_finish(QMI_DEVICE(s), r, c->err); \
            *c->got = TRUE; \
        } \
        qmi_device_allocate_client(dev, svc, QMI_CID_NONE, 10, NULL, cb, &ctx); \
        int guard = 0; while (!got && guard++ < 100) g_main_context_iteration(NULL, TRUE); \
        out = (void *)out_v; \
        if (!out) { print_err("allocate_client " #svc, err); return 1; } \
    } while (0)

    /* 3. DPM open port (BAM-DMUX) */
    QmiClientDpm *dpm = NULL;
    ALLOC_CLIENT(QMI_SERVICE_DPM, dpm);
    {
        QmiMessageDpmOpenPortInput *in = qmi_message_dpm_open_port_input_new();
        GError *err = NULL;
        GArray *hw = g_array_new(FALSE, FALSE, sizeof(QmiMessageDpmOpenPortInputHardwareDataPortsElement));
        QmiMessageDpmOpenPortInputHardwareDataPortsElement h = { QMI_DATA_ENDPOINT_TYPE_BAM_DMUX, 0, 1, 1 };
        g_array_append_val(hw, h);
        GArray *ctrl = g_array_new(FALSE, FALSE, sizeof(QmiMessageDpmOpenPortInputControlPortsElement));
        QmiMessageDpmOpenPortInputControlPortsElement c = { "bam-dmux", QMI_DATA_ENDPOINT_TYPE_BAM_DMUX, 0 };
        g_array_append_val(ctrl, c);
        qmi_message_dpm_open_port_input_set_hardware_data_ports(in, hw, &err);
        qmi_message_dpm_open_port_input_set_control_ports(in, ctrl, &err);
        gboolean got = FALSE;
        struct { gboolean *got; QmiMessageDpmOpenPortOutput **o; GError **err; QmiClientDpm *dpm; } ctx = { &got, NULL, &err, dpm };
        (void)ctx;
        QmiMessageDpmOpenPortOutput *outp = NULL;
        struct { gboolean *got; QmiMessageDpmOpenPortOutput **o; GError **err; } c2 = { &got, &outp, &err };
        void cb(GObject *s, GAsyncResult *r, gpointer u) {
            struct { gboolean *got; QmiMessageDpmOpenPortOutput **o; GError **err; } *c = u;
            *c->o = qmi_client_dpm_open_port_finish(QMI_CLIENT_DPM(s), r, c->err);
            *c->got = TRUE;
        }
        qmi_client_dpm_open_port(dpm, in, 10, NULL, cb, &c2);
        int guard = 0; while (!got && guard++ < 100) g_main_context_iteration(NULL, TRUE);
        if (outp) { GError *rerr = NULL; qmi_message_dpm_open_port_output_get_result(outp, &rerr);
            if (rerr) print_err("dpm_open_port result", rerr);
            else {
                printf("[g40-data] DPM open port OK\n");
                /* The modem firmware asserts (a2_dl_per.c:10383, max sio port open
                 * duration ~10s) if we do not answer its channel OPEN quickly.
                 * Bringing wwan0 up sends our OPEN (with QMAP signal) right away. */
                system("ip link set wwan0 up 2>/dev/null");
            }
            qmi_message_dpm_open_port_output_unref(outp); }
        else print_err("dpm_open_port", err);
        qmi_message_dpm_open_port_input_unref(in);
        g_array_unref(hw); g_array_unref(ctrl);
    }

    /* 4. WDA set raw-ip */
    QmiClientWda *wda = NULL;
    ALLOC_CLIENT(QMI_SERVICE_WDA, wda);
    {
        QmiMessageWdaSetDataFormatInput *in = qmi_message_wda_set_data_format_input_new();
        GError *err = NULL;
        qmi_message_wda_set_data_format_input_set_link_layer_protocol(in, QMI_WDA_LINK_LAYER_PROTOCOL_RAW_IP, &err);
        qmi_message_wda_set_data_format_input_set_endpoint_info(in, QMI_DATA_ENDPOINT_TYPE_BAM_DMUX, 0, &err);
        qmi_message_wda_set_data_format_input_set_uplink_data_aggregation_protocol(in, do_qmap ? QMI_WDA_DATA_AGGREGATION_PROTOCOL_QMAP : QMI_WDA_DATA_AGGREGATION_PROTOCOL_DISABLED, &err);
        qmi_message_wda_set_data_format_input_set_downlink_data_aggregation_protocol(in, do_qmap ? QMI_WDA_DATA_AGGREGATION_PROTOCOL_QMAP : QMI_WDA_DATA_AGGREGATION_PROTOCOL_DISABLED, &err);
        gboolean got = FALSE;
        QmiMessageWdaSetDataFormatOutput *outp = NULL;
        struct { gboolean *got; QmiMessageWdaSetDataFormatOutput **o; GError **err; } c2 = { &got, &outp, &err };
        void cb(GObject *s, GAsyncResult *r, gpointer u) {
            struct { gboolean *got; QmiMessageWdaSetDataFormatOutput **o; GError **err; } *c = u;
            *c->o = qmi_client_wda_set_data_format_finish(QMI_CLIENT_WDA(s), r, c->err);
            *c->got = TRUE;
        }
        qmi_client_wda_set_data_format(wda, in, 10, NULL, cb, &c2);
        int guard = 0; while (!got && guard++ < 100) g_main_context_iteration(NULL, TRUE);
        if (outp) { GError *rerr = NULL; qmi_message_wda_set_data_format_output_get_result(outp, &rerr);
            if (rerr) print_err("wda_set_data_format result", rerr); else printf("[g40-data] WDA set raw-ip OK\n");
            qmi_message_wda_set_data_format_output_unref(outp); }
        else print_err("wda_set_data_format", err);
        qmi_message_wda_set_data_format_input_unref(in);
    }

    /* 5. WDS client: bind mux + start network */
    QmiClientWds *wds = NULL;
    ALLOC_CLIENT(QMI_SERVICE_WDS, wds);

    if (do_bind) {
        QmiMessageWdsBindMuxDataPortInput *in = qmi_message_wds_bind_mux_data_port_input_new();
        GError *err = NULL;
        qmi_message_wds_bind_mux_data_port_input_set_endpoint_info(in, QMI_DATA_ENDPOINT_TYPE_BAM_DMUX, 0, &err);
        qmi_message_wds_bind_mux_data_port_input_set_mux_id(in, 0, &err);
        gboolean got = FALSE;
        QmiMessageWdsBindMuxDataPortOutput *outp = NULL;
        struct { gboolean *got; QmiMessageWdsBindMuxDataPortOutput **o; GError **err; } c2 = { &got, &outp, &err };
        void cb(GObject *s, GAsyncResult *r, gpointer u) {
            struct { gboolean *got; QmiMessageWdsBindMuxDataPortOutput **o; GError **err; } *c = u;
            *c->o = qmi_client_wds_bind_mux_data_port_finish(QMI_CLIENT_WDS(s), r, c->err);
            *c->got = TRUE;
        }
        qmi_client_wds_bind_mux_data_port(wds, in, 10, NULL, cb, &c2);
        int guard = 0; while (!got && guard++ < 100) g_main_context_iteration(NULL, TRUE);
        if (outp) {
            GError *rerr = NULL;
            qmi_message_wds_bind_mux_data_port_output_get_result(outp, &rerr);
            if (rerr) print_err("bind_mux_data_port result", rerr);
            else printf("[g40-data] WDS bind_mux_data_port OK\n");
            qmi_message_wds_bind_mux_data_port_output_unref(outp);
        } else print_err("wds_bind_mux_data_port", err);
        qmi_message_wds_bind_mux_data_port_input_unref(in);
    }

    if (do_get_sub) {
        int r = raw_wds_bind_sub(dev, wds, sub_id, 1);
        printf("[g40-data] raw get_bind_subscription rc=%d\n", r);
    }
    if (do_bind_sub) {
        int r = raw_wds_bind_sub(dev, wds, sub_id, 0);
        printf("[g40-data] raw bind_subscription(sub=%u) rc=%d\n", sub_id, r);
    }

    if (do_stop) {
        QmiMessageWdsStopNetworkInput *in = qmi_message_wds_stop_network_input_new();
        GError *err = NULL;
        qmi_message_wds_stop_network_input_set_packet_data_handle(in, stop_handle, &err);
        qmi_message_wds_stop_network_input_set_disable_autoconnect(in, TRUE, &err);
        gboolean got = FALSE;
        QmiMessageWdsStopNetworkOutput *outp = NULL;
        struct { gboolean *got; QmiMessageWdsStopNetworkOutput **o; GError **err; } c2 = { &got, &outp, &err };
        void cb(GObject *s, GAsyncResult *r, gpointer u) {
            struct { gboolean *got; QmiMessageWdsStopNetworkOutput **o; GError **err; } *c = u;
            *c->o = qmi_client_wds_stop_network_finish(QMI_CLIENT_WDS(s), r, c->err);
            *c->got = TRUE;
        }
        qmi_client_wds_stop_network(wds, in, 10, NULL, cb, &c2);
        int guard = 0; while (!got && guard++ < 100) g_main_context_iteration(NULL, TRUE);
        if (outp) { GError *rerr = NULL; qmi_message_wds_stop_network_output_get_result(outp, &rerr);
            if (rerr) print_err("stop_network result", rerr); else printf("[g40-data] WDS stop_network OK\n");
            qmi_message_wds_stop_network_output_unref(outp); }
        else print_err("wds_stop_network", err);
        qmi_message_wds_stop_network_input_unref(in);
    }

    int start_ok = 0;
    if (do_start) {
        QmiMessageWdsStartNetworkInput *in = qmi_message_wds_start_network_input_new();
        GError *err = NULL;
        if (set_apn) qmi_message_wds_start_network_input_set_apn(in, apn, &err);
        qmi_message_wds_start_network_input_set_ip_family_preference(in, QMI_WDS_IP_FAMILY_IPV4, &err);
        if (use_profile) qmi_message_wds_start_network_input_set_profile_index_3gpp(in, profile, &err);
        if (set_auto) qmi_message_wds_start_network_input_set_enable_autoconnect(in, TRUE, &err);
        gboolean got = FALSE;
        QmiMessageWdsStartNetworkOutput *outp = NULL;
        struct { gboolean *got; QmiMessageWdsStartNetworkOutput **o; GError **err; } c2 = { &got, &outp, &err };
        void cb(GObject *s, GAsyncResult *r, gpointer u) {
            struct { gboolean *got; QmiMessageWdsStartNetworkOutput **o; GError **err; } *c = u;
            *c->o = qmi_client_wds_start_network_finish(QMI_CLIENT_WDS(s), r, c->err);
            *c->got = TRUE;
        }
        qmi_client_wds_start_network(wds, in, 30, NULL, cb, &c2);
        int guard = 0; while (!got && guard++ < 100) g_main_context_iteration(NULL, TRUE);
        if (outp) {
            GError *rerr = NULL;
            guint32 handle = 0;
            QmiWdsCallEndReason call_end = 0;
            QmiWdsVerboseCallEndReasonType vtype = 0;
            gint16 vreason = 0;
            qmi_message_wds_start_network_output_get_result(outp, &rerr);
            qmi_message_wds_start_network_output_get_packet_data_handle(outp, &handle, NULL);
            if (qmi_message_wds_start_network_output_get_call_end_reason(outp, &call_end, NULL))
                printf("[g40-data] call_end_reason=%u\n", call_end);
            if (qmi_message_wds_start_network_output_get_verbose_call_end_reason(outp, &vtype, &vreason, NULL))
                printf("[g40-data] verbose_call_end_reason type=%d reason=%d\n", vtype, vreason);
            if (rerr) print_err("start_network result", rerr);
            else { printf("[g40-data] WDS start_network OK handle=%u\n", handle); start_ok = 1; }
            qmi_message_wds_start_network_output_unref(outp);
        } else print_err("wds_start_network", err);
        qmi_message_wds_start_network_input_unref(in);
    }
    if (daemon_mode && do_start && !start_ok) {
        fprintf(stderr, "[g40-data] daemon: start_network failed, exiting for restart\n");
        fflush(stderr);
        return 3;
    }

    /* 6. packet service status + current settings */
    {
        gboolean got = FALSE; GError *err = NULL;
        QmiMessageWdsGetPacketServiceStatusOutput *outp = NULL;
        struct { gboolean *got; QmiMessageWdsGetPacketServiceStatusOutput **o; GError **err; } c2 = { &got, &outp, &err };
        void cb(GObject *s, GAsyncResult *r, gpointer u) {
            struct { gboolean *got; QmiMessageWdsGetPacketServiceStatusOutput **o; GError **err; } *c = u;
            *c->o = qmi_client_wds_get_packet_service_status_finish(QMI_CLIENT_WDS(s), r, c->err);
            *c->got = TRUE;
        }
        qmi_client_wds_get_packet_service_status(wds, NULL, 10, NULL, cb, &c2);
        int guard = 0; while (!got && guard++ < 100) g_main_context_iteration(NULL, TRUE);
        if (outp) {
            QmiWdsConnectionStatus st = QMI_WDS_CONNECTION_STATUS_UNKNOWN;
            qmi_message_wds_get_packet_service_status_output_get_connection_status(outp, &st, NULL);
            printf("[g40-data] packet service status = %d (%s)\n", st, st == QMI_WDS_CONNECTION_STATUS_CONNECTED ? "connected" : "other");
            qmi_message_wds_get_packet_service_status_output_unref(outp);
        } else print_err("get_packet_service_status", err);
    }
    {
        QmiMessageWdsGetCurrentSettingsInput *in = qmi_message_wds_get_current_settings_input_new();
        GError *err = NULL;
        qmi_message_wds_get_current_settings_input_set_requested_settings(in,
            QMI_WDS_REQUESTED_SETTINGS_IP_ADDRESS | QMI_WDS_REQUESTED_SETTINGS_GATEWAY_INFO |
            QMI_WDS_REQUESTED_SETTINGS_DNS_ADDRESS | QMI_WDS_REQUESTED_SETTINGS_APN_NAME |
            QMI_WDS_REQUESTED_SETTINGS_MTU | QMI_WDS_REQUESTED_SETTINGS_PROFILE_ID, &err);
        gboolean got = FALSE;
        QmiMessageWdsGetCurrentSettingsOutput *outp = NULL;
        struct { gboolean *got; QmiMessageWdsGetCurrentSettingsOutput **o; GError **err; } c2 = { &got, &outp, &err };
        void cb(GObject *s, GAsyncResult *r, gpointer u) {
            struct { gboolean *got; QmiMessageWdsGetCurrentSettingsOutput **o; GError **err; } *c = u;
            *c->o = qmi_client_wds_get_current_settings_finish(QMI_CLIENT_WDS(s), r, c->err);
            *c->got = TRUE;
        }
        qmi_client_wds_get_current_settings(wds, in, 10, NULL, cb, &c2);
        int guard = 0; while (!got && guard++ < 100) g_main_context_iteration(NULL, TRUE);
        if (outp) {
            GError *rerr = NULL;
            qmi_message_wds_get_current_settings_output_get_result(outp, &rerr);
            if (rerr) print_err("get_current_settings result", rerr);
            else {
                guint32 ip = 0, gw = 0, mask = 0, d1 = 0, d2 = 0, mtu = 0;
                const gchar *apn_out = NULL;
                qmi_message_wds_get_current_settings_output_get_ipv4_address(outp, &ip, NULL);
                qmi_message_wds_get_current_settings_output_get_ipv4_gateway_address(outp, &gw, NULL);
                qmi_message_wds_get_current_settings_output_get_ipv4_gateway_subnet_mask(outp, &mask, NULL);
                qmi_message_wds_get_current_settings_output_get_primary_ipv4_dns_address(outp, &d1, NULL);
                qmi_message_wds_get_current_settings_output_get_secondary_ipv4_dns_address(outp, &d2, NULL);
                qmi_message_wds_get_current_settings_output_get_mtu(outp, &mtu, NULL);
                qmi_message_wds_get_current_settings_output_get_apn_name(outp, &apn_out, NULL);
                printf("[g40-data] IP=%u.%u.%u.%u GW=%u.%u.%u.%u MASK=%u.%u.%u.%u DNS1=%u.%u.%u.%u DNS2=%u.%u.%u.%u MTU=%u APN=%s\n",
                    (ip>>24)&0xff,(ip>>16)&0xff,(ip>>8)&0xff,ip&0xff,
                    (gw>>24)&0xff,(gw>>16)&0xff,(gw>>8)&0xff,gw&0xff,
                    (mask>>24)&0xff,(mask>>16)&0xff,(mask>>8)&0xff,mask&0xff,
                    (d1>>24)&0xff,(d1>>16)&0xff,(d1>>8)&0xff,d1&0xff,
                    (d2>>24)&0xff,(d2>>16)&0xff,(d2>>8)&0xff,d2&0xff,
                    mtu, apn_out ? apn_out : "(none)");
                if (daemon_mode && ip) {
                    g_ip = ip; g_mask = mask; g_d1 = d1; g_d2 = d2;
                    setup_rmnet0();
                }

            }
            qmi_message_wds_get_current_settings_output_unref(outp);
        } else print_err("get_current_settings", err);
        qmi_message_wds_get_current_settings_input_unref(in);
    }

    if (daemon_mode) {
        printf("[g40-data] daemon: holding call (poll packet status every 10 s)\n"); fflush(stdout);
        while (!stop_flag) {
            for (int s = 0; s < 10 && !stop_flag; s++) {
                g_usleep(1000000);
                g_main_context_iteration(NULL, FALSE);
            }
            if (stop_flag) break;
            /* self-heal: if rmnet0 / default route got removed (e.g. by NM/wlan0), re-apply */
            if (system("ip link show rmnet0 >/dev/null 2>&1") != 0 ||
                system("ip route show default dev rmnet0 | grep -q default") != 0) {
                printf("[g40-data] daemon: rmnet0/route missing, re-configuring\n"); fflush(stdout);
                setup_rmnet0();
            }
            int st = query_pss(wds);
            if (st != QMI_WDS_CONNECTION_STATUS_CONNECTED) {
                fprintf(stderr, "[g40-data] daemon: status=%d not connected, exiting for restart\n", st);
                fflush(stderr);
                return 2;
            }
        }
        printf("[g40-data] daemon: signal received, exiting\n"); fflush(stdout);
        return 0;
    }

    if (hold_sec > 0) {
        printf("[g40-data] holding %d s...\n", hold_sec); fflush(stdout);
        for (int s = 0; s < hold_sec; s++) {
            g_usleep(1000000);
            g_main_context_iteration(NULL, FALSE);
        }
        printf("[g40-data] hold done\n");
    }

    return 0;
}
