/* LAST LIGHT - a game for the FunKey S (SDL 1.2, 240x240).  The sea only exists where your light is. */
#include <SDL/SDL.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include "gfx.h"
#include "audio.h"
#include "sea.h"
#include "things.h"
#define APP "lastlight"
enum { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_A, B_B, B_X, B_Y, B_L, B_R, B_START, B_FN, B_MENU, NBTN };
static int btn[NBTN], pressed[NBTN], running = 1;
static int key_to_btn(SDLKey k)
{
    switch (k) {
    case SDLK_u: case SDLK_UP: return B_UP; case SDLK_d: case SDLK_DOWN: return B_DOWN; case SDLK_l: case SDLK_LEFT: return B_LEFT; case SDLK_r: case SDLK_RIGHT: return B_RIGHT;
    case SDLK_a: return B_A; case SDLK_b: case SDLK_SPACE: return B_B; case SDLK_x: return B_X; case SDLK_y: return B_Y; case SDLK_m: return B_L; case SDLK_n: return B_R;
    case SDLK_s: case SDLK_RETURN: return B_START; case SDLK_k: return B_FN; case SDLK_q: case SDLK_ESCAPE: return B_MENU; default: return -1; }
}
static const float PI = 3.14159265f;
#define DEG .01745329f
#define WARM C(0xf2d9a0)
#define PALE C(0xe9e4d6)
#define DIM C(0x8a8574)
#define RED_ C(0xe2503a)

/* ---- the seven nights ---- */
enum { F_PIL = 1, F_FALSE = 2, F_PALE = 4, F_UNEXP = 8 };
typedef struct { int night; float t, brg; const char *name; int v1, v2, type, said, crew, top, low, rtop, rlow, flags; V3 paint; const char *col; float rate; } Ship;
static const Ship SH[] = {   /*                      said crew  log lamps  real lamps */
    { 1, 1, 8, "MARIT", V_MARIT1, V_MARIT2, 0, 3, 3, 0, 2, 0, 2, 0, { .50f, .10f, .08f }, "red", 1 },
    { 1, 34, 278, "PROVIDENCE", V_PROV1, V_PROV2, 1, 2, 2, 1, 2, 1, 2, 0, { .75f, .72f, .62f }, "white", 1 },
    { 2, 1, 48, "ANNA KOBUS", V_ANNA1, V_ANNA2, 0, 4, 4, 2, 2, 2, 2, F_PIL, { .10f, .22f, .42f }, "blue", 1 },
    { 2, 40, 222, "SILVER GULL", V_GULL1, V_GULL2, 1, 1, 1, 0, 1, 0, 1, 0, { .55f, .58f, .60f }, "grey", 1 },
    { 3, 1, 312, "BRANDARIS", V_BRAN1, V_BRAN2, 0, 5, 5, 1, 0, 1, 0, F_PIL, { .08f, .32f, .20f }, "green", 1 },
    { 3, 30, 8, "MARIT", V_MARIT1, V_MARIT2, 0, 3, 3, 0, 2, 0, 2, F_FALSE | F_UNEXP, { .50f, .10f, .08f }, "red", .87f },
    { 3, 58, 188, "TERN", V_TERN1, V_TERN2, 1, 2, 2, 2, 0, 2, 0, 0, { .75f, .72f, .62f }, "white", 1 },
    { 4, 1, 268, "DOLFIJN", V_DOLF1, V_DOLF2, 0, 4, 4, 2, 1, 2, 1, F_PIL, { .10f, .22f, .42f }, "blue", 1 },
    { 4, 38, 5, "SAINT ELMO", V_ELMO1, V_ELMO2, 1, 2, 2, 0, 1, 1, 0, F_FALSE, { .55f, .58f, .60f }, "grey", 1 },
    { 5, 1, 42, "WILHELMINA", V_WILH1, V_WILH2, 0, 3, 3, 0, 0, 0, 0, F_PIL, { .50f, .10f, .08f }, "red", 1 },
    { 5, 36, 226, "NIGHTINGALE", V_NIGH1, V_NIGH2, 0, 6, 0, 2, 0, 2, 0, F_FALSE, { .75f, .72f, .62f }, "white", 1 },
    { 6, 1, 318, "ORPHEUS", V_ORPH1, V_ORPH2, 0, 6, 6, 2, 0, 2, 0, F_PIL, { .08f, .32f, .20f }, "green", 1 },
    { 6, 32, 2, "CASTOR", V_CAST1, V_CAST2, 1, 2, 2, 0, 2, 0, 2, F_PIL, { .10f, .22f, .42f }, "blue", 1 },
    { 6, 50, 88, "POLLUX", V_POLL1, V_POLL2, 1, 2, 3, 0, 2, 0, 2, F_FALSE | F_PALE, { .10f, .22f, .42f }, "blue", 1 },
    { 7, 12, 0, "- - -", V_KEEP1, V_KEEP2, 2, 1, 1, 2, 2, 2, 2, F_UNEXP, { .30f, .22f, .14f }, "wood", .93f },
};
#define NSH ((int)(sizeof SH / sizeof *SH))
enum { O_NONE, O_SAVED, O_FALSE, O_REFUSED, O_REFFALSE, O_LOST };
enum { ST_WAIT, ST_SAIL, ST_GATE, ST_DOCK, ST_WRECK, ST_AWAY, ST_GONE };
typedef struct { int st, taken, called, warned; float x, z, h, v, t, lit, dark; } Sail;
typedef struct { int on, tgt, still; float x, z, up, walk, lit, dark, push; } Pil;
enum { M_TITLE, M_INTRO, M_NIGHT, M_GATE, M_MORN, M_OUT, M_PAUSE, M_LOG, M_END, M_HELP };
static struct { int night, flames, res[24], best; float oil; } G;
static Sail sh[NSH]; static Pil pil[4];
static int mode, pmode, menu_i, look, vol = 2, has_save, seen_end, tip, page, endk, confirm, blinds;
static float T, nt, mt, lyaw, yaw, focus, turnv, horn, hornT, shut, back, stairs, stairsA, broken, zoom, gateopen, flash, nflash, fade, banA, subT, tipA, shake, gatet, fogd, storm, bflick; static char ban[64], ban2[64]; static int subv = -1; static const char *subn; static int pend = -1, gship = -1, tense;
static int fails;                    /* nights lost in a row: the sea gets a little kinder */
static float frand(void) { static u32 r = 4242; r = r * 1664525u + 1013904223u; return (r >> 8) * (1.f / 16777216.f); }
static int nfalse(void) { int i, n = 0; for (i = 0; i < NSH; i++) n += G.res[i] == O_FALSE; return n; }
static int nsaved(void) { int i, n = 0; for (i = 0; i < NSH; i++) n += G.res[i] == O_SAVED; return n; }
static void banner(const char *a, const char *b) { snprintf(ban, sizeof ban, "%s", a); snprintf(ban2, sizeof ban2, "%s", b ? b : ""); banA = 4; }
static void speak(int v, const char *who, float rate) { subv = v; subn = who; subT = VO[v].len / (11025.f * rate) + 1.1f; vox(v, rate); }

/* ---- saving: the night you are on, and what became of every ship ---- */
static char sdir[400], spath[460];
static void save_state(void)
{
    char tmp[480]; FILE *f; int i; mkdir(sdir, 0755); snprintf(tmp, sizeof tmp, "%s.new", spath); f = fopen(tmp, "w"); if (!f) return;
    fprintf(f, "v1 %d %d %d %d %d", G.night, look, vol, seen_end, NSH); for (i = 0; i < NSH; i++) fprintf(f, " %d", G.res[i]); fprintf(f, "\n"); fclose(f); remove(spath); rename(tmp, spath);
}
static void load_state(void)
{
    FILE *f = fopen(spath, "r"); int i, n = 0; if (!f) return;
    if (fscanf(f, "v1 %d %d %d %d %d", &G.night, &look, &vol, &seen_end, &n) == 5 && n == NSH) { for (i = 0; i < NSH; i++) if (fscanf(f, "%d", &G.res[i]) != 1) G.res[i] = 0; has_save = G.night >= 1 && G.night <= 7; if (G.night < 1 || G.night > 7) G.night = 1; look = look < 0 || look > 2 ? 0 : look; vol = vol < 0 || vol > 3 ? 2 : vol; }
    fclose(f);
}
static void start_night(int n)
{
    int i; G.night = n; G.flames = 3; G.oil = 100 - 8 * nfalse(); for (i = 0; i < NSH; i++) if (SH[i].night == n) G.res[i] = O_NONE;
    memset(sh, 0, sizeof sh); memset(pil, 0, sizeof pil); nt = mt = 0; lyaw = yaw = n == 1 ? 40 * DEG : 90 * DEG; focus = .45f; turnv = horn = hornT = back = stairs = stairsA = broken = zoom = gateopen = 0; gship = -1; shut = 0; subT = 0; subv = -1; pend = -1; banA = 0; tip = 0; tipA = 0; fogd = n == 4 ? 95 : n == 6 ? 170 : n == 7 ? 260 : 230; storm = n == 6 ? 1 : n == 5 ? .35f : n == 2 ? .15f : 0; nflash = 6; tense = 0; blinds = 0; vox_stop();
    mode = M_INTRO; fade = 1; save_state(); has_save = 1;
}

