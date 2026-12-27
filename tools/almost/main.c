/* ALMOST - a game for the FunKey S (SDL 1.2, 240x240).  One second stands still.  You walk through it and move one small thing. */
#include <SDL/SDL.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include "gfx.h"
#include "sim.h"
#include "r3d.h"
#include "models.h"
#include "cases.h"
#include "world.h"
#include "audio.h"
#define APP "almost"
#define INK C(0x1a1028)
#define CREAM C(0xfff4dc)
#define MINT C(0x8cf0d0)
#define RED C(0xff6858)
#define GOLD C(0xffd070)
enum { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_A, B_B, B_X, B_Y, B_L, B_R, B_START, B_FN, B_MENU, NBTN };
static int btn[NBTN], pressed[NBTN], running = 1;
static int key_to_btn(SDLKey k)
{
    switch (k) {
    case SDLK_u: case SDLK_UP: return B_UP; case SDLK_d: case SDLK_DOWN: return B_DOWN; case SDLK_l: case SDLK_LEFT: return B_LEFT; case SDLK_r: case SDLK_RIGHT: return B_RIGHT;
    case SDLK_a: return B_A; case SDLK_b: case SDLK_SPACE: return B_B; case SDLK_x: return B_X; case SDLK_y: return B_Y; case SDLK_m: return B_L; case SDLK_n: return B_R;
    case SDLK_s: case SDLK_RETURN: return B_START; case SDLK_k: return B_FN; case SDLK_q: case SDLK_ESCAPE: return B_MENU; default: return -1; }
}
/* ---- state ---- */
enum { M_TRAILER, M_TITLE, M_HOW, M_TALK, M_CARD, M_PLAY, M_RUN, M_WIN, M_FILES, M_PAUSE, M_CREDITS };
static struct { int cs, maxc, done, btns, stage, guide, vol, voice, seen_trailer, runs, helpl, carry, px, py, quad; int think[NCASE]; int8_t it[MAXE][3]; } G;
static int mode, pmode, menu_i, page, has_save, confirm; static float rt, mt, fade, flash;
static float yawT, camSx = 24, fxp, fyp, stepA; static int fromx, fromy, face_, look = -1, whyon, bdirty = 1, replaying;
static Rec R; static float runT, runV, rew; static int runok, evi, slow_; static char capS[96]; static float capT;
static struct { char s[14]; float x, y, z, t, dy; u32 c; } pops[6];
static char toastS[120], toastH[40]; static float toastT;
static void toast(const char *h, const char *s, float t) { snprintf(toastH, sizeof toastH, "%s", h); snprintf(toastS, sizeof toastS, "%s", s); toastT = t; }
static int fails_here, howp;
static const char *IT_N[I_LAST] = { "", "crate", "bed", "trampoline", "fan", "bumper", "ramp", "sausages", "soap", "plank" };
static const char *IT_H[I_LAST] = { "", "Stops everything that rolls or walks.", "Soft. What lands or rolls here is safe.", "Throws everything 3 tiles, where its arrow points.", "Blows falling things, up to 3 tiles away.", "Rolling things turn when they hit it.", "Rolling things jump over one tile.", "A dog runs to them in a straight line.", "Who steps on it slides on, fast.", "A floor on water. You walk over it." };
static const char *NOTE_[10] = { "1962. My first day. They gave me a hat and a lamp.", "I was good at it. I stopped eleven accidents before lunch.", "Number twelve: a young man with an umbrella will walk into a girl.", "The girl on the order had a green coat. My coat. The girl was me.", "An order is an order.", "I moved one small thing. He walked past.", "He smelled of rain and oranges.", "I held my coat so hard that the buttons jumped off. All ten.", "I looked for them for years. Then they made me Director.", "You look behind things, clerk. Good. Never stop doing that." };

