/* clay.h - stop-motion clay without a GPU.  Every thing is a handful of lumps (balls, sausages, slabs); a lump writes its height into one height map, soft against the lumps of
 * its own body (smooth union), hard against the others.  Slopes of that map look up a light ball (a "matcap": the light of the scene painted on a sphere), so any number of lamps costs nothing per
 * pixel.  Thumb prints are pressed into the height, so they change light, gloss and rim at once.  One hand made everything: people, table things, letters. */
static float Z_[W * H]; static uint8_t M_[W * H], G_[W * H];      /* height, material, group */
typedef struct { float r, g, b, gloss, wax, em; } Mat; static Mat MT[64];
enum { MX_NONE, MX_OOMU, MX_OOMU2, MX_BELLY, MX_EYE, MX_PUP, MX_MOUTH, MX_LEAF, MX_BARK, MX_KRIT, MX_KRIT2, MX_FIN, MX_HORN, MX_SNAIL, MX_SHELL, MX_SHELL2, MX_BRASS, MX_WATER, MX_GLASS, MX_FISH, MX_FISH2, MX_STONE, MX_WAX, MX_FLAME, MX_WOOD, MX_ROOF, MX_WALL, MX_SUN, MX_ICE, MX_SKIN, MX_COAT, MX_HAIR, MX_CLOUD, MX_NIGHT, MX_RED, MX_TOOTH, MX_SONG, MX_HEART, MX_TILEO, MX_TILEK, MX_TILEN, MX_DARK, MX_WREN, MX_GOLD, MX_THINK, MX_N };
static void mat_set(int i, u32 c, float gloss, float wax, float em) { Mat *m = &MT[i]; m->r = (c >> 16 & 255) / 255.f; m->g = (c >> 8 & 255) / 255.f; m->b = (c & 255) / 255.f; m->gloss = gloss; m->wax = wax; m->em = em; }
static void mats_init(void)
{
    mat_set(MX_OOMU, 0x4f9c8c, .45f, .25f, 0); mat_set(MX_OOMU2, 0x2f6f78, .45f, .2f, 0); mat_set(MX_BELLY, 0x8cba94, .4f, .3f, 0); mat_set(MX_EYE, 0xfff6e0, 1.f, .1f, .06f); mat_set(MX_PUP, 0x1c1420, 1.6f, 0, 0); mat_set(MX_MOUTH, 0x4a1c30, .6f, .2f, 0);
    mat_set(MX_LEAF, 0x8cc850, .5f, .5f, 0); mat_set(MX_BARK, 0x7a5238, .2f, 0, 0); mat_set(MX_KRIT, 0xe07a34, .6f, .3f, 0); mat_set(MX_KRIT2, 0xa83c2c, .6f, .2f, 0); mat_set(MX_FIN, 0xffb050, .7f, 1.f, .05f); mat_set(MX_HORN, 0x3c2434, 1.f, 0, 0);
    mat_set(MX_SNAIL, 0xc8b0c0, .6f, .4f, 0); mat_set(MX_SHELL, 0x7c5a9c, .8f, .1f, 0); mat_set(MX_SHELL2, 0xd8a8d0, .8f, .1f, 0); mat_set(MX_BRASS, 0xe8b850, 1.8f, 0, 0); mat_set(MX_WATER, 0x58b8e8, 1.8f, .8f, .10f); mat_set(MX_GLASS, 0x98c0d8, 1.6f, .5f, 0);
    mat_set(MX_FISH, 0x88b0d8, 1.2f, .1f, 0); mat_set(MX_FISH2, 0xf08070, 1.f, .2f, 0); mat_set(MX_STONE, 0x9a94a0, .25f, 0, 0); mat_set(MX_WAX, 0xf4e4c0, .5f, 1.f, .05f); mat_set(MX_FLAME, 0xffc040, .2f, .5f, 1.f); mat_set(MX_WOOD, 0xb07844, .35f, 0, 0);
    mat_set(MX_ROOF, 0xc85040, .4f, 0, 0); mat_set(MX_WALL, 0xf0dcb4, .3f, .1f, 0); mat_set(MX_SUN, 0xffc838, .5f, .5f, .55f); mat_set(MX_ICE, 0xb8e8f8, 2.f, .7f, .1f); mat_set(MX_SKIN, 0xe09868, .3f, .4f, 0); mat_set(MX_COAT, 0x2c50b0, .25f, 0, 0); mat_set(MX_HAIR, 0x6a3c28, .5f, 0, 0);
    mat_set(MX_CLOUD, 0xf4ece4, .2f, .6f, .10f); mat_set(MX_THINK, 0x7c6c9c, .25f, .5f, .05f); mat_set(MX_NIGHT, 0x4a4a90, .4f, 0, 0); mat_set(MX_RED, 0xd83838, .9f, .3f, .1f); mat_set(MX_TOOTH, 0xfff0d8, 1.2f, .2f, 0); mat_set(MX_SONG, 0xb060c8, .8f, .2f, 0); mat_set(MX_HEART, 0xe84860, .9f, .4f, .06f);
    mat_set(MX_TILEO, 0x5fa898, .5f, 0, 0); mat_set(MX_TILEK, 0xd88848, .5f, 0, 0); mat_set(MX_TILEN, 0xe8d4b0, .4f, 0, 0); mat_set(MX_DARK, 0x3a2c40, .4f, 0, 0); mat_set(MX_WREN, 0xd0a040, .3f, 0, 0); mat_set(MX_GOLD, 0xffd060, 1.6f, .2f, .3f);
}
/* ---- a light ball: diffuse and gloss for 64x64 slopes ---- */
typedef struct { float x, y, z; u32 c; float k, wrap; } Lamp;     /* towards the lamp; y down */
typedef struct { Lamp key, fill, rim; u32 amb; } Rig;
typedef struct { uint16_t d[4096][4]; } Ball;                     /* r g b (256 = 1), gloss */
static Ball ball[2]; static uint8_t slut[2200];                    /* slope -> 0..63, finer near flat */
static float slv[64];
static void clay_init(void) { int i; mats_init(); for (i = 0; i < 64; i++) { float t = (i - 31.5f) / 31.5f; slv[i] = t * .9f / (1.06f - absf(t)); } for (i = 0; i < 2200; i++) { float s = (i - 1096) / 128.f; int k = 0; while (k < 63 && absf(slv[k + 1] - s) <= absf(slv[k] - s)) k++; slut[i] = k; } }
static void ball_make(Ball *b, const Rig *r)
{
    int i, j, q; const Lamp *l3[3]; float am[3] = { (r->amb >> 16 & 255) / 255.f, (r->amb >> 8 & 255) / 255.f, (r->amb & 255) / 255.f }; l3[0] = &r->key; l3[1] = &r->fill; l3[2] = &r->rim;
    for (j = 0; j < 64; j++) for (i = 0; i < 64; i++) {
        float nx = -slv[i], ny = -slv[j], il = 1 / sqrtf(nx * nx + ny * ny + 1), c[3], sp = 0, nz; nx *= il; ny *= il; nz = il;
        { float up = .5f - .5f * ny; for (q = 0; q < 3; q++) c[q] = am[q] * (.55f + .45f * up); }
        for (q = 0; q < 3; q++) { const Lamp *l = l3[q]; float d = nx * l->x + ny * l->y + nz * l->z, k; d = (d + l->wrap) / (1 + l->wrap); if (d < 0) d = 0; if (q == 2) { k = 1 - nz; d *= k * k * 2.6f; } d *= l->k; c[0] += d * (l->c >> 16 & 255) / 255.f; c[1] += d * (l->c >> 8 & 255) / 255.f; c[2] += d * (l->c & 255) / 255.f;
            if (q < 2) { float hx = l->x, hy = l->y, hz = l->z + 1, hl = 1 / sqrtf(hx * hx + hy * hy + hz * hz), s = (nx * hx + ny * hy + nz * hz) * hl; if (s > 0) { s *= s; s *= s; s *= s; s *= s; s *= s; sp += s * l->k * (q ? .4f : 1.f); } } }
        { uint16_t *o = b->d[j * 64 + i]; for (q = 0; q < 3; q++) o[q] = (uint16_t)minf(1000, c[q] * 256); o[3] = (uint16_t)minf(255, sp * 150); }
    }
}
/* ---- thumb prints: ridges round a few centres, and soft lumps ---- */
static int8_t ftex[128 * 128];
static void finger_init(void)
{
    int x, y, i; for (y = 0; y < 128; y++) for (x = 0; x < 128; x++) {
        float v = 0, best = 1e9f; int bi = 0; for (i = 0; i < 9; i++) { float dx = x - rnd(i, 11) * 128, dy = y - rnd(i, 12) * 128, d; dx -= 128 * fli(dx / 128 + .5f); dy -= 128 * fli(dy / 128 + .5f); dx *= 1 + .5f * rnd(i, 13); d = sqrtf(dx * dx + dy * dy + 1); if (d < best) { best = d; bi = i; } }
        { float w = cl01(1.25f - best / 24); v = sn(best * (1.75f + .3f * rnd(bi, 14)) + ntex[(y * 2) * 256 + x * 2] * .02f) * .42f * w; }
        v += (ntex[(y * 2) * 256 + x * 2] - 128) * (1 / 128.f) * 1.25f + (rnd(x, y * 7) - .5f) * .16f; ftex[y * 128 + x] = (int8_t)clf(v * 60, -127, 127); }
}
/* ---- the camera of the clay ---- */
static struct { float x, y, z; } CAM = { 0, 0, 1 }; static int boil; static float print_ = 1; static int cy0 = 0, cy1 = H;     /* rows to draw */
static int bx0, bx1, by0, by1;                                                              /* what has clay on it */
static void clay_clear(int y0, int y1) { int i; cy0 = y0; cy1 = y1; for (i = y0 * W; i < y1 * W; i++) Z_[i] = -900; memset(M_ + y0 * W, 0, (y1 - y0) * W); memset(G_ + y0 * W, 0, (y1 - y0) * W); bx0 = W; bx1 = 0; by0 = H; by1 = 0; }
#define SX(a_) (120 + ((a_) - CAM.x) * CAM.z)
#define SY(a_) (100 + ((a_) - CAM.y) * CAM.z)
static inline void clay_box(int *x0, int *x1, int *y0, int *y1) { if (*x0 < 0) *x0 = 0; if (*y0 < cy0) *y0 = cy0; if (*x1 > W) *x1 = W; if (*y1 > cy1) *y1 = cy1; if (*x0 < bx0) bx0 = *x0; if (*x1 > bx1) bx1 = *x1; if (*y0 < by0) by0 = *y0; if (*y1 > by1) by1 = *y1; }
static inline void put(int p, float z, int m, int g, float k)
{
    float o = Z_[p]; if (G_[p] == g && k > 0) { float h = k - absf(z - o); if (z > o) M_[p] = m; if (h > 0) Z_[p] = maxf(z, o) + h * h / (4 * k); else if (z > o) Z_[p] = z; } else if (z > o) { Z_[p] = z; M_[p] = m; G_[p] = g; }
}
static inline float fpr(int tx, int ty) { return ftex[(ty & 127) * 128 + (tx & 127)]; }
/* a ball or egg.  (x, y) middle, z height of the middle, r radii; k how soft it melts into its body */
static void egg(float x, float y, float z, float rx, float ry, float rz, int m, int g, float k)
{
    float s = CAM.z, cx = SX(x), cy = SY(y), ax = rx * s, ay = ry * s, az = rz * s, ix, iy, bz = z * s, is = 1.1f / s, fk = print_ * .0075f * s; int x0 = fli(cx - ax), x1 = fli(cx + ax) + 1, y0 = fli(cy - ay), y1 = fli(cy + ay) + 1, i, j, ox = (int)(rx * 7 + x * 0) + boil * 37, oy = (int)(ry * 5) + boil * 53; if (ax < .4f || ay < .4f) return; if (rx < 7) fk *= .35f; k *= s;
    clay_box(&x0, &x1, &y0, &y1); if (x0 >= x1) return; ix = 1 / ax; iy = 1 / ay;
    for (j = y0; j < y1; j++) { float v = (j + .5f - cy) * iy, w = 1 - v * v; int ty = (int)((j - cy) * is) + oy; if (w <= 0) continue; for (i = x0; i < x1; i++) { float u = (i + .5f - cx) * ix, d = w - u * u; if (d > 0) put(j * W + i, bz + az * sqrtf(d) + fk * fpr((int)((i - cx) * is) + ox + 640, ty + 640), m, g, k); } }
}
/* a sausage from a to b */
static void saus(float xa, float ya, float za, float ra, float xb, float yb, float zb, float rb, int m, int g, float k)
{
    float s = CAM.z, ax = SX(xa), ay = SY(ya), bx = SX(xb), by = SY(yb), r0 = ra * s, r1 = rb * s, z0 = za * s, z1 = zb * s, dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy, il = l2 > .01f ? 1 / l2 : 0, rm = maxf(r0, r1) + 1, fk = print_ * .0035f * s; int x0 = fli(minf(ax, bx) - rm), x1 = fli(maxf(ax, bx) + rm) + 1, y0 = fli(minf(ay, by) - rm), y1 = fli(maxf(ay, by) + rm) + 1, i, j; k *= s;
    clay_box(&x0, &x1, &y0, &y1); if (x0 >= x1) return;
    for (j = y0; j < y1; j++) { float py = j + .5f - ay; int xs = x0, xe = x1; if (dy > 2 || dy < -2) { float t0 = cl01((py - rm) / dy), t1 = cl01((py + rm) / dy), u = ax + dx * t0, v = ax + dx * t1, q; if (u > v) { q = u; u = v; v = q; } if (fli(u - rm) > xs) xs = fli(u - rm); if (fli(v + rm) + 1 < xe) xe = fli(v + rm) + 1; }
        for (i = xs; i < xe; i++) { float px_ = i + .5f - ax, t = cl01((px_ * dx + py * dy) * il), ex = px_ - dx * t, ey = py - dy * t, r = r0 + (r1 - r0) * t, d = r * r - ex * ex - ey * ey; if (d > 0) put(j * W + i, z0 + (z1 - z0) * t + sqrtf(d) + fk * fpr(i + boil * 31, j + boil * 17), m, g, k); } }
}
/* a flat piece with round edges: up to 8 corners, clockwise on the screen */
static void slab(const float *p, int n, float z, float bev, int m, int g)
{
    float s = CAM.z, qx[8], qy[8], nx[8], ny[8], nc[8], b = bev * s, ib = 1 / b, zz = z * s, fk = print_ * .0045f * s, lx = 1e9f, hx = -1e9f, ly = 1e9f, hy = -1e9f; int i, j, q, x0, x1, y0, y1;
    for (q = 0; q < n; q++) { qx[q] = SX(p[q * 2]); qy[q] = SY(p[q * 2 + 1]); lx = minf(lx, qx[q]); hx = maxf(hx, qx[q]); ly = minf(ly, qy[q]); hy = maxf(hy, qy[q]); }
    for (q = 0; q < n; q++) { int r = (q + 1) % n; float ex = qx[r] - qx[q], ey = qy[r] - qy[q], l = 1 / sqrtf(ex * ex + ey * ey + 1e-6f); nx[q] = -ey * l; ny[q] = ex * l; nc[q] = -(nx[q] * qx[q] + ny[q] * qy[q]); }
    x0 = fli(lx); x1 = fli(hx) + 1; y0 = fli(ly); y1 = fli(hy) + 1; clay_box(&x0, &x1, &y0, &y1);
    for (j = y0; j < y1; j++) for (i = x0; i < x1; i++) { float d = 1e9f, e; for (q = 0; q < n; q++) { e = nx[q] * (i + .5f) + ny[q] * (j + .5f) + nc[q]; if (e < d) d = e; } if (d > 0) { float h = zz + fk * fpr(i + (int)(z * 9) + boil * 29, j + boil * 13); if (d < b) { e = 1 - d * ib; h -= b * (1 - sqrtf(1 - e * e)); } put(j * W + i, h, m, g, 0); } }
}
static void box(float x, float y, float w, float h, float z, float bev, int m, int g) { float p[8] = { x, y, x + w, y, x + w, y + h, x, y + h }; slab(p, 4, z, bev, m, g); }
/* ---- light the clay into fb.  split: the column where the light of the left (warm) half becomes that of the right half ---- */
static int shx = -9, shy = -13;                                 /* where the shadow comes from, in pixels */
static void clay_light(float split, float soft)
{
    static const uint8_t B8[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; int x, y; static uint16_t alb[64][4]; int i; if (by0 < 1) by0 = 1; if (by1 > H - 1) by1 = H - 1;
    for (i = 0; i < 64; i++) { alb[i][0] = (uint16_t)(MT[i].r * 256); alb[i][1] = (uint16_t)(MT[i].g * 256); alb[i][2] = (uint16_t)(MT[i].b * 256); }
    if (by0 < cy0) by0 = cy0; for (y = by0; y < by1; y++) {
        const float *z = Z_ + y * W; const uint8_t *m = M_ + y * W; u32 *o = fb + y * W; int a = bx0 < 1 ? 1 : bx0, b = bx1 > W - 1 ? W - 1 : bx1, ys = y + shy < cy0 ? cy0 : y + shy, ys2 = y + (shy >> 1) - 1 < cy0 ? cy0 : y + (shy >> 1) - 1; const float *zs = Z_ + ys * W, *zt = Z_ + ys2 * W;
        for (x = a; x < b; x++) { int k = m[x], sx, sy, r, g, bl, sh, sp, w; const uint16_t *d, *e; float zc, dx, dy, q; if (!k) continue; zc = z[x];
            dx = (z[x + 1] - z[x - 1]) * .5f; dy = (z[x + W] - z[x - W]) * .5f; dx = dx > 7.9f ? 7.9f : dx < -7.9f ? -7.9f : dx; dy = dy > 7.9f ? 7.9f : dy < -7.9f ? -7.9f : dy; { int di = B8[((y & 3) << 2) | (x & 3)]; sx = slut[(int)(dx * (128 + 0) + 1096 + (di - 7.5f) * (.22f + absf(dx) * .5f))]; sy = slut[(int)(dy * 128 + 1096 + (((di * 7) & 15) - 7.5f) * (.22f + absf(dy) * .5f))]; }
            q = 0; { int xs = x + shx < 0 ? 0 : x + shx, xt = x + (shx >> 1) < 0 ? 0 : x + (shx >> 1); float h = zs[xs] - zc - 14; if (h > 0) q = h * 8; h = zt[xt] - zc - 7; if (h > 0) q += h * 10; } sh = 256 - (q > 118 ? 118 : (int)q);
            d = ball[0].d[sy * 64 + sx]; e = ball[1].d[sy * 64 + sx]; w = (int)((x - split) * soft * 256 + 128); w = w < 0 ? 0 : w > 256 ? 256 : w;
            r = (d[0] * (256 - w) + e[0] * w) >> 8; g = (d[1] * (256 - w) + e[1] * w) >> 8; bl = (d[2] * (256 - w) + e[2] * w) >> 8; sp = (d[3] * (256 - w) + e[3] * w) >> 8;
            { const Mat *mm = &MT[k]; int wx = (int)(mm->wax * 90), em = (int)(mm->em * 256), gs = (int)(sp * mm->gloss) * sh >> 8; int s2 = sh + ((256 - sh) * wx >> 8); r = ((r + wx * 2 / 3) * s2 >> 8) + em; g = ((g + wx / 3) * s2 >> 8) + em; bl = ((bl + wx / 4) * (s2 - ((256 - sh) >> 4)) >> 8) + em; r = (alb[k][0] * r >> 8) + gs; g = (alb[k][1] * g >> 8) + gs; bl = (alb[k][2] * bl >> 8) + (gs * 15 >> 4); }
            r = r > 255 ? 255 : r; g = g > 255 ? 255 : g; bl = bl > 255 ? 255 : bl; o[x] = RGB(r, g, bl); }
        /* soft edges: where the height jumps, half of the neighbour */
        for (x = a + 1; x < b - 1; x++) { float dz = z[x] - z[x - 1]; if ((dz > 9 || dz < -9) && (m[x] || m[x - 1])) o[dz > 0 ? x : x - 1] = mix(o[x], o[x - 1], 128); }
    }
    for (y = by0 + 1; y < by1; y++) { const float *z = Z_ + y * W; u32 *o = fb + y * W; for (x = bx0; x < bx1; x++) { float dz = z[x] - z[x - W]; if (dz > 9 || dz < -9) { if (dz > 0) o[x] = mix(o[x], o[x - W], 110); else o[x - W] = mix(o[x - W], o[x], 110); } } }
}
