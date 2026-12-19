# dotpack.py <dot carts> <out dir>: the DOT games for the one DOT Games OPK (dotgames.opk). Each game gets a pause
# menu item "all dot games" (slot 5) that loads dotgames.p8, the list, again.
import os, sys
src, dst = sys.argv[1], sys.argv[2]
add = '''
-->8
-- dot games collection: back
-- to the list from the pause
-- menu (added when packed)
dg_init=_init
function _init()
 dg_init()
 menuitem(5,"all dot games",function() load"dotgames.p8" end)
end
'''
os.makedirs(dst, exist_ok=True)
for f in sorted(os.listdir(src)):
    if not (f.startswith('dot') and f.endswith('.p8')): continue
    s = open(os.path.join(src, f), encoding='utf8').read()
    if f != 'dotgames.p8' and 'dg_init' not in s:
        head, sep, rest = s.partition('__lua__\n')
        lines = rest.split('\n')
        i = next((k for k, l in enumerate(lines) if l.startswith('__') and l.rstrip().endswith('__')), len(lines))
        lua = '\n'.join(lines[:i]).rstrip('\n') + '\n' + add
        s = head + sep + lua + ('\n' + '\n'.join(lines[i:]) if i < len(lines) else '')
    open(os.path.join(dst, f), 'w', encoding='utf8').write(s)
    print(f)
