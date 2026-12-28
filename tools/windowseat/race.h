/* race.h - the rules of the race: water, wind, roads, ice, rivers, and how Kit's drop behaves.  World: x 0..240, y down; the finish is LEG[l].len */
#define NLEG 9
enum { L_CITY, L_BREATH, L_WIND, L_TUNNEL, L_SPONGE, L_FROST, L_RIVER, L_CAR, L_DAWN };
static const struct { const char *name, *place, *time; int th, len; float breath; int song, bpm; float par; const char *goal, *help; } LEG[NLEG] = {
    { "FIRST", "The city", "21:40", TH_CITY, 4000, .62f, SG_RACE, 92, 84, "Race Kit to the bottom", "You are the blue drop. Steer with LEFT and RIGHT. Eat small drops: they make you big, and a big drop is fast. DOWN or A makes you run faster, but it costs water. UP or B holds you on the glass." },
    { "BREATH", "The fields", "22:35", TH_FIELD, 5200, 1.0f, SG_RACE, 88, 90, "Follow Nora's road down", "Breath on the glass makes you slow. The road that Nora draws with her finger is clear glass, and there you are very fast. Stay on the road. The little dots show it." },
    { "WIND", "The other train", "23:55", TH_YARD, 4200, .70f, SG_RACE, 98, 116, "Get down. Hold on in the wind", "Sometimes another train goes past. First you hear it, then the wind comes and pushes you to the side. Hold UP (or B) until it is gone. At the edge of the window you lose water." },
    { "MIRROR", "The long tunnel", "01:10", TH_TUNNEL, 4600, .50f, SG_TUNNEL, 76, 64, "Find the way in the dark", "It is dark. When a lamp goes past, look where the rubber bars are, and remember the hole. The little dots show the way, too." },
    { "SPONGE", "A small station", "02:20", TH_STATION, 5400, .55f, SG_CHASE, 132, 90, "Run away from the wiper", "A man washes the window from the top to the bottom. If the wiper touches you, you go back a little. Hold DOWN (or A) to run. Eat drops, because running costs water. Soap is fast, but it is hard to steer." },
    { "FROST", "The mountains", "03:45", TH_MOUNT, 4400, .80f, SG_RACE, 84, 84, "From warm hand to warm hand", "Ice makes you slow and cold. Where Nora put her hand, the glass is warm. Go from hand to hand. Kit's wet track is not cold, so you can follow him, too. If you freeze, Nora breathes on you." },
    { "RIVERS", "The sea", "05:05", TH_SEA, 6600, .45f, SG_SEA, 104, 70, "Ride the rivers down", "It rains so hard that small rivers run down the glass. In a river you are very fast and you get water. When a river ends, steer to the next one. The dots show where." },
    { "1993", "The summer car", "Long ago", TH_SUMMER, 3800, .55f, SG_SUMMER, 96, 90, "Stay close, but let Nora win", "Now you are Kit, the orange drop. Nora is the blue drop. Stay close to her, or she will see that you are not trying. Just before the end, hold UP and let her go first." },
    { "DAWN", "The last hour", "06:50", TH_DAWN, 3200, .55f, SG_DAWN, 80, 90, "Fill Kit's drop, so he wins", "Kit always stops to let you win. But a full drop cannot stop! Eat small drops. Then hold UP and wait for Kit. When you touch, your water goes to him. When he is full, he must run." } };

typedef struct { float x, y, vx, vy, m, wob, hit; } Drop;
static Drop D[2]; static int leg, fin, me = 0;                      /* D[0] Nora's drop, D[1] Kit's.  me = the one you steer */
typedef struct { float x, y, r; uint8_t k, on; } Bead; enum { BD_SMALL, BD_MEM, BD_CRUMB };
typedef struct { float x0, y0, x1, y1; } Seg_;
typedef struct { float x, y, r; int k; } Blob; enum { BL_STICKER, BL_GUM, BL_LEAF, BL_MOTH };
#define NBD 260
#define NSG 40
#define NBL 24
#define CH 96
static Bead bd[NBD]; static Seg_ sg[NSG]; static Blob bl_[NBL]; static int nbd, nsg, nbl, genC, genY; static struct { float x, y; } hd[6]; static int nhd;
static float camy, raceT, wind, gustk, warnk, blade, bladev, cold, frozen, sus, kitfull, roadY, fingerK, cutT; static int gdir, phase_, combo, tries_, ck, stoppedK, cried, eaten, memgot; static float comboT, dryT, doneT, helpK; enum { PH_READY, PH_RUN, PH_DONE, PH_CAUGHT };
static float bspeed; static void toast(const char *s, float t);
#define RAD(m) (6.4f + (m) * .066f)
static int onseg = -1; static float slipT, stillT, stillY;      /* the bar you lie on; a way out if you lie still too long */
static int fair, kitwon;                                       /* after the story Kit really races */
static int up_, dn_, lf_, rt_i;                                 /* what the player asks for */

