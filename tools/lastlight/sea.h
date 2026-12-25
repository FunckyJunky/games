/* sea.h - LAST LIGHT's pictures: a small HDR software renderer (240x240, no GPU).
 * Every surface answers one light, the lamp: normal-mapped sea with fresnel, planar reflections, wet rims,
 * a volumetric beam, fog, bloom and a filmic curve at the end. Then one of three looks: FILM, INK, PIXEL. */
typedef struct { float r, g, b; } V3;
typedef struct { float x, y, z; } P3;
static V3 hd[W * H]; static float zb[W * H];
static struct { float yaw, sy, cy, f, hy, ch; } K;                          /* camera: bearing, focal, horizon row, height */
static struct { float yaw, hw, range, on, tb, fog, moon, storm, flash, amb, t, dawn; } S;   /* the light and the weather */
static struct { int mode; float x, y, z, r, g, b, rad; } R;                 /* mode 1: a room lit by one small lamp */
static int seaq = 1;
static inline V3 v3(float r, float g, float b) { V3 v = { r, g, b }; return v; }
static inline P3 p3(float x, float y, float z) { P3 v = { x, y, z }; return v; }
static inline V3 vk(V3 a, float k) { return v3(a.r * k, a.g * k, a.b * k); }
static inline float efall(float x) { return x > 9 ? 0 : 1 / (1 + x + x * x * .5f + x * x * x * .1667f + x * x * x * x * .0417f); }     /* exp(-x) without libm */
static inline float fmod_(float a, float m) { return a - m * (int)(a / m); }          /* the FunKey's libm is not to be trusted */
static float wrapa(float a) { while (a > 3.14159265f) a -= 6.2831853f; while (a < -3.14159265f) a += 6.2831853f; return a; }
static float atan2_(float y, float x) { float ax = absf(x), ay = absf(y), m = maxf(ax, ay), a, s, r; if (m < 1e-9f) return 0; a = minf(ax, ay) / m; s = a * a; r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a; if (ay > ax) r = 1.57079633f - r; if (x < 0) r = 3.14159265f - r; return y < 0 ? -r : r; }

/* ---- wave slopes, with smaller copies for the distance ---- */
static int8_t *wv[6][2];
static void sea_init(void)
{
    int m, x, y, n = 256; float *h = malloc(n * n * sizeof *h), *q;
    for (y = 0; y < n; y++) for (x = 0; x < n; x++) { float a = ntex[y * 256 + x] / 255.f, b = ntex[((y * 2 + 90) & 255) * 256 + ((x * 2 + 31) & 255)] / 255.f; a = 1 - absf(a * 2 - 1); b = 1 - absf(b * 2 - 1); h[y * n + x] = a * a + .4f * b * b; }
    for (m = 0; m < 6; m++) {
        wv[m][0] = malloc(n * n); wv[m][1] = malloc(n * n);
        for (y = 0; y < n; y++) for (x = 0; x < n; x++) { float k = 520.f / (1 << m);
            wv[m][0][y * n + x] = (int8_t)clf((h[y * n + ((x + 1) & (n - 1))] - h[y * n + ((x - 1) & (n - 1))]) * k, -127, 127); wv[m][1][y * n + x] = (int8_t)clf((h[((y + 1) & (n - 1)) * n + x] - h[((y - 1) & (n - 1)) * n + x]) * k, -127, 127); }
        if (n > 8) { q = malloc(n * n / 4 * sizeof *q); for (y = 0; y < n / 2; y++) for (x = 0; x < n / 2; x++) q[y * n / 2 + x] = (h[2 * y * n + 2 * x] + h[2 * y * n + 2 * x + 1] + h[(2 * y + 1) * n + 2 * x] + h[(2 * y + 1) * n + 2 * x + 1]) * .25f; free(h); h = q; n /= 2; }
    }
    free(h);
}
static void cam_set(float yaw, float f, float hy, float ch) { K.yaw = yaw; K.sy = sn(yaw); K.cy = cs(yaw); K.f = f; K.hy = hy; K.ch = ch; { float d = wrapa(S.yaw - yaw); S.tb = absf(d) < 1.35f ? sn(d) / cs(d) : (d > 0 ? 9 : -9); } }
static inline float b_edge(float tx) { float a = absf((tx - S.tb) / (1 + S.tb * tx)), h = S.hw; if (1 + S.tb * tx <= .05f) return 0; return a > h * 1.15f ? 0 : a < h * .55f ? 1 : 1 - sst(h * .55f, h * 1.15f, a); }
static inline float b_range(float d) { float q = d / S.range; return S.on * (q < 1.7f ? (1 - sst(.62f, 1.35f, q)) : 0) * (.35f + .65f * sst(16, 60, d)) * (1.25f - .45f * minf(1, q)); }
/* how strongly the lamp shines on a place in the world (0..1.2) */
static float lamp_at(float x, float z) { float d = sqrtf(x * x + z * z), a = absf(wrapa(atan2_(x, z) - S.yaw)); return a > S.hw * 1.15f ? 0 : (1 - sst(S.hw * .55f, S.hw * 1.15f, a)) * b_range(d); }
static const V3 LAMP = { 1.22f, 1.f, .66f };