/* ---- sailing ---- */
static float lit_at(float x, float z) { float a; if (shut > .5f || broken > 0 || back > .5f) return 0; a = lamp_at(x, z); return a; }
static void steer(Sail *s, float gx, float gz, float *hx, float *hz)
{
    float dx = gx - s->x, dz = gz - s->z, d = sqrtf(dx * dx + dz * dz) + .01f; int i; dx /= d; dz /= d;
    for (i = -1; i < NREEF; i++) { float cx = i < 0 ? 0 : REEF[i].x, cz = i < 0 ? 0 : REEF[i].z, r = i < 0 ? 62 : REEF[i].r + 7, vx = s->x - cx, vz = s->z - cz, l = sqrtf(vx * vx + vz * vz) + .01f, w, tx, tz, sg; if (l > r + 34 || (i < 0 && d < 40)) continue; vx /= l; vz /= l; if (dx * vx + dz * vz > .25f) continue; tx = -vz; tz = vx; sg = tx * dx + tz * dz < 0 ? -1 : 1; w = cl01(1.15f - (l - r) / 34); dx += (tx * sg * 1.2f + vx * .75f * w - dx) * w; dz += (tz * sg * 1.2f + vz * .75f * w - dz) * w; l = sqrtf(dx * dx + dz * dz) + .01f; dx /= l; dz /= l; }
    *hx = dx; *hz = dz;
}
static int near_reef(float x, float z, float *best) { int i, b = 0; *best = 1e9f; for (i = 0; i < NREEF; i++) { float dx = REEF[i].x - x, dz = REEF[i].z - z, d = sqrtf(dx * dx + dz * dz) - REEF[i].r; if (d < *best) { *best = d; b = i; } } return b; }
static void ship_step(int i, float dt)
{
    Sail *s = &sh[i]; const Ship *S_ = &SH[i]; float L, r, hx, hz, rd; int k; s->t += dt;
    if (s->st == ST_SAIL) {
        L = lit_at(s->x, s->z); if (S_->type == 2) L = maxf(L, .15f); s->lit += (cl01(L * 3) - s->lit) * minf(1, dt * 4); s->dark = L > .12f ? 0 : s->dark + dt; r = sqrtf(s->x * s->x + s->z * s->z);
        { float want = (L > .12f || s->taken ? 1.f : 0) * (S_->type == 2 ? 5.2f : 7.2f), a; s->v += (want - s->v) * minf(1, dt * .8f); steer(s, sn(GATE) * 78, cs(GATE) * 78, &hx, &hz); a = wrapa(atan2_(hx, hz) - s->h); if (s->v > .8f) s->h = wrapa(s->h + clf(a, -.8f * dt, .8f * dt)); s->x += (sn(s->h) * .5f + hx * .5f) * s->v * dt; s->z += (cs(s->h) * .5f + hz * .5f) * s->v * dt; }
        k = near_reef(s->x, s->z, &rd);
        if (L <= .12f && !s->taken && S_->type != 2) { float dx = REEF[k].x - s->x, dz = REEF[k].z - s->z, d = sqrtf(dx * dx + dz * dz) + .01f, c = (rd < 70 ? 1.75f : .8f) * (1 + storm * .35f) * sst(1, 5, s->dark); s->x += dx / d * c * dt; s->z += dz / d * c * dt; s->h = wrapa(s->h + sn(T * .4f + i) * .05f * dt); if (rd < 22 && fmod_(s->t, 1.6f) < dt) { sfx(880, .16f, .25f, 2, .3f); if (!s->warned) { s->warned = 1; banner(S_->name, "is close to the rocks"); } } }
        if (rd < 3 && !s->taken) { s->st = ST_WRECK; s->t = 0; G.res[i] = O_LOST; sfx(70, .8f, 1.6f, 1.37f, 3); sfx(210, .4f, 1.1f, 2.71f, 3); shake = .6f; vox_stop(); subT = 0; banner(S_->name, "is on the rocks"); }
        { float gx = sn(GATE) * 78 - s->x, gz = cs(GATE) * 78 - s->z; if (gx * gx + gz * gz < 90 && mode == M_NIGHT && subT <= 0 && back < .1f) { s->st = ST_GATE; gship = i; mode = M_GATE; gatet = 0; pend = S_->v2; vox_stop(); confirm = 0; } }
        (void)r;
    } else if (s->st == ST_WRECK) { if (s->t > 9) s->st = ST_GONE; }
    else if (s->st == ST_AWAY) { s->v = 5; s->x += sn(GATE) * s->v * dt; s->z += cs(GATE) * s->v * dt; s->h = GATE; if (s->t > 26) s->st = ST_GONE; }
    else if (s->st == ST_DOCK && s->t < 8) { float k_ = dt * .5f; int j, q = 0; for (j = 0; j < i; j++) q += SH[j].night == G.night && sh[j].st == ST_DOCK; s->x += (sn(GATE + (q - 1) * .2f) * 47 - s->x) * k_; s->z += (cs(GATE + (q - 1) * .2f) * 47 - s->z) * k_; s->h = wrapa(s->h + clf(wrapa(GATE + 1.4f - s->h), -.4f * dt, .4f * dt)); }
}
static void pilot_place(Pil *p, float r) { float tx = 0, tz = 0, l; if (p->tgt >= 0) { tx = sh[p->tgt].x; tz = sh[p->tgt].z; } l = sqrtf(tx * tx + tz * tz); if (l < 1) { float a = frand() * 6.28f; tx = sn(a); tz = cs(a); l = 1; } p->x = tx / l * (l + r); p->z = tz / l * (l + r); { float a = .12f * (frand() - .5f), c = cs(a), s = sn(a), x = p->x; p->x = x * c + p->z * s; p->z = p->z * c - x * s; } if (p->x * p->x + p->z * p->z > 380 * 380) { p->x *= .9f; p->z *= .9f; } p->up = 0; p->dark = p->lit = 0; }
static void pilot_step(Pil *p, float dt)
{
    float L, tx = 0, tz = 0, dx, dz, d; int i; if (!p->on) return; if (p->push > 0) { p->push -= dt; d = sqrtf(p->x * p->x + p->z * p->z); p->x += p->x / d * 26 * dt; p->z += p->z / d * 26 * dt; p->up += (0.25f - p->up) * minf(1, dt * 3); return; }
    if (!p->still && (p->tgt < 0 || sh[p->tgt].st != ST_SAIL || sh[p->tgt].taken)) { int o = p->tgt; p->tgt = -1; for (i = 0; i < NSH; i++) if (sh[i].st == ST_SAIL && !sh[i].taken && !(SH[i].flags & F_FALSE) && SH[i].type != 2) p->tgt = i; if (p->tgt != o && p->tgt >= 0) pilot_place(p, 120); }
    if (p->tgt >= 0) { tx = sh[p->tgt].x; tz = sh[p->tgt].z; }
    L = lit_at(p->x, p->z); p->lit += (cl01(L * 3) - p->lit) * minf(1, dt * 5); p->dark = L > .10f ? 0 : p->dark + dt; p->up += ((p->dark > 11 ? 0.f : 1.f) - p->up) * minf(1, dt * 1.2f);
    if (p->still) return;
    if (p->dark > 15) { pilot_place(p, p->tgt >= 0 ? 105 : 150); if (p->tgt < 0) { float r = 250, a = frand() * 6.28f; p->x = sn(a) * r; p->z = cs(a) * r; } }
    dx = tx - p->x; dz = tz - p->z; d = sqrtf(dx * dx + dz * dz) + .01f; if (L > .10f) { float v = (8.6f + G.night * .25f) * (1 - .1f * (fails > 3 ? 3 : fails)); p->x += dx / d * v * dt; p->z += dz / d * v * dt; p->walk += dt * 3.4f; }
    if (p->tgt >= 0 && d < 13) { Sail *s = &sh[p->tgt]; s->taken = 1; p->on = 0; sfx(1300, .5f, .8f, 1.03f, 6); sfx(410, .5f, 1.8f, 1.41f, 5); flash = .25f; broken = maxf(broken, .9f); vox_stop(); subT = 0; banner("the radio screams, once", "then the ship sails on"); }
    else if (p->tgt < 0 && d < 44) { G.flames--; broken = 7; p->tgt = -1; pilot_place(p, 200); { float a = frand() * 6.28f; p->x = sn(a) * 260; p->z = cs(a) * 260; } sfx(60, 1, 2, 1.5f, 5); shake = 1.2f; banner("It climbed up to the glass", "and put out the lamp"); }
}
static void call_ship(int i)
{
    Sail *s = &sh[i]; float a = SH[i].brg * DEG, r = SH[i].type == 2 ? 230 : 268; int k; s->st = ST_SAIL; s->x = sn(a) * r; s->z = cs(a) * r; s->h = wrapa(a + PI); s->t = 0; s->called = 1; speak(SH[i].v1, SH[i].name, SH[i].rate);
    if (SH[i].flags & F_PIL) for (k = 0; k < 3; k++) if (!pil[k].on) { pil[k].on = 1; pil[k].tgt = i; pil[k].still = 0; pilot_place(&pil[k], 112); pil[k].dark = 2; break; }
}
static int active(void) { int i, n = 0; for (i = 0; i < NSH; i++) if (SH[i].night == G.night) n += sh[i].st == ST_SAIL || sh[i].st == ST_GATE; return n; }
static int looked;
static const char *tips(void)
{
    if (G.night == 1) { if (tip == 0) return "LEFT / RIGHT turn the lamp"; if (tip == 1) return "Find the ship. Keep the light on it."; if (tip == 2) return "UP far and narrow   DOWN near and wide"; if (tip == 3) return "X  the log: who is expected tonight"; }
    if (G.night == 2) { if (tip == 0) return "It walks only while it is lit"; if (tip == 1) return "A  horn: drives it back"; if (tip == 2) return "Hold B  close the shutter"; }
    if (stairs > .30f && !looked) return "Steps on the stairs! Hold Y, look behind"; return 0;
}
static void night_step(float dt)
{
    int i, more = 0, L = 0; float want = 0, burn, mind = 1e9f; nt += dt; T += 0; mt += dt;
    hornT = maxf(0, hornT - dt); horn = maxf(0, horn - dt); broken = maxf(0, broken - dt);
    if (btn[B_LEFT]) want -= 1; if (btn[B_RIGHT]) want += 1; want *= 1; if (btn[B_L]) want = -2.6f; if (btn[B_R]) want = 2.6f; if (back > .5f) want = 0;
    turnv += (want * .52f - turnv) * minf(1, dt * (want ? 4.5f : 8)); lyaw = wrapa(lyaw + turnv * dt); if (btn[B_UP]) focus += dt * .75f; if (btn[B_DOWN]) focus -= dt * .75f; focus = cl01(focus);
    shut += ((btn[B_B] ? 1.f : 0.f) - shut) * minf(1, dt * 12); back += ((btn[B_Y] ? 1.f : 0.f) - back) * minf(1, dt * 7);
    if (pressed[B_A] && back < .5f) { if (hornT <= 0) { horn = 1.7f; hornT = 20; for (i = 0; i < 3; i++) if (pil[i].on && absf(wrapa(atan2_(pil[i].x, pil[i].z) - lyaw)) < .42f) pil[i].push = 2.3f; if (G.night == 2 && tip == 1) tip = 2; } else sfx(140, .15f, .15f, 1.2f, 1); }
    burn = (.30f + .22f * (1 - focus)) * (1 - shut); if (broken <= 0) G.oil = maxf(0, G.oil - burn * dt);
    if (G.night == 1) { if (tip == 0 && absf(turnv) > .2f && nt > 3) { if (nt > 6) tip = 1; } if (tip == 1 && sh[0].lit > .5f && sh[0].t > 6) { tip = 2; tipA = 0; } if (tip == 2) { tipA += dt; if (tipA > 9) { tip = 3; tipA = 0; } } if (tip == 3) { tipA += dt; if (tipA > 9) tip = 4; } }
    if (G.night == 2) { if (tip == 0 && nt > 34) tip = 1; if (tip == 1 && nt > 60) tip = 2; if (tip == 2) { tipA += dt; if (tipA > 8 || btn[B_B]) tip = 3; } } if (back > .6f && stairs < .05f) looked = 1;
    if (subT > 0) { subT -= dt; }
    for (i = 0; i < NSH; i++) if (SH[i].night == G.night) { if (sh[i].st == ST_WAIT) { more = 1; if (subT <= 0 && !L && (nt >= SH[i].t || (!active() && nt > 6 && G.night < 7))) { call_ship(i); L = 1; } } else ship_step(i, dt); if (sh[i].st == ST_SAIL) more = 1; if (sh[i].st == ST_AWAY && sh[i].t < 7) more = 1; if ((sh[i].st == ST_WRECK || sh[i].st == ST_DOCK) && sh[i].t < 6) more = 1; }
    for (i = 0; i < 4; i++) { pilot_step(&pil[i], dt); if (pil[i].on && !pil[i].still) { float d; if (pil[i].tgt >= 0) { float dx = pil[i].x - sh[pil[i].tgt].x, dz = pil[i].z - sh[pil[i].tgt].z; d = sqrtf(dx * dx + dz * dz); } else d = sqrtf(pil[i].x * pil[i].x + pil[i].z * pil[i].z) - 44; mind = minf(mind, d * (pil[i].lit > .3f ? .8f : 1.1f)); } }
    if (G.night == 1 && sh[1].st == ST_SAIL && !pil[3].on && sh[1].t > 26 && !blinds) { pil[3].on = 1; pil[3].still = 1; pil[3].tgt = -1; pil[3].x = sn(4.35f) * 175; pil[3].z = cs(4.35f) * 175; pil[3].up = 1; blinds = 1; } if (pil[3].on && pil[3].still && pil[3].dark > 11) pil[3].on = 0;
    if (G.night == 7 && !pil[0].on) for (i = 0; i < 4; i++) { static const float B7[4] = { 20, 320, 262, 70 }; pil[i].on = 1; pil[i].still = 1; pil[i].x = sn(B7[i] * DEG) * (130 + i * 14); pil[i].z = cs(B7[i] * DEG) * (130 + i * 14); pil[i].up = 1; } if (G.night == 7) for (i = 0; i < 4; i++) pil[i].dark = minf(pil[i].dark, 5);
    A.dread = mind < 1e8f ? cl01(1.15f - mind / 95) : G.night == 7 ? .25f : 0;
    /* the stairs */
    if (G.night >= 5 || (G.night >= 4 && nfalse() > 0)) { float r = (1 - .2f * (fails > 3 ? 3 : fails)) * (.010f + .007f * nfalse() + (G.night >= 5 ? .008f : 0)) * (G.night == 7 ? .4f : 1); if (back > .6f) { stairs -= dt * .45f; if (stairs < 0) stairs = 0; } else if (nt > 12) stairs += dt * r; stairsA = stairs > .30f && back < .4f ? .35f + stairs * .8f : 0; if (stairs >= 1) { stairs = 0; G.flames--; broken = 6; shake = 1; sfx(90, 1, 1.5f, 1.5f, 4); banner("Someone behind you", "blew out the lamp"); } }
    if (storm > .8f) { nflash -= dt; if (nflash <= 0) { flash = 1.1f; A.thunder = 1; nflash = 7 + frand() * 9; } }
    if (G.flames <= 0 && mode == M_NIGHT) { mode = M_OUT; fails++; mt = 0; vox_stop(); subT = 0; return; }
    if (!more && mode == M_NIGHT && !active()) { mode = M_MORN; fails = 0; mt = 0; fade = 1; page = 0; vox_stop(); if (G.night < 7) { G.night++; save_state(); G.night--; } }
}