/* what Nora murmurs while she plays: at a quarter, at the half, and when Kit stops */
static const char *MUR[NLEG][3] = { { "I am leaning. It helps.", "He is good tonight.", "He stopped? Go! Go!" }, { "That was meant to be a house.", "Kit never looks at the road.", "He waits again. Funny." }, { "Somebody over there waves at me.", "Eleven years. For one boat.", "Now! Before the next train!" }, { "I can hear every wheel now.", "Is that really my face?", "I see the end of the tunnel." },
    { "Sorry! Sorry, sir!", "He is very good at his work.", "Come on, both of you!" }, { "My hand is getting cold.", "Dad drove here in the snow. Singing.", "Why do you stop, Kit?" }, { "I smell salt. Or I think I do.", "Not that river! The other one!", "There. He does it again." }, { "Nora leans to the left. It is funny.", "Do not laugh. She will hear you.", "Slowly now. Slowly." }, { "Drink, Kit. Drink.", "He always gave me the green sweet.", "Stay. Wait for him." } };
static int mur_n;
static float spine(float y)
{
    float s; if (y < 120) y = 120;
    if (leg == L_RIVER) { int k = fli(y / 330); static const float LX[5] = { 62, 150, 96, 190, 120 }; float a = LX[(k + 300) % 5], b = LX[(k + 301) % 5], u = y / 330 - k; return a + (b - a) * sst(.82f, 1.f, u) + 15 * sn(y * .021f); }
    s = 120 + 128 * (n1(y / 175, 300 + leg * 7) - .5f) + 34 * sn(y * .0135f + leg);
    if (y > fin - 260) s = mixf(s, 120, sst(fin - 260, fin - 60, y));
    return clf(s, 36, 204);
}
static void bead(float x, float y, float r, int k) { if (nbd < NBD) { bd[nbd].x = clf(x, 5, 235); bd[nbd].y = y; bd[nbd].r = r; bd[nbd].k = k; bd[nbd++].on = 1; } }
static void seg(float a, float b, float c, float d) { if (nsg < NSG) { sg[nsg].x0 = a; sg[nsg].y0 = b; sg[nsg].x1 = c; sg[nsg++].y1 = d; } }
static int gapbar(int c) { static const int EV[NLEG] = { 6, 7, 7, 3, 5, 7, 99, 6, 8 }; return c > 3 && c % EV[leg] == EV[leg] - 1 && c * CH < fin - 200; }
static float mem_y(int k) { int c = (int)(fin * (k ? .70f : .34f)) / CH; while (gapbar(c) || gapbar(c + 1)) c++; return c * CH + 34; }      /* never close above a bar */
static float mem_x(int k) { float s = spine(mem_y(k)); return s > 120 ? s - 58 - 14 * rnd(leg, k + 5) : s + 58 + 14 * rnd(leg, k + 5); }
static int hand_i(int c) { return c > 1 && c % 3 == 0; }
/* what a strip of glass looks like: breath, dirt, soap, ice */
static void glass_row(int y)
{
    int x, L = (int)(LEG[leg].breath * 235); uint8_t *f = fog[y & 255], *b = fogb[y & 255], *m = mat[y & 255]; const uint8_t *n = ntex + (y & 255) * 256, *n2 = ntex + ((y * 3 + 91) & 255) * 256; float sp = spine(y);
    for (x = 0; x < W; x++) {
        int v = L + ((n[x] - 128) * 70 >> 8), e = x < 120 ? x : 239 - x; v += e < 20 ? (20 - e) * 4 : 0; m[x] = 0;
        if (leg == L_FROST) { if (n2[x] > 62 || absf(x - sp) > 60) { m[x] = MT_ICE; } }
        else if ((leg == L_CITY || leg == L_WIND || leg == L_TUNNEL || leg == L_CAR) && y > 700 && ntex[((y + 91) & 255) * 256 + ((x + 7) & 255)] > 180 && absf(x - sp) > 26) { m[x] = MT_DIRT; }
        else if (leg == L_SPONGE && y > 300 && n2[(x + 40) & 255] > 188) m[x] = MT_SOAP;
        f[x] = b[x] = v < 0 ? 0 : v > 255 ? 255 : v;
    }
}
static void doodle(int k, float x, float y)                     /* things Nora drew before */
{
#define W_(a, b, c, d) wetline(x + (a), y + (b), x + (c), y + (d), 2.6f, 14)
    int i; switch (k % 5) {
    case 0: W_(-14, 14, -14, -4); W_(-14, -4, 0, -18); W_(0, -18, 14, -4); W_(14, -4, 14, 14); W_(14, 14, -14, 14); W_(-3, 14, -3, 4); W_(-3, 4, 4, 4); W_(4, 4, 4, 14); break;
    case 1: for (i = 0; i < 12; i++) W_(16 * cs(i * .524f), 9 * sn(i * .524f), 16 * cs((i + 1) * .524f), 9 * sn((i + 1) * .524f)); W_(-15, 0, -26, -9); W_(-26, -9, -26, 9); W_(-26, 9, -15, 0); W_(7, -2, 8, -2); break;
    case 2: for (i = 0; i < 10; i++) { W_(9 * cs(i * .628f), 9 * sn(i * .628f), 9 * cs((i + 1) * .628f), 9 * sn((i + 1) * .628f)); if (i & 1) W_(14 * cs(i * .628f), 14 * sn(i * .628f), 20 * cs(i * .628f), 20 * sn(i * .628f)); } break;
    case 3: W_(-20, 4, 20, 4); W_(-20, 4, -12, 14); W_(-12, 14, 12, 14); W_(12, 14, 20, 4); W_(0, 4, 0, -20); W_(0, -20, 14, -2); W_(14, -2, 0, -2); break;
    default: for (i = 0; i < 12; i++) W_(16 * cs(i * .524f), 16 * sn(i * .524f), 16 * cs((i + 1) * .524f), 16 * sn((i + 1) * .524f)); W_(-6, -5, -5, -4); W_(6, -5, 7, -4); for (i = 0; i < 5; i++) W_(9 * cs(.5f + i * .43f), 1 + 8 * sn(.5f + i * .43f), 9 * cs(.5f + (i + 1) * .43f), 1 + 8 * sn(.5f + (i + 1) * .43f)); break; }
}
static void gen_chunk(int c)
{
    float y0 = c * CH, s; int i, k, len = fin; static const float DN[NLEG] = { .74f, .60f, .70f, .62f, .84f, .66f, .32f, .64f, .40f };
    if (y0 > len - 40) return;
    for (i = 0; i < 4; i++) { float y = y0 + i * 24 + 10 * rnd(c * 9 + i, leg); if (y > 150 && y < len - 40 && rnd(c * 11 + i, leg + 40) < DN[leg]) { s = spine(y); bead(s + 24 * (rnd(c * 13 + i, leg + 9) - .5f), y, 2.8f + 1.7f * rnd(c, i + leg), BD_SMALL); } }
    for (i = 0; i < 9; i++) { float y = y0 + CH * rnd(c * 17 + i, leg + 70), x = 8 + 224 * rnd(c * 19 + i, leg + 71); if (y > 40 && y < len - 30) bead(x, y, 1.f + 2.3f * rnd(c * 23 + i, 72) * rnd(c * 29 + i, 73), BD_SMALL); }
    if (leg < 8) for (k = 0; k < 2; k++) { float y = mem_y(k); if (y >= y0 && y < y0 + CH && !(memgot >> k & 1)) bead(mem_x(k), y, 10, BD_MEM); }
    if (gapbar(c)) { float y = y0 + 60; s = spine(y); seg(-4, y - 26, s - 27, y); seg(244, y - 26, s + 27, y); }
    else if (c > 3 && y0 < len - 260) {
        if (rnd(c, leg + 80) > .45f && leg != L_BREATH && leg != L_RIVER) { float y = y0 + 20 + 40 * rnd(c, 81), sd; s = spine(y); sd = rnd(c, 82) > .5f ? 1 : -1; if ((s > 150 && sd > 0) || (s < 90 && sd < 0)) sd = -sd; if (absf(y - mem_y(0)) > 90 && absf(y - mem_y(1)) > 90) { float a = s + sd * (27 + 8 * rnd(c, 83)), b = a + sd * (28 + 34 * rnd(c, 84)); seg(a, y + 12, b, y - 6 + 30 * rnd(c, 85)); } }
        if (rnd(c, leg + 90) > .5f && nbl < NBL) { float y = y0 + 30 + 40 * rnd(c, 91), r = 12 + 8 * rnd(c, 92), sd = rnd(c, 93) > .5f ? 1 : -1; s = spine(y); if ((s > 150 && sd > 0) || (s < 90 && sd < 0)) sd = -sd; for (k = 0; k < nsg; k++) if (absf(sg[k].y0 - y) < 40) sd = 0; for (k = 0; k < 2 && leg < 8; k++) if (absf(mem_y(k) - y) < 50) sd = 0; if (sd != 0) { bl_[nbl].x = clf(s + sd * (r + 25), r + 2, 238 - r); bl_[nbl].y = y; bl_[nbl].r = r; bl_[nbl++].k = leg == L_FROST ? BL_LEAF : (int)(rnd(c, 94) * 4) & 3; } } }
    if (leg == L_FROST && hand_i(c) && nhd < 6) { hd[nhd].x = spine(y0 + 48); hd[nhd++].y = y0 + 48; }
}
static float hx_, hy_; static void hand_wet(float x, float y, float r) { int i, j; wet(x, y, r + 1.5f, 10); for (j = fli(y - r); j < y + r; j++) for (i = fli(x - r); i < x + r; i++) if (i >= 0 && i < W) mat[j & 255][i] = 0; }
static void gen_to(float yb)                                     /* make glass as far as yb */
{
    while (genC * CH < yb + CH) gen_chunk(genC++);
    while (genY < yb) {
        glass_row(genY); genY++;
        if (leg == L_FROST) { int i; for (i = 0; i < nhd; i++) if (genY == (int)hd[i].y + 24) { hx_ = hd[i].x; hy_ = hd[i].y; hand_shape(hx_, hy_, 1.35f, hand_wet); } }
        if (leg == L_BREATH && genY % 210 == 60 && genY > 200 && genY < fin - 100) { float s = spine(genY - 30); doodle(genY / 210, s > 120 ? 44 : 196, genY - 28); }
    }
}
static void cull(void)
{
    int i, n; for (i = n = 0; i < nbd; i++) if (bd[i].on && bd[i].y > camy - 20) bd[n++] = bd[i];
    nbd = n; for (i = n = 0; i < nsg; i++) if (maxf(sg[i].y0, sg[i].y1) > camy - 20) sg[n++] = sg[i];
    nsg = n; for (i = n = 0; i < nbl; i++) if (bl_[i].y > camy - 30) bl_[n++] = bl_[i];
    nbl = n; for (i = n = 0; i < nhd; i++) if (hd[i].y > camy - 60) hd[n++] = hd[i];
    nhd = n;
}
static void race_at(float y)                                    /* start, or start again, at a height */
{
    nbd = nsg = nbl = nhd = 0; camy = maxf(y - 92, 0); genY = (int)camy; genC = (int)(camy / CH); slipT = stillT = 0; stillY = y; onseg = -1; D[0].x = clf(spine(y), 60, 180) - 30; D[1].x = clf(spine(y), 60, 180) + 30; D[0].y = D[1].y = y; D[0].vx = D[1].vx = D[0].vy = D[1].vy = 0; D[0].m = 34; D[1].m = 40; D[0].wob = D[1].wob = D[0].hit = D[1].hit = 0;
    if (y > 100) { D[me].x = spine(y); D[1 - me].x = clf(spine(y) + 30, 20, 220); }
    wind = gustk = warnk = 0; blade = y - 190; cold = 1; frozen = 0; combo = 0; comboT = dryT = 0; roadY = camy; fingerK = 0; stoppedK = 0; phase_ = y > 100 ? PH_RUN : PH_READY; gen_to(camy + 250); cull();
}
static void race_start(int l) { leg = l; fin = LEG[l].len; me = l == L_CAR; raceT = 0; sus = 0; kitfull = 0; tries_ = 0; ck = 0; kitwon = 0; fair = 0; mur_n = 0; cried = 0; eaten = 0; doneT = 0; memgot = 0; bspeed = 150; race_at(60); if (l == L_DAWN) { D[1].m = 12; D[0].m = 40; } }

