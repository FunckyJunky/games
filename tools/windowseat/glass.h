/* glass.h - the window itself.
 * The camera is focused on the glass, so the world outside is one soft blur with bokeh discs - and every drop is a small lens that shows it
 * sharp, tiny and upside down.  The glass keeps a memory: breath, wet tracks, dirt, ice (two ring buffers that scroll with the race). */
#define RH 256
enum { MT_NONE, MT_DIRT, MT_ICE, MT_SOAP, MT_ROAD };
static uint8_t fog[RH][W], mat[RH][W], fogb[RH][W];           /* breath now, what lies on the glass, breath it goes back to */
static u32 gb[62 * 62], blu[W * H];                             /* the blurred world, small and big */
static inline u32 avg(u32 a, u32 b) { return (((a ^ b) & 0xfefefefeu) >> 1) + (a & b); }
static inline u32 addc(u32 p, int r, int g, int b) { r += (p >> 16) & 255; g += (p >> 8) & 255; b += p & 255; return RGB(r > 255 ? 255 : r < 0 ? 0 : r, g > 255 ? 255 : g < 0 ? 0 : g, b > 255 ? 255 : b < 0 ? 0 : b); }
/* lights outside: soft discs when out of focus */
static struct { float x, y, r; u32 c; } BK[48]; static int nbk;
static void lite(float x, float y, float r, u32 c) { if (nbk < 48 && x > -20 && x < 260 && y > -20 && y < 260) { BK[nbk].x = x; BK[nbk].y = y; BK[nbk].r = r; BK[nbk++].c = c; } }

