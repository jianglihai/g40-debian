# -*- coding: utf-8 -*-
# 在 lk2nd msm8952 rules.mk 的 ADTBS 注册 G40 的 dtb
p = r'F:/G40编译debian项目/build/g40-debian/lk2nd/lk2nd/device/dts/msm8952/rules.mk'
s = open(p, 'rb').read().decode()
anchor = "\t$(LOCAL_DIR)/msm8956-xiaomi-hydrogen.dtb \\"
assert anchor in s, 'anchor missing'
add = anchor + "\n\t$(LOCAL_DIR)/qm215-glocalme-g40.dtb \\"
s = s.replace(anchor, add, 1)
open(p, 'wb').write(s.encode())
print('ADTBS registered')
