/* face.h - Sjaak after Oleksiy's own picture: a dark panel, a red lens, a knob, a switch and an oscilloscope.
 * The panel is lit once at start; the lens, the knob, the switch and the scope live.  Jokes are painted in fb[] with alpha:
 * inside the glass they turn into green phosphor, outside it only the ones that break out of it are shown. */
#define GX0 11
#define GX1 229
#define GY0 118
#define GY1 199
#define EX 61
#define EY 59
#define KX 148
#define KY 74
#define SX 206
#define SY 72
static u32 panel[W * H], ink[W * H]; static uint8_t ph[W * H], grid_[W * H], glass[W * H]; 
typedef struct { float lid, brow, px, py, pup, hue, open, knob, sw, glow; } Face;
static u32 hsv(float h, float s, float v) { float r = cl01(absf(h * 6 - 3) - 1), g = cl01(2 - absf(h * 6 - 2)), b = cl01(2 - absf(h * 6 - 4)); return RGB((int)(255 * v * (1 - s + s * r)), (int)(255 * v * (1 - s + s * g)), (int)(255 * v * (1 - s + s * b))); }
static u32 grey(float v, float warm) { v = cl01(v) * 255; return RGB((int)clf(v * (.93f + warm), 0, 255), (int)clf(v * .985f, 0, 255), (int)clf(v * (1.09f - warm), 0, 255)); }
static float rbox(float x, float y, float hx, float hy, float r) { float a = absf(x) - hx + r, b = absf(y) - hy + r, m = maxf(a, b); a = maxf(a, 0); b = maxf(b, 0); return sqrtf(a * a + b * b) + minf(m, 0) - r; }
static inline void beam(int x, int y, int v) { if ((unsigned)x < W && (unsigned)y < H && v > 0) { int q = ph[y * W + x] + v; ph[y * W + x] = q > 255 ? 255 : q; } }
static void dot(float x, float y, float v) { int ix = fli(x), iy = fli(y); float fx = x - ix, fy = y - iy; beam(ix, iy, (int)(v * (1 - fx) * (1 - fy))); beam(ix + 1, iy, (int)(v * fx * (1 - fy))); beam(ix, iy + 1, (int)(v * (1 - fx) * fy)); beam(ix + 1, iy + 1, (int)(v * fx * fy)); }
static void ray(float x0, float y0, float x1, float y1, float v) { float dx = x1 - x0, dy = y1 - y0, l = maxf(absf(dx), absf(dy)); int n = (int)l + 1, i; if (n > 400) return; for (i = 0; i < n; i++) dot(x0 + dx * i / n, y0 + dy * i / n, v); }
static void tx_small(int cx, int y, const char *s) { int w = tw(2, s, 0), x = cx - w / 2; for (; *s; s++) x += glyph(2, x, y, *s, C(0x8d96a0), 1); }
static void screw(int cx, int cy, float a0)
{
    int x, y; for (y = -7; y <= 7; y++) for (x = -7; x <= 7; x++) { float d = sqrtf((float)(x * x + y * y)), v; u32 *p = &panel[(cy + y) * W + cx + x]; if (d > 7) continue; if (d > 5.3f) { *p = mixc(*p, C(0x07080b), .75f * cl01(7 - d)); continue; }
        v = .5f - (x + y) * .055f; if (d > 4) v += (x + y < 0 ? .22f : -.2f); { float s = x * cs(a0) + y * sn(a0), q = -x * sn(a0) + y * cs(a0); if ((absf(s) < 1 && absf(q) < 3.6f) || (absf(q) < 1 && absf(s) < 3.6f)) v = .1f; } *p = grey(v, 0); }
}
static void bake(void)
{
    int x, y, i;
    for (y = 0; y < H; y++) for (x = 0; x < W; x++) {
        float d = rbox(x - 119.5f, y - 119.5f, 119, 119, 11), v = .175f - (y - 120) * .00022f - (x - 120) * .00012f + (ntex[((y * 5) & 255) * 256 + ((x * 5) & 255)] / 255.f - .5f) * .022f, e, r; u32 c;
        if (d > -3) { float up = (119.5f - y) / 119, lf = (119.5f - x) / 119; float m = maxf(absf(up), absf(lf)); v += .3f * (d + 3) / 3 * ((up == m || lf == m) ? .55f : -.3f); } if (d > -.8f) v = .03f; if (d > .5f) v = 0;
        c = grey(v, 0);
        d = rbox(x - 119.5f, y - 158.5f, 114, 45, 9); if (d < 0) { float k = cl01(-d / 5); v = (y < 158 ? .05f : .13f) + .12f * k * (y > 158); if (d > -1.5f) v = y < 150 ? .03f : .34f; c = grey(v + .03f, 0); }   /* frame round the glass */
        d = rbox(x - 119.5f, y - 158.5f, (GX1 - GX0) * .5f, (GY1 - GY0) * .5f, 6); glass[y * W + x] = d < 0; if (d < 1.5f && d >= 0) c = C(0x050608);
        e = sqrtf((x - EX + .0f) * (x - EX) + (y - EY + .0f) * (y - EY)); r = e;                                          /* the lens ring: chrome, turning from light to dark twice */
        if (r < 51 && r > 46) { float s = cl01((51 - r) / 5); c = mixc(c, C(0x06070a), s * (x + y > EX + EY ? .75f : .35f)); }
        if (r <= 46.5f && r > 32) { float nx = (x - EX) / (r + .01f), ny = (y - EY) / (r + .01f), q = (r - 32) / 14.5f, l = -nx * .62f - ny * .78f, b = 1 - absf(q * 2 - 1); v = .36f + (q > .5f ? l : -l * .7f) * .5f * (1 - b * .4f) + .22f * b * b; v += .16f * sn(nx * 5 + ny * 3.4f) * b; if (q < .12f) v = .07f; if (q > .94f) v *= .6f; c = mixc(c, grey(v, .02f), cl01((46.5f - r) * 1.2f)); }
        if (y > 200) { c = C(0x050608); if (y == 201) c = C(0x2c323c); }
        panel[y * W + x] = c;
        i = 0; if (glass[y * W + x]) { int gx = (x - 120 + 600) % 18, gy = (y - 158 + 600) % 16; if (gx == 0 || gy == 0) i = 26; if (x == 120 || y == 158) i = 36; } grid_[y * W + x] = i;
    }
    screw(12, 12, .5f); screw(227, 12, 1.1f); screw(12, 109, .2f); screw(227, 109, .9f);
    for (i = 0; i <= 20; i++) { float a = 2.45f + i * .19f; int k; for (k = 0; k < (i % 5 == 0 ? 10 : 6); k++) { float r = 22.5f + k * .5f; x = (int)(KX + cs(a) * r + .5f); y = (int)(KY + sn(a) * r + .5f); panel[y * W + x] = C(0xb9c0c8); } }
    memcpy(fb, panel, sizeof fb);
    { const char *s = "SJAAK-1990"; int w = tw(0, s, 1); text(0, 173 - w / 2, 23, s, C(0xd4d9de), 1, 1); tx_small(KX, 103, "GEDULD"); tx_small(SX, 103, "NUT"); }
    memcpy(panel, fb, sizeof fb);
}
static void fade(float dt) { int i, k = (int)(256 * cl01(1 - dt * 11)); for (i = GY0 * W; i < GY1 * W; i++) ph[i] = (ph[i] * k) >> 8; }
static int lox, loy, lylim = 200;
static void lens(const Face *f, float lev)
{
    int x, y; float g_ = f->glow * f->open, cx = EX + lox + f->px * .95f, cy = EY + loy + f->py * .95f, core = 5.5f * f->pup + lev * 3.5f, sh = cl01(f->lid) * 33, tilt = f->brow * .2f;
    for (y = -50; y <= 50; y++) for (x = -56; x <= 56; x++) {
        int X = EX + lox + x, Y = EY + loy + y; float r2 = x * x + y * y, r, d, q; u32 c; if ((unsigned)X >= W || Y < 0 || Y >= lylim) continue;
        if (r2 > 33 * 33) { r = sqrtf(r2); q = 1 - (r - 33) / 24; if (q > 0) { u32 p = fb[Y * W + X]; int a = (int)(q * q * (r < 47 ? 44 : 62) * g_ * (.55f + lev)); int rr = ((p >> 16) & 255) + a; fb[Y * W + X] = (p & 0xff00ffff) | ((rr > 255 ? 255 : rr) << 16); } continue; }      /* red light on the ring and the panel */
        r = sqrtf(r2); d = sqrtf((X - cx) * (X - cx) + (Y - cy) * (Y - cy));
        q = cl01(1 - d / 31); { float v = q * .42f + q * q * .7f + .06f * cl01(1 - r / 33), R = (.17f + v * 1.05f) * (.25f + .75f * g_) + .02f, G = cl01(1 - d / (core + 9)), B = cl01(1 - d / core); G = G * G * .55f + B * .5f; B = B * B * .5f; if (f->hue >= 0) { u32 k = hsv(f->hue, .9f, cl01(R)); c = mixc(k, C(0xffffff), (G * .7f) * g_); } else c = RGB((int)(255 * cl01(R)), (int)(255 * cl01(G * g_ + R * .06f)), (int)(255 * cl01(B * g_ + R * .05f))); }
        { float rr = absf(r - 27.5f); if (rr < 1.3f) c = mixc(c, C(0x1a0306), .55f * (1 - rr / 1.3f)); rr = absf(r - 19); if (rr < 1) c = mixc(c, C(0x2a0408), .35f * (1 - rr)); }
        if (sh > .5f) { float up = -33 + sh * 1.02f + x * tilt, dn = 33 - sh * .98f; if (y < up || y > dn) { float e = y < up ? up - y : y - dn; c = grey(.2f + (y < up ? .1f : 0) - r * .0035f + (e < 1.6f ? .2f : 0) + (((int)e % 6) == 5 ? -.07f : 0), 0); } }
        { float hx = x + 13, hy = y + 16, h = 1 - (hx * hx * .010f + hy * hy * .022f + hx * hy * -.012f); if (h > 0) c = mixc(c, C(0xffffff), h * .34f); hx = x - 14; hy = y - 18; h = 1 - (hx * hx + hy * hy) * .03f; if (h > 0) c = mixc(c, C(0xffb0a0), h * .16f); }
        if (r > 32) c = mixc(c, C(0x050405), r - 32); fb[Y * W + X] = c;
    }
}
static void knob(const Face *f)
{
    int x, y; float a = 2.45f + 3.8f * cl01(f->knob); 
    ell(KX + 3, KY + 5, 19, 18, C(0x000000), .45f);
    for (y = -18; y <= 18; y++) for (x = -18; x <= 18; x++) { float r = sqrtf((float)(x * x + y * y)), nx, ny, v; if (r > 18) continue; nx = x / (r + .01f); ny = y / (r + .01f);
        if (r > 13) { float g_ = nx * sn(a) - ny * cs(a); v = .30f - (nx * .6f + ny * .75f) * .24f + .1f * sn((nx + ny * 1.7f + g_) * 26); if (r > 17) v *= .5f; } else { v = .5f + .26f * sn(nx * ny * 6.3f + 1.2f) - (x + y) * .008f; if (r > 12) v += (x + y < 0 ? .25f : -.25f); }
        px(KX + x, KY + y, grey(v, .01f), cl01(18.4f - r)); }
    cap(KX + cs(a) * 5, KY + sn(a) * 5, 1.3f, KX + cs(a) * 15.5f, KY + sn(a) * 15.5f, 1.3f, C(0xff4a30), 1);
}
static void toggle(const Face *f)
{
    float q = f->sw * 2 - 1; ell(SX + 2, SY + 3, 12, 12, C(0), .45f); disc(SX, SY, 11, C(0x3b4048), 1); ring(SX, SY, 10, 1.6f, C(0x8c939c), 1); disc(SX, SY, 6.5f, C(0x15171b), 1);
    cap(SX + 2, SY + 3, 2.4f, SX + 4, SY + q * 15 + 4, 3.6f, C(0), .35f); cap(SX, SY, 2.4f, SX, SY + q * 16, 4.2f, C(0x868d96), 1); cap(SX - 1, SY, 1, SX - 1.3f, SY + q * 16, 1.7f, C(0xe6eaee), .9f);
}
/* what is painted in ink[] plus the beams, seen through the glass */
static uint8_t In_[W * H], gl[62 * 62], g2[62 * 62];
static int nrn_; static int (*nrc_)[4];
static void scope(float hue, float gain, int outside)
{
    static u32 lut[256], acc[256]; int x, y, i, dots = 0; (void)dots;
    for (i = 0; i < 256; i++) { float v = i / 255.f, s = v < .62f ? 1 : 1 - (v - .62f) * 2.f; lut[i] = mixc(C(0x04100f), hsv(hue, maxf(s, .1f) * .86f, 1), cl01(v * 1.3f)); acc[i] = mixc(C(0x100406), hsv(.015f, maxf(s, .1f) * .8f, 1), cl01(v * 1.9f)); }
    for (i = GY0 * W; i < GY1 * W; i++) if (glass[i]) { u32 c = ink[i]; int a = c >> 24, l = ((((c >> 16) & 255) * 5 + ((c >> 8) & 255) * 9 + (c & 255) * 2) >> 4), v = ((l * a) >> 8) + (((ph[i] + grid_[i]) * (256 - a)) >> 8); ph[i] = ph[i]; In_[i] = v > 255 ? 255 : v; }
    for (y = GY0 / 4; y < 50; y++) for (x = 0; x < 60; x++) { int s = 0, j; for (j = 0; j < 4; j++) { const uint8_t *p = In_ + (y * 4 + j) * W + x * 4; s += p[0] + p[1] + p[2] + p[3]; } gl[(y + 1) * 62 + x + 1] = s >> 4; }
    for (y = GY0 / 4; y < 51; y++) for (x = 1; x < 61; x++) { const uint8_t *p = gl + y * 62 + x; g2[y * 62 + x] = (p[0] * 4 + (p[-1] + p[1] + p[-62] + p[62]) * 2 + p[-63] + p[-61] + p[61] + p[63]) >> 4; }
    for (y = 0; y < 200; y++) for (x = 0; x < W; x++) { const uint8_t *p; int fx, fy, g_, v, r, gg; u32 c = ink[y * W + x]; i = y * W + x;
        if (!glass[i]) { if (outside && (c >> 24)) fb[i] = mix(fb[i], c | 0xff000000u, (int)(c >> 24) + 1); continue; }
        fx = (x + 2) & 3; fy = (y + 2) & 3; p = g2 + ((y + 2) >> 2) * 62 + ((x + 2) >> 2); g_ = (p[0] * (4 - fx) * (4 - fy) + p[1] * fx * (4 - fy) + p[62] * (4 - fx) * fy + p[63] * fx * fy) >> 4; r = (c >> 16) & 255; gg = (c >> 8) & 255;
        v = In_[i]; if (y & 1) v = v * 14 >> 4; v = (int)((v + (g_ * 9 >> 4)) * gain); if (v > 255) v = 255; fb[i] = (c >> 31) && r > gg * 2 && r > 90 ? acc[v] : lut[v];
        { int s = x - y; if (s > 8 && s < 40) fb[i] = mix(fb[i], C(0xbfe8ff), 9); } }
    for (i = 0; i < nrn_; i++) { int x0 = nrc_[i][0], x1 = nrc_[i][2], y0 = nrc_[i][1], y1 = nrc_[i][3]; for (y = y0 < 0 ? 0 : y0; y < y1 + 2 && y < 200; y++) for (x = x0; x < x1 + 2 && x < W; x++) { int q = y * W + x; if (x >= x1 || y >= y1) { if (x > x0 + 2 && y > y0 + 2) fb[q] = scl(fb[q], .55f); } else if (ink[q] >> 24) fb[q] = ink[q]; } }
}