static void blur_make(int passes)                               /* scn -> gb */
{
    static u32 t[62 * 62]; int x, y, k;
    for (y = 0; y < 60; y++) { const u32 *a = scn + (y * 4) * W, *b = a + 2 * W; u32 *o = gb + (y + 1) * 62 + 1; for (x = 0; x < 60; x++, a += 4, b += 4) o[x] = avg(avg(a[0], b[2]), avg(a[2], b[0])); }
    for (k = 0; k < passes; k++) {
        for (y = 1; y < 61; y++) { u32 *r = gb + y * 62, *o = t + y * 62; r[0] = r[1]; r[61] = r[60]; for (x = 1; x < 61; x++) o[x] = avg(r[x], avg(r[x - 1], r[x + 1])); }
        memcpy(t, t + 62, 62 * 4); memcpy(t + 61 * 62, t + 60 * 62, 62 * 4);
        for (y = 1; y < 61; y++) { u32 *o = gb + y * 62, *r = t + y * 62; for (x = 1; x < 61; x++) o[x] = avg(r[x], avg(r[x - 62], r[x + 62])); }
    }
    for (y = 1; y < 61; y++) { gb[y * 62] = gb[y * 62 + 1]; gb[y * 62 + 61] = gb[y * 62 + 60]; }
    memcpy(gb, gb + 62, 62 * 4); memcpy(gb + 61 * 62, gb + 60 * 62, 62 * 4);
}
static void glass_base(float sharp)                             /* fb and blu: the world out of focus, or in focus */
{
    int x, y, s = (int)(sharp * 256);
    for (y = 0; y < H; y++) {
        int gy = (y + 2) >> 2, f = ((y + 2) & 3) * 64; const u32 *a = gb + gy * 62, *b = a + 62; u32 *o = blu + y * W, p = mix(a[0], b[0], f), q = mix(a[1], b[1], f), m = avg(p, q);
        o[0] = m; o[1] = avg(m, q); p = q;
        for (x = 0; x < 59; x++) { q = mix(a[x + 2], b[x + 2], f); m = avg(p, q); o[x * 4 + 2] = p; o[x * 4 + 3] = avg(p, m); o[x * 4 + 4] = m; o[x * 4 + 5] = avg(m, q); p = q; }
        o[238] = p; o[239] = p;
        if (s <= 0) memcpy(fb + y * W, o, W * 4); else if (s >= 256) memcpy(fb + y * W, scn + y * W, W * 4); else { u32 *d = fb + y * W; const u32 *c = scn + y * W; for (x = 0; x < W; x++) d[x] = mix(o[x], c[x], s); }
    }
}
static void bokeh(float k)
{
    int i, x, y;
    for (i = 0; i < nbk; i++) {
        float r = BK[i].r, cx = BK[i].x, cy = BK[i].y, ri = r - 1.6f; int cr = (int)(((BK[i].c >> 16) & 255) * k), cg = (int)(((BK[i].c >> 8) & 255) * k), cb = (int)((BK[i].c & 255) * k), y0 = fli(cy - r), y1 = fli(cy + r) + 1;
        if (y0 < 0) y0 = 0;
        if (y1 > H) y1 = H;
        for (y = y0; y < y1; y++) {
            float d = y + .5f - cy, h = r * r - d * d, hi = ri * ri - d * d; int xa, xb, xc, xd; u32 *p = fb + y * W;
            if (h <= 0) continue;
            h = sqrtf(h); hi = hi > 0 ? sqrtf(hi) : 0; xa = fli(cx - h + .5f); xb = fli(cx + h + .5f); xc = fli(cx - hi + .5f); xd = fli(cx + hi + .5f);
            if (xa < 0) xa = 0;
            if (xb > W) xb = W;
            for (x = xa; x < xb; x++) { int e = x < xc || x >= xd ? 110 : 72; p[x] = addc(p[x], (cr * e) >> 8, (cg * e) >> 8, (cb * e) >> 8); }
        }
    }
}
/* breath, tracks, dirt and ice on top.  cam = world row at the top of the screen */
static uint8_t mist[64 * 64];
static void mist_init(void) { int i; for (i = 0; i < 4096; i++) { int x = i & 63, y = i >> 6, a = ntex[((y * 7) & 255) * 256 + ((x * 7) & 255)]; mist[i] = (uint8_t)clf(178 + (rnd(i, 9) - .5f) * 70 + (a - 128) * .22f, 90, 255); } }
static u32 dirt_c = 0xff54422e;
static void glass_fog(int cam, u32 tint, float k, float light)
{
    int x, y, K = (int)(k * 256), lr = (int)(((tint >> 16) & 255) * light), lg = (int)(((tint >> 8) & 255) * light), lb = (int)((tint & 255) * light); u32 half; lr = lr > 255 ? 255 : lr; lg = lg > 255 ? 255 : lg; lb = lb > 255 ? 255 : lb; half = (RGB(lr, lg, lb) >> 1) & 0x7f7f7f;
    for (y = 0; y < H; y++) {
        int wy = y + cam; const uint8_t *f = fog[wy & 255], *g = fog[(wy + 1) & 255], *m = mat[wy & 255], *ms = mist + (wy & 63) * 64, *nt = ntex + (wy & 255) * 256; u32 *p = fb + y * W; const u32 *b = blu + y * W;
        for (x = 0; x < W; x++) {
            int v = f[x], e;
            if (m[x] == MT_ICE) { int c = nt[(x * 3 + wy) & 255], q = nt[(x * 2 - wy) & 255], d = absf(c - q) < 14 ? 250 : 150 + (c >> 3); p[x] = mix(p[x], mix(half + ((b[x] >> 1) & 0x7f7f7f), C(0xeaf6ff), d - 110), 224); continue; }
            if (v > 2) { int t = (v * ms[(x + (wy >> 6) * 17) & 63]) >> 8; t = (t * K) >> 8; p[x] = mix(p[x], ((b[x] >> 1) & 0x7f7f7f) + half, t); }
            e = v - g[x + (x < W - 1)]; if (e > 14 || e < -14) { e = e > 0 ? (e > 90 ? 34 : e * 3 / 8) : (e < -90 ? -26 : e * 9 / 32); p[x] = addc(p[x], e, e, e); }
            if (m[x] == MT_DIRT) { int q = (ntex[((wy + 91) & 255) * 256 + ((x + 7) & 255)] - 180) * 7, c = ms[(x * 3) & 63]; q = q > 110 ? 110 : q; p[x] = mix(p[x], dirt_c, (q * c) >> 8); }
            else if (m[x] == MT_SOAP) { int c = nt[(x * 5 + wy * 3) & 255]; p[x] = addc(p[x], 30 + (c >> 2), 36 + (c >> 2), 44 + (c >> 2)); }
        }
    }
}
static void wet(float x, float y, float r, int lvl)             /* a finger, a palm or a drop wipes the breath away */
{
    int i, j, x0 = fli(x - r), x1 = fli(x + r) + 1; float r2 = r * r; if (x0 < 0) x0 = 0; if (x1 > W) x1 = W;
    for (j = fli(y - r); j <= fli(y + r); j++) { float dy = j + .5f - y; uint8_t *f = fog[j & 255], *m = mat[j & 255]; for (i = x0; i < x1; i++) { float dx = i + .5f - x, d = dx * dx + dy * dy; if (d < r2) { int v = d > r2 * .55f ? (int)(lvl + (d / r2 - .55f) * 150) : lvl; if (v < f[i]) f[i] = v; if (m[i] == MT_ICE && d < r2 * .8f) m[i] = 0; } } }
}
static void wetline(float x0, float y0, float x1, float y1, float r, int lvl) { float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); int n = (int)(l / (r * .55f)) + 1, i; for (i = 0; i <= n; i++) wet(x0 + dx * i / n, y0 + dy * i / n, r, lvl); }
static void refog(int y0, int y1, int sp) { int x, y; for (y = y0; y < y1; y++) { uint8_t *f = fog[y & 255], *b = fogb[y & 255]; for (x = 0; x < W; x++) if (f[x] + sp < b[x]) f[x] += sp; } }
static void glass_fill(int lvl) { int x, y; for (y = 0; y < RH; y++) for (x = 0; x < W; x++) { int v = lvl ? (int)clf(lvl + (ntex[y * 256 + x] - 128) * .28f, 0, 255) : 0; fog[y][x] = fogb[y][x] = v; } memset(mat, 0, sizeof mat); }

