/* render.h - pixel art that is really lit.  Every pixel has a colour, a direction it faces (nb) and a shine/glow (alpha of fb).
 * Lamps go into a coarse grid with their direction; resolve() then lights every pixel in a few clean tones, adds the dusty air and the
 * fog, and mixes the shade towards plum so that nothing ever turns grey.
 * alpha: 0..127 = how shiny, 128..255 = how much it glows by itself. */
static uint8_t nb[W * H];
#define NR(x, y) ((uint8_t)((((x) + 8) << 4) | ((y) + 8)))
#define N0 NR(0, 0)
#define M(h) ((u32)(h))                          /* matte */
#define SH_(h, g) ((u32)(h) | ((u32)(g) << 24))  /* shiny 0..127 */
#define EM(h) (0xff000000u | (u32)(h))           /* glows */
static int VH = 206; /* the picture; below it the guide */
#define LG 62
static int16_t G_[6][LG * LG];                   /* r g b dirx diry fog */
static u32 amb_c = 0x2a2238; static int air = 14;
static void lights_clear(void) { int i, r = (amb_c >> 16) & 255, g = (amb_c >> 8) & 255, b = amb_c & 255; for (i = 0; i < LG * LG; i++) { G_[0][i] = r; G_[1][i] = g; G_[2][i] = b; } memset(G_[3], 0, sizeof G_[3] * 3); }
static float cx0, cy0_, cx1, cy1_;               /* light stays inside its room */
static void lclip(float x0, float y0, float x1, float y1) { cx0 = x0; cy0_ = y0; cx1 = x1; cy1_ = y1; }
static void plight(float x, float y, float r, u32 c, float k)
{
    int x0 = fli(maxf(x - r, cx0) * .25f), x1 = fli(minf(x + r, cx1) * .25f), y0 = fli((maxf(y - r, cy0_) + 1) * .25f), y1 = fli((minf(y + r, cy1_) - 1) * .25f), i, j;
    float cr = ((c >> 16) & 255) * k, cg = ((c >> 8) & 255) * k, cb = (c & 255) * k, lu = (cr + cg + cb) * .333f, i2 = 1 / (r * r), h2 = r * r * .07f + 20;
    if (k <= .003f) return;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= LG) x1 = LG - 1;
    if (y1 >= LG) y1 = LG - 1;
    for (j = y0; j <= y1; j++) for (i = x0; i <= x1; i++) {
        float dx = x - (i * 4 + 2), dy = (j * 4 + 2) - y, d2 = dx * dx + dy * dy, a = 1 - d2 * i2, q; int n = j * LG + i;
        if (a <= 0) continue;
        a *= a; q = lu * a / sqrtf(d2 + h2);
        G_[0][n] += (int)(cr * a); G_[1][n] += (int)(cg * a); G_[2][n] += (int)(cb * a); G_[3][n] += (int)(dx * q); G_[4][n] += (int)(dy * q);
    }
}
static void fogput(float x, float y, float rx, float ry, float k)     /* k 0..255 */
{
    int x0 = fli(maxf(x - rx, cx0) * .25f), x1 = fli(minf(x + rx, cx1) * .25f), y0 = fli((maxf(y - ry, cy0_) + 1) * .25f), y1 = fli((minf(y + ry, cy1_) - 1) * .25f), i, j;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= LG) x1 = LG - 1;
    if (y1 >= LG) y1 = LG - 1;
    for (j = y0; j <= y1; j++) for (i = x0; i <= x1; i++) { float dx = (i * 4 + 2 - x) / rx, dy = (j * 4 + 2 - y) / ry, a = 1 - dx * dx - dy * dy; if (a > 0) { int v = G_[5][j * LG + i] + (int)(k * a); G_[5][j * LG + i] = v > 225 ? 225 : v; } }
}
static uint8_t tone[4][400], vig[W * H];
static void render_init(void)
{
    int b, i, x, y; static const float S[6] = { 26, 62, 98, 136, 178, 226 };            /* the tones, dark to light */
    for (b = 0; b < 4; b++) for (i = 0; i < 400; i++) { float f = i - 100 + (b - 1.5f) * 4.5f; int k = 0; while (k < 5 && f > (S[k] + S[k + 1]) * .5f) k++; tone[b][i] = (uint8_t)S[k]; }
    for (y = 0; y < H; y++) for (x = 0; x < W; x++) { float dx = (x - 119.5f) / 120, dy = (y - 102.f) / 112, d = dx * dx + dy * dy; vig[y * W + x] = (uint8_t)(255 - clf((d - .6f) * 58, 0, 84)); }
}
static void resolve(int y0, int y1, u32 fogc)
{
    static const uint8_t B[4][4] = { { 0, 2, 1, 3 }, { 3, 1, 2, 0 }, { 1, 3, 0, 2 }, { 2, 0, 3, 1 } }; int x, y, c, n;
    int fr = (fogc >> 16) & 255, fg = (fogc >> 8) & 255, fb_ = fogc & 255;
    for (n = 0; n < LG * (LG - 1); n++) { int lu = (G_[0][n] + G_[1][n] + G_[2][n]) / 3 + 1; if (lu > 112) { int q = (112 + (lu - 112) * 90 / (lu + 30)) * 256 / lu; G_[0][n] = G_[0][n] * q >> 8; G_[1][n] = G_[1][n] * q >> 8; G_[2][n] = G_[2][n] * q >> 8; } G_[3][n] = G_[3][n] * 26 / lu; G_[4][n] = G_[4][n] * 26 / lu; }
    for (y = y0; y < y1; y++) {
        int gy = (y - 2) >> 2, f = (y - 2) & 3; int16_t row[6][W + 8]; u32 *p = fb + y * W; const uint8_t *nn = nb + y * W, *v = vig + y * W, *bb = B[y & 3];
        if (y < 2) { gy = 0; f = 0; }
        for (c = 0; c < 6; c++) {
            const int16_t *a = G_[c] + gy * LG, *b = a + LG; int prev = a[0] * (4 - f) + b[0] * f; int16_t *o = row[c]; o[0] = o[1] = prev >> 2; o += 2;
            for (x = 0; x < 60; x++) { int nx = a[x + 1] * (4 - f) + b[x + 1] * f, d = nx - prev; if (x == 59) d = 0; o[0] = prev >> 2; o[1] = (prev + (d >> 2)) >> 2; o[2] = (prev + (d >> 1)) >> 2; o[3] = (prev + d - (d >> 2)) >> 2; o += 4; prev = nx; }
        }
        for (x = 0; x < W; x++) {
            u32 q = p[x]; int A = q >> 24, r = (q >> 16) & 255, g = (q >> 8) & 255, b = q & 255, lr = row[0][x], lg = row[1][x], lb = row[2][x], ff, F = row[5][x], m = v[x], N = nn[x], k, R, G, Bl;
            k = 104 + (((((N >> 4) - 8) * row[3][x] + ((N & 15) - 8) * row[4][x]) * 3) >> 2); k = k < -99 ? -99 : k > 299 ? 299 : k; ff = tone[bb[x & 3]][k + 100];
            R = (r * lr >> 7) * ff >> 7; G = (g * lg >> 7) * ff >> 7; Bl = (b * lb >> 7) * ff >> 7;
            if (A < 128) { if (A && ff > 160) { R += lr * A >> 7; G += lg * A >> 7; Bl += lb * A >> 7; } }
            else { int e = (A - 127) * 2; R += (r - R) * e >> 8; G += (g - G) * e >> 8; Bl += (b - Bl) * e >> 8; }
            if (F > 2) { int fr_ = fr * (60 + lr) >> 8, fg_ = fg * (60 + lg) >> 8, fl_ = fb_ * (60 + lb) >> 8; F += (bb[x & 3] - 1) * 5; if (F < 0) F = 0; R += (fr_ - R) * F >> 8; G += (fg_ - G) * F >> 8; Bl += (fl_ - Bl) * F >> 8; }
            R += lr * air >> 8; G += lg * air >> 8; Bl += lb * air >> 8;
            R = (R > 200 ? 200 + ((R - 200) >> 2) : R) * m >> 8; G = (G > 200 ? 200 + ((G - 200) >> 2) : G) * m >> 8; Bl = (Bl > 200 ? 200 + ((Bl - 200) >> 2) : Bl) * m >> 8;   /* film shoulder */
            R += (24 - R) > 0 ? (24 - R) >> 2 : 0; Bl += (34 - Bl) > 0 ? (34 - Bl) >> 1 : 0;                                                                        /* plum blacks */
            p[x] = 0xff000000u | ((R > 255 ? 255 : R) << 16) | ((G > 255 ? 255 : G) << 8) | (Bl > 255 ? 255 : Bl);
        }
    }
}

