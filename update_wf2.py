# -*- coding: utf-8 -*-
p = r'F:/G40编译debian项目/build/g40-debian/.github/workflows/build-lk2nd.yml'
s = open(p, 'rb').read().decode()
i = s.find('      - name: Generate ili9881p panel driver')
j = s.find('      - name: Build lk2nd-msm8952')
assert i >= 0 and j > i, 'anchors missing'
s = s[:i] + s[j:]
open(p, 'wb').write(s.encode())
print('generation step removed (header committed in-repo)')