static float river_at(float x, float y, float *cx)              /* are we in a river?  -> 0..1 */
{
    int k = fli(y / 330); float b, d, s = 0; int q;
    for (q = 0; q < 2; q++) { float e = (k - q) * 330.f; static const float LX[5] = { 62, 150, 96, 190, 120 }; if (y < e - 40 || y > e + 330 - (q ? -10 : 40)) continue; b = LX[((k - q) + 300) % 5] + 15 * sn(y * .021f); d = absf(x - b); if (d < 12) { *cx = b; s = 1; } }
    return y > 150 && y < fin - 60 ? s : 0;
}
static void pop_note(void) { combo = comboT > 0 ? combo + 1 : 0; comboT = 1.f; drop_note(combo, .13f); }
static int mem_open = -1;
static void eat(Drop *d, int isme)
{
    int i; float R = RAD(d->m); for (i = 0; i < nbd; i++) if (bd[i].on) {
        float dx = bd[i].x - d->x, dy = bd[i].y - d->y, q = R + bd[i].r; if (dx * dx + dy * dy > q * q) continue;
        if (!isme && bd[i].r > 2.6f) continue;                      /* he is a polite boy: the big ones on the road are for you */
        if (bd[i].k == BD_MEM) { if (!isme) continue; bd[i].on = 0; { int k = absf(bd[i].y - mem_y(0)) < 2 ? 0 : 1; memgot |= 1 << k; mem_open = leg * 2 + k; } d->m = minf(100, d->m + 15); continue; }
        bd[i].on = 0; d->m = minf(100, d->m + (bd[i].r > 1.6f ? 1.6f + bd[i].r * 1.3f : .8f)); d->wob = 1; if (isme && bd[i].r > 1.6f) { pop_note(); eaten++; if (combo > 5) d->m = minf(100, d->m + 1.2f); }
    }
}
/* one drop, one moment.  ix -1..1 steer, iy: 1 run, -1 hold */
static void drop_step(Drop *d, float ix, float iy, float dt, int isme, float boost)
{
    int xi = (int)clf(d->x, 0, 239), yi = (int)d->y & 255, m = mat[yi][xi], f = fog[yi][xi], i; float R = RAD(d->m), sf = 1.12f - .42f * f / 255.f, inp = 1, grip = 7, tv, tx, cx, rv = 0;
    int full = d->m >= 85; if (iy < 0) inp = full ? .55f : .16f; else if (iy > 0) inp = 1.34f;
    if (leg == L_BREATH) sf = m == MT_ROAD ? 1.75f : 1.0f - .62f * f / 255.f;
    if (m == MT_DIRT) sf *= .55f; else if (m == MT_SOAP) { sf *= 1.22f; grip = 1.5f; } else if (m == MT_ICE) sf *= .55f;
    if (leg == L_RIVER) { rv = river_at(d->x, d->y, &cx); if (rv > 0) { sf = 1.55f; d->m = minf(100, d->m + 9 * dt); d->x += (cx - d->x) * minf(1, dt * (absf(ix) > .1f ? .6f : 3)); } }
    if (leg == L_FROST && isme) { if (m == MT_ICE) cold -= dt * .125f; else cold = minf(1, cold + dt * .8f); if (cold <= 0 && frozen <= 0) { frozen = 2.6f; sfx(1700, .12f, 1.2f, 2.76f, 1); hiss(.1f, .5f, .9f, .8f); } if (frozen > 0) { frozen -= dt; inp = 0; ix = 0; if (frozen < 1.2f) { wet(d->x, d->y, 34 * (1.2f - frozen) / 1.2f + 4, 30); } if (frozen <= 0) cold = 1; } sf *= .6f + .4f * cold; }
    if (d->m < 4) sf *= .35f;
    tv = (27 + d->m * .52f) * sf * inp * boost; tx = ix * (72 + (iy < 0 ? -30 : 0)) + wind * (iy < 0 && !full ? .10f : 1 - d->m * .003f);
    d->vy += (tv - d->vy) * minf(1, dt * (inp < .1f ? 11 : 6)); d->vx += (tx - d->vx) * minf(1, dt * grip); d->x += d->vx * dt + 5 * sn(d->y * .09f + isme) * dt; d->y += d->vy * dt;
    if (rv <= 0) d->m = maxf(0, d->m - dt * ((iy < 0 ? .6f : 1.2f + absf(d->vy) * .026f + d->m * .035f) + (iy > 0 ? 9.f : 0)));
    if (d->x < R + 1) { d->x = R + 1; if (wind < -30) d->m = maxf(4, d->m - 11 * dt); } if (d->x > 239 - R) { d->x = 239 - R; if (wind > 30) d->m = maxf(4, d->m - 11 * dt); }
    if (isme) onseg = -1;
    for (i = 0; i < nsg && !(isme && slipT > 0); i++) {                                 /* rubber bars: you slide down along them */
        const Seg_ *s = &sg[i]; float ex = s->x1 - s->x0, ey = s->y1 - s->y0, l2 = ex * ex + ey * ey, t = cl01(((d->x - s->x0) * ex + (d->y - s->y0) * ey) / l2), px_ = d->x - s->x0 - ex * t, py = d->y - s->y0 - ey * t, q = px_ * px_ + py * py, rr = R * .8f + 3;
        if (q < rr * rr) { float l = sqrtf(q) + .001f, nx = px_ / l, ny = py / l; if (l < .3f) { nx = 0; ny = -1; } d->x += nx * (rr - l); d->y += ny * (rr - l); if (ny < 0) { float dir = ey * ex > 0 ? 1 : -1, sp = 34 + d->m * .3f; if (isme) onseg = i; if (absf(ey) < 1) dir = spine(d->y) > d->x ? 1 : -1; if (iy >= 0) d->x += dir * sp * dt; if (d->vy > 12) d->vy = 12; } }
    }
    for (i = 0; i < nbl && !(isme && slipT > 0); i++) { float dx = d->x - bl_[i].x, dy = d->y - bl_[i].y, q = dx * dx + dy * dy, rr = R * .85f + bl_[i].r; if (q < rr * rr) { float l = sqrtf(q) + .001f; d->x += dx / l * (rr - l); d->y += dy / l * (rr - l); if (dy < 0) { d->x += (dx >= 0 ? 1 : -1) * 46 * dt; if (d->vy > 14) d->vy = 14; } } }
    d->x = clf(d->x, R, 240 - R); d->wob = maxf(0, d->wob - dt * 4); d->hit = maxf(0, d->hit - dt * 3);
    wet(d->x, d->y - R * .2f, R * .8f, 5);
    if (d->vy > 20 && ((int)(d->y * .1f) != (int)((d->y - d->vy * dt) * .1f)) && rnd((int)d->y, 5) > .55f) bead(d->x + 3 * sn(d->y), d->y - R * 2.4f, 1.f, BD_CRUMB);
}
static void race_step(float dt)
{
    Drop *p = &D[me], *q = &D[1 - me]; float gap = q->y - p->y, len = fin, ix = (rt_i ? 1 : 0) - (lf_ ? 1 : 0), iy = up_ ? -1 : dn_ ? 1 : 0, ax = 0, ay = 0, boost = 1; int i;
    for (i = 0; i < nbl; i++) if (bl_[i].k == BL_MOTH) bl_[i].x = clf(bl_[i].x + 9 * dt * sn(raceT * .7f + i), bl_[i].r, 240 - bl_[i].r);
    if (phase_ == PH_READY || phase_ == PH_CAUGHT) return;
    if (phase_ == PH_RUN) raceT += dt; comboT -= dt;
    /* weather */
    if (leg == L_WIND || (leg == L_RIVER && p->y > 1500)) {
        float cyc = leg == L_WIND ? 14.5f : 17, u = raceT - 5; int n; if (u > 0 && p->y < len - 300) { n = fli(u / cyc); u -= n * cyc; gdir = n & 1 ? 1 : -1; warnk = u < 1.8f ? sst(0, .4f, u) : 0; gustk = sst(1.8f, 2.3f, u) * (1 - sst(4.2f, 4.8f, u)); { static int ln = -1; if (warnk > 0 && ln != n) { ln = n; hiss(.12f, 2.4f, .12f, 0); } } } else warnk = gustk = 0;
        wind = gdir * gustk * (leg == L_WIND ? 118 : 70);
    }
    if (leg == L_BREATH) { float fy = minf(camy + 214, len - 40); while (roadY < fy) { float s = spine(roadY); int x, j = (int)roadY; if (roadY > 120) { wet(s, roadY, 9.5f, 4); for (x = (int)s - 8; x <= s + 8; x++) if (x >= 0 && x < W) mat[j & 255][x] = MT_ROAD; } roadY += 1; } }
    if (leg == L_SPONGE && phase_ == PH_RUN) {
        float ease = 1 - .06f * minf(tries_, 6), v = (48 + clf((p->y - blade - 112) * .45f, -14, 70)) * ease; bladev += (v - bladev) * minf(1, dt * 2); if (raceT < 2.5f) bladev = 20; if (p->y < len - 30) blade += bladev * dt;
        if ((int)(p->y / 780) * 780 > ck) { ck = (int)(p->y / 780) * 780; }
        if (blade > p->y - 5) { phase_ = PH_CAUGHT; cutT = 0; tries_++; sweep(900, 200, .5f, .16f, 1); hiss(.2f, .6f, .5f, .3f); return; }
        { static int sq; int n = (int)(raceT / 1.15f); if (n != sq) { sq = n; if (blade > camy - 60) sweep(n & 1 ? 760 : 980, n & 1 ? 1120 : 700, .42f, .035f, 1); } }      /* rubber on wet glass */
        if (q->y < blade + 60) boost = 1.6f;
    }
    /* the drop you steer */
    if (p->y < len + 4) {
        if (leg == L_DAWN && kitfull < 1 && p->y > len - 96) { iy = -1; if (p->m > 84) p->m = 84; }       /* not yet: Kit goes first */
        if (leg == L_CAR && p->m > 78) p->m = 78;                /* Kit is small: he can always hold on */
        if (leg == L_CAR && q->y < len && p->y > len - 14) { p->y = len - 52; p->vy = -30; p->hit = 1; toast("No! She must win. Hold UP and wait.", 3); sfx(200, .2f, .3f, 1.41f, 2); }
        drop_step(p, ix, iy, dt, 1, 1); eat(p, 1);
        slipT = maxf(0, slipT - dt); if (absf(p->y - stillY) > 7) { stillY = p->y; stillT = 0; } else if (iy >= 0 && frozen <= 0) { stillT += dt; if (stillT > 3.5f) { stillT = 0; slipT = .8f; } }
        if (p->m < 4) { dryT += dt; if (dryT > 1.6f) { dryT = 0; p->m += 20; p->wob = 1; sfx(300, .2f, .3f, 1.5f, 2); hiss(.12f, .15f, .7f, .4f); } } else dryT = 0;      /* rain always comes */
    }
    /* the other drop */
    if (leg == L_DAWN) {
        if (kitfull < 1) {                                      /* he follows, small and thirsty, and he stops when you stop */
            float want = p->y - (up_ || p->y > len - 97 ? 0 : 40), dx = p->x - q->x; ax = clf(dx * .06f, -1, 1); boost = q->y < want - 60 ? 1.9f : 1.3f; ay = q->y < want - 4 ? 0 : -1; if (q->y > p->y + 6) { boost = 0; ay = -1; }
            q->m = clf(q->m - .5f * dt, 9, 100); if (q->m >= 85) { kitfull = 1; if (fin > q->y + 700) { fin = (int)maxf(q->y + 700, genY + 260); }      /* and now it is not far any more */
            toast("Kit is full! He cannot stop!", 4); for (i = 0; i < 4; i++) drop_note(i * 2, .14f); }
        } else { ax = clf((spine(q->y + 40) - q->x) * .05f, -1, 1); ay = 1; boost = 1.25f; q->m = maxf(q->m, 86); }
        /* a dry morning: a few drops always fall near you */
        { static float rt_; rt_ += dt; if (rt_ > .75f) { rt_ = 0; if (nbd < 200 && kitfull < 1) bead(clf(p->x + 120 * (rnd((int)(raceT * 7), 3) - .5f), 12, 228), p->y > len - 110 ? p->y - 4 + 14 * rnd((int)(raceT * 7), 4) : minf(p->y + 20 + 70 * rnd((int)(raceT * 7), 4), len - 14), 2.6f + 1.2f * rnd((int)(raceT * 5), 6), BD_SMALL); } }
    } else if (leg == L_CAR) {                                  /* little Nora: she leans, she shouts, she is not very good at it */
        float off = 26 * sn(raceT * .8f); ax = clf((spine(q->y + 40) + off - q->x) * .05f, -1, 1); ay = sn(raceT * .45f) > .80f ? -1 : 0; boost = gap > 90 ? .35f : gap > 50 ? .7f : gap < -50 ? 1.6f : gap < -20 ? 1.25f : 1.0f; if (gap < -20) ay = 0; q->m = clf(q->m, 26, 66);
        if (phase_ == PH_RUN) { if (absf(gap) > 118 && p->y < len) { sus += dt * .22f; if (sus >= 1) { sus = .35f; tries_++; toast(gap > 0 ? "Nora: Hey! You are not even trying!" : "Nora: Wait for me!", 3.2f); sfx(520, .16f, .3f, 1.5f, 1.4f); } } else sus = maxf(0, sus - dt * .3f); }
    } else {
        float look = 46, sp = spine(q->y + look), sd = sp > 128 ? -1 : sp < 112 ? 1 : sn(q->y * .004f) > 0 ? 1 : -1; int c = (int)((q->y + 20) / CH); if (!gapbar(c) && !gapbar(c + 1) && leg != L_RIVER && leg != L_BREATH && leg != L_FROST) sp += sd * 34; ax = clf((sp + 10 * sn(raceT * .9f + leg) - q->x) * .06f, -1, 1); if (warnk > .5f || gustk > .1f) ay = -1;
        boost *= gap > 150 ? .45f : gap > 85 ? .8f : gap < -150 ? 2.3f : gap < -50 ? 1.6f : 1.12f + .16f * sn(raceT * .6f); if (!fair && q->y > len - 900 && gap < 60 && boost < 1.9f) boost = 1.9f; q->m = clf(q->m, 40, 76);
        if (fair) { boost *= gap > 60 ? .92f : 1.06f; } else if (q->y > len - 60 && p->y < len) { ay = -1; stoppedK = 1; q->m = minf(q->m, 60); if (q->y > len - 52) boost = 0; }      /* he stops just before the end.  Always. */
        if (gap > 190 && ay >= 0) boost = .2f;
    }
    if (q->y < len + 4) { if (boost <= 0) { q->vy = 0; q->wob = maxf(q->wob, .2f + .2f * sn(raceT * 5)); } else drop_step(q, ax, ay, dt, 0, boost); eat(q, 0); }
    { float dx = q->x - p->x, dy = q->y - p->y, r = RAD(p->m) + RAD(q->m) - 1, d2 = dx * dx + dy * dy; if (d2 < r * r && q->y < len && p->y < len) { float l = sqrtf(d2) + .01f, o = (r - l) * .5f; dx /= l; dy /= l;
        if (leg == L_DAWN && kitfull < 1) { float g = minf(34 * dt, p->m - 8); if (g > 0) { p->m -= g; q->m = minf(100, q->m + g * .62f); q->wob = p->wob = 1; if (((int)(raceT * 9)) != ((int)((raceT - dt) * 9))) drop_note((int)(q->m * .09f), .1f); } }
        else if (p->hit <= 0) { p->hit = q->hit = 1; sfx(240, .2f, .25f, 1.5f, 2.2f); sfx(360, .1f, .2f, 1.5f, 2); }
        p->x -= dx * o; q->x += dx * o; p->y -= dy * o * .6f; q->y += dy * o * .6f; if (leg != L_DAWN) { p->vx -= dx * 40; q->vx += dx * 40; } } }
    if (mur_n < 3 && gustk < .1f && warnk <= 0 && phase_ == PH_RUN && mem_open < 0) { static const float AT[3] = { .22f, .52f, .86f }; if (mur_n < 2 || leg >= L_CAR ? p->y > len * AT[mur_n] : stoppedK) { if (!(leg == L_DAWN && kitfull >= 1)) toast(MUR[leg][mur_n], 3); mur_n++; } }
    /* camera: only ever down */
    { float t = p->y - 96; if (leg == L_DAWN && kitfull >= 1 && q->y < len) t = maxf(t, q->y - 150); if (t > len - 176) t = len - 176; if (t > camy) camy += (t - camy) * minf(1, dt * 6); } if (leg == L_DAWN && kitfull >= 1 && p->y < camy + 30) { p->x += (q->x - p->x) * minf(1, dt); p->y = camy + 30; }      /* his fresh wet track takes you along */
    gen_to(camy + 250); cull();
    if (fair && phase_ == PH_RUN && q->y >= len && p->y < len) kitwon = 1;
    if (phase_ == PH_RUN && p->y >= len) { phase_ = PH_DONE; doneT = 0; hiss(.16f, .4f, .4f, .2f); for (i = 0; i < 5; i++) drop_note(i * 2, .12f); }
    if (phase_ == PH_DONE) doneT += dt;
}

