/* beach.h - the beach: sand that slumps and washes away, water that really runs, and the picture of both.
 * One grid, 160 x 150 cells.  Row 0 is out at sea, the last row is the dry sand.  Drawn front to back, column by column. */
#define GW 160
#define GD 150
#define NC (GW * GD)
static float bh[NC], wh[NC], qx[NC], qz[NC], orig[NC], wet[NC], foam[NC], foam2[NC], srf[NC], shd[NC];
static uint8_t hd[NC], lit[NC];                                        /* hd: 0 loose sand, 1 packed (castle), 2 rock, 3 marram grass, 4 brought sand */
static float tide = 0, simt; static float erK = 1, builder, wick = .012f, wreach = .93f;            /* erK: how strong the water is; builder: 1 = the waves carry sand to the shore */
#define IX(x, z) ((z) * GW + (x))
static inline float fexp(float x) { float y; if (x < -8) return 0; y = 1 + x * (1.f / 16); if (y < 0) return 0; y *= y; y *= y; y *= y; return y * y; }

static float beach_h(float x, float z) { float h = z < 48 ? -7 + z * .1417f : -.2f + (z - 48) * .098f; return h + .5f * sn(x * .061f + z * .03f) + .25f * sn(x * .13f - z * .07f + 2) ; }
static void beach_reset(float t) { int x, z; tide = t; builder = 0; for (z = 0; z < GD; z++) for (x = 0; x < GW; x++) { int i = IX(x, z); bh[i] = beach_h(x, z); wh[i] = maxf(0, t - bh[i]); qx[i] = qz[i] = foam[i] = wet[i] = 0; orig[i] = -99; hd[i] = 0; if (wh[i] > 0) wet[i] = 1; } }

