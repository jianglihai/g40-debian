// SPDX-License-Identifier: GPL-2.0-only
// Generated for GlocalMe G40 (ili9881p 720p cmd) from vendor DTB overlay fragment@6
// 依据: dtbo.img overlay qcom,mdss_dsi_ili9881p_720p_cmd 节点（2026-12-19 提取）

#ifndef _PANEL_ILI9881P_720P_CMD_H_
#define _PANEL_ILI9881P_720P_CMD_H_

#include <mipi_dsi.h>
#include <panel_display.h>
#include <panel.h>
#include <string.h>

static struct panel_config ili9881p_720p_cmd_panel_data = {
	.panel_node_id = "qcom,mdss_dsi_ili9881p_720p_cmd",
	.panel_controller = "dsi:0:",
	.panel_compatible = "qcom,mdss-dsi-panel",
	.panel_type = 0,
	.panel_destination = "DISPLAY_1",
	.panel_framerate = 60,
	.panel_lp11_init = 1,
	.panel_init_delay = 5000,
};

static struct panel_resolution ili9881p_720p_cmd_panel_res = {
	.panel_width = 720,
	.panel_height = 1280,
	.hfront_porch = 60,
	.hback_porch = 60,
	.hpulse_width = 20,
	.hsync_skew = 0,
	.vfront_porch = 9,
	.vback_porch = 16,
	.vpulse_width = 2,
};

static struct color_info ili9881p_720p_cmd_color = {
	.color_format = 24,
	.color_order = DSI_RGB_SWAP_RGB,
	.underflow_color = 0xff,
};