/* ---- pictures ---- */
static void light_set(void)
{
    float fl = 1; if (G.oil <= 0) fl = .45f + .2f * sn(T * 9) * sn(T * 5.3f); if (nfalse() && fmod_(T, 13.f) < .5f) fl *= .55f + .45f * sn(T * 40); if (broken > 0) fl = broken < 1.2f ? (sn(T * 50) > .2f ? .7f : 0) : 0;
    S.yaw = lyaw; S.hw = .235f - .165f * focus; S.range = (G.night == 4 ? .8f : 1) * (150 + 175 * focus); S.on = fl * (1 - shut) * (1 - back); S.fog = fogd * (1 + (G.night == 4 ? focus * .4f : 0)); S.storm = storm; S.flash = flash * flash; S.t = T; S.dawn = 0; S.amb = 1; S.moon = G.night == 4 || G.night == 6 ? 0 : G.night == 5 ? .35f : 1; R.mode = 0; bflick = fl;
}
static void draw_ship(int i)
{
    const Ship *q = &SH[i]; Sail *s = &sh[i]; Boat b; if (s->st == ST_WAIT || s->st == ST_GONE) return; memset(&b, 0, sizeof b); b.x = s->x; b.z = s->z; b.h = s->h; b.type = q->type; b.L = q->type == 0 ? 27 : q->type == 1 ? 21 : 8; b.B = q->type == 0 ? 3.9f : q->type == 1 ? 2.8f : 1.5f; b.crew = q->crew; b.top = q->rtop; b.low = q->rlow; b.paint = q->paint; b.t = T + i * 3; b.bob = sn(T * 1.1f + i) * (.35f + storm * .8f); b.roll = sn(T * .8f + i * 2) * (.05f + storm * .07f);
    b.falsy = (q->flags & F_FALSE) || s->taken || q->type == 2; b.pale = (q->flags & F_PALE) || s->taken; if (s->taken) b.crew++; if (s->st == ST_WRECK) { b.sink = sst(0, 8, s->t) * .95f; b.nolight = s->t > 1.5f && sn(s->t * 17) > -.3f; if (s->t > 4) b.nolight = 1; } if (q->type == 2 && s->st != ST_GATE) b.falsy = 1; boat(&b, mode == M_GATE);
}
static void draw_world(void)
{
    int i, j, n = 0; struct { float d; int k; } o[NSH + NREEF + 6], t;
#define ADD(X, Z, KK) do { o[n].d = (X) * (X) + (Z) * (Z); o[n].k = KK; n++; } while (0)
    sky_sea(); for (i = 0; i < NREEF; i++) ADD(REEF[i].x, REEF[i].z, 100 + i); for (i = 0; i < NSH; i++) if (SH[i].night == G.night && sh[i].st != ST_WAIT && sh[i].st != ST_GONE) ADD(sh[i].x, sh[i].z, i); for (i = 0; i < 4; i++) if (pil[i].on) ADD(pil[i].x, pil[i].z, 200 + i); ADD(sn(GATE) * 66, cs(GATE) * 66, 300);
    for (i = 1; i < n; i++) for (j = i; j > 0 && o[j].d > o[j - 1].d; j--) { t = o[j]; o[j] = o[j - 1]; o[j - 1] = t; }
    for (i = 0; i < n; i++) { int k = o[i].k; if (k == 300) harbour(gateopen); else if (k >= 200) { Pil *p = &pil[k - 200]; pilot(p->x, p->z, p->up, p->still ? 0 : p->walk, p->still ? .5f : sn(p->walk * .5f) * .4f); } else if (k >= 100) reef(k - 100); else draw_ship(k); }
    if (S.flash > .08f && G.night == 6) for (i = 0; i < 7; i++) pilot(sn(i * .9f + .4f) * (210 + i * 9), cs(i * .9f + .4f) * (210 + i * 9), 1, 0, .4f);   /* only the lightning shows them */
    beam_air(); if (storm > .05f) rain(storm); lantern(1);
}
/* a room: floor and walls in boards, one warm lamp */
static void room(float yawr, float hy, float ch, V3 floor_, V3 wall, float half_, float deep, float tall)
{
    int i, j; memset(hd, 0, sizeof hd); for (i = 0; i < W * H; i++) zb[i] = 1e9f; cam_set(yawr, 190, hy, ch); grit = 1.7f;
    for (i = 0; i < 8; i++) for (j = 0; j < 6; j++) { float x0 = -half_ + 2 * half_ * i / 8, x1 = x0 + half_ / 4, z0 = .5f + (deep - .5f) * j / 6, z1 = z0 + (deep - .5f) / 6; quad(p3(x0, 0, z1), p3(x0, 0, z0), p3(x1, 0, z0), p3(x1, 0, z1), vk(floor_, .85f + .3f * rnd(i, 3))); quad(p3(x0, tall, z0), p3(x0, tall, z1), p3(x1, tall, z1), p3(x1, tall, z0), vk(wall, .5f)); }
    for (i = 0; i < 9; i++) for (j = 0; j < 5; j++) { float x0 = -half_ + 2 * half_ * i / 9, x1 = x0 + 2 * half_ / 9, y0 = tall * j / 5, y1 = y0 + tall / 5; quad(p3(x0, y0, deep), p3(x1, y0, deep), p3(x1, y1, deep), p3(x0, y1, deep), vk(wall, .96f + .08f * rnd(i, 7))); }
    for (i = 0; i < 6; i++) for (j = 0; j < 4; j++) { float z0 = .5f + (deep - .5f) * i / 6, z1 = z0 + (deep - .5f) / 6, y0 = tall * j / 4, y1 = y0 + tall / 4; quad(p3(-half_, y0, z0), p3(-half_, y0, z1), p3(-half_, y1, z1), p3(-half_, y1, z0), wall); quad(p3(half_, y0, z1), p3(half_, y0, z0), p3(half_, y1, z0), p3(half_, y1, z1), wall); }
    grit = 1;
}
static void bx(float x0, float x1, float y0, float y1, float z0, float z1, V3 c) { quad(p3(x0, y0, z0), p3(x1, y0, z0), p3(x1, y1, z0), p3(x0, y1, z0), c); quad(p3(x0, y1, z0), p3(x1, y1, z0), p3(x1, y1, z1), p3(x0, y1, z1), c); if (x0 > 0) quad(p3(x0, y0, z1), p3(x0, y0, z0), p3(x0, y1, z0), p3(x0, y1, z1), c); if (x1 < 0) quad(p3(x1, y0, z0), p3(x1, y0, z1), p3(x1, y1, z1), p3(x1, y1, z0), c); }
static void draw_behind(void)
{
    int i, x, y; float p = stairs, up = sst(.30f, 1, p); S.t = T; S.amb = 1; S.flash = flash; S.storm = 0; R.mode = 1; R.x = .3f; R.y = 2.9f; R.z = 1.0f; R.rad = 2.6f; { float k = .8f + .1f * sn(T * 11) * sn(T * 7); if (broken > 0) k = .1f; R.r = 1.5f * k; R.g = 1.05f * k; R.b = .55f * k; }
    room(0, 62, 1.75f, v3(.34f, .24f, .16f), v3(.20f, .24f, .25f), 2.3f, 4.6f, 3.1f);
    /* the hatch */
    for (y = 60; y < H; y++) { float z = K.ch * K.f / (y + .5f - K.hy); for (x = 0; x < W; x++) { float wx = (x + .5f - 119.5f) * z / K.f, dz = z - 2.55f, d = sqrtf(wx * wx + dz * dz) / .92f; V3 *q = hd + y * W + x; if (d < 1) { float s = sst(1, .75f, d), an = atan2_(dz, wx), st = fmod_(an * 2.6f + 20, 1.f), dep = cl01(.5f + dz * .5f); *q = v3(.05f * (1 - s) + .035f * dep * (st < .5f ? 1 : .35f), .04f * (1 - s) + .026f * dep * (st < .5f ? 1 : .35f), .03f * (1 - s) + .02f * dep * (st < .5f ? 1 : .35f)); zb[y * W + x] = 3.4f; } else if (d < 1.1f) { float k = .5f + .5f * sn((d - 1) * 31); q->r = q->r * .5f + .22f * k * R.r * .5f; q->g = q->g * .5f + .17f * k * R.g * .5f; q->b = q->b * .5f + .10f * k * R.b * .5f; } } }
    for (i = 0; i < 9; i++) { float a = i * .5f + .35f; if (i < 9) { P3 b = p3(cs(a + .0f) * 1.02f, 0, 2.55f + sn(a) * 1.02f), t = b; if (sn(a) < -.3f) continue; t.y = .95f; limb(b, .028f, t, .022f, v3(.5f, .4f, .25f), 0); } }
    if (up > .02f) { float yb = -1.75f + up * 1.55f, sw = sn(T * .7f) * .03f; V3 c = v3(.10f, .11f, .12f); int nf = nfalse() ? 1 : 0; for (y = 0; y < H * W; y++) if (zb[y] == 3.4f) zb[y] = 5; limb(p3(sw, yb - 1.7f, 2.6f), .24f, p3(sw, yb + 1.0f, 2.55f), .30f, c, 0); limb(p3(sw - .3f, yb + 1.05f, 2.5f), .09f, p3(sw - .55f, maxf(.02f, yb + .5f), 2.1f), .06f, nf ? v3(.8f, .8f, .8f) : c, 0); limb(p3(sw, yb + 1.42f, 2.5f), .15f, p3(sw, yb + 1.58f, 2.5f), .165f, v3(.82f, .85f, .84f), .05f);
        for (y = 0; y < H; y++) if (y > K.hy) { float zc = 1.63f; (void)zc; } }
    lampdot(p3(.3f, 2.75f, 1.6f), v3(1.3f, .9f, .5f), 0, 0); film(.0011f, 0); R.mode = 0;
}
static void draw_gate(void) { draw_world(); }
static void draw_kitchen(float dawn)
{
    int i, n = 0, nf = 0, who[NSH]; S.t = T; S.amb = .5f + dawn; S.flash = 0; S.storm = 0; S.dawn = 0; S.moon = 0; R.mode = 1; R.x = 0; R.y = 2.0f; R.z = 2.7f; R.rad = 1.5f; { float k = 1.25f + .06f * sn(T * 9) * sn(T * 6.1f); R.r = 1.45f * k; R.g = .98f * k; R.b = .48f * k; }
    for (i = 0; i < NSH; i++) if (SH[i].night <= G.night && (G.res[i] == O_SAVED || G.res[i] == O_FALSE)) who[n++] = i;
    room(0, 100, 1.5f, v3(.30f, .20f, .13f), v3(.36f, .33f, .26f), 2.7f, 5.2f, 2.7f);
    { int x, y; float sx0 = 0, sy0 = 0, sz0, sx1 = 1, sy1 = 1, sz1; proj(p3(-.75f, 2.15f, 5.15f), &sx0, &sy0, &sz0); proj(p3(.75f, 1.15f, 5.15f), &sx1, &sy1, &sz1); for (y = (int)sy0 - 2; y < sy1 + 2; y++) for (x = (int)sx0 - 2; x < sx1 + 2; x++) { V3 *q = hd + y * W + x; float u = (x - sx0) / (sx1 - sx0), v = (y - sy0) / (sy1 - sy0), h = absf(v - .62f); int fr = u < 0 || u > 1 || v < 0 || v > 1 || absf(u - .5f) < .025f || absf(v - .5f) < .035f; if (fr) *q = v3(.09f, .07f, .05f); else { float g = efall(h * 7) * dawn; *q = v3(.05f + g * .75f, .07f + g * .52f, .13f + g * .42f); if (v > .62f) *q = vk(*q, .45f + .25f * sn(x * 1.7f + y * 3)); } zb[y * W + x] = 5.1f; }
        for (y = 130; y < H; y++) for (x = 60; x < 180; x++) { float z = K.ch * K.f / (y + .5f - K.hy), wx = (x - 119.5f) * z / K.f; if (z > 2 && z < 3.6f && zb[y * W + x] > 2) { float g = sst(.9f, .3f, absf(wx + (4 - z) * .12f)) * .10f * dawn; hd[y * W + x].r += g; hd[y * W + x].g += g * .8f; hd[y * W + x].b += g * .75f; } } }
    for (i = 0; i < n && i < 9; i++) { int f = G.res[who[i]] == O_FALSE, row = i < 5 ? 0 : 1; float x = row ? (i - 6.5f) * 1.15f : (i - 2) * .82f, z = row ? 4.6f : 3.75f, br = f ? 0 : sn(T * 1.6f + i * 2) * .012f, tl = f ? 0 : sn(T * .6f + i * 1.9f) * .07f, sit = row ? .55f : .30f; V3 coat = i % 3 == 0 ? v3(.62f, .42f, .10f) : i % 3 == 1 ? v3(.22f, .28f, .38f) : v3(.45f, .16f, .12f), sk = f ? v3(.78f, .82f, .82f) : v3(.68f, .45f, .33f); nf += f; if (f) coat = v3(.09f, .10f, .12f);
        limb(p3(x, sit, z), .30f, p3(x + tl * .5f, sit + .62f + br, z), .27f, coat, 0); limb(p3(x - .30f, sit + .62f, z), .10f, p3(x - .26f, .86f, z - .42f), .07f, coat, 0); limb(p3(x + .30f, sit + .62f, z), .10f, p3(x + .26f, .86f, z - .42f), .07f, coat, 0); limb(p3(x + tl, sit + 1.0f + br, z - .05f), .145f, p3(x + tl, sit + 1.12f + br, z - .05f), .155f, sk, f ? .03f : 0); if (!f) { float ex, ey, ez; int e_; for (e_ = -1; e_ <= 1; e_ += 2) if (fmod_(T + i * 1.3f, 4) > .15f && proj(p3(x + tl + e_ * .055f, sit + 1.09f + br, z - .21f), &ex, &ey, &ez)) { int jx, jy; for (jy = 0; jy < 2; jy++) for (jx = 0; jx < 1 + (ez < 3.7f); jx++) { int X = (int)ex + jx, Y = (int)ey + jy; if ((unsigned)X < W && (unsigned)Y < H && zb[Y * W + X] > ez - .3f) hd[Y * W + X] = v3(.03f, .02f, .02f); } } } if (!f) limb(p3(x + tl, sit + 1.22f + br, z - .03f), .16f, p3(x + tl, sit + 1.27f + br, z), .13f, i & 1 ? v3(.12f, .10f, .09f) : vk(coat, .7f), 0); }
    grit = 1.8f; for (i = 0; i < 6; i++) { float x0 = -1.9f + i * .6333f; quad(p3(x0, .80f, 3.35f), p3(x0, .80f, 2.15f), p3(x0 + .6333f, .80f, 2.15f), p3(x0 + .6333f, .80f, 3.35f), v3(.42f, .27f, .16f)); quad(p3(x0, .70f, 2.15f), p3(x0 + .6333f, .70f, 2.15f), p3(x0 + .6333f, .80f, 2.15f), p3(x0, .80f, 2.15f), v3(.30f, .19f, .11f)); } grit = 1; bx(-1.75f, -1.6f, 0, .7f, 2.25f, 2.4f, v3(.25f, .16f, .1f)); bx(1.6f, 1.75f, 0, .7f, 2.25f, 2.4f, v3(.25f, .16f, .1f));
    for (i = 0; i < n && i < 5; i++) { float x = (i - 2) * .72f; limb(p3(x, .815f, 3.0f), .10f, p3(x + .06f, .815f, 3.0f), .10f, v3(.75f, .74f, .7f), 0); limb(p3(x + .2f, .82f, 2.85f), .035f, p3(x + .2f, .92f, 2.85f), .04f, v3(.35f, .42f, .5f), 0); }
    limb(p3(0, .82f, 2.7f), .07f, p3(0, .92f, 2.7f), .05f, v3(.5f, .35f, .12f), 0); lampdot(p3(0, 1.05f, 2.7f), v3(1.3f, .85f, .4f), 1.3f, 0); 
    film(.0010f, 0); R.mode = 0; (void)nf;
}
/* the lighthouse from the water; the beam goes round */
static void draw_outside(float dawn, float beam, float gt)
{
    int x, y, s; float phi = gt * .62f, c = cs(phi), si = sn(phi), lx = 160, ly = 66; S.yaw = 0; S.on = 0; S.hw = .1f; S.range = 1; S.fog = 260; S.storm = .1f; S.flash = flash; S.t = T; S.moon = 1 - dawn; S.dawn = dawn; S.amb = 1.1f; R.mode = 0; cam_set(1.35f, 200, 176, 5); sky_sea();
    for (s = -1; s <= 1; s += 2) { float cc = c * s, ss = si * s, k = beam * (cc > 0 ? 1 + 1.6f * cc * cc * cc : .35f + .3f * (1 + cc)), len = 60 + 300 * absf(ss), dir = ss > 0 ? 1 : -1; if (beam <= 0) break;
        for (y = 0; y < 200; y++) { int xa = dir > 0 ? (int)lx : 0, xb = dir > 0 ? W : (int)lx; for (x = xa; x < xb; x++) { float dx = absf(x + .5f - lx), dy = y + .5f - ly - dx * .02f, w = 2 + dx * (.045f + .16f * maxf(0, cc)) / (.35f + absf(ss)), a = dy / w, q; if (a > 1 || a < -1 || dx > len) continue; q = (1 - a * a) * (1 - a * a) * k * .42f * efall(dx / (30 + 130 * absf(ss))) * (1 - dx / len) * (.55f + .8f * ntex[((int)(y * .8f + T * 6) & 255) * 256 + ((int)(dx * .7f + T * 9) & 255)] / 255.f); { V3 *p = hd + y * W + x; p->r += q * 1.1f; p->g += q * .9f; p->b += q * .56f; } } }
        if (cc > 0) { float f = cc * cc * cc * cc * cc * cc * cc * cc; f = f * f * f * beam; for (y = 0; y < 176; y++) for (x = 0; x < W; x++) { float dx = x - lx, dy = y - ly, q = f * .9f / (1 + (dx * dx + dy * dy) * .004f); V3 *p = hd + y * W + x; p->r += q * 1.1f; p->g += q * .9f; p->b += q * .6f; } } }
    /* rock and tower, painted straight onto the picture: unlit body, moon rim, lamp spill */
    for (y = 40; y < 186; y++) for (x = 84; x < W; x++) { float fy = y + .5f, fx = x + .5f, k = 0, n = ntex[(y * 3 & 255) * 256 + (x * 3 & 255)] / 255.f, u = 0; V3 al = { 0, 0, 0 }, *p = hd + y * W + x;
        float rk = 150 + 9 * absf(fx - 162) / 34 * absf(fx - 162) / 34 * 2.2f + (n - .5f) * 7 + 5 * sn(fx * .35f) + 3 * sn(fx * .83f), hw = 9.5f + (fy - 82) * .078f;
        if (fy > 82 && fy < 154 && absf(fx - lx) < hw) { int st = ((int)(fy - 82) / 14) & 1; k = 1; u = (fx - lx) / hw; al = st ? v3(.42f, .07f, .05f) : v3(.62f, .60f, .54f); if (absf(fx - lx) < 2 && ((int)fy % 28 > 9 && (int)fy % 28 < 15)) { al = v3(9, 5.4f, 2); u = 0; } }
        else if (fy > 77 && fy <= 82 && absf(fx - lx) < 13) { k = 1; u = (fx - lx) / 13; al = v3(.16f, .16f, .17f); } else if (fy > 57 && fy <= 77 && absf(fx - lx) < 7.5f) { int bar = absf(absf(fx - lx) - 6.8f) < .9f || absf(fx - lx) < .7f; k = 1; al = v3(0, 0, 0); if (!bar) { float q = beam * (1.1f + .9f * maxf(0, absf(c))); *p = v3(q * 1.5f, q * 1.15f, q * .7f); } else *p = v3(.02f, .02f, .02f); continue; } else if (fy > 47 && fy <= 57 && absf(fx - lx) < (fy - 46) * .9f) { k = 1; u = (fx - lx) / 10; al = v3(.3f, .06f, .05f); }
        if (fy > rk && fy < 184) { k = 1; u = clf((n - .5f) * 2.2f + sn(fx * .35f) * .6f, -1, 1); al = v3(.20f, .19f, .19f); if (fy > 172) al = vk(al, .5f); }
        if (k) { float nz = sqrtf(maxf(0, 1 - u * u)), moon = maxf(0, -u * .75f + nz * .3f) * (1 - dawn) * .17f, dn = maxf(0, -u * .6f + nz * .5f) * dawn, a = .03f + dawn * .16f, g = .8f + .4f * n; p->r = al.r * g * (moon * .8f + dn * 1.3f + a * .8f); p->g = al.g * g * (moon + dn * .85f + a); p->b = al.b * g * (moon * 1.3f + dn * .6f + a * 1.4f); } }
    for (y = 184; y < H; y++) for (x = 0; x < W; x++) { int m = 184 - (int)((y - 184) * 1.9f), xx = x + (int)(sn(y * 1.2f + T * 4) * (1 + (y - 184) * .07f)); if (m > 46 && (unsigned)xx < W && xx > 86) { V3 q = hd[m * W + xx], *p = hd + y * W + x; float k = .30f * (1 - (y - 184) / 90.f); p->r += q.r * k; p->g += q.g * k; p->b += q.b * k; } }
}

