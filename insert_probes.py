# -*- coding: utf-8 -*-
p = r'F:/G40编译debian项目/build/g40-debian/lk2nd/kernel/main.c'
s = open(p, 'rb').read().decode().replace('\r\n', '\n')
assert 'void kmain(void)' in s

helper = '\nextern void lk2nd_pconsole_putc(char c);\n#define LK2ND_PROBE(c) lk2nd_pconsole_putc(c)\n'
s = s.replace('#include <target.h>\n', '#include <target.h>\n' + helper, 1)

pairs = [
    ('\tthread_init_early();\n', '\tLK2ND_PROBE(\'A\');\n\tthread_init_early();\n\tLK2ND_PROBE(\'B\');\n'),
    ('\tarch_early_init();\n', '\tLK2ND_PROBE(\'C\');\n\tarch_early_init();\n\tLK2ND_PROBE(\'D\');\n'),
    ('\tplatform_early_init();\n', '\tLK2ND_PROBE(\'E\');\n\tplatform_early_init();\n\tLK2ND_PROBE(\'F\');\n'),
    ('\ttarget_early_init();\n', '\tLK2ND_PROBE(\'H\');\n\ttarget_early_init();\n\tLK2ND_PROBE(\'I\');\n'),
    ('\tdebug_init();\n', '\tLK2ND_PROBE(\'J\');\n\tdebug_init();\n\tLK2ND_PROBE(\'K\');\n'),
    ('\tdprintf(INFO, "welcome to lk\\n\\n");\n', '\tLK2ND_PROBE(\'L\');\n\tdprintf(INFO, "welcome to lk\\n\\n");\n\tLK2ND_PROBE(\'M\');\n'),
]
for old, new in pairs:
    assert old in s, old
    s = s.replace(old, new, 1)
open(p, 'wb').write(s.encode())
print('probes A-M inserted')
