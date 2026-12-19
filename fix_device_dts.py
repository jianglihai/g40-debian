# -*- coding: utf-8 -*-
# 从上游 lk2nd 补齐 repo 根 lk2nd/device/dts/（构建真正使用的目录）
# symlink 实体化：include/dt-bindings ← 本地 lk2nd/include/dt-bindings
# 然后：G40 DTS 注册进正确位置的 rules.mk；撤掉 lk2nd/lk2nd/device/dts 的误改动
import subprocess, json, os, shutil

REPO = 'F:/G40编译debian项目/build/g40-debian'
L = REPO + '/lk2nd'
os.chdir(REPO)

def gh_api(url):
    r = subprocess.run(['gh', 'api', url], capture_output=True, text=True, timeout=60)
    assert r.returncode == 0, r.stderr[:200]
    return json.loads(r.stdout)

tree = gh_api('repos/msm8916-mainline/lk2nd/git/trees/main?recursive=1')['tree']
prefix = 'lk2nd/device/dts/'
targets = [t for t in tree if t['path'].startswith(prefix) and t['type'] in ('blob', 'symlink')]
print('上游 lk2nd/device/dts/ 下条目:', len(targets))

done, skipped = 0, []
for t in targets:
    rel = t['path'][len(prefix):]
    dst = os.path.join(L, 'device', 'dts', rel.replace('/', os.sep))
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    if t['type'] == 'symlink':
        # include/dt-bindings → 实体拷贝本地 lk2nd/include/dt-bindings
        src = os.path.join(L, 'include', 'dt-bindings')
        if os.path.exists(dst) and os.path.isdir(dst):
            continue
        if os.path.islink(dst) or os.path.exists(dst):
            os.remove(dst)
        shutil.copytree(src, dst)
        skipped.append(rel + ' (实体化自 include/dt-bindings)')
        continue
    raw = subprocess.run(['curl', '-sL', '--max-time', '60',
                          'https://raw.githubusercontent.com/msm8916-mainline/lk2nd/main/' + t['path']],
                         capture_output=True, timeout=90)
    content = raw.stdout.replace(b'\r\n', b'\n')
    open(dst, 'wb').write(content)
    done += 1
print(f'下载 {done} 个文件，实体化 {len(skipped)} 个 symlink')
for x in skipped: print(' ', x)

# 注册 G40 DTS 到正确位置的 rules.mk
rmk = os.path.join(L, 'device', 'dts', 'msm8952', 'rules.mk')
s = open(rmk, 'rb').read().decode()
anchor = "\t$(LOCAL_DIR)/msm8956-xiaomi-hydrogen.dtb \\"
assert anchor in s, 'anchor missing'
if 'qm215-glocalme-g40.dtb' not in s:
    s = s.replace(anchor, anchor + "\n\t$(LOCAL_DIR)/qm215-glocalme-g40.dtb \\", 1)
    open(rmk, 'wb').write(s.encode())
    print('ADTBS registered in lk2nd/device/dts/msm8952/rules.mk')
else:
    print('already registered')