// on-command: 178 packets
static char ili9881p_720p_cmd_on_cmd_0[] = {
	0x04, 0x00, 0x29, 0xc0, 0xff, 0x98, 0x81, 0x01
};
static char ili9881p_720p_cmd_on_cmd_1[] = {
	0x01, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_2[] = {
	0x02, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_3[] = {
	0x03, 0x56, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_4[] = {
	0x04, 0x13, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_5[] = {
	0x05, 0x13, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_6[] = {
	0x06, 0x0a, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_7[] = {
	0x07, 0x05, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_8[] = {
	0x08, 0x05, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_9[] = {
	0x09, 0x1d, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_10[] = {
	0x0a, 0x01, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_11[] = {
	0x0b, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_12[] = {
	0x0c, 0x3f, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_13[] = {
	0x0d, 0x29, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_14[] = {
	0x0e, 0x29, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_15[] = {
	0x0f, 0x1d, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_16[] = {
	0x10, 0x1d, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_17[] = {
	0x11, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_18[] = {
	0x12, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_19[] = {
	0x13, 0x08, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_20[] = {
	0x14, 0x08, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_21[] = {
	0x15, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_22[] = {
	0x16, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_23[] = {
	0x17, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_24[] = {
	0x18, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_25[] = {
	0x19, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_26[] = {
	0x1a, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_27[] = {
	0x1b, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_28[] = {
	0x1c, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_29[] = {
	0x1d, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_30[] = {
	0x1e, 0x40, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_31[] = {
	0x1f, 0x88, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_32[] = {
	0x20, 0x08, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_33[] = {
	0x21, 0x01, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_34[] = {
	0x22, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_35[] = {
	0x23, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_36[] = {
	0x24, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_37[] = {
	0x25, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_38[] = {
	0x26, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_39[] = {
	0x27, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_40[] = {
	0x28, 0x33, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_41[] = {
	0x29, 0x03, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_42[] = {
	0x2a, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_43[] = {
	0x2b, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_44[] = {
	0x2c, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_45[] = {
	0x2d, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_46[] = {
	0x2e, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_47[] = {
	0x2f, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_48[] = {
	0x30, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_49[] = {
	0x31, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_50[] = {
	0x32, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_51[] = {
	0x33, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_52[] = {
	0x34, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_53[] = {
	0x35, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_54[] = {
	0x36, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_55[] = {
	0x37, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_56[] = {
	0x38, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_57[] = {
	0x39, 0x0f, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_58[] = {
	0x3a, 0x2a, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_59[] = {
	0x3b, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_60[] = {
	0x3c, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_61[] = {
	0x3d, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_62[] = {
	0x3e, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_63[] = {
	0x3f, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_64[] = {
	0x40, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_65[] = {
	0x41, 0xe0, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_66[] = {
	0x42, 0x40, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_67[] = {
	0x43, 0x0f, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_68[] = {
	0x44, 0x11, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_69[] = {
	0x45, 0xa8, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_70[] = {
	0x46, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_71[] = {
	0x47, 0x08, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_72[] = {
	0x48, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_73[] = {
	0x49, 0x01, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_74[] = {
	0x4a, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_75[] = {
	0x4b, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_76[] = {
	0x4c, 0xb2, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_77[] = {
	0x4d, 0x22, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_78[] = {
	0x4e, 0x07, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_79[] = {
	0x4f, 0xf1, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_80[] = {
	0x50, 0x29, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_81[] = {
	0x51, 0x72, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_82[] = {
	0x52, 0x25, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_83[] = {
	0x53, 0xb2, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_84[] = {
	0x54, 0x22, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_85[] = {
	0x55, 0x22, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_86[] = {
	0x56, 0x22, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_87[] = {
	0x57, 0xa2, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_88[] = {
	0x58, 0x22, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_89[] = {
	0x59, 0x06, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_90[] = {
	0x5a, 0xe1, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_91[] = {
	0x5b, 0x28, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_92[] = {
	0x5c, 0x62, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_93[] = {
	0x5d, 0x24, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_94[] = {
	0x5e, 0xa2, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_95[] = {
	0x5f, 0x22, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_96[] = {
	0x60, 0x22, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_97[] = {
	0x61, 0x22, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_98[] = {
	0x62, 0xee, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_99[] = {
	0x63, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_100[] = {
	0x64, 0x0b, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_101[] = {
	0x65, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_102[] = {
	0x66, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_103[] = {
	0x67, 0x0f, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_104[] = {
	0x68, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_105[] = {
	0x69, 0x01, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_106[] = {
	0x6a, 0x07, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_107[] = {
	0x6b, 0x55, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_108[] = {
	0x6c, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_109[] = {
	0x6d, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_110[] = {
	0x6e, 0x5b, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_111[] = {
	0x6f, 0x59, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_112[] = {
	0x70, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_113[] = {
	0x71, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_114[] = {
	0x72, 0x57, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_115[] = {
	0x73, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_116[] = {
	0x74, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_117[] = {
	0x75, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_118[] = {
	0x76, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_119[] = {
	0x77, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_120[] = {
	0x78, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_121[] = {
	0x79, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_122[] = {
	0x7a, 0x0a, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_123[] = {
	0x7b, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_124[] = {
	0x7c, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_125[] = {
	0x7d, 0x0e, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_126[] = {
	0x7e, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_127[] = {
	0x7f, 0x01, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_128[] = {
	0x80, 0x06, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_129[] = {
	0x81, 0x54, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_130[] = {
	0x82, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_131[] = {
	0x83, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_132[] = {
	0x84, 0x5a, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_133[] = {
	0x85, 0x58, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_134[] = {
	0x86, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_135[] = {
	0x87, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_136[] = {
	0x88, 0x56, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_137[] = {
	0x89, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_138[] = {
	0x8a, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_139[] = {
	0x8b, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_140[] = {
	0x8c, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_141[] = {
	0x8d, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_142[] = {
	0x8e, 0x02, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_143[] = {
	0x8f, 0x44, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_144[] = {
	0x90, 0x44, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_145[] = {
	0x04, 0x00, 0x29, 0xc0, 0xff, 0x98, 0x81, 0x02
};
static char ili9881p_720p_cmd_on_cmd_146[] = {
	0x01, 0x50, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_147[] = {
	0x15, 0x10, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_148[] = {
	0x42, 0x01, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_149[] = {
	0x15, 0x00, 0x29, 0xc0, 0x57, 0x00, 0x1a, 0x29, 0x13, 0x17, 0x2b, 0x1f, 0x20, 0x8e, 0x1e, 0x2a, 0x76, 0x1a, 0x17, 0x4b, 0x21, 0x27, 0x45, 0x53, 0x24, 0xff, 0xff, 0xff
};
static char ili9881p_720p_cmd_on_cmd_150[] = {
	0x15, 0x00, 0x29, 0xc0, 0x6b, 0x00, 0x1a, 0x29, 0x13, 0x17, 0x2b, 0x1f, 0x20, 0x8e, 0x1e, 0x2a, 0x76, 0x1a, 0x17, 0x4b, 0x21, 0x27, 0x45, 0x53, 0x24, 0xff, 0xff, 0xff
};
static char ili9881p_720p_cmd_on_cmd_151[] = {
	0x04, 0x00, 0x29, 0xc0, 0xff, 0x98, 0x81, 0x05
};
static char ili9881p_720p_cmd_on_cmd_152[] = {
	0x03, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_153[] = {
	0x04, 0x1e, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_154[] = {
	0x1a, 0x50, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_155[] = {
	0x1b, 0x09, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_156[] = {
	0x1e, 0x11, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_157[] = {
	0x26, 0x0e, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_158[] = {
	0x38, 0xa0, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_159[] = {
	0x4c, 0x11, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_160[] = {
	0x4d, 0x22, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_161[] = {
	0x54, 0x28, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_162[] = {
	0x55, 0x25, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_163[] = {
	0x78, 0x01, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_164[] = {
	0xa9, 0xc0, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_165[] = {
	0xb1, 0x70, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_166[] = {
	0xb2, 0x70, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_167[] = {
	0x04, 0x00, 0x29, 0xc0, 0xff, 0x98, 0x81, 0x06
};
static char ili9881p_720p_cmd_on_cmd_168[] = {
	0x01, 0x03, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_169[] = {
	0x2b, 0x0a, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_170[] = {
	0x04, 0x70, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_171[] = {
	0xc0, 0x7f, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_172[] = {
	0xc1, 0x2a, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_173[] = {
	0x04, 0x00, 0x29, 0xc0, 0xff, 0x98, 0x81, 0x00
};
static char ili9881p_720p_cmd_on_cmd_174[] = {
	0x11, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_175[] = {
	0x29, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_176[] = {
	0x35, 0x00, 0x29, 0x80
};
static char ili9881p_720p_cmd_on_cmd_177[] = {
	0x36, 0x00, 0x05, 0x80
};

static struct mipi_dsi_cmd ili9881p_720p_cmd_on_command[] = {
	{ sizeof(ili9881p_720p_cmd_on_cmd_0), ili9881p_720p_cmd_on_cmd_0, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_1), ili9881p_720p_cmd_on_cmd_1, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_2), ili9881p_720p_cmd_on_cmd_2, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_3), ili9881p_720p_cmd_on_cmd_3, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_4), ili9881p_720p_cmd_on_cmd_4, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_5), ili9881p_720p_cmd_on_cmd_5, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_6), ili9881p_720p_cmd_on_cmd_6, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_7), ili9881p_720p_cmd_on_cmd_7, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_8), ili9881p_720p_cmd_on_cmd_8, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_9), ili9881p_720p_cmd_on_cmd_9, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_10), ili9881p_720p_cmd_on_cmd_10, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_11), ili9881p_720p_cmd_on_cmd_11, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_12), ili9881p_720p_cmd_on_cmd_12, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_13), ili9881p_720p_cmd_on_cmd_13, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_14), ili9881p_720p_cmd_on_cmd_14, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_15), ili9881p_720p_cmd_on_cmd_15, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_16), ili9881p_720p_cmd_on_cmd_16, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_17), ili9881p_720p_cmd_on_cmd_17, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_18), ili9881p_720p_cmd_on_cmd_18, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_19), ili9881p_720p_cmd_on_cmd_19, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_20), ili9881p_720p_cmd_on_cmd_20, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_21), ili9881p_720p_cmd_on_cmd_21, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_22), ili9881p_720p_cmd_on_cmd_22, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_23), ili9881p_720p_cmd_on_cmd_23, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_24), ili9881p_720p_cmd_on_cmd_24, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_25), ili9881p_720p_cmd_on_cmd_25, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_26), ili9881p_720p_cmd_on_cmd_26, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_27), ili9881p_720p_cmd_on_cmd_27, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_28), ili9881p_720p_cmd_on_cmd_28, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_29), ili9881p_720p_cmd_on_cmd_29, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_30), ili9881p_720p_cmd_on_cmd_30, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_31), ili9881p_720p_cmd_on_cmd_31, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_32), ili9881p_720p_cmd_on_cmd_32, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_33), ili9881p_720p_cmd_on_cmd_33, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_34), ili9881p_720p_cmd_on_cmd_34, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_35), ili9881p_720p_cmd_on_cmd_35, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_36), ili9881p_720p_cmd_on_cmd_36, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_37), ili9881p_720p_cmd_on_cmd_37, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_38), ili9881p_720p_cmd_on_cmd_38, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_39), ili9881p_720p_cmd_on_cmd_39, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_40), ili9881p_720p_cmd_on_cmd_40, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_41), ili9881p_720p_cmd_on_cmd_41, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_42), ili9881p_720p_cmd_on_cmd_42, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_43), ili9881p_720p_cmd_on_cmd_43, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_44), ili9881p_720p_cmd_on_cmd_44, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_45), ili9881p_720p_cmd_on_cmd_45, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_46), ili9881p_720p_cmd_on_cmd_46, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_47), ili9881p_720p_cmd_on_cmd_47, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_48), ili9881p_720p_cmd_on_cmd_48, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_49), ili9881p_720p_cmd_on_cmd_49, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_50), ili9881p_720p_cmd_on_cmd_50, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_51), ili9881p_720p_cmd_on_cmd_51, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_52), ili9881p_720p_cmd_on_cmd_52, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_53), ili9881p_720p_cmd_on_cmd_53, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_54), ili9881p_720p_cmd_on_cmd_54, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_55), ili9881p_720p_cmd_on_cmd_55, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_56), ili9881p_720p_cmd_on_cmd_56, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_57), ili9881p_720p_cmd_on_cmd_57, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_58), ili9881p_720p_cmd_on_cmd_58, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_59), ili9881p_720p_cmd_on_cmd_59, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_60), ili9881p_720p_cmd_on_cmd_60, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_61), ili9881p_720p_cmd_on_cmd_61, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_62), ili9881p_720p_cmd_on_cmd_62, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_63), ili9881p_720p_cmd_on_cmd_63, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_64), ili9881p_720p_cmd_on_cmd_64, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_65), ili9881p_720p_cmd_on_cmd_65, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_66), ili9881p_720p_cmd_on_cmd_66, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_67), ili9881p_720p_cmd_on_cmd_67, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_68), ili9881p_720p_cmd_on_cmd_68, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_69), ili9881p_720p_cmd_on_cmd_69, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_70), ili9881p_720p_cmd_on_cmd_70, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_71), ili9881p_720p_cmd_on_cmd_71, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_72), ili9881p_720p_cmd_on_cmd_72, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_73), ili9881p_720p_cmd_on_cmd_73, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_74), ili9881p_720p_cmd_on_cmd_74, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_75), ili9881p_720p_cmd_on_cmd_75, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_76), ili9881p_720p_cmd_on_cmd_76, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_77), ili9881p_720p_cmd_on_cmd_77, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_78), ili9881p_720p_cmd_on_cmd_78, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_79), ili9881p_720p_cmd_on_cmd_79, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_80), ili9881p_720p_cmd_on_cmd_80, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_81), ili9881p_720p_cmd_on_cmd_81, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_82), ili9881p_720p_cmd_on_cmd_82, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_83), ili9881p_720p_cmd_on_cmd_83, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_84), ili9881p_720p_cmd_on_cmd_84, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_85), ili9881p_720p_cmd_on_cmd_85, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_86), ili9881p_720p_cmd_on_cmd_86, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_87), ili9881p_720p_cmd_on_cmd_87, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_88), ili9881p_720p_cmd_on_cmd_88, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_89), ili9881p_720p_cmd_on_cmd_89, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_90), ili9881p_720p_cmd_on_cmd_90, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_91), ili9881p_720p_cmd_on_cmd_91, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_92), ili9881p_720p_cmd_on_cmd_92, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_93), ili9881p_720p_cmd_on_cmd_93, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_94), ili9881p_720p_cmd_on_cmd_94, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_95), ili9881p_720p_cmd_on_cmd_95, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_96), ili9881p_720p_cmd_on_cmd_96, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_97), ili9881p_720p_cmd_on_cmd_97, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_98), ili9881p_720p_cmd_on_cmd_98, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_99), ili9881p_720p_cmd_on_cmd_99, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_100), ili9881p_720p_cmd_on_cmd_100, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_101), ili9881p_720p_cmd_on_cmd_101, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_102), ili9881p_720p_cmd_on_cmd_102, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_103), ili9881p_720p_cmd_on_cmd_103, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_104), ili9881p_720p_cmd_on_cmd_104, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_105), ili9881p_720p_cmd_on_cmd_105, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_106), ili9881p_720p_cmd_on_cmd_106, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_107), ili9881p_720p_cmd_on_cmd_107, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_108), ili9881p_720p_cmd_on_cmd_108, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_109), ili9881p_720p_cmd_on_cmd_109, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_110), ili9881p_720p_cmd_on_cmd_110, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_111), ili9881p_720p_cmd_on_cmd_111, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_112), ili9881p_720p_cmd_on_cmd_112, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_113), ili9881p_720p_cmd_on_cmd_113, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_114), ili9881p_720p_cmd_on_cmd_114, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_115), ili9881p_720p_cmd_on_cmd_115, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_116), ili9881p_720p_cmd_on_cmd_116, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_117), ili9881p_720p_cmd_on_cmd_117, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_118), ili9881p_720p_cmd_on_cmd_118, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_119), ili9881p_720p_cmd_on_cmd_119, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_120), ili9881p_720p_cmd_on_cmd_120, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_121), ili9881p_720p_cmd_on_cmd_121, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_122), ili9881p_720p_cmd_on_cmd_122, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_123), ili9881p_720p_cmd_on_cmd_123, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_124), ili9881p_720p_cmd_on_cmd_124, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_125), ili9881p_720p_cmd_on_cmd_125, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_126), ili9881p_720p_cmd_on_cmd_126, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_127), ili9881p_720p_cmd_on_cmd_127, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_128), ili9881p_720p_cmd_on_cmd_128, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_129), ili9881p_720p_cmd_on_cmd_129, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_130), ili9881p_720p_cmd_on_cmd_130, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_131), ili9881p_720p_cmd_on_cmd_131, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_132), ili9881p_720p_cmd_on_cmd_132, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_133), ili9881p_720p_cmd_on_cmd_133, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_134), ili9881p_720p_cmd_on_cmd_134, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_135), ili9881p_720p_cmd_on_cmd_135, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_136), ili9881p_720p_cmd_on_cmd_136, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_137), ili9881p_720p_cmd_on_cmd_137, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_138), ili9881p_720p_cmd_on_cmd_138, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_139), ili9881p_720p_cmd_on_cmd_139, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_140), ili9881p_720p_cmd_on_cmd_140, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_141), ili9881p_720p_cmd_on_cmd_141, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_142), ili9881p_720p_cmd_on_cmd_142, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_143), ili9881p_720p_cmd_on_cmd_143, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_144), ili9881p_720p_cmd_on_cmd_144, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_145), ili9881p_720p_cmd_on_cmd_145, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_146), ili9881p_720p_cmd_on_cmd_146, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_147), ili9881p_720p_cmd_on_cmd_147, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_148), ili9881p_720p_cmd_on_cmd_148, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_149), ili9881p_720p_cmd_on_cmd_149, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_150), ili9881p_720p_cmd_on_cmd_150, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_151), ili9881p_720p_cmd_on_cmd_151, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_152), ili9881p_720p_cmd_on_cmd_152, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_153), ili9881p_720p_cmd_on_cmd_153, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_154), ili9881p_720p_cmd_on_cmd_154, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_155), ili9881p_720p_cmd_on_cmd_155, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_156), ili9881p_720p_cmd_on_cmd_156, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_157), ili9881p_720p_cmd_on_cmd_157, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_158), ili9881p_720p_cmd_on_cmd_158, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_159), ili9881p_720p_cmd_on_cmd_159, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_160), ili9881p_720p_cmd_on_cmd_160, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_161), ili9881p_720p_cmd_on_cmd_161, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_162), ili9881p_720p_cmd_on_cmd_162, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_163), ili9881p_720p_cmd_on_cmd_163, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_164), ili9881p_720p_cmd_on_cmd_164, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_165), ili9881p_720p_cmd_on_cmd_165, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_166), ili9881p_720p_cmd_on_cmd_166, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_167), ili9881p_720p_cmd_on_cmd_167, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_168), ili9881p_720p_cmd_on_cmd_168, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_169), ili9881p_720p_cmd_on_cmd_169, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_170), ili9881p_720p_cmd_on_cmd_170, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_171), ili9881p_720p_cmd_on_cmd_171, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_172), ili9881p_720p_cmd_on_cmd_172, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_173), ili9881p_720p_cmd_on_cmd_173, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_174), ili9881p_720p_cmd_on_cmd_174, 200 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_175), ili9881p_720p_cmd_on_cmd_175, 22 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_176), ili9881p_720p_cmd_on_cmd_176, 0 },
	{ sizeof(ili9881p_720p_cmd_on_cmd_177), ili9881p_720p_cmd_on_cmd_177, 0 },
};
// off-command: 2 packets
static char ili9881p_720p_cmd_off_cmd_0[] = {
	0x28, 0x00, 0x05, 0x80
};
static char ili9881p_720p_cmd_off_cmd_1[] = {
	0x10, 0x00, 0x05, 0x80
};

