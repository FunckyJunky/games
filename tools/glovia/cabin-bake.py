# cabin-bake.py <folder> <gi.bin>: follows rays from a grid of points through the cabin. For every lamp apart: how much light arrives, and from where, after three bounces. Called by cabin-bake.cjs
import sys, json, numpy as np
from embreex import rtcore_scene as rs; from embreex.mesh_construction import TriangleMesh
d, out = sys.argv[1:3]; I = json.load(open(d + '/info.json')); P = np.fromfile(d + '/pos', 'f4').reshape(-1, 3, 3); C = np.fromfile(d + '/col', 'f4').reshape(-1, 3)
nr = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); ar = np.linalg.norm(nr, axis=1); k = ar > 1e-10; P, C, nr = P[k], C[k], nr[k] / ar[k][:, None]; S = rs.EmbreeScene(); TriangleMesh(S, P); print(len(P), 'triangles', flush=True)
N, MIN, SIZE = np.array(I['N']), np.array(I['MIN']), np.array(I['SIZE']); cell = SIZE / N; TOT = int(N.prod()); RAYS = 1024
i = np.arange(TOT); at = np.stack([i % N[0], i // N[0] % N[1], i // (N[0] * N[1])], 1); X = MIN + (at + .5) * cell
q = np.arange(RAYS) + .5; ph = np.arccos(1 - 2 * q / RAYS); th = np.pi * (1 + 5 ** .5) * q; D = np.stack([np.cos(th) * np.sin(ph), np.cos(ph), np.sin(th) * np.sin(ph)], 1).astype('f4')
def hits(o, v): r = S.run(o.astype('f4'), v.astype('f4'), output=True); return r['primID'], r['tfar']
def open_(a, v, far): return S.run(a.astype('f4'), v.astype('f4'), np.minimum(far, 1e6).astype('f4'), query='OCCLUDED') == -1
O = np.repeat(X, RAYS, 0); V = np.tile(D, (TOT, 1)); prim, t = hits(O, V); H = prim >= 0; pr = prim[H]; hp = O[H] + V[H] * t[H][:, None]; n = nr[pr]; back = (n * V[H]).sum(1) > 0; n = np.where(back[:, None], -n, n); hp = hp + n * .012; alb = C[pr]
bk = np.zeros(TOT * RAYS, bool); bk[H] = back; bad = bk.reshape(TOT, RAYS).mean(1) > .3; print(H.mean().round(2), 'of the rays hit;', bad.sum(), 'points are inside something', flush=True)
def point(l, pos, share=1):
    v = np.array(pos) - hp; r = np.linalg.norm(v, axis=1); v /= r[:, None]; c = (v * n).sum(1); e = np.maximum(c, 0) * np.maximum(r, .01) ** -l['dec'] * np.clip(1 - (r / l['cut']) ** 4, 0, 1) ** 2 * share; g = e > 1e-5; o = np.zeros(len(e), bool); o[g] = open_(hp[g], v[g], r[g] - .06); return np.minimum(e * o, 12)
def direct(k):
    if k == 'sky': return np.zeros(len(hp))
    if k == 'sun': s = np.array(I['sun'], float); s /= np.linalg.norm(s); c = (n * s).sum(1); g = c > 0; o = np.zeros(len(c), bool); o[g] = open_(hp[g], np.tile(s, (g.sum(), 1)), np.full(g.sum(), 60.)); return c * o
    if k == 'str': B = I['str']['bulbs']; return sum(point(I['str'], [b[0], b[1] - .03, b[2]], 2 / len(B)) for b in B)
    return point(I[k], I[k]['at'])
def look(F, p, m):   # the stored light at a place, from the eight points around it
    a = np.clip((p + m * .2 - MIN) / cell - .5, 0, N - 1.001); lo = a.astype(int); f = a - lo; r = 0
    for x in (0, 1):
        for y in (0, 1):
            for z in (0, 1):
                j = np.minimum(lo + [x, y, z], N - 1); w = np.prod(np.where([x, y, z], f, 1 - f), 1); r = r + F[:, j[:, 0] + N[0] * (j[:, 1] + N[1] * j[:, 2])] * w[None, :, None]
    return np.maximum(r[:, :, 0] + (r[:, :, 1:] * m[None]).sum(2), 0).T
def mend(F):   # a point inside a wall or a pillow takes the light of its neighbours
    ok = ~bad; F = F.copy(); F[:, bad] = 0
    while not ok.all():
        G = F.copy(); K = ok.copy()
        for j in np.where(~ok)[0]:
            w = np.where(ok & (np.abs(at - at[j]).max(1) <= 1))[0]
            if len(w): G[:, j] = F[:, w].mean(1); K[j] = True
        F, ok = G, K
    return F
inside = np.all((hp > MIN - .15) & (hp < MIN + SIZE + .15), 1); res = []
for l in I['LAMPS']:
    e = direct(l); F = np.zeros((3, TOT, 4))
    for b in range(3):
        L = np.zeros((TOT * RAYS, 3)); ind = look(F, hp, n) if b else 0; irr = e[:, None] + ind
        if l == 'sky': L[~H] = 1 / np.pi; irr = irr * inside[:, None] + (~inside[:, None]) * .5
        L[H] = alb / np.pi * irr; L = L.reshape(TOT, RAYS, 3) * (4 * np.pi / RAYS); F = np.stack([np.concatenate([L[:, :, c].sum(1)[:, None] * .25, (L[:, :, c] @ D) * .5], 1) for c in range(3)]); F = mend(F)
    print(l, 'mean', F[:, :, 0].mean(1).round(3), 'max', F[:, :, 0].max().round(2), flush=True); res.append(F)
np.array(res).astype('f2').tofile(out)