/* ---- water: pipes between neighbours; the flow keeps its own speed, so it runs up the beach and falls back ---- */
static void water_step(void)
{
    int x, z, i; const float K = .20f, D = .9965f, LIM = .23f;
    for (i = 0; i < NC; i++) srf[i] = bh[i] + wh[i];
    for (z = 0; z < GD; z++) { float *q = qx + z * GW, *s = srf + z * GW, *w = wh + z * GW; for (x = 0; x < GW - 1; x++) { float v = q[x] * D + K * (s[x] - s[x + 1]), a = w[x] * LIM, b = -w[x + 1] * LIM; v = v > a ? a : v; v = v < b ? b : v; q[x] = v; } q[GW - 1] = 0; }
    for (z = 0; z < GD - 1; z++) { float *q = qz + z * GW, *s = srf + z * GW, *w = wh + z * GW; for (x = 0; x < GW; x++) { float v = q[x] * D + K * (s[x] - s[x + GW]), a = w[x] * LIM, b = -w[x + GW] * LIM; v = v > a ? a : v; v = v < b ? b : v; q[x] = v; } }
    for (z = 0; z < GD; z++) { float *w = wh + z * GW, *q = qx + z * GW, *p = qz + z * GW; if (z) for (x = 0; x < GW; x++) w[x] += p[x - GW] - p[x]; else for (x = 0; x < GW; x++) w[x] -= p[x]; for (x = 1; x < GW; x++) w[x] += q[x - 1] - q[x]; w[0] -= q[0]; for (x = 0; x < GW; x++) w[x] = w[x] < 0 ? 0 : w[x]; }
    for (z = 0; z < 5; z++) { float k = .10f - z * .018f; float *w = wh + z * GW, *b = bh + z * GW; for (x = 0; x < GW; x++) w[x] += (tide - b[x] - w[x]) * k; }
    for (z = 48; z < GD; z++) { float *w = wh + z * GW; for (x = 0; x < GW; x++) { float v = w[x] - .0016f; w[x] = v < 0 ? 0 : v; } }       /* it sinks into the sand */
}
static inline void move_sand(int a, int b, float e) { if (hd[a] == 2) return; bh[a] -= e; if (hd[b] != 2) bh[b] += e; if (hd[a] == 4 && !hd[b]) hd[b] = 4; }
/* ---- sand: the current carries it, waves eat at walls, wet walls slump ---- */
static void sand_step(int z0, int z1)
{
    int x, z, i, k;
    for (z = z0; z < z1; z++) for (x = 1; x < GW - 1; x++) {
        float w, vx, vz, s; i = IX(x, z); w = wh[i];
        if (w > .08f) {
            float iw = 1 / (w + .35f); vx = (qx[i] + qx[i - 1]) * .5f * iw; vz = (qz[i] + qz[i - GW]) * .5f * iw; s = absf(vx) + absf(vz); wet[i] = 1;
            if (s > .055f && w < 4.5f) { float e = (s - .055f) * erK * (hd[i] == 1 ? .30f : .36f); int j; if (e > .22f) e = .22f; if (builder > 0) { e *= .25f; } else if (vz > 0) e *= .30f; j = absf(vx) > absf(vz) ? (vx > 0 ? i + 1 : i - 1) : (vz > 0 ? i + GW : i - GW); if (bh[j] < srf[i] + .4f) move_sand(i, j, e); }
            { static const int N4[4] = { GW, 1, -1, -GW }; for (k = 0; k < 4; k++) { int j = i + N4[k]; float up = bh[j] - srf[i]; if (up > .25f && hd[j] != 2) {        /* a wall: water beats on it and gnaws at the foot */
                float in = k == 0 ? qz[i - GW] : k == 1 ? qx[i - 1] : k == 2 ? -qx[i] : -qz[i], e; if (in < 0) in = 0; e = (.026f + in * 2.0f + foam[i] * .05f) * erK * (w > 1.6f ? 1.6f : w) * (builder > 0 ? .2f : 1); if (e > .75f) e = .75f; if (e > up) e = up; bh[j] -= e; bh[i] += e * .32f; if (hd[j] == 3 && e > .05f) hd[j] = 0; if (wet[j] < .9f) wet[j] += .10f; } } }
        } else if (wet[i] > 0) { wet[i] -= .0022f; if (wet[i] < 0) wet[i] = 0; }
        if (hd[i] != 2) { static const int N2[4] = { 1, -1, GW, -GW }; float mx = hd[i] == 1 ? (wet[i] > .55f ? 1.5f : 22) : hd[i] == 4 ? 1.2f : hd[i] == 3 ? 3.0f : 1.5f; for (k = 0; k < 4; k++) { int j = i + N2[k]; float d = bh[i] - bh[j]; if (d > mx) { float e = (d - mx) * .22f; if (e > .9f) e = .9f; move_sand(i, j, e); } if (hd[i] == 1 && hd[j] == 1 && wet[i] > .57f && wet[j] < wet[i] * wreach) wet[j] += wick; } }          /* water creeps through the packed sand, and wet towers sink */
    }
}
static void bed_step(void) { int x, z; for (z = 1; z < 44; z++) for (x = 0; x < GW; x++) { int i = IX(x, z); float d = beach_h(x, z) - bh[i]; if (hd[i] != 4 && (d > .2f || d < -.2f)) bh[i] += d * .04f; } }     /* the deep sea takes the sand and makes its bed again */
/* white water: made where it is fast and shallow, carried along, fading */
static void foam_step(void)
{
    int x, z, i; memcpy(foam2, foam, sizeof foam);
    for (z = 2; z < GD - 2; z++) for (x = 2; x < GW - 2; x++) { float w, vx, vz, s, f; i = IX(x, z); w = wh[i]; if (w < .06f) { foam[i] *= .80f; continue; }
        { float iw = 1 / (w + .3f); vx = qx[i] * iw * 5; vz = qz[i] * iw * 5; } if (vx > 2) vx = 2; if (vx < -2) vx = -2; if (vz > 2) vz = 2; if (vz < -2) vz = -2;
        f = foam2[i - (int)(vx + (vx > 0 ? .5f : -.5f)) - GW * (int)(vz + (vz > 0 ? .5f : -.5f))] * (w > 2.5f ? .90f : .960f); s = absf(vx) + absf(vz) * .9f; s = s * .22f - .10f - w * .035f; if (s > 0) f += s * .7f; { float cr = srf[i] - srf[i + GW]; if (cr > .55f && w > .4f) f += (cr - .55f) * (w > 4 ? .30f : .45f); } foam[i] = f > 1.3f ? 1.3f : f; }
}
static void wave_add(float ax, float pw)                              /* a wave of yours: a hump of water with a push towards the land */
{
    int x, z; float sg = 9 + 5 * pw, amp = 2.4f + 6.8f * pw; int a = (int)(ax - sg * 2.6f), b = (int)(ax + sg * 2.6f); if (a < 0) a = 0; if (b >= GW) b = GW - 1;
    for (z = 4; z < 17; z++) for (x = a; x <= b; x++) { float u = (x - ax) / sg, v = (z - 10) / 5.f, e = fexp(-u * u * 1.1f - v * v); int i = IX(x, z); wh[i] += amp * e; qz[i] += amp * e * .60f; }
}
static void pull_at(float ax, float k)                               /* the undertow */
{
    int x, z, a = (int)ax - 11, b = (int)ax + 11; if (a < 1) a = 1; if (b > GW - 2) b = GW - 2;
    for (z = 30; z < 118; z++) for (x = a; x <= b; x++) { int i = IX(x, z); float u = (x - ax) / 11, f = (1 - u * u) * k; if (wh[i] > .1f && f > 0) { qz[i] -= f * minf(wh[i], 1.6f) * .05f; if (z > 46 && wh[i] < 3.5f && bh[i] > -1.5f) { float e = f * .050f * (hd[i] == 1 ? .8f : 1); int j = i + GW; move_sand(i, i - GW, e); if (bh[j] > srf[i] + .2f && hd[j] != 2 && hd[j] != 3) { float e2 = minf(bh[j] - srf[i], f * .13f * erK); bh[j] -= e2; bh[i] += e2 * .4f; wet[j] = 1; } foam[i] += .03f * f; } } }
}
static float wmean(int x0, int x1, int z) { float s = 0; int x, n = 0; for (x = x0; x <= x1; x++) if (x >= 0 && x < GW) { s += wh[IX(x, z)]; n++; } return n ? s / n : 0; }