/* ---- saving ---- */
static char sdir[400], spath[460];
static void save_state(void)
{
    char tmp[480]; FILE *f; int i; mkdir(sdir, 0755); snprintf(tmp, sizeof tmp, "%s.new", spath); f = fopen(tmp, "w"); if (!f) return;
    fprintf(f, "3 %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n", G.cs, G.maxc, G.done, G.btns, G.stage, G.guide, G.vol, G.voice, G.seen_trailer, G.runs, G.helpl, G.carry, G.px, G.py, G.quad, replaying, fails_here);
    for (i = 0; i < NCASE; i++) fprintf(f, "%d ", G.think[i]); fprintf(f, "\n"); for (i = 0; i < MAXE; i++) fprintf(f, "%d %d %d ", G.it[i][0], G.it[i][1], G.it[i][2]); fprintf(f, "\n"); fclose(f); remove(spath); rename(tmp, spath);
}
static void defaults(void) { int v = G.vol, o = G.voice, g = G.guide, t = G.seen_trailer; memset(&G, 0, sizeof G); G.vol = v; G.voice = o; G.guide = g; G.seen_trailer = t; G.carry = -1; replaying = 0; fails_here = 0; }
static int load_state(void)
{
    FILE *f = fopen(spath, "r"); int v, i, a, b, c, bad = 0; if (!f) return 0;
    if (fscanf(f, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d", &v, &G.cs, &G.maxc, &G.done, &G.btns, &G.stage, &G.guide, &G.vol, &G.voice, &G.seen_trailer, &G.runs, &G.helpl, &G.carry, &G.px, &G.py, &G.quad, &replaying, &fails_here) != 18 || v != 3) bad = 1;
    for (i = 0; i < NCASE && !bad; i++) if (fscanf(f, "%d", &G.think[i]) != 1) bad = 1;
    for (i = 0; i < MAXE && !bad; i++) { if (fscanf(f, "%d %d %d", &a, &b, &c) != 3) bad = 1; else { G.it[i][0] = a; G.it[i][1] = b; G.it[i][2] = c; } }
    fclose(f); if (!bad && (G.cs < 0 || G.cs >= NCASE || G.maxc < 0 || G.maxc >= NCASE || G.stage < 0 || G.stage > 99 || G.carry < -1 || G.carry >= CS[G.cs].b.n || G.px < 0 || G.py < 0 || G.px >= CS[G.cs].b.w || G.py >= CS[G.cs].b.h)) bad = 1;
    if (bad) { G.vol = 2; G.voice = 3; G.guide = 1; defaults(); return 0; }
    G.vol &= 3; G.voice &= 3; G.guide = G.guide < 0 || G.guide > 2 ? 1 : G.guide; G.quad &= 3; return G.stage > 0;
}
/* ---- text ---- */
static int wrap(int f, const char *s, int x, int y, int w, int lh, int chars, u32 c, float a, int draw)      /* returns the number of lines */
{
    char ln[90]; int n = 0, cw = 0, lines = 1, k, i; ln[0] = 0;
    while (*s) { char wd[44]; int ww; k = 0; while (*s == ' ') s++; while (*s && *s != ' ' && k < 42) wd[k++] = *s++; wd[k] = 0; if (!k) break; ww = tw(f, wd, 0);
        if (n && cw + ww + 5 > w) { if (draw) text(f, x, y, ln, c, a, 0); y += lh; lines++; n = 0; cw = 0; ln[0] = 0; }
        if (n) ln[n++] = ' '; for (i = 0; i < k && n < 88; i++) ln[n++] = wd[i]; ln[n] = 0; cw = tw(f, ln, 0); chars -= k + 1; if (chars <= 0) { if (n + chars > 0) ln[n + chars] = 0; if (draw) text(f, x, y, ln, c, a, 0); return lines; } }
    if (n && draw) text(f, x, y, ln, c, a, 0); return lines;
}
static void shade_box(int y0, int y1, u32 c, float a) { int y; for (y = y0; y < y1; y++) if (y >= 0 && y < H) span(y, 0, W, c, a); }
static void paper(int x0, int y0, int x1, int y1) { int y; for (y = y0; y < y1; y++) { span(y + 2, x0 + 2, x1 + 2, C(0x0c0618), .35f); } for (y = y0; y < y1; y++) span(y, x0, x1, C(0xf6ead0), 1); rect(x0, y0, x1 - x0, 1, C(0xc8b088), 1); rect(x0, y1 - 1, x1 - x0, 1, C(0xb09870), 1); }
#define PINK C(0x2c1c3c)
static void button(int x, int y, const char *s, u32 c) { int w = tw(2, s, 0) + 8; if (w < 15) w = 15; rect(x + 1, y, w - 2, 14, c, 1); rect(x, y + 1, w, 12, c, 1); text(2, x + (w - tw(2, s, 0)) / 2, y - 1, s, INK, 1, 0); }

/* ---- the scene in play ---- */
static const float YW4[4] = { 0, 1.5707963f, 3.1415927f, 4.712389f };
static void set_song(int s, int bpm, float mus) { if (A.song != s) { A.song = s; mu_i = -1; mu_t = 1; } A.bpm = bpm; A.music = mus; }
static void ambience(int th, int run) { A.rain = th == TH_RAIN && run ? .8f : 0; A.wind = run ? (th == TH_WINTER || th == TH_QUAY ? .22f : .08f) : 0; A.water = run && (th == TH_QUAY || th == TH_RAIN) ? .4f : 0; A.still = run ? 0 : 1; if (!run) A.roll = 0; }
static void mirror_items(void) { int i; for (i = 0; i < B.n; i++) if (is_item(B.e[i].t)) { B.e[i].x = G.it[i][0]; B.e[i].y = G.it[i][1]; B.e[i].d = G.it[i][2]; } }
static void put_back(void) { int i; for (i = 0; i < MAXE; i++) { G.it[i][0] = B0.e[i].x; G.it[i][1] = B0.e[i].y; G.it[i][2] = B0.e[i].d; } G.carry = -1; mirror_items(); }
static int touched(int i) { return is_item(B0.e[i].t) && (G.it[i][0] != B0.e[i].x || G.it[i][1] != B0.e[i].y || (has_dir(B0.e[i].t) && (B0.e[i].t == I_WEDGE ? (G.it[i][2] ^ B0.e[i].d) & 1 : G.it[i][2] != B0.e[i].d))); }
static int touches(void) { int i, n = 0; for (i = 0; i < B.n; i++) n += i == G.carry ? 1 : touched(i); return n; }
static int blocked(int x, int y, int *who) { int i; *who = -1; if (!inb(&B, x, y) || solidc(&B, x, y)) return 1; for (i = 0; i < B.n; i++) if (B.e[i].t > I_LAST && B.e[i].t != E_FALL && B.e[i].x == x && B.e[i].y == y) { *who = i; return 1; } return 0; }
static int item_here(void) { int i; for (i = 0; i < B.n; i++) if (is_item(B.e[i].t) && i != G.carry && B.e[i].x == G.px && B.e[i].y == G.py) return i; return -1; }
static int fall_here(void) { int i; for (i = 0; i < B.n; i++) if (B.e[i].t == E_FALL && B.e[i].x == G.px && B.e[i].y == G.py) return i; return -1; }
static void set_cam(void) { const Board *b = &B; cam.tx = b->w * .5f; cam.ty = b->h * .5f; cam.tz = .75f; cam.pitch = .66f; cam.S = camSx; cam.oy = 0; }
static void load_case(int c, int fresh)
{
    int i, x, y; curcase = c; G.cs = c; load_place(CS[c].th, &CS[c].b, CS[c].dc, G.quad); if (c == NCASE - 1) { }
    if (fresh) { put_back(); G.helpl = c < 2 ? 0 : 0; fails_here = 0; whyon = 0; G.px = B.w / 2; G.py = B.h - 2; for (y = B.h - 2 - (CS[c].th == TH_HALL); y > 0; y--) { int w, ok = 0; for (i = 0; i < B.w; i++) { x = (B.w / 2 + (i & 1 ? (i + 1) / 2 : -i / 2) + B.w) % B.w; if (!blocked(x, y, &w) && !liquid(&B, x, y) && item_at(&B, x, y) < 0) { G.px = x; G.py = y; ok = 1; break; } } if (ok) break; } }
    else mirror_items();
    fromx = G.px; fromy = G.py; stepA = 1; look = -1; yawT = .42f + G.quad * 1.5707963f; cam.yaw = yawT; camSx = 24; set_cam(); frz = 1; wt = 2.7f + c; bdirty = 1; toastT = 0; memset(pops, 0, sizeof pops); static_layer();
}
static float topz(int x, int y) { int i; float z = hgt(&B, x, y); for (i = 0; i < B.n; i++) if (is_item(B.e[i].t) && i != G.carry && B.e[i].x == x && B.e[i].y == y) { static const float TZ[I_LAST] = { 0, .76f, .32f, .29f, 0, 0, .2f, .05f, .02f, .08f }; z += TZ[(int)B.e[i].t]; } if (liquid(&B, x, y)) z -= .1f; return z; }
/* everything that lives, at record time tt (0 = the frozen moment) */
static float vx_[MAXE], vy_[MAXE], vz_[MAXE];
static float ap(int t, int i, int ax) { const Rec *r = &R; float a, b, c; int k = t < 0 ? 0 : t > r->nt ? r->nt : t; const float (*p)[MAXE] = ax == 0 ? r->px : ax == 1 ? r->py : r->pz; a = p[k][i]; if ((k & 1) && k > 0 && k < r->nt && B.e[i].p == 2 && r->ps[k][i] == S_LIVE) { b = p[k + 1][i]; c = p[k - 1][i]; if (a == c && absf(b - a) <= 1.01f) return (a + b) * .5f; } return a; }
static int sliding(int i, int t) { int k; for (k = 0; k < R.nev; k++) if (R.ev[k].k == V_SLIP && R.ev[k].a == i && R.ev[k].t <= t) return 1; return 0; }
static int joy;
static void draw_ents(float tt, int live)
{
    int i, t = (int)tt; float f = tt - t, st12 = fli(rt * 12) / 12.f, wk = fli(wt * 12) / 12.f;
    for (i = 0; i < B.n; i++) {
        const Ent *e = &B.e[i]; float x, y, z, roll, yaw; int st = S_REST, d = e->d; if (e->t == E_NONE) continue;
        if (is_item(e->t)) { if (i == G.carry && !live) continue; curfl = FL_ALIVE | FL_ITEM; item(e->t, e->x + .5f, e->y + .5f, liquid(&B, e->x, e->y) ? -.05f : hgt(&B, e->x, e->y), e->d, e->t == I_FAN ? wt * 2.3f : 0, 1); curfl = 0; continue; }
        if (live) { x = mixf(ap(t, i, 0), ap(t + 1, i, 0), f); y = mixf(ap(t, i, 1), ap(t + 1, i, 1), f); z = mixf(ap(t, i, 2), ap(t + 1, i, 2), f); st = R.ps[t > R.nt ? R.nt : t][i]; d = R.pd[t > R.nt ? R.nt : t][i]; }
        else { x = e->x; y = e->y; z = e->t == E_FALL ? e->z : hgt(&B, e->x, e->y); st = e->t == E_FALL ? S_AIR : e->t == E_MAN && !(e->f & F_WALK) ? S_REST : S_LIVE; }
        if (e->t == E_FALL) { float g = hgt(&B, (int)clf(x + .5f, 0, B.w - 1), (int)clf(y + .5f, 0, B.h - 1)); if (z > g && z > 3) z = g + (z - g) * .62f; else if (z > g) z = g + (z - g) * (.62f + .38f * (1 - (z - g) / 3)); }
        vx_[i] = x + .5f; vy_[i] = y + .5f; vz_[i] = z; roll = (d == 0 || d == 2 ? (x - e->x) * (d == 0 ? 1 : -1) : (y - e->y) * (d == 1 ? 1 : -1)) * .46f; yaw = YW4[d & 3];
        curfl = FL_ACTOR; if (st == S_SPLASH) { z -= live ? minf(1.2f, .1f + f) : 0; if (z < -.9f) { curfl = 0; continue; } }
        if (e->t == E_MAN) { int p = P_STAND; float ph = .15f; if (st == S_HIT || st == S_BUMP) p = P_OUCH, ph = st12; else if (st == S_AIR) p = P_FLY, ph = wk * 2; else if (st == S_OUT) p = P_WALK, ph = wk * 1.6f; else if (st == S_LIVE && live && sliding(i, t)) p = P_SLIP, ph = wk * 1.5f; else if (st == S_LIVE && e->f & F_WALK) p = P_WALK, ph = live ? wk * 1.5f : .15f; else if (joy) p = P_JOY, ph = st12 * 1.6f + i * .3f; if (st == S_OUT && live && t > 0) { float o = tt - t; (void)o; } person(e->var, x + .5f, y + .5f, z, yaw, p, ph, st == S_BUMP ? PR_NONE : WH[e->var].prop); }
        else if (e->t == E_BALL) bigball(x + .5f, y + .5f, z, d, roll);
        else if (e->t == E_CART) { if (st == S_BROKE && e->f & F_PREC) { model(x + .5f, y + .5f, z, 0, 1); } if (e->var == 0) barrel(x + .5f, y + .5f, z, d, roll); else if (e->var == 1) pram(x + .5f, y + .5f, z, d, (x + y) * 1.f); else haycart(x + .5f, y + .5f, z, d, (x + y) * 1.f); }
        else if (e->t == E_DOG) dog(x + .5f, y + .5f, z, d, st == S_LIVE || st == S_AIR ? (live ? wk * 3 : .1f) : wk * .3f, st == S_REST);
        else if (e->t == E_FALL) { if (st == S_BROKE) { static const u32 DC[5][2] = { { 0xc8603c, 0x5a9048 }, { 0xf8f0e4, 0xd83848 }, { 0xa89868, 0x988858 }, { 0xf0c040, 0xe0a830 }, { 0x2c2830, 0xfaf6ec } }; int k; float t0 = 0; for (k = 0; k < R.nev; k++) if ((R.ev[k].k == V_SMASH || R.ev[k].k == V_BREAK) && (R.ev[k].a == i || R.ev[k].b == i)) { t0 = R.ev[k].t; break; } debris(e->var, x + .5f, y + .5f, z, tt - t0 + .5f, DC[(int)e->var][0], DC[(int)e->var][1]); } else faller(e->var, x + .5f, y + .5f, z, .4f + (st == S_AIR ? sn(wt * 1.3f) * .5f : 0)); }
        else if (e->t == E_FRAG) { if (st == S_BROKE) { static const u32 DC[4][2] = { { 0xfffaf0, 0xe05048 }, { 0x4888b8, 0xf4d880 }, { 0xf8f0e4, 0xd83848 }, { 0xb8e4f0, 0x8a6038 } }; debris(e->var + 7, x + .5f, y + .5f, z, 6, DC[e->var & 3][0], DC[e->var & 3][1]); } else fragile(e->var, x + .5f, y + .5f, z); }
        curfl = 0;
    }
    curfl = 0;
}
static float pfz; static V3 youP;
static void draw_you(void)
{
    float k = stepA * stepA * (3 - 2 * stepA), x = mixf(fromx, G.px, k), y = mixf(fromy, G.py, k), z, st12 = fli(rt * 12) / 12.f; int wk = stepA < 1; static float zz; z = mixf(topz(fromx, fromy), topz(G.px, G.py), k); zz = z; (void)zz; (void)pfz;
    fxp = x + .5f; fyp = y + .5f; youP = v3(fxp, fyp, z);
    curfl = FL_ALIVE; person(W_YOU, fxp, fyp, z + (wk ? 0 : .012f * sn(rt * 2.2f)), YW4[face_ & 3], G.carry >= 0 ? P_CARRY : wk ? P_WALK : P_STAND, wk ? stepA : st12, G.carry >= 0 ? PR_NONE : PR_LAMP);
    if (G.carry >= 0) { curfl = FL_ALIVE | FL_ITEM; item(B.e[G.carry].t, fxp + cs(YW4[face_ & 3]) * .1f, fyp + sn(YW4[face_ & 3]) * .1f, z + 1.32f + .03f * sn(rt * 3), G.it[G.carry][2], 0, .72f); } curfl = 0;
}
static void ground_ring(float x, float y, float z, float r, u32 c, float a) { int i; for (i = 0; i < 28; i++) { float t = i * .2244f; V3 p = proj(v3(x + cs(t) * r, y + sn(t) * r, z + .02f)); if (seen(p, .12f)) { px((int)p.x, (int)p.y, c, a); px((int)p.x, (int)p.y - 1, c, a * .7f); } } }
static void ground_chev(float x, float y, float z, int d, u32 c, float a, float s)      /* an arrow lying on the floor */
{
    float C_ = DX[d & 3], S_ = DY[d & 3]; V3 p = proj(v3(x + C_ * .3f * s, y + S_ * .3f * s, z + .02f)), q = proj(v3(x - C_ * .15f * s - S_ * .28f * s, y - S_ * .15f * s + C_ * .28f * s, z + .02f)), r = proj(v3(x - C_ * .15f * s + S_ * .28f * s, y - S_ * .15f * s - C_ * .28f * s, z + .02f)), m = proj(v3(x, y, z + .02f)); if (!seen(m, .3f)) a *= .25f; tri(p.x, p.y, q.x, q.y, r.x, r.y, c, a);
}
static void pop(const char *s, float x, float y, float z, u32 c) { int i, b = 0; for (i = 0; i < 6; i++) if (pops[i].t < pops[b].t) b = i; snprintf(pops[b].s, sizeof pops[b].s, "%s", s); pops[b].x = x; pops[b].y = y; pops[b].z = z; pops[b].t = 1.2f; pops[b].c = c; pops[b].dy = 0; { V3 p = proj(v3(x, y, z)); for (i = 0; i < 6; i++) if (i != b && pops[i].t > .3f) { V3 q = proj(v3(pops[i].x, pops[i].y, pops[i].z)); if (absf(q.x - p.x) < 60 && absf(q.y + pops[i].dy - p.y - pops[b].dy) < 20) pops[b].dy += 24; } } }
static void draw_pops(float dt) { int i; for (i = 0; i < 6; i++) if (pops[i].t > 0) { V3 p = proj(v3(pops[i].x, pops[i].y, pops[i].z + 1.2f + (1.2f - pops[i].t) * .7f)); int f = pops[i].s[0] == 't' ? 0 : 1, w = tw(f, pops[i].s, 0); text(f, (int)clf(p.x - w / 2, 2, W - w - 2), (int)clf(p.y - 20 + pops[i].dy, 0, 170), pops[i].s, pops[i].c, minf(1, pops[i].t * 2.5f), 0); pops[i].t -= dt; } }

/* ---- the guide: always the one next thing to do ---- */
typedef struct { int act, x, y, item, d; char s[72]; } Next;         /* act: 0 walk, else the button to press */
static int8_t bdist[BH][BW];
static int bfs(int tx, int ty)                                                   /* steps from every tile to (tx,ty); returns the way from you */
{
    int8_t qx[BW * BH], qy[BW * BH]; int a = 0, b = 0, d, w; memset(bdist, 127, sizeof bdist); if (!inb(&B, tx, ty)) return -1; bdist[ty][tx] = 0; qx[b] = tx; qy[b++] = ty;
    while (a < b) { int x = qx[a], y = qy[a++]; for (d = 0; d < 4; d++) { int X = x + DX[d], Y = y + DY[d]; if (blocked(X, Y, &w) || bdist[Y][X] != 127) continue; bdist[Y][X] = bdist[y][x] + 1; qx[b] = X; qy[b++] = Y; } }
    if (bdist[G.py][G.px] == 127) return -1;
    for (d = 0; d < 4; d++) { int X = G.px + DX[d], Y = G.py + DY[d]; if (inb(&B, X, Y) && !blocked(X, Y, &w) && bdist[Y][X] < bdist[G.py][G.px]) return d; } return -1;
}
static int stepof(int it) { int j; for (j = 0; j < CS[G.cs].K; j++) if (CS[G.cs].sol[j].it == it) return j; return -1; }
static int samed(int t, int a, int b) { return !has_dir(t) || (t == I_WEDGE ? ((a ^ b) & 1) == 0 : a == b); }
static int solved_step(int j) { const Step_ *s = &CS[G.cs].sol[j]; return s->it != G.carry && G.it[s->it][0] == s->x && G.it[s->it][1] == s->y && samed(B0.e[s->it].t, G.it[s->it][2], s->d); }
static int now_ok = -1; static Rec Rnow;
static void look_ahead(void) { if (bdirty) { mirror_items(); sim(&B, &Rnow, 0); now_ok = Rnow.ok; bdirty = 0; } }       /* the game always knows how the second would end */
static void next_step(Next *n)
{
    const Case *c = &CS[G.cs]; int j, i; n->act = -1; n->x = n->y = n->item = -1; n->d = 0; look_ahead();
#define NX(A_, X_, Y_, I_, ...) do { n->act = A_; n->x = X_; n->y = Y_; n->item = I_; snprintf(n->s, sizeof n->s, __VA_ARGS__); return; } while (0)
    if (G.carry < 0 && now_ok && touches() <= c->K) NX(B_X, -1, -1, -1, "Press X: let the second go");
    if (G.guide < 2 && G.helpl == 0 && G.carry < 0 && touches() == 0) NX(B_X, -1, -1, -1, "Press X: see what will happen");
    if (G.guide < 2 && G.helpl < 2) {
        i = item_here();
        if (G.carry >= 0) NX(-1, -1, -1, -1, "A: put it down   B: turn it");
        if (touches() > c->K) NX(B_FN, -1, -1, -1, "Too many. Press Fn: all back");
        if (touches() == c->K) NX(B_X, -1, -1, -1, "Press X: try it   Y: help me");
        if (i >= 0) { if (B.e[i].f & F_FIX) NX(-1, -1, -1, -1, "B: turn it (too heavy to lift)"); NX(-1, -1, -1, -1, "A: take the %s%s", IT_N[(int)B.e[i].t], has_dir(B.e[i].t) ? "   B: turn it" : ""); }
        NX(-1, -1, -1, -1, "Go to a coloured thing.  Y: help");
    }
    /* step by step */
    if (G.carry >= 0) { const Step_ *s; j = stepof(G.carry); i = G.carry; if (j < 0) { if (G.px == B0.e[i].x && G.py == B0.e[i].y) NX(B_A, G.px, G.py, -1, "Press A: put the %s back", IT_N[(int)B.e[i].t]); NX(0, B0.e[i].x, B0.e[i].y, -1, "Bring the %s back to its place", IT_N[(int)B.e[i].t]); }
        s = &c->sol[j]; if (G.px != s->x || G.py != s->y) NX(0, s->x, s->y, i, "Carry the %s to the ring", IT_N[(int)B.e[i].t]); if (!samed(B.e[i].t, G.it[i][2], s->d)) NX(B_B, s->x, s->y, i, "Press B: turn the %s", IT_N[(int)B.e[i].t]); if (can_put(&B, i, G.px, G.py) != 1) NX(B_FN, -1, -1, -1, "No room. Press Fn: all back"); NX(B_A, s->x, s->y, i, "Press A: put it down here"); }
    for (i = 0; i < B.n; i++) if (touched(i) && stepof(i) < 0) NX(B_FN, -1, -1, -1, "Press Fn: put all things back");
    for (j = 0; j < c->K; j++) if (!solved_step(j)) { const Step_ *s = &c->sol[j]; int it = s->it, x = G.it[it][0], y = G.it[it][1]; const char *nm = IT_N[(int)B.e[it].t]; int k = item_at(&B, s->x, s->y); if (k >= 0 && k != it && stepof(k) < 0) NX(B_FN, -1, -1, -1, "Press Fn: put all things back"); if (G.px != x || G.py != y) NX(0, x, y, it, "Walk to the %s", nm); if (x == s->x && y == s->y) NX(B_B, x, y, it, "Press B: turn the %s", nm); NX(B_A, x, y, it, "Press A: take the %s", nm); }
    NX(B_X, -1, -1, -1, "Press X: let the second go");
}
static void sentence(char *o, int n)                                             /* the same step, in full sentences */
{
    Next x; next_step(&x);
    if (x.act == 0) snprintf(o, n, "Follow the green arrows on the floor. %s%s. The green ring shows the place.", x.s, x.item >= 0 && G.carry >= 0 ? ", which you see over your head" : "");
    else if (x.act == B_X) snprintf(o, n, "Press X now. Time runs, and you see what happens. You can try as often as you like.");
    else if (x.act == B_A) snprintf(o, n, "%s. Button A takes things and puts them down.", x.s);
    else if (x.act == B_B) snprintf(o, n, "%s. Do it until the arrow points the right way.", x.s);
    else if (x.act == B_FN) snprintf(o, n, "Button Fn puts everything back to its first place. Then you start fresh.");
    else snprintf(o, n, "%s.", x.s);
}
/* ---- going from file to file ---- */
typedef struct { int who, vo; const char *t; int shot; } Say; static Say say_[16]; static int nsay, isay, scene_, after_; static float sayc, sayT;
enum { SC_OFFICE, SC_MEET, SC_WINTER, SC_LATE };
enum { AF_CASE, AF_STAY, AF_CREDITS };
static void talk_begin(int sc, int after) { nsay = isay = 0; scene_ = sc; after_ = after; sayc = 0; sayT = 0; mode = M_TALK; mt = 0; fade = 1; }
static void say(int vo, int shot) { Say *s; static const int8_t SP[5] = { W_VANE, W_IDA, W_ANTON, W_OLDT, W_THEO }; if (nsay > 15) return; s = &say_[nsay++]; s->vo = vo; s->t = VO[vo].t; s->who = SP[VO[vo].who]; s->shot = shot; }
static void say_line(int i) { isay = i; sayc = 0; sayT = 0; if (i < nsay) { vox_stop(); vox(say_[i].vo); } }
static const Board OFFICE = { 8, 6, 0, 0, { "55555555", ".......4", ".......4", ".......4", ".......4", ".......4" }, { { 0 } } };
static const Deco OFFDC[14] = { { D_WINDOW, 3, 1, 1.35f, 1, 2 }, { D_DESK, 3, 2, 0, 1, 0 }, { D_CASES, 6, 1, 0, 0, 0 }, { D_BUSH, 0, 1, 0, 0, 0 }, { D_BENCH, 0, 4, 0, 3, 0 } };
static void talk_place(void)
{
    if (scene_ == SC_OFFICE || scene_ == SC_LATE) { load_place(TH_OFFICE, &OFFICE, OFFDC, 0); if (scene_ == SC_LATE) light_tables(1.7f); set_song(SG_OFFICE, 104, .62f); ambience(TH_OFFICE, 1); A.wind = 0; }
    else { const Case *c = &CS[scene_ == SC_MEET ? 10 : 11]; load_place(c->th, &c->b, c->dc, 0); set_song(scene_ == SC_MEET ? SG_FINALE : SG_WINTER, scene_ == SC_MEET ? 118 : 132, .7f); ambience(c->th, 1); }
    frz = 0;
}
static void open_case(int c) { curcase = -1; G.cs = c; load_case(c, 1); mode = M_CARD; mt = 0; fade = 1; set_song(SG_STILL, 66, .9f); ambience(CS[c].th, 0); save_state(); }
static const int8_t BRIEF[NCASE] = { V_c1, V_c2, V_c3, V_c4, V_c5, V_c6, V_c7, V_c8, V_c9, V_c10, V_x4, -1, -1, -1, -1 };
/* the story: stage 1 = the talk in the office, 2..11 = files 1..10, 12 = talk, 13 = the same second, 14 = they meet, 15 = the last talk, 16 = open end, 17 = file 0, 18 = too late?, 19 = everything seen */
static void go_stage(void)
{
    replaying = 0;
    if (G.stage == 1) { talk_begin(SC_OFFICE, AF_CASE); say(V_i1, 0); say(V_i2, 1); say(V_i3, 2); say(V_i4, 1); talk_place(); }
    else if (G.stage >= 2 && G.stage <= 11) { G.maxc = G.stage - 2 > G.maxc ? G.stage - 2 : G.maxc; if (G.stage == 10 && !(G.btns & 0x4000)) { G.btns |= 0x4000; talk_begin(SC_OFFICE, AF_STAY); say(V_m1, 1); talk_place(); } else open_case(G.stage - 2); }
    else if (G.stage == 12) { talk_begin(SC_OFFICE, AF_CASE); say(V_x1, 0); say(V_x2, 3); say(V_x3, 1); say(V_x4, 2); talk_place(); }
    else if (G.stage == 13) { G.maxc = 10; open_case(10); }
    else if (G.stage == 14) { talk_begin(SC_MEET, AF_CASE); say(V_a1, 0); say(V_p1, 1); say(V_a2, 0); say(V_p2, 1); say(V_x5, 2); say(V_x6, 2); talk_place(); }
    else if (G.stage == 15) { talk_begin(SC_OFFICE, AF_CASE); say(V_z1, 3); say(V_z2, 1); talk_place(); }
    else if (G.stage == 16) { G.maxc = 11; open_case(11); }
    else if (G.stage == 17) { talk_begin(SC_WINTER, AF_CASE); say(V_y1, 0); talk_place(); }
    else if (G.stage == 18) { talk_begin(SC_LATE, AF_CREDITS); say(V_o1, 0); say(V_z3, 1); talk_place(); }
    else { mode = M_FILES; pmode = M_TITLE; mt = 0; page = 0; menu_i = 0; set_song(SG_OFFICE, 104, .6f); }
    save_state();
}
static int main_case(void) { return G.stage >= 2 && G.stage <= 11 ? G.stage - 2 : G.stage == 13 ? 10 : G.stage == 16 ? 11 : -1; }
static void advance(void) { G.stage++; go_stage(); }
static void enter_title(void);
/* ---- letting go ---- */
static void evtext(const Ev *e, char *o, int n)
{
    const Ent *a = &B.e[(int)e->a], *b = e->b >= 0 ? &B.e[(int)e->b] : 0; char A_[48], B_[48];
#define NM(E, O) snprintf(O, sizeof O, "%s", (E) ? (E)->t == E_MAN ? WH[(int)(E)->var].n : (E)->who ? (E)->who : IT_N[(E)->t < I_LAST ? (int)(E)->t : 0] : "")
    { char *q; NM(a, A_); NM(b, B_); if ((q = strchr(A_, ','))) *q = 0; if ((q = strchr(B_, ','))) *q = 0; }
    switch (e->k) {
    case V_HIT: snprintf(o, n, "%s hits %s.", A_, B_); break; case V_BREAK: snprintf(o, n, "%s breaks.", A_); break; case V_BUMP: snprintf(o, n, "%s bumps into %s.", A_, B_); break;
    case V_SPLASH: snprintf(o, n, "%s falls into the water.", A_); break; case V_HOLE: snprintf(o, n, "%s falls into the hole.", A_); break; case V_CRASH: if (b && b->t > I_LAST) snprintf(o, n, "%s hits %s.", A_, B_); else snprintf(o, n, "%s hits something hard.", A_); break; default: o[0] = 0; }
    if (o[0] >= 'a' && o[0] <= 'z') o[0] -= 32;
}
static void ev_sound(const Ev *e)
{
    float x = e->x + .5f, y = e->y + .5f, z = inb(&B, e->x, e->y) ? hgt(&B, e->x, e->y) : 0; int k;
    switch (e->k) {
    case V_HIT: sweep(300, 90, .25f, .5f, 1); hiss(.4f, .15f, .5f, 0); pop("bonk", x, y, z, RED); for (k = 0; k < 3; k++) sfx(1500 + k * 300, .1f, .5f, 1.41f, 1); break;
    case V_BREAK: hiss(.7f, .5f, .9f, .6f); for (k = 0; k < 4; k++) sfx(1900 + 530 * k, .12f, .25f, 1.37f, 5); pop("crash", x, y, z, RED); break;
    case V_BUMP: sweep(240, 120, .2f, .5f, 1); hiss(.35f, .3f, .4f, 0); pop("oh!", x, y, z, B.need == 1 ? GOLD : RED); break;
    case V_SMASH: hiss(.6f, .35f, .8f, .4f); sfx(700, .2f, .12f, 1.7f, 4); pop("smash", x, y, z, CREAM); break;
    case V_SOFT: hiss(.35f, .3f, .12f, 0); sfx(150, .35f, .2f, 1, 1); pop("fff", x, y, z, MINT); break;
    case V_CATCH: hiss(.35f, .35f, .2f, 0); pop("puff", x, y, z, MINT); break;
    case V_BOUNCE: sweep(170, 620, .35f, .4f, 1); pop("boing", x, y, z, MINT); break;
    case V_JUMP: sweep(320, 760, .2f, .3f, 0); pop("hop", x, y, z, MINT); break;
    case V_SLIP: sweep(1300, 500, .45f, .22f, 0); pop("whoops", x, y, z, MINT); break;
    case V_EAT: sweep(520, 260, .12f, .3f, 1); pop("yum", x, y, z, MINT); break;
    case V_KNOCK: sfx(260, .32f, .12f, 1.5f, 2.5f); hiss(.12f, .06f, .5f, 0); pop("tok", x, y, z, CREAM); break;
    case V_TURN: if (B.e[(int)e->a].t == E_DOG) sweep(420, 700, .12f, .35f, 1); else sfx(420, .25f, .1f, 1.5f, 2); break;
    case V_CRASH: sfx(180, .4f, .2f, 1.3f, 3); hiss(.35f, .2f, .5f, 0); pop("tok", x, y, z, e->bad ? RED : CREAM); break;
    case V_SPLASH: case V_HOLE: hiss(.5f, .6f, .35f, .2f); sweep(500, 180, .3f, .2f, 0); pop("splash", x, y, z, e->bad ? RED : CREAM); break;
    default: break; }
}
static void start_run(void)
{
    mirror_items(); sim(&B, &R, 1); runok = R.ok; runT = 0; runV = 0; rew = 0; evi = 0; slow_ = 0; capT = 0; capS[0] = 0; mode = M_RUN; mt = 0; joy = 0; G.runs++; whyon = 0; toastT = 0;
    set_song(SG_RUN, 168, 1); ambience(CS[G.cs].th, 1); hiss(.35f, .7f, .06f, 0); sweep(120, 520, .5f, .22f, 0); { int i; for (i = 0; i < B.n; i++) if (B.e[i].t == E_CART || B.e[i].t == E_BALL) A.roll = .5f; }
}
static float lastev(void) { int i; float t = 0; for (i = 0; i < R.nev; i++) t = maxf(t, R.ev[i].t); return t; }
static void run_focus(float *fx, float *fy) { int i, n = 0; float x = 0, y = 0; for (i = 0; i < B.n; i++) { int t = B.e[i].t; if (t < I_LAST) continue; if (t == E_MAN && !(B.e[i].f & F_WALK)) continue; if (vx_[i] < 0 || vy_[i] < 0 || vx_[i] > B.w || vy_[i] > B.h) continue; x += vx_[i]; y += vy_[i]; n++; } *fx = n ? x / n : B.w / 2.f; *fy = n ? y / n : B.h / 2.f; }
static void draw_world(float tt, int live, int you, float shaft)
{
    nD = 0; noshadow = 0; curfl = 0; draw_ents(tt, live); if (you) draw_you(); deco_moving(decos, 14);
    if (you) { V3 p = proj(vadd(youP, v3(0, 0, .5f))); lens.x = p.x; lens.y = p.y; } compose(); if (you) item_lines(INK); air_draw(TM[curth].air); deco_glow(decos, 14); if (shaft > 0) shafts(shaft);
}
static void run_frame(float dt)
{
    float last = lastev(), spd, endT; int i; char b[96]; (void)i;
    endT = runok ? minf(R.nt, maxf(last + 5, 9)) : minf(R.nt, maxf(last + (B.need == 1 && !R.bad ? 4 : 1.5f), 5));
    frz = rew > 0 ? frz : maxf(0, frz - dt * 2.2f); lens.r = 30 + (1 - frz) * 300;
    if (rew <= 0) {
        spd = (btn[B_A] ? 9.f : 3.5f) * cl01(mt * 2.2f); if (!runok) { float d = 99; for (i = 0; i < R.nev; i++) if (R.ev[i].bad) { d = R.ev[i].t - runT; break; } if (d > 0 && d < 1.3f && !btn[B_A]) spd *= .45f; }     /* a breath before the blow */
        runT += dt * spd; wt += dt * .24f * spd; while (evi < R.nev && R.ev[evi].t <= runT + .05f) { ev_sound(&R.ev[evi]); if (R.ev[evi].bad && !capS[0]) { evtext(&R.ev[evi], capS, sizeof capS); capT = 0; } evi++; }
        if (runT >= endT) { if (runok) { mode = M_WIN; mt = 0; joy = 1; A.roll = 0; flash = .10f; runT = endT; sfx(130, .5f, .5f, 1, 3); hiss(.5f, .25f, .3f, 0); } else { rew = .001f; mt = 0; A.roll = 0; if (!capS[0]) snprintf(capS, sizeof capS, "%s", B.need == 1 ? "They do not meet. Nothing happens." : "Not good."); } }
    } else { rew += dt; if (rew > (btn[B_A] ? .5f : 1.7f)) { if (A.song != SG_NONE) { set_song(SG_NONE, 60, 0); sweep(700, 130, 1.f, .22f, 0); } runT = maxf(0, runT - dt * maxf(9, endT / 1.0f)); wt -= dt * 2; frz = minf(1, frz + dt * 1.5f); if (runT <= 0) { mode = M_PLAY; mt = 0; frz = 1; lens.r = 46; set_song(SG_STILL, 66, .9f); ambience(CS[G.cs].th, 0); fails_here++; if (G.helpl < 1) G.helpl = 1; if (fails_here >= 4 && G.helpl < 2) { G.helpl = 2; toast("Help is on", "The line at the bottom now shows every step.", 4); } save_state(); } } }
    { float fx, fy, k = minf(1, dt * 2.6f), S = rew > 1.6f ? 24 : B.need == 1 ? 25 : 28.5f, w_ = B.need == 1 ? .2f : .5f; run_focus(&fx, &fy); if (rew > 1.6f || R.nt == 0) { fx = B.w * .5f; fy = B.h * .5f; } cam.tx += (mixf(B.w * .5f, fx, w_) - cam.tx) * k; cam.ty += (mixf(B.h * .5f, fy, w_) - cam.ty) * k; cam.S += (S - cam.S) * k; cam.yaw += (yawT + (rew > 1.6f ? 0 : .16f * sn(mt * .5f)) - cam.yaw) * k; cam.pitch += ((rew > 1.6f ? .66f : .58f) - cam.pitch) * k; if (mode == M_PLAY) { cam.yaw = yawT; set_cam(); } static_layer(); }
    draw_world(runT, 1, (rew <= 0 && mt < .35f) || rew > 1.9f, .5f * (1 - frz)); light_apply(flash); tilt_shift(.7f); draw_pops(dt);
    if (mode == M_RUN && capS[0]) { capT += dt; shade_box(196, 240, INK, .66f); wrap(0, capS, 10, 199, 220, 18, 999, CREAM, minf(1, capT * 4), 1); if (rew > .6f) text(2, 10, 222, "Time goes back. Try something else.", MINT, minf(1, (rew - .6f) * 4), 0); }
    else if (mode == M_RUN && mt > 1.f && runT > 2) { snprintf(b, sizeof b, "hold A: faster"); text(2, 236 - tw(2, b, 0), 222, b, CREAM, .6f, 0); }
}
static void stamp(const char *s, float t, int y, u32 c)                           /* a big word that comes down like a rubber stamp */
{
    int f = 3, w = tw(f, s, 0); float k = t < .12f ? t / .12f : 1, o = t < .12f ? (1 - k) * -26 : t < .2f ? (t - .12f) * 24 : t < .3f ? (.3f - t) * 18 : 0; if (t <= 0) return; if (w > 234) { f = 1; w = tw(1, s, 0); } text(f, 120 - w / 2, y + (int)o, s, c, k, 0);
}
static void win_frame(float dt)
{
    float k = minf(1, dt * 1.6f); const Case *c = &CS[G.cs]; int l; wt += dt * .8f; frz = 0; lens.r = 900; cam.yaw += dt * .06f; cam.S += (26 - cam.S) * k; cam.pitch += (.52f - cam.pitch) * k; static_layer(); runT = minf(runT + dt * 3, R.nt);
    draw_world(runT, 1, 0, .5f); light_apply(flash); tilt_shift(1); draw_pops(dt);
    if (B.need != 1) { shade_box(0, 62, INK, .35f * minf(1, mt * 4)); stamp("Almost.", mt - .05f, 0, CREAM); }
    if (mt > 1.f) { const char *w = c->win[0] ? c->win : "They bumped. Hard."; l = wrap(0, w, 10, 0, 220, 18, 999, CREAM, 1, 0); shade_box(236 - l * 18 - 22, 240, INK, .7f); wrap(0, w, 10, 236 - l * 18 - 20, 220, 18, (int)((mt - 1) * 45), CREAM, 1, 1); if (mt > 1.8f) { button(10, 222, "A", MINT); text(2, 30, 221, G.stage >= 19 || replaying ? "back to the files" : "next", MINT, 1, 0); } }
    if (mt > 1.3f && (pressed[B_A] || pressed[B_START])) { G.done |= 1 << G.cs; joy = 0; if (replaying) { replaying = 0; mode = M_FILES; pmode = M_TITLE; mt = 0; fade = 1; set_song(SG_OFFICE, 104, .6f); save_state(); } else advance(); }
}
/* ---- walking in the frozen second ---- */
static void do_help(void) { whyon = G.helpl < 2 && G.guide < 2 ? 1 : 2; sfx(780, .15f, .4f, 2, .6f); }      /* first a hint; ask again and every step is shown */
static void play(float dt)
{
    int i, d = -1, w, k; const Case *c = &CS[G.cs]; stepA = minf(1, stepA + dt / .15f); toastT -= dt;
    if (whyon) { if (whyon == 1 && pressed[B_Y]) { whyon = 2; G.helpl = 2; sfx(980, .15f, .4f, 2, .6f); save_state(); } else if (pressed[B_A] || pressed[B_B] || pressed[B_Y] || pressed[B_X]) whyon = 0; return; }
    if (stepA >= 1) {
        if (btn[B_RIGHT]) d = G.quad; else if (btn[B_DOWN]) d = G.quad + 1; else if (btn[B_LEFT]) d = G.quad + 2; else if (btn[B_UP]) d = G.quad + 3;
        if (d >= 0) { d &= 3; face_ = d; if (!blocked(G.px + DX[d], G.py + DY[d], &w)) { fromx = G.px; fromy = G.py; G.px += DX[d]; G.py += DY[d]; stepA = 0; look = -1; sfx(1500 + 200 * ((G.px + G.py) & 1), .035f, .04f, 1.4f, .8f);
                if (c->bx == G.px && c->by == G.py && !(G.btns >> G.cs & 1)) { int first = !(G.btns & 0x3ff); G.btns |= 1 << G.cs; for (k = 0; k < 3; k++) sfx(1174 + 390 * k, .14f, 1.6f, 2, .4f); if (first) { vox(V_b1); toast("A green button!", VO[V_b1].t, 7); } else { char b[120]; snprintf(b, sizeof b, "%s", NOTE_[G.cs]); toast("A green button! Note:", b, 7); } save_state(); } }
            else { look = w; } } }
    i = item_here(); k = fall_here();
    if (pressed[B_A]) {
        if (G.carry >= 0) { int r = can_put(&B, G.carry, G.px, G.py); if (r == 1) { G.it[G.carry][0] = G.px; G.it[G.carry][1] = G.py; sfx(190, .35f, .12f, 1.4f, 2); hiss(.12f, .08f, .3f, 0); G.carry = -1; bdirty = 1; mirror_items(); save_state(); if (touches() > c->K) toast("One thing too many", "Press Fn to put all things back, or carry one back yourself.", 4); } else { toast("Not here", r == -1 ? "Too close to a person. They would feel it. Keep one tile away." : r == -2 ? "It would sink. Only a plank goes on water." : "Something is already here.", 3); sfx(140, .3f, .15f, 1.1f, 2); } }
        else if (look >= 0) { if (B.e[look].say) { char h[60]; snprintf(h, sizeof h, "%s%s", B.e[look].t == E_MAN ? WH[(int)B.e[look].var].n : B.e[look].who, B.e[look].t == E_MAN || B.e[look].t == E_DOG ? " thinks:" : ""); if (h[0] >= 'a' && h[0] <= 'z') h[0] -= 32; toast(h, B.e[look].say, 6); if (!(G.think[G.cs] >> look & 1)) { G.think[G.cs] |= 1 << look; save_state(); } sfx(880, .08f, .7f, 2, .5f); sfx(1174, .06f, .9f, 2, .5f); } else if (B.e[look].who) toast("You see", B.e[look].who, 3); }
        else if (i >= 0) { if (B.e[i].f & F_FIX) { toast("Too heavy", "You cannot lift this one. But you can turn it with B.", 3); sfx(140, .3f, .15f, 1.1f, 2); } else { G.carry = i; bdirty = 1; toastT = 0; sfx(330, .25f, .1f, 1.5f, 2); sfx(495, .15f, .15f, 1.5f, 1); } }
        else if (k >= 0) { char h[60]; snprintf(h, sizeof h, "Above you: %s", B.e[k].who); toast(h, B.e[k].say, 6); if (!(G.think[G.cs] >> k & 1)) { G.think[G.cs] |= 1 << k; save_state(); } sfx(880, .08f, .7f, 2, .5f); }
    }
    if (pressed[B_B]) { int t = G.carry >= 0 ? G.carry : i; if (t >= 0 && has_dir(B.e[t].t)) { G.it[t][2] = (G.it[t][2] + 1) & 3; if (B.e[t].t == I_WEDGE) G.it[t][2] &= 1; bdirty = 1; mirror_items(); sfx(620, .2f, .07f, 1.5f, 3); sfx(930, .1f, .07f, 1.5f, 2); if (G.carry < 0) save_state(); } }
    if (pressed[B_FN]) { put_back(); bdirty = 1; toast("Everything is back", "All things are in their first place again.", 2); sweep(600, 200, .3f, .2f, 0); save_state(); }
    if (pressed[B_Y]) { do_help(); return; }
    if (pressed[B_L] || pressed[B_R]) { G.quad = (G.quad + (pressed[B_L] ? 1 : 3)) & 3; yawT = .42f + G.quad * 1.5707963f; while (yawT - cam.yaw > 3.2f) cam.yaw += 6.2831853f; while (yawT - cam.yaw < -3.2f) cam.yaw -= 6.2831853f; build_static(curth, &B0, decos, 14, G.quad); hiss(.12f, .3f, .15f, 0); }
    if (pressed[B_START]) { mode = M_FILES; pmode = M_PLAY; mt = 0; menu_i = G.cs; page = 0; save_state(); return; }
    if (pressed[B_MENU]) { mode = M_PAUSE; pmode = M_PLAY; menu_i = 0; confirm = 0; mt = 0; save_state(); return; }
    if (pressed[B_X]) { if (G.carry >= 0) { toast("First put it down", "You still carry something. Press A to put it down.", 3); sfx(140, .3f, .15f, 1.1f, 2); } else if (touches() > c->K) { char b[100]; snprintf(b, sizeof b, "You moved %d things. This file allows %d. Press Fn to put all back.", touches(), c->K); toast("Too many moves", b, 4); sfx(140, .3f, .15f, 1.1f, 2); } else { save_state(); start_run(); } }
}
static void play_draw(float dt)
{
    static float oyaw = -99, oS; const Case *c = &CS[G.cs]; Next n; int i, d, bob; frz = 1; lens.r = 46; set_cam(); if (absf(yawT - cam.yaw) > .004f) cam.yaw += (yawT - cam.yaw) * minf(1, dt * 7); else cam.yaw = yawT;
    if (cam.yaw != oyaw || cam.S != oS || mt < .1f) { static_layer(); oyaw = cam.yaw; oS = cam.S; } cam_set();
    look_ahead(); draw_world(0, 0, 1, 0); next_step(&n);
    /* signs on the floor: where dangerous things go, where falling things land */
    for (i = 0; i < B.n; i++) { const Ent *e = &B.e[i]; float q = rt * .8f + i * .2f; q -= fli(q); if (e->t == E_BALL || e->t == E_CART || e->t == E_DOG) { int k; for (k = 1; k <= 3; k++) { int X = e->x + DX[(int)e->d] * k, Y = e->y + DY[(int)e->d] * k; if (!inb(&B, X, Y) || solidc(&B, X, Y)) break; ground_chev(X + .5f, Y + .5f, hgt(&B, X, Y), e->d, INK, .5f, 1.15f); ground_chev(X + .5f, Y + .5f, hgt(&B, X, Y), e->d, C(0xff5040), absf(q * 4 - k) < .8f ? 1 : .72f, .9f); } } else if (e->t == E_MAN && e->f & F_WALK) { int X = e->x + DX[(int)e->d], Y = e->y + DY[(int)e->d]; if (inb(&B, X, Y) && !solidc(&B, X, Y)) ground_chev(X + .5f, Y + .5f, hgt(&B, X, Y), e->d, CREAM, .5f, .6f); } else if (e->t == E_FALL) { float z = topz(e->x, e->y); V3 a, b; int k; ground_ring(e->x + .5f, e->y + .5f, z, .42f, RED, .9f); ground_ring(e->x + .5f, e->y + .5f, z, .42f * (1 - q), RED, .6f); a = proj(v3(e->x + .5f, e->y + .5f, z)); b = proj(v3(e->x + .5f, e->y + .5f, z + (e->z - z) * .62f)); for (k = 0; k < 14; k++) { float t = (k + q) / 14; px((int)mixf(a.x, b.x, t), (int)mixf(a.y, b.y, t), RED, .55f); } } }
    /* what the thing in your hands, or under your feet, does */
    i = G.carry >= 0 ? G.carry : item_here(); if (i >= 0) { int t = B.e[i].t, dd = G.it[i][2], m; float q = rt * 1.2f; q -= fli(q); if (t == I_FAN || t == I_TRAMP || t == I_RAMP) for (m = 1; m <= (t == I_RAMP ? 2 : 3); m++) { int X = G.px + DX[dd] * m, Y = G.py + DY[dd] * m; if (!inb(&B, X, Y) || solidc(&B, X, Y)) break; if (t != I_FAN && m == (t == I_RAMP ? 2 : 3)) ground_ring(X + .5f, Y + .5f, topz(X, Y), .36f, MINT, .9f); else ground_chev(X + .5f, Y + .5f, hgt(&B, X, Y), dd, MINT, .35f + .3f * (absf(q * 3 - m) < .6f), .5f); } if (t == I_WEDGE) { ground_chev(G.px + .5f - .8f, G.py + .5f, hgt(&B, G.px, G.py), 0, MINT, .6f, .45f); ground_chev(G.px + .5f, G.py + .5f + (dd & 1 ? .8f : -.8f), hgt(&B, G.px, G.py), dd & 1 ? 1 : 3, MINT, .6f, .45f); } }
    ground_ring(fxp, fyp, youP.z, .40f, CREAM, .55f);
    /* the way to go */
    if (G.guide && n.act == 0) { int x = G.px, y = G.py, k; float q = rt * 1.6f; bfs(n.x, n.y); for (k = 0; k < 14 && (x != n.x || y != n.y); k++) { int w, b = -1; for (d = 0; d < 4; d++) { int X = x + DX[d], Y = y + DY[d]; if (inb(&B, X, Y) && !blocked(X, Y, &w) && bdist[Y][X] < bdist[y][x]) { b = d; break; } } if (b < 0) break; x += DX[b]; y += DY[b]; if (x != n.x || y != n.y) ground_chev(x + .5f, y + .5f, topz(x, y), b, MINT, .55f + .4f * (((int)q - k) % 3 == 0), .6f); } ground_ring(n.x + .5f, n.y + .5f, topz(n.x, n.y), .46f, MINT, 1); ground_ring(n.x + .5f, n.y + .5f, topz(n.x, n.y), .40f, MINT, .8f); }
    { V3 p = proj(vadd(youP, v3(0, 0, .55f))); glow(p.x, p.y, 44, C(0xffd890), .26f); }
    if (c->bx >= 0 && !(G.btns >> G.cs & 1)) { V3 p = proj(v3(c->bx + .5f, c->by + .5f, hgt(&B, c->bx, c->by) + .12f)); if (seen(p, .1f)) { float s = .5f + .5f * sn(rt * 3); disc(p.x, p.y, 2.6f, C(0x30b070), 1); disc(p.x - .6f, p.y - .6f, 1.1f, C(0xb0ffd8), 1); px((int)p.x, (int)p.y - 4, C(0xffffff), s); px((int)p.x, (int)p.y + 4, C(0xffffff), s); px((int)p.x - 4, (int)p.y, C(0xffffff), s); px((int)p.x + 4, (int)p.y, C(0xffffff), s); glow(p.x, p.y, 14, C(0x60ffb0), .5f + .4f * s); } }
    light_apply(flash); tilt_shift(.35f);
    /* marks over heads */
    bob = (int)(sn(rt * 4) * 1.6f); if (G.guide && n.act == 0) { V3 p = proj(v3(n.x + .5f, n.y + .5f, topz(n.x, n.y) + 1.f)); tri(p.x - 6, p.y - 8 + bob, p.x + 6, p.y - 8 + bob, p.x, p.y + bob, INK, .8f); tri(p.x - 4, p.y - 7 + bob, p.x + 4, p.y - 7 + bob, p.x, p.y - 2 + bob, MINT, 1); }
    for (i = 0; i < B.n; i++) if (B.e[i].t == E_BALL || B.e[i].t == E_CART || B.e[i].t == E_DOG || B.e[i].t == E_FALL) { V3 p = proj(v3(B.e[i].x + .5f, B.e[i].y + .5f, B.e[i].t == E_FALL ? B.e[i].z * .62f + 1.05f : hgt(&B, B.e[i].x, B.e[i].y) + 1.f)); float yy = maxf(p.y, 26) + sn(rt * 5 + i) * 1.4f; disc(p.x, yy, 5.6f, INK, .85f); disc(p.x, yy, 4.6f, C(0xff5040), 1); rect(p.x - 1, yy - 3, 2, 3.4f, CREAM, 1); rect(p.x - 1, yy + 1.4f, 2, 1.6f, CREAM, 1); }
    for (i = 0; i < B.n; i++) if (B.e[i].t > I_LAST && B.e[i].say && !(G.think[G.cs] >> i & 1) && B.e[i].t == E_MAN) { V3 p = proj(v3(B.e[i].x + .5f, B.e[i].y + .5f, hgt(&B, B.e[i].x, B.e[i].y) + (B.e[i].var == W_PIM ? 1.25f : 1.75f))); int k; for (k = -1; k < 2; k++) disc(p.x + k * 4, p.y + 1, 1.3f, CREAM, .5f + .4f * sn(rt * 3 - k)); }
    /* top line: file, moves, what you hold */
    { char b[80]; int t = touches(), x = 6; text(2, 6, 1, c->file, CREAM, .9f, 0); x = 236 - c->K * 11; if (t > c->K) { snprintf(b, sizeof b, "%d of %d", t, c->K); text(2, 236 - tw(2, b, 0), 1, b, RED, 1, 0); } else { for (i = 0; i < c->K; i++) { if (i < c->K - t) { disc(x + 5 + i * 11, 9, 4, INK, .8f); disc(x + 5 + i * 11, 9, 3.2f, GOLD, 1); } else ring(x + 5 + i * 11, 9, 3.2f, 1.2f, CREAM, .7f); } text(2, x - 4 - tw(2, "moves", 0), 1, "moves", CREAM, .9f, 0); } }
    i = G.carry >= 0 ? G.carry : item_here(); if (toastT > 0) { int l = wrap(0, toastS, 0, 0, 216, 17, 999, 0, 1, 0), y = 20; paper(6, y, 234, y + 20 + l * 17 + 3); text(2, 12, y + 2, toastH, C(0xa03828), 1, 0); wrap(0, toastS, 12, y + 17, 216, 17, 999, PINK, 1, 1); }
    else if (i >= 0) { char h[40]; int l = wrap(2, IT_H[(int)B.e[i].t], 0, 0, 216, 14, 999, 0, 1, 0); shade_box(18, 18 + 17 + l * 14 + 2, INK, .62f); snprintf(h, sizeof h, "%s", IT_N[(int)B.e[i].t]); if (h[0] >= 'a') h[0] -= 32; text(0, 8, 17, h, GOLD, 1, 0); if (G.carry >= 0) text(2, 14 + tw(0, h, 0), 19, "(in your hands)", CREAM, .8f, 0); wrap(2, IT_H[(int)B.e[i].t], 8, 34, 222, 14, 999, CREAM, 1, 1); }
    else if (look >= 0 && B.e[look].say) { char h[70]; snprintf(h, sizeof h, "%s", B.e[look].t == E_MAN ? WH[(int)B.e[look].var].n : B.e[look].who); shade_box(18, 36, INK, .6f); button(8, 20, "A", GOLD); text(2, 28, 19, B.e[look].t == E_MAN || B.e[look].t == E_DOG ? "read the thought of" : "look at", CREAM, 1, 0); text(2, 32 + tw(2, B.e[look].t == E_MAN || B.e[look].t == E_DOG ? "read the thought of" : "look at", 0), 19, h, GOLD, 1, 0); }
    if (whyon) { char s[220]; int l1, l2, y; if (whyon == 1) snprintf(s, sizeof s, "Y: show me every step.   A: I try it myself."); else sentence(s, sizeof s); l1 = wrap(0, c->help, 0, 0, 220, 17, 999, 0, 1, 0); l2 = wrap(0, s, 0, 0, 220, 17, 999, 0, 1, 0); y = 236 - (l1 + l2) * 17 - 26; if (y < 2) y = 2; paper(3, y, 237, 239); text(2, 10, y + 3, whyon == 1 ? "A hint" : "What to do", C(0xa03828), 1, 0); wrap(0, c->help, 10, y + 17, 220, 17, 999, PINK, 1, 1); wrap(0, s, 10, y + 21 + l1 * 17, 220, 17, 999, C(0x1c6a54), 1, 1); return; }
    if (G.guide) { shade_box(202, 240, INK, .70f); text(0, 6, 202, c->goal, CREAM, 1, 0); tri(6, 225, 6, 235, 12, 230, MINT, 1); text(0, 17, 220, n.s, MINT, 1, 0); }
    else if (toastT <= 0) text(2, 236 - tw(2, "Y: what now?", 0), 223, "Y: what now?", CREAM, .6f, 0);
}
/* ---- a new file on the desk ---- */
static void card_frame(float dt)
{
    const Case *c = &CS[G.cs]; int vo = BRIEF[G.cs]; float t = mt, k = sst(.2f, 5.f, t); const char *br = vo >= 0 ? VO[vo].t : "The first file. My file. This time, do it wrong."; int l, i, h = -1; Rec q; static int nm = -1;
    if (mt <= dt + .001f || nm != G.cs) { nm = G.cs; if (vo >= 0) vox(vo); }
    if (c->brief) br = c->brief; if (G.cs == 10) br = "The same second. Now, please, be clumsy.";
    sim(&CS[G.cs].b, &q, 0); if (q.nev) for (i = 0; i < q.nev; i++) if (q.ev[i].bad) { h = q.ev[i].k == V_BREAK || q.ev[i].k == V_SPLASH || q.ev[i].b < 0 ? q.ev[i].a : q.ev[i].a; break; }
    { float hx = B.w / 2.f, hy = B.h / 2.f, hz = .75f; if (h >= 0) { hx = B.e[h].x + .5f; hy = B.e[h].y + .5f; if (B.e[h].t == E_FALL) hz = B.e[h].z * .62f; else hz = hgt(&B, B.e[h].x, B.e[h].y) + .5f; } cam.tx = mixf(hx, B.w * .5f, k); cam.ty = mixf(hy, B.h * .5f, k); cam.tz = mixf(hz, .75f, k); cam.S = mixf(66, camSx, k); cam.yaw = yawT - .9f * (1 - k); cam.pitch = mixf(.34f, .66f, k); cam.oy = 0; }
    frz = 1; lens.r = 0; static_layer(); nD = 0; draw_ents(0, 0); deco_moving(decos, 14); compose(); item_lines(INK); air_draw(TM[curth].air); deco_glow(decos, 14); light_apply(0); tilt_shift(1);
    { int x = (int)(-240 * (1 - sst(0, .5f, t))); paper(x + 8, 8, x + 232, 56); text(2, x + 16, 10, c->file, C(0xa03828), 1, 0); text(2, x + 226 - tw(2, "16:32:07", 0), 10, G.cs == 11 ? "15:10:40" : G.cs == 12 ? "12:01:33" : G.cs == 13 ? "02:15:59" : G.cs == 14 ? "10:47:20" : "16:32:07", C(0x806848), 1, 0); if (tw(1, c->title, 0) > 208) text(0, x + 16, 26, c->title, PINK, 1, 0); else text(1, x + 16, 22, c->title, PINK, 1, 0); }
    l = wrap(0, br, 0, 0, 220, 18, 999, 0, 1, 0); shade_box(236 - l * 18 - 6, 240, INK, .68f); wrap(0, br, 10, 236 - l * 18 - 4, 220, 18, (int)(t * 40), CREAM, 1, 1);
    if (t > .5f && (pressed[B_A] || pressed[B_START] || pressed[B_B] || pressed[B_X] || pressed[B_Y])) mt = 99;
    if ((t > 6.2f && !VX_.on) || t > 12) { vox_stop(); mode = M_PLAY; mt = 0; set_cam(); cam.yaw = yawT; look = -1; if (G.cs == 1 && !(G.btns & 0x3ff) && !replaying) toast("One more thing", "L and R turn the view. Small green things hide behind houses. Walk over them.", 8); }
}
/* ---- talking ---- */
static float bump_(float t) { return t < 0 ? 0 : t > 1 ? 0 : 4 * t * (1 - t); }
static void flying_cakes(float x, float y, float t) { int i; for (i = 0; i < 9; i++) { float a = i * .7f + .3f, q = t * .5f - i * .05f, r = .3f + .9f * minf(1, q) * (.4f + rnd(i, 7)), h; if (q < 0) continue; h = q < 1 ? .3f + 5.f * q * (1 - q) * (.6f + .6f * rnd(i, 8)) : .02f; model(x + cs(a) * r, y + sn(a) * r, h, a * 3 + (q < 1 ? t * 3 : 0), .55f); if (i % 3 == 0) cake(0, .7f, 2, 1); else blob3(0, 0, .08f, .17f, .15f, .10f, 6, i & 1 ? 0xf6b8c0 : 0xf8f0e4); } }
static void talk_scene(float dt)
{
    const Say *s = &say_[isay < nsay ? isay : nsay - 1]; float st = fli(rt * 12) / 12.f, k = minf(1, dt * 1.3f); int sh = s->shot, tk = VX_.on || sayc < strlen(s->t); float tx, ty, tz, S, yw, pt; static int osc = -1; static float jt; nD = 0; curfl = 0; noshadow = 0; wt += dt; jt = mt;
    if (scene_ == SC_OFFICE || scene_ == SC_LATE) {
        int late = scene_ == SC_LATE; float vyaw = late ? (sh ? .75f : .5f) : sh == 1 ? 2.0f : sh == 3 ? 1.45f : 1.35f;
        person(W_VANE, late ? 4.6f : 4.05f, late ? 3.6f : 1.75f, 0, vyaw + .06f * sn(rt * .7f), P_STAND, st, PR_NONE); if (!late) { person(W_YOU, 3.4f, 4.5f, 0, -1.25f, P_STAND, st, PR_LAMP); } else { person(W_YOU, 1.6f, 3.0f, 0, .2f, P_STAND, st, PR_LAMP); person(W_OLDT, 6.0f, 4.0f, 0, 3.0f, P_STAND, st, PR_CANE); }
        { static const float SH[4][6] = { { 3.9f, 3.0f, .9f, 34, .35f, .42f }, { 4.05f, 1.75f, 1.15f, 88, .62f, .16f }, { 3.9f, 2.6f, .85f, 46, -.35f, .34f }, { 4.05f, 1.75f, 1.12f, 74, .10f, .22f } }; const float *q = SH[late ? 0 : sh & 3]; tx = q[0]; ty = q[1]; tz = q[2]; S = q[3]; yw = q[4]; pt = q[5]; }
        if (late) { tx = sh ? 5.15f : 5.9f; ty = sh ? 3.6f : 3.9f; tz = sh ? 1.05f : .95f; S = sh ? 84 : 74; yw = sh ? .02f : .85f; pt = sh ? .12f : .16f; }
    } else if (scene_ == SC_MEET) {
        float bx = 2.5f, by = 1.6f; int up = isay >= 3; person(W_IDA, bx - .45f, by, 0, .25f, up ? P_STAND : P_OUCH, st, PR_NONE); person(W_ANTON, bx + .45f, by + .1f, 0, 2.9f, up ? P_STAND : P_OUCH, st + .4f, isay == 3 ? PR_LETTER : PR_NONE); flying_cakes(bx, by, mt * 1.4f); person(W_MAYOR, 5.5f, 2.6f, 0, 3.5f, P_JOY, st * 1.3f, PR_CANE); dog(5.4f, 1.4f, 0, 2, st, 1); person(W_FIG, 6.6f, 3.4f, 0, 3.4f, P_JOY, st * 1.2f + .3f, PR_BASKET); person(W_BLOOM, 6.0f, 5.0f, 0, 3.9f, P_JOY, st * 1.1f + .6f, PR_NONE); person(W_PIM, 5.4f, 4.2f, 0, 3.7f, P_JOY, st * 1.7f, PR_NONE); person(W_ODA, 7.4f, 4.6f, 0, 3.6f, P_JOY, st + .2f, PR_NONE); curfl = FL_ALIVE; person(W_YOU, 4.4f, 4.6f, 0, -2.2f, P_STAND, st, PR_LAMP); curfl = 0;
        tx = sh == 2 ? 4.0f : bx; ty = sh == 2 ? 2.8f : by; tz = sh == 2 ? .8f : .75f; S = sh == 2 ? 34 : 66; yw = sh == 0 ? .7f : sh == 1 ? .05f : .35f; pt = sh == 2 ? .5f : .26f; yw += sn(mt * .15f) * .2f;
    } else { float bx = 7.f, by = 2.5f; person(W_THEO, bx - .5f, by, 0, 0, sayT < 2 ? P_OUCH : P_STAND, st, PR_NONE); person(W_YOUNGV, bx + .5f, by, 0, 3.14f, sayT < 1.4f ? P_OUCH : P_STAND, st, PR_NONE); model(bx - .1f, by + .9f, .1f, .5f, 1); curfl = FL_ALIVE; person(W_YOU, 2.2f, 5.4f, 0, -.5f, P_STAND, st, PR_LAMP); curfl = 0; tx = bx; ty = by; tz = .7f; S = 58; yw = .3f + mt * .03f; pt = .24f; }
    if (osc != scene_ * 100 + isay || mt < .05f) { if (mt < .05f || sh != 99) { cam.tx = tx; cam.ty = ty; cam.tz = tz; cam.S = S * .93f; cam.yaw = yw - .12f; cam.pitch = pt; } osc = scene_ * 100 + isay; }
    cam.tx += (tx - cam.tx) * k; cam.ty += (ty - cam.ty) * k; cam.tz += (tz - cam.tz) * k; cam.S += (S - cam.S) * k * .4f; cam.yaw += (yw - cam.yaw) * k * .35f; cam.pitch += (pt - cam.pitch) * k; cam.oy = -8; static_layer(); frz = 0; lens.r = 0; deco_moving(decos, 14);
    /* the one who speaks moves a little, on twelve poses a second */
    (void)tk; (void)jt; compose(); air_draw(TM[curth].air); deco_glow(decos, 14); shafts(.4f); light_apply(0); tilt_shift(1); cam.oy = 0; (void)bump_;
}
static void talk_frame(float dt)
{
    const Say *s; int l; sayc += dt * 42; sayT += dt; if (mt <= dt + .001f) say_line(0); talk_scene(dt); if (isay >= nsay) return; s = &say_[isay];
    { char nm[40]; const char *q; int i; snprintf(nm, sizeof nm, "%s", WH[s->who].n); q = strchr(nm, ','); if (q) nm[q - nm] = 0; l = wrap(0, s->t, 0, 0, 218, 18, 999, 0, 1, 0); shade_box(236 - l * 18 - 22, 240, INK, .74f); i = 236 - l * 18 - 21; text(2, 11, i, nm, GOLD, 1, 0); wrap(0, s->t, 11, i + 15, 218, 18, (int)sayc, CREAM, 1, 1); if (sayc > strlen(s->t) && sn(rt * 6) > -.3f) tri(224, 230, 232, 230, 228, 235, MINT, 1); }
    if (pressed[B_A] || pressed[B_B] || pressed[B_START]) { if (sayc < strlen(s->t) && sayT < 6) sayc = 999; else if (isay + 1 < nsay) { sfx(990, .05f, .1f, 2, .2f); say_line(isay + 1); } else { vox_stop(); if (after_ == AF_CREDITS) { G.stage = 19; G.maxc = NCASE - 1; save_state(); mode = M_CREDITS; mt = 0; fade = 1; } else if (after_ == AF_STAY) { fade = 1; go_stage(); } else { fade = 1; advance(); } } }
}
/* ---- pages ---- */
static void back_(void) { int i; for (i = 0; i < W * H; i++) fb[i] = mixc(C(0x241838), C(0x3c2850), (i / W) / 240.f); }
static void how_frame(void)
{
    static const char *HD[4] = { "What is this?", "How to play", "The rules", "Buttons" }; int y, i; back_(); paper(6, 6, 234, 214); text(1, 16, 8, HD[page], PINK, 1, 0); { char b[12]; snprintf(b, sizeof b, "%d/4", page + 1); text(2, 224 - tw(2, b, 0), 12, b, C(0x806848), 1, 0); }
#define PW(S) (y += wrap(0, S, 16, y, 208, 17, 999, PINK, 1, 1) * 17 + 6)
    y = 42; if (page == 0) { PW("An accident begins: something falls, rolls or slips."); PW("Then the whole world stands still, for one second."); PW("Only you can walk. You work for the Department of Almost."); PW("Your goal: move one small thing, so that the accident almost happens. But not really."); }
    else if (page == 1) { PW("1. Press X. You see the accident. Then time goes back."); PW("2. You can move things in colour. Walk to one. Take it with A."); PW("3. Put it in a better place with A. Some things turn with B."); PW("4. Press X again. Did it help? If not, just try again."); }
    else if (page == 2) { PW("Gold dots show how many things you may move in this file."); PW("Never put a thing right next to a person. They would feel it."); PW("The green line at the bottom always tells the next step. Y tells you more, and shows the way."); PW("You cannot lose. You cannot get stuck."); }
    else { static const char *K[8][2] = { { "+", "walk" }, { "A", "take, put down, look" }, { "B", "turn a thing" }, { "X", "let time run" }, { "Y", "help: what to do" }, { "L R", "look from another side" }, { "Fn", "put all things back" }, { "Start", "files.  Menu: pause" } }; for (i = 0; i < 8; i++) { button(16, 42 + i * 20, K[i][0], i == 3 ? MINT : GOLD); text(0, 62, 39 + i * 20, K[i][1], PINK, 1, 0); } }
    button(14, 220, "A", MINT); text(0, 34, 217, page < 3 ? "next page" : !howp ? "start" : "back", CREAM, 1, 0);
    if (mt > .3f && (pressed[B_A] || pressed[B_RIGHT] || pressed[B_START])) { mt = 0; sfx(700, .08f, .1f, 2, .3f); if (page < 3) page++; else if (pressed[B_RIGHT]) ; else if (!howp) { G.stage = 1; go_stage(); } else { mode = M_PAUSE; page = 0; } }
    else if ((pressed[B_LEFT] || pressed[B_B]) && page > 0) { page--; } else if (pressed[B_B]) { if (howp) mode = M_PAUSE, mt = 0; else enter_title(); }
}
static void files_frame(void)
{
    int i, j, y, nb = 0; char b[90]; back_(); if (pressed[B_RIGHT] || pressed[B_LEFT] || pressed[B_L] || pressed[B_R]) { page ^= 1; sfx(700, .08f, .1f, 2, .3f); } for (i = 0; i < 10; i++) nb += G.btns >> i & 1;
    paper(5, 26, 235, 220); for (i = 0; i < 2; i++) { rect(8 + i * 112, page == i ? 5 : 9, 108, page == i ? 22 : 18, page == i ? C(0xf6ead0) : C(0xb8a080), 1); text(0, 62 + i * 112 - tw(0, i ? "Green buttons" : "Files", 0) / 2, page == i ? 6 : 9, i ? "Green buttons" : "Files", PINK, 1, 0); }
    if (!page) { int top, vis = 6; if (pressed[B_DOWN] && menu_i < G.maxc) menu_i++; if (pressed[B_UP] && menu_i > 0) menu_i--; if (menu_i > G.maxc) menu_i = G.maxc; top = clf(menu_i - 3, 0, maxf(0, G.maxc + 1 - vis));
        for (i = 0; i < vis && top + i <= G.maxc; i++) { int c = top + i, tot = 0, got = 0; for (j = 0; j < CS[c].b.n; j++) if (CS[c].b.e[j].say) { tot++; got += G.think[c] >> j & 1; } y = 31 + i * 31; if (c == menu_i) rect(8, y - 1, 224, 30, C(0xffd98c), 1); text(0, 14, y - 2, CS[c].title, PINK, 1, 0); snprintf(b, sizeof b, "%s   thoughts %d/%d", CS[c].file, got, tot); text(2, 14, y + 13, b, C(0x806848), 1, 0); if (CS[c].bx >= 0) { if (G.btns >> c & 1) disc(204, y + 21, 4, C(0x30b070), 1); else ring(204, y + 21, 3.5f, 1, C(0x806848), 1); } if (G.done >> c & 1) text(2, 224 - tw(2, "almost", 0), y, "almost", C(0xa03828), 1, 0); else text(2, 224 - tw(2, "open", 0), y, "open", C(0x1c6a54), 1, 0); }
        button(12, 222, "A", MINT); text(2, 32, 221, "open this file", CREAM, 1, 0); button(140, 222, "B", GOLD); text(2, 160, 221, "back", CREAM, 1, 0);
        if (pressed[B_A] && mt > .2f) { int c = menu_i; if (pmode == M_PLAY && c == G.cs) mode = M_PLAY, mt = 0; else { replaying = c != main_case(); pmode = M_PLAY; open_case(c); } return; } }
    else { snprintf(b, sizeof b, "%d of 10 found. Look behind things.", nb); text(2, 12, 28, b, C(0xa03828), 1, 0); if (pressed[B_DOWN]) menu_i = minf(9, menu_i + 1); if (pressed[B_UP]) menu_i = maxf(0, menu_i - 1); if (menu_i > 9) menu_i = 9;
        for (i = 0; i < 10; i++) { int X = 26 + i * 21; if (i == menu_i) disc(X, 57, 10, C(0xffd98c), 1); if (G.btns >> i & 1) { disc(X, 57, 7, C(0x1c7a50), 1); disc(X, 57, 5.5f, C(0x30b070), 1); disc(X - 1.6f, 57, .9f, PINK, 1); disc(X + 1.6f, 57, .9f, PINK, 1); } else ring(X, 57, 6, 1.1f, C(0xa89070), 1); }
        snprintf(b, sizeof b, "Button %d, %s", menu_i + 1, CS[menu_i].file); text(2, 14, 76, menu_i <= G.maxc ? b : "A file you do not know yet", C(0x806848), 1, 0); if (G.btns >> menu_i & 1) wrap(0, NOTE_[menu_i], 14, 94, 210, 18, 999, PINK, 1, 1); else if (menu_i <= G.maxc) { char q[120]; snprintf(q, sizeof q, "Not found. It lies %s.", CS[menu_i].bhint); wrap(0, q, 14, 94, 210, 18, 999, C(0x907858), 1, 1); }
        if (nb == 10) wrap(0, "All ten. The green coat is complete.", 14, 180, 210, 18, 999, C(0x1c6a54), 1, 1); button(12, 222, "B", GOLD); text(2, 32, 221, "back", CREAM, 1, 0); }
    if ((pressed[B_B] || pressed[B_START]) && mt > .2f) { if (pmode == M_PLAY && curcase == G.cs) { mode = M_PLAY; mt = 0; set_song(SG_STILL, 66, .9f); } else enter_title(); } if (pressed[B_MENU] && mt > .2f) { mode = M_PAUSE; menu_i = 0; mt = 0; }
}
#include "trailer.h"
static int ptop;
static void pause_frame(void)
{
    static const char *VN[4] = { "off", "soft", "normal", "loud" }, *GN[3] = { "off", "when I ask", "step by step" }; enum { P_GO, P_HOW, P_BACK, P_SND, P_VOX, P_GD, P_TITLE, P_QUIT, NP }; int i, y, x = 0; char b[60]; int act = pressed[B_A], lr = pressed[B_RIGHT] || pressed[B_A] ? 1 : pressed[B_LEFT] ? 3 : 0; (void)ptop; back_(); paper(14, 8, 226, 232); textc(1, 10, "Pause", PINK, 1, 0);
    if (pressed[B_DOWN]) menu_i = (menu_i + 1) % NP, confirm = 0; if (pressed[B_UP]) menu_i = (menu_i + NP - 1) % NP, confirm = 0;
    for (i = 0; i < NP; i++) { y = 46 + i * 22; switch (i) { case P_GO: snprintf(b, 60, "Continue"); break; case P_HOW: snprintf(b, 60, "How to play"); break; case P_BACK: snprintf(b, 60, "Put all things back"); break; case P_SND: snprintf(b, 60, "Sound:  < %s >", VN[G.vol]); break; case P_VOX: snprintf(b, 60, "Voices:  < %s >", VN[G.voice]); break; case P_GD: snprintf(b, 60, "Guide:  < %s >", GN[G.guide]); break; case P_TITLE: snprintf(b, 60, "Title screen"); break; default: snprintf(b, 60, "Save and quit"); } if (i == menu_i) rect(18, y - 1, 204, 21, C(0xffd98c), 1); textc(0, y, b, PINK, i == menu_i ? 1 : .8f, 0); }
    if (menu_i == P_SND && lr) { G.vol = (G.vol + lr) & 3; x = 1; } else if (menu_i == P_VOX && lr) { G.voice = (G.voice + lr) & 3; A.voice = G.voice; vox_stop(); vox(V_z3); x = 1; } else if (menu_i == P_GD && lr) { G.guide = lr == 1 ? (G.guide + 1) % 3 : (G.guide + 2) % 3; x = 1; }
    if (x) { sfx(784, .15f, .5f, 2, .4f); save_state(); return; }
    if (act && mt > .15f) { if (menu_i == P_GO) mode = pmode, mt = 1; else if (menu_i == P_HOW) { mode = M_HOW; page = 0; howp = 1; mt = 0; } else if (menu_i == P_BACK) { if (pmode == M_PLAY) { put_back(); bdirty = 1; } mode = pmode; mt = 1; save_state(); } else if (menu_i == P_TITLE) { save_state(); enter_title(); } else if (menu_i == P_QUIT) { save_state(); running = 0; } }
    else if ((pressed[B_B] || pressed[B_MENU] || pressed[B_START]) && mt > .15f) { mode = pmode; mt = 1; }
}
static void enter_title(void) { vox_stop(); mode = M_TITLE; mt = 0; menu_i = 0; confirm = 0; has_save = G.stage > 0; trailer_place(0); set_song(SG_STILL, 66, .9f); ambience(TH_STREET, 0); }
static void resume_game(void)
{
    if (G.stage == 0) { mode = M_HOW; page = 0; howp = 0; pmode = M_TITLE; mt = 0; return; }
    { int m = main_case(); if (m >= 0 && !replaying && m != G.cs) { go_stage(); return; } }
    if (main_case() >= 0 || replaying) { int q = G.cs; load_case(q, 0); mode = M_PLAY; pmode = M_PLAY; mt = 0; fade = 1; set_song(SG_STILL, 66, .9f); ambience(CS[q].th, 0); return; }
    go_stage();
}
static void title_frame(float dt)
{
    int i, n = has_save ? 4 : 2; static const char *I0[2] = { "New game", "Trailer" }, *I1[4] = { "Continue", "Files", "Trailer", "New game" }; float cyc = mt * .11f; cyc -= fli(cyc);
    title_scene(dt, cyc); { int y; for (y = 0; y < 74; y++) span(y, 0, 240, INK, .5f * (1 - y / 74.f)); for (y = 150; y < 240; y++) span(y, 0, 240, INK, .72f * sst(150, 176, y)); }
    text(3, 120 - tw(3, "Almost.", 0) / 2, 0, "Almost.", CREAM, 1, 0);
    if (pressed[B_DOWN]) menu_i = (menu_i + 1) % n, confirm = 0; if (pressed[B_UP]) menu_i = (menu_i + n - 1) % n, confirm = 0;
    for (i = 0; i < n; i++) { const char *s = has_save ? I1[i] : I0[i]; int y = (has_save ? 160 : 176) + i * 19; if (confirm && i == 3) s = "Sure? Press A again"; if (i == menu_i) { rect(120 - 78, y, 156, 18, GOLD, 1); text(0, 120 - tw(0, s, 0) / 2, y - 1, s, INK, 1, 0); } else textc(0, y - 1, s, CREAM, .85f, 0); }
    if (mt > .3f && (pressed[B_A] || pressed[B_START])) { int k = has_save ? menu_i : menu_i == 0 ? 3 : 2; sfx(587, .2f, 1.5f, 2, .4f); if (k == 0) resume_game(); else if (k == 1) { mode = M_FILES; pmode = M_TITLE; page = 0; mt = 0; menu_i = G.cs; } else if (k == 2) trailer_start(); else { if (has_save && !confirm) { confirm = 1; return; } defaults(); mode = M_HOW; page = 0; howp = 0; pmode = M_TITLE; mt = 0; } }
    if (pressed[B_MENU]) { mode = M_PAUSE; pmode = M_TITLE; menu_i = 0; mt = 0; }
}
static void credits_frame(float dt)
{
    static const char *L_[] = { "Almost.", "", "Made for Oleksiy", "for one morning in December", "", "Director Vane", "and a man with an umbrella", "", "Three new files are open now.", "And every old file, too.", "Look for thoughts", "and for green buttons.", "", "Thank you, clerk.", 0 }; int i; float y = 236 - mt * 17; title_scene(dt, .8f); shade_box(0, 240, INK, .45f); for (i = 0; L_[i]; i++) { int Y = (int)(y + i * 22 + (i > 0 ? 30 : 0)); if (Y > -60 && Y < 240) textc(i == 0 ? 3 : 0, Y, L_[i], i == 0 ? CREAM : GOLD, 1, 0); }
    set_song(SG_FINALE, 112, .8f); if ((mt > 2 && (pressed[B_A] || pressed[B_START] || pressed[B_B])) || mt > 36) { enter_title(); menu_i = 1; }
}
static uint16_t out[W * H]; static SDL_Surface *screen; static int scale = 1;
static void present(void)
{
    int y, x; if (SDL_MUSTLOCK(screen)) SDL_LockSurface(screen);
    for (y = 0; y < H * scale; y++) { uint16_t *r = (uint16_t *)((uint8_t *)screen->pixels + y * screen->pitch); const uint16_t *s = out + (y / scale) * W; if (scale == 1) memcpy(r, s, W * 2); else for (x = 0; x < W * scale; x++) r[x] = s[x / scale]; }
    if (SDL_MUSTLOCK(screen)) SDL_UnlockSurface(screen);
    SDL_Flip(screen);
}
static void frame(float dt)
{
    { static float av = .03f; av += (dt - av) * .06f; slowdev = av > .036f; } if (sl_skip) { cam = sl_want; sl_skip = 0; }
    rt += dt; mt += dt; if (rt > 6283.1853f) rt -= 6283.1853f; if (wt > 4000) wt -= 3000; flash = maxf(0, flash - dt * 1.2f); fade = maxf(0, fade - dt * 1.6f); A.master = G.vol == 0 ? 0 : G.vol == 1 ? .4f : G.vol == 2 ? .75f : 1.1f; A.voice = G.voice; if (G.vol == 0) vox_stop();
    switch (mode) {
    case M_TRAILER: trailer_frame(dt); break; case M_TITLE: title_frame(dt); break; case M_HOW: how_frame(); break; case M_TALK: talk_frame(dt); break; case M_CARD: card_frame(dt); break;
    case M_PLAY: play(dt); if (mode == M_PLAY) play_draw(dt); else if (mode == M_RUN) run_frame(dt * .1f); break; case M_RUN: run_frame(dt); break; case M_WIN: win_frame(dt); break; case M_FILES: files_frame(); break; case M_PAUSE: pause_frame(); break; default: credits_frame(dt); break; }
    if (fade > 0) { int i, a = (int)(minf(1, fade) * 256); for (i = 0; i < W * H; i++) fb[i] = mix(fb[i], INK, a); }
    to565(out);
}
static int in_game(void) { return G.stage > 0 && mode != M_TITLE && mode != M_TRAILER && !(mode == M_HOW && !howp); }
#ifdef TEST
#include "test.h"
#endif
static volatile sig_atomic_t lid; static char **g_argv; static void on_usr1(int s) { (void)s; lid = 1; }
static void quit_for_lid(void)
{
#ifdef FUNKEY
    if (system("powerdown handle")) { }
#endif
    save_state(); { char p[480]; FILE *f; snprintf(p, sizeof p, "%s/resume", sdir); if (in_game() && (f = fopen(p, "w"))) fclose(f); } SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
    execlp("instant_play", "instant_play", "save", g_argv[0], (char *)NULL); execlp("powerdown", "powerdown", "now", (char *)NULL);
#endif
    exit(0);
}
int main(int argc, char **argv)
{
    uint32_t last; int resumed = 0; g_argv = argv; (void)argc;
#ifdef FUNKEY
    { char c[64]; snprintf(c, sizeof c, "pid record %d", (int)getpid()); if (system(c)) { } } snprintf(sdir, sizeof sdir, "/mnt/FunKey/.%s", APP);
    if (getenv("AL_DIR")) snprintf(sdir, sizeof sdir, "%s", getenv("AL_DIR"));
#else
    scale = getenv("SDL_VIDEODRIVER") ? 1 : 3; snprintf(sdir, sizeof sdir, "%s", getenv("AL_DIR") ? getenv("AL_DIR") : ".almost");
#endif
    snprintf(spath, sizeof spath, "%s/save.txt", sdir); signal(SIGUSR1, on_usr1);
    sin_init(); noise_init(); vig_init(); ntab_init(); audio_init(); G.vol = 2; G.voice = 3; G.guide = 1; defaults();
#ifdef TEST
    return test_main(argc, argv);
#endif
    has_save = load_state(); { char p[480]; FILE *f; snprintf(p, sizeof p, "%s/resume", sdir); if ((f = fopen(p, "r"))) { fclose(f); remove(p); if (has_save) { resume_game(); resumed = 1; } } }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
#ifdef FUNKEY
    screen = SDL_SetVideoMode(240, 240, 16, SDL_HWSURFACE | SDL_DOUBLEBUF);
#else
    screen = SDL_SetVideoMode(240 * scale, 240 * scale, 16, SDL_SWSURFACE); SDL_WM_SetCaption("Almost", NULL);
#endif
    if (!screen) return 1;
    SDL_ShowCursor(SDL_DISABLE); if (!resumed) { if (!G.seen_trailer) trailer_start(); else enter_title(); }
    { SDL_AudioSpec w; memset(&w, 0, sizeof w); w.freq = SR; w.format = AUDIO_S16SYS; w.channels = 1; w.samples = 512; w.callback = audio_cb; if (SDL_OpenAudio(&w, NULL) == 0) SDL_PauseAudio(0); }
    last = SDL_GetTicks();
    { int maxf_ = getenv("AL_FRAMES") ? atoi(getenv("AL_FRAMES")) : 0, n = 0;
    while (running) {
        uint32_t now = SDL_GetTicks(); float dt = (now - last) * .001f; SDL_Event e; last = now; if (dt > .08f) dt = .08f; if (dt < .001f) dt = .001f; memset(pressed, 0, sizeof pressed);
        while (SDL_PollEvent(&e)) { if (e.type == SDL_QUIT) running = 0; else if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) { int b = key_to_btn(e.key.keysym.sym); if (b >= 0) { if (e.type == SDL_KEYDOWN && !btn[b]) pressed[b] = 1; btn[b] = e.type == SDL_KEYDOWN; } } }
        if (lid) quit_for_lid();
        frame(dt); present(); if (maxf_ && ++n >= maxf_) running = 0;
        { uint32_t sp_ = SDL_GetTicks() - now; if (sp_ < 30) SDL_Delay(30 - sp_); } } }
    save_state(); SDL_CloseAudio(); SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
#endif
    return 0;
}
