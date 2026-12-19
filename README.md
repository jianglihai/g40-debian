# g40-debian

GlocalMe G40（高通 QM215 / msm8952 家族，QRD board-id 0x01010b）的 Debian 移植构建仓库。

## 内容
- `lk2nd/` — lk2nd 源码（上游快照），已注册 G40 控制设备树
  - `lk2nd/device/dts/msm8952/qm215-glocalme-g40.dts`（msm-id 386 / board-id 0x01010b / ili9881p 720p 面板 / goodix 触摸）
  - 注册点：`lk2nd/device/dts/msm8952/rules.mk` ADTBS
- `port/kernel/qm215-glocalme-g40.dts` — 主内核板级 DTS 草稿（Phase 4 用）

## 构建
- lk2nd：GitHub Actions `build-lk2nd`（ubuntu + gcc-arm-none-eabi）→ artifact `lk2nd-msm8952/lk2nd.img`
- 目标启动链：`boot 分区刷 lk2nd.img` → ext2 找 /extlinux/extlinux.conf → Debian 内核 + rootfs（userdata GPT）

## 烧写注意
- 只先 `fastboot boot lk2nd.img` 验证（不写 flash）；面板识别用 `fastboot oem lk_log`
- 落盘 flash boot 必须在 lk2nd fastboot 里做（原厂 fastboot 的 boot 写入偏移不同）
- 回滚：备份 58 分区镜像 + `restore_android.sh boot|all`

## 设备速查
msm-id 386 (QM215)，board-id 0x0001010b（QRD,1,1），PM8916，2G RAM + 32G eMMC，
panel `qcom,mdss_dsi_ili9881p_720p_cmd`，touch Goodix GT1X @i2c3 0x14，
WiFi wcn36xx（wcn3620），modem mainline 下仅部分可用。
