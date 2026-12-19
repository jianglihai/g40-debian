# -*- coding: utf-8 -*-
p = r'F:/G40编译debian项目/build/g40-debian/lk2nd/lk2nd/device/dts/msm8952/qm215-glocalme-g40.dts'
data = open(p, 'rb').read()
# 宽松匹配：行首任意空白 + qcom,msm-id 行
lines = data.split(b'\n')
out = []
removed = False
for ln in lines:
    if b'qcom,msm-id' in ln and b'QCOM_ID_QM215' in ln and b'*' not in ln:
        removed = True
        if not any(b'\xe4\xb8\x8d\xe8\xae\xbe' in x for x in out):
            note = ('\t/* 不设 qcom,msm-id/board-id/pmic-id：原厂 aboot 对无 id 属性的 DTB 走\n'
                    '\t * 默认接受（原厂 boot.img 的 173B 骨架 DTB 即如此），而带 id 属性会触发\n'
                    '\t * 与 SMEM 的严格匹配并被拒（实测 "dtb not found"）。lk2nd 运行不依赖这些。 */').encode()
            out.append(note)
        continue
    out.append(ln)
assert removed, 'msm-id line not found'
open(p, 'wb').write(b'\n'.join(out))
print('msm-id removed OK')
