/* tunnel.h - inside a vein, in 3D.  One ray for every 4x4 pixels walks down a winding pipe; the wall's coordinates are then spread over the pixels and lit there:
 * wet folds, a head light that is the blood's own glow, the wave of each beat running ahead, and dark air. */
#define TG 61
static float tz, tcx, tcy, tseed, tsqz; static float twave[3];     /* place along the pipe, you across it, the camera, waves of beats (distance ahead) */
static uint8_t ttex[256 * 256]; static int8_t tbx[256 * 256]; static u32 tlut[2][64][64];
static float cxat(float z) { return 1.5f * sn(z * .062f + tseed) + .8f * sn(z * .131f + tseed * 2); }
static float cyat(float z) { return 1.2f * sn(z * .053f + 2 + tseed) + .7f * sn(z * .117f + tseed); }
static float rat(float z) { return 1 + .07f * sn(z * 1.9f) + .05f * sn(z * .71f + 1); }
static float atan2_(float y, float x) { float ax = absf(x), ay = absf(y), a = minf(ax, ay) / (maxf(ax, ay) + 1e-9f), s = a * a, r = ((-.0464964749f * s + .15931422f) * s - .327622764f) * s * a + a; if (ay > ax) r = 1.57079637f - r; if (x < 0) r = 3.14159274f - r; return y < 0 ? -r : r; }
static void tunnel_init(void)
{
    int x, y, i, j; for (y = 0; y < 256; y++) for (x = 0; x < 256; x++) { float f = .5f + .5f * sn(x * P2 * 2 * 9 + 2.2f * sn(y * P2 * 2 * 2) + 1.4f * sn(x * P2 * 2 * 4 + y * P2 * 2)), g = .5f + .5f * sn(y * P2 * 2 * 12 + 1.8f * sn(x * P2 * 2 * 3)), n = ntex[y * 256 + x] / 255.f, v, c1 = absf(sn(x * P2 * 2 * 3 + 3 * n + y * P2 * 2)), cap_; f = f * f; cap_ = c1 < .10f ? 1 - c1 * 10 : 0; v = .48f * f + .20f * g + .34f * n - .22f * cap_; ttex[y * 256 + x] = (uint8_t)(cl01(v) * 255); }
    for (y = 0; y < 256; y++) for (x = 0; x < 256; x++) { int a = ttex[y * 256 + x], b = ttex[((y + 2) & 255) * 256 + ((x + 1) & 255)], d = (b - a) / 2; tbx[y * 256 + x] = (int8_t)(d < -100 ? -100 : d > 100 ? 100 : d); }
    for (j = 0; j < 2; j++) for (i = 0; i < 64; i++) for (x = 0; x < 64; x++) { float d = i / 63.f, t = fli(x / 63.f * 13) / 13.f, a = 1 - d, r, g, b; u32 c; a = a * a; c = j ? (t < .5f ? mixc(C(0x481c2c), C(0xd08840), t * 2) : mixc(C(0xd08840), C(0xfff0b0), t * 2 - 1)) : t < .5f ? mixc(C(0x340c24), C(0xb83040), t * 2) : mixc(C(0xb83040), C(0xffb890), t * 2 - 1); r = ((c >> 16) & 255); g = ((c >> 8) & 255); b = c & 255; r = r * a + 26 * (1 - a); g = g * a + 8 * (1 - a); b = b * a + 26 * (1 - a); tlut[j][i][x] = RGB((int)r, (int)g, (int)b); }
}
typedef struct { float x, y, s, d; int ok; } Pj;
static Pj tproj(float x, float y, float z)                /* x, y across the pipe at z */
{
    Pj p; float dz = z - tz + 1.15f, X, Y; p.ok = dz > .25f; if (!p.ok) return p; X = cxat(z) - cxat(tz - 1.15f) + x - tcx; Y = cyat(z) - cyat(tz - 1.15f) + y - tcy; X -= dz * (cxat(tz + 5) - cxat(tz - 1.15f)) / 6.15f; Y -= dz * (cyat(tz + 5) - cyat(tz - 1.15f)) / 6.15f; p.s = 128 / dz; p.x = 120 + X * p.s; p.y = 112 + Y * p.s; p.d = cl01(dz / 17); return p;
}
static void tunnel_draw(float t, float bright, int fat)
{
    static float gu[TG][TG], gd[TG][TG]; int i, j, x, y; float z0 = tz - 1.15f, ox = cxat(z0) + tcx, oy = cyat(z0) + tcy, tx = (cxat(tz + 5) - cxat(z0)) / 6.15f, ty = (cyat(tz + 5) - cyat(z0)) / 6.15f; static float CX[72], CY[72], CR[72];
    for (i = 0; i < 72; i++) { float z = z0 + i * .25f; CX[i] = cxat(z); CY[i] = cyat(z); CR[i] = rat(z) * (1 - tsqz * .35f * sst(5, 11, i * .25f)); for (j = 0; j < 3; j++) { float d = i * .25f - twave[j]; d = 1 - d * d * .8f; if (twave[j] > 0 && d > 0) CR[i] += .16f * d; } }
    for (j = 0; j < TG; j++) for (i = 0; i < TG; i++) { float dx = (i * 4 - 120) / 128.f + tx, dy = (j * 4 - 112) / 128.f + ty, d = .3f, r = 0, X = 0, Y = 0, l = 1 / sqrtf((dx - tx) * (dx - tx) + (dy - ty) * (dy - ty) + .02f), last = 0; int k;
        for (k = 0; k < 22; k++) { float q = d * 4, f, cx, cy, R, st; int n = (int)q; if (n > 69) { d = 17.2f; break; } f = q - n; cx = CX[n] + (CX[n + 1] - CX[n]) * f; cy = CY[n] + (CY[n + 1] - CY[n]) * f; R = CR[n] + (CR[n + 1] - CR[n]) * f; X = ox + dx * d - cx; Y = oy + dy * d - cy; r = sqrtf(X * X + Y * Y); st = R - r; if (st < .015f) { d -= last * cl01((.015f - st) / (last + .001f)) * .5f; break; } last = st * minf(l, 3.2f) * .75f + .02f; d += last; }
        gu[j][i] = atan2_(Y, X) * 40.7436654f; gd[j][i] = d; }
    { static const int BR[3] = { 0, 0, 0 }; float wv[64]; int mz = (int)(z0 * 22); (void)BR; for (i = 0; i < 64; i++) { float D = i / 63.f * 17; wv[i] = 0; for (j = 0; j < 3; j++) if (twave[j] > 0) { float e = (D - twave[j]) * .9f; e = 1 - e * e; if (e > 0) wv[i] += e * 10 * (1 - twave[j] / 17); } }
      for (j = 0; j < 60; j++) for (i = 0; i < 60; i++) { float u0 = gu[j][i], u1 = gu[j][i + 1], u2 = gu[j + 1][i], u3 = gu[j + 1][i + 1], a, b, c, e, ub, vb, du, dv, db, dd; 
#define WR(q) q += q - u0 > 128 ? -256 : q - u0 < -128 ? 256 : 0
        WR(u1); WR(u2); WR(u3); for (y = 0; y < 4; y++) { float f = y * .25f; int U, V, DU, DV, D_, DD; u32 *o = fb + (j * 4 + y) * W + i * 4; a = u0 + (u2 - u0) * f; b = u1 + (u3 - u1) * f; c = gd[j][i] + (gd[j + 1][i] - gd[j][i]) * f; e = gd[j][i + 1] + (gd[j + 1][i + 1] - gd[j][i + 1]) * f; ub = a; du = (b - a) * .25f; vb = c * 22; dv = (e - c) * 22 * .25f; db = c; dd = (e - c) * .25f; U = (int)((ub + 512) * 256); DU = (int)(du * 256); V = (int)(vb * 256) + mz * 256; DV = (int)(dv * 256); D_ = (int)(db * (63 / 17.f) * 256); DD = (int)(dd * (63 / 17.f) * 256);
            for (x = 0; x < 4; x++) { int q = ((V >> 8) & 255) * 256 + ((U >> 8) & 255), k = D_ >> 8, s; k = k < 0 ? 0 : k > 63 ? 63 : k; s = (ttex[q] >> 3) + tbx[q] / 3 + (int)(bright + wv[k]); if (tbx[q] > 26 && ttex[q] > 120) s += 22; s = s < 0 ? 0 : s > 63 ? 63 : s; o[x] = tlut[fat && ntex[q ^ 0x4040] > 150 - fat * 14][k][s]; U += DU; V += DV; D_ += DD; } } } }
    (void)t;
}
/* a ball or a blood cell, lit from your side, in steps; far ones sink into the dark */
static void cell(float x, float y, float r, float tilt, float d, u32 c, int kind)       /* kind 0: cell with a dent, 1: ball, 2: fat (lumpy) */
{
    int X, Y, x0 = fli(x - r), x1 = fli(x + r), y0 = fli(y - r), y1 = fli(y + r); float ir = 1 / r, cy = kind == 0 ? .42f + .5f * absf(cs(tilt)) : 1; if (r < 1 || x1 < 0 || x0 >= W || y1 < 0 || y0 >= H) { if (r >= .5f && r < 1) px((int)x, (int)y, mixc(c, C(0x1a081a), d), 1); return; } if (x0 < 0) x0 = 0; if (x1 >= W) x1 = W - 1; if (y0 < 0) y0 = 0; if (y1 >= H) y1 = H - 1;
    for (Y = y0; Y <= y1; Y++) for (X = x0; X <= x1; X++) { float u = (X + .5f - x) * ir, v = (Y + .5f - y) * ir / cy, q = u * u + v * v, l; if (q >= 1) continue; l = .62f - v * .42f - u * .24f; if (kind == 0) { if (q < .32f) l = .40f + v * .5f + u * .25f; else if (q > .80f) l -= .20f; } else if (kind == 2) l += .3f * (n2((X >> 1) * .5f, (Y >> 1) * .5f) - .5f); else if ((u + .35f) * (u + .35f) + (v + .4f) * (v + .4f) < .06f) l = 1.5f; l = fli(l * 6) / 6.f; { u32 o = l < .5f ? mixc(C(0x300818), c, .35f + l * 1.3f) : mixc(c, C(0xfff0d8), (l - .5f) * .8f); fb[Y * W + X] = mixc(o, C(0x1a081a), d * d * .3f + d * .65f); } }
}
