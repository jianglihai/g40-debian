# -*- coding: utf-8 -*-
# 测试构建：ADTBS 只留 G40 dtb，其余注释掉
p = r'F:/G40编译debian项目/build/g40-debian/lk2nd/lk2nd/device/dts/msm8952/rules.mk'
s = open(p, 'rb').read().decode()
lines = s.split('\n')
out = []
in_adtbs = False
CONT = '\\'
for ln in lines:
    if 'ADTBS +=' in ln:
        in_adtbs = True
        out.append(ln)
        continue
    if in_adtbs:
        stripped = ln.strip()
        if 'qm215-glocalme-g40.dtb' in ln:
            out.append(ln)
            continue
        if stripped.startswith('#'):
            out.append(ln)
            continue
        if stripped.endswith(CONT):
            out.append('# test-build: ' + ln)
            continue
        # ADTBS 列表结束行（最后一个 .dtb 无续行符，或空行）
        if stripped.endswith('.dtb'):
            out.append('# test-build: ' + ln)
            in_adtbs = False
            continue
        if not stripped:
            in_adtbs = False
            out.append(ln)
            continue
        out.append('# test-build: ' + ln)
        continue
    out.append(ln)
open(p, 'wb').write('\n'.join(out).encode())
print('ADTBS reduced to G40 only')