static struct mipi_dsi_cmd ili9881p_720p_cmd_off_command[] = {
	{ sizeof(ili9881p_720p_cmd_off_cmd_0), ili9881p_720p_cmd_off_cmd_0, 50 },
	{ sizeof(ili9881p_720p_cmd_off_cmd_1), ili9881p_720p_cmd_off_cmd_1, 120 },
};

static struct command_state ili9881p_720p_cmd_state = {
	.oncommand_state = 0,
	.offcommand_state = 0,
};

static struct commandpanel_info ili9881p_720p_cmd_command_panel = {
	/* Unused, this is a video mode panel */
};

static struct videopanel_info ili9881p_720p_cmd_video_panel = {
	.hsync_pulse = 1,
	.hfp_power_mode = 0,
	.hbp_power_mode = 0,
	.hsa_power_mode = 0,
	.bllp_eof_power_mode = 0,
	.bllp_power_mode = 0,
	.traffic_mode = 2,
	.bllp_eof_power = 0 << 3 | 0 << 0,
};

static struct lane_configuration ili9881p_720p_cmd_lane_config = {
	.dsi_lanes = 4,
	.dsi_lanemap = 0,
	.lane0_state = 1,
	.lane1_state = 1,
	.lane2_state = 1,
	.lane3_state = 1,
	.force_clk_lane_hs = 0,
};

