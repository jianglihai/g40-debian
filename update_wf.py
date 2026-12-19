# -*- coding: utf-8 -*-
# workflow: 加面板生成步骤 + LK2ND_DISPLAY，去掉过时 debug 步骤
p = r'F:/G40编译debian项目/build/g40-debian/.github/workflows/build-lk2nd.yml'
s = open(p, 'rb').read().decode()

i = s.find('      - name: Debug script perms')
j = s.find('      - name: Build lk2nd-msm8952')
assert i >= 0 and j > i, 'anchors missing'
s = s[:i] + s[j:]

old = '          set -o pipefail && make TOOLCHAIN_PREFIX=arm-none-eabi- lk2nd-msm8952 -j"$(nproc)" 2>&1 | tee build.log'
new = '''          chmod +x lk2nd/scripts/*.sh lk2nd/scripts/dtbTool lk2nd/scripts/mkbootimg 2>/dev/null || true
          ./lk2nd/scripts/dtbTool --help 2>&1 | head -2 || true
          set -o pipefail && make TOOLCHAIN_PREFIX=arm-none-eabi- LK2ND_DISPLAY=ili9881p_720p_cmd lk2nd-msm8952 -j"$(nproc)" 2>&1 | tee build.log'''
assert old in s, 'make line missing'
s = s.replace(old, new, 1)

gen = '''      - name: Generate ili9881p panel driver
        run: |
          pip3 install pylibfdt
          cd panelgen
          python3 lmdpdg.py ../port/g40_panel.dtb
          cp ili9881p_720p_cmd/lk_panel_ili9881p_720p_cmd.h ../lk2nd/lk2nd/display/panel/generated/
          ls -la ../lk2nd/lk2nd/display/panel/generated/lk_panel_ili9881p*

      - name: Build lk2nd-msm8952'''
s = s.replace('      - name: Build lk2nd-msm8952', gen, 1)
open(p, 'wb').write(s.encode())
print('workflow updated')