/* ---- sky and sea, one pixel at a time ---- */
static void sky_col(float el, float az, V3 *o)       /* el, az in radians-ish units */
{
    int u = (int)(az * 82 + 4096), v = (int)(el * 190 + S.t * .8f); float n = ntex[(v & 255) * 256 + ((u + (int)(S.t * 1.6f)) & 255)] * (1 / 255.f), c, h = efall(maxf(0, el) * 7);
    float md = wrapa(az - .5f), me = el - .22f, m = efall((md * md + me * me) * 38) * S.moon; c = sst(.42f, .8f, n);
    o->r = .006f + h * .012f * S.amb + m * .055f * (.4f + c); o->g = .009f + h * .021f * S.amb + m * .072f * (.4f + c); o->b = .017f + h * .033f * S.amb + m * .09f * (.4f + c);
    if (S.moon > .02f && md * md + me * me < .0011f) { float k = sst(.0011f, .0008f, md * md + me * me) * S.moon * (1.1f - .75f * c); o->r += k * .9f; o->g += k * .88f; o->b += k * .75f; }
    if (S.flash > .01f) { float k = S.flash * (.22f + .9f * c * h + .25f * n); o->r += k * .55f; o->g += k * .66f; o->b += k * .9f; }
    if (S.dawn > 0) { float k = S.dawn, g = efall(absf(el) * 4.5f); o->r += k * (.05f + g * .85f) * (.75f + .5f * c); o->g += k * (.07f + g * .42f) * (.75f + .4f * c); o->b += k * (.13f + g * .24f); }
}
static void sky_sea(void)
{
    int x, y, hz = (int)clf(K.hy, 0, H); float iF = 1 / K.f, T = S.t; static float ed[W];
    for (x = 0; x < W; x++) ed[x] = b_edge((x - 119.5f) * iF);
    for (y = 0; y < hz; y++) {                      /* sky: half resolution across, it is soft anyway */
        float el = (K.hy - y - .5f) * iF; V3 *p = hd + y * W;
        { int st = S.moon > .02f && absf(el - .22f) < .036f ? 1 : 2; for (x = 0; x < W; x += st) { float az = K.yaw + (x - 119.5f + (st - 1) * .5f) * iF; sky_col(el, az, &p[x]); if (st == 2) p[x + 1] = p[x]; } }
        if (S.moon > .1f && el > .05f) for (x = 0; x < W; x++) { int a = (int)((K.yaw + (x - 119.5f) * iF + 8) * 240), b = (int)(el * 240); u32 h = hsh(a, b); if ((h & 1023) < 3) { float k = S.moon * .4f * ((h >> 12 & 7) + 1) / 8 * (.7f + .3f * sn(T * 3 + (h & 63))); p[x].r += k; p[x].g += k; p[x].b += k; } }
    }
    for (y = 0; y < hz; y++) for (x = 0; x < W; x++) zb[y * W + x] = 1e9f;
    for (y = hz; y < H; y++) {
        float zf = K.ch * K.f / (y + .5f - K.hy), rg = b_range(zf), fg = efall(zf / S.fog), graze = minf(1, K.ch / zf), fp = maxf(zf * iF, zf * zf * iF / K.ch * .35f) / .34f, fres = .06f + .94f * (1 - graze) * (1 - graze) * (1 - graze);
        float X0 = zf * (K.sy - 119.5f * iF * K.cy), Z0 = zf * (K.cy + 119.5f * iF * K.sy), dX = zf * iF * K.cy, dZ = -zf * iF * K.sy, amp, nearl = efall(zf * .05f) * .10f * S.on; int m = 0, sh, msk, st = y < 200 || seaq > 1 ? 2 : 1; V3 far_, *p = hd + y * W; float *z = zb + y * W;
        while (fp > 1.6f && m < 5) { fp *= .5f; m++; }
        sh = 8 - m; msk = (1 << sh) - 1; amp = (1.f / 127) * (m > 3 ? .8f : 1) * (1 + S.storm * .5f);
        sky_col(.0f, K.yaw, &far_); far_ = vk(far_, .92f);
        { float us = 2.94f / (1 << m), k1x = X0 * us + T * 1.9f / (1 << m), k1z = Z0 * us + T * 1.1f / (1 << m), k2x = X0 * us * .41f - T * 1.3f / (1 << m) + 9, k2z = Z0 * us * .41f + T * 1.6f / (1 << m); const int8_t *A = wv[m][0], *B = wv[m][1]; int fine = m == 0 && fp < .75f; float fa = fine ? (1 - fp / .75f) * .9f + .25f : 0;
        for (x = 0; x < W; x += st) {
            int i = ((fli(k1z + dZ * us * x) & msk) << sh) | (fli(k1x + dX * us * x) & msk), j = ((fli(k2z + dZ * us * .41f * x) & msk) << sh) | (fli(k2x + dX * us * .41f * x) & msk);
            float gx = (A[i] + A[j] * 1.15f) * amp, gz = (B[i] + B[j] * 1.15f) * amp, tx = (x - 119.5f) * iF, s; if (fine) { int q = ((fli(k2z * 5.3f + dZ * us * 2.17f * x) & 255) << 8) | (fli(k1x * 2.3f + dX * us * 2.3f * x) & 255); gx = gx * .8f + A[q] * amp * fa; gz = gz * .8f + B[q] * amp * fa; } s = -(gx * (K.sy + tx * K.cy) + gz * (K.cy - tx * K.sy)); float sd = gx * K.cy - gz * K.sy, L = ed[x] * rg, sp, mg = 0, e; V3 c;
            sp = graze * .55f - s * -.62f; sp = sp < 0 ? 0 : sp;                                      /* slopes that face the lamp glitter */
            L = L * (.030f + .045f * graze + sp * sp * (.95f + 1.3f * sp)) + nearl * sp;
            e = fres * (.75f + .9f * sd + .5f * s); if (e < 0) e = 0;
            if (S.moon > .05f) { float md = absf(wrapa(K.yaw + tx - .5f)); if (md < .34f) { mg = maxf(0, s + .22f - md * 1.8f); mg = mg * mg * 2.6f * S.moon * fres; } }
            c.r = (.004f + far_.r * e + L * LAMP.r + mg * .8f) * fg + far_.r * (1 - fg); c.g = (.009f + far_.g * e + L * LAMP.g * 1.04f + mg * .85f) * fg + far_.g * (1 - fg); c.b = (.013f + far_.b * e + L * LAMP.b * 1.1f + mg * .75f) * fg + far_.b * (1 - fg);
            p[x] = c; z[x] = zf; if (st == 2) { z[x + 1] = zf; if (x) { p[x - 1].r = (p[x - 2].r + c.r) * .5f; p[x - 1].g = (p[x - 2].g + c.g) * .5f; p[x - 1].b = (p[x - 2].b + c.b) * .5f; } p[x + 1] = c; }
        } }
    }
}