/* ---- things made of simple solids, baked once into sprites that carry their own directions ---- */
typedef struct { int w, h, ox, oy; u32 *c; uint8_t *n, *a; } Sp;
typedef struct { uint8_t k, pat, al; float x, y, z, x2, y2, z2, r, r2; u32 c, c2; } Prim;
static Prim P[96]; static int pn;
static Prim *pr(int k, float x, float y, float z, u32 c) { Prim *p = &P[pn < 95 ? pn++ : 95]; memset(p, 0, sizeof *p); p->k = k; p->x = x; p->y = y; p->z = z; p->c = c; p->al = 255; return p; }
static Prim *el(float x, float y, float z, float rx, float ry, u32 c) { Prim *p = pr(0, x, y, z, c); p->r = rx; p->r2 = ry; return p; }          /* egg */
static Prim *cp(float x, float y, float r, float x2, float y2, float r2, float z, u32 c) { Prim *p = pr(1, x, y, z, c); p->x2 = x2; p->y2 = y2; p->r = r; p->r2 = r2; return p; }   /* limb */
static Prim *bx(float x, float y, float w, float h, float z, u32 c) { Prim *p = pr(2, x, y, z, c); p->x2 = x + w; p->y2 = y + h; return p; }      /* plate with a soft edge */
static Prim *tz(float x, float yt, float wt, float yb, float wb, float z, u32 c) { Prim *p = pr(3, x, yt, z, c); p->y2 = yb; p->r = wt; p->r2 = wb; return p; }   /* round coat, shade, jar */
static Sp bake(int w, int h, int ox, int oy, float S, int line)
{
    Sp s; int x, y, i; float *zb = malloc(w * h * 4); s.w = w; s.h = h; s.ox = ox; s.oy = oy; s.c = calloc(w * h, 4); s.n = calloc(w * h, 1); s.a = calloc(w * h, 1);
    for (i = 0; i < w * h; i++) zb[i] = -1e9f;
    for (i = 0; i < pn; i++) {
        Prim *p = &P[i]; float bx0, bx1, by0, by1, sc = S; int X0, X1, Y0, Y1;
        if (p->k == 0) { bx0 = p->x - p->r; bx1 = p->x + p->r; by0 = p->y - p->r2; by1 = p->y + p->r2; } else if (p->k == 1) { float m = maxf(p->r, p->r2); bx0 = minf(p->x, p->x2) - m; bx1 = maxf(p->x, p->x2) + m; by0 = minf(p->y, p->y2) - m; by1 = maxf(p->y, p->y2) + m; }
        else if (p->k == 2) { bx0 = p->x; bx1 = p->x2; by0 = p->y; by1 = p->y2; } else { float m = maxf(p->r, p->r2) * .5f; bx0 = p->x - m; bx1 = p->x + m; by0 = p->y; by1 = p->y2; }
        X0 = fli(bx0 * sc + ox) - 1; X1 = fli(bx1 * sc + ox) + 1; Y0 = fli(by0 * sc + oy) - 1; Y1 = fli(by1 * sc + oy) + 1; if (X0 < 0) X0 = 0; if (Y0 < 0) Y0 = 0; if (X1 >= w) X1 = w - 1; if (Y1 >= h) Y1 = h - 1;
        for (y = Y0; y <= Y1; y++) for (x = X0; x <= X1; x++) {
            float u = (x + .5f - ox) / sc, v = (y + .5f - oy) / sc, z, nx = 0, ny = 0; int n = y * w + x; u32 c = p->c;
            if (p->k == 0) { float a = (u - p->x) / p->r, b = (v - p->y) / p->r2, d = a * a + b * b; if (d > 1) continue; z = p->z + sqrtf(1 - d) * minf(p->r, p->r2); nx = a; ny = -b; }
            else if (p->k == 1) { float dx = p->x2 - p->x, dy = p->y2 - p->y, l = dx * dx + dy * dy, t = l > 1e-5f ? cl01(((u - p->x) * dx + (v - p->y) * dy) / l) : 0, r = p->r + (p->r2 - p->r) * t, ex = u - p->x - dx * t, ey = v - p->y - dy * t, d = ex * ex + ey * ey; if (d > r * r) continue; z = p->z + sqrtf(r * r - d); nx = ex / r; ny = -ey / r; }
            else if (p->k == 2) { float e = 1.3f / minf(sc, 1.6f); if (u < p->x || u > p->x2 || v < p->y || v > p->y2) continue; z = p->z; if (u < p->x + e) nx = -.8f; if (u > p->x2 - e) nx = .8f; if (v < p->y + e) ny = .9f; if (v > p->y2 - e) ny = -.8f; }
            else { float t = (v - p->y) / (p->y2 - p->y), hw; if (t < 0 || t > 1) continue; hw = (p->r + (p->r2 - p->r) * t) * .5f; if (u < p->x - hw || u > p->x + hw) continue; nx = (u - p->x) / hw; z = p->z + sqrtf(maxf(0, 1 - nx * nx)) * hw * .7f; ny = .25f * (p->r2 > p->r ? 1 : -1); nx *= .95f; }
            if (z < zb[n]) continue;
            if (p->pat == 1 && ((int)((u + 200) * .5f) & 1)) c = p->c2;                                             /* stripes */
            if (p->pat == 2) { float q = n1(v * .9f + (float)(hsh(fli(u / 5), 7) & 15), fli(u * .4f)); c = mixc(c, p->c2, q > .6f ? .6f : 0); }     /* wood */
            if (p->pat == 3 && (fli(v * .5f + 100) & 1)) c = p->c2;                                                 /* bands */
            if (p->pat == 4) { float q = n1(u * .45f + 40, fli(v * .45f) + 9); if (q > .62f) { c = mixc(c, p->c2, .7f); nx *= .4f; } if (q > .8f) ny += .4f; }     /* wear: colour, relief and shine from one cause */
            if (p->pat == 5 && ((fli(u / 3 + 100) + fli(v / 3 + 100)) & 1)) c = p->c2;                              /* checks */
            if (line && nx > .66f && ny > -.35f && (c >> 24) < 128 && p->k < 2) c = mixc(c, (c & 0xff000000u) | 0xb8ccff, (nx + maxf(0, ny) * .4f - .6f) * 1.5f);      /* a cool rim from the window side */
            if (p->al < 255) { if (s.a[n]) { s.c[n] = mix(s.c[n], c, p->al); continue; } s.c[n] = c; s.a[n] = p->al; s.n[n] = NR((int)(clf(nx, -1, 1) * 7), (int)(clf(ny, -1, 1) * 7)); continue; }
            zb[n] = z; s.c[n] = c; s.a[n] = 255; s.n[n] = NR((int)(clf(nx, -1, 1) * 7), (int)(clf(ny, -1, 1) * 7));
        }
    }
    if (line) {                                                                         /* an ink line round it, in a dark version of its own colour */
        uint8_t *o = malloc(w * h); memcpy(o, s.a, w * h);
        for (y = 0; y < h; y++) for (x = 0; x < w; x++) { int n = y * w + x, k = -1; if (o[n]) continue; if (x && o[n - 1] > 200) k = n - 1; else if (x < w - 1 && o[n + 1] > 200) k = n + 1; else if (y && o[n - w] > 200) k = n - w; else if (y < h - 1 && o[n + w] > 200) k = n + w; if (k >= 0) { s.c[n] = mixc(C(0x1a0c1e), s.c[k] | 0xff000000u, .16f) & 0xffffffu; s.a[n] = 255; s.n[n] = N0; } }
        free(o);
    }
    free(zb); pn = 0; return s;
}
static int clY0 = 0, clY1 = 206;
/* mode 0 normal, 1 reflection (upside down, fading, wobbling by wet), 2 shadow */
static void blit(const Sp *s, int x, int y, int flip, float al, int mode, float wet, float t)
{
    int i, j, x0 = x - (flip ? s->w - s->ox : s->ox), y0 = y - s->oy, A = (int)(al * 256);
    for (j = 0; j < s->h; j++) {
        int sy = mode == 1 ? s->oy - 1 - j : j, yy = mode == 1 ? y + j : y0 + j, wob = 0, a2 = A; const u32 *c; const uint8_t *n, *a;
        if (sy < 0) break;
        if (yy < clY0 || yy >= clY1) continue;
        if (mode == 1) { a2 = A - j * 9; if (a2 <= 0) break; if (wet > 0) wob = (int)(sn(j * 1.3f + t * 5) * wet * 1.6f); }
        c = s->c + sy * s->w; n = s->n + sy * s->w; a = s->a + sy * s->w;
        for (i = 0; i < s->w; i++) {
            int sx = flip ? s->w - 1 - i : i, xx = x0 + i + wob, q, d;
            if ((unsigned)xx >= W || !a[sx]) continue;
            d = yy * W + xx; q = a[sx] * a2 >> 8;
            if (mode == 2) { u32 p = fb[d]; fb[d] = (p & 0xff000000u) | ((p & 0xfefefe) >> 1); if (q < 200) fb[d] = p; continue; }
            if (q >= 250) fb[d] = c[sx]; else fb[d] = mix(fb[d], c[sx], q);
            if (mode == 0 && q > 90) { uint8_t N = n[sx]; if (flip) N = (uint8_t)(((16 - (N >> 4)) << 4) | (N & 15)); nb[d] = N; }
        }
    }
}
/* soft shadow: a dithered dark copy */
static void shade_ell(float cx, float cy, float rx, float ry, float k)
{
    int x, y; for (y = fli(cy - ry); y <= fli(cy + ry); y++) { if (y < clY0 || y >= clY1) continue; for (x = fli(cx - rx); x <= fli(cx + rx); x++) { float a = (x - cx) / rx, b = (y - cy) / ry, d = 1 - a * a - b * b; if (d > 0 && (unsigned)x < W) { u32 p = fb[y * W + x]; fb[y * W + x] = (p & 0xff000000u) | (mix(p, 0x120818, (int)(256 * k * cl01(d * 1.6f))) & 0xffffff); } } }
}
static void rectc(int x, int y, int w, int h, u32 c, uint8_t n) { int i, j; for (j = y < clY0 ? clY0 : y; j < y + h && j < clY1; j++) for (i = x < 0 ? 0 : x; i < x + w && i < W; i++) { fb[j * W + i] = c; nb[j * W + i] = n; } }
static void dot(int x, int y, u32 c, float a) { if ((unsigned)x < W && y >= clY0 && y < clY1) { int n = y * W + x; fb[n] = a >= 1 ? c : mix(fb[n], c, (int)(a * 256)); } }
