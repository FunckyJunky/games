/* r3d.h - a small software renderer for table-top worlds: orthographic, z-buffer, a real shadow map, materials drawn
 * in world units, a mirrored pass for water, and a two-ink print look for everything that stands still.
 *
 * THE LOOK (eight decisions, so that every scene matches):
 *  light    one low sun, hard-ish edge with a dithered penumbra; shade is violet-blue, never grey
 *  colour   a frozen second is printed in two inks (indigo on cream); only what you may touch, and you, keep their colours
 *  lines    one thin ink line, only around the things you may touch
 *  marks    stone, plank and plaster patterns laid in metres, tinted per stone; no noise speckle
 *  surface  dirt where walls meet the ground, wear under windows, contact shade where things touch
 *  shape    faceted paper-model people and houses
 *  lens     long lens (no perspective), soft top and bottom like a photographed model, slight vignette
 *  movement figures move on twelve poses a second, the camera and what rolls move smoothly */
#ifndef R3D_H
#define R3D_H
typedef struct { float x, y, z; } V3;
static inline V3 v3(float x, float y, float z) { V3 v = { x, y, z }; return v; }
static inline V3 vadd(V3 a, V3 b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline V3 vsub(V3 a, V3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline V3 vmul(V3 a, float k) { return v3(a.x * k, a.y * k, a.z * k); }
static inline float vdot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 vcross(V3 a, V3 b) { return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline V3 vnorm(V3 a) { float l = sqrtf(vdot(a, a)); return l > 1e-6f ? vmul(a, 1 / l) : v3(0, 0, 1); }
static inline V3 vlerp(V3 a, V3 b, float t) { return v3(mixf(a.x, b.x, t), mixf(a.y, b.y, t), mixf(a.z, b.z, t)); }

/* materials: laid in world units by paint_static(); 0 = plain colour */
enum { MT_PLAIN, MT_COBBLE, MT_PLANK, MT_WALL, MT_BRICK, MT_GRASS, MT_WATER, MT_ROOF, MT_CARPET, MT_FACADE, MT_SNOW, MT_ICE, MT_TILE, MT_HOLE, MT_CURTAIN, MT_SAND, MT_DRAWERS, MT_RAIL };
#define FL_ALIVE 0x80u
#define FL_ITEM 0x40u
#define FL_ACTOR 0x20u                                                            /* people and things that move by themselves: a soft line while they stand still */
#define NI_GLOW 63
#define NI_FLAT 62
typedef struct { V3 v[4]; u32 col; uint8_t n, ni, fl, ns; } Face;        /* fl: FL_ALIVE | FL_ITEM | material */
#define MAXS 5200
#define MAXD 5200
static Face SF[MAXS], DF[MAXD]; static int nS, nD; static Face *FB = DF; static int *nF = &nD, maxF = MAXD;
static uint8_t curfl, noshadow;

/* camera */
typedef struct { float yaw, pitch, S, tx, ty, tz, oy; } Cam; static Cam cam = { .42f, .66f, 23, 4.5f, 3.5f, 0, 0 };
static float cY, sY, cP, sP;
static void cam_set(void) { cY = cs(cam.yaw); sY = sn(cam.yaw); cP = cs(cam.pitch); sP = sn(cam.pitch); }
static inline V3 proj(V3 p)
{
    float X = p.x - cam.tx, Y = p.y - cam.ty, Z = p.z - cam.tz, f = -X * sY + Y * cY;
    return v3(120 + (X * cY + Y * sY) * cam.S, 112 + cam.oy + (f * sP - Z * cP) * cam.S, f * cP + Z * sP);
}
/* sun and shadow map */
#define SMN 256
static int16_t smS[SMN * SMN], sm[SMN * SMN];
static V3 sunD, sunU, sunV; static float smk, smcx, smcy;                 /* sunD points to the sun */
static void sun_set(float az, float el, float cx, float cy, float rad)
{
    float c = cs(el), s = sn(el); sunD = v3(cs(az) * c, sn(az) * c, s); sunU = v3(-sn(az), cs(az), 0); sunV = vcross(sunD, sunU); smk = SMN * .5f / rad; smcx = cx; smcy = cy;
}
static inline V3 sproj(V3 p) { V3 q = v3(p.x - smcx, p.y - smcy, p.z); return v3(SMN * .5f + vdot(q, sunU) * smk, SMN * .5f + vdot(q, sunV) * smk, vdot(q, sunD) * 512.f); }

/* ---- emitting faces ---- */
static int nidx(V3 n)
{
    int el, az; float ax = absf(n.x), ay = absf(n.y);
    if (n.z > .92f) return 0; if (n.z < -.92f) return 1;
    el = n.z > .35f ? 0 : n.z > -.35f ? 1 : 2;
    az = ax > ay ? (ay < ax * .2f ? 0 : ay < ax * .67f ? 1 : 2) : (ax < ay * .2f ? 4 : ax < ay * .67f ? 3 : 2);
    if (n.x < 0) az = 8 - az; if (n.y < 0) az = (16 - az) & 15;
    return 2 + el * 16 + az;
}
static V3 ntab[64]; static void ntab_init(void) { int e, a; static const float Z[3] = { .7071f, 0, -.7071f }; ntab[0] = v3(0, 0, 1); ntab[1] = v3(0, 0, -1); for (e = 0; e < 3; e++) for (a = 0; a < 16; a++) { float t = a * 6.2831853f / 16, r = e == 1 ? 1 : .7071f; ntab[2 + e * 16 + a] = v3(cs(t) * r, sn(t) * r, Z[e]); } }
static void face4(V3 a, V3 b, V3 c, V3 d, int n, V3 in, u32 col)
{
    Face *f; V3 nn; if (*nF >= maxF) return;
    nn = vnorm(vcross(vsub(b, a), vsub(c, a))); if (vdot(nn, vsub(a, in)) < 0) nn = vmul(nn, -1);
    f = &FB[(*nF)++]; f->v[0] = a; f->v[1] = b; f->v[2] = c; f->v[3] = d; f->n = n; f->col = col & 0xffffff; f->ni = nidx(nn); f->fl = curfl; f->ns = noshadow;
}
/* model space */
static struct { V3 o; float c, s, k, lx, ly, lz; } MM = { { 0, 0, 0 }, 1, 0, 1, 0, 0, 1 };      /* origin, yaw, scale; lean = a sheared up axis */
static void model(float x, float y, float z, float yaw, float k) { MM.o = v3(x, y, z); MM.c = cs(yaw) * k; MM.s = sn(yaw) * k; MM.k = k; MM.lx = MM.ly = 0; MM.lz = 1; }
static void lean(float fwd, float side) { float l; MM.lx = fwd; MM.ly = side; l = 1 / sqrtf(1 + fwd * fwd + side * side); MM.lz = l; MM.lx *= l; MM.ly *= l; }
static inline V3 M(float x, float y, float z) { x += z * MM.lx; y += z * MM.ly; z *= MM.lz; return v3(MM.o.x + x * MM.c - y * MM.s, MM.o.y + x * MM.s + y * MM.c, MM.o.z + z * MM.k); }
static void box(float x0, float y0, float z0, float x1, float y1, float z1, u32 c)
{
    V3 a = M(x0, y0, z0), b = M(x1, y0, z0), d = M(x1, y1, z0), e = M(x0, y1, z0), A = M(x0, y0, z1), B = M(x1, y0, z1), D = M(x1, y1, z1), E = M(x0, y1, z1), in = M((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2);
    face4(A, B, D, E, 4, in, c); face4(a, b, B, A, 4, in, c); face4(b, d, D, B, 4, in, c); face4(d, e, E, D, 4, in, c); face4(e, a, A, E, 4, in, c); face4(a, b, d, e, 4, in, c);
}
static void limb(V3 a, V3 b, float r0, float r1, int n, u32 c)           /* tapered prism between two model points */
{
    V3 p = M(a.x, a.y, a.z), q = M(b.x, b.y, b.z), ax = vnorm(vsub(q, p)), u = absf(ax.z) < .8f ? vnorm(vcross(ax, v3(0, 0, 1))) : vnorm(vcross(ax, v3(MM.c, MM.s, 0))), w = vcross(ax, u), in = vlerp(p, q, .5f), P[8], Q[8]; int i;
    r0 *= MM.k; r1 *= MM.k; if (n > 8) n = 8;
    for (i = 0; i < n; i++) { float t = (i + .5f) * 6.2831853f / n, C_ = cs(t), S_ = sn(t); V3 o = vadd(vmul(u, C_), vmul(w, S_)); P[i] = vadd(p, vmul(o, r0)); Q[i] = vadd(q, vmul(o, r1)); }
    for (i = 0; i < n; i++) { int j = (i + 1) % n; if (r1 < .004f) face4(P[i], P[j], q, q, 3, in, c); else if (r0 < .004f) face4(Q[i], Q[j], p, p, 3, in, c); else face4(P[i], P[j], Q[j], Q[i], 4, in, c); }
    if (r1 >= .004f) { for (i = 1; i + 1 < n; i += 2) face4(Q[0], Q[i], Q[i + 1], Q[(i + 2) % n], i + 2 < n ? 4 : 3, in, c); }
    if (r0 >= .004f) { for (i = 1; i + 1 < n; i += 2) face4(P[0], P[i], P[i + 1], P[(i + 2) % n], i + 2 < n ? 4 : 3, in, c); }
}
static void blob3(float x, float y, float z, float rx, float ry, float rz, int n, u32 c)     /* low-poly ellipsoid */
{
    static const float Z[4] = { -.62f, 0.f, .62f, 0 }, R[4] = { .78f, 1.f, .78f, 0 }; V3 in = M(x, y, z), rg[3][8], T = M(x, y, z + rz), B = M(x, y, z - rz); int i, k; if (n > 8) n = 8;
    for (k = 0; k < 3; k++) for (i = 0; i < n; i++) { float t = (i + .5f) * 6.2831853f / n; rg[k][i] = M(x + cs(t) * rx * R[k], y + sn(t) * ry * R[k], z + rz * Z[k]); }
    for (i = 0; i < n; i++) { int j = (i + 1) % n; face4(rg[2][i], rg[2][j], T, T, 3, in, c); face4(rg[0][i], rg[0][j], B, B, 3, in, c); for (k = 0; k < 2; k++) face4(rg[k][i], rg[k][j], rg[k + 1][j], rg[k + 1][i], 4, in, c); }
}
static void quad(V3 a, V3 b, V3 c, V3 d, V3 nrm, u32 col) { face4(a, b, c, d, 4, vsub(a, nrm), col); }

/* ---- raster ---- */
static float gz[W * H], sz[W * H], mz[W * H]; static u32 gc[W * H], sc[W * H], mc[W * H]; static uint8_t gn[W * H], sn_[W * H];
static float exl[SMN + 4], exr[SMN + 4];
static int edges(const V3 *s, int n, int lim, int *py0, int *py1)
{
    float mn = 1e9f, mx = -1e9f; int i, y0, y1, y;
    for (i = 0; i < n; i++) { mn = minf(mn, s[i].y); mx = maxf(mx, s[i].y); }
    y0 = fli(mn + .5f); y1 = fli(mx - .5f); if (y0 < 0) y0 = 0; if (y1 >= lim) y1 = lim - 1; if (y0 > y1) return 0;
    for (y = y0; y <= y1; y++) { exl[y] = 1e9f; exr[y] = -1e9f; }
    for (i = 0; i < n; i++) { const V3 *a = &s[i], *b = &s[i + 1 == n ? 0 : i + 1]; int ya, yb; float k, x; if (a->y > b->y) { const V3 *t = a; a = b; b = t; } ya = fli(a->y + .5f); yb = fli(b->y - .5f); if (ya < y0) ya = y0; if (yb > y1) yb = y1; if (ya > yb) continue; k = (b->x - a->x) / (b->y - a->y); x = a->x + (ya + .5f - a->y) * k; for (y = ya; y <= yb; y++, x += k) { if (x < exl[y]) exl[y] = x; if (x > exr[y]) exr[y] = x; } }
    *py0 = y0; *py1 = y1; return 1;
}
static inline int plane(const V3 *s, int n, float *zx, float *zy)
{
    float ax = s[1].x - s[0].x, ay = s[1].y - s[0].y, az = s[1].z - s[0].z, bx = s[2].x - s[0].x, by = s[2].y - s[0].y, bz = s[2].z - s[0].z, d = ax * by - ay * bx; (void)n;
    if (d > -1e-4f && d < 1e-4f) return 0; d = 1 / d; *zx = (az * by - bz * ay) * d; *zy = (bz * ax - az * bx) * d; return 1;
}
static void raster(const Face *F, int n, float *Z, u32 *Cb, uint8_t *N, int mirror)
{
    int i, k, y, x, y0, y1; V3 vw = v3(-sY * cP, cY * cP, sP);
    for (i = 0; i < n; i++) {
        const Face *f = &F[i]; V3 s[4]; float zx, zy; u32 c = f->col | (u32)f->fl << 24; float mnx = 1e9f, mxx = -1e9f; uint8_t ni = f->ni;
        if (mirror) { V3 nn; if ((f->fl & 31) == MT_WATER || (f->v[0].z < .03f && f->v[1].z < .03f && f->v[2].z < .03f)) continue; if (ni < 50) { nn = ntab[ni]; nn.z = -nn.z; if (vdot(nn, vw) <= 0) continue; } }
        else if (ni < 50 && f->n && vdot(ntab[ni], vw) < -.25f) continue;        /* the table is coarse: only throw away what is clearly behind */
        for (k = 0; k < f->n; k++) { V3 p = f->v[k]; if (mirror) p.z = -.24f - p.z; s[k] = proj(p); mnx = minf(mnx, s[k].x); mxx = maxf(mxx, s[k].x); }
        if (mxx < 0 || mnx > W || !plane(s, f->n, &zx, &zy) || !edges(s, f->n, H, &y0, &y1)) continue;
        for (y = y0; y <= y1; y++) {
            int xa = fli(exl[y] + .5f), xb = fli(exr[y] - .5f); float z, *pz; u32 *pc; uint8_t *pn; if (xa < 0) xa = 0; if (xb >= W) xb = W - 1; if (xa > xb) continue;
            z = s[0].z + (xa + .5f - s[0].x) * zx + (y + .5f - s[0].y) * zy; pz = Z + y * W; pc = Cb + y * W; pn = N ? N + y * W : 0;
            if (pn) { for (x = xa; x <= xb; x++, z += zx) if (z > pz[x]) { pz[x] = z; pc[x] = c; pn[x] = ni; } }
            else for (x = xa; x <= xb; x++, z += zx) if (z > pz[x]) { pz[x] = z; pc[x] = c; }
        }
    }
}
static void raster_sm(const Face *F, int n, int16_t *S)
{
    int i, k, y, x, y0, y1;
    for (i = 0; i < n; i++) { const Face *f = &F[i]; V3 s[4]; float zx, zy; if (f->ns) continue; for (k = 0; k < f->n; k++) s[k] = sproj(f->v[k]); if (!plane(s, f->n, &zx, &zy) || !edges(s, f->n, SMN, &y0, &y1)) continue;
        for (y = y0; y <= y1; y++) { int xa = fli(exl[y] + .5f), xb = fli(exr[y] - .5f), z, dz = (int)(zx * 256); int16_t *p = S + y * SMN; if (xa < 0) xa = 0; if (xb >= SMN) xb = SMN - 1; if (xa > xb) continue; z = (int)((s[0].z + (xa + .5f - s[0].x) * zx + (y + .5f - s[0].y) * zy) * 256); for (x = xa; x <= xb; x++, z += dz) { int q = z >> 8; if (q > p[x]) p[x] = q > 32000 ? 32000 : q; } } }
}
/* ---- the colours of a place ---- */
typedef struct { u32 key, sky, bounce, ink0, ink1, ink2, paper, sk0, sk1; float az, el, fog; } Pal;     /* sk0..sk1: the backdrop, top to bottom */
static Pal P; static int nbias[64]; static u32 ramp[256]; static int LT[64][3][3]; static float frz;                                /* frz 1: the second stands still, 0: time runs */
static void light_tables(float bright)
{
    int i, k, q; float K[3], S[3], B[3]; for (k = 0; k < 3; k++) { int sh = 16 - k * 8; K[k] = ((P.key >> sh) & 255) / 255.f * 1.02f * bright; S[k] = ((P.sky >> sh) & 255) / 255.f * .62f * bright; B[k] = ((P.bounce >> sh) & 255) / 255.f * .34f * bright; }
    for (i = 0; i < 64; i++) nbias[i] = i < 50 ? (int)(74 + 110 * (1 - maxf(0, vdot(ntab[i], sunD)))) : 90;
    for (i = 0; i < 64; i++) { V3 n = ntab[i < 50 ? i : 0]; float nl = maxf(0, vdot(n, sunD)), up = .5f + .5f * n.z, side = .5f - .5f * (n.x * sunD.x + n.y * sunD.y), rim;
        rim = maxf(0, -(n.x * -sY + n.y * cY)) * (1 - absf(n.z)) * .30f + maxf(0, .35f - absf(n.x * -sY + n.y * cY)) * (1 - absf(n.z)) * .34f;       /* edges that turn away from us catch the sky */
        for (k = 0; k < 3; k++) { float fl = S[k] * (.30f + .70f * up) + B[k] * side * (1 - up * .6f) + S[k] * rim * 1.4f; if (i == NI_GLOW) { for (q = 0; q < 3; q++) LT[i][q][k] = 300; continue; } if (i == NI_FLAT) { for (q = 0; q < 3; q++) LT[i][q][k] = (int)(230 * (S[k] + K[k] * .6f)); continue; } for (q = 0; q < 3; q++) LT[i][q][k] = (int)(256 * (fl + K[k] * nl * (1 - q * .5f))); } }
    for (i = 0; i < 256; i++) { float t = i / 255.f; ramp[i] = t < .34f ? mixc(C(P.ink0), C(P.ink1), t / .34f) : t < .68f ? mixc(C(P.ink1), C(P.ink2), (t - .34f) / .34f) : mixc(C(P.ink2), C(P.paper), (t - .68f) / .32f); }
}
/* ---- static layer: raster once per camera position, then lay the materials ---- */
static uint8_t wallmask[BH + 2][BW + 2];                                      /* bit0..3: something tall stands E S W N of this tile */
static float wt;                                                             /* world time: stops while the second stands still */
static int has_water, curice; static float backz = -900;
static inline u32 tint(u32 c, int k) { int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255; r = r * k >> 8; g = g * k >> 8; b = b * k >> 8; return (c & 0xff000000u) | ((r > 255 ? 255 : r) << 16) | ((g > 255 ? 255 : g) << 8) | (b > 255 ? 255 : b); }
static inline u32 cmix(u32 a, u32 b, int t) { return (a & 0xff000000u) | (mix(a, b, t) & 0xffffff); }
static void paint_static(void)
{
    int x, y; float iS = 1 / cam.S;
    for (y = 0; y < H; y++) { float sy = (y + .5f - 112 - cam.oy) * iS;
        for (x = 0; x < W; x++) { int i = y * W + x, m = (sc[i] >> 24) & 31; u32 c; float d, f, X, Y, Z, sx; int k = 256, ix, iy; if (!m || sz[i] <= backz) continue;
            d = sz[i]; sx = (x + .5f - 120) * iS; f = sy * sP + d * cP; Z = d * sP - sy * cP + cam.tz; X = sx * cY - f * sY + cam.tx; Y = sx * sY + f * cY + cam.ty; c = sc[i];
            switch (m) {
            case MT_COBBLE: { float v = Y * 3.1f, u; iy = fli(v); u = X * 2.3f + (iy & 1) * .5f; ix = fli(u); { float fu = u - ix, fv = v - iy; k = 222 + (hsh(ix, iy) & 47); if ((hsh(ix, iy + 77) & 31) == 0) k -= 34; if (fu < .09f || fv < .13f) k -= 62; else if (fv < .27f) k += 14; } } goto ground;
            case MT_PLANK: { float v = Y * 3.f, u; iy = fli(v); u = X * .55f + rnd(iy, 5) * 3; ix = fli(u); k = 226 + (hsh(ix, iy) & 39) + ((ntex[((int)(Y * 60) & 255) * 256 + ((int)(X * 9) & 255)] - 128) >> 3); if (v - iy < .1f || u - ix < .025f) k -= 84; } goto ground;
            case MT_GRASS: k = 208 + (ntex[((int)(Y * 26) & 255) * 256 + ((int)(X * 26) & 255)] >> 2); if ((hsh(fli(X * 7), fli(Y * 7)) & 63) == 0) c = cmix(c, 0xfff0b0, 150); goto ground;
            case MT_CARPET: { float a = absf(X - fli(X) - .5f), b = absf(Y - fli(Y) - .5f); k = 236; if (absf(a + b - .42f) < .05f) k = 200; if (a + b < .13f) k = 282; } goto ground;
            case MT_TILE: ix = fli(X * 1); iy = fli(Y * 1); k = (ix + iy) & 1 ? 262 : 196; { float a = X - ix, b = Y - iy; if (a < .03f || b < .04f) k -= 46; k += (ntex[((int)(Y * 31 + X * 40) & 255) * 256 + ((int)(X * 22) & 255)] - 128) >> 4; } goto ground;
            case MT_SAND: k = 232 + (ntex[((int)(Y * 14) & 255) * 256 + ((int)(X * 14) & 255)] >> 3); goto ground;
            case MT_SNOW: k = 236 + (ntex[((int)(Y * 11) & 255) * 256 + ((int)(X * 11) & 255)] >> 4); if ((hsh(fli(X * 11), fli(Y * 11)) & 127) == 0) k += 40; goto ground;
            case MT_RAIL: k = 200 + (hsh(fli(X * 7), fli(Y * 7)) & 63); goto ground;
            ground: { int cx = fli(X), cy = fli(Y); float u = X - cx, v = Y - cy; int w; if (Z < .5f && (unsigned)(cx + 1) < BW + 2 && (unsigned)(cy + 1) < BH + 2 && (w = wallmask[cy + 1][cx + 1])) { float o = 0; if (w & 1) o = maxf(o, 1 - (1 - u) * 2.6f); if (w & 2) o = maxf(o, 1 - (1 - v) * 2.6f); if (w & 4) o = maxf(o, 1 - u * 2.6f); if (w & 8) o = maxf(o, 1 - v * 2.6f); if (o > 0) k = (int)(k * (1 - .42f * o * o)); } } break;
            case MT_WALL: { int t = ntex[((int)(Z * 30) & 255) * 256 + ((int)((X + Y) * 30) & 255)]; k = 236 + (t >> 4); if (Z < .5f) k -= (int)((.5f - Z) * 110) * (t + 90) >> 8; } break;
            case MT_BRICK: { float v = Z * 5.f, u; iy = fli(v); u = (X + Y) * 2.4f + (iy & 1) * .5f; ix = fli(u); k = 216 + (hsh(ix, iy) & 55); if (u - ix < .09f || v - iy < .17f) k = 292; } break;
            case MT_ROOF: { float v = (absf(ntab[sn_[i]].x) > absf(ntab[sn_[i]].y) ? X : Y) * 4.6f + Z * 4, u; iy = fli(v); u = (absf(ntab[sn_[i]].x) > absf(ntab[sn_[i]].y) ? Y : X) * 3.4f + (iy & 1) * .5f; ix = fli(u); k = 214 + (hsh(ix, iy) & 63); if (v - iy < .2f) k -= 66; if (u - ix < .1f) k -= 34; } break;
            case MT_CURTAIN: k = 226 + (int)(44 * sn((X + Y) * 9)); break;
            case MT_DRAWERS: { float u = (sn_[i] > 1 && absf(ntab[sn_[i]].x) > .7f ? Y : X) * 3, v = Z * 4; ix = fli(u); iy = fli(v); u -= ix; v -= iy; k = 210 + (hsh(ix, iy) & 63); if (u < .1f || v < .13f) k = 90; else if (absf(u - .55f) < .13f && absf(v - .55f) < .12f) c = cmix(c, 0xffe8b0, 200); if ((hsh(ix, iy) & 31) == 3) { k = 256; if (!(u < .1f || v < .13f)) c = cmix(c, 0x8ad8ff, 150); } } break;
            case MT_FACADE: {
                int sidex = absf(ntab[sn_[i]].x) > .7f; float u = sidex ? Y : X, v = Z, fu, fv; int hh, t = ntex[((int)(Z * 26) & 255) * 256 + ((int)(u * 26 + 40) & 255)]; ix = fli(u); iy = fli(v); fu = u - ix; fv = v - iy; hh = hsh(ix * 3 + sidex * 91, (int)((c & 0xffffff) % 97)); k = 238 + (t >> 4);
                if (iy == 0 && (hh & 3) == 1) { if (fu > .24f && fu < .76f && fv < .86f) { c = cmix(c, (hh >> 4 & 3) == 0 ? 0x2f6b5e : (hh >> 4 & 3) == 1 ? 0xa8402e : (hh >> 4 & 3) == 2 ? 0x34507a : 0x6b4630, 230); k = 250; if (absf(fu - .5f) < .03f || absf(fv - .42f) < .02f) k = 180; if (fu > .64f && fu < .70f && fv > .38f && fv < .45f) c = cmix(c, 0xffd070, 256); } else if (fu > .18f && fu < .82f && fv < .93f) c = cmix(c, 0xf0e2c8, 130); }
                else { float wz = fv - (iy == 0 ? .34f : .24f), wh = iy == 0 ? .42f : .52f, wu = fu - .28f; if (wu > 0 && wu < .44f && wz > 0 && wz < wh) { int fr = wu < .05f || wu > .39f || wz < .05f || wz > wh - .05f || absf(wu - .22f) < .025f || absf(wz - wh * .5f) < .022f; if (fr) { c = cmix(c, 0xf6ecd8, 230); k = 250; } else { float gl = wu * 1.3f + wz * .9f; c = cmix(0x27405c | (c & 0xff000000u), (hh >> 7 & 3) == 0 ? 0xffcf80 : 0xa8d0e8, (hh >> 7 & 3) == 0 ? 220 : (int)(clf(gl, 0, 1) * 200)); k = 256; } }
                    else if (iy > 0 && wz > 0 && wz < wh && ((wu > -.15f && wu < -.01f) || (wu > .45f && wu < .59f)) && (hh >> 9 & 1)) { c = cmix(c, hh >> 10 & 1 ? 0x4a7d6c : 0x8a5a70, 235); k = ((int)(fv * 18) & 1) ? 210 : 256; }
                    else if (wz < 0 && wz > -.06f && wu > -.04f && wu < .48f) { c = cmix(c, 0xf6ecd8, 200); } else if (wz < -.06f && wz > -.34f && wu > 0 && wu < .44f) k -= t * 40 >> 8; }
                if (Z < .4f) k -= (int)((.4f - Z) * 150) * (t + 80) >> 8; if (fv > .965f) k = 280; } break;
            default: break; }
            sc[i] = tint(c, k < 0 ? 0 : k); } }
}
static void sky_col(int y, u32 *o) { *o = mixc(C(P.sk0), C(P.sk1), y / 200.f); }
static void (*backdrop)(void);                                                /* paints the far planes into fb, by yaw */
static u32 bg[W * H];
static int slowdev, sl_skip, sl_new = 1, bd_new = 1; static Cam sl_cam, sl_want;       /* when a frame takes too long, the camera moves on every second frame only */
static void static_layer(void)
{
    int i; static int odd; static float byaw, bS; odd ^= 1; if (slowdev && odd && !sl_new && absf(cam.yaw - sl_cam.yaw) < .05f && absf(cam.S - sl_cam.S) < 2) { if (!sl_skip) sl_want = cam; sl_skip = 1; cam = sl_cam; cam_set(); return; }
    sl_new = 0; sl_cam = cam; cam_set(); for (i = 0; i < W * H; i++) sz[i] = backz; memset(sn_, 0, sizeof sn_); raster(SF, nS, sz, sc, sn_, 0); paint_static();
    if (has_water) { for (i = 0; i < W * H; i++) mz[i] = backz; raster(SF, nS, mz, mc, 0, 1); }
    if (backdrop && (bd_new || absf(cam.yaw - byaw) > .008f || absf(cam.S - bS) > 1.5f)) { backdrop(); memcpy(bg, fb, sizeof bg); byaw = cam.yaw; bS = cam.S; bd_new = 0; }
}
static void sm_static(void) { int i; for (i = 0; i < SMN * SMN; i++) smS[i] = -32000; raster_sm(SF, nS, smS); }
/* ---- one picture ---- */
static struct { float x, y, r; } lens;                                        /* a pool of colour that you carry with you */
static void shade(void)
{
    int x, y, i; float iS = 1 / cam.S; int FZ = (int)(frz * 256); static const uint8_t B[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    /* world position is affine in (screen x, screen y, depth), so the light-space position is too */
    float ax = (cY * sunU.x + sY * sunU.y) * iS * smk, bx = (cY * sunV.x + sY * sunV.y) * iS * smk, dxw = (cY * sunD.x + sY * sunD.y) * iS * 512;
    float fU = -sY * sunU.x + cY * sunU.y, fV = -sY * sunV.x + cY * sunV.y, fD = -sY * sunD.x + cY * sunD.y; float zU = (fU * cP) * smk, zV = (fV * cP + sunV.z * sP) * smk, zD = (fD * cP + sunD.z * sP) * 512, yU = fU * sP * iS * smk, yV = (fV * sP - sunV.z * cP) * iS * smk, yD = (fD * sP - sunD.z * cP) * iS * 512;
    V3 o = v3(cam.tx - smcx, cam.ty - smcy, cam.tz); float u0 = SMN * .5f + vdot(o, sunU) * smk, v0 = SMN * .5f + vdot(o, sunV) * smk, w0 = vdot(o, sunD) * 512; float lr2 = lens.r > 0 ? 1 / (lens.r * lens.r) : 0;
    for (y = 0; y < H; y++) { float py = y + .5f - 112 - cam.oy, ru = u0 + py * yU - 119.5f * ax, rv = v0 + py * yV - 119.5f * bx, rw = w0 + py * yD - 119.5f * dxw; const uint8_t *b4 = B[y & 3]; float ly = (y - lens.y) * 1.25f; ly *= ly;
        for (x = 0, i = y * W; x < W; x++, i++, ru += ax, rv += bx, rw += dxw) {
            float d = gz[i]; u32 c; int r, g, b, n, q, u, v, w, fz; const int *L_;
            if (d <= backz) { c = bg[i]; if (FZ) { r = (c >> 16) & 255; g = (c >> 8) & 255; b = c & 255; c = mix(c, ramp[(r * 77 + g * 150 + b * 29) >> 8], FZ); } fb[i] = c; continue; }
            c = gc[i]; n = gn[i]; q = 0;
            if (n < 60) { float j = (b4[x & 3] - 7.5f) * .085f; w = (int)(rw + d * zD) + nbias[n]; u = (int)(ru + d * zU + j); v = (int)(rv + d * zV - j); if ((unsigned)u < SMN - 1 && (unsigned)v < SMN - 1) { const int16_t *s = sm + v * SMN + u; q = (s[0] > w) + (s[SMN + 1] > w); } }
            if (((c >> 24) & 0x9f) == MT_WATER) { float f = py * iS * sP + d * cP, sx = (x - 119.5f) * iS, X = sx * cY - f * sY + cam.tx, Y = sx * sY + f * cY + cam.ty; int n1_ = ntex[((int)(Y * 34 + wt * 14) & 255) * 256 + ((int)(X * 30 + wt * 9) & 255)], n2_ = ntex[((int)(Y * 40 - wt * 11) & 255) * 256 + ((int)(X * 25 - wt * 13 + 90) & 255)], ca = 26 - abs(n1_ - n2_), dx = (n1_ - n2_) >> 5, mi = i + dx; u32 rc; if (mi < 0 || mi >= W * H) mi = i; rc = mz[mi] > backz ? tint(mc[mi], 190) : bg[(H - 1 - y) / 2 * W + x]; c = (c & 0xff000000u) | (mix(c, rc, 104) & 0xffffff); if (curice) c = cmix(c, 0xe8f4ff, ca > 21 ? 70 : 18); else if (ca > 0) c = cmix(c, 0xf4ffff, ca * (q ? 3 : 6)); if (!curice && ca > 19 && n1_ > 150 && !q) { L[0][(y >> 2) * LW + (x >> 2)] += 5; L[1][(y >> 2) * LW + (x >> 2)] += 5; L[2][(y >> 2) * LW + (x >> 2)] += 5; } }
            if (FZ && c & 0x80000000u) q = 0;                                 /* what you may touch is never lost in the shade */
            L_ = LT[n][q]; r = (int)((c >> 16) & 255) * L_[0] >> 8; g = (int)((c >> 8) & 255) * L_[1] >> 8; b = (int)(c & 255) * L_[2] >> 8; if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255;
            fz = FZ; if (fz && !(c & 0x80000000u)) { int lu = (r * 77 + g * 150 + b * 29) >> 8; u32 k; if (c >> 24 & FL_ACTOR) { lu += 26 + (lu >> 2); if (lu > 255) lu = 255; } k = ramp[lu]; if (lr2 > 0) { float dd = ((x - lens.x) * (x - lens.x) + ly) * lr2; if (dd < 1) fz = (int)(fz * dd * (2 - dd)); } fb[i] = mix(RGB(r, g, b), k, fz); }
            else fb[i] = RGB(r, g, b);
        } }
}
static void item_lines(u32 ink)                                              /* an ink line where a thing you may touch ends */
{
    int x, y, A_ = (int)(150 * frz); u32 dk = C(P.ink0); for (y = 1; y < H - 1; y++) { const u32 *p = gc + y * W; const float *zz = gz + y * W; for (x = 1; x < W - 1; x++) { u32 m = p[x] >> 24 & (FL_ITEM | FL_ACTOR); if (m && zz[x] > backz) { if (!(p[x - 1] >> 24 & m) || !(p[x + 1] >> 24 & m) || !(p[x - W] >> 24 & m) || !(p[x + W] >> 24 & m)) { if (m & FL_ITEM) fb[y * W + x] = mix(fb[y * W + x], ink, 200); else if (A_ > 4) fb[y * W + x] = mix(fb[y * W + x], dk, A_); } } } }
}
static void tilt_shift(float k)                                              /* the soft top and bottom of a photographed model */
{
    int x, y; static u32 t[W]; if (k <= 0) return;
    for (y = 1; y < H - 1; y++) { int d = y < 52 ? 52 - y : y > 186 ? y - 186 : 0, a = (int)(minf(256, d * 9) * k); u32 *p = fb + y * W; if (a < 12) continue; memcpy(t, p, sizeof t); for (x = 2; x < W - 2; x++) { u32 h = mix(mix(t[x - 2], t[x + 2], 128), mix(t[x - 1], t[x + 1], 128), 128); p[x] = mix(t[x], mix(h, mix(p[x - W], p[x + W], 128), 110), a); } }
}
static inline int seen(V3 s, float bias) { int x = (int)s.x, y = (int)s.y; return (unsigned)x < W && (unsigned)y < H && gz[y * W + x] < s.z + bias; }
static void compose(void)                                                    /* static + moving things -> fb */
{
    memcpy(gz, sz, sizeof gz); memcpy(gc, sc, sizeof gc); memcpy(gn, sn_, sizeof gn); cam_set(); raster(DF, nD, gz, gc, gn, 0); memcpy(sm, smS, sizeof sm); raster_sm(DF, nD, sm); shade();
}
#endif