/* ---- light on solid things ---- */
static V3 shade(P3 p, P3 n, V3 al)
{
    V3 o; float d, L, nl, e, fg, inv;
    if (R.mode) { float lx = R.x - p.x, ly = R.y - p.y, lz = R.z - p.z, d2 = lx * lx + ly * ly + lz * lz + .02f, k; inv = 1 / sqrtf(d2); nl = (n.x * lx + n.y * ly + n.z * lz) * inv; k = (nl > 0 ? nl : 0) * .85f + .15f; k *= R.rad / (d2 + R.rad * .25f);
        e = .5f + .5f * n.y; o.r = al.r * (R.r * k + S.amb * (.02f + .02f * e)); o.g = al.g * (R.g * k + S.amb * (.026f + .03f * e)); o.b = al.b * (R.b * k + S.amb * (.045f + .05f * e)); return o; }
    d = sqrtf(p.x * p.x + p.z * p.z) + .01f; inv = 1 / sqrtf(d * d + 700); nl = (-n.x * p.x - n.z * p.z + n.y * (28 - p.y)) * inv; nl = nl < 0 ? 0 : nl; L = lamp_at(p.x, p.z) * 1.5f * nl; fg = efall(d / S.fog);
    e = (.5f + .5f * n.y) * .02f * S.amb + S.flash * (.16f + .25f * maxf(0, n.y)) + S.dawn * (.12f + .3f * maxf(0, n.x * .5f + n.y * .5f)) + S.moon * .05f * maxf(0, n.x * .47f + n.z * .85f + n.y * .25f);
    o.r = (al.r * (L * LAMP.r + e * .8f)) * fg + .008f * (1 - fg); o.g = (al.g * (L * LAMP.g + e)) * fg + .014f * (1 - fg); o.b = (al.b * (L * LAMP.b + e * 1.35f)) * fg + .024f * (1 - fg); return o;
}
static int proj(P3 p, float *x, float *y, float *z) { *z = p.x * K.sy + p.z * K.cy; if (*z < .3f) return 0; { float k = K.f / *z; *x = 119.5f + (p.x * K.cy - p.z * K.sy) * k; *y = K.hy + (K.ch - p.y) * k; } return 1; }
static int refl;                      /* 1: drawing the mirror image in the water */
static float grit = 1;
typedef struct { float x, y, z, u, v; V3 c; } Vx;
static void rtri(const Vx *a, const Vx *b, const Vx *c)
{
    const Vx *t; int y, y0, y1, x, xa, xb;
    if (a->y > b->y) { t = a; a = b; b = t; } if (b->y > c->y) { t = b; b = c; c = t; } if (a->y > b->y) { t = a; a = b; b = t; }
    if (c->y < 0 || a->y >= H || c->y - a->y < .01f) return;
    y0 = (int)maxf(0, a->y + .5f); y1 = (int)minf(H - 1, c->y - .5f);
    for (y = y0; y <= y1; y++) {
        float q = (y + .5f - a->y) / (c->y - a->y), s, L[7], M[7], D[7], w, sx = 0; int k; const float *A = &a->x, *B = &b->x, *C_ = &c->x;
        if (q < 0) q = 0; if (q > 1) q = 1;
        if (y + .5f < b->y) { s = (y + .5f - a->y) / (b->y - a->y + 1e-6f); s = cl01(s); } else { s = (y + .5f - b->y) / (c->y - b->y + 1e-6f); s = cl01(s); }
        { static const uint8_t I[7] = { 0, 2, 3, 4, 5, 6, 7 }; for (k = 0; k < 7; k++) { int i = I[k]; L[k] = A[i] + (C_[i] - A[i]) * q; M[k] = y + .5f < b->y ? A[i] + (B[i] - A[i]) * s : B[i] + (C_[i] - B[i]) * s; } }
        if (L[0] > M[0]) for (k = 0; k < 7; k++) { w = L[k]; L[k] = M[k]; M[k] = w; }
        if (refl) sx = sn(y * 1.1f + S.t * 5) * 1.6f + sn(y * .37f - S.t * 3) * 1.2f;
        w = M[0] - L[0]; if (w < .02f) continue; xa = (int)maxf(0, L[0] + sx + .3f); xb = (int)minf(W - 1, M[0] + sx - .2f); for (k = 1; k < 7; k++) D[k] = (M[k] - L[k]) / w; w = xa + .5f - L[0] - sx; if (w < 0) w = 0; for (k = 1; k < 7; k++) L[k] += D[k] * w;
        { V3 *p = hd + y * W; float *z = zb + y * W;
        for (x = xa; x <= xb; x++) {
            if (refl) { if (y > K.hy && L[1] < z[x] * 3 && z[x] > K.ch * K.f / (y + .6f - K.hy) * .985f) { float k_ = .55f; p[x].r = p[x].r * (1 - k_) + L[4] * .3f; p[x].g = p[x].g * (1 - k_) + L[5] * .33f; p[x].b = p[x].b * (1 - k_) + L[6] * .36f; } }
            else if (L[1] < z[x]) { int n = ntex[((int)(L[3] * 9 + 512) & 255) * 256 + ((int)(L[2] * 26 + 4096) & 255)]; float g = 1 + (n - 120) * .0048f * grit; z[x] = L[1]; p[x].r = L[4] * g; p[x].g = L[5] * g; p[x].b = L[6] * g; }
            for (k = 1; k < 7; k++) L[k] += D[k];
        } }
    }
}
static void quad(P3 a, P3 b, P3 c, P3 d, V3 al)      /* two sided; lit at each corner */
{
    P3 p[4], n, e1, e2; Vx v[4]; int i; float l, lu, lv; p[0] = a; p[1] = b; p[2] = c; p[3] = d;
    e1 = p3(b.x - a.x, b.y - a.y, b.z - a.z); e2 = p3(d.x - a.x, d.y - a.y, d.z - a.z); if (absf(e2.x) + absf(e2.y) + absf(e2.z) < 1e-4f) e2 = p3(c.x - a.x, c.y - a.y, c.z - a.z);
    n = p3(e1.y * e2.z - e1.z * e2.y, e1.z * e2.x - e1.x * e2.z, e1.x * e2.y - e1.y * e2.x); l = sqrtf(n.x * n.x + n.y * n.y + n.z * n.z); if (l < 1e-6f) return;
    if (n.x * a.x + n.y * (a.y - K.ch) + n.z * a.z > 0) l = -l;
    n.x /= l; n.y /= l; n.z /= l; lu = sqrtf(e1.x * e1.x + e1.y * e1.y + e1.z * e1.z); lv = sqrtf(e2.x * e2.x + e2.y * e2.y + e2.z * e2.z);
    for (i = 0; i < 4; i++) { P3 q = p[i]; v[i].c = shade(q, n, al); if (refl) q.y = -q.y; if (!proj(q, &v[i].x, &v[i].y, &v[i].z)) return; v[i].u = (i == 1 || i == 2) ? lu : 0; v[i].v = i > 1 ? lv : 0; v[i].u += a.y; v[i].v += al.r * 30; }
    rtri(&v[0], &v[1], &v[2]); if (p[2].x != p[3].x || p[2].y != p[3].y || p[2].z != p[3].z) rtri(&v[0], &v[2], &v[3]);
}
/* a round limb: tapered, lit from the lamp with a wet rim on the moon side.  em = own light */
static void limb(P3 a, float ra, P3 b, float rb, V3 al, float em)
{
    float ax, ay, az, bx, by, bz, dx, dy, il, rm, k0, k1; int x, y, xa, xb, ya, yb; V3 c0; P3 m;
    if (refl) { a.y = -a.y; b.y = -b.y; }
    if (!proj(a, &ax, &ay, &az) || !proj(b, &bx, &by, &bz)) return;
    k0 = ra * K.f / az; k1 = rb * K.f / bz; if (k0 < .45f) k0 = .45f; if (k1 < .45f) k1 = .45f; rm = maxf(k0, k1) + 1; dx = bx - ax; dy = by - ay; il = dx * dx + dy * dy; il = il > 1e-4f ? 1 / il : 0;
    m = p3((a.x + b.x) * .5f, absf(a.y + b.y) * .5f, (a.z + b.z) * .5f); { float l = 1 / sqrtf(m.x * m.x + m.z * m.z + .01f); P3 n = p3(-m.x * l, .15f, -m.z * l); if (R.mode) { float lx = R.x - m.x, ly = R.y - m.y, lz = R.z - m.z, q = 1 / sqrtf(lx * lx + ly * ly + lz * lz + .01f); n = p3(lx * q * .8f, ly * q * .8f, lz * q * .8f); } c0 = shade(m, n, al); }
    xa = fli(minf(ax, bx) - rm); xb = fli(maxf(ax, bx) + rm) + 1; ya = fli(minf(ay, by) - rm); yb = fli(maxf(ay, by) + rm) + 1; if (xa < 0) xa = 0; if (ya < 0) ya = 0; if (xb > W) xb = W; if (yb > H) yb = H;
    { float side = 0, rim = R.mode ? .03f : .012f * S.amb + S.moon * .03f + S.flash * .3f; if (R.mode) { float sx, sy, sz; if (proj(p3(R.x, R.y, R.z), &sx, &sy, &sz)) side = clf((sx - (ax + bx) * .5f) * .02f, -1, 1); }
    for (y = ya; y < yb; y++) for (x = xa; x < xb; x++) {
        float px_ = x + .5f - ax, py = y + .5f - ay, t = cl01((px_ * dx + py * dy) * il), ex = px_ - dx * t, ey = py - dy * t, r = k0 + (k1 - k0) * t, d2 = ex * ex + ey * ey, z, cv, n2, sh; V3 *p; int i = y * W + x;
        if (d2 > (r + .5f) * (r + .5f)) continue;
        if (!refl && y > K.hy && !R.mode && K.ch * K.f / (y + .5f - K.hy) < (az + (bz - az) * t) * .97f) continue;   /* below the water line */
        z = az + (bz - az) * t; if (refl ? (zb[i] < K.ch * K.f / (y + .6f - K.hy) * .985f || y <= K.hy) : z >= zb[i] + .02f) continue;
        n2 = cl01(d2 / (r * r + .01f)); sh = sqrtf(1 - n2 * .96f); cv = r > 1.2f ? cl01(r + .5f - sqrtf(d2)) : cl01(r + .5f - sqrtf(d2)) * minf(1, r + .35f); p = hd + i;
        if (side) sh = cl01(sh * (1 - absf(side) * .5f) + side * (ex / (r + .01f)) * .6f); { float rr = rim * n2 * n2 * (ex > 0 ? 1.6f : .6f); V3 c = v3(c0.r * sh + rr * .8f + al.r * em, c0.g * sh + rr + al.g * em, c0.b * sh + rr * 1.4f + al.b * em); if (refl) { c = vk(c, .35f); cv *= .6f; }
        p->r += (c.r - p->r) * cv; p->g += (c.g - p->g) * cv; p->b += (c.b - p->b) * cv; if (!refl && cv > .5f) zb[i] = z; }
    } }
}
/* a lamp: hot core, halo, and its long broken reflection on the water */
static void lampdot(P3 p, V3 c, float k, int mirror)
{
    float x, y, z, r; int i, j; if (k <= 0 || !proj(p, &x, &y, &z)) return; { float fg = R.mode ? 1 : efall(z / S.fog * .7f); k *= fg; }
    r = clf(3 + 260 / z, 3.5f, 11);
    if (x > -12 && x < W + 12) { int ix = (int)x, iy = (int)y; if ((unsigned)ix < W && (unsigned)iy < H && zb[iy * W + ix] < z - 2.5f) k *= .1f;
        for (j = fli(y - r); j <= y + r; j++) for (i = fli(x - r); i <= x + r; i++) if ((unsigned)i < W && (unsigned)j < H) { float dx = i + .5f - x, dy = j + .5f - y, d = (dx * dx + dy * dy) / (r * r), q; if (d >= 1) continue; q = (1 - d) * (1 - d) * (1 - d) * .30f + (d < .05f ? 2.6f : d < .12f ? .8f : 0); q *= k; { V3 *h = hd + j * W + i; h->r += c.r * q; h->g += c.g * q; h->b += c.b * q; } } }
    if (mirror && p.y > 0) { float y2 = K.hy + (K.ch + p.y) * K.f / z, yw = K.hy + K.ch * K.f / z, len = 12 + 700 / z; for (j = (int)yw + 1; j < y2 + len && j < H; j++) if (j > K.hy) { float a = absf(j - y2) / len, w = 1.2f + 60 / z, q, cx = x + sn(j * 1.3f + S.t * 6) * w; if (a > 1) continue; q = (1 - a) * (1 - a) * .42f * k * (.6f + .4f * sn(j * 2.1f - S.t * 7)); for (i = (int)(cx - w); i <= cx + w; i++) if ((unsigned)i < W) { V3 *h = hd + j * W + i; h->r += c.r * q; h->g += c.g * q; h->b += c.b * q; } } }
}
/* white water round a rock, a hull or a pair of legs */
static void foam(float x, float z, float r, float amt)
{
    float sx, sy, sz, rx, ry; int i, j; P3 c = p3(x, 0, z); V3 l; if (!proj(c, &sx, &sy, &sz) || sz < 12) return; rx = r * K.f / sz; ry = rx * K.ch / sz; if (ry < 1.2f) ry = 1.2f; if (sx + rx < 0 || sx - rx > W) return; l = shade(c, p3(0, 1, 0), v3(1, 1, 1)); { float q = lamp_at(x, z) * .55f * efall(sz / S.fog); l.r += q * LAMP.r; l.g += q * LAMP.g; l.b += q * LAMP.b; }
    for (j = fli(sy - ry); j <= sy + ry; j++) if (j > K.hy && j < H && j >= 0) for (i = fli(sx - rx); i <= sx + rx; i++) if ((unsigned)i < W) {
        float dx = (i + .5f - sx) / rx, dy = (j + .5f - sy) / ry, d = dx * dx + dy * dy, n, k; if (d > 1) continue; n = ntex[((int)(dy * r * 14 + S.t * 5 + x) & 255) * 256 + ((int)(dx * r * 9 - S.t * 3 + z) & 255)] / 255.f;
        k = amt * sst(.34f, .75f, n * (1.25f - absf(d - .55f))) * (1 - d * d); { V3 *p = hd + j * W + i; p->r += (l.r - p->r) * k; p->g += (l.g - p->g) * k; p->b += (l.b - p->b) * k; } }
}

