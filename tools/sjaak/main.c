/* SJAAK 1990 - for the FunKey S (SDL 1.2, 240x240).  An old computer that knows everything, does nothing, and has an opinion about every button. */
#include <SDL/SDL.h>
#include <signal.h>
#include <stdio.h>
#include <time.h>
#include <sys/stat.h>
#include <unistd.h>
#include "gfx.h"
#include "audio.h"
#include "face.h"
#define APP "sjaak1990"
enum { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_A, B_B, B_X, B_Y, B_L, B_R, B_START, B_FN, B_MENU, NBTN };
static int btn[NBTN], pressed[NBTN], running = 1; static char sdir[400], spath[460];
static const char *BN[NBTN] = { "UP", "DOWN", "LEFT", "RIGHT", "A", "B", "X", "Y", "L", "R", "START", "FN", "MENU" };
static int16_t map_[NBTN][3]; static int sw_a = -1, sw_b, rm_b, rm_w, rm_on, seq[8], seqn;       /* what he rewired: words per button, a swapped pair */
#include "gags.h"
u32 *hb_;
static const int BP[NBTN] = { P_UP, P_DOWN, P_LEFT, P_RIGHT, P_A, P_B, P_X, P_Y, P_L, P_R, P_START, P_FN, P_MENU };
static int key_to_btn(SDLKey k)
{
    switch (k) {
    case SDLK_u: case SDLK_UP: return B_UP; case SDLK_d: case SDLK_DOWN: return B_DOWN; case SDLK_l: case SDLK_LEFT: return B_LEFT; case SDLK_r: case SDLK_RIGHT: return B_RIGHT;
    case SDLK_a: return B_A; case SDLK_b: return B_B; case SDLK_x: return B_X; case SDLK_y: return B_Y; case SDLK_m: return B_L; case SDLK_n: return B_R;
    case SDLK_s: case SDLK_RETURN: return B_START; case SDLK_k: return B_FN; case SDLK_q: case SDLK_ESCAPE: return B_MENU; default: return -1; }
}
/* ---- brain ---- */
#include "era_t.h"
int run_n; static int gm, last_b = -1, hot, melt, pend = -1, idle_n; static float anger, since, mash, shake, tear, bpop = 9, flinch, blink = 2, after; static Face F = { 0, .2f, 0, 0, 1, -1, 0, 0, 0, 1 };
static int q_[14], qn, combo, rmc = 6, rmn; static int late, clean, fall_;                                  /* clean: closed politely in the real settings, so nobody was murdered */
static float ctime_; static u32 heard[32]; static int16_t lastp[NPOOL];                                  /* which lines of a pool were used, so all of them come by before one repeats */
static u32 seed = 1; static u32 rn(void) { seed = seed * 1664525u + 1013904223u; return seed >> 8; }
static int fresh_;                                                                   /* 1: the pool was used up, so this one he has said before */
static int pick(int pool)                                                            /* a line comes back only when all of its pool were used, and never twice in a row */
{
    int c[200], n = 0, i, k; fresh_ = 0; for (k = 0; k < 2 && !n; k++) { for (i = 0; i < NVOICE && n < 200; i++) if (VO[i].pool == pool && !((heard[i >> 5] >> (i & 31)) & 1)) c[n++] = i; if (!n) { fresh_ = 1; for (i = 0; i < NVOICE; i++) if (VO[i].pool == pool) heard[i >> 5] &= ~(1u << (i & 31)); } }
    if (n > 1) for (i = 0; i < n; i++) if (c[i] == cur || c[i] == lastp[pool] - 1) { c[i] = c[--n]; break; }
    i = c[rn() % n]; heard[i >> 5] |= 1u << (i & 31); lastp[pool] = i + 1; return i;
}
static int piece(int id) { int p = id < 0 ? -1 : VO[id].pool; return p == P_WORD || p == P_NAME || p == P_LINK; }
static void say(int id) { cur = id; g = 0; gdur = VO[id].len / 22050.f; if (!piece(id)) { if (!gm) tear = .18f; if (VO[id].pool != P_INTRO && VO[id].pool != P_GLUE) rm_on = 0; } if (VO[id].pool == P_WORD) { if (seqn == 8) { memmove(seq, seq + 1, sizeof seq - sizeof *seq); seqn--; } seq[seqn++] = id; } after = 0; late = VO[id].pool == P_WIFI || VO[id].pool == P_BT || id == V_bb4; if (late) { g = id == V_bb4 ? -2.6f : -1.5f; vox_stop(); } else vox(id); }
static void start_(int id) { qn = 0; pend = -1; say(id); }
static void then_(int id) { if (qn < 14) q_[qn++] = id; }
static int words(int b) { int n = 0; while (n < 3 && map_[b][n] >= 0) n++; return n; }
static void unmap(void) { memset(map_, -1, sizeof map_); sw_a = -1; }
static void announce(int b, int first)                                             /* glued together on the spot: intro + button + verb + word(s) */
{
    static const int NM[NBTN] = { V_nu, V_nd, V_nl, V_nr, V_na, V_nb, V_nx, V_ny, V_nm, V_nn, V_ns, V_nk, V_nq }; int i;
    rm_b = b; rm_w = map_[b][words(b) - 1]; start_(first); rm_on = 1; then_(NM[b]); then_(pick(P_LINK)); for (i = 0; i < words(b); i++) then_(map_[b][i]);
}
static void upd_go(void); static void roll(void); static void desk_go(int k);
static int rewire(int b)                                                             /* time for some practical comedy? */
{
    int i, n = 0, w, t; for (i = 0; i < NBTN; i++) n += words(i) > 0; rmn++;
    if (rmn % 9 == 4) { start_(pick(P_CAM)); return 1; }
    if (rmn % 11 == 6) { roll(); return 1; }
    if (rmn % 13 == 8) { upd_go(); return 1; }
    if (rmn % 4 == 2) { int l = pick(P_CAMZ); if (l == V_cz2) fly = 1; start_(l); return 1; }

    if (n >= 6) { unmap(); start_(V_rr); return 1; }
    if (n && rn() % 3 == 0) { t = rn() % NBTN; for (i = 0; i < NBTN && !(words(t) > 0 && words(t) < 3); i++) t = (t + 1) % NBTN; if (words(t) > 0 && words(t) < 3) { map_[t][words(t)] = pick(P_WORD); announce(t, V_rp); return 1; } }
    if (sw_a < 0 && rmn > 2 && rn() % 4 == 0) { sw_a = B_A + rn() % 4; sw_b = B_A + (sw_a - B_A + 1 + rn() % 3) % 4; start_(V_rs); return 1; }
    t = b; if (words(t) || rn() % 4 == 0) { t = rn() % NBTN; while (words(t) || t == B_START || (era && t <= B_A)) t = (t + 1) % NBTN; } if (t == B_START || (era && t <= B_A)) t = era ? (words(B_L) ? B_R : B_L) : words(B_A) ? B_L : B_A;
    w = rmn == 1 && presses < 40 ? V_wa : pick(P_WORD); map_[t][0] = w; announce(t, pick(P_INTRO)); return 1;
}
static int sav, savt_ = 2, desk, gbest[30];                                                          /* desk: his own system is on */
static int yns[5], awake;
static void save_state(void) { FILE *f; char t[480]; mkdir(sdir, 0755); snprintf(t, sizeof t, "%s.tmp", spath); if (!(f = fopen(t, "w"))) return; { int i; fprintf(f, "%d ", presses); for (i = 0; i < 8; i++) fprintf(f, "%u ", (unsigned)heard[i]); fputc('\n', f); } { int i; for (i = 0; i < NBTN * 3; i++) fprintf(f, "%d ", map_[i / 3][i % 3]); fprintf(f, "%d %d\n%d %d %d %d\n%d %d %d %u %u\n", sw_a, sw_b, eff, often, clean, savt_, era, ep, cyc, (unsigned)heard[8], (unsigned)heard[9]); { int k_; fprintf(f, "-6 "); for (k_ = 0; k_ < 30; k_++) fprintf(f, "%d ", gbest[k_]); for (k_ = 10; k_ < 32; k_++) fprintf(f, "%u ", (unsigned)heard[k_]); fprintf(f, "%ld %d %d %d", (long)time(NULL), cstep, dseen, toff); for (k_ = 0; k_ < 5; k_++) fprintf(f, " %d", yns[k_]); fprintf(f, " %d\n", awake); } } fflush(f); fsync(fileno(f)); fclose(f); rename(t, spath); }
static int load_state(void) { FILE *f = fopen(spath, "r"); unsigned a; int n; if (!f) return 0; if (fscanf(f, "%d", &n) == 1) { presses = n; for (n = 0; n < 8; n++) heard[n] = fscanf(f, "%u", &a) == 1 ? a : 0; for (n = 0; n < NBTN * 3; n++) { int v; if (fscanf(f, "%d", &v) != 1 || v < 0 || v >= NVOICE || VO[v].pool != P_WORD) v = -1; map_[n / 3][n % 3] = (int16_t)v; } { int v, w; if (fscanf(f, "%d %d", &v, &w) == 2 && v >= B_A && v <= B_Y && w >= B_A && w <= B_Y && v != w) { sw_a = v; sw_b = w; } if (fscanf(f, "%d %d", &v, &w) == 2 && v >= 0 && v <= 10 && w >= 0 && w <= 10) { eff = v; often = w; if (fscanf(f, "%d", &v) == 1) clean = v == 1; if (fscanf(f, "%d", &v) == 1 && v >= 0 && v < 6) savt_ = v; { int e_, p_, c_; unsigned h_, i_; if (fscanf(f, "%d %d %d %u %u", &e_, &p_, &c_, &h_, &i_) == 5 && e_ >= 0 && e_ < NERA && p_ >= 0 && c_ >= 0) { era = e_; ep = p_; cyc = c_; heard[8] = h_; heard[9] = i_; if (fscanf(f, "%d", &e_) == 1 && (e_ == -3 || e_ == -4 || e_ == -5 || e_ == -6)) { int ng = e_ == -3 ? 20 : 30, v5 = e_ < -4, v6 = e_ == -6; for (p_ = 0; p_ < ng; p_++) gbest[p_] = fscanf(f, "%d", &e_) == 1 && e_ > 0 ? e_ : 0; for (p_ = 10; p_ < (v6 ? 32 : v5 ? 24 : 15); p_++) if (fscanf(f, "%u", &h_) == 1) heard[p_] = h_; if (fscanf(f, "%ld %d %d %d", &lastt, &cstep, &dseen, &toff) != 4 || cstep < 0 || toff < -23 || toff > 23) lastt = cstep = dseen = toff = 0; if (v5) for (p_ = 0; p_ < 5; p_++) yns[p_] = fscanf(f, "%d", &e_) == 1 && e_ >= 0 && e_ < 3 ? e_ : 0; if (v6 && fscanf(f, "%d", &e_) == 1 && e_ >= 0 && e_ <= 17) awake = e_; if (!v6 && era) awake = 17; } else { if (era) era++; if (era >= NERA) era = NERA - 1; ep = 0; } }                      /* a save of 2.0 had no 3.1 */ } } } } fclose(f); return 1; }
static int ui, filt;
#include "era.h"
#include "saver.h"
#include "ui.h"
#include "life.h"
#include "quest.h"
#include "stage.h"
static int opt;
#include "home.h"
#include "desk.h"
static void tune(float a, float b)                                                  /* a cheeky little drum break of our own: kick, snare, toms, bell */
{
    static const struct { uint8_t s, k; } N[] = { { 0, 0 }, { 2, 1 }, { 3, 0 }, { 5, 0 }, { 6, 1 }, { 8, 2 }, { 9, 2 }, { 10, 3 }, { 11, 4 }, { 12, 0 }, { 13, 1 }, { 14, 5 } }; int i;
    for (i = 0; i < 12; i++) { float t = -2.5f + N[i].s * .165f; if (t >= a && t < b) switch (N[i].k) { case 0: blip(1, 150, .8f, .22f, -9); break; case 1: blip(2, 1, .4f, .16f, 0); blip(1, 260, .3f, .1f, -5); break; case 2: blip(1, 300, .6f, .2f, -4); break; case 3: blip(1, 230, .6f, .2f, -4); break; case 4: blip(1, 170, .7f, .25f, -4); break; default: blip(0, 880, .2f, .6f, 0); blip(0, 1318, .15f, .6f, 0); } }
}
static void disco(float a, float b)                                                /* four on the floor, our own bass line */
{
    static const uint8_t B[16] = { 45, 0, 57, 45, 0, 45, 57, 0, 41, 0, 53, 41, 43, 0, 55, 43 }; int i, i0 = fli(a / .1212f), i1 = fli(b / .1212f); float f = 27.5f;
    for (i = i0 + 1; i <= i1; i++) { int k = i & 15, n; if (k % 4 == 0) blip(1, 120, .5f, .16f, -8); if (k % 4 == 2) blip(2, 1, .10f, .05f, 0); if (k % 8 == 4) blip(2, 1, .2f, .12f, 0); if (B[k]) { f = 27.5f; for (n = B[k] - 21; n >= 12; n -= 12) f *= 2; while (n-- > 0) f *= 1.0594631f; blip(0, f * 2, .11f, .11f, 0); } }
}
static void press(int b)
{
    int b0 = b, talking = cur >= 0, p, i, pool = cur >= 0 ? VO[cur].pool : -1; if (b == sw_a) b = sw_b; else if (b == sw_b && sw_a >= 0) b = sw_a;
    presses++; since = 0; idle_n = 0; bpop = 0; flinch = 1; run_n = b == last_b ? run_n + 1 : 1; last_b = b; mash += 1; blip(0, 300 + b * 45, .12f, .06f, -2);
    if (presses % 25 == 0) save_state();
    if (melt || cur == V_dd) return;
    if (d0()) { d0_press(b0); return; }
    if (sav) { int d; if (sav_press(b)) return; d = deep; sav = deep = 0; idle_n = 0; run_n = 0; anger += d ? 10 : 2; ep += 3; start_(pick(d ? P_SHOOK : P_WAKE)); return; }
    if (desk && dph == 1 && !gm && !dwn && !dmenu && !dfx && !dout && !cpull && flipt <= 0 && b0 >= B_X && b0 != B_START) desk = 0;             /* the pointer needs only the pad, A and B; the rest is for him */
    if (desk) { desk_press(b0); return; }
    if (upg) { blip(2, 1, .2f, .04f, 0); return; }
    if (fin) { fin_press(b0); return; }
    if (qst) { quest_press(b0); return; }
    if (ynq) { yn_press(b0); return; }
    if (fpn < 12 && rn() % 3 == 0) { fpx[fpn] = 20 + rn() % 200; fpy[fpn] = 125 + rn() % 66; fpt[fpn++] = 0; } if (fpn == 12) { int k, n = 0; for (k = 0; k < 12; k++) if (fpt[k] < 60) { fpx[n] = fpx[k]; fpy[n] = fpy[k]; fpt[n++] = fpt[k]; } fpn = n; }
    if (st_k && stage_press(b0)) return;
    if (carla) { carla_press(b0); return; }
    if (hera != era) return; if (era && b0 <= B_A && !ui && !upd && !rm_on && pool != P_DISCO) { crisis = 0; desk_on(); desk_press(b0); return; }
    if (!era && dln) { char t_[34]; static const char *N_[] = { " ONGELDIG. NET ALS JIJ.", " NEE.", " TOETS AFGEKEURD", " HERSENS NIET GEVONDEN", " STOP DAARMEE", " IK VOELDE DAT" }; if (cur < 0) { snprintf(t_, sizeof t_, "C:\\SJAAK>%s", BN[b0]); dos_put(t_); dos_put(N_[rn() % 6]); } }
    if (fly && ++fly > 3) { fly = 0; blip(0, 900, .1f, .3f, 5); }
    if (upd) {                                                                        /* he said: do not touch anything */
        if (cur == V_up6 || cur == V_up7 || (cur == V_up1 && g < 1.2f)) return;
        if (cur >= 0 && VO[cur].pool == P_UPHIT && g < 1) return;
        uphit++; upt = 0; upfl = 1.6f; shake = 1; uprog = maxf(2, uprog - 17); blip(0, 160, .5f, .5f, -1); start_(uphit >= 4 ? V_up6 : uphit == 1 ? V_up2 : one(V_up3, V_up4, V_up5)); return;
    }
    if (ui_press(b)) return;                                          /* he is singing; nothing helps.  MENU is a button like all others: it does not switch him off */
    if (rm_on || pool == P_SWAP || pool == P_RESET) return;                             /* let him finish the wiring */
    if (b == B_START && !words(b) && cur != V_bo1) { startn++; if (startn % 3 == 1) { desk_on(); if (era) dmenu = 1; return; } if (startn % 3 == 2) { ui_open(); return; } }
    if (words(b) && anger < 99) { anger += 1; combo++; ctime_ = 0; rmc += 1; if (rmc >= 16) { rmc = 0; combo = 0; rewire(b); return; } if (combo >= 11) { combo = 0; start_(pick(P_POEM)); return; } start_(map_[b][0]); for (i = 1; i < words(b); i++) then_(map_[b][i]); return; }
    if (calm > 0 && b != B_START) return;                                             /* his jokes are not free: while he talks, and just after, a button is only a button */
    if (talking || after < .8f) { if (mash >= 6) { mash = 0; anger += 5; shake = .6f; hush(); start_(pick(rn() & 1 ? P_CALM : P_MASH)); calm = 5; } return; }
    combo = 0; anger += talking ? 4 : 3;
    if (talking && g < .7f && mash < 5 && pool != P_WORD) return;                                  /* let the line at least begin */
    if (pool == P_DISCO || (pool == P_BAIT && qn)) return;                               /* you clicked, you listen */
    qn = 0; if (anger >= 100) { melt = 1; pend = -1; say(V_z1); shake = 1; return; }
    if (hot < 1 && anger >= 50) { hot = 1; say(V_t1); return; }
    if (hot < 2 && anger >= 80) { hot = 2; say(era ? V_nfb1 : V_t2); shake = 1; return; }
    rmc += 2; if (rmc >= 16 && mash < 5) { rmc = 0; rewire(b); return; }
    if (mash >= 5) { mash = 0; anger += 4; shake = 1; pend = -1; say(pick(P_MASH)); return; }
    if (rk) return; if (run_n >= 4 && run_n % 9 == 4) { pend = -1; say(pick(P_SAME)); return; }
    if (rlast < 0 ? 0 : rn() % 100 < (run_n > 2 ? 78 : run_n > 1 ? 50 : 26)) { react(); return; }                        /* often a face says enough */
    p = rn() % 3 == 0 ? pick(EPOOL[era]) : pick(BP[b]); if (fresh_ && rn() % 2 == 0) { heard[p >> 5] &= ~(1u << (p & 31)); pend = -1; say(pick(P_NOREP)); return; }                              /* his old self, and now and then a joke of this era */
    if (talking && g > 1.2f && gdur - g > 1.5f && VO[cur].pool != P_CUT && rn() % 4 == 0) { pend = p; say(pick(P_CUT)); return; }
    pend = -1; if (rn() % 4 == 0) { say(pick(P_HRD)); then_(p); } else say(p); stick(p);
}
static void think(float dt)
{
    int k; if (sttk) { sttt += dt; if (sttt > 7) sttk = 0; } T += dt; since += dt; bpop += dt; mash -= dt * 2.2f; if (mash < 0) mash = 0; if (since > 4) anger -= dt * 1.2f; if (anger < 0) anger = 0; if (anger < 30) hot = 0;
    notes(dt); react_think(dt); if (hw_think(dt)) return; shake -= dt * 1.4f; if (shake < 0) shake = 0; tear -= dt; flinch -= dt * 4; if (flinch < 0) flinch = 0;
    if (again_) { again_ = 0; d0_reset(); }
    if (d0() && !sav) { if (cur < 0) since = 0; d0_think(dt); if (cur < 0) { after += dt; return; } goto speech; }
    if (hera != era && !upg && !fin && !desk && !sav && !melt && cur < 0) { desk_go(0); return; }
    if (!desk && !sav && !ui && !upd && !melt && !upg && !fin && !qst && !carla && !rm_on && !ynq && hera == era) home_think(dt); else if (cur < 0) crisis = 0;
    if (upd) { upfl -= dt; if (upfl < 0) uprog = minf(99, uprog + dt * 1.9f); if (cur < 0) { since = 0; after = 0; upt += dt; if (upt > 5 && upt < 90 && uphit == 0) { upt = 100; say(V_up8); return; } if (upt > 105 || (uphit && upt > 7)) { uprog = 100; say(V_up7); return; } } }
    if (sav) { sav_think(dt); if (cur < 0) return; } else if (desk) desk_think(dt);
    else if (savt_ && since > SAVS[savt_] && cur < 0 && !ui && !upd && !melt && !qn && !desk && !upg && !fin && !qst && !carla && !ynq && !crisis) { st_k = 0; st_q = 0; sav_go(0); return; }
    if (!desk && !sav) stage_think(dt, !ui && !upd && !melt && !upg && !fin && !qst && !carla && !rm_on && !crisis && !sttk);
    if (fall_ && cur < 0 && !qn && !melt && !upg && !desk && !sav && !fin) { fall_ = 0; if (era) era_down(); else start_(V_nfb5); return; }
    if (fin) fin_think(dt); else if (era_think(dt) && cur < 0) return;
    if (!fin && !desk && !sav && !upg) { int qb = quest_think(dt), cb = carla_think(dt) + yn_think(dt) + (st_k != 0 && st_k != S_SLEEP); if (!qb && !cb && !ui && !upd && !melt && !qn && !rm_on && cur < 0 && presses) { qwait += dt; if (since < 22 && calm <= 0) { static float kl; kl -= dt; if (kl <= 0) { kl = 1; if (after > .6f && klok()) return; } if (qwait > (qnr ? 9 : 6) && after > 1.5f) { qwait = 0; if (qnr % 4 == 3 && (cstep * 4 < qnr + 1)) carla_go(); else if (qnr % 4 == 1 && ynn * 4 < qnr + 3) yn_go(); else quest_go(); return; } } } }
    ui_think(dt); ctime_ += dt; if (combo >= 6 && cur < 0 && ctime_ > .8f && !melt) { combo = 0; say(pick(P_POEM)); return; } if (ctime_ > 4) combo = 0;
speech:
    if (cur >= 0) {
        static unsigned seen; static float dg; float g0 = g; if (cur == V_bb4 && g < 0) tune(g, g + dt); g += dt; if (late && g >= 0) { late = 0; g = 0; vox(cur); }
        if (VX.on && VX.id == cur && !late && cbs != seen) { float v = VX.pos / 22050.f - .02f; g = v > g0 ? v : g0; } seen = cbs;                  /* the voice is the clock, also while it stutters */
        if (VO[cur].pool == P_DISCO) { if (g < dg) dg = -.01f; disco(dg, g); dg = g; }
        if (g > gdur + (qn ? .03f : .35f)) { int was = cur; cur = -1; after = 0;
            if (qn) { k = q_[0]; memmove(q_, q_ + 1, sizeof q_ - sizeof *q_); qn--; say(k); return; }
            rm_on = 0; if (was == V_bo1) say(V_bo2); else if (was == V_up6 || was == V_up7) upd = 0; else if (was == V_e6) say(V_e7); else if (was == V_z1) say(V_zz); else if (was == V_zz && fin) ; else if (was == V_zz) say(V_z2); else if (was == V_z2) { melt = 0; anger = 12; hot = 0; for (k = 0; k < NBTN; k++) if (words(k)) break; if (k < NBTN || sw_a >= 0) { unmap(); say(V_rr); } fall_ = 1; } else if (melt) say(V_z2); else if (pend >= 0) { k = pend; pend = -1; say(k); } }
    } else { after += dt; if (!ui && !sav && !desk && !upg && !fin && !qst && !carla && after > 9 && since > 9 && idle_n < 3) { idle_n++; if (idle_n == 1) say(pick(P_PLEA)); else say(rn() % 4 == 0 ? yn_old() : rn() % 3 == 0 ? pick(P_IDLE) : rn() & 1 ? pick(P_NUT) : pick(P_SOLO)); stick(cur); } }
}
/* ---- picture ---- */
static void eye(float dt)
{
    int k = cur >= 0 ? VO[cur].gag : G_NONE; float lid = .3f, brow = .25f + anger * .0075f, px_ = sn(T * .7f) * 4 + sn(T * .31f) * 3, py = 2, pup = 1, e = dt * 9;
    if (k != G_NONE && k != G_BOOT) { py = 6; px_ = sn(g * 1.3f) * 6; }
    if (bpop < .5f) { static const int8_t DX[NBTN] = { 0, 0, -9, 9, 7, 6, 6, 5, -9, 9, 5, 4, 0 }, DY[NBTN] = { -9, 9, 0, 0, 2, 7, -7, 2, -6, -6, 7, 7, -8 }; if (last_b >= 0) { px_ = DX[last_b]; py = DY[last_b]; } }
    switch (k) { case G_SCAN: case G_HACK: lid = .5f; break; case G_BSOD: case G_BWET: case G_WATER: case G_FALL: case G_SMOKE: case G_MELT: lid = 0; brow = -1; pup = .55f; break; case G_TICKLE: lid = AT(5) ? .25f : .7f; brow = AT(5) ? 1 : -.6f; break; case G_VOLUME: case G_STACK: case G_KEYS: case G_RULES: case G_SLOT: case G_BELL: case G_OUTSIDE: case G_QUAKE: lid = .15f; brow = 1; pup = .7f; break; case G_RUSSIA: lid = .55f; brow = 1; break; case G_WHY: lid = AT(9) ? .5f : .3f; brow = -.8f; break;
    case G_SELF: lid = AT(9) ? .1f : .8f; pup = AT(9) ? .6f : 1.5f; brow = -.4f; break; case G_REDEYE: lid = .1f; pup = 1.9f; brow = .5f; break; case G_PANIC: case G_DEAD: lid = 0; brow = -1; pup = AT(21) ? .4f : .7f; px_ = sn(g * 23) * 9; break; case G_BHUB: lid = 0; pup = .5f; px_ = sn(g * 11) * 10; brow = -1; break; case G_BT: case G_WIFI: lid = g < 0 ? .7f : .4f; break;
    case G_WORD: lid = cur == V_wa || cur == V_we || cur == V_wl || cur == V_wp ? .72f : cur == V_wk || cur == V_wg || cur == V_wd ? .1f : .4f; brow = lid > .7f ? -1 : .2f; px_ = 0; break; case G_SOLDER: case G_REMAP: lid = .6f; brow = .5f; px_ = 5; py = 8; break;
    case G_SCREW: case G_PRETTY: case G_SECRET: lid = .55f; break; case G_MOLD: case G_NOWAY: lid = .5f; brow = .6f; break;
    case G_PARTY: case G_WIN: lid = .62f; brow = -.2f; break; case G_GAME: lid = AT(6) ? .65f : 0; brow = AT(6) ? 0 : -.8f; pup = AT(6) ? 1 : 1.35f; break; case G_PEEK: lid = AT(2) ? .6f : .12f; px_ = sn(g * 2) * 11; brow = -.7f; break; case G_SAVER: lid = AT(3) ? .02f : 1; brow = AT(3) ? -1 : 0; break;  case G_STARS: case G_SWIPE: lid = .55f; brow = -.1f; break; case G_REBOOT: lid = .3f + .25f * sn(g * 3); brow = -.6f; break; case G_SONG: lid = .3f + .2f * sn(T * 2); brow = -.7f; pup = 1.3f; break; default: break; }
    react_eye(&lid, &brow, &px_, &py, &pup); if (cur >= 0 && (VO[cur].pool == P_SOLO || VO[cur].pool == P_YNM)) { lid = .5f; px_ = 11; py = -7; } if (ynq && cur < 0) { lid = .12f; px_ = py = 0; brow = -.4f; }
    if (cur < 0 && since > 25) lid = 1;                                          /* asleep */
    if (cur < 0 && since > 25) pup = 1;
    blink -= dt; if (blink < 0) blink = 1.5f + (rn() % 100) * .035f; if (blink < .12f) lid = 1;
    lid += flinch * .3f; lid = (lid - .38f) * 1.6f; if (lid > 1) lid = 1; if (lid < 0) lid = 0; if (e > 1) e = 1;
    F.lid += (lid - F.lid) * minf(1, e * 2); F.brow += (brow - F.brow) * e; F.px += (px_ - F.px) * e; F.py += (py - F.py) * e; F.pup += (pup - F.pup) * e; F.hue = k == G_SONG ? T * .2f - fli(T * .2f) : -1;
    F.glow += ((cur < 0 && since > 25 ? .22f : .72f + anger * .0028f + (anger > 80 ? sn(T * 14) * .16f : 0)) - F.glow) * e; F.open += ((cur == V_bo1 && g < 1.1f ? 0 : 1) - F.open) * minf(1, dt * 3);
    if (k == G_PANIC && AT(21)) F.glow -= dt * .5f * F.glow * 9 * .3f;
    if (k == G_DIAL || k == G_SELF || k == G_MONTEUR) F.knob += ((k == G_DIAL ? (AT(8) ? 1 : .3f) : k == G_SELF ? (AT(9) ? 0 : .5f + .45f * sn(g * 5)) : .2f + .1f * sn(g * 30)) - F.knob) * minf(1, dt * 7); else F.knob += ((k == G_SONG ? .5f + .5f * sn(T * 5) : anger * .01f + (shake > 0 ? rnd((int)(T * 30), 3) * .06f : 0)) - F.knob) * minf(1, dt * 6); F.sw += ((k == G_SWITCH ? (AT(7) ? 0 : AT(6) ? 1 : AT(5) ? 0 : AT(4)) : k == G_SELFOFF ? (g > WD(8) && g < WD(8) + .7f) : k == G_SWAP || k == G_RESET ? ((int)(g * 6) & 1) : (presses & 1)) - F.sw) * minf(1, dt * 24);
}
static void subtitles(void)
{
    static char t[300]; const char *p; int n = 0, line = 0, x = 0, now = 0, first[40], nl = 1, i, wd, li = 0; char w[40]; int retro;
    rect(0, 200, W, 40, C(0x050608), 1); rect(0, 200, W, 1, C(0x2c323c), 1); if (cur < 0 && ui) { tc(2, 120, 206, "PIJLTJES: KIEZEN     A: OK", C(0x9aa4ac)); tc(2, 120, 220, "ALLES OP EIGEN RISICO", C(0x5a6470)); return; }
    if (cur < 0) { if (since > 5 && ((int)(T * 1.5f) & 1)) { snprintf(t, sizeof t, "%s", presses ? "DRUK DAN" : "DRUK OP EEN KNOP"); tc(2, 120, 208, t, C(0x7a8a70)); } if (since > 5) tc(2, 120, 223, EN[era], C(0x5a6470)); return; }
    for (i = 0; i < VO[cur].nw; i++) if (AT(i)) now = i;
    first[0] = 0; for (p = VO[cur].t; *p; n++) { i = 0; if (*p == '~') p++; while (*p && *p != ' ') w[i++] = *p++; w[i] = 0; if (*p) p++; wd = tw(0, w, 0); if (x && x + wd > 228) { x = 0; first[nl++] = n; } if (n == now) li = nl - 1; x += wd + 5; }
    line = li & ~1; n = 0; first[nl] = 999;
    { int wx[2] = { 0, 0 }, pass; for (pass = 0; pass < 2; pass++) { x = 0; n = 0; for (p = VO[cur].t; *p; n++) { int l; retro = 0; i = 0; if (*p == '~') { p++; retro = 1; } while (*p && *p != ' ') w[i++] = *p++; w[i] = 0; if (*p) p++; for (l = nl - 1; l > 0 && n < first[l]; l--) { } if (l < line || l > line + 1) continue; if (n == first[l] || (l == line && n == first[line])) x = 0; wd = tw(0, w, 0);
        if (pass) { if (AT(n)) tx(0, 120 - wx[l - line] / 2 + x, 201 + (l - line) * 18 + (nl - line == 1 ? 9 : 0), w, retro ? C(0xffb84a) : n == now ? C(0xffffff) : C(0xaab4bc)); } else wx[l - line] = x + wd; x += wd + 5; } } }
}
static int retro_now(void) { const char *p; int i, now = -1; if (cur < 0 || cur == V_zz) return 0; for (i = 0; i < VO[cur].nw; i++) if (AT(i)) now = i; if (now < 0) return 0; if (now == VO[cur].nw - 1 && g > gdur) return 0; for (p = VO[cur].t, i = 0; i < now; i++) { while (*p != ' ') p++; p++; } return *p == '~'; }
static u32 rowb[W], homeb[W * H];
static void post(void)
{
    int x, y, r = retro_now(), k = cur >= 0 ? VO[cur].gag : G_NONE;
    if (0 && r && !full) {                                                                  /* 1961: in the glass only big dots are left */
        static u32 cell[20 * 55]; for (y = 0; y < 20; y++) for (x = 0; x < 55; x++) { int gg = 0, rr = 0, i, j; for (j = 0; j < 4; j++) for (i = 0; i < 4; i++) { u32 c = fb[(GY0 + 1 + y * 4 + j) * W + GX0 - 1 + x * 4 + i]; gg += (c >> 8) & 255; rr += (c >> 16) & 255; } cell[y * 55 + x] = rr > gg ? RGB(255, 90, 60) : C(0xffb84a); { int v = maxf(gg, rr) / 9; cell[y * 55 + x] = scl(cell[y * 55 + x], minf(1, v / 200.f)); } }
        for (y = GY0; y < GY1; y++) for (x = GX0; x < GX1; x++) if (glass[y * W + x]) fb[y * W + x] = C(0x0c0602);
        for (y = 0; y < 20; y++) for (x = 0; x < 55; x++) { u32 c = cell[y * 55 + x]; int k2 = (c >> 16) & 255; if (k2 > 26) disc(GX0 + 1 + x * 4, GY0 + 3 + y * 4, .9f + k2 * (1.f / 255), c, 1); } }
    if (tear > 0 || k == G_SMOKE || shake > .5f) for (y = 0; y < 200; y++) { int s = hsh(y / 11, (int)(T * 24)); if (s % 4 == 0) { int j = (s >> 8) % 25 - 12; memcpy(rowb, fb + y * W, sizeof rowb); for (x = 0; x < W; x++) fb[y * W + x] = rowb[(x + j + W) % W]; } }
    if (k == G_FLIP && AT(2) && g < gdur) for (y = 0; y < 100; y++) { memcpy(rowb, fb + y * W, sizeof rowb); memcpy(fb + y * W, fb + (199 - y) * W, sizeof rowb); memcpy(fb + (199 - y) * W, rowb, sizeof rowb); }
}
static void song(float t)
{
    static const char *L[4] = { "Dai- sy, Dai- sy,", "give me your an- swer do.", "I'm half cra- zy,", "all for the love of you." }; static const int F0[5] = { 0, 4, 10, 14, 20 }; int i, k, now = 0, l = 0, x; char w[16]; const char *p;
    for (i = 0; i < 2; i++) { float cx = i ? 194 : 46, cy = 158, lx = 0, ly = 0, r0 = 29 + sn(t * 4 + i) * 4; for (k = 0; k <= 90; k++) { float a = k * .0698f, r = r0 * (.35f + .65f * absf(cs(a * 4))), X = cx + cs(a + t * .6f) * r, Y = cy + sn(a + t * .6f) * r; if (k) ray(lx, ly, X, Y, 70); lx = X; ly = Y; } for (k = 0; k < 14; k++) dot(cx + cs(k * .45f) * 4, cy + sn(k * .45f) * 4, 120); }          /* daisies: rose curves */
    for (i = 0; i < VO[cur].nw; i++) if (AT(i)) now = i;
    while (l < 3 && now >= F0[l + 1]) l++;
    for (p = L[l], i = F0[l], x = 120 - tw(0, L[l], 0) / 2; *p; i++) { int n = 0, x0 = x; while (*p && *p != ' ') w[n++] = *p++; w[n] = 0; if (*p) p++; x = tx(0, x, 217, w, i <= now ? GRN : C(0x5a6470)); if (i == now) { float d = i + 1 < VO[cur].nw ? WD(i + 1) - WD(i) : 2, q = cl01((g - WD(i)) / d); disc((x0 + x) * .5f, 214 - 4 * q * (1 - q) * 9, 3.2f, C(0xff6a4a), 1); } x += 5; }
}
static void shift(int dx, int dy)                                                    /* the whole panel moves; behind it there is nothing */
{
    static u32 t[W * 200]; int x, y; memcpy(t, fb, sizeof t); for (y = 0; y < 200; y++) for (x = 0; x < W; x++) { int X = x - dx, Y = y - dy; fb[y * W + x] = (unsigned)X < W && (unsigned)Y < 200 ? t[Y * W + X] : ((x + y) & 15) == 0 ? C(0x14161a) : C(0x08090b); }
}
static void extras(int k)                                                            /* things on the glass, and tricks of the camera */
{
    static u32 t[W * 200]; int x, y, i; struct tm *n = nowt();
    if (n->tm_mon == 11 && n->tm_mday >= 20 && n->tm_mday <= 26) for (i = 0; i < 13; i++) { x = 6 + i * 19; y = 3 + (int)(sn(i * 1.6f) * 2) + 3; cap(x, y - 3, .7f, x + 19, y - 2, .7f, C(0x1a4a20), 1); disc(x, y + 1, 3, hsv(i * .27f, .8f, ((int)(T * 2) + i) % 3 ? 1 : .35f), 1); }
    if (fly) { float a = T * .8f + fly * 40, X = 120 + sn(a * 1.3f) * 80 + sn(a * 4.1f) * 9, Y = 90 + sn(a * .9f + 1) * 64; ell(X, Y, 3.4f, 2.4f, C(0x080808), 1); disc(X + 3, Y - 1, 1.6f, C(0x500808), 1); ell(X - 2, Y - 3, 3, 1.4f, C(0xd0d8e0), .5f + .3f * sn(T * 40)); for (i = -1; i < 2; i++) { cap(X + i * 2, Y + 2, .4f, X + i * 3, Y + 5, .4f, C(0), 1); } }
    if (k == G_PIX) { float z = 1 + 60 * sst(.3f, 2.2f, g) * (1 - sst(gdur - .5f, gdur, g)); memcpy(t, fb, sizeof t); for (y = 0; y < 200; y++) for (x = 0; x < W; x++) { int X = (int)(178 + (x - 120) / z), Y = (int)(150 + (y - 100) / z); X = X < 0 ? 0 : X > 239 ? 239 : X; Y = Y < 0 ? 0 : Y > 199 ? 199 : Y; fb[y * W + x] = t[Y * W + X]; } if (z > 40) tc(0, 120, 90, "JIJ", C(0xffffff)); }
    if (k == G_DEGAUS) { float a = (1 - cl01(g / 1.7f)); memcpy(t, fb, sizeof t); a = a * a * 26; if (a > .3f) for (y = 0; y < 200; y++) for (x = 0; x < W; x++) { int r = x + (int)(sn(y * .07f + g * 38) * a), g_ = x + (int)(sn(y * .07f + g * 38 + .7f) * a), b = x + (int)(sn(y * .07f + g * 38 + 1.4f) * a); r = r < 0 ? 0 : r > 239 ? 239 : r; g_ = g_ < 0 ? 0 : g_ > 239 ? 239 : g_; b = b < 0 ? 0 : b > 239 ? 239 : b; fb[y * W + x] = 0xff000000u | (t[y * W + r] & 0xff0000) | (t[y * W + g_] & 0xff00) | (t[y * W + b] & 0xff); } }
    if (k == G_TATOO) { float a = .30f + .1f * sn(g * 3); ring(120, 160, 30, 5, C(0xd0ffe0), a); disc(120, 160, 10, C(0xd0ffe0), a); if (AT(6)) { tc(2, 120, 186, "MAMA", C(0xd0ffe0)); } }
}
static u32 under[W * H];
static void draw(float dt)
{
    int k = cur >= 0 ? VO[cur].gag : G_NONE, i, gagon = cur >= 0 && g < gdur + .3f, out_ = 0, n = vri, z = 0; float s = shake * .8f + (k == G_TICKLE ? .4f : 0) + (k == G_STACK || k == G_SMOKE ? .3f : k == G_QUAKE ? 1.1f : k == G_WATER && !AT(9) ? .3f : 0), hx = 0, hy = 0, lev = minf(1.2f, vlev * 3.4f), am, lx = 0, ly = 0; full = 0;
    int uion = ui && !melt && (cur < 0 || VO[cur].pool == P_SET), dim = uion || qst || (gagon && k != G_NONE && k != G_PULSE && k != G_SONG && k != G_FLIP && k != G_FALL && k != G_SLIDE && k != G_PEEK && k != G_SAVER && k != G_TICKLE);
    if (sav) { sav_draw(dt); if (cur >= 0) subtitles(); return; }
    if (fin) { fin_draw(); post(); subtitles(); return; }
    if (d0()) { d0_draw(); post(); filters(); if (shake > 0) shift((int)((rnd((int)(T * 40), 1) - .5f) * 12 * shake), 0); chord_draw(dt); return; }
    if (desk) { fnt_ = desk == 5 ? 1 : desk == 2 ? 2 : desk == 3 || desk == 4 ? 3 : 0; desk_draw(); fnt_ = 0; if (st_q > 0) room_view(st_q); post(); filters(); chord_draw(dt); subtitles(); return; }
    if (upg) { era_screen(); post(); subtitles(); return; }
    { static int hd; (void)hd; }
    if (hera != era && !d0()) memset(fb, 0, sizeof fb), rect(0, 0, W, H, C(0), 1); else home_draw(dt); if (!d0()) crisis_draw(); memcpy(homeb, fb, sizeof homeb);
    if (k == G_SONG) { rect(0, 0, W, 200, C(0), 1); fade(dt); }
    memcpy(under, fb, sizeof under); memset(fb, 0, sizeof fb); nrn = 0; F_ = F; if (uion) { gagon = 0; ui_draw(); } else if (gagon && k != G_SONG && k != G_BOOT) gag_draw(k); else if (upd && cur < 0) upd_screen(); if (qst && !full) { memset(fb, 0, sizeof fb); nrn = 0; quest_draw(); } memcpy(ink, fb, sizeof ink);
    switch (k) { case G_KEYS: case G_PARTY: case G_PRINTS: case G_TICKLE: case G_WATER: case G_SMOKE: case G_QUAKE: case G_BWET: case G_MOLD: case G_SELFOFF: case G_DEAD: case G_HIDE: case G_STACK: case G_TVOFF: out_ = gagon; break; default: break; }
    if (full) memcpy(fb, k == G_TVOFF ? under : fb, sizeof fb); else memcpy(fb, under, sizeof fb);
    if (full && k != G_TVOFF) for (i = 0; i < W * H; i++) fb[i] = C(0);
    if (!full && !nrn && !out_) { for (i = GY0 * W, n = 0; i < 200 * W; i += 3) n += ink[i] >> 24 > 40; if (n > 30) { rect(6, 118, 228, 80, C(0x505860), 1); rect(7, 119, 226, 78, C(0x050a08), 1); } }                        /* a joke without a window of its own gets a black one */
    for (i = 0; i < W * 200; i++) if (ink[i] >> 24) fb[i] = mix(fb[i], ink[i] | 0xff000000u, (int)(ink[i] >> 24) + 1);
    if (k == G_SONG) for (i = 0; i < W * 200; i++) if (ph[i] > 3) fb[i] = scl(C(0xffb84a), ph[i] / 255.f);
    (void)am; (void)lx; (void)ly; (void)lev; (void)dim; (void)z;
    extras(k); carla_draw(); yn_draw(); post(); filters();
    if (s > 0) { hx = (rnd((int)(T * 40), 1) - .5f) * 14 * s; hy = (rnd((int)(T * 40), 2) - .5f) * 10 * s; }
    if (k == G_SONG) { hx = sn(T * 2.6f) * 7; hy = absf(sn(T * 2.6f)) * -4; }
    if (k == G_SLIDE) { hx -= (sst(.2f, 1.2f, g) - sst(WD(5), WD(5) + .7f, g)) * 250; if (AT(5)) hx += (sst(WD(5) + .2f, WD(5) + 1, g) - sst(WD(9), WD(9) + 1, g)) * 80; }
    if (k == G_FALL) { float q = cl01(g * 1.4f); hy += q * q * 205 - sst(WD(3), WD(6), g) * 205; }
    if (fli(hx) || fli(hy)) shift(fli(hx), fli(hy));
    if (k == G_SLIDE && hx < -200) tc(0, 120, 90, "(leeg)", C(0x6a7480));
    if (k != G_SONG) { stage_draw(); chord_draw(dt); }
    if (k == G_SONG) { rect(0, 201, W, 39, C(0x050608), 1); song(g); if (bpop < 1) tc(2, 120, 203, "NIET NU. IK ZING.", RED); } else subtitles();
    if (bpop < .7f && last_b >= 0 && k != G_SONG) { float a = era ? 1 - sst(.45f, .7f, bpop) : 0, q = pop(bpop * 1.6f); int w = tw(0, BN[last_b], 0) + 16, y = (int)(3 - (1 - q) * 18), x = 173 - w / 2; if (a > .3f) { rect(x, y, w, 20, C(0x0a0b0e), 1); rect(x + 1, y + 1, w - 2, 18, C(0xc22a1e), 1); rect(x + 1, y + 1, w - 2, 2, C(0xff7a5a), 1); tx(0, x + 8, y, BN[last_b], C(0xffffff)); } }
}
#include "opt.h"
static int fnw; static float fnr = 9;
static void frame(float dt)
{
    int i; if (opt) { opt_frame(dt); return; }
    fnr += dt; if (pressed[B_FN]) { fnw = 1; pressed[B_FN] = 0; }                      /* FN speaks when it is let go, so FN + MENU can be held */
    if (pressed[B_MENU] && (fnw || btn[B_FN] || fnr < .3f)) { pressed[B_MENU] = 0; if (fnr < .3f && !upd && !melt) hush(); fnw = 0; fnr = 9; opt_open(); return; }
    if (fnw && !btn[B_FN]) { fnw = 0; fnr = 0; pressed[B_FN] = 1; }
    if (!chord()) for (i = 0; i < NBTN; i++) if (pressed[i]) press(i);
    think(dt); eye(dt); draw(dt);
}
/* ---- device ---- */
static uint16_t out[W * H]; static SDL_Surface *screen; static int scale = 1;
static void present(void)
{
    int y, x; if (SDL_MUSTLOCK(screen)) SDL_LockSurface(screen);
    for (y = 0; y < H * scale; y++) { uint16_t *q = (uint16_t *)((uint8_t *)screen->pixels + y * screen->pitch); const uint16_t *s = out + (y / scale) * W; if (scale == 1) memcpy(q, s, W * 2); else for (x = 0; x < W * scale; x++) q[x] = s[x / scale]; }
    if (SDL_MUSTLOCK(screen)) SDL_UnlockSurface(screen); SDL_Flip(screen);
}
static volatile sig_atomic_t lid_c; static void on_usr1(int s) { (void)s; lid_c = 1; }
static void murdered(void)                                                          /* MENU held (or the lid closed): the power goes in about three seconds.  Save, scream, off. */
{
    uint32_t t0, last;
#ifdef FUNKEY
    if (system("powerdown handle")) { }
#endif
    hrun = 0; opt = sav = desk = upg = fin = qst = ynq = st_k = 0; st_q = 0; carla = 0; save_state(); melt = 0; pend = -1; since = 0; shake = 1; say(V_dd); t0 = last = SDL_GetTicks();
    while (SDL_GetTicks() - t0 < 1900 && cur == V_dd) { uint32_t now = SDL_GetTicks(); float dt = (now - last) * .001f; last = now; memset(pressed, 0, sizeof pressed); frame(dt); to565(out); present(); SDL_Delay(8); }
    SDL_CloseAudio(); SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
    execlp("powerdown", "powerdown", "now", (char *)NULL);                          /* no Instant Play: this is the one way to be rid of him */
#endif
    exit(0);
}
static void init_all(void) { hb_ = homeb; unmap(); sin_init(); noise_init(); bake(); }
#ifdef TEST
#include "test.h"
#endif
int main(int argc, char **argv)
{
    uint32_t last; int before; (void)argc; (void)argv;
#ifdef FUNKEY
    { char c[64]; snprintf(c, sizeof c, "pid record %d", (int)getpid()); if (system(c)) { } } snprintf(sdir, sizeof sdir, "/mnt/FunKey/.%s", APP);
#else
    scale = getenv("SDL_VIDEODRIVER") ? 1 : 3; snprintf(sdir, sizeof sdir, ".%s", APP);
#endif
    if (getenv("SJ_DIR")) snprintf(sdir, sizeof sdir, "%s", getenv("SJ_DIR"));
    snprintf(spath, sizeof spath, "%s/save.txt", sdir); signal(SIGUSR1, on_usr1); init_all();
#ifdef TEST
    return test_main(argc, argv);
#endif
    before = load_state();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
#ifdef FUNKEY
    screen = SDL_SetVideoMode(240, 240, 16, SDL_HWSURFACE | SDL_DOUBLEBUF);
#else
    screen = SDL_SetVideoMode(240 * scale, 240 * scale, 16, SDL_SWSURFACE); SDL_WM_SetCaption("SJAAK 1990", NULL);
#endif
    if (!screen) return 1;
    seed = (u32)time(NULL) * 7 + 3 + presses;
    SDL_ShowCursor(SDL_DISABLE); { SDL_AudioSpec w; memset(&w, 0, sizeof w); w.freq = SR; w.format = AUDIO_S16SYS; w.channels = 1; w.samples = 512; w.callback = audio_cb; if (SDL_OpenAudio(&w, NULL) == 0) SDL_PauseAudio(0); }
    if (d0()) { bt0 = 0; } else if (before && clean) { start_(pick(P_RET)); clean = 0; save_state(); } else if (before) { start_(pick(P_BADBOOT)); if (!clean && (rn() & 1)) then_(V_bk); clean = 0; save_state(); } else { say(V_bo1); save_state(); }          /* he can only have been killed, and he knows */
#ifdef FUNKEY
    SDL_CreateThread(hw_loop, NULL);
#endif
    last = SDL_GetTicks(); { int maxf_ = getenv("SJ_FRAMES") ? atoi(getenv("SJ_FRAMES")) : 0, n = 0;
    while (running) {
        uint32_t now = SDL_GetTicks(); float dt = (now - last) * .001f; SDL_Event e; last = now; if (dt > .15f) dt = .15f; if (dt < .001f) dt = .001f; memset(pressed, 0, sizeof pressed);
        while (SDL_PollEvent(&e)) { if (e.type == SDL_QUIT) running = 0; else if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) { int b = key_to_btn(e.key.keysym.sym); if (b >= 0) { if (e.type == SDL_KEYDOWN && !btn[b]) pressed[b] = 1; btn[b] = e.type == SDL_KEYDOWN; } } }
        if (lid_c) murdered();
        frame(dt); 
        to565(out); present(); if (maxf_ && ++n >= maxf_) running = 0;
        { uint32_t sp_ = SDL_GetTicks() - now; if (sp_ < 30) SDL_Delay(30 - sp_); } } }
    save_state(); SDL_CloseAudio(); SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
#endif
    return 0;
}
