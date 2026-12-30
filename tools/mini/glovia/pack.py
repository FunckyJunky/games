"""pack.py <bake folder> <erroroffline> <sketch>: hut_data.h (the baked room; big, not in the repository) and glovia_body.h (her own drawing code, word for word)."""
import sys, re, json, struct, numpy as np
from PIL import Image
O, E, OUT = sys.argv[1:]; RW, RH, UI = 886, 202, 8
H = ['// made by tools/mini/glovia/bake.sh, don\'t change', '#pragma once', '#include <stdint.h>']
def arr(n, b, t='uint8_t'):
    b = np.asarray(b).reshape(-1); H.append(f'static const {t} {n}[{len(b)}] = {{' + ','.join(map(str, b.tolist())) + '};'); return b.nbytes
total = 0
A = {k: np.fromfile(f'{O}/{k}.raw', np.uint8).reshape(24, RH, RW, 3) for k in ('00', '01', '02', '10', '11', '12')}
def runs(want, base):   # y, x, length, then the pixels: what is not as in base
    o = bytearray()
    for y in range(RH):
        xs = np.nonzero(want[y] != base[y])[0]
        i = 0
        while i < len(xs):
            j = i
            while j + 1 < len(xs) and xs[j + 1] - xs[j] <= 4 and xs[j + 1] - xs[i] < 250: j += 1
            a, b = int(xs[i]), int(xs[j]) + 1; o += struct.pack('<BHB', y, a, b - a) + want[y, a:b].tobytes(); i = j + 1
    return bytes(o + b'\xff')
for l in range(3):
    a, b = A[f'1{l}'], A[f'0{l}']                                 # 1 = an ordinary day, 0 = the feast days of December
    px = np.concatenate([a[0].reshape(-1, 3), b[0].reshape(-1, 3), np.repeat(a[1:, 80:170, 290:365].reshape(-1, 3)[::6], 1, 0), b[::4, :, 700:].reshape(-1, 3)[::5]])
    pal = np.array(Image.fromarray(px.reshape(1, -1, 3)).quantize(256 - UI, Image.Quantize.MAXCOVERAGE if 0 else Image.Quantize.MEDIANCUT, kmeans=3).getpalette()[:(256 - UI) * 3]).reshape(-1, 3)
    if len(pal) < 256 - UI: pal = np.vstack([pal, np.zeros((256 - UI - len(pal), 3), int)])
    W = np.array([3, 6, 2])
    def near(c):
        u, inv = np.unique(c.reshape(-1, 3), axis=0, return_inverse=True); r = np.empty(len(u), np.uint8)
        for i in range(0, len(u), 512): r[i:i + 512] = ((((u[i:i + 512, None].astype(int) - pal[None]) ** 2) * W).sum(2)).argmin(1) + UI
        return r[inv].reshape(c.shape[:-1])
    ia, ib = near(a), near(b)
    err = np.abs(pal[ia[0].astype(int) - UI] - a[0]).mean()
    total += arr(f'HUT_PAL{l}', pal.reshape(-1)); total += arr(f'HUT_ROOM{l}', ia[0])
    g = np.stack(np.meshgrid(*[np.arange(32) * 8 + 4] * 3, indexing='ij'), -1); total += arr(f'HUT_LUT{l}', near(g))
    total += arr(f'HUT_LUM{l}', np.fromfile(f'{O}/1{l}.lum', np.uint8))
    total += arr(f'HUT_FEAST{l}', np.frombuffer(runs(ib[0], ia[0]), np.uint8))
    for s, x in ((0, ia), (1, ib)):
        fr = [runs(x[k], x[0]) for k in range(24)]; at = np.cumsum([0] + [len(f) for f in fr[:-1]]).astype(np.uint32)
        total += arr(f'HUT_MOVE{l}{s}', np.frombuffer(b''.join(fr), np.uint8)) + arr(f'HUT_AT{l}{s}', at, 'uint32_t')
    print('light', l, 'mean error', round(float(err), 2))
for n in ('PAL', 'ROOM', 'LUT', 'LUM', 'FEAST'): H.append(f'static const uint8_t* const HUT_{n}[3] = {{HUT_{n}0, HUT_{n}1, HUT_{n}2}};')
H.append('static const uint8_t* const HUT_MOVE[3][2] = {{HUT_MOVE00, HUT_MOVE01}, {HUT_MOVE10, HUT_MOVE11}, {HUT_MOVE20, HUT_MOVE21}};')
H.append('static const uint32_t* const HUT_AT[3][2] = {{HUT_AT00, HUT_AT01}, {HUT_AT10, HUT_AT11}, {HUT_AT20, HUT_AT21}};')
q = json.load(open(E + '/assets/klets.json'))['q']; c = lambda s: json.dumps(re.sub(r'\s*\[[^\]]*\]\s*', ' ', s).strip().replace('  ', ' '), ensure_ascii=False)
H.append('struct Klets { const char *v, *j, *n; uint8_t s, rust, doe; const char *als, *aj, *an; int8_t nj, nn; };\nstatic const Klets KLETS[] = {')
for x in q: H.append('  {%s, %s, %s, %d, %d, %d, "%s", "%s", "%s", %d, %d},' % (c(x['v'][1]), c(x['j'][1]), c(x['n'][1]), x['s'], x.get('rust', 1), x.get('doe', 0), x.get('als', ''), x.get('aj', ''), x.get('an', ''), x.get('na_j', -1), x.get('na_n', -1)))
H.append('};\nstatic const int NKLETS = %d;' % len(q)); open(OUT + '/hut_data.h', 'w').write('\n'.join(H) + '\n'); print('data', round(total / 1e6, 2), 'MB')
# her own code
s = open(E + '/app.c').read()
def cut(start, end):
    assert s.count(start) == 1, (start, s.count(start)); i = s.index(start); return s[i:s.index(end, i)]
B = ['// Glovia and her cat, word for word out of tools/erroroffline/app.c (tools/mini/glovia/pack.py). Her look is not to be changed here.', '#pragma once',
     cut('static u32 dk(u32 c,float k)', '\n'), cut('static u32 mix(u32 a,u32 b,float t)', '\n'), cut('static u32 sp[72][72]', 'static void blit('),
     cut('static void note(float x', '/* the ginger cat'), 'static void lq(int x,int y,u32 c);static const int katl=1;', cut('static void cat(int x,int y,int dir,int pose,float t){', 'static void heart('),
     cut('static void heart(int x,int y,u32 c){static', '\n')]
z = open(E + '/cosy.h').read(); C = [B[0].replace('app.c', 'cosy.h'), '#pragma once']   # how she settles down by the fire and on the sofa
i = z.index('static int kant_=0'); C.append(z[i:z.index('#ifdef ONLINE', i)] + 'static void droom(int,int){}\nstatic void verbeeld(int,int){}')
i = z.index('static int cozk=0'); C.append(z[i:z.index('static void cozypick', i)]); C.append(z[z.index('/* her sprite on its side'):])
open(OUT + '/glovia_body.h', 'w').write('\n'.join(B) + '\n'); open(OUT + '/glovia_cosy.h', 'w').write('\n'.join(C) + '\n')