/* ---- words ---- */
static void wrapc(int f, int y, int lh, int wmax, const char *s, u32 c, float a)
{
    char ln[80], wd[48]; int n = 0; ln[0] = 0; while (*s) { int k = 0; while (*s == ' ') s++; while (*s && *s != ' ' && k < 46) wd[k++] = *s++; wd[k] = 0; { char t[140]; snprintf(t, sizeof t, "%s%s%s", ln, n ? " " : "", wd); if (tw(f, t, 0) > wmax && n) { textc(f, y, ln, c, a, 0); y += lh; snprintf(ln, sizeof ln, "%s", wd); } else snprintf(ln, sizeof ln, "%.79s", t); n = 1; } } if (n) textc(f, y, ln, c, a, 0);
}
static int nlines(int f, int wmax, const char *s) { char ln[80] = "", wd[48]; int n = 0, r = 1; while (*s) { int k = 0; while (*s == ' ') s++; while (*s && *s != ' ' && k < 46) wd[k++] = *s++; wd[k] = 0; { char t[140]; snprintf(t, sizeof t, "%s%s%s", ln, n ? " " : "", wd); if (tw(f, t, 0) > wmax && n) { r++; snprintf(ln, sizeof ln, "%s", wd); } else snprintf(ln, sizeof ln, "%.79s", t); n = 1; } } return r; }
static void shadebox(int y0, int y1, float a) { int y; for (y = y0; y < y1; y++) if ((unsigned)y < H) { float e = minf(1, minf((y - y0 + 1) / 9.f, (y1 - y) / 9.f)); span(y, 0, W, C(0x040508), a * e); } }
static void subtitle(void)
{
    int n; if (subT <= .25f || subv < 0) return; n = nlines(0, 216, VO[subv].t); shadebox(222 - n * 15, 240, .72f); { float a = minf(1, subT * 2); if (subn) textc(2, 224 - n * 15, subn, WARM, a, 1); wrapc(0, 236 - n * 15 - (subn ? 0 : 4), 14, 216, VO[subv].t, PALE, a); }
}
static void compass(void)
{
    static const char *D[8] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" }; int i; float sc = 95; shadebox(-10, 24, .55f);
    for (i = 0; i < 48; i++) { float a = wrapa(i * 7.5f * DEG - yaw), x = 120 + a * sc; if (x < 4 || x > 236) continue; if (i % 6 == 0) text(2, (int)x - tw(2, D[i / 6], 0) / 2, 1, D[i / 6], i == 18 ? C(0x9fd0a8) : PALE, .9f, 0); else rect(x, 6, 1, i % 2 ? 2 : 4, DIM, .8f); }
    tri(120, 19, 116.5f, 24, 123.5f, 24, WARM, .9f);
    for (i = 0; i < NSH; i++) if (SH[i].night == G.night && sh[i].st == ST_SAIL) { float a = wrapa(atan2_(sh[i].x, sh[i].z) - yaw), x = 120 + a * sc, rd; int bad; near_reef(sh[i].x, sh[i].z, &rd); bad = rd < 22 && sh[i].lit < .3f && sn(T * 10) > 0; if (x < 6) x = 6; if (x > 234) x = 234; if (x == 6 || x == 234) { float d = x == 6 ? -1 : 1; tri(x + 4 * d, 17, x - 2 * d, 13, x - 2 * d, 21, bad ? RED_ : WARM, .95f); } else { disc(x, 17, 2.6f, C(0), .6f); disc(x, 17, 2, bad ? RED_ : WARM, 1); } }
}
static void hud(void)
{
    int i; const char *t; compass(); if (subT <= .25f) { shadebox(219, 252, .55f);
        for (i = 0; i < 3; i++) { float x = 9 + i * 9; u32 c = i < G.flames ? C(0xffc860) : C(0x3a3630); ell(x, 231, 2.7f, 3.6f, c, 1); tri(x - 2.2f, 230, x + 2.2f, 230, x, 224, c, 1); } rect(40, 229, 62, 4, C(0x1a1814), .8f); rect(40, 229, 62 * G.oil / 100, 4, G.oil < 18 ? RED_ : C(0xc79a4a), 1); text(2, 105, 224, "oil", DIM, .9f, 0);
        text(2, 194, 224, "horn", hornT <= 0 ? WARM : DIM, .9f, 0); ring(228, 231, 5, 1.6f, C(0x3a3630), 1); if (hornT > 0) { int k, m = (int)(24 * (1 - hornT / 20)); for (k = 0; k < m; k++) px((int)(228 + sn(k * .2618f) * 5), (int)(231 - cs(k * .2618f) * 5), WARM, 1); } else disc(228, 231, 3, WARM, 1);
        if ((t = tips()) && banA <= 0) { shadebox(196, 218, .5f); textc(0, 200, t, PALE, .75f + .25f * sn(T * 3), 0); } }
    if (banA > 0) { float a = minf(1, banA); shadebox(34, 74, .55f * a); textc(0, 38, ban, WARM, a, 0); textc(2, 54, ban2, PALE, a, 0); }
}
static void draw_log(int full)
{
    int i, y = 46, any = 0; char b[64]; if (full) { for (i = 0; i < W * H; i++) fb[i] = mix(fb[i], C(0x0a0908), 215); } rect(14, 14, 212, 212, C(0xd9caa4), 1); rect(17, 17, 206, 206, C(0xe6d9b6), 1); for (i = 0; i < 12; i++) rect(20, 60 + i * 14, 200, 1, C(0xb9a67c), .35f); for (i = 0; i < 260; i++) px(17 + hsh(i, 1) % 206, 17 + hsh(i, 2) % 206, C(0x8a744a), .25f);
#define INKT(f, x, y, s, c) do { const char *p_ = s; int x_ = x; for (; *p_; p_++) x_ += glyph(f, x_, y, *p_, c, 1.f); } while (0)
    snprintf(b, sizeof b, "Night %d", G.night); INKT(1, 24, 15, b, C(0x3a2a1a)); INKT(2, 152, 28, "EXPECTED", C(0x7a5a3a));
    for (i = 0; i < NSH; i++) if (SH[i].night == G.night && !(SH[i].flags & F_UNEXP)) { any = 1; INKT(0, 24, y + 2, SH[i].name, C(0x2a1c12)); INKT(2, 152, y + 3, SH[i].type ? "sailing boat" : "trawler", C(0x6a5238)); snprintf(b, sizeof b, "crew %d,  %s hull", SH[i].said, SH[i].col); INKT(2, 32, y + 17, b, C(0x3a2a1a)); snprintf(b, sizeof b, "lamps: %s over %s", CN[SH[i].top], CN[SH[i].low]); INKT(2, 32, y + 30, b, C(0x3a2a1a)); y += 48; }
    if (!any) { INKT(0, 24, 60, "Nobody.", C(0x2a1c12)); } if (G.night == 3) { INKT(2, 24, y + 4, "Marit: in harbour since night 1.", C(0x7a2a1a)); y += 16; } if (G.night >= 5) { INKT(2, 24, y + 4, "The wrong ones have no mirror", C(0x7a2a1a)); INKT(2, 24, y + 17, "image in the water.", C(0x7a2a1a)); }
    INKT(2, 148, 206, "X  close", C(0x7a5a3a));
}
static const char *nightname[8] = { "", "THE FIRST NIGHT", "THE SECOND NIGHT", "THE THIRD NIGHT", "THE FOURTH NIGHT", "THE FIFTH NIGHT", "THE SIXTH NIGHT", "THE LAST NIGHT" };
static int intro_line(int k) { static const int I[8][2] = { { -1, -1 }, { V_N1A, V_N1B }, { V_N2A, V_N2B }, { V_N3A, -1 }, { V_N4A, -1 }, { V_N5A, -1 }, { V_N6A, -1 }, { V_N7A, -1 } }; return k < 2 ? I[G.night][k] : -1; }
static const char *morning(int p)          /* what the morning has to say, one line per page */
{
    static char b[8][170]; int n = 0, i, sv = 0, fl = 0, rf = 0, ls = 0; static const char *L[7] = { "", "They thank you. They look a little past your shoulder when they do it.", "The old man says the last keeper was a tall fellow. He asks where he went.", "At breakfast someone counts the plates, then counts the people. She does not say the number.", "Your bed is wet again. It smells of low water.", "They talk about the keeper as if he were not in the room.", "One of them holds a mirror and asks you to look. You say: later." };
    for (i = 0; i < NSH; i++) if (SH[i].night == G.night) { int r = G.res[i]; sv += r == O_SAVED; fl += r == O_FALSE; rf += r == O_REFUSED; ls += r == O_LOST; }
    if (sv) snprintf(b[n++], 170, sv == 1 ? "One ship came home last night." : "%d ships came home last night.", sv); else snprintf(b[n++], 170, "Nobody came home last night. The kitchen is very tidy.");
    if (ls) snprintf(b[n++], 170, "There is wood on the beach this morning. Somebody has painted a name on it."); if (rf) snprintf(b[n++], 170, "A ship is waiting outside the chain. Its crew is real, and cold, and gone by noon."); if (fl) snprintf(b[n++], 170, "One of the guests sits very still. The water under the chair does not dry. Some of the oil is missing.");
    snprintf(b[n++], 170, "%s", L[G.night > 6 ? 6 : G.night]); return p < n ? b[p] : 0;
}
static const char *ENDN[4] = { "THE KEEPER COMES HOME", "A FULL HOUSE", "LAST LIGHT", "THE LAMP GOES OUT" };
static const char *ending(int k, int p)
{
    static const char *E[4][8] = {
        { "He climbs the stairs in your coat. It fits him.", "He looks at the lamp, and at the names in the log, all of them in your handwriting.", "'You brought them in,' he says. 'Every one.'", "'That is what I do,' you say. 'I follow ships into port.'", "You go down the stairs, past the kitchen. Someone has put out a plate for you.", "Then the water. It is not cold. It never was.", "Behind you, for the first time in a week, the sun comes up.", 0 },
        { "He climbs the stairs in your coat. It fits him.", "In the kitchen some of the guests stand up, all at once, very straight.", "You know them. You walked behind their ships.", "'It is time,' you tell them. 'He needs the chairs.'", "They follow you down into the water, one by one. That is what we do: we follow.", "He finds wet footprints on every step, and the lamp still warm.", 0 },
        { "The chain stays shut. After a while the knocking stops.", "You go back to the lamp. Somebody has to hold it.", "It is quiet now. The sea is only there where you point the light.", "You take the pen, and start a new page.", "'First night. The boat left me on the rock an hour ago.'", 0 },
        { "The chain stays shut. After a while the knocking stops. Outside.", "In the kitchen, all the wrong guests are standing up.", "They come up the stairs without a sound. They do not need to be quiet any more.", "They are not angry. They are only homesick, and you let them in.", "Someone behind you blows out the lamp. In the dark, you all look the same.", 0 } };
    int i; for (i = 0; i <= p; i++) if (!E[k][i]) return 0; return E[k][p];
}