/* ---- light and colour ---- */
typedef struct { u32 shade, mid, light, deep, shal, sky, sun, haze; float lx, lz, tan, hz, amb; u32 top, low; float cloud, glint; } Pal;    /* lx, lz: where the light comes from; tan: how high it stands; top, low: the sky */
enum { TH_MORN, TH_NOON, TH_GOLD, TH_GREY, TH_ROSE, TH_DUSK, TH_STORM, TH_CLEAR, NTH };
static const Pal PL[NTH] = {
    { 0x6f6f9c, 0xd9ae7c, 0xffe9bc, 0x0f5a72, 0x5cc2b4, 0xbfe4ea, 0xfff0c4, 0xd6e6e6, 1.0f, -.35f, .55f, .16f, .30f, 0x6fb4d4, 0xf6ead0, .4f, .9f },
    { 0x7a6e98, 0xe6bd80, 0xfff3cc, 0x075a80, 0x4cd0c0, 0xa8def2, 0xffffe8, 0xc4e6f0, .7f, -.55f, .85f, .05f, .34f, 0x3a94cc, 0xcfeef4, .5f, 1.f },
    { 0x71528c, 0xe0a066, 0xffe0a0, 0x145068, 0x58b8a4, 0xffd8a0, 0xffdc90, 0xf8d0a0, 1.2f, -.15f, .38f, .10f, .28f, 0x5a88b8, 0xffd696, .5f, 1.1f },
    { 0x64708e, 0xb8a084, 0xe8dcc0, 0x24505e, 0x6aa8a4, 0xc4d0d2, 0xf0f0e4, 0xbcc8cc, .8f, -.3f, .7f, .14f, .42f, 0x7c94a8, 0xd4dad6, 1.f, .3f },
    { 0x6e4a86, 0xda8c74, 0xffd0a8, 0x243f74, 0x6a9ab4, 0xf6a8a0, 0xffc49c, 0xf0a8a4, 1.35f, .1f, .30f, .12f, .28f, 0x5a5ca4, 0xffb894, .7f, 1.1f },
    { 0x3f3f78, 0x9c7a94, 0xf2bca4, 0x16275a, 0x46789c, 0x9a88c0, 0xffb890, 0x7a6ca4, 1.4f, .2f, .28f, .20f, .30f, 0x2e2e6a, 0xe08c8c, .6f, .8f },
    { 0x222b48, 0x5c6076, 0xa8b0b8, 0x0c1a30, 0x355a6c, 0x6a7c90, 0xc8d4e4, 0x3c4a62, .9f, -.4f, .6f, .22f, .34f, 0x141c30, 0x55647c, 1.f, .35f },
    { 0x6c74a4, 0xe8c48c, 0xfff6d4, 0x0a5c84, 0x50d2c8, 0xb0e2f4, 0xffffec, 0xcceaf2, .9f, -.45f, .60f, .06f, .34f, 0x3f98d0, 0xe4f4ee, .5f, 1.f } };
