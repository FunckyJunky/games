/* HOTEL BAROMETER - a game for the FunKey S (SDL 1.2, 240x240).  The weather has to sleep somewhere. */
#include <SDL/SDL.h>
#include <signal.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include "gfx.h"
#include "render.h"
#include "cast.h"
#include "rooms.h"
#include "scene.h"
#include "audio.h"
#include "story.h"
#define APP "barometer"
enum { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_A, B_B, B_X, B_Y, B_L, B_R, B_START, B_FN, B_MENU, NBTN };
static int btn[NBTN], pressed[NBTN], running = 1;
static int key_to_btn(SDLKey k)
{
    switch (k) {
    case SDLK_u: case SDLK_UP: return B_UP; case SDLK_d: case SDLK_DOWN: return B_DOWN; case SDLK_l: case SDLK_LEFT: return B_LEFT; case SDLK_r: case SDLK_RIGHT: return B_RIGHT;
    case SDLK_a: return B_A; case SDLK_b: case SDLK_SPACE: return B_B; case SDLK_x: return B_X; case SDLK_y: return B_Y; case SDLK_m: return B_L; case SDLK_n: return B_R;
    case SDLK_s: case SDLK_RETURN: return B_START; case SDLK_k: return B_FN; case SDLK_q: case SDLK_ESCAPE: return B_MENU; default: return -1; }
}
#define WARM C(0xffe2ac)
#define GOLD C(0xf0bc5c)
#define PALE C(0xf4ead8)
#define DIM C(0xa8929a)
#define INK C(0x1c1024)
enum { M_TRAILER, M_TITLE, M_HELP, M_CARD, M_PLAY, M_PAUSE, M_BOOK, M_NEWS, M_END };
static int mode = M_TITLE, pmode, menu_i, page, has_save, asked;
static float mt, fade, stept, toastT, sayT, thNext = 6, rideT, moved, pairT, chatT, perfT, autoT, endT; static int perfK;
static char toast1[80], toast2[120]; static int say_who; static const char *say_t;
static Ln Q[40]; static int qn, qi; static float qt; static int qpost;              /* the talking */
static int sc, arcN, arcF; static float hot, arcT; static int sel = -1, settled = 0, lastf = 1; static float rel_err; static int braking;
static uint32_t rideseen[NG];
static const Step *step(void) { return &ST[G.st]; }
static int dlg(void) { return qi < qn; }

/* ---- text ---- */
static int wrap(int f, int x, int y, int w, int lh, const char *s, u32 c, float a, int maxc)       /* returns lines; maxc = typewriter */
{
    char l[100]; int n = 0, i = 0, cnt = 0;
    while (*s) { int k = 0, lastk = -1; const char *p = s; while (*p) { l[k++] = *p; l[k] = 0; if (*p == ' ') lastk = k - 1; if (tw(f, l, 0) > w && lastk > 0) { k = lastk; break; } p++; if (k > 96) break; } l[k] = 0; i = k; if (a > 0) { char m[100]; memcpy(m, l, k + 1); if (cnt + k > maxc) m[maxc - cnt > 0 ? maxc - cnt : 0] = 0; if (m[0]) text(f, x, y + n * lh, m, c, a, 0); } cnt += k; s += i; while (*s == ' ') { s++; cnt++; } n++; }
    return n;
}
static void panel(int x, int y, int w, int h, float a) { rect(x, y, w, h, C(0x1e1026), a); rect(x, y, w, 1, GOLD, .9f * a); rect(x, y + h - 1, w, 1, GOLD, .6f * a); rect(x, y + 2, w, 1, GOLD, .25f * a); }
static void deco(int y, float a) { int i; for (i = 0; i < 5; i++) { rect(120 - 60 + i * 9, y + i, 120 - i * 18, 1, GOLD, a * (.9f - i * .15f)); } disc(120, y + 5, 3, GOLD, a); }
static void arrow(float x, float y, int d, u32 c)      /* 0 up 1 down 2 left 3 right */
{
    int i; for (i = 0; i < 6; i++) { if (d == 0) rect(x - i, y + i, 1 + i * 2, 1, c, 1); if (d == 1) rect(x - i, y - i, 1 + i * 2, 1, c, 1); if (d == 2) rect(x + i, y - i, 1, 1 + i * 2, c, 1); if (d == 3) rect(x - i, y - i, 1, 1 + i * 2, c, 1); }
}
static void toast(const char *a, const char *b) { snprintf(toast1, sizeof toast1, "%s", a); snprintf(toast2, sizeof toast2, "%s", b); toastT = 4.2f; }
static void say(int who, int vo, const char *t) { say_who = who; say_t = vo >= 0 ? VO[vo].t : t; sayT = vo >= 0 ? VO[vo].len / 16000.f + 1.2f : 2.2f + strlen(say_t) * .045f; if (vo >= 0) vox(vo); }