/* ---- a drop: one table of pixels per size and length; each pixel knows where in the world it looks ---- */
typedef struct { int8_t dx, dy; uint8_t a, add; int16_t mul; int32_t off; } Lpx;
typedef struct { Lpx *p; int n; } Lens; static Lens lens_[32][5];
static void lens_make(void)
{
    static Lpx tmp[2600]; int ri, si, x, y;
    for (ri = 2; ri < 32; ri++) for (si = 0; si < 5; si++) {
        float r = ri * .5f, st = 1 + si * .42f; int n = 0, R = (int)r + 2;
        if (r < 4 && si > 1) { lens_[ri][si] = lens_[ri][1]; continue; }
        for (y = -(int)(r * st) - 2; y <= R; y++) for (x = -R; x <= R; x++) {
            float v = y < 0 ? y / (r * st) : y / r, taper = y < 0 ? 1 - .34f * (si * .25f) * v * v : 1, u = x / (r * maxf(taper, .2f)), d2 = u * u + v * v, d = sqrtf(d2), a = (1 - d) * r + .5f, m, ad, k; Lpx *q;
            if (a <= 0 || n >= 2600) continue;
            q = &tmp[n++]; q->dx = x; q->dy = y; q->a = (uint8_t)(minf(a, 1) * 255);
            k = .5f + .5f * d2; q->off = (int)clf(116 - v * 96 * k, 18, 222) * W + (int)clf(120 - u * 92 * k, 26, 214);
            m = 1.32f - .95f * d2 * d2 * (v < 0 ? 1 : .55f) - (v < 0 ? -.18f * v : 0); if (r < 2.4f) m = 1.1f - .5f * d2;
            q->mul = (int)(clf(m, .16f, 1.5f) * 256);
            ad = 0; if (v > .1f) ad += 150 * sst(.62f, .98f, d) * sst(.1f, .7f, v);             /* the bright rim is at the bottom: light goes through and turns */
            { float hx = u + .38f, hy = v + .46f, h = 1 - (hx * hx * 3 + hy * hy * 5) * 3.2f; if (h > 0 && r >= 3) ad += 235 * minf(1, h * 2); else if (r < 3 && x == 0 && y == -(int)(r * .5f)) ad += 150; }
            q->add = (uint8_t)clf(ad, 0, 255);
        }
        lens_[ri][si].n = n; lens_[ri][si].p = malloc((n + 1) * sizeof(Lpx)); memcpy(lens_[ri][si].p, tmp, n * sizeof(Lpx));
    }
}
static u32 lens_t; static int lens_m;                           /* water with a little colour of its own (Nora's and Kit's drops) */
static void lens_draw(int cx, int cy, float r, int st, u32 tint, float bright)
{
    int ri = (int)(r * 2 + .5f), i, sh, B = (int)(bright * 256), tr = (tint >> 16) & 255, tg = (tint >> 8) & 255, tb = tint & 255; const Lens *l; const Lpx *q;
    if (ri < 2) ri = 2;
    if (ri > 31) ri = 31;
    if (st < 0) st = 0;
    if (st > 4) st = 4;
    l = &lens_[ri][st]; if (cy < -34 || cy > H + 34 || cx < -20 || cx > W + 20) return;
    sh = clf((cy - 120) * .1f, -12, 12); sh = sh * W + (int)clf((cx - 120) * .16f, -20, 20);
    for (i = 0, q = l->p; i < l->n; i++, q++) {
        int x = cx + q->dx, y = cy + q->dy, r_, g, b, m; u32 c, o; if ((unsigned)x >= W || (unsigned)y >= H) continue;
        c = scn[q->off + sh]; if (lens_m) c = mix(c, lens_t, lens_m); m = (q->mul * B) >> 8; r_ = (((c >> 16) & 255) * m + tr * q->add) >> 8; g = (((c >> 8) & 255) * m + tg * q->add) >> 8; b = ((c & 255) * m + tb * q->add) >> 8;
        o = RGB(r_ > 255 ? 255 : r_, g > 255 ? 255 : g, b > 255 ? 255 : b); fb[y * W + x] = q->a > 250 ? o : mix(fb[y * W + x], o, q->a);
    }
}
/* the light that a drop throws: a small dark side, and a bright caustic spot that dances under it */
static void caustic(float x, float y, float r, u32 c, float k, float t) { float w = .5f + .5f * sn(t * 5.1f + x); ell(x + 1.5f, y + r * 1.1f, r * 1.02f, r * .5f, C(0x02040a), .30f * k); ell(x + .5f + w, y + r * 1.42f, r * (.52f + .1f * w), r * .24f, c, .42f * k); ell(x + .5f - w, y + r * 1.5f, r * .26f, r * .13f, C(0xffffff), .40f * k); }

