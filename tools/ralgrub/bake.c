/* bake.c - runs on the PC only.  A small path tracer: every house once, from above, as light that never moves.  Light comes in layers, so the game can turn each lamp on and off and let
 * the rockets shine through the windows: still light (moon through the windows, sky, what the walls give back), rocket light, and one layer for each lamp.
 * Out: houses.bin.  Use: bake OUT [first] [last] [quality]                                                                                                           */
#include <stdio.h>
#include <math.h>
#include <pthread.h>
#include "gfx.h"
#include "geo.h"
#include "houses.h"
typedef struct { float x, y, z; } V;
static inline V v(float x, float y, float z) { V a = { x, y, z }; return a; }
static inline V add(V a, V b) { return v(a.x + b.x, a.y + b.y, a.z + b.z); } static inline V mul(V a, float k) { return v(a.x * k, a.y * k, a.z * k); } static inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; } static inline V sub(V a, V b) { return v(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline V nrmz(V a) { return mul(a, 1 / sqrtf(dot(a, a) + 1e-12f)); } static inline V mulv(V a, V b) { return v(a.x * b.x, a.y * b.y, a.z * b.z); }
static __thread uint32_t rs; static inline float R(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (rs >> 8) * (1.f / 16777216.f); }
/* ---- tree of boxes ---- */
typedef struct { float lo[3], hi[3]; int l, r, a, n; } Nd; static Nd nd[2048]; static int nn, ord[900]; static float plo[900][3], phi[900][3];
static void pb(int i) { Prim *p = &HS.p[i]; float e[3]; if (p->type == P_BOX) { float c = absf(p->k), s = absf(p->s); if (p->mat == MA_PICT) { c = 1; s = 0; } e[0] = p->a * c + p->b * s; e[1] = p->a * s + p->b * c; e[2] = p->c; } else if (p->type == P_ELL) { e[0] = p->a; e[1] = p->b; e[2] = p->c; } else { e[0] = e[1] = maxf(p->a, p->b); e[2] = p->c / 2; } plo[i][0] = p->x - e[0]; phi[i][0] = p->x + e[0]; plo[i][1] = p->y - e[1]; phi[i][1] = p->y + e[1]; plo[i][2] = (p->type == P_CYL ? p->z : p->z - e[2]); phi[i][2] = (p->type == P_CYL ? p->z + p->c : p->z + e[2]); }
static int build(int a, int n)
{
    int id = nn++, i, k, ax = 0; Nd *q = &nd[id]; float best = -1; for (k = 0; k < 3; k++) { q->lo[k] = 1e9f; q->hi[k] = -1e9f; } for (i = a; i < a + n; i++) for (k = 0; k < 3; k++) { q->lo[k] = minf(q->lo[k], plo[ord[i]][k] - .001f); q->hi[k] = maxf(q->hi[k], phi[ord[i]][k] + .001f); } q->a = a; q->n = n; q->l = q->r = -1; if (n <= 3) return id;
    for (k = 0; k < 3; k++) { float lo = 1e9f, hi = -1e9f; for (i = a; i < a + n; i++) { float c = plo[ord[i]][k] + phi[ord[i]][k]; lo = minf(lo, c); hi = maxf(hi, c); } if (hi - lo > best) { best = hi - lo; ax = k; } }
    for (i = a + 1; i < a + n; i++) { int t = ord[i], j = i; float c = plo[t][ax] + phi[t][ax]; while (j > a && plo[ord[j - 1]][ax] + phi[ord[j - 1]][ax] > c) { ord[j] = ord[j - 1]; j--; } ord[j] = t; } { int l = build(a, n / 2), r = build(a + n / 2, n - n / 2); nd[id].l = l; nd[id].r = r; nd[id].n = 0; } return id;
}
typedef struct { float t; int i; V n; } Hit;
static int isect(const Prim *p, V o, V d, float *t, V *n)
{
    float ox = o.x - p->x, oy = o.y - p->y, oz = o.z - p->z;
    if (p->type == P_BOX) { float k = p->k, s = p->mat == MA_PICT ? 0 : p->s, ax = ox * k + oy * s, ay = -ox * s + oy * k, dx = d.x * k + d.y * s, dy = -d.x * s + d.y * k, t0 = -1e9f, t1 = 1e9f, a, b; int ax_ = 0, sg = 1; float O[3] = { ax, ay, oz }, D[3] = { dx, dy, d.z }, Hh[3] = { p->a, p->b, p->c }; int q;
        for (q = 0; q < 3; q++) { float inv; if (absf(D[q]) < 1e-9f) { if (absf(O[q]) > Hh[q]) return 0; continue; } inv = 1 / D[q]; a = (-Hh[q] - O[q]) * inv; b = (Hh[q] - O[q]) * inv; { int sn_ = -1; if (a > b) { float z = a; a = b; b = z; sn_ = 1; } if (a > t0) { t0 = a; ax_ = q; sg = sn_; } } if (b < t1) t1 = b; if (t0 > t1) return 0; }
        if (t0 < 1e-4f || t0 >= *t) return 0; *t = t0; { V m = v(0, 0, 0); if (ax_ == 0) m.x = sg; else if (ax_ == 1) m.y = sg; else m.z = sg; *n = v(m.x * k - m.y * s, m.x * s + m.y * k, m.z); } return 1; }
    if (p->type == P_ELL) { V q = v(ox / p->a, oy / p->b, oz / p->c), e = v(d.x / p->a, d.y / p->b, d.z / p->c); float A = dot(e, e), b = dot(q, e), c = dot(q, q) - 1, D = b * b - A * c, tt; if (D <= 0) return 0; tt = (-b - sqrtf(D)) / A; if (tt < 1e-4f || tt >= *t) return 0; *t = tt; q = add(q, mul(e, tt)); *n = nrmz(v(q.x / p->a, q.y / p->b, q.z / p->c)); return 1; }
    { float r0 = p->a, r1 = p->b, h = p->c, k = (r1 - r0) / h, hit = 0, re = r0 + k * oz, dr = k * d.z, A = d.x * d.x + d.y * d.y - dr * dr, b = ox * d.x + oy * d.y - re * dr, c = ox * ox + oy * oy - re * re, D = b * b - A * c; if (D > 0 && absf(A) > 1e-9f) { float tt = (-b - sqrtf(D)) / A, z = oz + d.z * tt; if (tt > 1e-4f && tt < *t && z >= 0 && z <= h) { *t = tt; *n = nrmz(v(ox + d.x * tt, oy + d.y * tt, -k * (r0 + k * z))); hit = 1; } }
      if (d.z < -1e-6f || d.z > 1e-6f) { float zz = d.z < 0 ? h : 0, rr = d.z < 0 ? r1 : r0, tt = (zz - oz) / d.z, X = ox + d.x * tt, Yy = oy + d.y * tt; if (tt > 1e-4f && tt < *t && X * X + Yy * Yy <= rr * rr) { *t = tt; *n = v(0, 0, d.z < 0 ? 1 : -1); hit = 1; } } return hit; }
}
static int trace(V o, V d, float tmax, int cam, int any, Hit *h)
{
    int st[64], sp = 0; float inv[3] = { 1 / (absf(d.x) < 1e-9f ? 1e-9f : d.x), 1 / (absf(d.y) < 1e-9f ? 1e-9f : d.y), 1 / (absf(d.z) < 1e-9f ? 1e-9f : d.z) }, O[3] = { o.x, o.y, o.z }; h->t = tmax; h->i = -1; st[sp++] = 0;
    while (sp) { Nd *q = &nd[st[--sp]]; float t0 = 0, t1 = h->t; int k; for (k = 0; k < 3; k++) { float a = (q->lo[k] - O[k]) * inv[k], b = (q->hi[k] - O[k]) * inv[k]; if (a > b) { float z = a; a = b; b = z; } if (a > t0) t0 = a; if (b < t1) t1 = b; } if (t0 > t1) continue;
        if (q->n) { for (k = q->a; k < q->a + q->n; k++) { const Prim *p = &HS.p[ord[k]]; int m = p->mat; if (cam && p->nocam) continue; if (!cam && (m == MA_LAMP || m == MA_FIRE)) continue; if (isect(p, o, d, &h->t, &h->n)) { h->i = ord[k]; if (any) return 1; } } } else { st[sp++] = q->l; st[sp++] = q->r; } }
    return h->i >= 0;
}
static int shadow(V o, V d, float tmax) { Hit h; return trace(o, d, tmax, 0, 1, &h); }
/* ---- what things are made of: one cause for colour, bump and gloss ---- */
static float N2(float x, float y) { int ix = fli(x), iy = fli(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); return mixf(mixf(rnd(ix, iy), rnd(ix + 1, iy), fx), mixf(rnd(ix, iy + 1), rnd(ix + 1, iy + 1), fx), fy); }
static float fbm(float x, float y) { return .5f * N2(x, y) + .25f * N2(x * 2.1f + 7, y * 2.1f) + .15f * N2(x * 4.3f, y * 4.3f + 3) + .1f * N2(x * 9, y * 9); }
typedef struct { V c; float gloss; V n; float em; } Su;
static V hex(int h) { float r = (h >> 16 & 255) / 255.f, g = (h >> 8 & 255) / 255.f, b = (h & 255) / 255.f; return v(r * r, g * g, b * b); }
static Su surf(int i, V p, V n, int cam)
{
    const Prim *q = &HS.p[i]; Su s; float w, k; s.n = n; s.gloss = 0; s.em = 0; w = absf(n.z) > .7f ? 0 : 1;
#define FAC(a) s.c = mul(s.c, a)
    switch (q->mat) {
    case MA_WOOD: case MA_WOOD2: case MA_DARKW: case MA_CREAK: {
        int fl = q->c * 2 > .15f && n.z > .7f && q->z < 0, cr = q->mat == MA_CREAK; float pw = fl || cr ? .25f : .16f, u, a = p.x, b = p.y; if (!fl && !cr) { if (absf(n.x) > .7f) { a = p.y; b = p.z; } else if (w) { a = p.x; b = p.z; } if (q->c > q->a && q->c > q->b) { float z = a; a = b; b = z; } }
        { int row = fli(b / pw); float f = b / pw - row, off = rnd(row, 5) * 2.2f, seg = (a + off) / 1.9f; int sg = fli(seg); float sf = seg - sg, tone = .80f + .34f * rnd(row * 7 + sg, i < 4 ? 3 : i); u = fbm(a * 2.2f + row * 9, b * 26); s.c = hex(q->mat == MA_WOOD ? 0xa87850 : q->mat == MA_WOOD2 ? 0x8c5a3c : q->mat == MA_DARKW ? 0x5a3a30 : 0xd8b888); FAC(tone * (.74f + .5f * u)); s.gloss = (.20f + .16f * u) * (fl ? 1 : .35f); if (fl || cr) { if (f < .05f || f > .97f) { FAC(.45f); s.gloss = 0; } if (sf < .010f) { FAC(.5f); s.gloss = 0; } } if (cr) { float e = (a - (q->x - q->a)), g = q->x + q->a - a; s.gloss = .05f; if ((e > .05f && e < .09f) || (g > .05f && g < .09f)) if (absf(f - .5f) < .2f) FAC(.3f); if (rnd(row, 77) > .55f && absf(a - q->x - .2f * sn(b * 20)) < .012f) FAC(.35f); } if (n.z > .7f) { s.n = nrmz(v(.04f * (u - .5f), .09f * (u - .5f), 1)); } } } break;
    case MA_TILE: case MA_TILE2: { float a = p.x / .42f, b = p.y / .42f; int x = fli(a), y = fli(b); float fa = a - x, fb_ = b - y, z = fbm(p.x * 5, p.y * 5); s.c = hex((x + y) & 1 ? (q->mat == MA_TILE ? 0xc8c0b8 : 0xb8cfc4) : (q->mat == MA_TILE ? 0x6c7a90 : 0x54786c)); FAC(.82f + .3f * z + .08f * rnd(x, y)); s.gloss = .34f - .2f * z; if (fa < .04f || fb_ < .04f) { FAC(.6f); s.gloss = .02f; } s.n = nrmz(v(.04f * (rnd(x, y) - .5f), .04f * (rnd(y, x) - .5f), 1)); } break;
    case MA_CARPET: { float z = N2(p.x * 40, p.y * 40), b = fbm(p.x * 1.4f, p.y * 1.4f); s.c = hex(0x6a5c86); FAC(.7f + .35f * z + .35f * b); s.n = nrmz(v(.4f * (z - .5f), .4f * (N2(p.y * 40, p.x * 40) - .5f), 1)); } break;
    case MA_WALL: case MA_WALL2: case MA_WALL3: { float a = absf(n.x) > .7f ? p.y : p.x, z = fbm(p.x * 2 + p.y * 2, p.z * 2); int st = fli(a / .17f); s.c = hex(q->mat == MA_WALL ? 0xb49a86 : q->mat == MA_WALL2 ? 0x809c94 : 0xa27a80); if (st & 1) FAC(1.16f); { float fa = a / .17f - st - .5f, fz = p.z / .24f + (st & 1) * .5f; fz = fz - fli(fz) - .5f; if (fa * fa * 1.2f + fz * fz < .05f) FAC((st & 1) ? .80f : 1.22f); } FAC(.84f + .32f * z); if (p.z < .62f) { s.c = hex(q->mat == MA_WALL ? 0x8c6a58 : q->mat == MA_WALL2 ? 0x56706c : 0x6c4858); FAC(.86f + .28f * z); { float fa = a / .5f; fa -= fli(fa); if (fa < .03f) FAC(.55f); } if (p.z > .57f) FAC(1.5f); } if (n.z > .7f) { s.c = v(.012f, .010f, .026f); } } break;
    case MA_TRIM: s.c = hex(0xe8dcc8); FAC(.85f + .2f * fbm(p.x * 4 + p.y, p.z * 4)); s.gloss = .05f; break;
    case MA_WHITE: s.c = hex(0xe6e2e0); FAC(.88f + .16f * fbm(p.x * 6, p.y * 6 + p.z * 4)); s.gloss = .05f; break; case MA_CREAM: s.c = hex(0xe8cf9c); FAC(.85f + .22f * fbm(p.x * 7, p.y * 7 + p.z * 5)); s.gloss = .05f; break;
#define CLO(h) { float z = .5f + .5f * sn(p.x * 130) * sn(p.y * 130 + p.z * 130), b = fbm(p.x * 3, p.y * 3 + p.z * 3), f = fbm(p.x * 5 + 9, p.y * 5); s.c = hex(h); FAC(.74f + .12f * z + .42f * b); if (n.z > .7f) s.n = nrmz(v(1.1f * (f - .5f), 1.1f * (b - .5f), 1)); }
    case MA_RED: CLO(0xc04438) break; case MA_BLUE: CLO(0x4a6cb0) break; case MA_GREEN: CLO(0x5a9060) break; case MA_YELL: CLO(0xe0b040) break; case MA_PINK: CLO(0xd08098) break; case MA_ORANGE: CLO(0xc88048) break;
    case MA_CLOTH: CLO(0x9a78b8) { float a = p.x / .2f, b = p.y / .2f; if ((fli(a) ^ fli(b)) & 1) FAC(1.35f); } break; case MA_CLOTH2: CLO(0x78a8b0) break;
    case MA_BLACK: s.c = hex(0x34303c); FAC(.8f + .4f * fbm(p.x * 5, p.z * 5)); s.gloss = .22f; break; case MA_STEEL: s.c = hex(0xa8b0bc); s.gloss = .35f; break; case MA_BRASS: s.c = hex(0xe0a848); s.gloss = .35f; break;
    case MA_LEAF: k = fbm(p.x * 14, p.y * 14 + p.z * 9); s.c = hex(0x4c8a50); FAC(.45f + 1.1f * k); s.n = nrmz(add(n, v(1.4f * (k - .5f), 1.4f * (N2(p.y * 30, p.z * 30) - .5f), .3f))); break; case MA_POT: s.c = hex(0xb86848); break; case MA_PAPER: s.c = hex(0xf0e8d4); { float z = p.z * 45; if (q->z > .76f && z - fli(z) < .3f && N2(p.x * 30, fli(z)) > .35f) FAC(.45f); } break;
    case MA_RUG: case MA_RUG2: case MA_RUG3: { float u = absf(p.x - q->x), w2 = absf(p.y - q->y), e = minf(q->a - u, q->b - w2), z = N2(p.x * 50, p.y * 50); int r = q->mat - MA_RUG; static const int C1[3] = { 0xa8403c, 0x3c5c98, 0x4c7c68 }, C2[3] = { 0xe8c070, 0xd8d0b8, 0xe8a868 }, C3[3] = { 0x40305c, 0x88506c, 0x2c4450 }; s.c = hex(C1[r]); if (e < .06f) s.c = hex(C2[r]); else if (e < .15f) s.c = hex(C3[r]); else if (e < .19f) s.c = hex(C2[r]); else { float a = u / .3f + w2 / .3f, b = u / .3f - w2 / .3f; a -= fli(a); b -= fli(b); if (absf(a - .5f) + absf(b - .5f) < .26f) s.c = hex(C2[r]); else if (absf(a - .5f) + absf(b - .5f) < .42f) s.c = hex(C3[r]); } FAC(.72f + .4f * z + .15f * fbm(p.x * 2, p.y * 2)); s.n = nrmz(v(.35f * (z - .5f), .35f * (N2(p.y * 50, p.x * 50) - .5f), 1)); } break;
    case MA_GLASS: s.c = hex(0x8cb0c0); s.gloss = .5f; break; case MA_LAMP: s.c = hex(0xffe8b8); s.em = 1; break; case MA_SCREEN: s.c = hex(0xb0d8ff); s.em = 1; break; case MA_FIRE: s.c = hex(0xffc060); s.em = 1; break;
    case MA_STONE: s.c = hex(0x9c98a4); FAC(.7f + .6f * fbm(p.x * 6, p.y * 6)); s.gloss = .15f; break;
    case MA_KEYS: { float a = (p.x - q->x + q->a) / .0532f; int x = fli(a); a -= x; s.c = hex(0xf4ecd8); if (a < .14f) FAC(.3f); if (p.y > q->y - .02f) { int o = x % 7; if (o != 2 && o != 6 && a > .62f) s.c = hex(0x201c24); if (o != 3 && o != 0 && a < .3f) s.c = hex(0x201c24); } } break;
    case MA_SNOW: k = fbm(p.x * 1.6f, p.y * 1.6f); s.c = hex(0xe8eef8); FAC(.86f + .16f * k); if (n.z > .7f) s.n = nrmz(v(.9f * (k - .5f), .9f * (fbm(p.y * 1.6f, p.x * 1.6f + 9) - .5f), 1)); s.gloss = .04f; break;
    case MA_BRICK: { float a = absf(n.x) > .7f ? p.y : p.x, b = p.z / .11f; int r = fli(b); float fb_ = b - r, x = a / .27f + (r & 1) * .5f; int c = fli(x); x -= c; s.c = hex(0xa85c48); FAC(.72f + .5f * rnd(c, r) + .2f * fbm(a * 9, p.z * 9)); if (x < .05f || fb_ < .12f) s.c = hex(0x8c8078); if (n.z > .7f) s.c = hex(0x7c6058); } break;
    case MA_BOARD: s.c = hex(0xa87c54); FAC(.7f + .6f * N2(p.x * 40, p.z * 40)); break; case MA_FACE: { float a = p.x - q->x, b = p.z - q->z, r = sqrtf(a * a + b * b) / q->a; s.c = hex(0xf0e4c4); if (r > .9f) s.c = hex(0xc89848); else if (r > .72f && r < .86f) { int z = 0; (void)z; if (absf(a) < .012f || absf(b) < .012f) s.c = hex(0x302020); } if (absf(a) < .010f && b > 0 && r < .6f) s.c = hex(0x302020); if (absf(a * .5f + b * .87f) < .012f && a < 0 && r < .45f) s.c = hex(0x302020); } break;
    case MA_PICT: { float a = (p.x - q->x) / q->a, b = (p.z - q->z) / q->c, sky = N2(a * 2 + i, 3); int kd = i % 3; if (kd == 0) { s.c = hex(b > -.1f + .3f * sky ? 0x8cb4d0 : 0x6c8c58); if ((a - .4f) * (a - .4f) + (b - .5f) * (b - .5f) < .05f) s.c = hex(0xf0d080); } else if (kd == 1) { float r = a * a * 1.4f + (b + .05f) * (b + .05f); s.c = hex(0x7c5868); if (b < -.3f && absf(a) < .6f) s.c = hex(0x384868); if (r < .22f) s.c = hex(0xe8b890); if (b > .28f && r < .34f) s.c = hex(0x4c3428); } else { s.c = hex(0x345878); if (b < -.2f + .1f * sn(a * 6)) s.c = hex(0x244058); if (absf(a) < .25f * (b + .5f) && b > -.3f && b < .6f) s.c = hex(0xf0e8d8); } } break;
    default: s.c = hex(0x888888); }
    (void)cam; s.n = nrmz(s.n); if (dot(s.n, n) < .2f) s.n = n; return s;
}
/* ---- light ---- */
#define NLY 5                                                      /* 0 still (rgb), 1 rockets, 2.. lamps */
typedef struct { V s; float l[NLY]; } Lt_; static V MOON = { .55f, .68f, 1.0f }, SKYC = { .050f, .070f, .140f }; static V moond, fired;
static void direct(V p, V n, Lt_ *o, float w)                      /* one shadow ray to each light */
{
    int k; { V d = nrmz(add(moond, v((R() - .5f) * .05f, (R() - .5f) * .05f, (R() - .5f) * .05f))); float c = dot(n, d); if (c > 0 && !shadow(p, d, 60)) { o->s = add(o->s, mul(MOON, c * w * 1.5f * HS.moonp)); } }
    { V d = nrmz(add(fired, v((R() - .5f) * .16f, (R() - .5f) * .16f, (R() - .5f) * .16f))); float c = dot(n, d); if (c > 0 && !shadow(p, d, 60)) o->l[1] += c * w * 1.1f; }
    for (k = 0; k < HS.nl; k++) { Lamp *l = &HS.l[k]; float r = l->kind == 1 || l->kind == 3 ? .32f : l->kind == 2 ? .12f : .09f; V q = v(l->x + (R() - .5f) * 2 * r, l->y + (l->kind == 1 ? -.05f : (R() - .5f) * 2 * r), l->z + (R() - .5f) * 2 * r * (l->kind ? .6f : 1)), d = sub(q, p); float d2 = dot(d, d), dd = sqrtf(d2), c; d = mul(d, 1 / dd); c = dot(n, d); if (c <= 0) continue; if (l->kind == 1) c *= maxf(0, d.y) ; if (l->kind == 3) c *= maxf(0, -d.y); if (c > 0 && !shadow(p, d, dd - .02f)) o->l[2 + k] += c * w * l->pow * 1.25f / (d2 + .12f); }
}
static void sky(V d, Lt_ *o, V th) { float f = dot(d, fired), up = maxf(0, d.z + .15f); V s = HS.dim == 3 ? v(.26f, .21f, .22f) : SKYC; o->s = add(o->s, mulv(th, mul(s, (HS.dim == 2 ? .34f : 7.f) * (.5f + up)))); o->l[1] += (f > 0 ? f * f * 1.3f : 0) * (th.x + th.y + th.z) * .33f; }
static V hemi(V n) { float a = 6.2831853f * R(), z = 2 * R() - 1, r = sqrtf(maxf(0, 1 - z * z)); return nrmz(add(n, mul(v(r * cs(a), r * sn(a), z), .999f))); }
static void indirect(V p, V n, Lt_ *o, int N)
{
    int i, k; for (i = 0; i < N; i++) { V d = hemi(n), q = p, th = v(1, 1, 1); int b; for (b = 0; b < 2; b++) { Hit h; Lt_ t; Su s; if (!trace(q, d, 60, 0, 0, &h)) { memset(&t, 0, sizeof t); sky(d, &t, th); o->s = add(o->s, mul(t.s, 1.f / N)); o->l[1] += t.l[1] / N; break; } q = add(q, mul(d, h.t)); if (h.i == 0) { if (b == 0) o->s = add(o->s, mul(HS.dim == 3 ? v(.25f, .16f, .12f) : v(.050f, .060f, .128f), 1.f / N)); } s = surf(h.i, q, h.n, 0); if (dot(h.n, d) > 0) h.n = mul(h.n, -1); q = add(q, mul(h.n, .003f)); memset(&t, 0, sizeof t); direct(q, h.n, &t, 1); th = mulv(th, s.c); o->s = add(o->s, mul(mulv(t.s, th), 1.f / N)); for (k = 1; k < NLY; k++) o->l[k] += t.l[k] * (th.x * .5f + th.y * .35f + th.z * .15f) / N; d = hemi(h.n); } }
}
#define S_ 30.f
#define K_ .70710678f
#define ZTOP 2.75f
static int CW, CH_; static float *IR[3], *LY[NLY], *ALB[3], *NM[3], *DP; static uint8_t *ID; static Lt_ *IND; static int Q_ = 16;
#define NR_ (Q_ / 5)

static void campos(float x, float y, V *o, V *d) { float X = x / S_ - .3f, t = ((CH_ - y) / S_ - .25f) / K_; *d = v(0, K_, -K_); *o = v(X, t - 12, 12); }       /* t = y + z on the ray */
static float u8g(float x) { return x <= 0 ? 0 : sqrtf(x); }
static void job(int y0, int y1, int step)
{
    int x, y, i, k; for (y = y0; y < y1; y++) for (x = 0; x < CW; x++) {
        V o, d, alb = v(0, 0, 0), nn_ = v(0, 0, 0); int idx = y * CW + x, aa, id = 0; float dep = 0; rs = (uint32_t)(idx * 2654435761u) ^ 0x9e3779b9u ^ (step * 777u); if (!rs) rs = 1;
        if (step == 0) {                                          /* what is there, four looks for each dot */
            Lt_ L_; V rgb = v(0, 0, 0); float ly[NLY] = { 0 }; memset(&L_, 0, sizeof L_);
            for (aa = 0; aa < 4; aa++) { Hit h; V p, n; Su s; campos(x + .25f + .5f * (aa & 1), y + .25f + .5f * (aa >> 1), &o, &d); if (!trace(o, d, 60, 1, 0, &h)) { if (aa == 0) { float t = (HS.wy - o.y) / d.y, z = o.z + d.z * t, xx = o.x; id = HS.dim != 2 && xx > 0 && xx < HS.wx && z > .1f && z < CEIL ? 2 : 3; if (id == 2) dep = HS.wy + .3f - z; } continue; } p = add(o, mul(d, h.t)); n = h.n; s = surf(h.i, p, n, 1); if (HS.dim < 2 || HS.dim == 3) if (p.y < .0f || p.x < .0f || p.x > HS.wx) { s.c = mul(v(.012f, .011f, .028f), .5f + .5f * n.z); s.gloss = 0; s.em = 0; } alb = add(alb, mul(s.c, .25f)); nn_ = add(nn_, s.n); if (aa == 0) { dep = p.y - p.z; id = s.em > 0 ? (HS.p[h.i].mat == MA_SCREEN ? 5 : 4) : n.z > .7f && p.z < .06f && p.z > -.05f ? 1 : 0; if (p.y > HS.wy + .05f && HS.dim != 2) id = 2; }
                if (s.gloss > .05f && HS.dim != 2) {                          /* polished floors show what stands on them */
                    V r = sub(d, mul(s.n, 2 * dot(d, s.n))); int j; for (j = 0; j < NR_; j++) { Hit g; V e = nrmz(add(r, v((R() - .5f) * .10f, (R() - .5f) * .10f, (R() - .5f) * .10f))), pp = add(p, mul(n, .003f)); Lt_ t; memset(&t, 0, sizeof t); if (!trace(pp, e, 60, 0, 0, &g)) sky(e, &t, v(.16f, .17f, .20f)); else { Su u; V gp = add(pp, mul(e, g.t)); if (g.i == 0) continue; u = surf(g.i, gp, g.n, 0); gp = add(gp, mul(g.n, .003f)); direct(gp, g.n, &t, 1); t.s = mulv(add(t.s, v(.03f, .038f, .08f)), u.c); for (k = 1; k < NLY; k++) t.l[k] = (t.l[k] + .05f) * (u.c.x + u.c.y + u.c.z) * .33f; } rgb = add(rgb, mul(t.s, s.gloss * .25f / NR_)); for (k = 1; k < NLY; k++) ly[k] += t.l[k] * s.gloss * .25f / NR_; } } }
            /* dust in the air: light beams */
            { float ts = 0, te; V b; if (HS.dim < 2 || HS.dim == 3) { campos(x + .5f, y + .5f, &o, &d); ts = (12 - CEIL + .05f) / K_; te = 12 / K_; for (i = 0; i < 20; i++) { float t = ts + (te - ts) * ((i + R()) / 20); b = add(o, mul(d, t)); if (b.y - b.z > dep - .02f || b.y < .1f || b.y > HS.wy - .1f || b.x < .1f || b.x > HS.wx - .1f) continue; if (!shadow(b, moond, 60)) rgb = add(rgb, mul(MOON, .0052f * HS.moonp)); if (!shadow(b, fired, 60)) ly[1] += .0055f; for (k = 0; k < HS.nl; k++) { Lamp *l = &HS.l[k]; V e = sub(v(l->x, l->y, l->z), b); float d2 = dot(e, e); if (d2 < 2.2f) ly[2 + k] += .0011f * l->pow / (d2 + .05f); } } } }
            for (k = 0; k < 3; k++) { ALB[k][idx] = k == 0 ? alb.x : k == 1 ? alb.y : alb.z; IR[k][idx] = k == 0 ? rgb.x : k == 1 ? rgb.y : rgb.z; } for (k = 1; k < NLY; k++) LY[k][idx] = ly[k]; nn_ = nrmz(nn_); NM[0][idx] = nn_.x; NM[1][idx] = nn_.y; NM[2][idx] = nn_.z; DP[idx] = dep; ID[idx] = id;
        } else if (step == 1) { if ((x & 1) || (y & 1)) continue; { V p, n = v(NM[0][idx], NM[1][idx], NM[2][idx]); float D = DP[idx]; Lt_ *t = &IND[(y / 2) * (CW / 2 + 1) + x / 2]; memset(t, 0, sizeof *t); if (ID[idx] == 2 || ID[idx] == 3) continue; campos(x + .25f, y + .25f, &o, &d); { float sum = o.y + 12; float yy = (sum + D) / 2; p = v(o.x, yy, sum - yy); } p = add(p, mul(n, .01f)); indirect(p, n, t, Q_); } }
        else { V p, n = v(NM[0][idx], NM[1][idx], NM[2][idx]); float D = DP[idx]; Lt_ t, u; int N = Q_ / 2 + 2, gx = x / 2, gy = y / 2, a, b, gw = CW / 2 + 1; float ws = 0; if (ID[idx] == 2 || ID[idx] == 3) continue; memset(&t, 0, sizeof t); memset(&u, 0, sizeof u); campos(x + .25f, y + .25f, &o, &d); { float sum = o.y + 12, yy = (sum + D) / 2; p = v(o.x, yy, sum - yy); } p = add(p, mul(n, .006f)); for (i = 0; i < N; i++) direct(p, n, &t, 1.f / N);
            for (b = -4; b <= 4; b++) for (a = -4; a <= 4; a++) { int X = gx + a, Yy = gy + b, j = Yy * 2 * CW + X * 2; float w, dz; Lt_ *q; if (X < 0 || Yy < 0 || X * 2 >= CW || Yy * 2 >= CH_ || ID[j] == 2 || ID[j] == 3) continue; dz = DP[j] - D - (b * 2 / S_ / K_) * (n.z > .7f ? -1.f : n.y < -.7f ? 1.f : 0); w = maxf(0, NM[0][j] * n.x + NM[1][j] * n.y + NM[2][j] * n.z); w *= w; w *= w; w *= w; w *= 1 / (1 + dz * dz * 160) / (1 + (a * a + b * b) * .10f); q = &IND[Yy * gw + X]; u.s = add(u.s, mul(q->s, w)); for (k = 1; k < NLY; k++) u.l[k] += q->l[k] * w; ws += w; } if (ws > 1e-4f) { u.s = mul(u.s, 1 / ws); for (k = 1; k < NLY; k++) u.l[k] /= ws; }
            t.s = add(t.s, u.s); IR[0][idx] += t.s.x * ALB[0][idx]; IR[1][idx] += t.s.y * ALB[1][idx]; IR[2][idx] += t.s.z * ALB[2][idx]; { float al = maxf(.05f, (ALB[0][idx] + ALB[1][idx] + ALB[2][idx]) / 3); for (k = 1; k < NLY; k++) LY[k][idx] = LY[k][idx] / al + t.l[k] + u.l[k]; } if (ID[idx] == 4) { int b2 = 0; float bd = 1e9f; for (k = 0; k < HS.nl; k++) { float e = (HS.l[k].x - p.x) * (HS.l[k].x - p.x) + (HS.l[k].y - p.y) * (HS.l[k].y - p.y); if (e < bd) { bd = e; b2 = k; } } if (bd < 2.f) LY[2 + b2][idx] = 2.6f; else { IR[0][idx] = .9f; IR[1][idx] = .7f; IR[2][idx] = .35f; } } if (ID[idx] == 5) for (k = 0; k < HS.nl; k++) if (HS.l[k].kind == 1) LY[2 + k][idx] = 1.6f; }
    }
}
static int cur_y, cur_s; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static void *work(void *u) { (void)u; for (;;) { int y; pthread_mutex_lock(&mu); y = cur_y; cur_y += 4; pthread_mutex_unlock(&mu); if (y >= CH_) return 0; job(y, y + 4 > CH_ ? CH_ : y + 4, cur_s); } }
static void pass(int s) { pthread_t t[2]; int i; cur_y = 0; cur_s = s; for (i = 0; i < 2; i++) pthread_create(&t[i], 0, work, 0); for (i = 0; i < 2; i++) pthread_join(t[i], 0); }
static void ppmf(const char *fn, int k) { FILE *f = fopen(fn, "wb"); int i, c; fprintf(f, "P6 %d %d 255\n", CW, CH_); for (i = 0; i < CW * CH_; i++) for (c = 0; c < 3; c++) { float x = IR[c][i]; if (k) { int q; static const float FC[3] = { 1, .6f, .8f }; x += LY[1][i] * ALB[c][i] * FC[c] * (k == 2); for (q = 0; q < HS.nl; q++) x += LY[2 + q][i] * ALB[c][i] * (c == 0 ? HS.l[q].r : c == 1 ? HS.l[q].g : HS.l[q].b); } x = sqrtf(maxf(0, x)); fputc((int)(255 * minf(1, x)), f); } fclose(f); }
int main(int argc, char **argv)
{
    int L0 = argc > 2 ? atoi(argv[2]) : 0, L1 = argc > 3 ? atoi(argv[3]) : NLEV - 1, n, i, k; sin_init(); if (argc > 4) Q_ = atoi(argv[4]); fired = nrmz(v(-.30f, .72f, .52f));
    for (n = L0; n <= L1; n++) { char b[300]; FILE *f; int N; house_build(n); moond = nrmz(v(HS.moon[0], HS.moon[1], HS.moon[2])); MOON = HS.dim == 3 ? v(1.5f, .84f, .46f) : v(.50f, .66f, 1.05f); if (HS.dim == 2) MOON = v(.045f, .065f, .125f); for (i = 0; i < HS.np; i++) { pb(i); ord[i] = i; } nn = 0; build(0, HS.np);
        CW = ((int)((HS.wx + .6f) * S_) + 3) & ~3; CH_ = ((int)(((HS.wy + ZTOP) * K_ + .25f) * S_) + 3) & ~3; N = CW * CH_; for (k = 0; k < 3; k++) { IR[k] = calloc(N, 4); ALB[k] = calloc(N, 4); NM[k] = calloc(N, 4); } for (k = 1; k < NLY; k++) LY[k] = calloc(N, 4); DP = calloc(N, 4); ID = calloc(N, 1); IND = calloc((CW / 2 + 1) * (CH_ / 2 + 1), sizeof *IND);
        pass(0); pass(1); pass(2); if (getenv("PPM")) { snprintf(b, 300, "%s-%d-a.ppm", argv[1], n); ppmf(b, 0); snprintf(b, 300, "%s-%d-b.ppm", argv[1], n); ppmf(b, 1); snprintf(b, 300, "%s-%d-c.ppm", argv[1], n); ppmf(b, 2); }
        snprintf(b, 300, "%s-%d.bin", argv[1], n); f = fopen(b, "wb"); { int hd[4] = { CW, CH_, 1 + HS.nl, 0 }; uint8_t *o = malloc(N); fwrite(hd, 4, 4, f);
            for (k = 0; k < 3; k++) { for (i = 0; i < N; i++) o[i] = (uint8_t)(255 * minf(1, u8g(ALB[k][i]))); fwrite(o, 1, N, f); } for (k = 0; k < 3; k++) { for (i = 0; i < N; i++) o[i] = (uint8_t)(255 * minf(1, u8g(IR[k][i]))); fwrite(o, 1, N, f); } for (i = 0; i < N; i++) o[i] = (uint8_t)clf((DP[i] + 3) * 16 + .5f, 0, 255); fwrite(o, 1, N, f); fwrite(ID, 1, N, f);
            for (k = 1; k <= 1 + HS.nl; k++) { for (i = 0; i < N; i++) o[i] = (uint8_t)(255 * minf(1, u8g(LY[k][i] * .5f))); fwrite(o, 1, N, f); } free(o); }
        /* light where people stand: for each cell, each layer, plus the still light's colour */
        { int x, y; static uint8_t g[2 + NLY][GY][GX]; memset(g, 0, sizeof g); rs = 4711 + n; for (y = 0; y < GY; y++) for (x = 0; x < GX; x++) { V p = v((x + .5f) * GC, (y + .5f) * GC, .75f); Lt_ t; int j; if (p.x > HS.wx || p.y > HS.wy) continue; memset(&t, 0, sizeof t); for (j = 0; j < 12; j++) { V q = add(p, v((R() - .5f) * .2f, (R() - .5f) * .2f, (j % 3 - 1) * .45f)); static const V D_2[4] = { { 0, 0, 1 }, { .7f, -.5f, .5f }, { -.7f, -.5f, .5f }, { 0, .7f, .7f } }; direct(q, D_2[j & 3], &t, 1.f / 12); } indirect(p, v(0, 0, 1), &t, 24); g[0][y][x] = (uint8_t)(255 * minf(1, u8g(t.s.x))); g[1][y][x] = (uint8_t)(255 * minf(1, u8g(t.s.y))); g[2][y][x] = (uint8_t)(255 * minf(1, u8g(t.s.z))); for (j = 1; j <= 1 + HS.nl; j++) g[2 + j][y][x] = (uint8_t)(255 * minf(1, u8g(t.l[j] * .5f))); } fwrite(g, 1, (4 + HS.nl) * GY * GX, f); }
        fclose(f); printf("%d: %dx%d, %d things, %d lamps\n", n, CW, CH_, HS.np, HS.nl); fflush(stdout);
        for (k = 0; k < 3; k++) { free(IR[k]); free(ALB[k]); free(NM[k]); } for (k = 1; k < NLY; k++) free(LY[k]); free(DP); free(ID); free(IND); }
    return 0;
}
