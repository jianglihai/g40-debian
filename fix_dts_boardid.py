# -*- coding: utf-8 -*-
# G40 lk2nd DTS：删除 qcom,board-id 列表（与原厂内核 DTB 一致，靠 msm-id 匹配）
# 依据：aboot dev_tree.c 对 board-id 做 variant/subtype 精确匹配，与设备 SMEM 实际值
# 对不上即 NONE_MATCH → "dtb not found"；原厂 boot.img 的内核 DTB 只有 msm-id=386。
p = r'F:/G40编译debian项目/build/g40-debian/lk2nd/lk2nd/device/dts/msm8952/qm215-glocalme-g40.dts'
s = open(p, 'rb').read().decode()
i = s.find('\tqcom,board-id = <QCOM_BOARD_ID(QRD, 1, 1) 0>,')
j = s.find('\t\t\t<QCOM_BOARD_ID(QRD, 1, 0) 7>;')
assert i >= 0 and j > i, 'board-id block not found'
block = s[i:j + len('\t\t\t<QCOM_BOARD_ID(QRD, 1, 0) 7>;')]
note = ('\t/* qcom,board-id 故意不设：设备 SMEM board-id 未确认，设了反而被 aboot\n'
        '\t * 的 variant/subtype 精确匹配拒掉（2026-12-19 实测 "dtb not found"）。\n'
        '\t * 原厂内核 DTB 同样没有 board-id，aboot 按 qcom,msm-id=<QCOM_ID_QM215 0> 选中。\n'
        '\t */')
s = s.replace(block, note, 1)
open(p, 'wb').write(s.encode())
print('board-id removed, replaced with note')