/* ---- the beam in the air, seen from under the lens ---- */
static void beam_air(void)
{
    int x, y, hz = (int)clf(K.hy + 26, 0, H); float ax = 119.5f + S.tb * K.f, q = S.on; if (q < .01f || absf(S.tb) > 3) return;
    for (y = 0; y < hz; y++) {
        float up = K.hy + 1 - y, hw, k; if (up >= 0) { hw = 2.2f + S.hw * 30 + up * (.10f + S.hw * 2.3f); k = .16f + .30f * efall(up * .035f); } else { hw = 2.2f + S.hw * 30 + -up * .25f; k = .46f * (1 + up / 26) * (1 + up / 26); }
        k *= q * (.55f + 26 / (hw + 24)) * (1 + (220 - S.fog) * .0024f);
        { int xa = (int)maxf(0, ax - hw), xb = (int)minf(W - 1, ax + hw); float ih = 1 / hw; int ty = (int)(up * 1.3f + S.t * 7); V3 *p = hd + y * W;
        for (x = xa; x <= xb; x++) { float a = (x + .5f - ax) * ih, e = 1 - a * a, n; if (e <= 0) continue; n = ntex[(ty & 255) * 256 + ((int)(a * 46 + 128 + S.t * 3) & 255)] * (1 / 255.f); e = e * e * k * (.5f + .9f * n); p[x].r += e * 1.05f; p[x].g += e * .88f; p[x].b += e * .56f; } }
    }
}
static void rain(float amt)
{
    int i, j, n = (int)(150 * amt); for (i = 0; i < n; i++) { int s = (int)(S.t * 30); float x = rnd(i * 7 + s, 3) * W, y = rnd(i * 3, s) * H, l = 5 + rnd(i, 9) * 9, k = .035f + S.flash * .4f, up = K.hy - y, ax = 119.5f + S.tb * K.f, hw = up > 0 ? 8 + up * (.12f + S.hw * 2.4f) : 0;
        if (absf(x - ax) < hw) k += .55f * S.on * (1 - absf(x - ax) / hw); for (j = 0; j < l; j++) { int xx = (int)(x - j * .22f), yy = (int)(y + j); if ((unsigned)xx < W && (unsigned)yy < H) { V3 *p = hd + yy * W + xx; p->r += k * .8f; p->g += k * .85f; p->b += k; } } }
}
/* the lamp room round you: iron bars of the lantern and the gallery rail slide past as you turn */
static void lantern(float k)
{
    int i, x, y; for (i = 0; i < 8; i++) { float a = wrapa(i * .7853982f + .3f - K.yaw), c, w = 3.2f * K.f / 208; if (absf(a) > 1.1f) continue; c = 119.5f + sn(a) / cs(a) * K.f; if (c < -8 || c > W + 8) continue;
        for (y = 0; y < H; y++) for (x = (int)maxf(0, c - w); x <= minf(W - 1, c + w); x++) { float n = (x + .5f - c) / w, e = 1 - n * n, r; V3 *p = hd + y * W + x; if (e <= 0) continue; r = sst(.35f, 1, absf(n)) * (.02f + .10f * S.on * efall(absf(c - 119.5f - S.tb * K.f) * .018f)) * k; e = cl01(e * 3); p->r = p->r * (1 - e) + e * (.004f + r * 1.1f); p->g = p->g * (1 - e) + e * (.005f + r * .85f); p->b = p->b * (1 - e) + e * (.007f + r * .55f); } }
}

