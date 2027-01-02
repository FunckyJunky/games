/* flock.h - one thousand birds.  Each bird has a place in a thin sheet that turns, twists and trails behind where we were; a soft spring pulls it there.
 * So the whole is one body: it stretches when it flies, folds into dark bands when it turns, and can be a ball (A), a sheet (B), a line or a letter. */
#define MAXB 1500
enum { ST_FLOCK, ST_HOLD, ST_LOST, ST_GONE };
static float bx[MAXB], ba[MAXB], bz[MAXB], bvx[MAXB], bva[MAXB], ux[MAXB], uy[MAXB], uz[MAXB], lagb[MAXB], tx[MAXB], ta_[MAXB], tmr[MAXB]; static uint8_t stt[MAXB], flp[MAXB]; static int nb;
static struct { float x, a, vx, va, tight, wide, R, spin; int hold; } F; static struct { float x, a, tight, wide, R; } O2; static int no_; static float histx[64], hista[64], hx2[64], ha2[64]; static int hi_; static float hact;
static int hushed, perched; static float smin_ = 0, smax_ = 2000, amin_ = 14, amax_ = 212; static float spdk = 1;
static void flock_init(void) { int i; for (i = 0; i < MAXB; i++) { float a = rnd(i, 1) * 2 - 1, b = rnd(i, 2) * 2 - 1, c = rnd(i, 3) * 2 - 1, l = a * a + b * b + c * c; int k = 4; while (l > 1) { a = rnd(i, k) * 2 - 1; b = rnd(i, k + 1) * 2 - 1; c = rnd(i, k + 2) * 2 - 1; k += 3; l = a * a + b * b + c * c; } ux[i] = a; uy[i] = b; uz[i] = c; lagb[i] = rnd(i, 60); flp[i] = hsh(i, 61) & 63; } }
static float flock_R(void) { float n = .46f + .54f * sqrtf(nb / 700.f), r = mixf(mixf(37, 78, F.wide), 15, F.tight); return r * (F.tight > .5f ? maxf(.6f, n) : n); }
static void flock_at(float x, float a) { int i; F.x = x; F.a = a; F.vx = F.va = 0; F.tight = F.wide = 0; for (i = 0; i < 64; i++) { histx[i] = x; hista[i] = a; } F.R = flock_R(); for (i = 0; i < nb; i++) { bx[i] = x + ux[i] * 40; ba[i] = a + uy[i] * 30; bz[i] = 0; bvx[i] = bva[i] = 0; stt[i] = ST_FLOCK; } }
static void flock_add(float x, float a, float sx, float sa) { if (nb >= MAXB) return; bx[nb] = x + sx * (rnd(nb, 31) * 2 - 1); ba[nb] = a + sa * (rnd(nb, 32) * 2 - 1); bz[nb] = 0; bvx[nb] = (rnd(nb, 33) - .5f) * 90; bva[nb] = 30 + 60 * rnd(nb, 34); stt[nb] = ST_LOST; tmr[nb] = .3f + .9f * rnd(nb, 35); nb++; }
static void bird_move(int j, int i) { bx[j] = bx[i]; ba[j] = ba[i]; bz[j] = bz[i]; bvx[j] = bvx[i]; bva[j] = bva[i]; stt[j] = stt[i]; tmr[j] = tmr[i]; tx[j] = tx[i]; ta_[j] = ta_[i]; }
/* the player: a push, and how close we fly */
static void flock_steer(float dt, float ix, float ia, int tight, int wide)
{
    float l = sqrtf(ix * ix + ia * ia), v = (tight ? 122 : wide ? 74 : 100) * spdk, k = minf(1, dt * (l > .1f ? 2.9f : 1.9f)); if (l > 1) { ix /= l; ia /= l; } F.vx += (ix * v - F.vx) * k; F.va += (ia * v * .82f - F.va) * k; F.x += F.vx * dt; F.a += F.va * dt; if (F.x < smin_) { F.x = smin_; F.vx = maxf(F.vx, 0); } if (F.x > smax_) { F.x = smax_; F.vx = minf(F.vx, 0); } if (F.a < amin_) { F.a = amin_; F.va = maxf(0, F.va); } if (F.a > amax_) { F.a = amax_; F.va = minf(0, F.va); }
    F.tight += ((tight ? 1.f : 0) - F.tight) * minf(1, dt * 4.5f); F.wide += ((wide && !tight ? 1.f : 0) - F.wide) * minf(1, dt * 3.2f);
}
static void others_at(float x, float a, int n) { int i; no_ = n; O2.x = x; O2.a = a; O2.tight = O2.wide = 0; O2.R = 30; for (i = 0; i < 64; i++) { hx2[i] = x; ha2[i] = a; } for (i = nb; i < nb + no_; i++) { bx[i] = x + ux[i] * 40; ba[i] = a + uy[i] * 30; bz[i] = 0; bvx[i] = bva[i] = 0; stt[i] = ST_FLOCK; } }
static void flock_step(float dt)
{
    int i; float R1; float R, th = rt * .55f, tr = mixf(1, .2f, F.tight), fl = mixf(.30f, .8f, F.tight), sm = .65f; static int cnt; F.R += (flock_R() - F.R) * minf(1, dt * 5); R = R1 = F.R; cnt++; if (no_) O2.R += (mixf(mixf(32, 66, O2.wide), 14, O2.tight) - O2.R) * minf(1, dt * 5);
    hact += dt * 30; while (hact >= 1) { hact -= 1; hi_ = (hi_ + 1) & 63; histx[hi_] = F.x; hista[hi_] = F.a; hx2[hi_] = O2.x; ha2[hi_] = O2.a; }
    for (i = 0; i < nb + no_; i++) {
        int o2 = i >= nb; const float *HX = o2 ? hx2 : histx, *HA = o2 ? ha2 : hista; float FX = o2 ? O2.x : F.x, FA = o2 ? O2.a : F.a, FT = o2 ? O2.tight : F.tight;
        float gx, ga, k = 15 + 14 * lagb[(i + 7) % MAXB], c = 5.2f;
        if (stt[i] == ST_FLOCK) {
            float an = th + uy[i] * 1.5f * tr, s = sn(an), q = cs(an), lx = ux[i] * 1.32f, lz = uz[i] * fl, px_ = lx * q + lz * s, pz = lz * q - lx * s, w = sn(rt * 1.5f + px_ * 2.6f + uy[i] * 1.3f); int h = (int)(lagb[i] * lagb[i] * 30 * tr);
            R = o2 ? O2.R : R1; gx = HX[(hi_ - h) & 63] + px_ * R; ga = HA[(hi_ - h) & 63] + (uy[i] * sm + .24f * w * tr + px_ * .30f * sn(rt * .37f)) * R; bz[i] = pz; if (h == 0) { gx += FX - HX[hi_]; ga += FA - HA[hi_]; } if (ga < 4) ga = 4 + (4 - ga) * .1f; k *= 1 + FT; c *= 1 + .4f * FT; }
        else if (stt[i] == ST_HOLD) { float j = perched ? .0f : .8f; gx = tx[i] + sn(rt * 3 + i) * j; ga = ta_[i] + sn(rt * 3.7f + i * 2) * j; k = 26; c = 8; bz[i] *= .95f; }
        else if (stt[i] == ST_LOST) { float u = sn(rt * 5 + i * 1.7f), v = sn(rt * 4.1f + i * 2.9f); bvx[i] += u * 160 * dt; bva[i] += (v * 150 + 14) * dt; if (ba[i] < 8) bva[i] += 260 * dt; bvx[i] *= 1 - .9f * dt; bva[i] *= 1 - .9f * dt; bx[i] += bvx[i] * dt; ba[i] += bva[i] * dt; tmr[i] -= dt; if (tmr[i] <= 0) stt[i] = ST_FLOCK; continue; }
        else { bvx[i] += (-260 - 80 * lagb[i]) * dt; bva[i] += (sn(rt * 3 + i) * 120 + 20) * dt; bx[i] += bvx[i] * dt; ba[i] += bva[i] * dt; tmr[i] -= dt; if (tmr[i] <= 0) { nb--; if (i < nb) { bird_move(i, nb); i--; } } continue; }
        bvx[i] += ((gx - bx[i]) * k - bvx[i] * c) * dt; bva[i] += ((ga - ba[i]) * k - bva[i] * c) * dt; if (bvx[i] > 420) bvx[i] = 420; if (bvx[i] < -420) bvx[i] = -420; bx[i] += bvx[i] * dt; ba[i] += bva[i] * dt;
    }
}
static void scatter(float x, float a, float r, float v, float back)  /* whoever is near flies away for a moment, and comes back */
{
    int i; for (i = 0; i < nb; i++) if (stt[i] == ST_FLOCK) { float dx = bx[i] - x, dy = ba[i] - a, d = dx * dx + dy * dy; if (d < r * r) { d = sqrtf(d) + .5f; stt[i] = ST_LOST; tmr[i] = back * (.6f + .6f * lagb[i]); bvx[i] = dx / d * v * (.5f + lagb[i]); bva[i] = dy / d * v * (.5f + lagb[i]) + 20; } }
}
/* hand-made birds: three sizes, four wing beats, whole pixels */
typedef struct { int8_t n, p[20][2]; } Spr; static Spr spr[3][4];
static void spr_init(void)
{
    static const char *const S[3][4] = { { "#.#/.#.", ".../###", ".#./#.#", ".../###" }, { "#...#/.#.#./..#..", "...../##.##/..#..", "..#../.###./#...#", "...../##.##/..#.." }, { "#.....#/##...##/.#####./...#...", "......./......./###.###/..###..", "......./...#.../.#####./##...##", "......./......./###.###/..###.." } }; int s, f;
    for (s = 0; s < 3; s++) for (f = 0; f < 4; f++) { const char *q = S[s][f]; int x = 0, y = 0, n = 0; static const int ox[3] = { 1, 2, 3 }, oy[3] = { 0, 1, 2 }; for (; *q; q++) { if (*q == '/') { x = 0; y++; continue; } if (*q == '#' && n < 20) { spr[s][f].p[n][0] = (int8_t)(x - ox[s]); spr[s][f].p[n][1] = (int8_t)(y - oy[s]); n++; } x++; } spr[s][f].n = (int8_t)n; }
}
static float tone_ = 1, rimk = .42f; static u32 birdc, othc = C(0x6a2c20); 
static void flock_draw(float y0)                                    /* y0: the water line on the screen (or 999) */
{
    int i, held = (int)(rt * 12), z2 = (int)(cam.z * 256); (void)y0; (void)z2; memset(dens, 0, sizeof dens);
    for (i = 0; i < nb + no_; i++) {
        float sx = X_(bx[i]), sy = Y_(ba[i]), d = bz[i], sp = bvx[i] * bvx[i] + bva[i] * bva[i]; int x = (int)sx, y = (int)sy, s, f, k, al; const Spr *q; u32 c; float dx, dy; if (x < 3 || y < 3 || x > W - 5 || y > H - 5) continue;
        s = d * .9f + cam.z * 1.25f > 1.9f ? 2 : d * .9f + cam.z * 1.25f > .72f ? 1 : 0; f = ((held + flp[i]) >> (sp > 9000 ? 0 : 1)) & 7; f = f > 3 ? 1 : f; if (hushed && stt[i] == ST_HOLD) f = ((held >> 2) + flp[i]) & 1; q = &spr[s][f]; al = (int)((s == 2 ? 250 : s == 1 ? 222 : 176) * tone_); dens[(y >> 2) * 60 + (x >> 2)]++;
        c = i >= nb ? othc : birdc; dx = sx - sunx; dy = sy - suny; dx = dx * dx + dy * dy; if (dx < 2600 && P_.sr > 2) c = mixc(c, P_.sun, rimk * (1 - dx / 2600));                       /* rim light: against the sun the edges burn */
        if (perched && stt[i] == ST_HOLD && sp < 900) { u32 *p = fb + y * W + x; int hop = ((held + flp[i] * 3) & 31) == 0; if (hop) p -= W; p[0] = mix(p[0], c, 240); p[1] = mix(p[1], c, 240); p[-W] = mix(p[-W], c, 240); p[1 - W] = mix(p[1 - W], c, 240); p[(flp[i] & 1 ? 2 : -1) - W] = mix(p[(flp[i] & 1 ? 2 : -1) - W], c, 230); p[(flp[i] & 1 ? -1 : 2)] = mix(p[(flp[i] & 1 ? -1 : 2)], c, 200); continue; }
        for (k = 0; k < q->n; k++) { u32 *p = fb + (y + q->p[k][1]) * W + x + q->p[k][0]; *p = mix(*p, c, al); } }
    for (i = 0; i < 3600; i++) if (dens[i]) { int m = (i / 60) * LW + i % 60, v = dens[i] * 7; if (v > 44) v = 44; L[0][m] -= v; L[1][m] -= v; L[2][m] -= (v * 3) >> 2; }   /* many birds make a shadow in the air: wet ink around them */
}
/* places for a word: every bird gets a dot of a letter */
static int spots_text(const char *s, float x0, float a0, float k, int from)
{
    static short Q[9000][2]; int n = 0, x = 0, i, j, m; const char *p; float w = tw(3, s, 2); for (p = s; *p; p++) { int c = *p - 32; const uint8_t *d = fh_d + fh_i[c].o; int gw = fh_i[c].w; if (c) for (j = 0; j < fh_H; j++) for (i = 0; i < gw; i++) if (d[j * gw + i] > 120 && n < 9000) { Q[n][0] = (short)(x + i); Q[n][1] = (short)j; n++; } x += fh_i[c].a + 2; }
    if (!n) return 0; m = nb - from; for (i = 0; i < m; i++) { int q = (int)((i + .5f) * n / m); q = (q + (hsh(i, 5) % 5)) % n; tx[from + i] = x0 + (Q[q][0] - w * .5f + rnd(i, 8) * .8f) * k; ta_[from + i] = a0 - (Q[q][1] - 26 + rnd(i, 9) * .8f) * k; stt[from + i] = ST_HOLD; } return n;
}
static void release_all(void) { int i; for (i = 0; i < nb; i++) if (stt[i] == ST_HOLD) stt[i] = ST_FLOCK; }
