#!/usr/bin/env python3
"""lookup.py: search the built TOLK-CUBE files the way the cube does (a check of build_tolk.py's output).
  python3 tools/tolk/lookup.py soldaat            prefix search, then the best entry in full
  python3 tools/tolk/lookup.py --id 1234          one entry
Reads $TOLK_OUT (default public/tolk/data)."""
import os, sys, struct, bisect
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from build_tolk import norm, OUT
D = os.environ.get('TOLK_OUT', OUT)
KIND = 'NL UA EN MIL PHR SWR'.split()

import zlib
def read_dir():
    b = open(os.path.join(D, 'idx.dir'), 'rb').read(); keys = []; pos = []; i = 0
    while i < len(b):
        p, cl, n = struct.unpack('<IHB', b[i:i + 7]); keys.append(b[i + 7:i + 7 + n]); pos.append((p, cl)); i += 7 + n
    return keys, pos
DIR, DPOS = read_dir()
def block(n):
    p, cl = DPOS[n]
    with open(os.path.join(D, 'idx%d.dat' % (p >> 24)), 'rb') as f:
        f.seek(p & 0xFFFFFF); return zlib.decompress(f.read(cl))
def recs(b):
    i = 0
    while i < len(b) and b[i]:
        n = b[i]; k = b[i + 1:i + 1 + n]; e = int.from_bytes(b[i + 1 + n:i + 4 + n], 'little')
        yield k, e, b[i + 4 + n], b[i + 5 + n]; i += 6 + n
CHK = [struct.unpack('<IIHH', x) for x in iter(lambda f=open(os.path.join(D, 'ent.chk'), 'rb'): f.read(12), b'')]
def search(q, maxn=300):
    q = norm(q).encode(); out = []
    bi = max(0, bisect.bisect_left(DIR, q) - 1)
    while bi < len(DIR) and len(out) < maxn:
        done = False
        for k, e, fl, sc in recs(block(bi)):
            if k < q: continue
            if not k.startswith(q): done = True; break
            out.append((k.decode(), e, fl, sc))
        if done: break
        bi += 1
    return out
def entry(i):
    c = bisect.bisect_right([x[0] for x in CHK], i) - 1
    first, p, cl, ul = CHK[c]
    with open(os.path.join(D, 'ent%d.dat' % (p >> 24)), 'rb') as f:
        f.seek(p & 0xFFFFFF); raw = zlib.decompress(f.read(cl))
    o = 0
    for _ in range(i - first): o += 2 + struct.unpack('<H', raw[o:o + 2])[0]
    n = struct.unpack('<H', raw[o:o + 2])[0]; return raw[o + 2:o + 2 + n].decode()
def rank(res, q):
    q = norm(q); seen = {}
    for k, e, fl, sc in res:
        r = (k == q) * 1000 + sc - (fl & 8) * 4 - len(k) * 2
        if e not in seen or seen[e][0] < r: seen[e] = (r, k, fl)
    return sorted(((r, e, k, fl) for e, (r, k, fl) in seen.items()), reverse=True)
if __name__ == '__main__':
    if sys.argv[1] == '--id': print(entry(int(sys.argv[2]))); sys.exit()
    q = ' '.join(sys.argv[1:]); res = rank(search(q), q)
    for r, e, k, fl in res[:10]:
        head = entry(e).split('\n')[0].split('\t')
        print('%4d %-4s %-22s %-24s %s' % (r, KIND[fl & 7] + ('*' if fl & 8 else ''), k, head[1][:24], head[2][:60]))
    if res: print('-' * 70); print(entry(res[0][1]))