/* ---- bloom, film curve, grain ---- */
static uint8_t tone[2048];
static V3 bl[62 * 62], bt[62 * 62];
static void tone_init(void) { int i; for (i = 0; i < 2048; i++) { float x = i * (4.f / 2048), y; x *= 1.15f; y = (x * (2.51f * x + .03f)) / (x * (2.43f * x + .59f) + .14f); y = cl01(y); y = sqrtf(y) * .86f + y * .14f; tone[i] = (uint8_t)(y * 255); } }
static void film(float grain, float warm)
{
    int x, y, k; u32 r = hsh((int)(S.t * 60), 5); (void)warm;
    for (y = 0; y < 60; y++) for (x = 0; x < 60; x++) { const V3 *a = &hd[(y * 4 + 1) * W + x * 4 + 1], *b = &hd[(y * 4 + 3) * W + x * 4 + 2], *c = &hd[(y * 4 + 2) * W + x * 4 + 3]; V3 s = v3((a->r + b->r + c->r) * .333f, (a->g + b->g + c->g) * .333f, (a->b + b->b + c->b) * .333f); float m = maxf(s.r, maxf(s.g, s.b)), q = m > .55f ? minf(1.2f, (m - .55f)) / m : 0; bl[(y + 1) * 62 + x + 1] = vk(s, q); }
    for (x = 0; x < 62; x++) { bl[x] = bl[62 + x]; bl[61 * 62 + x] = bl[60 * 62 + x]; } for (y = 0; y < 62; y++) { bl[y * 62] = bl[y * 62 + 1]; bl[y * 62 + 61] = bl[y * 62 + 60]; }
    for (k = 0; k < 3; k++) { memcpy(bt, bl, sizeof bl); for (y = 1; y < 61; y++) for (x = 1; x < 61; x++) { const V3 *q = bt + y * 62 + x; V3 *o = bl + y * 62 + x; o->r = q->r * .28f + (q[-1].r + q[1].r + q[-62].r + q[62].r) * .18f; o->g = q->g * .28f + (q[-1].g + q[1].g + q[-62].g + q[62].g) * .18f; o->b = q->b * .28f + (q[-1].b + q[1].b + q[-62].b + q[62].b) * .18f; } }
    for (y = 0; y < H; y++) { const V3 *p = hd + y * W; u32 *o = fb + y * W; const uint8_t *v = vig + y * W, *nt = ntex + ((y * 5 + (r & 255)) & 255) * 256; float fy = (y + .5f) * .25f + .5f; int iy = (int)fy; float ty = fy - iy; const V3 *a = bl + iy * 62, *b = a + 62;
        for (x = 0; x < W; x++) { float fx = (x & 3) * .25f + .125f; int ix = x >> 2; float g; V3 e; int cr, cg, cb; fx += .5f; if (fx >= 1) { fx -= 1; ix++; }
            { const V3 *s = a + ix, *t = b + ix; float w0 = (1 - fx) * (1 - ty), w1 = fx * (1 - ty), w2 = (1 - fx) * ty, w3 = fx * ty; e.r = s->r * w0 + s[1].r * w1 + t->r * w2 + t[1].r * w3; e.g = s->g * w0 + s[1].g * w1 + t->g * w2 + t[1].g * w3; e.b = s->b * w0 + s[1].b * w1 + t->b * w2 + t[1].b * w3; }
            g = v[x] * (512.f / 255) * (1 + (nt[(x * 7 + (r >> 8 & 255)) & 255] - 120) * grain); cr = (int)((p[x].r + e.r * .8f) * g); cg = (int)((p[x].g + e.g * .75f) * g); cb = (int)((p[x].b + e.b * .7f) * g);
            cr = cr < 0 ? 0 : cr > 2047 ? 2047 : cr; cg = cg < 0 ? 0 : cg > 2047 ? 2047 : cg; cb = cb < 0 ? 0 : cb > 2047 ? 2047 : cb; o[x] = RGB(tone[cr], tone[cg], tone[cb]); } }
}

