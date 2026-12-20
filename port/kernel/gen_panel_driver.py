# -*- coding: utf-8 -*-
"""
从 F:/G40编译debian项目/build/panel_chuangwei_dump.txt 生成 mainline 内核面板驱动
仿 panel-xiaomi-land-ili9881c-tianma.c（panelgen 输出格式）。

用法: python3 gen_panel_driver.py [输出目录]
默认输出到 g40-debian/port/kernel/panel-chuangwei-ili9881c.c
"""
import struct, re, sys, os

DUMP = r'F:/G40编译debian项目/build/panel_chuangwei_dump.txt'
OUT = sys.argv[1] if len(sys.argv) > 1 else \
    r'F:/G40编译debian项目/build/g40-debian/port/kernel/panel-chuangwei-ili9881c.c'

COMPATIBLE = 'glocalme,g40-chuangwei-ili9881c'
SHORT_ID = 'chuangwei_ili9881c'
STRUCT = 'chuangwei_ili9881c'
DRV_NAME = 'panel-chuangwei-ili9881c'

src = open(DUMP, 'rb').read().decode()
props = {}
cur = None
for line in src.split('\n'):
    m = re.match(r'\[.*\] (qcom,[a-z0-9-]+) \(len=(\d+)\)', line.strip())
    if m:
        cur = m.group(1)
        props[cur] = b''
        continue
    if cur and line.startswith('  '):
        h = line.strip()
        if h and all(c in '0123456789abcdef' for c in h):
            props[cur] += bytes.fromhex(h)


def u32(name, default=0):
    v = props.get(name, b'')
    return struct.unpack('>I', v[:4])[0] if len(v) >= 4 else default


def cstr(name, default=b''):
    return props.get(name, default).split(b'\x00')[0].decode()


def parse_cmds(name):
    data = props.get(name, b'')
    cmds = []
    i = 0
    while i + 7 <= len(data):
        ctype = data[i]
        last = data[i + 1]
        vc = data[i + 2]
        ack = data[i + 3]
        wait = data[i + 4] | (data[i + 5] << 8)
        size = data[i + 6]
        payload = data[i + 7:i + 7 + size]
        i += 7 + size
        cmds.append((ctype, last, vc, ack, wait, payload))
    return cmds


def cmd_call(payload, is_last_pair=False):
    """生成 mipi_dsi_* 调用。

    panelgen 仅对序列末尾的 0x11/0x29（on）/ 0x28/0x10（off）使用专用宏，
    其余（含 ILI9881C 厂商页命令区里的 0x10/0x11 等）一律按 DCS long write
    原样发送，避免把厂商寄存器写误当成 sleep/display 控制。
    """
    dcs = payload[0]
    args = payload[1:]
    if is_last_pair:
        if dcs == 0x11 and len(args) == 1 and args[0] == 0:
            return 'mipi_dsi_dcs_exit_sleep_mode_multi(&dsi_ctx)'
        if dcs == 0x29 and len(args) == 1 and args[0] == 0:
            return 'mipi_dsi_dcs_set_display_on_multi(&dsi_ctx)'
        if dcs == 0x28 and len(args) == 1 and args[0] == 0:
            return 'mipi_dsi_dcs_set_display_off_multi(&dsi_ctx)'
        if dcs == 0x10 and len(args) == 1 and args[0] == 0:
            return 'mipi_dsi_dcs_enter_sleep_mode_multi(&dsi_ctx)'
    vals = ', '.join(f'0x{b:02x}' for b in payload)
    return f'mipi_dsi_dcs_write_seq_multi(&dsi_ctx, {vals})'


def msleep_expr(m):
    if m >= 20:
        return f'msleep({m})'
    u = m * 1000
    return f'usleep_range({u}, {u + 1000})'


def dsi_msleep_expr(m):
    if m >= 20:
        return f'mipi_dsi_msleep(&dsi_ctx, {m})'
    u = m * 1000
    return f'mipi_dsi_usleep_range(&dsi_ctx, {u}, {u + 1000})'


