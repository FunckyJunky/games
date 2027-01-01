/* people.h - figures of balls, lit by the same lamps as the room, in four steps of light with an ink edge: small dolls in the house.  Twelve poses a second. */
#define FS 72
static float fz[FS * FS]; static int8_t fnx[FS * FS], fny[FS * FS]; static u32 fcol[FS * FS]; static uint8_t fm[FS * FS]; static int fx0, fy0, fx1, fy1; static float FX, FY, fca, fsa, fscale = 1, fsqx, fsqy; static float fside;       /* fside 1: seen from the side (the roofs) */
static void fbegin(float sx, float sy, float ang) { FX = sx; FY = sy; fca = cs(ang); fsa = sn(ang); memset(fm, 0, sizeof fm); fx0 = fy0 = FS; fx1 = fy1 = -1; (void)fsqx; (void)fsqy; }
/* f forward, s to the left, z up (metres); r radius; q: height of the ball against its width */
static void ball(float f, float s, float z, float r, float q, u32 c, int stripes)
{
    float X = f * fca - s * fsa, Y_ = f * fsa + s * fca, sx, sy, dd, rx = r * 30 * fscale, ry; int x, y, xa, xb, ya, yb; if (fside > 0) { sx = FS / 2 + X * 30 * fscale; sy = FS - 14 - z * 30 * fscale; dd = -Y_ * 30 * fscale; ry = rx * q; } else { sx = FS / 2 + X * 30 * fscale; sy = FS - 20 - (Y_ + z) * 21.2f * fscale; dd = (z - Y_) * 21.2f * fscale; ry = rx * (q * .5f + .5f); }
    xa = (int)(sx - rx); xb = (int)(sx + rx) + 1; ya = (int)(sy - ry); yb = (int)(sy + ry) + 1; if (xa < 0) xa = 0; if (ya < 0) ya = 0; if (xb > FS - 1) xb = FS - 1; if (yb > FS - 1) yb = FS - 1;
    for (y = ya; y <= yb; y++) for (x = xa; x <= xb; x++) { float u = (x + .5f - sx) / rx, v_ = (sy - y - .5f) / ry, e = 1 - u * u - v_ * v_, n, d; int i = y * FS + x; if (e <= 0) continue; n = sqrtf(e); d = dd + n * rx; if (fm[i] && fz[i] > d) continue; fz[i] = d; fm[i] = 1; fnx[i] = (int8_t)(u * 120); fny[i] = (int8_t)(v_ * 120); fcol[i] = stripes && (fli((v_ * ry - sy) * .36f + 100) & 1) ? C(0x2c3050) : c; if (x < fx0) fx0 = x; if (x > fx1) fx1 = x; if (y < fy0) fy0 = y; if (y > fy1) fy1 = y; }
}
static void limb(float f0, float s0, float z0, float f1, float s1, float z1, float r0, float r1, u32 c) { int i; for (i = 0; i < 4; i++) { float t = i / 3.f; ball(mixf(f0, f1, t), mixf(s0, s1, t), mixf(z0, z1, t), mixf(r0, r1, t), 1, c, 0); } }
static struct { float r, g, b, dx, dy, dz; } fl[4]; static int fln; static float famb[3];
static void flight(float r, float g, float b, float dx, float dy, float dz) { float l; if (fln >= 4 || r + g + b < .004f) return; l = 1 / sqrtf(dx * dx + dy * dy + dz * dz + .001f); fl[fln].r = r; fl[fln].g = g; fl[fln].b = b; fl[fln].dx = dx * l; fl[fln].dy = dy * l; fl[fln].dz = dz * l; fln++; }
/* x y: where it stands in the house (for the light and for what is in front), or depth 1e9 for no house */
static void fend(float depth, float a, int xray)
{
    int x, y, k; float ink = a; static float lr[FS * FS]; (void)lr; if (fx1 < 0) return; for (y = fy0 - 1; y <= fy1 + 1; y++) for (x = fx0 - 1; x <= fx1 + 1; x++) {
        int i = y * FS + x, sx = (int)FX - FS / 2 + x, sy = (int)FY - (fside > 0 ? FS - 14 : FS - 20) + y, hid = 0; if ((unsigned)sx >= W || (unsigned)sy >= H) continue; if (x < 0 || y < 0 || x >= FS || y >= FS) continue;
        if (!fm[i]) { int nb = (x > 0 && fm[i - 1]) || (x < FS - 1 && fm[i + 1]) || (y > 0 && fm[i - FS]) || (y < FS - 1 && fm[i + FS]); if (nb && (depth > 1e8f || DPAT(sx, sy) >= depth - 6)) px(sx, sy, C(0x0a0820), .78f * ink); continue; }
        if (depth < 1e8f) { float d = depth - fz[i] * .755f; if (DPAT(sx, sy) < d - 3) hid = 1; }
        if (hid) { if (xray && ((sx + sy) & 1)) px(sx, sy, C(0x90b0ff), .42f); continue; }
        { float u = fnx[i] / 120.f, v_ = fny[i] / 120.f, n = sqrtf(maxf(0, 1 - u * u - v_ * v_)), Ny, Nz, R_ = famb[0], G_ = famb[1], B_ = famb[2], L_; u32 c = fcol[i]; if (fside > 0) { Ny = -n; Nz = v_; } else { Ny = (v_ - n) * .7071f; Nz = (v_ + n) * .7071f; }
          for (k = 0; k < fln; k++) { float q = u * fl[k].dx + Ny * fl[k].dy + Nz * fl[k].dz; q = q * .75f + .25f; if (q < .05f) q = .05f; if (n < .55f && q > .45f) q += .65f; R_ += fl[k].r * q; G_ += fl[k].g * q; B_ += fl[k].b * q; }
          L_ = R_ * .35f + G_ * .5f + B_ * .15f; { static const float ST[7] = { .035f, .075f, .15f, .27f, .45f, .75f, 1.15f }; int s = 0; float m; while (s < 6 && L_ > ST[s] * 1.3f) s++; m = ST[s] / (L_ + .002f); m = mixf(1, m, .8f); R_ *= m; G_ *= m; B_ *= m; }
          { int r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255; int Ri = (int)(r * r * R_ * .0315f * 1.15f), Gi = (int)(g * g * G_ * .0315f * 1.15f), Bi = (int)(b * b * B_ * .0315f * 1.15f); if (c == C(0xfffffe)) { px(sx, sy, C(0xffe070), a); continue; } px(sx, sy, RGB(film[0][Ri > 4095 ? 4095 : Ri], film[1][Gi > 4095 ? 4095 : Gi], film[2][Bi > 4095 ? 4095 : Bi]), a); } } }
}
static void light_here(float x, float y)                            /* the lamps of the house, for a figure at x y */
{
    int i = gix(x), j = giy(y), k; const uint8_t *g = HD.grid + j * GX + i; float s[3]; fln = 0; for (k = 0; k < 3; k++) s[k] = sq[g[k * GX * GY]] / 2048.f; famb[0] = .050f + s[0] * .3f; famb[1] = .055f + s[1] * .3f; famb[2] = .095f + s[2] * .3f; flight(s[0] * 1.1f, s[1] * 1.1f, s[2] * 1.1f, HS.moon[0], HS.moon[1], HS.moon[2]);
    for (k = 0; k < HS.nl; k++) if (lampon[k]) { float q = sq[g[(4 + k) * GX * GY]] / 1024.f * (k == flick ? flk() : 1); const Lamp *l = &HS.l[k]; flight(q * l->r, q * l->g, q * l->b, l->x - x, l->y - y, l->z - .7f); } if (rk > 0) { float q = rk * sq[g[3 * GX * GY]] / 1024.f * 1.3f; flight(q * rkc[0], q * rkc[1], q * rkc[2], -.3f, .72f, .5f); }
}
static void shadow_(float sx, float sy, float rx, float a) { int y, x; float ry = rx * .6f; for (y = (int)(sy - ry); y <= (int)(sy + ry); y++) for (x = (int)(sx - rx); x <= (int)(sx + rx); x++) { float u = (x - sx) / rx, v_ = (y - sy) / ry, e = 1 - u * u - v_ * v_; if (e > 0 && (fside > 0 || IDAT(x, y) == 1)) px(x, y, C(0x04030c), a * minf(1, e * 1.6f)); } }
/* ---- who is who ---- */
#define SKIN C(0xf0c09c)
static float bag = 1;                                                 /* the bag: full at ten, empty in the morning */
static void fig_greta(float walk, float sp, int pose)               /* pose 1: arms out (put), 2: low */
{
    float q = (int)(walk * 6.f) / 6.f, a = sn(q * 6.2832f), b = absf(cs(q * 6.2832f)) * .035f * sp, st = .17f * sp, dn = pose == 2 ? -.12f : 0, hd = .03f;
    limb(0, .09f, .30f, a * st, .09f, .05f + maxf(0, a) * .06f * sp, .065f, .055f, C(0x50547c)); limb(0, -.09f, .30f, -a * st, -.09f, .05f + maxf(0, -a) * .06f * sp, .065f, .055f, C(0x50547c)); ball(a * st + .05f, .09f, .05f, .075f, .6f, C(0x8c4434), 0); ball(-a * st + .05f, -.09f, .05f, .075f, .6f, C(0x8c4434), 0);
    ball(0, 0, .42f + b + dn, .20f, 1.05f, C(0xf4ead8), 1); ball(.03f, 0, .60f + b + dn, .185f, .95f, C(0xf4ead8), 1);
    if (pose == 1) { limb(.05f, .16f, .64f, .36f, .09f, .68f, .065f, .05f, C(0xf4ead8)); limb(.05f, -.16f, .64f, .36f, -.09f, .68f, .065f, .05f, C(0xf4ead8)); ball(.40f, .08f, .69f, .06f, 1, SKIN, 0); ball(.40f, -.08f, .69f, .06f, 1, SKIN, 0); }
    else { limb(.03f, .18f, .64f + dn, .22f - a * .08f, .15f, .52f + dn + b, .065f, .05f, C(0xf4ead8)); ball(.25f - a * .08f, .14f, .52f + dn + b, .055f, 1, SKIN, 0); limb(.0f, -.18f, .64f + dn, -.10f + a * .04f, -.12f, .74f + dn, .065f, .05f, C(0xf4ead8)); }
    ball(.05f, 0, .74f + b + dn, .125f, .55f, C(0xe83c38), 0); limb(-.10f, .05f, .74f + dn, -.22f - sp * .05f, .10f + .03f * a, .66f + dn, .05f, .035f, C(0xe83c38));
    if (bag > .02f) { float r = .10f + .17f * bag; ball(-.19f - r * .5f, -.03f, .60f + b + dn + .08f * bag, r, 1.0f, C(0xc09058), 0); ball(-.15f - r * .3f, -.03f, .60f + dn + r + .07f * bag, r * .35f, .8f, C(0xa87848), 0); }
    ball(.07f + hd, 0, .94f + b + dn, .185f, .98f, SKIN, 0); ball(.09f + hd, 0, .965f + b + dn, .187f, .42f, C(0x1c1830), 0); ball(.235f + hd, .075f, .965f + b + dn, .042f, 1, C(0xfffff0), 0); ball(.235f + hd, -.075f, .965f + b + dn, .042f, 1, C(0xfffff0), 0); ball(.26f + hd, 0, .91f + b + dn, .040f, 1, C(0xe89c84), 0);
    ball(.0f + hd, 0, 1.05f + b + dn, .185f, .72f, C(0xdcdce8), 0); ball(-.10f + hd, 0, 1.0f + b + dn, .15f, 1, C(0xdcdce8), 0); ball(-.10f + hd, 0, 1.20f + b + dn, .095f, .9f, C(0xdcdce8), 0);
}
static void fig_cat(float walk, float sp, int sit)
{
    float a = sn((int)(walk * 8) / 8.f * 6.2832f) * .07f * sp, t = sn(rt * 2.2f); u32 c = C(0xf0a050), w = C(0xfff0dc); if (sit) { ball(0, 0, .13f, .12f, 1.1f, c, 0); ball(.03f, 0, .24f, .095f, 1, c, 0); ball(.08f, 0, .20f, .06f, 1, w, 0); ball(.09f, .05f, .03f, .04f, .7f, w, 0); ball(.09f, -.05f, .03f, .04f, .7f, w, 0); ball(.06f, 0, .38f, .105f, .9f, c, 0); ball(.14f, 0, .355f, .05f, .8f, w, 0); ball(.05f, .065f, .475f, .035f, 1.4f, c, 0); ball(.05f, -.065f, .475f, .035f, 1.4f, c, 0); ball(.15f, .045f, .395f, .022f, 1, C(0xfffffe), 0); ball(.15f, -.045f, .395f, .022f, 1, C(0xfffffe), 0); limb(-.10f, .04f, .05f, -.16f, .16f + .04f * t, .08f, .04f, .03f, c); return; }
    limb(-.14f, 0, .19f, .12f, 0, .20f, .095f, .09f, c); ball(.12f, .05f, .05f, .035f, 1.5f, w, 0); limb(.12f, .05f, .14f, .12f + a, .05f, .03f, .035f, .032f, w); limb(.12f, -.05f, .14f, .12f - a, -.05f, .03f, .035f, .032f, w); limb(-.14f, .05f, .14f, -.14f - a, .05f, .03f, .035f, .032f, c); limb(-.14f, -.05f, .14f, -.14f + a, -.05f, .03f, .035f, .032f, c);
    ball(.22f, 0, .30f, .10f, .9f, c, 0); ball(.30f, 0, .275f, .048f, .8f, w, 0); ball(.20f, .06f, .39f, .034f, 1.4f, c, 0); ball(.20f, -.06f, .39f, .034f, 1.4f, c, 0); ball(.305f, .042f, .315f, .021f, 1, C(0xfffffe), 0); ball(.305f, -.042f, .315f, .021f, 1, C(0xfffffe), 0); limb(-.22f, 0, .22f, -.34f, .05f * t, .46f, .036f, .028f, c);
}
typedef struct { u32 body, legs, hair, cap; float h; int kind; } Lk;     /* kind: 1 night cap, 2 long hair, 4 moustache, 8 glasses, 16 party hat */
static const Lk LKS[LK_N] = { { C(0xe8dcc8), C(0xe8dcc8), C(0x8c5c40), C(0xe05848), 1.05f, 1 | 4 }, { C(0xe090a8), C(0xe090a8), C(0xb8b0b0), 0, 1, 2 }, { C(0x9088c8), C(0x9088c8), C(0xc8c8d0), 0, 1, 2 | 8 }, { C(0xf0d060), C(0x5888c8), C(0x7c4c30), 0, .72f, 0 }, { C(0xf0f0f0), C(0xf0f0f0), C(0xd8d8e0), C(0x5070b8), 1.05f, 1 }, { C(0x70a888), C(0x70a888), C(0x503828), 0, 1, 2 }, { C(0xa87048), 0, 0, 0, 1, 0 }, { C(0xe8a0b0), C(0xe8a0b0), C(0xe8e0d0), 0, 1, 2 | 1 }, { C(0x6890b8), C(0x505878), C(0x604838), 0, 1.05f, 8 }, { C(0xc8a0d0), C(0xc8a0d0), C(0xa05830), 0, 1, 2 },
    { C(0xd05050), C(0x303448), C(0x302420), C(0xffd040), 1.1f, 16 }, { C(0x50a0b0), C(0x404058), C(0xd0a050), C(0xff70a0), 1.0f, 16 | 2 }, { C(0xe8c858), C(0x604858), C(0x804028), C(0x70c0ff), 1.0f, 16 | 2 }, { C(0x78b070), C(0x383c50), C(0xa0a0a8), C(0xff8040), 1.1f, 16 | 4 }, { C(0xb078c8), C(0x403850), C(0x2c2838), C(0x90e070), 1.05f, 16 }, { C(0x7c6450), C(0x504848), C(0xd0d0d8), 0, 1.1f, 4 | 8 }, { C(0x5878a8), C(0x5878a8), C(0xe8e8f0), 0, .98f, 2 }, { 0, 0, 0, 0, 1, 0 }, { 0, 0, 0, 0, 1, 0 } };