/* ---- looks ---- */
#define NPAL 28
static const u32 PAL[NPAL] = { 0x05060c, 0x0b1020, 0x121c34, 0x1c2c4a, 0x2a4262, 0x3f5f7c, 0x628598, 0x93aeb2, 0x1a1210, 0x34221a, 0x5a3a22, 0x8a5a2c, 0xc08a40, 0xe8bc62, 0xf8e4a0, 0xfff8dc, 0x4a0e14, 0xa02420, 0xf05038, 0x0e3a2a, 0x1f8a55, 0x70e898, 0xc8d0c8, 0x24222a, 0x3c3a3c, 0x5c574e, 0x867e6c, 0xb4ab92 };
static uint8_t plut[32768];
static void look_init(void) { int i, k; for (i = 0; i < 32768; i++) { int r = (i >> 10) * 255 / 31, g = (i >> 5 & 31) * 255 / 31, b = (i & 31) * 255 / 31, bd = 1 << 30; for (k = 0; k < NPAL; k++) { int dr = r - (int)(PAL[k] >> 16), dg = g - (int)(PAL[k] >> 8 & 255), db = b - (int)(PAL[k] & 255), d = dr * dr * 3 + dg * dg * 4 + db * db * 2; if (d < bd) { bd = d; plut[i] = k; } } } }
static void look_apply(int look)
{
    int x, y;
    if (look == 1) {                                 /* INK: a scratchboard; light is what you scrape away */
        for (y = 0; y < H; y++) for (x = 0; x < W; x++) { u32 c = fb[y * W + x]; int r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255, l = (r * 5 + g * 9 + b * 2) >> 4, j = ntex[(y >> 1 & 255) * 256 + (x >> 1)] >> 6, a = (x + y + j) & 3, d = (x - y * 2 + j + 960) % 5, e = (y + (j >> 1)) & 1, m = maxf(r, maxf(g, b)), n = minf(r, minf(g, b)); u32 pap = C(0xf0e6cc), ink = C(0x0d0c10), o = ink;
            if (l > 34 && a == 0) o = mix(ink, pap, 120); if (l > 66 && a == 0) o = pap; if (l > 104 && d < 2) o = pap; if (l > 148 && (e || a < 2)) o = pap; if (l > 200) o = pap;
            if (m > 90 && (m - n) * 2 > m && (r > g * 3 / 2 || (g > r * 3 / 2 && g > b))) o = r > g ? C(0xd8402c) : C(0x3fae6c); fb[y * W + x] = o; }
    } else if (look == 2) {                          /* PIXEL: 120x120, 24 colours, dither only in the seams */
        static const int8_t B[4] = { -4, 2, 4, -2 };
        for (y = 0; y < H; y += 2) for (x = 0; x < W; x += 2) { u32 a = fb[y * W + x], b = fb[y * W + x + 1], c = fb[(y + 1) * W + x], e = fb[(y + 1) * W + x + 1], o; int d = B[(y & 2) | (x >> 1 & 1)], r = (int)(((a >> 16 & 255) + (b >> 16 & 255) + (c >> 16 & 255) + (e >> 16 & 255)) >> 2) + d, g = (int)(((a >> 8 & 255) + (b >> 8 & 255) + (c >> 8 & 255) + (e >> 8 & 255)) >> 2) + d, l = (int)(((a & 255) + (b & 255) + (c & 255) + (e & 255)) >> 2) + d;
            r = r < 0 ? 0 : r > 255 ? 255 : r; g = g < 0 ? 0 : g > 255 ? 255 : g; l = l < 0 ? 0 : l > 255 ? 255 : l; o = C(PAL[plut[(r >> 3) << 10 | (g >> 3) << 5 | (l >> 3)]]); fb[y * W + x] = fb[y * W + x + 1] = fb[(y + 1) * W + x] = fb[(y + 1) * W + x + 1] = o; }
    }
}