static u32 ramp[6][64], wtab[64], cskyhi, csky_, cfoam, cfoamS, cgl; static int curth = -1; static float glk;
static u32 ramp3(u32 a, u32 b, u32 c, float t) { return t < .5f ? mixc(a, b, t * 2) : mixc(b, c, t * 2 - 1); }
static void theme(int th)
{
    const Pal *P = &PL[th]; int i; if (curth == th) return; curth = th;
    for (i = 0; i < 64; i++) { float t = i / 63.f; u32 s = ramp3(C(P->shade), C(P->mid), C(P->light), t), w = mulc(ramp3(C(P->shade), C(P->mid), C(P->light), t * .84f), C(0xc49c84)); ramp[0][i] = s; ramp[1][i] = mixc(mulc(s, C(0xf4d6a4)), C(P->mid), .15f); ramp[2][i] = mixc(w, C(P->sky), .13f); ramp[3][i] = ramp3(mixc(C(P->shade), C(0x202638), .45f), mixc(C(0x8088a0), C(P->mid), .25f), mixc(C(0xd8dce0), C(P->light), .4f), t); ramp[4][i] = ramp3(mixc(C(P->shade), C(0x1c3a40), .5f), mixc(C(0x7c9a58), C(P->mid), .25f), mixc(C(0xd0dc90), C(P->light), .3f), t); ramp[5][i] = mixc(s, C(0xffe27c), .30f); }
    for (i = 0; i < 64; i++) { float d = i / 8.f, a = fexp(-d * .55f); wtab[i] = mixc(C(P->deep), C(P->shal), a); }
    cskyhi = mixc(C(P->top), C(P->sky), .4f); csky_ = C(P->sky); cfoam = mixc(C(0xffffff), C(P->light), .22f); cfoamS = mixc(C(0xffffff), C(P->shade), .42f); cgl = C(P->sun); glk = P->glint;
}
/* the light on every cell: slope, long soft shadows, and dark places close to walls */
static void light_cells(void)
{
    const Pal *P = &PL[curth]; int x, z, i; float lx = P->lx, lz = P->lz, tn = P->tan, k = lz < 0 ? -lz : lz;
    for (z = 0; z < GD; z++) { float *S = shd + z * GW, *s = srf + z * GW; const float kk = k > 1 ? 1 : k; S[0] = s[0];
        for (x = 1; x < GW; x++) { float o = S[x - 1]; if (lz < 0 && z > 0) o = o + (shd[IX(x - 1, z - 1)] - o) * kk; o -= tn; S[x] = s[x] > o ? s[x] : o; } }
    for (z = 1; z < GD - 1; z++) for (x = 1; x < GW - 1; x++) { float h, dx, dz, l, ao; int v; i = IX(x, z); h = srf[i]; dx = srf[i + 1] - srf[i - 1]; dz = srf[i + GW] - srf[i - GW]; dx = dx > 3 ? 3 : dx < -3 ? -3 : dx; dz = dz > 3 ? 3 : dz < -3 ? -3 : dz;
        l = .60f + dx * .20f * lx + dz * .16f * -lz + dz * .03f; if (l < .1f) l = .1f; { float sh = (shd[i] - h - .15f) * .9f; sh = sh < 0 ? 0 : sh > 1 ? 1 : sh; l *= 1 - sh * .74f; }
        ao = 0; if (z > 4 && z < GD - 4 && x > 3 && x < GW - 4) { float m = (bh[i - 3] + bh[i + 3] + bh[i - 3 * GW] + bh[i + 3 * GW]) * .25f - bh[i]; ao = m > 0 ? m * .10f : 0; if (ao > .34f) ao = .34f; }
        l = P->amb * .30f + l * (1 - P->amb * .12f) - ao; v = (int)(l * 212); lit[i] = v < 0 ? 0 : v > 252 ? 252 : v; }
    for (z = 0; z < GD; z++) { lit[IX(0, z)] = lit[IX(1, z)]; lit[IX(GW - 1, z)] = lit[IX(GW - 2, z)]; } memcpy(lit, lit + GW, GW); memcpy(lit + (GD - 1) * GW, lit + (GD - 2) * GW, GW);
}