static const uint32_t ili9881p_720p_cmd_timings[] = {
	0x7b, 0x1a, 0x10, 0x00, 0x3c, 0x40, 0x14, 0x1c, 0x15, 0x03, 0x04, 0x00
};

static struct panel_timing ili9881p_720p_cmd_timing_info = {
	.tclk_post = 0x20,
	.tclk_pre = 0x2c,
};

static struct panel_reset_sequence ili9881p_720p_cmd_reset_seq = {
	.pin_state = { 1, 0, 1 },
	.sleep = { 1, 10, 120 },
	.pin_direction = 2,
};

static struct backlight ili9881p_720p_cmd_backlight = {
	.bl_interface_type = BL_PWM,
	.bl_min_level = 1,
	.bl_max_level = 255,
};

static inline void panel_ili9881p_720p_cmd_select(struct panel_struct *panel,
					   struct msm_panel_info *pinfo,
					   struct mdss_dsi_phy_ctrl *phy_db)
{
	panel->paneldata = &ili9881p_720p_cmd_panel_data;
	panel->panelres = &ili9881p_720p_cmd_panel_res;
	panel->color = &ili9881p_720p_cmd_color;
	panel->videopanel = &ili9881p_720p_cmd_video_panel;
	panel->commandpanel = &ili9881p_720p_cmd_command_panel;
	panel->state = &ili9881p_720p_cmd_state;
	panel->laneconfig = &ili9881p_720p_cmd_lane_config;
	panel->paneltiminginfo = &ili9881p_720p_cmd_timing_info;
	panel->panelresetseq = &ili9881p_720p_cmd_reset_seq;
	panel->backlightinfo = &ili9881p_720p_cmd_backlight;
	pinfo->mipi.panel_on_cmds = ili9881p_720p_cmd_on_command;
	pinfo->mipi.panel_off_cmds = ili9881p_720p_cmd_off_command;
	pinfo->mipi.num_of_panel_on_cmds = ARRAY_SIZE(ili9881p_720p_cmd_on_command);
	pinfo->mipi.num_of_panel_off_cmds = ARRAY_SIZE(ili9881p_720p_cmd_off_command);
	memcpy(phy_db->timing, ili9881p_720p_cmd_timings, TIMING_SIZE);
	phy_db->regulator_mode = DSI_PHY_REGULATOR_LDO_MODE;
}

#endif /* _PANEL_ILI9881P_720P_CMD_H_ */