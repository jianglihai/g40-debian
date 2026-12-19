# -*- coding: utf-8 -*-
# 修 rules.mk + debug.c 挂钩（避开 bash 展开）
p = r'F:/G40编译debian项目/build/g40-debian/lk2nd/lk2nd/ramoops/rules.mk'
s = open(p, 'rb').read().decode()
# 清掉损坏行，重建
lines = [l for l in s.split('\n') if 'pconsole' not in l and 'ramoops.o' not in l]
# 找 OBJS += 行
out = []
for l in lines:
    out.append(l)
    if l.strip().startswith('OBJS +='):
        out.append('\t$(LOCAL_DIR)/ramoops.o \\')
        out.append('\t$(LOCAL_DIR)/pconsole.o \\')
open(p, 'wb').write('\n'.join(out).encode())
print(open(p).read())

p2 = r'F:/G40编译debian项目/build/g40-debian/lk2nd/platform/msm_shared/debug.c'
s2 = open(p2, 'rb').read().decode()
if 'lk2nd_pconsole_putc' not in s2:
    old = 'void _dputc(char c)\n{\n'
    assert old in s2, 'anchor missing'
    hook = '\t{\n\t\textern void lk2nd_pconsole_putc(char c);\n\t\tlk2nd_pconsole_putc(c);\n\t}\n'
    s2 = s2.replace(old, old + hook, 1)
    open(p2, 'wb').write(s2.encode())
    print('debug.c hooked')
else:
    print('already hooked')