/* ---- finger writing: capital letters as strokes on a 6 x 8 grid ---- */
static const char *STK[96] = { [0] = "", ['!' - 32] = "3035/3738", ['\'' - 32] = "3032", [',' - 32] = "3729", ['-' - 32] = "1454", ['.' - 32] = "3738", ['?' - 32] = "02204062633435/3738", [':' - 32] = "3233/3637",
    ['0' - 32] = "30110305173857656351 30", ['1' - 32] = "123038", ['2' - 32] = "0220406263 0868", ['3' - 32] = "012040616344 24/4465674828 07", ['4' - 32] = "5806 0565/4042 48", ['5' - 32] = "600003 4365674828 07", ['6' - 32] = "6140200206284867655434 1405", ['7' - 32] = "006028", ['8' - 32] = "3412112040515234 05072848676534", ['9' - 32] = "6343240301204061 6648 2807",
    ['A' - 32] = "083068/1555", ['B' - 32] = "080040515344 04/446567 4808", ['C' - 32] = "614020020628 4867", ['D' - 32] = "080030626638 08", ['E' - 32] = "60000868/0444", ['F' - 32] = "600008/0444", ['G' - 32] = "6140200206284866 6444", ['H' - 32] = "0008/6068/0464", ['I' - 32] = "3038", ['J' - 32] = "5056381806", ['K' - 32] = "0008/600468", ['L' - 32] = "000868", ['M' - 32] = "0800346068",
    ['N' - 32] = "08006860", ['O' - 32] = "30110305173857656351 30", ['P' - 32] = "08004061634404", ['Q' - 32] = "3011030517385765635130/4668", ['R' - 32] = "08004061634404/3468", ['S' - 32] = "61402001032444656748 2807", ['T' - 32] = "0060/3038", ['U' - 32] = "000628486660", ['V' - 32] = "003860", ['W' - 32] = "0018335860", ['X' - 32] = "0068/6008", ['Y' - 32] = "003460/3438", ['Z' - 32] = "00600868" };
static float pen_x, pen_y; static int pen_on;
static float fingerw(const char *s, float sc) { float w = 0; for (; *s; s++) w += (*s == ' ' ? 5 : *s == 'I' || *s == '\'' || *s == '.' || *s == ',' || *s == '!' ? 4.4f : 8.6f) * sc; return w - 2.4f * sc; }
/* writes s in the breath, as far as "len" (in grid units of finger travel); drip = seconds since it was done */
static float finger(const char *s, float x, float y, float sc, float r, float len, float drip)
{
    float tot = 0; int li = 0; pen_on = 0;
    for (; *s; s++, li++) {
        const char *q = STK[(*s - 32) % 96]; float px_ = 0, py = 0, w = *s == ' ' ? 5 : *s == 'I' || *s == '\'' || *s == '.' || *s == ',' || *s == '!' ? 4.4f : 8.6f, ox = x + (w < 5 && *s != ' ' ? -2.2f * sc : 0); int up = 1;
        for (; q && *q; ) {
            float nx, ny, d; if (*q == ' ') { q++; continue; } if (*q == '/') { up = 1; q++; continue; }
            nx = ox + (q[0] - '0') * sc; ny = y + (q[1] - '0') * sc + sn(li * 2.1f) * sc * .3f; q += 2;
            if (up) { px_ = nx; py = ny; up = 0; tot += 1.5f; continue; }
            d = sqrtf((nx - px_) * (nx - px_) + (ny - py) * (ny - py)) / sc; if (tot >= len) { return tot + 99; }
            if (tot + d > len) { float t = (len - tot) / d; nx = px_ + (nx - px_) * t; ny = py + (ny - py) * t; pen_x = nx; pen_y = ny; pen_on = 1; }
            wetline(px_, py, nx, ny, r, 6); tot += d; px_ = nx; py = ny; if (pen_on) return tot + 99;
        }
        if (drip > 0 && *s != ' ' && rnd(li, 44) > .45f) { float ln = minf(drip * (4 + 7 * rnd(li, 45)), 10 + 44 * rnd(li, 46)); wetline(px_, py, px_ + sn(ln * .2f) * 1.5f, py + ln, r * .42f, 20); wet(px_ + sn(ln * .2f) * 1.5f, py + ln, r * .62f, 10); }
        x += w * sc;
    }
    return tot;
}
