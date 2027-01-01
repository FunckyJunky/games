/* sim.h - the rules: ears, eyes, sleepers, the dog, the rockets; and the guide, who looks fourteen seconds ahead in time and finds a way that nobody sees or hears. */
#define SNEAK 1.65f
#define HURRY 2.9f
typedef struct { float x, y, ang, t, stir, stT, alA, meter, walk, sp; int st, lured, pn, pi; uint8_t path[260][2]; float say; } Act;      /* st 0 as always, 1 heard something, 2 awake in bed */
static Act AC_[9]; static struct { float x, y, ang, walk, sp, cx, cy, cwalk, csp, cang; int cat, lit, in; float ring, ringr, ringx, ringy, hst[40][2]; int hp; float hd, stepn, putT; } PL;
static float simt; static int oi; static unsigned found_b; static int dreams, wokeups; static float respx, respy; static int caught = -1; static float caughtT; static int sim_calm;
static int solid_at(float x, float y) { int i = fli(x * 4), j = fli(y * 4); return i < 0 || j < 0 || i >= GX || j >= GY || HS.solid[j][i]; }
static int los(float x0, float y0, float x1, float y1) { float dx = x1 - x0, dy = y1 - y0, d = sqrtf(dx * dx + dy * dy), t; int n = (int)(d / .17f) + 1, i; for (i = 1; i < n; i++) { t = d * i / n; if (t < .75f || d - t < .12f) continue; if (HS.tall[giy(y0 + dy * i / n)][gix(x0 + dx * i / n)]) return 0; } return 1; }
static float angd(float a, float b) { float d = a - b; while (d > PI_) d -= 2 * PI_; while (d < -PI_) d += 2 * PI_; return d; }
static float atan2_(float y, float x) { float ax = absf(x), ay = absf(y), a = minf(ax, ay) / (maxf(ax, ay) + 1e-9f), s = a * a, r = ((-.0464964749f * s + .15931422f) * s - .327622764f) * s * a + a; if (ay > ax) r = 1.57079637f - r; if (x < 0) r = PI_ - r; return y < 0 ? -r : r; }
static int in_creak(float x, float y) { int i; for (i = 0; i < HS.nc; i++) if (x > HS.cr[i].x0 && x < HS.cr[i].x1 && y > HS.cr[i].y0 && y < HS.cr[i].y1) return 1; return 0; }
typedef struct { float x, y, ang, R, hw; int eyes, torch, mv; } See;      /* eyes 0 none, 1 a cone, 2 a nose (round) */
#define WAKE_T 5.5f
static float fwph(float dt) { float p = FW.ph + dt; while (p >= FW.T) p -= FW.T; return p; }
/* where somebody is, and where he looks, dt seconds from now (nothing in this town is left to chance) */
static void state_at(int i, float dt, See *s)
{
    const Actor *a = &HS.a[i]; Act *q = &AC_[i]; float t = q->t + dt; s->x = q->x; s->y = q->y; s->ang = q->ang; s->R = 4.2f; s->hw = .50f; s->eyes = 1; s->torch = 0; s->mv = 0;
    switch (a->kind) {
    case WHO_SLEEP: s->y += 1.55f; s->R = 4.0f; s->hw = .62f; s->eyes = q->st == 2 && dt < q->stT - .3f; s->ang = a->ang + .9f * sn((WAKE_T - q->stT + dt) * 1.3f); break;
    case WHO_WALK: { int k, n = a->n; float tot = 0, d; if (q->st == 1) { if (dt < q->stT) { s->ang = q->alA; s->torch = a->look == LK_KID; break; } t = q->t + dt - q->stT; } for (k = 0; k < n; k++) { const float *p = a->p[k], *r = a->p[(k + 1) % n]; d = sqrtf((p[0] - r[0]) * (p[0] - r[0]) + (p[1] - r[1]) * (p[1] - r[1])); tot += d / a->spd + r[2]; } while (t >= tot) t -= tot; s->torch = a->look == LK_KID; s->R = s->torch ? 3.8f : 4.2f; for (k = 0; k < n; k++) { const float *p = a->p[k], *r = a->p[(k + 1) % n], *z = a->p[(k + 2) % n]; float w; d = sqrtf((p[0] - r[0]) * (p[0] - r[0]) + (p[1] - r[1]) * (p[1] - r[1])); w = d / a->spd; if (t < w) { s->x = mixf(p[0], r[0], t / w); s->y = mixf(p[1], r[1], t / w); s->ang = atan2_(r[1] - p[1], r[0] - p[0]); s->mv = 1; break; } t -= w; if (t < r[2]) { float a0 = atan2_(r[1] - p[1], r[0] - p[0]), a1 = atan2_(z[1] - r[1], z[0] - r[0]), e = sst(r[2] - .6f, r[2], t); s->x = r[0]; s->y = r[1]; s->ang = a0 + angd(a1, a0) * e; break; } t -= r[2]; } break; }
    case WHO_SIT: { float d0 = a->p[0][1], d1 = a->p[1][1], e, A0 = a->p[0][0], A1 = a->p[1][0]; if (q->st == 1 && dt < q->stT) { s->ang = q->alA; break; } if (a->look == LK_INSP) { t = fwph(dt) - 1.2f; if (t < 0) t += FW.T; }      /* he listens to the rockets: with each bang he looks to the left */ while (t >= d0 + d1) t -= d0 + d1; e = t < d0 ? 1 - sst(0, .7f, t) : sst(d0, d0 + .7f, t); s->ang = A0 + angd(A1, A0) * e; s->R = 5.4f; s->hw = .62f; break; }
    case WHO_GUEST: { float p = fwph(dt), e = p > FW.T - 3.1f ? sst(FW.T - 3.1f, FW.T - 2.7f, p) : 1 - sst(.9f, 1.5f, p), b = a->ang + .55f * sn(simt * .45f + dt * .45f + i * 1.9f); if (q->st == 1 && dt < q->stT && e < .1f) { s->ang = q->alA; break; } s->ang = b + angd(NORTH, b) * e; s->R = 3.3f; s->hw = .48f; break; }
    case WHO_DOG: s->eyes = 2; s->R = 1.9f; if (q->lured) { float k = q->pi + dt * 2.2f * 4; int c = (int)k; if (c >= q->pn - 2) c = q->pn - 2; if (c < 0) c = 0; s->x = (q->path[c][0] + .5f) * GC; s->y = (q->path[c][1] + .5f) * GC; s->mv = c < q->pn - 2; s->eyes = 0; } break;
    default: s->eyes = 0; }
}
static int sees(const See *s, float x, float y, int lit, float margin) { float dx = x - s->x, dy = y - s->y, d2 = dx * dx + dy * dy, R_ = lit || s->torch || s->eyes == 2 ? s->R : 1.15f; R_ += margin; if (!s->eyes || d2 > R_ * R_) return 0; if (s->eyes == 1 && d2 > .40f && absf(angd(atan2_(dy, dx), s->ang)) > s->hw + margin * .5f) return 0; return los(s->x, s->y, x, y); }
static void noise_(float x, float y, float r, float loud)
{
    int i; PL.ring = 1; PL.ringr = r; PL.ringx = x; PL.ringy = y; if (mask_at(FW.ph) || sim_calm) return;
    for (i = 0; i < HS.na; i++) { Act *q = &AC_[i]; const Actor *a = &HS.a[i]; float dx = q->x - x, dy = q->y - y, d = sqrtf(dx * dx + dy * dy); if (d > r || a->kind == WHO_DOG || a->kind == WHO_STAND) continue; if (a->kind == WHO_SLEEP) { if (q->st == 2) { q->stT = WAKE_T; continue; } q->stir += loud * (1.2f - .6f * d / r); if (q->stir >= 1) { q->st = 2; q->stT = WAKE_T; q->stir = .25f; wokeups++; snd_wake(); } else snd_stir(); } else { q->st = 1; q->stT = 2.6f; q->alA = atan2_(y - q->y, x - q->x); q->say = 1.6f; snd_stir(); } }
}
/* ---- ways ---- */
static uint16_t dist[GY][GX]; static int dtx = -1, dty = -1;
static void flood(uint16_t f[GY][GX], int tx, int ty)
{
    static int16_t qx[GX * GY], qy[GX * GY]; int h = 0, t = 0, k; static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 }; memset(f, 0xff, sizeof(uint16_t) * GX * GY); if (HS.solid[ty][tx]) { int r, a, b, ok = 0; for (r = 1; r < 8 && !ok; r++) for (b = -r; b <= r && !ok; b++) for (a = -r; a <= r; a++) if (ty + b >= 0 && ty + b < GY && tx + a >= 0 && tx + a < GX && !HS.solid[ty + b][tx + a]) { tx += a; ty += b; ok = 1; break; } }
    f[ty][tx] = 0; qx[t] = tx; qy[t++] = ty; while (h < t) { int x = qx[h], y = qy[h]; h++; for (k = 0; k < 4; k++) { int a = x + DX[k], b = y + DY[k]; if (a < 0 || b < 0 || a >= GX || b >= GY || HS.solid[b][a] || f[b][a] != 0xffff) continue; f[b][a] = f[y][x] + 1; qx[t] = a; qy[t++] = b; } }
}
/* ---- the guide ---- */
#define PLN 88
#define PDT .158f
static uint8_t par[PLN + 1][GY][GX], rch[2][GY][GX]; static int pl_l, pl_ok, pl_tx, pl_ty, pl_sx, pl_sy, pc[PLN + 1][2], pc_n; static float pl_t0, pl_age, act_age; static int pl_reach, plan_fail, pr_x, pr_y, pl_sd;
static uint8_t dng[GY][GX];
static void danger(float dt, int first)
{
    int i; if (first) memset(dng, 0, sizeof dng); if (sim_calm) return; for (i = 0; i < HS.na; i++) { See s; int x, y, x0, x1, y0, y1; float p = fwph(dt); int ro = flash_at(p) > .2f; state_at(i, dt, &s); if (!s.eyes) continue; x0 = gix(s.x - s.R - .5f); x1 = gix(s.x + s.R + .5f); y0 = giy(s.y - s.R - .5f); y1 = giy(s.y + s.R + .5f); for (y = y0; y <= y1; y++) for (x = x0; x <= x1; x++) if (!HS.solid[y][x] && !dng[y][x]) { float X = (x + .5f) * GC, Y_ = (y + .5f) * GC, ex = X - s.x, ey = Y_ - s.y; int L = ro ? litB[y][x] : litA[y][x]; if (ex * ex + ey * ey > (s.R + .45f) * (s.R + .45f)) continue; dng[y][x] = sees(&s, X, Y_, L, .30f) || sees(&s, X + .12f, Y_, L, .30f) || sees(&s, X - .12f, Y_, L, .30f) || sees(&s, X, Y_ + .12f, L, .30f) || sees(&s, X, Y_ - .12f, L, .30f); } }
}
static void plan_start(float tx, float ty) { pl_tx = gix(tx); pl_ty = giy(ty); if (pl_tx != dtx || pl_ty != dty) { flood(dist, pl_tx, pl_ty); dtx = pl_tx; dty = pl_ty; } pl_sx = gix(PL.x); pl_sy = giy(PL.y); pl_l = 0; pl_age = 0; pl_reach = -1; memset(rch, 0, sizeof rch); memset(par[0], 0, sizeof par[0]); rch[0][pl_sy][pl_sx] = 1; par[0][pl_sy][pl_sx] = 1; }
static void plan_step(int layers)
{
    static const int DX[6] = { 0, 0, 1, -1, 0, 0 }, DY[6] = { 0, 0, 0, 0, 1, -1 }; while (layers-- > 0 && pl_l < PLN && pl_reach < 0) {
        int x, y, k, l = pl_l; float t = (l + 1) * PDT - pl_age * 0; int mk = mask_at(fwph(t - pl_age)) && mask_at(fwph(t - pl_age + .12f)); uint8_t (*a)[GX] = rch[l & 1], (*b)[GX] = rch[(l + 1) & 1]; if (l % 3 == 0) { danger(t - pl_age, 1); danger(t - pl_age + .26f, 0); danger(t - pl_age + .5f, 0); if (l == 0) pl_sd = dng[pl_sy][pl_sx]; } memset(b, 0, GX * GY); memset(par[l + 1], 0, GX * GY);
        for (y = 1; y < GY - 1; y++) for (x = 1; x < GX - 1; x++) if (a[y][x]) for (k = 1; k < 6; k++) { int u = x + DX[k], v_ = y + DY[k]; if (b[v_][u] && k != 1) continue;      /* being there already is better than coming now: walk first, wait later */ if (HS.solid[v_][u]) continue; if (dng[v_][u] && !(pl_sd && l < 6)) continue; if (!mk && !sim_calm && in_creak((u + .5f) * GC, (v_ + .5f) * GC) && !(l < 3 && in_creak(PL.x, PL.y))) continue; b[v_][u] = 1; par[l + 1][v_][u] = k; }
        pl_l++; for (y = -1; y <= 1; y++) for (x = -1; x <= 1; x++) { int u = pl_tx + x, v_ = pl_ty + y; if (u >= 0 && v_ >= 0 && u < GX && v_ < GY && b[v_][u] && dist[v_][u] < 2) { pl_reach = pl_l; pr_x = u; pr_y = v_; if (dist[v_][u] == 0) x = y = 2; } } }
    if (pl_l >= PLN || pl_reach >= 0) {                               /* walk back through time */
        int l = pl_l, x, y, bx = -1, by = -1, k; unsigned bd = 1u << 30; if (pl_reach < 0) { for (y = 0; y < GY; y++) for (x = 0; x < GX; x++) if (rch[l & 1][y][x] && dist[y][x] < bd) { bd = dist[y][x]; bx = x; by = y; } plan_fail++; } else { bx = pr_x; by = pr_y; plan_fail = 0; }
        if (bx >= 0) { pc_n = l; for (; l >= 0; l--) { pc[l][0] = bx; pc[l][1] = by; if (l > 0) { k = par[l][by][bx]; bx -= DX[k]; by -= DY[k]; } } pl_ok = 1; act_age = pl_age; } else pl_ok = 0; pl_t0 = pl_age; pl_l = 0; pl_reach = -2; }
}
/* ---- people, each frame ---- */
static void lure(int i) { static uint16_t f[GY][GX]; Act *q = &AC_[i]; int x, y, n = 0, k; static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 }; flood(f, gix(PL.cx), giy(PL.cy)); x = gix(q->x); y = giy(q->y); if (HS.solid[y][x] || f[y][x] == 0xffff) return; while (f[y][x] && n < 258) { q->path[n][0] = x; q->path[n++][1] = y; for (k = 0; k < 4; k++) { int a = x + DX[k], b = y + DY[k]; if (a >= 0 && b >= 0 && a < GX && b < GY && f[b][a] < f[y][x]) { x = a; y = b; break; } } } q->path[n][0] = x; q->path[n++][1] = y; if (n < 4) return; q->pn = n - 1; q->pi = 0; q->t = 0; q->lured = 1; }
static void sim_reset(float x, float y)
{
    int i; for (i = 0; i < HS.na; i++) { Act *q = &AC_[i]; const Actor *a = &HS.a[i]; if (q->lured) continue; memset(q, 0, sizeof *q); q->x = a->x; q->y = a->y; q->ang = a->ang; if (a->kind == WHO_WALK) q->t = 1.5f; } PL.x = x; PL.y = y; PL.sp = 0; if (!PL.cat) { PL.cx = x; PL.cy = y - .3f; if (solid_at(PL.cx, PL.cy)) PL.cy = y; } for (i = 0; i < 40; i++) { PL.hst[i][0] = PL.cx; PL.hst[i][1] = PL.cy; } PL.hp = 0; PL.hd = 0; caught = -1; PL.ring = 0; pl_ok = 0; pl_reach = -2; plan_fail = 0; dtx = -1;
}
static void people_step(float dt)
{
    int i, lit; simt += dt; { float o = FW.ph; FW.ph += dt; if (o < FLASH0 - .55f && FW.ph >= FLASH0 - .55f) { snd_whistle(); FW.n++; } if (o < BANG0 && FW.ph >= BANG0) snd_bang(FW.n); if (FW.ph >= FW.T) FW.ph -= FW.T; rk = flash_at(FW.ph); { u32 c = RCOL[FW.n % 6]; rkc[0] = .35f + .65f * (c >> 16 & 255) / 255.f; rkc[1] = .35f + .65f * (c >> 8 & 255) / 255.f; rkc[2] = .35f + .65f * (c & 255) / 255.f; } }
    lit = lum_at(PL.x, PL.y) > .085f; PL.lit = lit; if (PL.ring > 0) PL.ring -= dt * 1.6f;
    for (i = 0; i < HS.na; i++) { Act *q = &AC_[i]; const Actor *a = &HS.a[i]; See s; int z; q->stir = maxf(0, q->stir - dt * .045f); if (q->say > 0) q->say -= dt;
        if (q->st) { q->stT -= dt; if (q->stT <= 0) { q->st = 0; } } if (!(a->kind == WHO_WALK && q->st == 1)) { if (a->kind == WHO_DOG && q->lured) { q->t += dt; while (q->t > 1 / 8.8f) { q->t -= 1 / 8.8f; if (q->pi < q->pn - 2) q->pi++; } } else q->t += dt; if (q->t > 5000) q->t = 0; }
        if (a->kind == WHO_STAND) continue; state_at(i, 0, &s); if (a->kind == WHO_WALK || a->kind == WHO_DOG) { float dx = s.x - q->x, dy = s.y - q->y, d; if (a->kind == WHO_DOG) { float k = minf(1, dt * 9); dx *= k; dy *= k; } d = sqrtf(dx * dx + dy * dy); q->x += dx; q->y += dy; q->walk += d * 1.1f; q->sp = mixf(q->sp, d > .003f, minf(1, dt * 8)); if (a->kind == WHO_DOG && q->lured) { float w = d > .004f ? atan2_(dy, dx) : atan2_(PL.cy - q->y, PL.cx - q->x); q->ang += angd(w, q->ang) * minf(1, dt * 7); } } if (a->kind != WHO_DOG && a->kind != WHO_SLEEP) q->ang += angd(s.ang, q->ang) * minf(1, dt * 9);
        if (sim_calm) continue; z = sees(&s, PL.x, PL.y, lit, 0); if (z) { float dx = PL.x - s.x, dy = PL.y - s.y, d = sqrtf(dx * dx + dy * dy); if (q->meter == 0) snd_see(); q->meter += dt * (d < 1.5f ? 2.2f : 1.35f); } else q->meter = maxf(0, q->meter - dt * .8f); if (q->meter >= 1 && caught < 0) { caught = i; caughtT = 0; dreams++; snd_caught(); } }
}
static void player_step(float dt, int ix, int iy, int hurry)
{
    float sp = hurry ? HURRY : SNEAK, l = ix && iy ? .7071f : 1, dx = ix * sp * l * dt, dy = iy * sp * l * dt, ox = PL.x, oy = PL.y, d; if (ix || iy) { float w = atan2_(iy, ix); PL.ang += angd(w, PL.ang) * minf(1, dt * 14); }
    if (dx != 0) { if (!solid_at(PL.x + dx, PL.y)) PL.x += dx; else if (!iy) { int k; for (k = 1; k <= 2; k++) { if (!solid_at(PL.x + dx, PL.y + k * .22f) && !solid_at(PL.x, PL.y + k * .22f)) { PL.y += sp * dt * .7f; break; } if (!solid_at(PL.x + dx, PL.y - k * .22f) && !solid_at(PL.x, PL.y - k * .22f)) { PL.y -= sp * dt * .7f; break; } } } }
    if (dy != 0) { if (!solid_at(PL.x, PL.y + dy)) PL.y += dy; else if (!ix) { int k; for (k = 1; k <= 2; k++) { if (!solid_at(PL.x + k * .22f, PL.y + dy) && !solid_at(PL.x + k * .22f, PL.y)) { PL.x += sp * dt * .7f; break; } if (!solid_at(PL.x - k * .22f, PL.y + dy) && !solid_at(PL.x - k * .22f, PL.y)) { PL.x -= sp * dt * .7f; break; } } } }
    dx = PL.x - ox; dy = PL.y - oy; d = sqrtf(dx * dx + dy * dy); PL.walk += d * (hurry ? .9f : 1.25f); PL.sp += ((d > .002f ? 1 : 0) - PL.sp) * minf(1, dt * 10); PL.stepn += d; PL.hd += d;
    if (in_creak(PL.x, PL.y)) { if (PL.stepn > .42f) { PL.stepn = 0; snd_creak(); noise_(PL.x, PL.y, 6.0f, .5f); } } else if (PL.stepn > .62f) { PL.stepn = 0; snd_step(hurry); if (hurry) noise_(PL.x, PL.y, 3.8f, .24f); }
    if (PL.hd > .1f) { PL.hd = 0; PL.hp = (PL.hp + 1) % 40; PL.hst[PL.hp][0] = PL.x; PL.hst[PL.hp][1] = PL.y; }
    if (!PL.cat) { float *h = PL.hst[(PL.hp + 33) % 40]; float ex = h[0] - PL.cx, ey = h[1] - PL.cy, e; if (d < .002f) { ex *= .5f; ey *= .5f; } e = sqrtf(ex * ex + ey * ey); { float k = minf(1, dt * 7); PL.cx += ex * k; PL.cy += ey * k; PL.cwalk += e * k * 1.5f; PL.csp += ((e * k > .004f) - PL.csp) * minf(1, dt * 9); if (e > .03f) PL.cang += angd(atan2_(ey, ex), PL.cang) * minf(1, dt * 9); } } else PL.csp = 0;
}