/* ---- saving ---- */
static char sdir[400], spath[460];
static void save_state(void)
{
    char t[480]; FILE *f; int i; mkdir(sdir, 0755); snprintf(t, sizeof t, "%s.new", spath); f = fopen(t, "w"); if (!f) return; G.ver = 1;
    fprintf(f, "1 %d %d %d %d %d %d %d %d %d %d %d %d %d %d %.1f\n", G.ev, G.st, G.lf, G.coins, G.met, G.finds, G.upg, G.six, G.spring, G.done, G.seen_trailer, G.guide, G.vol, G.voice, G.time);
    for (i = 0; i < NG; i++) fprintf(f, "%d %u\n", G.at[i], (unsigned)G.said[i]); for (i = 0; i < 8; i++) fprintf(f, "%d ", G.stars[i]); fprintf(f, "%d\n", G.over); fflush(f); fsync(fileno(f)); fclose(f); rename(t, spath);
}
static void defaults(void) { int i; memset(&G, 0, sizeof G); G.guide = 2; G.vol = 7; G.voice = 1; G.lf = LOBBY; for (i = 0; i < NG; i++) G.at[i] = -2; }
static void load_state(void)
{
    FILE *f = fopen(spath, "r"); int v, i; unsigned u; defaults(); if (!f) return;
    if (fscanf(f, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %f", &v, &G.ev, &G.st, &G.lf, &G.coins, &G.met, &G.finds, &G.upg, &G.six, &G.spring, &G.done, &G.seen_trailer, &G.guide, &G.vol, &G.voice, &G.time) != 16 || v != 1 || G.st < 0 || G.st >= NST || G.ev < 0 || G.ev > 7 || G.lf < 0 || G.lf >= NF) { fclose(f); defaults(); return; }
    for (i = 0; i < NG; i++) { if (fscanf(f, "%d %u", &G.at[i], &u) != 2 || G.at[i] < -2 || G.at[i] >= NF) { fclose(f); defaults(); return; } G.said[i] = u; } for (i = 0; i < 8; i++) if (fscanf(f, "%d", &G.stars[i]) != 1) G.stars[i] = 0; if (fscanf(f, "%d", &G.over) != 1) G.over = 0; fclose(f); G.guide = G.guide < 0 || G.guide > 2 ? 2 : G.guide; has_save = G.ev > 0;
}
static void place(void) { int i, k[NF] = { 0 }; ly = cam = G.lf * FH; lv = 0; settled = 1; door = 1; for (i = 0; i < NG; i++) { if (G.at[i] >= 0) { gx[i] = 88 + 21 * k[G.at[i]]++; } else gx[i] = 36; { int f; for (f = 0; f < NF; f++) rw[f][i] = G.at[i] == f; } } sel = -1; }

/* ---- talking ---- */
static void q_add(const Ln *l, int max) { int i; for (i = 0; i < max && l[i].who >= 0 && (l[i].t || l[i].vo >= 0) && qn < 39; i++) Q[qn++] = l[i]; }
static void q_show(void) { qt = 0; if (qi < qn) { const Ln *l = &Q[qi]; if (l->vo >= 0) vox(l->vo); else vox_stop(); if (l->who < NCH) big_bake(l->who); talker = l->who; } else talker = -1; }
static void q_begin(void) { qn = qi = 0; }
static const char *q_text(void) { return Q[qi].vo >= 0 ? VO[Q[qi].vo].t : Q[qi].t; }

static void set_music(void)
{
    static const int tr[8] = { 0, 0, -2, 3, -4, -5, -2, 0 }, bp[8] = { 100, 104, 96, 126, 90, 66, 84, 112 }; int e = G.ev; A.song = mode == M_END ? 2 : e == 5 ? 3 : 0; if (mode == M_TITLE) { A.song = 0; e = 0; }
    A.tr = tr[e]; A.bpm = bp[e] + (G.upg & 4 ? 6 : 0); A.music = mode == M_TRAILER ? 1 : .75f + (G.upg & 4 ? .2f : 0);
}
static void enter_step(int with_intro)
{
    q_begin(); if (with_intro) q_add(INTRO[G.ev], 8); q_add(step()->pre, 6); qpost = 0; stept = 0; sc = 0; hot = 14; q_show(); dark_ = G.ev == 5 ? .55f : (G.ev == 3 && step()->arg == BT(THUNDER) && step()->fl == CELLAR) ? .9f : 0;
}
static void start_ev(int e)
{
    int i; G.ev = e; for (i = 0; i < NST && ST[i].ev != e; i++) { } G.st = i; memset(rideseen, 0, sizeof rideseen);
    if (e == 1) { G.at[RAIN] = G.at[SUN] = LOBBY; G.lf = LOBBY; } if (e == 2) G.at[FROST] = G.at[FOG] = LOBBY; if (e == 3) G.at[WIND] = G.at[THUNDER] = LOBBY; for (i = 0; i < NG; i++) if (G.at[i] == -1) G.at[i] = G.lf;
    if (e == 7) { G.six = 1; for (i = 0; i < NG; i++) G.at[i] = LOBBY; G.lf = LOBBY; }
    place(); mode = M_CARD; mt = 0; fade = 1; has_save = 1; set_music(); save_state();
}
static void next_step(void);
static void finish_step(void)
{
    const Step *s = step(); int c = stept < 50 ? 3 : 2; G.coins += c; sfx(783, .16f, .9f, 2, .6f); sfx(1046, .16f, 1.2f, 2, .6f); sfx(1318, .14f, 1.5f, 2, .6f); q_begin(); q_add(s->post, 6); qpost = 1; sayT = 0; q_show(); G.stars[G.ev] += stept < 50; if (s->ev == 3 && s->fl == CELLAR) dark_ = 0; G.over = 1; save_state(); if (!qn) next_step();
}
static void next_step(void)
{
    qpost = 0; G.over = 0; if (G.st + 1 < NST && ST[G.st + 1].ev == G.ev) { G.st++; if (G.st > 0 && ST[G.st].type == S_TALK && G.ev == 6) { int i; for (i = 0; i < NG; i++) { G.at[i] = LOBBY; gx[i] = 86 + i * 18; } } save_state(); enter_step(0); }
    else { if (OUTRO[G.ev][0].who >= 0 && OUTRO[G.ev][0].who < 99 && !(asked & (1 << (8 + G.ev)))) { asked |= 1 << (8 + G.ev); q_begin(); q_add(OUTRO[G.ev], 6); qpost = 1; q_show(); return; } mode = M_NEWS; mt = 0; fade = 1; vox_stop(); { int e = G.ev; start_ev(e + 1); mode = M_NEWS; page = e; } }
}

/* ---- what to do next: works from any situation ---- */
enum { D_NONE, D_RIDE, D_IN, D_OUT, D_GIVE, D_TALK };
typedef struct { int act, fl, who; } Todo;
static int topf(void) { return G.six || step()->type == S_GO ? SIX : GARDEN; }
static int nearestf(void) { int f = (int)(ly / FH + .5f); return f < 0 ? 0 : f > SIX ? SIX : f; }
static Todo todo(void)
{
    const Step *s = step(); Todo d = { D_NONE, -1, -1 }; int m = lift_mask(), n = lift_n(), f = nearestf(), i, F = s->fl, S = s->type == S_MIX ? BT(MXA[s->arg]) | BT(MXB[s->arg]) : s->arg;
#define AT(F_, act_, w_) do { d.fl = (F_); d.who = (w_); d.act = (settled && lastf == (F_)) ? (act_) : D_RIDE; return d; } while (0)
    if (G.ev == 7) { if (arcT > 0) AT(arcF, D_NONE, -1); return d; }
    if (s->type == S_TALK) AT(F, D_TALK, -1);
    if (s->type == S_GO || s->type == S_TOP) AT(F, D_NONE, -1);
    if (s->type == S_CHASE) AT(SEQ[s->arg][sc] == 255 ? lastf : SEQ[s->arg][sc], D_NONE, -1);
    if (s->type == S_ALL) { for (i = 0; i < NG; i++) if (G.at[i] != -1) AT(LOBBY, D_IN, i); return d; }
    if (s->type == S_MIX) { if (settled) f = lastf; for (i = 0; i < NG; i++) if ((m >> i & 1) && !(S >> i & 1)) AT(f > topf() ? topf() : f, D_OUT, i); }
    else { int rem = 0; for (i = 0; i < NG; i++) if ((S >> i & 1) && G.at[i] != F) rem |= 1 << i; if (!rem) return d; if (settled) f = lastf;
        if ((m >> FOG & 1) && (m >> WIND & 1)) AT(f, D_OUT, (rem >> FOG & 1) ? WIND : FOG); if ((m >> SUN & 1) && (m >> FROST & 1)) AT(f, D_OUT, (rem >> SUN & 1) ? FROST : SUN);
        for (i = 0; i < NG; i++) if (m >> i & rem >> i & 1) AT(F, D_OUT, i);
        if (n >= 3) for (i = 0; i < NG; i++) if (m >> i & 1) AT(f, D_OUT, i);
        S = rem; }
    { int best = -1, bd = 99; for (i = 0; i < NG; i++) if ((S >> i & 1) && G.at[i] >= 0) { int q = abs(G.at[i] - f); if (s->type != S_MIX && (((i == FOG && (m >> WIND & 1)) || (i == WIND && (m >> FOG & 1)) || (i == SUN && (m >> FROST & 1)) || (i == FROST && (m >> SUN & 1))))) q += 20; if (q < bd) { bd = q; best = i; } }
      if (best >= 0) { if (bd >= 20) for (i = 0; i < NG; i++) if (m >> i & 1) AT(f, D_OUT, i); AT(G.at[best], D_IN, best); } }
    AT(F, D_GIVE, -1);
}
static void todo_text(Todo d, char *o, int n)
{
    if (d.act == D_RIDE) { int up = d.fl * FH > ly; snprintf(o, n, "Hold %s: ride to floor %s", up ? "UP" : "DOWN", FS[d.fl]); if (d.fl == CELLAR) snprintf(o, n, "Hold DOWN: ride to the cellar"); if (d.fl == LOBBY) snprintf(o, n, "Hold %s: ride to the lobby", up ? "UP" : "DOWN"); if (absf(d.fl * FH - ly) < 26 && absf(lv) > 5) snprintf(o, n, "Let go now! The lift stops."); }
    else if (d.act == D_IN) { if (sel == d.who) snprintf(o, n, "Press A: %s comes in", SN[d.who]); else snprintf(o, n, "LEFT / RIGHT: choose %s", SN[d.who]); }
    else if (d.act == D_OUT) { if (sel == d.who) snprintf(o, n, "Press A: %s goes out", SN[d.who]); else snprintf(o, n, "LEFT / RIGHT: choose %s", SN[d.who]); }
    else if (G.ev < 7 && step()->type == S_CHASE) snprintf(o, n, "Wait...");
    else if (d.act == D_GIVE) snprintf(o, n, "Press B: give %s", MXN[step()->arg]); else if (d.act == D_TALK) snprintf(o, n, G.ev == 5 ? "Press B: take the key" : "Press B: talk to Mr. Vane"); else snprintf(o, n, " ");
}

/* ---- playing ---- */
static int listed(int *l) { int i, n = 0; for (i = 0; i < NG; i++) if (G.at[i] == -1) l[n++] = i; for (i = 0; i < NG; i++) if (settled && G.at[i] == lastf) l[n++] = i; return n; }
static void meet(int id)
{
    char a[80]; if (G.met >> id & 1) return; G.met |= 1 << id; if (id == MX_MELT || id == MX_BLOWN || id == MX_RAINBOW) { } snprintf(a, sizeof a, "%s + %s make...", SN[MXA[id]], SN[MXB[id]]); toast(MXN[id], MXT[id]); G.coins++; sfx(1174, .15f, 1.2f, 2.01f, .8f); sfx(880, .13f, 1, 2.01f, .8f); if (id == MX_RAINBOW) say(RAIN, V_r4, 0);
}
static void arrive(int f)
{
    int l[12], n, i; Todo d; settled = 1; lastf = f; G.lf = f; lv = 0; ly = f * FH; sel = -1; sfx(660, .12f, .7f, 2, .5f); sfx(880, .1f, .9f, 2, .5f);
    if (moved > FH * .7f) { perfK = rel_err < (G.upg & 16 ? 15 : 8) ? 2 : rel_err < 20 ? 1 : 0; if (perfK == 2) { G.coins++; sfx(1568, .1f, .8f, 3, .5f); } perfT = 1.3f; } moved = 0; save_state();
    d = todo(); n = listed(l); if (G.guide == 2 && d.who >= 0 && (G.at[d.who] == -1 || G.at[d.who] == f)) sel = d.who; else if (n) sel = l[n - 1]; else sel = -1; (void)i;
}
static void remark(int g, int f)
{
    int i; for (i = 0; i < NFI; i++) if (FIG[i] == g && FIF[i] == f && !(G.finds >> i & 1)) { G.finds |= 1 << i; G.coins += 5; say(g, -1, REM[g][f].t); toast(FIN[i], "Found! It goes into the guest book. +5 coins"); G.said[g] |= 1u << f; sfx(1046, .15f, 1.4f, 3, .5f); sfx(1568, .15f, 1.8f, 3, .5f); return; }
    if (!(G.said[g] >> f & 1)) { G.said[g] |= 1u << f; say(g, -1, REM[g][f].t); }
}
static void toggle(int g)
{
    int i, k = 0, s = step()->type;
    if (g < 0) return;
    if (G.at[g] == -1) { if (s == S_ALL || s == S_TOP) { toast("EVERYBODY STAYS", "Tonight we all ride together."); return; } G.at[g] = lastf; for (i = 0; i < NG; i++) if (i != g && G.at[i] == lastf) k++; stept += 0; sfx(392, .16f, .4f, 2, .8f); sfx(330, .14f, .5f, 2, .8f); if (g == THUNDER) A.rumble = .5f; { const Step *q = step(); int done = (q->type == S_GUEST || q->type == S_GATHER) && (q->arg >> g & 1) && lastf == q->fl && G.ev != 7; if (done && q->type == S_GATHER) { for (i = 0; i < NG; i++) if ((q->arg >> i & 1) && G.at[i] != q->fl) done = 0; } if (!done) remark(g, lastf); } }
    else { static const int IV[NG] = { V_r6, V_s6, V_f6, -1, V_w5, V_t5 }; if (lift_n() >= 3 && s != S_ALL) { toast("FULL!", "Three in the lift. Never more than three."); sfx(140, .3f, .3f, 1.4f, 2); return; } G.at[g] = -1; gx[g] = 78; sfx(330, .16f, .4f, 2, .8f); sfx(392, .14f, .5f, 2, .8f); if (g == THUNDER) A.rumble = .45f; chatT = 0; if (s == S_ALL) { if (IV[g] >= 0) say(g, IV[g], 0); else say(g, -1, "After you. After me. After all."); { int l[12]; if (listed(l)) for (i = 0; i < NG; i++) if (G.at[i] == LOBBY) sel = i; } } }
    { int l[12], n = listed(l), ok = 0; Todo d; for (i = 0; i < n; i++) if (l[i] == sel) ok = 1; if (!ok) sel = n ? l[0] : -1; d = todo(); if (G.guide == 2 && d.who >= 0 && d.act != D_RIDE) sel = d.who; }
    save_state();
}
static void b_press(void)
{
    const Step *s = step(); int mx = mix_of(lift_mask()); static const char *HM[NF] = { "Meow. (You may pet me. Once. Later.)", "Three in the lift, and always smile!", "Eat something! You are too thin for a lift.", "Listen to this chord. It is Tuesday, in sound.", "", "Shhh. The short books are sleeping already.", "Talk to the plants. They do not talk back. Lovely.", "" }; static const int8_t HW[NF] = { CAT, VANE, COOK, FELIX, -1, PAGE, BO, -1 };
    if (!settled) return;
    if (G.ev < 7 && s->type == S_MIX && mx == s->arg && lastf == s->fl) { fx_k = 1; pairT = 2; meet(mx); rideT = -3; autoT = 1.7f; vox_stop(); sayT = 0; sfx(523, .15f, 1.5f, 2, .8f); sfx(659, .15f, 1.7f, 2, .8f); sfx(784, .15f, 2, 2, .8f); if (mx == MX_STORM || mx == MX_DRUM) { thFl = 1; A.rumble = 1; } return; }
    if (s->type == S_TALK && lastf == s->fl) { finish_step(); return; }
    if (mx >= 0 && pairT > 1) { char a[90]; snprintf(a, sizeof a, "Nobody here asked for %s.", MXN[mx]); toast("NOT NOW", a); return; }
    if (G.ev == 7 && lastf == KITCHEN && arcT <= 0) { arcT = 90; arcN = 0; arcF = GARDEN; hot = 12; vox(V_c4); toast("SOUP RACE", "90 seconds! Ride to the floor that rings."); return; }
    if (HW[lastf] >= 0) { if (lastf == LOBBY && G.ev == 5 && s->type != S_TALK) say(VANE, -1, "I am fine. The hat is just heavy today."); else say(HW[lastf], -1, HM[lastf]); }
}
static const uint8_t SCL[NF] = { 60, 62, 64, 67, 69, 72, 74, 79 };
static void chase_hit(void)        /* soup, tea, the tune, the cat: the right floor was reached */
{
    const Step *s = step(); char a[80]; int left = 0, n = 0, f = lastf; while (SEQ[s->arg][n] != 255) n++; sc++; left = n - sc;
    if (s->arg <= CH_TEA) { static const char *TH[NF] = { "The cat drinks it. The cat denies it.", "\"For me? In the lobby? How... warm.\"", "", "Felix plays one happy chord with his elbow.", "Somebody in the steam says thank you.", "\"Shhh!\" says Miss Page. Then: \"Mmm!\"", "Bo gives half of it to a tomato plant.", "" }; if (hot > 0) { G.coins++; sfx(1568, .1f, .8f, 3, .5f); } snprintf(a, sizeof a, "%s", hot > 0 ? "HOT! +1 coin" : "Lukewarm"); toast(a, TH[f]); toastT = 2.6f; sfx(784, .14f, .8f, 2, .6f); sfx(988, .14f, 1, 2, .6f); hot = 13; }
    else if (s->arg == CH_TUNE) { sfx(mf[SCL[f] + 5], .26f, 2.2f, 1, 1.2f); sfx(mf[SCL[f] + 17], .16f, 2, 2, .5f); sfx(mf[SCL[f] - 7], .14f, 2, 1, 1); }
    else { static const char *CT[5] = { "She takes a sausage and runs UP.", "She looks at you. She runs DOWN.", "Over the piano! All the keys! UP!", "Through the flowers, and all the way DOWN.", "She lies down on the paper. Caught!" }; vox(V_m1); toast("MEOW!", CT[sc - 1]); toastT = 3; }
    if (!left) finish_step();
}
static float speedcap(void) { int m = lift_mask(); float v = G.upg & 8 ? 190 : 145; if (m >> WIND & 1) v *= 1.25f; if (m >> THUNDER & 1) v *= lv > 0 ? .8f : 1.1f; if (G.at[RAIN] == -1 && lift_n() == 6) v *= .55f; return v; }
static void ending_start(void) { mode = M_END; endT = 0; page = 0; settled = 0; sayT = 0; vox_stop(); set_music(); }
static void lift_move(float dt)
{
    int up = btn[B_UP], dn = btn[B_DOWN], i; float cap_ = speedcap(), top = topf() * FH, dec = (lift_mask() >> FROST & 1) ? 210 : 330, old = ly;
    if (step()->type == S_TOP) dn = 0;
    if (autoT > 0) up = dn = 0;
    if (up || dn) { float w = up ? cap_ : -cap_; if (settled && ((up && ly >= top) || (dn && ly <= 0))) { if (pressed[B_UP] && !G.six && step()->type != S_GO) { say(VANE, V_v4, 0); sixglow = 1; } return; } if (settled) { settled = 0; sel = -1; sfx(110, .2f, .3f, 1.5f, 2); fx_on = -1; } braking = 0; lv += clf(w - lv, -420 * dt, 420 * dt); }
    else if (!settled) {
        if (!braking) { braking = 1; { float stop = ly + lv * absf(lv) / (2 * dec), q = stop / FH; int f = fli(q + .5f); f = f < 0 ? 0 : f; rel_err = absf(stop - f * FH); } }
        if (absf(lv) > 46) { float d = dec * dt; lv += lv > 0 ? -d : d; } else { int f = fli(ly / FH + .5f); float d; if (f < 0) f = 0; if (f * FH > top) f = (int)(top / FH); if (absf(lv) > 8 && absf(ly - f * FH) > 22) { int g = lv > 0 ? fli(ly / FH) + 1 : fli(ly / FH); if (g >= 0 && g * FH <= top && absf(g * FH - ly) < 58) f = g; } d = f * FH - ly; if (absf(d) < 1.2f) { arrive(f); return; } lv = clf(d * 7, -44, 44); if (absf(lv) < 14) lv = d > 0 ? 14 : -14; if (absf(lv * dt) > absf(d)) { arrive(f); return; } }
    }
    ly += lv * dt; if (ly > top) { ly = top; arrive(topf()); rel_err = 0; } if (ly < 0) { ly = 0; arrive(0); }
    moved += absf(ly - old);
    if (!settled) { int a = fli(old / FH + .5f), b = fli(ly / FH + .5f); if (a != b) { if (b >= 0 && b < NF) { sfx(mf[SCL[b]], .13f, .5f, 2, .7f); } } }
    (void)i;
}
static void ambience(void)
{
    int f = nearestf(), m = lift_mask(), i; for (i = 0; i < NG; i++) if (G.at[i] == f) m |= 1 << i;
    A.hum = settled ? 0 : clf(absf(lv) / 150, 0, 1); A.rain = m >> RAIN & 1 ? .5f : 0; A.wind = m >> WIND & 1 ? .5f : f >= SIX ? .3f : .05f; A.fire = f == CELLAR || f == LIBR ? .6f : 0;
}
static void play_update(float dt)
{
    int m = lift_mask(), n = lift_n(), i, l[12], ln; const Step *s = step(); Todo d;
    G.time += dt; stept += dt;
    if (autoT > 0) { autoT -= dt; if (autoT <= 0) finish_step(); }
    if (dlg()) {
        const char *t = q_text(); int len = (int)strlen(t), c = (int)(qt * 38); static int lc; float old = qt; qt += dt; (void)old; if (Q[qi].vo < 0 && Q[qi].who < NCH && c != lc && c < len && (c & 1) == 0 && t[c] > ' ') { static const uint8_t PI_[NCH] = { 74, 65, 77, 57, 81, 45, 59, 67, 62, 72, 55, 84, 69 }; sfx(mf[PI_[Q[qi].who] + (hsh(c, qi) & 3)], .05f, .07f, 1.5f, 1.2f); } lc = c;
        if (c >= len && Q[qi].vo < 0) talker = -1; if (Q[qi].vo >= 0 && !VX_.on && qt > .3f && c >= len) talker = -1;
        if (pressed[B_A] || pressed[B_B] || pressed[B_START]) { if (c < len) qt = 100; else { vox_stop(); qi++; q_show(); sfx(520, .06f, .1f, 2, .4f); if (qi >= qn && qpost) next_step(); } }
        if (settled || absf(lv) < 1) return; pressed[B_A] = pressed[B_B] = 0; btn[B_UP] = btn[B_DOWN] = 0;
    } else {
        if (pressed[B_MENU] || pressed[B_START]) { pmode = M_PLAY; mode = M_PAUSE; menu_i = 0; A.hum = 0; save_state(); return; }
        if (pressed[B_X]) { mode = M_BOOK; page = 0; menu_i = 0; mt = 0; sfx(700, .1f, .2f, 2, .5f); return; }
        if (pressed[B_Y]) { asked ^= 1; sfx(620, .1f, .2f, 2, .5f); }
        if (settled && autoT <= 0) { ln = listed(l); if (ln && (pressed[B_LEFT] || pressed[B_RIGHT])) { int k = 0; for (i = 0; i < ln; i++) if (l[i] == sel) k = i; k = (k + (pressed[B_RIGHT] ? 1 : ln - 1)) % ln; sel = l[k]; sfx(560, .08f, .1f, 2, .4f); } if (pressed[B_A]) toggle(sel); if (pressed[B_B]) { b_press(); if (dlg() || mode != M_PLAY) return; } }
    }
    lift_move(dt); s = step(); (void)s; m = lift_mask(); n = lift_n();
    /* together in the lift */
    if (n >= 2 && !settled && absf(lv) > 20) pairT += dt; else if (settled && fx_on < 0) pairT = maxf(0, pairT - dt * .5f);
    { static int om; if (m != om) { om = m; pairT = 0; fx_k = 0; } }
    if (step()->type != S_TOP && step()->type != S_ALL) { for (i = 0; i < NMX; i++) if ((m >> MXA[i] & 1) && (m >> MXB[i] & 1) && pairT > .55f) { meet(i); if (i == MX_MELT && !settled) { G.at[FROST] = KITCHEN; gx[FROST] = 110; say(FROST, V_f4, 0); toast("A SCANDAL", "Frost melted! She is back in the kitchen, floor 1."); pairT = 0; } if (i == MX_BLOWN && !settled) { G.at[FOG] = LIBR; gx[FOG] = 110; say(FOG, V_g4, 0); toast("WHOOSH", "Wind blew Fog away! He is in the library, floor 4."); pairT = 0; } } }
    fx_on = mix_of(lift_mask()); if (pairT > .3f && fx_on >= 0) fx_k = minf(1, fx_k + dt * 1.5f); if (fx_on < 0) fx_k = 0; if (settled && fx_on >= 0 && fx_k > 0) pairT = 2;
    /* small talk on the ride */
    if (n && !settled && sayT <= 0 && step()->type != S_TOP) { chatT += dt; if (chatT > .5f) for (i = 0; i < NG; i++) if (m >> i & 1) { int k, any = 0; for (k = 0; k < 3; k++) if (RIDE[i][k].vo > 0 && !(rideseen[i] >> k & 1) && ((G.ev + k) % 2 || k == 0)) { rideseen[i] |= 1 << k; say(i, RIDE[i][k].vo, 0); any = 1; break; } if (any) { chatT = -14; break; } } }
    if (G.ev == 7 && arcT > 0) { arcT -= dt; if (settled && lastf == arcF && door > .6f) { arcN++; G.coins++; arcF = (arcF + 2 + (int)(rnd((int)(T * 60), 17) * 5)) % (GARDEN + 1); if (arcF == lastf) arcF = (arcF + 1) % (GARDEN + 1); sfx(784, .14f, .8f, 2, .6f); sfx(988, .14f, 1, 2, .6f); } if (arcT <= 0) { char a[80]; int rec = arcN > G.stars[7]; if (rec) G.stars[7] = arcN; snprintf(a, sizeof a, "%d bowls served. Best: %d.", arcN, G.stars[7]); toast(rec ? "NEW RECORD!" : "TIME IS UP", a); sfx(1046, .2f, 1.4f, 2, .6f); save_state(); } }
    if (G.ev < 7 && step()->type == S_CHASE && !settled && !dlg()) hot -= dt;
    /* has it happened? */
    s = step(); if (G.ev != 7 && !dlg() && autoT <= 0 && settled) {
        if (s->type == S_GUEST || s->type == S_GATHER) { int ok = 1; for (i = 0; i < NG; i++) if ((s->arg >> i & 1) && G.at[i] != s->fl) ok = 0; if (ok) finish_step(); }
        else if (s->type == S_CHASE) { hot -= dt; if (SEQ[s->arg][sc] == lastf && door > .6f) chase_hit(); }
        else if (s->type == S_GO && lastf == s->fl) { if (!G.six) { G.six = 1; sfx(90, .6f, 1.2f, 1.4f, 3); sfx(523, .15f, 2.4f, 2, .6f); A.rumble = .6f; fade = .4f; } finish_step(); }
        else if (s->type == S_ALL && n == 6) { G.st++; save_state(); toast("EVERYBODY IS IN", "Hold UP. All the way."); }
        else if (s->type == S_TOP && lastf == SIX) ending_start(); }
    cat_f = -1; if (G.ev < 7 && s->type == S_CHASE && s->arg == CH_CAT && SEQ[CH_CAT][sc] != 255) cat_f = SEQ[CH_CAT][sc]; if (G.ev < 7 && s->type == S_CHASE && s->arg == CH_CAT && dlg() && !qpost) cat_f = LIBR; tray = G.ev == 7 ? arcT > 0 : G.ev < 7 && s->type == S_CHASE && s->arg <= CH_TEA && !dlg();
    d = todo(); (void)d;
}
static void world_update(float dt)
{
    int f, i, k[NF] = { 0 }; T += dt; if (T > 5000) T -= 4000;
    cam += (ly + lv * .16f - cam) * minf(1, dt * 7); door += ((settled ? 1 : 0) - door) * minf(1, dt * 8); swayT += dt * 9; shake += ((absf(lv) / 160 * (lift_mask() >> WIND & 1 ? 2.2f : .7f)) - shake) * minf(1, dt * 4);
    for (f = 0; f < NF; f++) for (i = 0; i < NG; i++) rw[f][i] += ((G.at[i] == f) - rw[f][i]) * minf(1, dt * 1.8f);
    for (i = 0; i < NG; i++) if (G.at[i] >= 0) { int gap = 21, q; f = G.at[i]; { int c = 0; for (q = 0; q < NG; q++) c += G.at[q] == f; if (c > 3) gap = 88 / c; } { float tx = 88 + gap * k[f]++; gx[i] += clf(tx - gx[i], -70 * dt, 70 * dt); } }
    thFl = maxf(0, thFl - dt * 1.6f); { int m = lift_mask(), fq = nearestf(); if ((m >> THUNDER & 1) || G.at[THUNDER] == fq) { thNext -= dt; if (thNext < 0) { thNext = 5 + rnd((int)(T * 10), 3) * 6; thFl = .8f; thT = T; A.rumble = maxf(A.rumble, (m >> THUNDER & 1) ? .75f : .5f); } } }
    sixglow = maxf(0, sixglow - dt * .3f); if (sayT > 0) { sayT -= dt; if (!dlg()) talker = sayT > .8f || VX_.on ? say_who : -1; if (sayT <= 0 && !dlg()) talker = -1; } if (toastT > 0) toastT -= dt; if (perfT > 0) perfT -= dt; ambience();
}
static void tag(float x, float y, const char *s, u32 c) { int w = tw(0, s, 0); float x0 = clf(x - w / 2, 2, 236 - w); rect(x0 - 3, y - 1, w + 6, 14, INK, .85f); text(0, (int)x0, (int)y - 4, s, c, 1, 0); }
static int e_bell(const Step *s) { int f = SEQ[s->arg][sc]; return f == 255 ? -1 : f; }
static void hud(void)
{
    const Step *s = step(); Todo d = todo(); char b[80]; int yl = (int)(FLY + cam - ly), i; float bob = sn(T * 5) * 2;
    /* who is chosen */
    if (!dlg() && settled && sel >= 0 && autoT <= 0) { float x = gx[sel], y = yl - 47 - (sel == SUN ? -4 : 0) + bob; tag(clf(x, 30, 210), y - 15, SN[sel], CC[sel]); arrow(x, y + 4, 1, CC[sel]); }
    /* arrows to where the work is */
    if (!dlg() && G.guide == 2 && d.act == D_RIDE) { int tf = yB_of(d.fl), up = d.fl * FH > ly; for (i = 0; i < 3; i++) { float q = T * 1.6f + i * .33f; q -= fli(q); arrow(226, up ? 34 - q * 18 : 168 + q * 18, up ? 0 : 1, mixc(C(0x9a6a30), C(0xffe08a), 1 - absf(q * 2 - 1))); } tag(214, up ? 40 : 148, FN[d.fl], GOLD); if (tf > 20 && tf < VH + 40) { arrow(76 + bob, tf - 34, 2, C(0xffe08a)); } }
    if (!dlg() && G.guide == 2 && (d.act == D_TALK || d.act == D_GIVE)) { static const uint8_t sx[NF] = { 160, 212, 206, 212, 160, 212, 212, 160 }; arrow(sx[lastf], yl - 50 + bob, 1, C(0xffe08a)); tag(sx[lastf], yl - 66 + bob, "B", GOLD); }
    if (perfT > 0 && perfK && moved < 4) { static const char *PN[3] = { "", "Good stop", "PERFECT STOP +1" }; tag(66, yl + 6 - (1.3f - perfT) * 8, PN[perfK], perfK == 2 ? C(0xffe08a) : PALE); }
    /* floor and coins */
    { char c[24]; snprintf(c, sizeof c, "%d", G.coins); rect(208, 1, 32, 15, INK, .8f); disc(215, 8, 4, GOLD, 1); disc(214, 7, 2, C(0xfff0b0), 1); text(0, 222, -2, c, WARM, 1, 0); rect(0, 1, 20, 15, INK, .8f); text(0, 7, -2, FS[nearestf()], GOLD, 1, 0); }
    if (!dlg() && G.ev < 7 && s->type == S_CHASE) { int n = 0, q, x; const uint8_t *e = SEQ[s->arg]; while (e[n] != 255) n++; if (s->arg == CH_TUNE) { x = 120 - n * 9; rect(x - 6, 2, n * 18 + 12, 18, INK, .9f); for (q = 0; q < n; q++) { if (q == sc) rect(x + q * 18, 4, 16, 14, C(0xb02a40), 1); text(0, x + q * 18 + 5, 1, FS[e[q]], q < sc ? DIM : q == sc ? C(0xffffff) : WARM, 1, 0); } }
        else if (s->arg != CH_CAT) { snprintf(b, sizeof b, "%s %d of %d", s->arg == CH_TEA ? "Tea" : "Soup", minf(sc + 1, n), n); x = tw(0, b, 0); rect(60, 2, 122, 18, INK, .9f); text(0, 65, 0, b, WARM, 1, 0); rect(64, 15, 114, 3, C(0x4a2430), 1); if (hot > 0) rect(64, 15, 114 * cl01(hot / 13), 3, hot > 5 ? C(0xffa040) : C(0xe04a3a), 1); } }
    if (!dlg() && G.ev < 7 && s->type == S_CHASE && s->arg <= CH_TEA && e_bell(s) >= 0) { int yf = yB_of(e_bell(s)); if (yf > 40 && yf < VH + 30 && !settled) tag(130, yf - 50 + bob, "RING!", C(0xffe08a)); }
    if (toastT > 0) { float a = cl01(toastT * 2), sl = clf((toastT - 3.9f) * 60, 0, 20); int ln = wrap(0, 0, 0, 212, 14, toast2, 0, 0, 999); panel(8, 18 - sl, 224, 26 + ln * 14, .92f * a); { int w = tw(1, toast1, 0); text(1, 120 - w / 2, 18 - (int)sl, toast1, GOLD, a, 0); } wrap(0, 14, 38 - (int)sl, 212, 14, toast2, PALE, a, 999); }
    else if (sayT > 0 && !dlg() && say_t) { int ln = wrap(0, 0, 0, 212, 14, say_t, 0, 0, 999); float a = cl01(sayT * 3); rect(8, 18, 224, 18 + ln * 14, INK, .88f * a); rect(8, 18, 3, 18 + ln * 14, say_who < NCH ? CC[say_who] : GOLD, a); text(0, 15, 16, say_who < NCH ? CN[say_who] : "", say_who < NCH ? CC[say_who] : GOLD, a, 0); wrap(0, 15, 30, 212, 14, say_t, PALE, a, 999); }
    /* the guide */
    rect(0, VH, 240, 34, C(0x1e1026), 1); rect(0, VH, 240, 1, GOLD, 1); rect(0, VH + 2, 240, 1, GOLD, .3f);
    if (dlg()) return;
    if (G.ev == 7) { snprintf(b, sizeof b, "Meetings %d/15   Finds %d/7", __builtin_popcount(G.met), __builtin_popcount(G.finds)); text(0, 5, VH, b, WARM, 1, 0); if (arcT > 0) { snprintf(b, sizeof b, "Soup: %d   Time: %d", arcN, (int)arcT + 1); rect(60, 2, 122, 16, INK, .9f); textc(0, -1, b, WARM, 1, 0); if (d.act == D_RIDE) { todo_text(d, b, sizeof b); arrow(7, VH + 24, 3, C(0xffe08a)); text(0, 14, VH + 14, b, C(0xffe08a), 1, 0); } } else text(0, 5, VH + 14, lastf == KITCHEN && settled ? "B: start the soup race" : "X: guest book  Kitchen: soup race", GOLD, 1, 0); }
    else if (G.guide) { text(0, 5, VH, s->goal, WARM, 1, 0); if (G.guide == 2) { todo_text(d, b, sizeof b); arrow(7, VH + 24, 3, C(0xffe08a)); text(0, 14, VH + 14, b, C(0xffe08a), 1, 0); } else text(0, 5, VH + 14, "Y: tell me more", DIM, 1, 0); }
    else { text(0, 5, VH, FN[nearestf()], WARM, 1, 0); text(0, 5, VH + 14, "Y: what now?", DIM, 1, 0); }
    if (asked & 1) { int ln = wrap(0, 0, 0, 216, 15, s->why, 0, 0, 999); panel(4, 62, 232, 58 + ln * 15, .95f); text(1, 12, 64, "What now?", GOLD, 1, 0); wrap(0, 12, 88, 216, 15, s->why, PALE, 1, 999); textc(0, 98 + ln * 15, "Y: close", DIM, 1, 0); if (pressed[B_A] || pressed[B_B]) asked &= ~1; }
}
static void dlg_draw_actor(void)               /* before the light is worked out */
{
    int w = Q[qi].who, f; float in = sst(0, .22f, qt); if (w >= NCH) return; f = talker == w && ((int)(T * 9) & 1) ? 2 : fr4(w) == 2 ? 0 : fr4(w); clY0 = 0; clY1 = VH; { int X = (int)(192 + (1 - in) * 70); lclip(0, 0, W, VH); plight(X - 50, 96, 120, 0xffd8a8, .75f); plight(X + 44, 120, 60, 0x7090ff, .6f); blit(&BIG[w][f], X, w == WIND || w == YOU ? 196 : w == CAT ? 178 : w == SUN ? 200 : 216, 1, 1, 0, 0, T); }
}
static void dlg_draw(void)
{
    const char *t = q_text(); int w = Q[qi].who, c = (int)(qt * 38); u32 col = w < NCH ? CC[w] : GOLD; rect(0, 174, 240, 66, C(0x1e1026), .97f); rect(0, 174, 240, 1, GOLD, 1); rect(0, 176, 240, 1, GOLD, .3f);
    if (w < NCH) { int q = tw(0, CN[w], 0); rect(6, 166, q + 10, 15, C(0x1e1026), 1); rect(6, 166, q + 10, 1, col, 1); text(0, 11, 163, CN[w], col, 1, 0); }
    wrap(0, 8, 178, 226, 15, t, PALE, 1, c); if (c >= (int)strlen(t)) { arrow(230, 233 + sn(T * 6) * 1.5f, 1, GOLD); text(0, 208, 223, "A", GOLD, 1, 0); }
}
#include "extra.h"
static uint16_t out[W * H]; static SDL_Surface *screen; static int scale = 1;
static void frame(float dt)
{
    A.master = G.vol / 7.f * 1.05f; A.voice = G.voice; A.radio = 0; mt += dt; if (fade > 0) fade = maxf(0, fade - dt * 1.6f);
    switch (mode) {
    case M_TRAILER: trailer_frame(dt); break;
    case M_TITLE: title_frame(dt); break;
    case M_HELP: help_frame(dt); break;
    case M_CARD: card_frame(dt); break;
    case M_PLAY: world_update(dt); play_update(dt); if (mode != M_PLAY) { if (mode == M_NEWS) break; } actor_hook = dlg() ? dlg_draw_actor : 0; hotel_draw(); actor_hook = 0; hud(); if (dlg()) dlg_draw(); break;
    case M_PAUSE: pause_frame(dt); break;
    case M_BOOK: book_frame(dt); break;
    case M_NEWS: news_frame(dt); break;
    case M_END: end_frame(dt); break; }
    if (fade > 0) rect(0, 0, W, H, C(0x0c0612), fade);
}
static void present(void)
{
    int y, x; if (SDL_MUSTLOCK(screen)) SDL_LockSurface(screen);
    for (y = 0; y < H * scale; y++) { uint16_t *r = (uint16_t *)((uint8_t *)screen->pixels + y * screen->pitch); const uint16_t *s = out + (y / scale) * W; if (scale == 1) memcpy(r, s, W * 2); else for (x = 0; x < W * scale; x++) r[x] = s[x / scale]; }
    if (SDL_MUSTLOCK(screen)) SDL_UnlockSurface(screen); SDL_Flip(screen);
}
static void init_all(void) { sin_init(); noise_init(); render_init(); audio_init(); cast_bake(); rooms_bake(); fx_on = -1; defaults(); }
#ifdef TEST
#include "test.h"
#endif
static volatile sig_atomic_t lid; static char **g_argv; static void on_usr1(int s) { (void)s; lid = 1; }
static int in_game(void) { return mode == M_PLAY || mode == M_PAUSE || mode == M_BOOK || mode == M_CARD || mode == M_NEWS || (mode == M_END && !G.done); }
static void quit_for_lid(void)
{
#ifdef FUNKEY
    if (system("powerdown handle")) { }
#endif
    trailer_restore(); save_state(); { char p[480]; FILE *f; snprintf(p, sizeof p, "%s/resume", sdir); if (in_game() && (f = fopen(p, "w"))) fclose(f); } SDL_Quit();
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
    { char c[64]; snprintf(c, sizeof c, "pid record %d", (int)getpid()); if (system(c)) { } } snprintf(sdir, sizeof sdir, "/mnt/FunKey/.%s", APP); if (getenv("HB_DIR")) snprintf(sdir, sizeof sdir, "%s", getenv("HB_DIR"));
#else
    scale = getenv("SDL_VIDEODRIVER") ? 1 : 3; snprintf(sdir, sizeof sdir, "%s", getenv("HB_DIR") ? getenv("HB_DIR") : ".barometer");
#endif
    snprintf(spath, sizeof spath, "%s/save.txt", sdir); signal(SIGUSR1, on_usr1); init_all();
#ifdef TEST
    return test_main(argc, argv);
#endif
    load_state(); { char p[480]; FILE *f; snprintf(p, sizeof p, "%s/resume", sdir); if ((f = fopen(p, "r"))) { fclose(f); remove(p); if (has_save) { resume_game(); resumed = 1; } } }
    if (!resumed) { if (!G.seen_trailer) trailer_start(); else { mode = M_TITLE; set_music(); } }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
#ifdef FUNKEY
    screen = SDL_SetVideoMode(240, 240, 16, SDL_HWSURFACE | SDL_DOUBLEBUF);
#else
    screen = SDL_SetVideoMode(240 * scale, 240 * scale, 16, SDL_SWSURFACE); SDL_WM_SetCaption("HOTEL BAROMETER", NULL);
#endif
    if (!screen) return 1;
    SDL_ShowCursor(SDL_DISABLE); { SDL_AudioSpec w; memset(&w, 0, sizeof w); w.freq = SR; w.format = AUDIO_S16SYS; w.channels = 1; w.samples = 512; w.callback = audio_cb; if (SDL_OpenAudio(&w, NULL) == 0) SDL_PauseAudio(0); }
    last = SDL_GetTicks(); { int maxf_ = getenv("HB_FRAMES") ? atoi(getenv("HB_FRAMES")) : 0, n = 0;
    while (running) {
        uint32_t now = SDL_GetTicks(); float dt = (now - last) * .001f; SDL_Event e; last = now; if (dt > .09f) dt = .09f; if (dt < .001f) dt = .001f; memset(pressed, 0, sizeof pressed);
        while (SDL_PollEvent(&e)) { if (e.type == SDL_QUIT) running = 0; else if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) { int b = key_to_btn(e.key.keysym.sym); if (b >= 0) { if (e.type == SDL_KEYDOWN && !btn[b]) pressed[b] = 1; btn[b] = e.type == SDL_KEYDOWN; } } }
        if (lid) quit_for_lid();
        frame(dt); to565(out); present(); if (maxf_ && ++n >= maxf_) running = 0;
        { uint32_t sp_ = SDL_GetTicks() - now; if (sp_ < 30) SDL_Delay(30 - sp_); } } }
    trailer_restore(); if (in_game()) save_state(); SDL_CloseAudio(); SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
#endif
    return 0;
}