on_cmds = parse_cmds('qcom,mdss-dsi-on-command')
off_cmds = parse_cmds('qcom,mdss-dsi-off-command')

# ---- mode ----
w = u32('qcom,mdss-dsi-panel-width')
h = u32('qcom,mdss-dsi-panel-height')
hfp = u32('qcom,mdss-dsi-h-front-porch')
hbp = u32('qcom,mdss-dsi-h-back-porch')
hpw = u32('qcom,mdss-dsi-h-pulse-width')
vfp = u32('qcom,mdss-dsi-v-front-porch')
vbp = u32('qcom,mdss-dsi-v-back-porch')
vpw = u32('qcom,mdss-dsi-v-pulse-width')
framerate = u32('qcom,mdss-dsi-panel-framerate', 60)
# ---- reset ----
# reset-sequence = 24 字节 = 3 对 (state, sleep_ms)
reset = props['qcom,mdss-dsi-reset-sequence']
rs = list(struct.unpack('>%dI' % (len(reset) // 4), reset))
reset_pairs = [(rs[i], rs[i + 1]) for i in range(0, len(rs), 2)]
# 物理尺寸是单独属性 qcom,mdss-pan-physical-width/height-dimension (mm)
width_mm = u32('qcom,mdss-pan-physical-width-dimension', 62)
height_mm = u32('qcom,mdss-pan-physical-height-dimension', 110)
# 末段 state 值 1 -> GPIO active low（panelgen 约定）
reset_active_low = reset_pairs[-1][0] == 1

# ---- flags ----
flags = ['MIPI_DSI_MODE_VIDEO', 'MIPI_DSI_MODE_VIDEO_BURST',
         'MIPI_DSI_MODE_VIDEO_HSE', 'MIPI_DSI_MODE_NO_EOT_PACKET',
         'MIPI_DSI_CLOCK_NON_CONTINUOUS', 'MIPI_DSI_MODE_LPM']

# ---- 生成函数体 ----
reset_lines = []
for state, sleep in reset_pairs:
    val = int(not bool(state)) if reset_active_low else int(bool(state))
    reset_lines.append(f'\tgpiod_set_value_cansleep(ctx->reset_gpio, {val});')
    if sleep:
        reset_lines.append(f'\t{msleep_expr(sleep)};')


def gen_on():
    out = []
    total = len(on_cmds)
    for idx, (ctype, last, vc, ack, wait, payload) in enumerate(on_cmds):
        # 仅末尾两条（0x11/0x29）用专用宏；中间厂商页命令一律 raw write
        out.append(f'\t{cmd_call(payload, is_last_pair=(idx >= total - 2))};')
        if wait:
            out.append(f'\t{dsi_msleep_expr(wait)};')
    return out


def gen_off():
    out = []
    total = len(off_cmds)
    for idx, (ctype, last, vc, ack, wait, payload) in enumerate(off_cmds):
        out.append(f'\t{cmd_call(payload, is_last_pair=(idx >= total - 2))};')
        if wait:
            out.append(f'\t{dsi_msleep_expr(wait)};')
    return out


mode_clock = f'({w} + {hfp} + {hpw} + {hbp}) * ({h} + {vfp} + {vpw} + {vbp}) * {framerate} / 1000'

code = f'''// SPDX-License-Identifier: GPL-2.0-only
/*
 * GlocalMe G40 (QM215) panel: chuangwei ili9881c 720p video mode DSI panel
 *
 * Generated from the stock firmware device tree node
 *   qcom,mdss_dsi_chuangwei_ili9881c_720p_video
 * (see F:/G40编译debian项目/build/panel_chuangwei_dump.txt) with a local
 * re-implementation of linux-mdss-dsi-panel-driver-generator.
 */

#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/regulator/consumer.h>

#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>
#include <drm/drm_probe_helper.h>

struct {STRUCT} {{
\tstruct drm_panel panel;
\tstruct mipi_dsi_device *dsi;
\tstruct regulator_bulk_data *supplies;
\tstruct gpio_desc *reset_gpio;
}};

static const struct regulator_bulk_data {SHORT_ID}_supplies[] = {{
\t{{ .supply = "vdd" }},
\t{{ .supply = "vddio" }},
}};

static inline
struct {STRUCT} *to_{STRUCT}(struct drm_panel *panel)
{{
\treturn container_of_const(panel, struct {STRUCT}, panel);
}}

static void {SHORT_ID}_reset(struct {STRUCT} *ctx)
{{
{chr(10).join(reset_lines)}
}}

static int {SHORT_ID}_on(struct {STRUCT} *ctx)
{{
\tstruct mipi_dsi_multi_context dsi_ctx = {{ .dsi = ctx->dsi }};

{chr(10).join(gen_on())}

\treturn dsi_ctx.accum_err;
}}

static int {SHORT_ID}_off(struct {STRUCT} *ctx)
{{
\tstruct mipi_dsi_multi_context dsi_ctx = {{ .dsi = ctx->dsi }};

{chr(10).join(gen_off())}

\treturn dsi_ctx.accum_err;
}}

static int {SHORT_ID}_prepare(struct drm_panel *panel)
{{
\tstruct {STRUCT} *ctx = to_{STRUCT}(panel);
\tstruct device *dev = &ctx->dsi->dev;
\tint ret;

\tret = regulator_bulk_enable(ARRAY_SIZE({SHORT_ID}_supplies), ctx->supplies);
\tif (ret < 0) {{
\t\tdev_err(dev, "Failed to enable regulators: %d\\n", ret);
\t\treturn ret;
\t}}

\t{SHORT_ID}_reset(ctx);

\tret = {SHORT_ID}_on(ctx);
\tif (ret < 0) {{
\t\tdev_err(dev, "Failed to initialize panel: %d\\n", ret);
\t\tgpiod_set_value_cansleep(ctx->reset_gpio, 1);
\t\tregulator_bulk_disable(ARRAY_SIZE({SHORT_ID}_supplies), ctx->supplies);
\t\treturn ret;
\t}}

\treturn 0;
}}

static int {SHORT_ID}_unprepare(struct drm_panel *panel)
{{
\tstruct {STRUCT} *ctx = to_{STRUCT}(panel);
\tstruct device *dev = &ctx->dsi->dev;
\tint ret;

\tret = {SHORT_ID}_off(ctx);
\tif (ret < 0)
\t\tdev_err(dev, "Failed to un-initialize panel: %d\\n", ret);

\tgpiod_set_value_cansleep(ctx->reset_gpio, 1);

\tregulator_bulk_disable(ARRAY_SIZE({SHORT_ID}_supplies), ctx->supplies);

\treturn 0;
}}

static const struct drm_display_mode {SHORT_ID}_mode = {{
\t.clock = {mode_clock},
\t.hdisplay = {w},
\t.hsync_start = {w} + {hfp},
\t.hsync_end = {w} + {hfp} + {hpw},
\t.htotal = {w} + {hfp} + {hpw} + {hbp},
\t.vdisplay = {h},
\t.vsync_start = {h} + {vfp},
\t.vsync_end = {h} + {vfp} + {vpw},
\t.vtotal = {h} + {vfp} + {vpw} + {vbp},
\t.width_mm = {width_mm},
\t.height_mm = {height_mm},
\t.type = DRM_MODE_TYPE_DRIVER,
}};

static int {SHORT_ID}_get_modes(struct drm_panel *panel,
\t\t\t\t     struct drm_connector *connector)
{{
\treturn drm_connector_helper_get_modes_fixed(connector, &{SHORT_ID}_mode);
}}

static const struct drm_panel_funcs {SHORT_ID}_panel_funcs = {{
\t.prepare = {SHORT_ID}_prepare,
\t.unprepare = {SHORT_ID}_unprepare,
\t.get_modes = {SHORT_ID}_get_modes,
}};

static int {SHORT_ID}_probe(struct mipi_dsi_device *dsi)
{{
\tstruct device *dev = &dsi->dev;
\tstruct {STRUCT} *ctx;
\tint ret;

\tctx = devm_drm_panel_alloc(dev, struct {STRUCT}, panel,
\t\t\t\t   &{SHORT_ID}_panel_funcs,
\t\t\t\t   DRM_MODE_CONNECTOR_DSI);
\tif (IS_ERR(ctx))
\t\treturn PTR_ERR(ctx);

\tret = devm_regulator_bulk_get_const(dev, ARRAY_SIZE({SHORT_ID}_supplies),
\t\t\t\t\t    {SHORT_ID}_supplies, &ctx->supplies);
\tif (ret < 0)
\t\treturn dev_err_probe(dev, ret, "Failed to get regulators\\n");

\tctx->reset_gpio = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
\tif (IS_ERR(ctx->reset_gpio))
\t\treturn dev_err_probe(dev, PTR_ERR(ctx->reset_gpio),
\t\t\t\t     "Failed to get reset-gpios\\n");

\tctx->dsi = dsi;
\tmipi_dsi_set_drvdata(dsi, ctx);

\tdsi->lanes = 4;
\tdsi->format = MIPI_DSI_FMT_RGB888;
\tdsi->mode_flags = {(' |' + chr(10) + '\t\t\t  ').join(flags)};

\tctx->panel.prepare_prev_first = true;

\tret = drm_panel_of_backlight(&ctx->panel);
\tif (ret)
\t\treturn dev_err_probe(dev, ret, "Failed to get backlight\\n");

\tdrm_panel_add(&ctx->panel);

\tret = mipi_dsi_attach(dsi);
\tif (ret < 0) {{
\t\tdrm_panel_remove(&ctx->panel);
\t\treturn dev_err_probe(dev, ret, "Failed to attach to DSI host\\n");
\t}}

\treturn 0;
}}

static void {SHORT_ID}_remove(struct mipi_dsi_device *dsi)
{{
\tstruct {STRUCT} *ctx = mipi_dsi_get_drvdata(dsi);
\tint ret;

\tret = mipi_dsi_detach(dsi);
\tif (ret < 0)
\t\tdev_err(&dsi->dev, "Failed to detach from DSI host: %d\\n", ret);

\tdrm_panel_remove(&ctx->panel);
}}

static const struct of_device_id {SHORT_ID}_of_match[] = {{
\t{{ .compatible = "{COMPATIBLE}" }},
\t{{ /* sentinel */ }}
}};
MODULE_DEVICE_TABLE(of, {SHORT_ID}_of_match);

static struct mipi_dsi_driver {SHORT_ID}_driver = {{
\t.probe = {SHORT_ID}_probe,
\t.remove = {SHORT_ID}_remove,
\t.driver = {{
\t\t.name = "{DRV_NAME}",
\t\t.of_match_table = {SHORT_ID}_of_match,
\t}},
}};
module_mipi_dsi_driver({SHORT_ID}_driver);

MODULE_AUTHOR("GlocalMe G40 port");
MODULE_DESCRIPTION("DRM driver for chuangwei ili9881c 720p video mode panel");
MODULE_LICENSE("GPL");
'''

os.makedirs(os.path.dirname(OUT), exist_ok=True)
open(OUT, 'w', encoding='utf-8', newline='\n').write(code)
print(f'wrote {OUT} ({len(code)} bytes)')
print(f'on cmds={len(on_cmds)}, off cmds={len(off_cmds)}, reset={reset_pairs}, active_low={reset_active_low}')
print(f'mode clock={mode_clock}')