/* ---- one frame ---- */
static void gate_step(float dt)
{
    Sail *s = &sh[gship]; const Ship *q = &SH[gship]; float a = atan2_(s->x, s->z); gatet += dt; T += 0; if (subT > 0) subT -= dt; horn = maxf(0, horn - dt); A.dread = (s->taken || (q->flags & F_FALSE)) ? .35f : 0; stairsA = 0; turnv = 0; broken = 0; back = 0; shut += (0 - shut) * minf(1, dt * 6);
    lyaw = wrapa(lyaw + wrapa(a - lyaw) * minf(1, dt * 2.5f)); focus += (.0f - focus) * minf(1, dt * 1.5f); zoom += (1 - zoom) * minf(1, dt * 1.8f); s->h = wrapa(s->h + clf(wrapa(GATE + 1.5708f - s->h), -.5f * dt, .5f * dt)); s->t += dt;
    if (gatet > 1.6f && pend >= 0 && !tense) { speak(pend, q->name, s->taken ? .84f : q->rate); pend = q->type == 2 && pend == V_KEEP2 ? V_KEEP3 : -1; tense = 1; } if (tense && subT <= 0) tense = 0;
    if (gatet > 2.2f && pend < 0) {
        int real = !(q->flags & F_FALSE) && !s->taken;
        if (pressed[B_A]) { vox_stop(); subT = 0; pend = -1; tense = 0; sfx(300, .3f, .5f, 1.9f, 2.5f); sfx(220, .3f, .9f, 1.7f, 2); if (q->type == 2) { endk = nfalse() ? 1 : 0; mode = M_END; mt = 0; page = 0; fade = 1; G.res[gship] = O_SAVED; seen_end |= 1 << endk; save_state(); return; } G.res[gship] = real ? O_SAVED : O_FALSE; s->st = ST_DOCK; s->t = 0; mode = M_NIGHT; banner(q->name, "is in the harbour"); gateopen = 1; gship = -1; if (real) G.oil = minf(100, G.oil + 12); }
        else if (pressed[B_B]) { vox_stop(); subT = 0; pend = -1; tense = 0; sfx(110, .5f, .8f, 1.5f, 2); if (q->type == 2) { endk = nfalse() >= 3 ? 3 : 2; mode = M_END; mt = 0; page = 0; fade = 1; G.res[gship] = O_REFUSED; seen_end |= 1 << endk; save_state(); return; } G.res[gship] = real ? O_REFUSED : O_REFFALSE; s->st = ST_AWAY; s->t = 0; mode = M_NIGHT; banner(q->name, "turns back into the dark"); gship = -1; }
    }
    if (pressed[B_X]) { pmode = M_GATE; mode = M_LOG; }
}
static void world_view(float dt)
{
    float d = wrapa(lyaw - yaw), sx = 0; (void)dt; yaw = wrapa(yaw + d * minf(1, dt * 5)); if (mode != M_GATE) zoom += (0 - zoom) * minf(1, dt * 2.2f); if (shake > 0) { sx = sn(T * 50) * shake * .02f; shake = maxf(0, shake - dt); } light_set(); if (mode == M_GATE || (mode == M_LOG && pmode == M_GATE)) { S.on = .9f; S.range = 170; S.hw = .30f; }
    cam_set(yaw + sx, 208 + 262 * zoom, 84 + sn(T * .5f) * .6f + shake * 5 * sn(T * 43) - 134 * zoom, 26); draw_world(); film(.0013f, 0);
}
static void frame(float dt)
{
    int i; static const char *VOLN[4] = { "off", "low", "middle", "loud" }, *LKN[3] = { "FILM", "INK", "PIXEL" }; const char *s; char b[80]; T += dt; if (T > 5000) T -= 5000; fade = maxf(0, fade - dt * .7f); flash = maxf(0, flash - dt * 1.7f); banA = maxf(0, banA - dt); gateopen = maxf(0, gateopen - dt * .12f);
    A.wind = .55f + storm * .8f; A.sea = .6f + storm * .5f; A.rain = storm; A.dread = 0; A.turn = 0; A.steps = 0; A.horn = 0; A.music = .8f; A.dawn = 0; A.buzz = 0; A.master = vol * .333f; VX_.crackle = SH[NSH - 1].v1 == subv || V_KEEP2 == subv || V_KEEP3 == subv ? .6f : .15f;
    switch (mode) {
    case M_TITLE: { int n = has_save ? 5 : 4, k; const char *it[5]; storm = 0; draw_outside(0, 1, T); film(.0013f, 0); look_apply(look); A.music = 1;
        if (pressed[B_UP]) { menu_i = (menu_i + n - 1) % n; sfx(700, .1f, .05f, 1.4f, .5f); } if (pressed[B_DOWN]) { menu_i = (menu_i + 1) % n; sfx(700, .1f, .05f, 1.4f, .5f); }
        text(1, 14, 14, "LAST", PALE, 1, 2); text(1, 14, 40, "LIGHT", C(0xffd890), 1, 2); k = 0; if (has_save) { snprintf(b, sizeof b, "Night %d", G.night); it[k++] = b; } it[k++] = "New watch"; { static char l[24], v[24]; snprintf(l, 24, "Look: %s", LKN[look]); snprintf(v, 24, "Sound: %s", VOLN[vol]); it[k++] = l; it[k++] = v; } it[k++] = "How to";
        for (k = 0; k < n; k++) { int y = 128 + k * 17 + (has_save ? 0 : 10); text(0, 20, y, it[k], k == menu_i ? C(0xffd890) : PALE, k == menu_i ? 1 : .6f, 0); if (k == menu_i) disc(13, y + 8, 2.2f, C(0xffd890), 1); }
        if (seen_end) for (k = 0; k < 4; k++) disc(196 + k * 10, 230, 2.6f, seen_end >> k & 1 ? C(0xffd890) : C(0x3a3a44), 1);
        k = menu_i - (has_save ? 1 : 0); i = pressed[B_A] || pressed[B_START]; if (k == 1 && (i || pressed[B_LEFT] || pressed[B_RIGHT])) { look = (look + (pressed[B_LEFT] ? 2 : 1)) % 3; save_state(); } else if (k == 2 && (i || pressed[B_LEFT] || pressed[B_RIGHT])) { vol = (vol + (pressed[B_LEFT] ? 3 : 1)) & 3; A.master = vol * .333f; sfx(523, .3f, .5f, 2, .3f); save_state(); } else if (i) { sfx(392, .3f, 1.2f, 2, .3f); if (k == -1) start_night(G.night); else if (k == 0) { memset(G.res, 0, sizeof G.res); start_night(1); } else if (k == 3) { mode = M_HELP; page = 0; } } if (pressed[B_MENU]) running = 0; break; }
    case M_HELP: { static const char *HL[] = { "LEFT RIGHT", "turn the lamp", "L  R", "swing it fast", "UP  DOWN", "far or near", "A", "horn", "hold B", "close the shutter", "hold Y", "look behind you", "X", "the log", "START", "pause" }; draw_outside(0, .5f, T); film(.0013f, 0); look_apply(look); for (i = 0; i < W * H; i++) fb[i] = mix(fb[i], C(0x050608), 190);
        for (i = 0; i < 8; i++) { text(2, 14, 14 + i * 17, HL[i * 2], C(0xffd890), 1, 0); text(0, 88, 12 + i * 17, HL[i * 2 + 1], PALE, 1, 0); } wrapc(2, 156, 14, 214, "Ships sail only in your light. So does the thing behind them. At the chain, compare each ship with the log: crew, lamps, name. Then A opens, B keeps it shut.", PALE, .9f); if (pressed[B_A] || pressed[B_B] || pressed[B_START] || pressed[B_MENU]) mode = M_TITLE; break; }
    case M_INTRO: { int ln = intro_line(page); mt += dt; if (mt < dt * 1.5f) page = 0; world_view(dt); look_apply(look); { float a = 1 - sst(2.2f, 3.4f, mt); if (a > 0) for (i = 0; i < W * H; i++) fb[i] = mix(fb[i], C(0), (int)(a * 256)); textc(2, 92, nightname[G.night], WARM, minf(1, mt) * a, 3); textc(1, 104, G.night == 7 ? "Nobody" : G.night == 6 ? "Storm" : G.night == 4 ? "Fog" : "The Lamp", PALE, minf(1, mt) * a, 1); }
        A.music = .4f; if (mt > 2.6f) { if (subT <= 0) { if (ln >= 0) { speak(ln, 0, 1); page++; } else { mode = M_NIGHT; nt = 0; mt = 0; } } else subT -= dt; if (pressed[B_A] || pressed[B_START]) { vox_stop(); subT = 0; if (intro_line(page) < 0) { mode = M_NIGHT; nt = 0; } } } subtitle(); break; }
    case M_NIGHT: night_step(dt); if (mode == M_NIGHT || mode == M_GATE) { if (back > .5f) { draw_behind(); look_apply(look); if (stairs < .3f) textc(2, 222, "Nobody.", DIM, .8f, 0); } else { world_view(dt); look_apply(look); hud(); subtitle(); } A.steps = stairsA; A.turn = absf(turnv); A.horn = horn > 0 ? 1 : 0; A.music = .25f; A.buzz = broken > 0 && broken < 1.3f ? 1 : 0; if (pressed[B_X] && mode == M_NIGHT) { pmode = M_NIGHT; mode = M_LOG; sfx(500, .1f, .08f, 1.3f, 1); } if ((pressed[B_START] || pressed[B_MENU]) && mode == M_NIGHT) { pmode = M_NIGHT; mode = M_PAUSE; menu_i = 0; } } break;
    case M_GATE: gate_step(dt); if (mode == M_END) break; world_view(dt); look_apply(look); A.music = .15f; if (mode == M_GATE) { compass(); subtitle(); if (gatet > 2.2f && pend < 0 && subT <= .25f) { shadebox(200, 240, .75f); textc(0, 203, SH[gship].name, WARM, 1, 1); text(0, 14, 220, "A  open", PALE, 1, 0); text(0, 84, 220, "B  keep shut", PALE, 1, 0); text(0, 184, 220, "X  log", PALE, 1, 0); } } break;
    case M_LOG: world_view(0); look_apply(look); draw_log(1); A.music = .2f; if (pressed[B_X] || pressed[B_A] || pressed[B_B] || pressed[B_START]) { mode = pmode; sfx(500, .1f, .08f, 1.3f, 1); } break;
    case M_PAUSE: { const char *it[4]; static char l[24], v[24]; world_view(0); look_apply(look); for (i = 0; i < W * H; i++) fb[i] = mix(fb[i], C(0x050608), 170); snprintf(l, 24, "Look: %s", LKN[look]); snprintf(v, 24, "Sound: %s", VOLN[vol]); it[0] = "Back to the lamp"; it[1] = l; it[2] = v; it[3] = "Leave (this night starts over)"; textc(1, 40, "Paused", PALE, 1, 1); for (i = 0; i < 4; i++) textc(0, 96 + i * 22, it[i], i == menu_i ? C(0xffd890) : PALE, i == menu_i ? 1 : .6f, 0);
        if (pressed[B_UP]) menu_i = (menu_i + 3) & 3; if (pressed[B_DOWN]) menu_i = (menu_i + 1) & 3; i = pressed[B_A]; if (pressed[B_START] || pressed[B_B] || (i && menu_i == 0)) mode = M_NIGHT; else if (menu_i == 1 && (i || pressed[B_LEFT] || pressed[B_RIGHT])) { look = (look + (pressed[B_LEFT] ? 2 : 1)) % 3; save_state(); } else if (menu_i == 2 && (i || pressed[B_LEFT] || pressed[B_RIGHT])) { vol = (vol + (pressed[B_LEFT] ? 3 : 1)) & 3; save_state(); } else if ((i && menu_i == 3) || pressed[B_MENU]) { save_state(); mode = M_TITLE; menu_i = 0; fade = 1; vox_stop(); } break; }
    case M_MORN: mt += dt; draw_kitchen(sst(0, 9, mt)); look_apply(look); A.wind = .15f; A.sea = .25f; A.rain = 0; A.music = .9f; s = morning(page); if (s) { int n = nlines(0, 208, s); shadebox(228 - n * 15, 240, .8f); wrapc(0, 233 - n * 15, 14, 208, s, PALE, 1); } textc(2, 6, "MORNING", WARM, .9f, 3); if (pressed[B_A] || pressed[B_START]) { sfx(440, .15f, .3f, 2, .3f); page++; if (!morning(page)) { if (G.night < 7) start_night(G.night + 1); else mode = M_TITLE; } } break;
    case M_OUT: mt += dt; world_view(dt); look_apply(look); for (i = 0; i < W * H; i++) fb[i] = mix(fb[i], C(0), (int)(256 * cl01(mt * .5f))); A.dread = .8f; textc(1, 84, "The lamp is out", PALE, cl01(mt - 1), 0); wrapc(0, 124, 15, 200, "In the dark nobody finds the harbour. Not even you.", DIM, cl01(mt - 2)); if (mt > 3) { textc(0, 180, "A  light it again", C(0xffd890), 1, 0); if (pressed[B_A] || pressed[B_START]) start_night(G.night); } break;
    case M_END: { float dw = endk == 0 ? sst(4, 22, mt) : endk == 1 ? .25f * sst(6, 20, mt) : 0, bm = endk == 0 ? 1 - sst(10, 20, mt) : endk == 3 ? 1 - sst(18, 24, mt) : endk == 1 ? .9f : 1; mt += dt; storm = 0; draw_outside(dw, bm, T); film(.0013f, 0); look_apply(look); A.dawn = dw; A.music = 1; A.wind = .3f; s = ending(endk, page);
        if (s) { int n = nlines(0, 212, s); shadebox(226 - n * 15, 240, .82f); wrapc(0, 232 - n * 15, 14, 212, s, PALE, 1); if (pressed[B_A] || pressed[B_START]) { page++; sfx(440, .12f, .4f, 2, .3f); } } else { int sv = nsaved(); textc(1, 10, "LAST LIGHT", PALE, 1, 1); shadebox(184, 240, .8f); textc(0, 190, ENDN[endk], C(0xffd890), 1, 1); snprintf(b, sizeof b, "%d of 10 ships home   %d wrong guest%s", sv - (G.res[NSH - 1] == O_SAVED), nfalse(), nfalse() == 1 ? "" : "s"); textc(2, 208, b, PALE, 1, 0); { int k; for (k = 0; k < 4; k++) disc(105 + k * 10, 230, 2.6f, seen_end >> k & 1 ? C(0xffd890) : C(0x3a3a44), 1); } if (pressed[B_A] || pressed[B_START]) { mode = M_TITLE; menu_i = 0; G.night = 1; has_save = 0; memset(G.res, 0, sizeof G.res); save_state(); has_save = 0; fade = 1; } } break; }
    }
    if (fade > 0) { int a = (int)(fade * 256); for (i = 0; i < W * H; i++) fb[i] = mix(fb[i], C(0), a > 256 ? 256 : a); }
}
static uint16_t out[W * H]; static SDL_Surface *screen; static int scale = 1;
static void present(void)
{
    int y, x; if (SDL_MUSTLOCK(screen)) SDL_LockSurface(screen);
    for (y = 0; y < H * scale; y++) { uint16_t *r = (uint16_t *)((uint8_t *)screen->pixels + y * screen->pitch); const uint16_t *s = out + (y / scale) * W; if (scale == 1) memcpy(r, s, W * 2); else for (x = 0; x < W * scale; x++) r[x] = s[x / scale]; }
    if (SDL_MUSTLOCK(screen)) SDL_UnlockSurface(screen); SDL_Flip(screen);
}
#ifdef TEST
#include "test.h"
#endif
static volatile sig_atomic_t lid; static char **g_argv; static void on_usr1(int s) { (void)s; lid = 1; }
static void quit_for_lid(void)
{
#ifdef FUNKEY
    if (system("powerdown handle")) { }
#endif
    save_state(); { char p[480]; FILE *f; snprintf(p, sizeof p, "%s/resume", sdir); if (mode != M_TITLE && mode != M_END && mode != M_HELP && (f = fopen(p, "w"))) fclose(f); } SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
    execlp("instant_play", "instant_play", "save", g_argv[0], (char *)NULL); execlp("powerdown", "powerdown", "now", (char *)NULL);
#endif
    exit(0);
}
int main(int argc, char **argv)
{
    uint32_t last; g_argv = argv; (void)argc;
#ifdef FUNKEY
    { char c[64]; snprintf(c, sizeof c, "pid record %d", (int)getpid()); if (system(c)) { } } snprintf(sdir, sizeof sdir, "/mnt/FunKey/.%s", APP); if (getenv("LL_DIR")) snprintf(sdir, sizeof sdir, "%s", getenv("LL_DIR"));
#else
    scale = getenv("SDL_VIDEODRIVER") ? 1 : 3; snprintf(sdir, sizeof sdir, "%s", getenv("LL_DIR") ? getenv("LL_DIR") : ".lastlight");
#endif
    snprintf(spath, sizeof spath, "%s/save.txt", sdir); signal(SIGUSR1, on_usr1);
    sin_init(); noise_init(); vig_init(); sea_init(); tone_init(); look_init(); audio_init(); G.night = 1;
#ifdef TEST
    return test_main(argc, argv);
#endif
    load_state(); { char p[480]; FILE *f; snprintf(p, sizeof p, "%s/resume", sdir); if ((f = fopen(p, "r"))) { fclose(f); remove(p); if (has_save) start_night(G.night); } }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
#ifdef FUNKEY
    screen = SDL_SetVideoMode(240, 240, 16, SDL_HWSURFACE | SDL_DOUBLEBUF);
#else
    screen = SDL_SetVideoMode(240 * scale, 240 * scale, 16, SDL_SWSURFACE); SDL_WM_SetCaption("LAST LIGHT", NULL);
#endif
    if (!screen) return 1; SDL_ShowCursor(SDL_DISABLE); { SDL_AudioSpec w; memset(&w, 0, sizeof w); w.freq = SR; w.format = AUDIO_S16SYS; w.channels = 1; w.samples = 512; w.callback = audio_cb; if (SDL_OpenAudio(&w, NULL) == 0) SDL_PauseAudio(0); }
    last = SDL_GetTicks(); { int maxf_ = getenv("LL_FRAMES") ? atoi(getenv("LL_FRAMES")) : 0, n = 0;
    while (running) {
        uint32_t now = SDL_GetTicks(); float dt = (now - last) * .001f; SDL_Event e; last = now; if (dt > .09f) dt = .09f; if (dt < .001f) dt = .001f; memset(pressed, 0, sizeof pressed);
        while (SDL_PollEvent(&e)) { if (e.type == SDL_QUIT) running = 0; else if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) { int b = key_to_btn(e.key.keysym.sym); if (b >= 0) { if (e.type == SDL_KEYDOWN && !btn[b]) pressed[b] = 1; btn[b] = e.type == SDL_KEYDOWN; } } }
        if (lid) quit_for_lid();
        frame(dt); to565(out); present(); if (maxf_ && ++n >= maxf_) running = 0;
        { static float av = 20; uint32_t sp_ = SDL_GetTicks() - now; av += (sp_ - av) * .05f; if (av > 42) seaq = 2; else if (av < 24) seaq = 1; if (sp_ < 30) SDL_Delay(30 - sp_); } } }
    if (mode != M_TITLE) save_state(); SDL_CloseAudio(); SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
#endif
    return 0;
}