static void fig_head(const Lk *k, float f, float z, int eyes)
{
    ball(f, 0, z, .18f, 1, SKIN, 0); ball(f - .085f, 0, z + .065f, .172f, .85f, k->hair, 0); if (k->kind & 2) { ball(f - .08f, .10f, z - .06f, .11f, 1.2f, k->hair, 0); ball(f - .08f, -.10f, z - .06f, .11f, 1.2f, k->hair, 0); ball(f - .11f, 0, z - .04f, .13f, 1.2f, k->hair, 0); } ball(f + .18f, 0, z - .02f, .038f, 1, C(0xe89c84), 0);
    if (eyes) { ball(f + .15f, .07f, z + .04f, .038f, 1.3f, C(0x201828), 0); ball(f + .15f, -.07f, z + .04f, .038f, 1.3f, C(0x201828), 0); } if (k->kind & 8) { ball(f + .15f, .075f, z + .03f, .05f, 1, C(0xb8d8f0), 0); ball(f + .15f, -.075f, z + .03f, .05f, 1, C(0xb8d8f0), 0); } if (k->kind & 4) { ball(f + .16f, .045f, z - .065f, .045f, .6f, k->hair, 0); ball(f + .16f, -.045f, z - .065f, .045f, .6f, k->hair, 0); }
    if (k->kind & 1) { u32 c = k->cap ? k->cap : C(0xf0f0ff); ball(f - .03f, 0, z + .12f, .165f, .7f, c, 0); ball(f - .09f, .03f, z + .24f, .09f, 1, c, 0); ball(f - .17f, .08f, z + .24f, .06f, 1, c, 0); ball(f - .22f, .12f, z + .18f, .05f, 1, C(0xffffff), 0); } if (k->kind & 16) { int i; for (i = 0; i < 4; i++) ball(f - .02f, 0, z + .17f + i * .065f, .10f - i * .024f, 1, i & 1 ? C(0xfff4e0) : k->cap, 0); }
}
static void fig_man(int look, float walk, float sp, int torch)
{
    const Lk *k = &LKS[look]; float h = k->h, a = sn((int)(walk * 5) / 5.f * 6.2832f) * .16f * sp, b = absf(a) * .1f; limb(0, .085f, .42f * h, a, .085f, .05f, .075f, .06f, k->legs); limb(0, -.085f, .42f * h, -a, -.085f, .05f, .075f, .06f, k->legs); ball(0, 0, .56f * h + b, .19f, 1.05f, k->body, 0); ball(0, 0, .78f * h + b, .185f, 1, k->body, 0);
    limb(0, .2f, .86f * h, a * -.8f, .22f, .54f * h, .06f, .05f, k->body); if (torch) { limb(0, -.2f, .86f * h, .24f, -.14f, .72f * h, .06f, .05f, k->body); ball(.30f, -.14f, .73f * h, .05f, 1, C(0xffffff), 0); } else limb(0, -.2f, .86f * h, a * .8f, -.22f, .54f * h, .06f, .05f, k->body); fig_head(k, .03f, 1.10f * h + b, 1);
}
static void fig_dog(float walk, float sp, int happy)
{
    float a = sn((int)(walk * 7) / 7.f * 6.2832f) * .10f * sp, w = happy ? sn(rt * 20) * .10f : sn(rt * 3) * .03f; u32 c = C(0xb87c4c), d = C(0x6c4430), e = C(0xf0dcc0); limb(-.24f, 0, .36f, .2f, 0, .38f, .155f, .17f, c); ball(.16f, 0, .33f, .15f, 1, e, 0); limb(.2f, .09f, .25f, .2f + a, .09f, .05f, .06f, .055f, e); limb(.2f, -.09f, .25f, .2f - a, -.09f, .05f, .06f, .055f, e); limb(-.24f, .09f, .25f, -.24f - a, .09f, .05f, .065f, .055f, c); limb(-.24f, -.09f, .25f, -.24f + a, -.09f, .05f, .065f, .055f, c);
    ball(.34f, 0, .58f, .165f, .95f, c, 0); ball(.48f, 0, .53f, .09f, .8f, e, 0); ball(.56f, 0, .555f, .038f, 1, C(0x201820), 0); ball(.32f, .15f, .52f, .07f, 1.7f, d, 0); ball(.32f, -.15f, .52f, .07f, 1.7f, d, 0); ball(.46f, .065f, .63f, .028f, 1, C(0x201820), 0); ball(.46f, -.065f, .63f, .028f, 1, C(0x201820), 0); limb(-.36f, 0, .42f, -.46f, w, .60f, .05f, .035f, c); ball(.24f, 0, .46f, .15f, .4f, C(0xe04040), 0);
}