/* ---- the guide: what to do now, and where ---- */
typedef struct { const char *s; float tx, ty; int act, warn; } Now_;                    /* act: 0 steer, 1 run, -1 hold, 2 press A */
static void now_(Now_ *n)
{
    const Drop *p = &D[me], *q = &D[1 - me]; int i, len = fin; float R = RAD(p->m), best = 1e9f; n->act = 0; n->warn = 0; n->ty = p->y + 62; n->tx = spine(n->ty); n->s = "Eat the small drops";
    if (phase_ == PH_READY) { n->s = "Press A to let go"; n->act = 2; return; }
    if (phase_ != PH_RUN) { n->s = ""; return; }
    if (leg == L_BREATH) n->s = "Stay on the road"; if (leg == L_TUNNEL) n->s = "Follow the dots"; if (leg == L_RIVER) { float cx; n->s = river_at(p->x, p->y, &cx) > 0 ? "Good! Stay in the river" : "Steer into the river"; }
    if (leg == L_FROST) { n->s = "Go to the next hand"; for (i = nhd - 1; i >= 0; i--) if (hd[i].y > p->y - 6) { n->tx = p->y > hd[i].y - 130 ? hd[i].x : n->tx; } if (frozen > 0) { n->s = "Frozen! Nora helps you"; n->warn = 1; } else if (cold < .4f) { n->s = "Cold! Go to a warm hand"; n->warn = 1; } }
    if (leg == L_SPONGE) { n->s = p->y - blade < 120 ? "Faster! Hold DOWN" : "Run! Eat drops, too!"; if (p->y - blade < 120) { n->act = p->m > 8; n->warn = 1; } }
    if (p->m < 16 && leg != L_FROST && leg != L_DAWN) { for (i = 0; i < nbd; i++) if (bd[i].on && bd[i].k == BD_SMALL && bd[i].r > 1.6f && bd[i].y > p->y + 6 && bd[i].y < p->y + 90) { float d = absf(bd[i].x - p->x) * 1.4f + bd[i].y - p->y; if (d < best) { best = d; n->tx = bd[i].x; n->ty = bd[i].y; } } n->s = p->m < 4 ? "Too small! Wait for rain" : "You are small. Eat drops!"; n->warn = 1; }
    { static int big; if (p->m > 64) big = 1; if (p->m < 30) big = 0; { float cx; if (leg == L_RIVER && river_at(p->x, p->y, &cx) <= 0) big = 0; } if (big && n->warn == 0 && leg != L_CAR && leg != L_DAWN && frozen <= 0) { n->act = 1; n->s = leg == L_RIVER ? "Full! Hold DOWN" : "You are big! Hold DOWN"; } }
    for (i = 0; i < nbd; i++) if (bd[i].on && bd[i].k == BD_MEM && bd[i].y > p->y && bd[i].y < p->y + 165 && (leg != L_SPONGE || p->y - blade > 130)) { n->s = "Touch the gold drop!"; n->tx = bd[i].x; n->ty = bd[i].y; n->warn = 2; n->act = absf(bd[i].x - p->x) - 14 > (bd[i].y - p->y) * .62f && leg != L_SPONGE ? -1 : 0; }
    for (i = 0; i < nsg; i++) if (sg[i].x0 < 0 && sg[i].y1 > p->y - 8 && sg[i].y1 < p->y + 90 && !(n->warn == 2 && n->ty < sg[i].y1 - 24)) { n->tx = sg[i].x1 + 27; n->ty = sg[i].y1; n->s = "Go through the hole"; n->act = 0; n->warn = 0; }
    if (onseg >= 0 && onseg < nsg) { const Seg_ *s = &sg[onseg]; int k = s->y1 > s->y0; n->tx = clf(k ? s->x1 + (s->x1 > s->x0 ? 14 : -14) : s->x0 + (s->x0 > s->x1 ? 14 : -14), 12, 228); n->ty = k ? s->y1 : s->y0; if (n->warn == 2) n->warn = 0; }
    if (warnk > 0 && gustk < .1f) { n->s = "A train comes! Hold UP"; n->act = -1; n->warn = 1; if (leg == L_RIVER) n->s = "Strong wind! Hold UP"; } else if (gustk > .1f) { n->s = "Hold UP! Hold UP!"; n->act = -1; n->warn = 1; }
    if (leg == L_CAR) { if (q->y >= len) { n->s = "She won! Go down, too"; } else if (p->y > len - 90) { n->s = "Stop! Hold UP. She first"; n->act = -1; n->warn = 1; } else if (q->y - p->y > 58) { n->s = "Too far! Hold DOWN"; n->act = 1; n->warn = 1; } else if (q->y - p->y < -30) { n->s = "Too fast! Hold UP"; n->act = -1; n->warn = 1; } else if (n->warn != 2) n->s = "Good. Stay close to her"; }
    if (leg == L_DAWN) { if (kitfull >= 1) { n->s = q->y < len ? "Look! Go, Kit, go!" : "He won! Go down, too"; if (q->y < len) n->act = q->y < p->y + 20 ? -1 : 0; } else { static int give; if (p->m > 62) give = 1; if (p->m < 20) give = 0; if (give) { n->s = "Hold UP. Give Kit water"; n->act = -1; } else { n->s = "Eat small drops"; for (i = 0; i < nbd; i++) if (bd[i].on && bd[i].k == BD_SMALL && bd[i].r > 1.6f && bd[i].y > p->y - R && bd[i].y < p->y + 100) { float d = absf(bd[i].x - p->x) * 1.3f + absf(bd[i].y - p->y); if (d < best) { best = d; n->tx = bd[i].x; n->ty = bd[i].y; } } } } }
    if (p->y > len - 130 && leg != L_CAR && leg != L_DAWN && n->act >= 0) { n->s = "The end! Go down!"; n->act = p->m > 20; n->warn = 0; }
}