/* ---- the camera and the picture ---- */
static struct { float x, h, d, f, hor; } cam; static float camshake;
static void cam_game(void) { cam.x = GW / 2; cam.h = 200; cam.d = 200; cam.f = 540; cam.hor = 262 - 200 * 2.7f; }
static uint8_t zb[W * H]; static float ybuf[W];
static inline float prjx(float x, float z) { return 120 + (x - cam.x) * cam.f / (z + cam.d); }
static inline float prjy(float h, float z) { return cam.hor + (cam.h - h) * cam.f / (z + cam.d); }
static inline float prjs(float z) { return cam.f / (z + cam.d); }
static float gh(float x, float z) { int a = (int)clf(x, 0, GW - 1), b = (int)clf(z, 0, GD - 1); return bh[IX(a, b)]; }
static float gs(float x, float z) { int a = (int)clf(x, 0, GW - 1), b = (int)clf(z, 0, GD - 1); return bh[IX(a, b)] + wh[IX(a, b)]; }
/* the land behind the beach: dunes with grass, only for the film shots */
#define BD_ 60
static float dune[BD_][GW / 2]; static uint8_t dunel[BD_][GW / 2], duneg[BD_][GW / 2]; static float dunecut;
static void dune_make(float cut)
{
    int x, k; dunecut = cut; for (k = 0; k < BD_; k++) for (x = 0; x < GW / 2; x++) { float X = x * 2, z = GD + k * 3, r = sst(GD + 14, GD + 70, z), h = 10 + r * (20 + 7 * sn(X * .045f + 1) + 4 * sn(X * .11f + z * .03f)) + 5 * r * (ntex[((k * 5) & 255) * 256 + ((x * 5) & 255)] / 255.f - .5f), u = absf(X - 104) / 34; if (u < 1) h = mixf(h, 34, r * (1 - u * u * u)); if (z < GD + 46 - 20 * cut && r > .02f && cut > 0) h = mixf(h, 10 + (z - GD) * .05f, sst(0, 1, cut)); dune[k][x] = h; duneg[k][x] = r > .45f && ntex[((k * 9) & 255) * 256 + ((x * 11) & 255)] > 100; }
}
static void dune_light(void) { int k, x; const Pal *P = &PL[curth]; for (k = 0; k < BD_; k++) for (x = 0; x < GW / 2; x++) { float dx = dune[k][x < GW / 2 - 1 ? x + 1 : x] - dune[k][x ? x - 1 : 0], dz = dune[k < BD_ - 1 ? k + 1 : k][x] - dune[k ? k - 1 : 0][x], l = .58f + dx * .16f * P->lx + dz * .045f * (P->lz < 0 ? 1.2f : .2f); int v = (int)(clf(l, .12f, 1.05f) * 225); dunel[k][x] = v > 252 ? 252 : v; } }
static void sky_paint(int y1, float t)
{
    const Pal *P = &PL[curth]; int x, y; u32 far_ = mixc(C(P->low), C(P->haze), .7f), cc = mixc(C(P->low), C(0xffffff), .45f), cs = mixc(mixc(C(P->top), C(P->shade), .5f), C(P->low), .35f); if (y1 > H) y1 = H;
    for (y = 0; y < y1; y++) { float u = cl01((float)y / (cam.hor > 40 ? cam.hor : 40)); u32 c = mixc(C(P->top), C(P->low), u * u * .85f + u * .15f); u32 *p = fb + y * W; float q0 = cam.hor + 30 - y; int cy, th = (int)(176 - 66 * P->cloud); float pr;
        if (y >= cam.hor - 1) { for (x = 0; x < W; x++) p[x] = far_; continue; }
        cy = (int)(4000.f / (q0 > 12 ? q0 : 12)); pr = 60.f / (q0 + 10 > 20 ? q0 + 10 : 20);
        for (x = 0; x < W; x++) { int X = (int)((x - 120) * pr * 1.6f + t * 2) + 400, q = (ntex[((cy + 40) & 255) * 256 + (X & 255)] * 3 + ntex[((cy * 3 + 9) & 255) * 256 + ((X * 3) & 255)]) >> 2; if (q > th) { int a = (q - th) * 7, d = (q - th - 14) * 5; a = a > 215 ? 215 : a; d = d < 0 ? 0 : d > 170 ? 170 : d; p[x] = mix(c, mix(cc, cs, d), a); } else p[x] = c; } }
}
static int lowq;
static void render_beach(float t, int cine)
{
    int z, sx, i; const Pal *P = &PL[curth]; int top = H; float shx = camshake > 0 ? camshake * sn(t * 71) : 0, shy = camshake > 0 ? camshake * sn(t * 57 + 1) : 0; int T1 = (int)(t * 13), T2 = (int)(t * 9), T3 = (int)(t * 22); u32 hz = C(P->haze); static int yi[W]; const int st = lowq ? 2 : 1;
    for (sx = 0; sx < W; sx++) { ybuf[sx] = H; yi[sx] = H; }
    for (z = 0; z < GD; z++) {
        float d = z + cam.d, s = cam.f / d, inv = d / cam.f, gx = cam.x + shx - 120 * inv, ph = cam.hor + shy + cam.h * s, zz = z; int hzk = (int)(256 * P->hz * cl01((d - 180) / 190.f) * (cine ? 1.2f : .8f)); const float *S = srf + z * GW, *Wt = wh + z * GW, *We = wet + z * GW, *Fo = foam + z * GW; const uint8_t *Li = lit + z * GW, *Hd = hd + z * GW; int gxi = (int)(gx * 65536), gi = (int)(inv * 65536); (void)zz;
        if (d < 8) continue;
        for (sx = 0; sx < W; sx += st, gxi += gi * st) {
            int cx = gxi >> 16, fr, y, y0; float hh, w0_; u32 c; int l;
            if (cx < 0 || cx >= GW - 1) { cx = cx < 0 ? 0 : GW - 2; fr = 32768; } else fr = gxi & 65535;
            hh = S[cx] + (S[cx + 1] - S[cx]) * (fr * (1.f / 65536)); y = (int)(ph - hh * s); y0 = yi[sx]; if (y >= y0) continue; if (y < 0) y = 0;
            i = fr > 32767 ? cx + 1 : cx; l = (Li[cx] * (256 - (fr >> 8)) + Li[cx + 1] * (fr >> 8)) >> 8;
            { int ux = gxi >> 14, n = ntex[((z * 5) & 255) * 256 + (ux * 3 & 255)]; float w = w0_ = Wt[i];
            if (w > .07f) {
                int di = (int)(w * 8), a, r, cau, n1_, n2_, fo; float slz = z < GD - 1 ? S[i] - S[i + GW] : 0, slx = S[cx] - S[cx + 1]; u32 bed = ramp[Hd[i] == 4 ? 5 : 2][l >> 2]; if (di > 63) di = 63;
                n1_ = ntex[((z * 3 + T1) & 255) * 256 + ((ux + T2) & 255)]; n2_ = ntex[((z * 3 - T2 + 90) & 255) * 256 + ((ux - T1 + 37) & 255)];
                cau = n1_ - n2_; cau = cau < 0 ? -cau : cau; cau = 18 - cau; a = (int)(w * 118); if (a > 236) a = 236; if (a < 40) a = 40;
                if (cau > 0 && w < 3.4f) bed = mix(bed, cgl, (int)(cau * (3.4f - w) * 2.6f));                             /* caustics: bright moving lines on the sand below */
                c = mix(bed, wtab[di], a); c = scl(c, .62f + l * .0020f);
                r = 26 + (int)(slz * -60) + (n1_ >> 3) - 14; r = r < 0 ? 0 : r > 150 ? 150 : r; c = mix(c, slz < -.25f ? cskyhi : csky_, r);                     /* the sky in it, more on the far slopes */
                if (slz > .22f && w > 1) { int g = (int)((slz - .22f) * 130); c = mix(c, mixc(C(P->shal), C(0xd8ffe0), .35f), g > 150 ? 150 : g); }                   /* light through a crest */
                if (n1_ + n2_ > 268 - (int)(slx * 60) && glk > .2f && ntex[((z * 37 + (T2 >> 1) * 5) & 255) * 256 + (((ux >> 3) * 29 + (z & 3) * 7) & 255)] > 222) c = mix(c, cgl, (int)(205 * minf(1, glk)));      /* glitter: short flat dashes */
                fo = (int)(Fo[i] * 300) - 22 + (slz > .45f && w > 1 ? (int)(minf(slz, 1.6f) * 95) : 0); if (fo > 0) { int fb1 = ntex[((z * 9 + T3) & 255) * 256 + ((ux * 4 + 60) & 255)], fb2 = ntex[((z * 5 - T2) & 255) * 256 + ((ux * 2 + 17) & 255)], ce = fb1 - fb2, nn; ce = ce < 0 ? -ce : ce; nn = 150 - ce * 3 + (n1_ >> 2); if (nn < 0) nn = 0;      /* lace: thin threads first, then it closes */
                    if (nn > 178 - fo) { int hi = nn - (178 - fo), lv = l + (hi > 40 ? 26 : -20) + (int)(slz * 60); lv = lv < 0 ? 0 : lv > 255 ? 255 : lv; c = mix(c, mix(cfoamS, cfoam, lv), hi > 16 ? 246 : 150); } }
            } else {
                int m = Hd[i], k = l + ((n - 128) >> 3) + ((ntex[((z * 11) & 255) * 256 + (ux * 7 & 255)] - 128) >> 4); k = k < 0 ? 0 : k > 255 ? 255 : k;
                if (m == 2) c = ramp[3][k >> 2]; else if (m == 3) c = ramp[4][k >> 2]; else { float we = We[i]; c = ramp[m == 1 ? 1 : m == 4 ? 5 : 0][k >> 2]; if (we > .02f) { u32 cw = m == 4 ? mix(ramp[2][k >> 2], ramp[5][k >> 2], 150) : ramp[2][k >> 2]; int sp = n > 214 && we > .7f; c = mix(c, cw, (int)(minf(1, we * 1.2f) * 256)); if (sp) c = mix(c, csky_, 70); } }
                if (y0 - y > 4 && y0 < H) {                                                                            /* a wall that looks at the sea: its own light, dark at the foot */
                    int f = (int)(P->lz < 0 ? 104 - P->lz * 70 : 84) + ((n - 128) >> 3), yy, len = y0 - y; const u32 *R = ramp[m == 2 ? 3 : m == 3 ? 4 : We[i] > .5f ? 2 : m == 4 ? 5 : m]; if (shd[z * GW + i] - S[i] > .4f) f = f * 5 / 8; f = (f * 3 + l) >> 2;
                    for (yy = y; yy < y0; yy++) { int g = f - (yy - y) * 34 / len + (yy == y ? 60 : 0) + (((ntex[((yy * 9) & 255) * 256 + (ux * 5 & 255)] - 128)) >> 4); u32 q; g = g < 0 ? 0 : g > 255 ? 255 : g; q = R[g >> 2]; if (hzk) q = mix(q, hz, hzk); fb[yy * W + sx] = q; zb[yy * W + sx] = z; } yi[sx] = y; continue; } }
            }
            if (w0_ > .07f && y0 - y > 5 && y0 < H + 1) { int yy, f_ = (int)(Fo[i] * 210); u32 cb = mix(wtab[w0_ > 7.8f ? 63 : (int)(w0_ * 8)], mixc(C(P->shal), C(0xd8ffe0), .35f), 70); for (yy = y; yy < y0; yy++) { int nn = ntex[((yy * 5 - T3 * 2) & 255) * 256 + ((gxi >> 13) & 255)]; u32 q = nn < f_ + (yy - y < 3 ? 70 : 0) ? mix(cfoamS, cfoam, l) : mix(cb, C(P->deep), (yy - y) * 56 / (y0 - y)); fb[yy * W + sx] = hzk ? mix(q, hz, hzk) : q; zb[yy * W + sx] = z; } yi[sx] = y; continue; }
            if (hzk) c = mix(c, hz, hzk);
            { u32 *p = fb + y * W + sx; uint8_t *q = zb + y * W + sx; int yy; for (yy = y; yy < y0; yy++) { *p = c; *q = z; p += W; q += W; } } yi[sx] = y;
        }
    }
    if (st == 2) { int y; for (sx = 1; sx < W; sx += 2) yi[sx] = yi[sx - 1]; for (y = 0; y < H; y++) { u32 *p = fb + y * W; uint8_t *q = zb + y * W; for (sx = 0; sx < W; sx += 2) { p[sx + 1] = p[sx]; q[sx + 1] = q[sx]; } } }      /* a slow machine draws every second column */
    if (!cine) { for (sx = 0; sx < W; sx++) { int y; for (y = yi[sx] - 1; y >= 0; y--) { int n = ntex[((y * 7) & 255) * 256 + (sx * 5 & 255)]; fb[y * W + sx] = mix(ramp[0][(200 + (n >> 3)) >> 2], hz, 40); zb[y * W + sx] = 149; } } return; }
    if (cine) { int k; for (k = 0; k < BD_; k++) { float zz = GD + k * 3, d = zz + cam.d, s = cam.f / d, inv = d / cam.f, gx = (cam.x - 120 * inv) * .5f; int hzk = (int)(256 * clf(P->hz * .9f * (d - 180) / 190.f, 0, .30f)); for (sx = 0; sx < W; sx++) { float g = gx + sx * inv * .5f; int cx = (int)clf(g, 0, GW / 2 - 2), y, y0 = yi[sx]; float fr = clf(g - cx, 0, 1), h = dune[k][cx] + (dune[k][cx + 1] - dune[k][cx]) * fr; y = (int)(cam.hor + shy + (cam.h - h) * s); if (y < 0) y = 0; if (y < y0) { int l = (int)(dunel[k][cx] * (1 - fr) + dunel[k][cx + 1] * fr), n = ntex[((k * 23) & 255) * 256 + ((int)(g * 13) & 255)], v = l + ((n - 128) >> 2), yy, gr = duneg[k][cx]; u32 c; v = v < 0 ? 0 : v > 255 ? 255 : v; c = mix(ramp[gr ? 4 : 0][v >> 2], hz, hzk); if (gr && (n & 3) == 0 && y > 2) y -= 1 + (n & 1); for (yy = y; yy < y0; yy++) { fb[yy * W + sx] = c; zb[yy * W + sx] = 200; } yi[sx] = y; } } } }
    { static u32 keep[W * H]; int mx = 0, y; (void)top; for (sx = 0; sx < W; sx++) if (yi[sx] > mx) mx = yi[sx]; if (mx > 0) { memcpy(keep, fb, W * 4 * mx); sky_paint(mx, t); for (y = 0; y < mx; y++) for (sx = 0; sx < W; sx++) if (y >= yi[sx]) fb[y * W + sx] = keep[y * W + sx]; else zb[y * W + sx] = 255; } }
}
