/* SEA vs MILA - a game for the FunKey S (SDL 1.2, 240x240).  You are the sea. */
#include <SDL/SDL.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
static float rt_;
#define rt rt_
#include "gfx.h"
#include "audio.h"
#include "beach.h"
#include "art.h"
#include "game.h"
#define APP "seamila"
#define INK C(0x0e1a2c)
#define CREAM C(0xfff4dc)
#define TEAL C(0x7ce0dc)
#define AMBER C(0xffc050)
#define ROSE C(0xff8a70)
#define DIM C(0xa8bccc)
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
enum { M_TRAILER, M_TITLE, M_HOW, M_STORY, M_PLAY, M_WIN, M_FINDS, M_DAYS, M_PAUSE, M_CREDITS };
static struct { int stage, guide, vol, voice, seen_trailer, finished, freen, best[NDAY], stars[NDAY]; } G;       /* stage = day * 3 + (0 story before, 1 the day, 2 story after); 27 = the end */
static int mode, pmode, menu_i, page, has_save, confirm, replay, whyon, finds_from; static float mt, fade; static int introT;
static char toastS[110]; static float toastT; static void toast(const char *s, float t) { snprintf(toastS, sizeof toastS, "%s", s); toastT = t; }
static void trailer_start(void), enter_title(void), open_pause(void), save_state(void), title_picture(float t), logo(int y, float a, int amp);
static char sdir[400], spath[460];
/* ---- the beach of this moment, for the lid: sand and water in small numbers ---- */
static void world_save(void)
{
    char p[480]; FILE *f; int i, k; static int16_t q[NC]; snprintf(p, sizeof p, "%s/world.new", sdir); if (!(f = fopen(p, "wb"))) return; i = 0x5ea00003; fwrite(&i, 4, 1, f); i = sizeof S; fwrite(&i, 4, 1, f); fwrite(&G.stage, 4, 1, f); fwrite(&replay, 4, 1, f); fwrite(&S, sizeof S, 1, f); fwrite(&M, sizeof M, 1, f); fwrite(&tide, 4, 1, f); fwrite(&curth, 4, 1, f); fwrite(&builder, 4, 1, f);
    for (k = 0; k < 3; k++) { const float *a = k == 0 ? bh : k == 1 ? wh : orig; for (i = 0; i < NC; i++) q[i] = (int16_t)(clf(a[i], -100, 100) * 256); fwrite(q, 2, NC, f); } fwrite(hd, 1, NC, f); i = 0x600d; fwrite(&i, 4, 1, f); fclose(f); { char r[480]; snprintf(r, sizeof r, "%s/world.bin", sdir); remove(r); rename(p, r); }
}
static void world_forget(void) { char p[480]; snprintf(p, sizeof p, "%s/world.bin", sdir); remove(p); }
static int world_load(void)
{
    char p[480]; FILE *f; int i = 0, k, th = 0, ok = 0, st = -1, rp = 0; static int16_t q[NC]; float td = 0, bu = 0; snprintf(p, sizeof p, "%s/world.bin", sdir); if (!(f = fopen(p, "rb"))) return 0;
    if (fread(&i, 4, 1, f) == 1 && i == 0x5ea00003 && fread(&i, 4, 1, f) == 1 && i == (int)sizeof S && fread(&st, 4, 1, f) == 1 && fread(&rp, 4, 1, f) == 1 && (rp || st == G.stage)) {
        static uint8_t keepS[sizeof S], keepM[sizeof M]; ok = fread(keepS, sizeof S, 1, f) == 1 && fread(keepM, sizeof M, 1, f) == 1 && fread(&td, 4, 1, f) == 1 && fread(&th, 4, 1, f) == 1 && fread(&bu, 4, 1, f) == 1; beach_reset(0);
        for (k = 0; k < 3 && ok; k++) { float *a = k == 0 ? bh : k == 1 ? wh : orig; ok = fread(q, 2, NC, f) == NC; for (i = 0; i < NC && ok; i++) a[i] = q[i] * (1.f / 256); } if (ok) ok = fread(hd, 1, NC, f) == NC && fread(&i, 4, 1, f) == 1 && i == 0x600d && th >= 0 && th < NTH;
        if (ok) { memcpy(&S, keepS, sizeof S); memcpy(&M, keepM, sizeof M); if (S.day < 0 || S.day >= NDAY || S.nfl > 4) ok = 0; else { tide = td; builder = bu; theme(th); art_theme(); milacoat = S.day == 7; S.charging = S.pullon = 0; S.ch = 0; replay = rp; shells(); for (i = 0; i < NC; i++) srf[i] = bh[i] + wh[i]; } } }
    fclose(f); return ok;
}
static int in_play(void) { return mode == M_PLAY || (mode == M_PAUSE && pmode == M_PLAY) || (mode == M_FINDS && finds_from == M_PAUSE && pmode == M_PLAY); }
static void save_state(void)
{
    char tmp[480]; FILE *f; int i; mkdir(sdir, 0755); snprintf(tmp, sizeof tmp, "%s.new", spath); f = fopen(tmp, "w"); if (!f) return;
    fprintf(f, "1 %d %d %d %d %d %d %d %u\n", G.stage, G.guide, G.vol, G.voice, G.seen_trailer, G.finished, G.freen, gfound); for (i = 0; i < NDAY; i++) fprintf(f, "%d %d ", G.best[i], G.stars[i]); fprintf(f, "\n"); fclose(f); remove(spath); rename(tmp, spath);
}
static void defaults(void) { int a = G.guide, v = G.vol, o = G.voice, t = G.seen_trailer; memset(&G, 0, sizeof G); G.guide = a; G.vol = v; G.voice = o; G.seen_trailer = t; replay = 0; }
static int load_state(void)
{
    FILE *f = fopen(spath, "r"); int v = 0, i, bad = 0; if (!f) return 0;
    if (fscanf(f, "%d %d %d %d %d %d %d %d %u", &v, &G.stage, &G.guide, &G.vol, &G.voice, &G.seen_trailer, &G.finished, &G.freen, &gfound) != 9 || v != 1) bad = 1; for (i = 0; i < NDAY && !bad; i++) if (fscanf(f, "%d %d", &G.best[i], &G.stars[i]) != 2) bad = 1;
    fclose(f); if (!bad && (G.stage < 0 || G.stage > 27)) bad = 1; if (bad) { G.guide = 1; G.vol = 2; G.voice = 3; G.seen_trailer = 0; gfound = 0; defaults(); return 0; } G.guide &= 1; G.vol &= 3; G.voice &= 3; G.finished &= 1; gfound &= 0xffffff; if (G.freen < 0) G.freen = 0; return 1;
}
/* ---- text ---- */
static int wrap(int f, const char *s, int x, int y, int w, int lh, u32 c, float a, int draw)      /* returns the number of lines; x < 0: centred */
{
    char ln[90]; int n = 0, cw = 0, lines = 1, k, i; ln[0] = 0;
#define PUT_ if (draw) text(f, x < 0 ? 120 - tw(f, ln, 0) / 2 : x, y, ln, c, a, 0)
    while (*s) { char wd[44]; int ww; k = 0; while (*s == ' ') s++; while (*s && *s != ' ' && k < 42) wd[k++] = *s++; wd[k] = 0; if (!k) break; ww = tw(f, wd, 0);
        if (n && cw + ww + 5 > w) { PUT_; y += lh; lines++; n = 0; cw = 0; ln[0] = 0; }
        if (n) ln[n++] = ' '; for (i = 0; i < k && n < 88; i++) ln[n++] = wd[i]; ln[n] = 0; cw = tw(f, ln, 0); }
    if (n) PUT_; return lines;
}
static void shade_box(int y0, int y1, u32 c, float a) { int y; for (y = y0; y < y1; y++) if (y >= 0 && y < H) span(y, 0, W, c, a); }
static void soft_box(int y0, int y1, float a) { int y; for (y = y0; y < y1; y++) span(y, 0, W, INK, a * (y0 <= 0 ? minf(1, (y1 - y) * .12f) : minf(1, (y - y0 + 1) * .12f))); }
static void button(int x, int y, const char *s, u32 c) { int w = tw(2, s, 0) + 8; if (w < 16) w = 16; rect(x + 1, y, w - 2, 15, c, 1); rect(x, y + 1, w, 13, c, 1); text(2, x + (w - tw(2, s, 0)) / 2, y - 2, s, INK, 1, 0); }
static void arrow(float x, float y, int dir, float s, u32 c, float a) { static const float Q[4][6] = { { 0, -1, -.9f, .6f, .9f, .6f }, { 0, 1, -.9f, -.6f, .9f, -.6f }, { -1, 0, .6f, -.9f, .6f, .9f }, { 1, 0, -.6f, -.9f, -.6f, .9f } }; const float *q = Q[dir]; tri(x + q[0] * s * 1.4f + 1, y + q[1] * s * 1.4f + 1, x + q[2] * s * 1.4f + 1, y + q[3] * s * 1.4f + 1, x + q[4] * s * 1.4f + 1, y + q[5] * s * 1.4f + 1, C(0), a * .5f); tri(x + q[0] * s, y + q[1] * s, x + q[2] * s, y + q[3] * s, x + q[4] * s, y + q[5] * s, c, a); }
static void shell(float x, float y, float r, int on) { u32 c = on ? C(0xffb890) : C(0x3a4a60), d = on ? C(0xc86850) : C(0x2a3648); int k; half(x, y + r * .7f, r * 1.1f, r * 1.7f, c, 1); rect(x - r * .35f, y + r * .6f, r * .7f, r * .4f, c, 1); for (k = -2; k <= 2; k++) cap(x, y + r * .7f, .5f, x + k * r * .42f, y - r * (.75f - absf(k) * .16f), .5f, d, .8f); }
/* ---- the look of film: a soft S curve, cool in the shade and warm in the light, and fine grain ---- */
static uint8_t lut_[3][256]; static int lutth = -1;
static void grade(int th)
{
    int i, k; static const float SH_[NTH][3] = { { .004f, .004f, .03f }, { -.004f, .008f, .03f }, { .012f, .0f, .03f }, { .0f, .006f, .02f }, { .016f, -.002f, .034f }, { .01f, -.002f, .05f }, { -.012f, .004f, .04f }, { -.004f, .008f, .03f } }; if (lutth == th || th < 0) return; lutth = th;
    for (i = 0; i < 256; i++) { float x = i / 255.f, y = x * 1.10f, s; y = y * (2.51f * y * .6f + .45f) / (y * (2.43f * y * .6f + .59f) + .44f) * 1.05f; y = mixf(x, y, .6f); s = (1 - x) * (1 - x); for (k = 0; k < 3; k++) { static const float WM[3] = { .018f, .006f, -.016f }; lut_[k][i] = (uint8_t)(cl01(y + SH_[th][k] * s + WM[k] * x * x) * 255); } }
}
static uint16_t out[W * H];
static void film565(void)
{
    static const uint8_t B[4][4] = { { 0, 4, 1, 5 }, { 6, 2, 7, 3 }, { 1, 5, 0, 4 }, { 7, 3, 6, 2 } }; int x, y; static u32 g_; g_ = g_ * 1664525u + 1013904223u; grade(curth);
    for (y = 0; y < H; y++) { const u32 *p = fb + y * W; uint16_t *q = out + y * W; const uint8_t *b = B[y & 3], *n = ntex + ((y * 5 + (g_ >> 24)) & 255) * 256; int o = (g_ >> 16) & 255;
        for (x = 0; x < W; x++) { u32 c = p[x]; int d = b[x & 3] + ((n[(x * 7 + o) & 255] - 128) >> 6), r = lut_[0][(c >> 16) & 255] + d, g = lut_[1][(c >> 8) & 255] + (d >> 1), l = lut_[2][c & 255] + d;
            r = r > 255 ? 255 : r < 0 ? 0 : r; g = g > 255 ? 255 : g < 0 ? 0 : g; l = l > 255 ? 255 : l < 0 ? 0 : l; q[x] = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (l >> 3)); } }
}
static void set_song(int s, int bpm, float mus) { if (A.song != s) { A.song = s; mu_i = -1; mu_t = 1; } A.bpm = bpm; A.music = mus; }
static void ambience(float surf, float rain, float wind) { A.surf = surf; A.rain = rain; A.wind = wind; }
#include "story.h"

/* ---- a day on the screen ---- */
static void friend_icon(int x, int y, float full) { int k = S.friend_; u32 c = full >= 1 ? CREAM : DIM; if (!k) return; rect(x, y, 34, 17, INK, .62f); rect(x + 1, y + 14, 32 * full, 2, full >= 1 ? AMBER : TEAL, 1); if (k == F_LOG) { cap(x + 20, y + 9, 3, x + 29, y + 7, 3, C(0x9c6438), full >= 1 ? 1 : .5f); disc(x + 29, y + 7, 2.4f, C(0xd8a870), full >= 1 ? 1 : .5f); } else if (k == F_RAIN) { disc(x + 21, y + 7, 3.4f, C(0xc8d8e8), full >= 1 ? 1 : .5f); disc(x + 26, y + 6, 4, C(0xe8f0f8), full >= 1 ? 1 : .5f); cap(x + 21, y + 10, .5f, x + 20, y + 13, .5f, TEAL, 1); cap(x + 26, y + 10, .5f, x + 25, y + 13, .5f, TEAL, 1); } else { half(x + 24, y + 12, 8, 7, C(0xf0c860), full >= 1 ? 1 : .5f); } text(2, x + 4, y - 2, "X", c, 1, 0); }
#define AZ (S.day == 7 ? 40 : 20)
static void aim_ring(float t)
{
    float Y = prjy(tide, AZ), X = prjx(S.aim, AZ), r = 8 + 9 * S.ch; int j; for (j = -3; j <= 3; j++) { float w = r * 1.6f; if (absf(j) < 3) { px((int)(X - w), (int)Y + j, CREAM, .7f); px((int)(X + w), (int)Y + j, CREAM, .7f); } } ring(X, Y, r, 1.6f, S.ch >= 1 ? AMBER : CREAM, .9f); if (S.ch > 0) { ell(X, Y, r * minf(1, S.ch), r * .8f * minf(1, S.ch), mixc(TEAL, AMBER, S.ch >= 1), .55f); } arrow(X, Y - r - 6 - 2 * sn(t * 6), 0, 5, CREAM, .9f);
        if (S.pullon) for (j = 0; j < 5; j++) { float u = rt * 1.6f + j * .2f; u -= fli(u); cap(prjx(S.aim - 8 + j * 4, 60), prjy(tide + 1, 64 - u * 30), .8f, prjx(S.aim - 8 + j * 4, 60), prjy(tide + 1, 58 - u * 30), .4f, CREAM, .8f * (1 - u)); }
}
static void play_view(float dt, int hud)
{
    Now_ n; int d = S.day, k; float t = rt; const Day *D_ = &DAY[d]; int gm = D_->gm; now_(&n); (void)dt;
    cam_game(); if (d == 7) cam_mix(CA_STORM, CA_STORM, 0); if (camshake > 0) camshake = maxf(0, camshake - dt * 9); view_step(); render_beach(t, 0);
    /* where you stand: a ring of light on the water, and the road to the arrow */
    if (hud) aim_ring(t); if (S.bigT > 0) { S.bigT -= dt; if (hud) { int yy = (int)(prjy(tide, AZ) - 44 - (1 - S.bigT) * 16); text(1, (int)clf(prjx(S.aim, AZ) - tw(1, "Big wave!", 0) / 2, 4, 236 - tw(1, "Big wave!", 0)), yy, "Big wave!", AMBER, minf(1, S.bigT * 3), 0); } }
    if (gm == GM_STORM && (S.calmT > 0 || S.caught)) { float X = prjx(S.swx, AZ), a = .5f + .5f * sn(t * 9); for (k = 0; k < 3; k++) arrow(X, 206 - k * 13 - (int)(t * 20) % 13, 0, 8 - k, ROSE, .5f + .5f * a); }
    draw_things(t, hud); if (d == 7) for (k = 0; k < 40; k++) { float u = rnd(k, 5) + t * 1.7f, v = rnd(k, 6) + t * 2.6f; u -= fli(u); v -= fli(v); cap(260 - u * 280, v * 240, .4f, 254 - u * 280, v * 240 + 9, .3f, C(0xc8d8ec), .35f); }
    if (S.won && gm == GM_FLAGS && S.winT < 2.5f) for (k = 0; k < 30; k++) { float a = k * 2.39f, r = S.winT * (30 + 60 * rnd(k, 3)); disc(120 + cs(a) * r, 110 + sn(a) * r * .7f + S.winT * S.winT * 14, 1.6f, k & 1 ? cfoam : TEAL, maxf(0, 1 - S.winT * .4f)); }
    light_apply(0); if (!hud) return;
    /* the arrow over the goal */
    if (G.guide && !S.won && gm != GM_STORM && S.tgt >= 0) { float X = prjx(S.fx[S.tgt], S.fz[S.tgt]), Y = prjy(gs(S.fx[S.tgt], S.fz[S.tgt]), S.fz[S.tgt]) - (gm == GM_FLAGS ? 24 : gm == GM_FILL ? 28 : 12) + 3 * sn(t * 5); arrow(X, Y, 1, 7, AMBER, 1); { float gx = prjx(n.tx, 40); if (absf(n.tx - S.aim) > 5) { int j; for (j = 1; j < 7; j++) { float u = (j + t * 2 - fli(t * 2)) / 7.f; disc(mixf(prjx(S.aim, 20), gx, u), mixf(prjy(tide, 20), prjy(tide, 40), u), 2, AMBER, .9f); } arrow(prjx(S.aim, 20) + (n.tx > S.aim ? 26 : -26) + 2 * sn(t * 8), prjy(tide, 20), n.tx > S.aim ? 3 : 2, 9, AMBER, 1); } } }
    if (gm == GM_STORM && G.guide && n.act == 0) arrow(prjx(S.aim, AZ) + (n.tx > S.aim ? 28 : -28) + 2 * sn(t * 8), prjy(tide, AZ), n.tx > S.aim ? 3 : 2, 9, AMBER, 1);
    soft_box(0, 24, .70f); { char b[60]; int left = 0; for (k = 0; k < S.nfl; k++) left += S.fon[k]; if (S.free) snprintf(b, sizeof b, "Castle %d: %d flag%s left", S.freeN + 1, left, left == 1 ? "" : "s"); else if (gm == GM_FLAGS && S.nfl > 1) snprintf(b, sizeof b, "%s: %d left", left < S.nfl ? "Wash away the flags" : D_->goal, left); else if (gm == GM_PAGES || gm == GM_FILL) snprintf(b, sizeof b, "%s: %d of 3", gm == GM_PAGES ? "Find her pages" : "Bring sand", S.nfl - left); else snprintf(b, sizeof b, "%s", D_->goal); if (gm == GM_FLAGS && S.nfl > 1 && !S.free) snprintf(b, sizeof b, "Wash away the flags: %d left", left); text(0, 6, -1, b, CREAM, 1, 0); }
    /* the tide, or the dune */
    { float u = gm == GM_STORM ? S.house : gm == GM_FLAGS ? 1 - S.tideT / D_->secs : -1; if (u >= 0) { rect(230, 30, 6, 74, INK, .6f); rect(231, 31 + 72 * (1 - cl01(u)), 4, 72 * cl01(u), gm == GM_STORM ? (u < .4f ? ROSE : AMBER) : u < .2f ? ROSE : TEAL, 1); if (gm == GM_FLAGS) { cap(228, 110, .8f, 231, 107, .8f, TEAL, 1); cap(231, 107, .8f, 234, 110, .8f, TEAL, 1); cap(234, 110, .8f, 237, 107, .8f, TEAL, 1); } else { tri(227, 112, 239, 112, 233, 106, AMBER, 1); rect(229, 112, 8, 5, AMBER, 1); } } }
    if (S.friend_) friend_icon(4, 28, S.frT); if (D_->pull && S.stam < .98f) { rect(4, 50, 34, 5, INK, .6f); rect(5, 51, 32 * S.stam, 3, C(0x9cd0ff), 1); }
    if (G.guide) { soft_box(214, 240, .74f); { static const char *BN[6] = { 0, "A", "A", "B", "X", 0 }; int x = 6; if (n.act == 0) { arrow(13, 228, n.tx > S.aim ? 3 : 2, 6, AMBER, 1); x = 26; } else if (BN[n.act]) { button(6, 220, BN[n.act], n.act == 3 ? C(0x9cd0ff) : n.act == 4 ? AMBER : TEAL); x = 28; } text(0, x, 217, n.s, n.act == 2 ? AMBER : CREAM, 1, 0); } text(2, 236 - tw(2, "Y: ?", 0), 219, "Y: ?", DIM, .9f, 0); }
    if (S.lowT > 0) { float a = minf(1, S.lowT); shade_box(84, 146, INK, .72f * a); if (d == 7) { textc(1, 86, "The dune is broken!", ROSE, a, 0); textc(0, 112, "Mila put sand back. Hold on!", CREAM, a, 0); } else { textc(1, 84, "The tide goes out", TEAL, a, 0); textc(0, 106, "But it always comes back.", CREAM, a, 0); textc(0, 124, "And now you are stronger.", CREAM, a, 0); } }
}
static void play_frame(float dt)
{
    int k; const Day *D_ = &DAY[S.day]; if (pressed[B_MENU] || pressed[B_START]) { open_pause(); return; }
    if (whyon) { play_view(0, 0); shade_box(0, 240, INK, .80f); textc(1, 5, S.free ? "Free beach" : D_->name, TEAL, 1, 0); wrap(0, D_->help, 12, 34, 218, 18, CREAM, 1, 1); button(12, 219, "A", TEAL); text(0, 34, 216, "go on", CREAM, 1, 0); if (pressed[B_A] || pressed[B_B] || pressed[B_Y]) { whyon = 0; } return; }
    if (pressed[B_Y]) { whyon = 1; sfx(880, .1f, .3f, 2, .6f); return; }
    if (introT > 0 && !S.won) { if (mt > 3.5f || pressed[B_A] || pressed[B_B]) { introT = 0; if (mt < 3.5f) pressed[B_A] = 0; } }
    { float v = (btn[B_L] || btn[B_R]) ? 90 : 58; if (btn[B_LEFT] || btn[B_L]) S.aim -= v * dt; if (btn[B_RIGHT] || btn[B_R]) S.aim += v * dt; S.aim = clf(S.aim, 14, 146); }
    S.pullon = 0;
    if (!S.won && !introT) {
        if (D_->gm == GM_STORM) { if (pressed[B_A]) toast("No waves now! Hold B.", 1.6f); }
        else { if (btn[B_A] && !S.charging && S.cool <= 0) { S.charging = 1; S.ch = .05f; S.full = 0; } if (S.charging) { S.ch = minf(1, S.ch + dt * .95f); if (S.ch >= 1) { if (S.full == 0) sfx(1240, .07f, .2f, 2, .5f); S.full += dt; } { int x, z; for (z = 24; z < 52; z++) for (x = (int)S.aim - 12; x <= S.aim + 12; x++) if (x > 0 && x < GW) { int i = IX(x, z); qz[i] -= minf(wh[i], 2) * .006f * S.ch; } } if (!btn[B_A]) { S.charging = 0; if (S.ch > .12f) do_wave(S.ch * (D_->gm == GM_FILL ? .85f : 1)); S.ch = 0; } } }
        if (D_->pull && btn[B_B] && !S.charging) { if (S.stam > 0) { S.pullon = 1; S.stam -= dt * (D_->gm == GM_STORM ? .12f : .55f); if (D_->gm != GM_STORM) pull_at(S.aim, 1); if (S.stam <= 0) S.stam = -.12f; } } else if (!btn[B_B]) S.stam = minf(1, S.stam + dt * .8f); if (pressed[B_B] && !D_->pull) toast("B comes later. Use A.", 1.6f);
        if (D_->friends) { if (pressed[B_X]) { if (S.frT < 1) toast("Wait a little.", 1); else do_friend(); } } else if (pressed[B_X]) toast(S.day < 3 ? "X comes later." : "No friends today.", 1.4f); }
    else S.charging = 0;
    { int f0 = 0, f1 = 0; for (k = 0; k < S.nfl; k++) f0 += S.fon[k]; step_play(dt, 0); for (k = 0; k < S.nfl; k++) f1 += S.fon[k]; if (f1 < f0) { camshake = D_->gm == GM_FLAGS ? 3 : 0; if (D_->gm == GM_PAGES) toast(S.nfl - f1 == 1 ? "A page! What is this?" : S.nfl - f1 == 2 ? "Page two. More numbers." : "The last page!", 2.5f); else if (D_->gm == GM_FILL) toast("This piece of beach is back!", 2.2f); else if (f1) toast("One flag down!", 1.8f); world_save(); save_state(); } }
    if (S.pops) { char b[110]; snprintf(b, sizeof b, "%s. %s", FIND[S.pops - 1].n, FIND[S.pops - 1].t); toast(b, 4.5f); S.pops = 0; ding(1, .15f); ding(3, .15f); ding(5, .15f); save_state(); }
    A.crash = minf(.55f, foamsum * 1.3f) + (S.pullon ? .10f : 0); A.surf = S.day == 7 ? .8f : .35f; A.rain = S.day == 7 ? .8f : S.clT > .5f && S.clT < 5.2f ? .7f : 0; A.wind = S.day == 7 ? .8f : .04f;
    if (M.st == MI_FLEE || M.st == MI_NONE) { } { static float gt; gt -= dt; if (gt < 0) { gt = 6 + 7 * rnd((int)(rt * 5), 2); if (S.day != 7) seagull_cry(); } }
    play_view(dt, 1);
    if (introT && !S.won) { float a = minf(1, minf(mt * 4, (3.5f - mt) * 3)); char b[70]; shade_box(70, 150, INK, .78f * a); if (S.free) snprintf(b, sizeof b, "Castle %d", S.freeN + 1); else snprintf(b, sizeof b, "%s: %s", D_->day, D_->name); textc(1, 76, b, TEAL, a, 0); if (S.free) snprintf(b, sizeof b, "Wash away %d flags", S.nfl); else snprintf(b, sizeof b, "%s", D_->goal); textc(0, 104, b, CREAM, a, 0); textc(0, 124, S.day == 1 ? "New: B pulls the sand away" : S.day == 3 ? "New: X sends a tree" : S.day == 4 ? "New: X sends the rain" : S.day == 7 ? "Hold B to stop the waves" : S.day == 8 ? "A carries sand. X: more sand" : "A makes a wave", AMBER, a, 0); }
    if (toastT > 0) { float a = minf(1, toastT * 3); int l = wrap(0, toastS, 0, 0, 200, 17, 0, 0, 0), y = 158; if (introT) return; shade_box(y, y + 8 + l * 17, INK, .72f * a); wrap(0, toastS, -1, y + 1, 200, 17, AMBER, a, 1); if (S.charging || btn[B_LEFT] || btn[B_RIGHT]) aim_ring(rt); }
    if (S.won && S.winT > (D_->gm == GM_FLAGS ? 3.2f : 2.4f)) { int s = 1; if (S.tides == 0 && S.lost == 0) s |= 2; { int j, all = 1; for (j = 0; j < 3; j++) { int id = S.day == 8 ? 21 + j : S.day * 3 + j; if (!(gfound >> id & 1)) all = 0; } if (S.day == 7 || S.free) all = S.lost == 0; if (all) s |= 4; }
        page = s; world_forget(); if (S.free) { G.freen = S.freeN + 1; } else { G.stars[S.day] |= s; if (!G.best[S.day] || (int)S.t < G.best[S.day]) G.best[S.day] = (int)S.t; if (!replay) G.stage = S.day * 3 + 2; } save_state(); mode = M_WIN; mt = 0; fade = .6f; set_song(SG_SEA, 84, .8f); }
}
/* ---- going through the days ---- */
static void go_day(int d, int resume) { if (!resume) { if (d >= NDAY) free_build(G.freen); else day_build(d); introT = 1; } else introT = 0; mode = M_PLAY; mt = 0; fade = 1; whyon = 0; toastT = 0; camshake = 0; vox_stop(); { const Day *D_ = &DAY[S.day]; static const int8_t KU[NDAY] = { 0, 2, -2, 3, -4, 0, 0, 0, 2 }; keyup = KU[S.day]; set_song(D_->song, D_->bpm, .75f); } ambience(.35f, 0, .04f); menu_i = 0; }
static void go_stage(void)
{
    int d = G.stage / 3, k = G.stage % 3; save_state(); if (G.stage >= 27) { mode = M_CREDITS; G.finished = 1; mt = 0; fade = 1; keyup = 0; set_song(SG_HAPPY, 84, .9f); ambience(.4f, 0, .04f); save_state(); return; }
    if (k == 1) { go_day(d, 0); return; } keyup = 0; if (d == 7 && k == 0) set_song(SG_STORM, 92, .8f); else if (d == 5 && k == 2) set_song(SG_QUIET, 60, .8f); else if (d == 8 && k == 2) set_song(SG_HAPPY, 84, .8f); else set_song(d == 6 || d == 7 ? SG_QUIET : SG_SEA, d == 6 || d == 7 ? 62 : 80, .75f); ambience(d == 7 && k == 0 ? .9f : .45f, d == 7 && k == 0 ? .5f : 0, d == 7 && k == 0 ? .8f : .05f); A.crash = .06f; story_start(d * 2 + (k == 2));
}
static void advance(void) { G.stage++; go_stage(); }
static void enter_title(void) { mode = M_TITLE; mt = 0; menu_i = 0; confirm = 0; fade = 1; vox_stop(); keyup = 0; set_song(SG_SEA, 80, .8f); ambience(.5f, 0, .05f); A.crash = .06f; replay = 0; }
static void open_pause(void) { pmode = mode; mode = M_PAUSE; menu_i = 0; confirm = 0; if (pmode == M_PLAY) { S.charging = 0; S.ch = 0; world_save(); } save_state(); }
static int menu(const char **it, int n, int y, int lh, u32 c) { int i; if (pressed[B_UP]) { menu_i = (menu_i + n - 1) % n; sfx(700, .1f, .1f, 2, 1); confirm = 0; } if (pressed[B_DOWN]) { menu_i = (menu_i + 1) % n; sfx(760, .1f, .1f, 2, 1); confirm = 0; } if (menu_i >= n) menu_i = n - 1; for (i = 0; i < n; i++) { if (i == menu_i) { shade_box(y + i * lh - 1, y + i * lh + lh - 1, c, .26f); disc(120 - tw(0, it[i], 0) / 2 - 12, y + i * lh + 10, 3.4f, c, 1); } textc(0, y + i * lh - 1, it[i], i == menu_i ? CREAM : C(0xc0d0dc), 1, 0); } return pressed[B_A] || pressed[B_START]; }
static void logo(int y, float a, int amp)
{
    int w1 = tw(3, "SEA", 2), x = 14, o = (int)((1 - a) * 20), i; const char *m = amp ? "&" : "vs"; if (a <= 0) return; (void)i;
    text(3, x + 3, y + 3 - o, "SEA", C(0x0a3448), a * .8f, 2); text(3, x, y - o, "SEA", CREAM, a, 2); { int yy, xx; for (yy = 0; yy < 58; yy++) for (xx = x; xx < x + w1; xx++) { int Y = y - o + yy; if ((unsigned)Y < H && yy > 34 + 2 * sn(xx * .16f + rt * 2) && (fb[Y * W + xx] & 0xffffff) == (CREAM & 0xffffff)) fb[Y * W + xx] = mixc(TEAL, C(0x2a9cb0), (yy - 34) / 20.f); } }
    text(1, x + w1 + 10, y + 21 - o, m, INK, a * .6f, 0); text(1, x + w1 + 8, y + 19 - o, m, AMBER, a, 0); { int x2 = x + 74; text(3, x2 + 3, y + 47 - o, "MILA", C(0x5a1c28), a * .8f, 2); text(3, x2, y + 44 - o, "MILA", C(0xff7058), a, 2); }
}
static void title_picture(float t) { paint_sea(TH_GOLD, t, 104, 198, 150, 0, .15f); bigmila(58, 233, 1.12f, .7f, t, G.stage >= 27 && mode != M_TRAILER); gull((int)(200 + 16 * sn(t * .3f)), 40 + (int)(5 * sn(t * .8f)), 1, -1, (int)(t * 4) % 6 < 2, 1); }
static void title_frame(float dt)
{
    const char *it[8]; int id[8], n = 0, i; (void)dt; title_picture(rt); light_apply(0); if (has_save && G.stage < 27 && G.stage > 0) { it[n] = "Go on"; id[n++] = 0; } it[n] = confirm ? "Start again? A: yes" : G.stage > 0 ? "New game" : "Start"; id[n++] = 1; if (G.finished) { it[n] = "Free beach"; id[n++] = 2; } if (G.stage > 2 || G.finished) { it[n] = "Days"; id[n++] = 3; } if (gfound) { it[n] = "Found"; id[n++] = 4; } it[n] = "Trailer"; id[n++] = 5; it[n] = "Quit"; id[n++] = 6;
    logo(4, minf(1, mt * 1.5f), G.stage >= 27);
    if (pressed[B_UP]) { menu_i = (menu_i + n - 1) % n; sfx(700, .1f, .1f, 2, 1); confirm = 0; } if (pressed[B_DOWN]) { menu_i = (menu_i + 1) % n; sfx(760, .1f, .1f, 2, 1); confirm = 0; } if (menu_i >= n) menu_i = n - 1;
    { int y0 = 236 - n * 18, x = 118; for (i = y0 - 4; i < 240; i++) span(i, x - 8, W, INK, .62f * minf(1, (i - y0 + 5) * .2f)); for (i = 0; i < n; i++) { if (i == menu_i) { rect(x - 8, y0 + i * 18, W, 18, TEAL, .28f); disc(x, y0 + i * 18 + 9, 3, TEAL, 1); } text(confirm && i == menu_i ? 2 : 0, x + 9, y0 + i * 18 - 1, it[i], i == menu_i ? CREAM : C(0xc0d0dc), 1, 0); } }
    if ((pressed[B_A] || pressed[B_START]) && mt > .2f) { int k = id[menu_i]; sfx(990, .16f, .3f, 2, 1);
        if (k == 0) { if (G.stage % 3 == 1 && world_load() && !replay) go_day(S.day, 1); else { replay = 0; go_stage(); } } else if (k == 1) { if (G.stage > 0 && G.stage < 27 && !confirm) { confirm = 1; return; } { int f = G.finished, fr = G.freen, b[NDAY], s[NDAY]; memcpy(b, G.best, sizeof b); memcpy(s, G.stars, sizeof s); defaults(); if (f) { G.finished = f; G.freen = fr; memcpy(G.best, b, sizeof b); memcpy(G.stars, s, sizeof s); } else gfound = 0; } world_forget(); has_save = 1; mode = M_HOW; page = 0; mt = 0; fade = 1; }
        else if (k == 2) { replay = 1; go_day(NDAY, 0); } else if (k == 3) { mode = M_DAYS; menu_i = 0; mt = 0; fade = 1; } else if (k == 4) { mode = M_FINDS; finds_from = M_TITLE; page = 0; mt = 0; fade = 1; } else if (k == 5) trailer_start(); else running = 0; }
    if (pressed[B_MENU]) menu_i = n - 1;
}
static void resume_game(void) { if (world_load()) { go_day(S.day, 1); toast("Go on!", 1); return; } if (G.stage >= 27) enter_title(); else { replay = 0; go_stage(); } }
static void how_frame(float dt)
{
    static const char *H_[3] = { "What is this?", "The goal", "The buttons" }; int i; (void)dt; if (page == 0) { paint_sea(TH_MORN, rt, 60, 260, 180, 0, .3f); bigmila(-60, 0, 1, 0, 0, 0); } else if (page == 1) { if (mt < .04f) { day_build(1); S.t = 1; } cam_mix(CA_GAME, CA_GAME, 0); world_step(dt); S.t += dt; view_step(); render_beach(rt, 0); draw_things(rt, 0); } else paint_sea(TH_NOON, rt, 40, 260, 180, 0, .2f); light_apply(0); shade_box(0, 240, INK, page == 1 ? .20f : page == 2 ? .52f : .30f); shade_box(0, 26, INK, .5f); textc(1, 2, H_[page], TEAL, 1, 0);
    if (page == 0) { boat(150, 78, .9f, .08f * sn(rt * 2)); shade_box(98, 212, INK, .5f); wrap(0, "You are the sea. A big, old, proud sea. On your beach there is a girl. Mila, 7 years old. She builds castles of sand, and she says: the sea stops here.", 12, 100, 218, 18, CREAM, 1, 1); }
    else if (page == 1) { shade_box(124, 214, INK, .72f); wrap(0, "Wash her castles away. Every castle has flags. When the sand under a flag is gone, the flag falls. All flags down: you win the day.", 12, 125, 218, 17, CREAM, 1, 1); }
    else { static const char *B_[6][2] = { { "< >", "go left and right" }, { "A", "hold: big wave. Let go!" }, { "B", "hold: pull sand away" }, { "X", "call a friend (later)" }, { "Y", "help: what now?" }, { "MENU", "pause, sound, quit" } }; for (i = 0; i < 6; i++) { button(12, 40 + i * 27, B_[i][0], i == 0 ? CREAM : i == 1 ? TEAL : i == 2 ? C(0x9cd0ff) : i == 3 ? AMBER : CREAM); text(0, 66, 37 + i * 27, B_[i][1], CREAM, 1, 0); } }
    shade_box(214, 240, INK, .55f); button(12, 220, "A", TEAL); text(0, 34, 217, page < 2 ? "next" : "go", CREAM, 1, 0); { char b[8]; snprintf(b, sizeof b, "%d/3", page + 1); text(2, 214, 219, b, DIM, 1, 0); }
    if (mt > .4f && (pressed[B_A] || pressed[B_START])) { page++; mt = 0; sfx(880, .14f, .3f, 2, 1); if (page > 2) { G.stage = 0; go_stage(); } } else if (pressed[B_B] && page) { page--; mt = 0; } else if (pressed[B_MENU]) enter_title();
}
static void win_frame(float dt)
{
    char b[70]; int s = page, i, d = S.day; cam_game(); world_step(dt); S.t += dt; M.t += dt; M.pose = d < 6 ? ((int)(rt) % 4 < 2 ? P_SHOUT : P_SAD) : P_STAND; cam_mix(d == 7 ? CA_STORM : CA_GAME, CA_WIDE, .25f * sst(0, 4, mt)); S.bubT = 0; view_step(); render_beach(rt, 0); draw_things(rt, 0); light_apply(0); shade_box(0, 240, INK, .20f); shade_box(56, 214, INK, .55f);
    if (S.free) snprintf(b, sizeof b, "Castle %d is gone", S.freeN + 1); else snprintf(b, sizeof b, "%s", d == 6 ? "Three pages" : d == 7 ? "The house is safe" : d == 8 ? "The beach is back" : "The sea wins"); textc(1, 62, b, d < 6 ? TEAL : AMBER, 1, 0); snprintf(b, sizeof b, "Time %d:%02d", (int)S.t / 60, (int)S.t % 60); if (mt < .05f) { static int tt; tt = (int)S.t; slow_t = tt; } snprintf(b, sizeof b, "Time %d:%02d", (int)slow_t / 60, (int)slow_t % 60); textc(0, 90, b, CREAM, 1, 0);
    { const char *T_[3] = { "Done", d == 7 ? "The dune never broke" : d == 6 || d == 8 ? "Good work" : "In one tide", d == 7 ? "You held every wave" : S.free ? "Strong sea" : "All 3 things found" }; for (i = 0; i < 3; i++) { float a = sst(.3f + i * .35f, .6f + i * .35f, mt); shell(50, 124 + i * 28, 8 * (1.6f - .6f * a) * (a > 0), s >> i & 1); text(0, 70, 115 + i * 28, T_[i], s >> i & 1 ? CREAM : C(0x8a9cb0), a, 0); { static int lp; int p_ = (int)(mt / .35f); if (mt < .05f) lp = 0; if (p_ != lp && p_ >= 1 && p_ <= 3) { lp = p_; if (s >> (p_ - 1) & 1) ding(p_ * 2, .16f); } } } }
    shade_box(214, 240, INK, .7f); button(12, 220, "A", TEAL); text(0, 34, 217, S.free ? "next castle" : replay ? "back" : "go on", CREAM, 1, 0); if (!S.free) { button(130, 220, "X", CREAM); text(0, 152, 217, "again", CREAM, 1, 0); } else { button(130, 220, "B", CREAM); text(0, 152, 217, "title", CREAM, 1, 0); }
    if (mt < .9f) return; if (pressed[B_X] && !S.free) { int r = replay; if (!r) G.stage = d * 3 + 1; go_day(d, 0); replay = r; return; } if (S.free && (pressed[B_B] || pressed[B_MENU])) { enter_title(); return; }
    if (pressed[B_A] || pressed[B_START]) { sfx(990, .15f, .3f, 2, 1); if (S.free) go_day(NDAY, 0); else if (replay) { replay = 0; mode = M_DAYS; menu_i = d; mt = 0; fade = 1; } else advance(); }
}
static void days_frame(float dt)
{
    int n = G.finished ? NDAY : (G.stage + 1) / 3, i; char b[60]; (void)dt; if (n > NDAY) n = NDAY; paint_sea(n ? DAY[menu_i % n].th : 0, rt, 60, 280, 170, 0, .2f); light_apply(0); shade_box(0, 240, INK, .58f); textc(1, 1, "Days", TEAL, 1, 0);
    if (n && pressed[B_UP]) { menu_i = (menu_i + n - 1) % n; sfx(700, .1f, .1f, 2, 1); } if (n && pressed[B_DOWN]) { menu_i = (menu_i + 1) % n; sfx(760, .1f, .1f, 2, 1); }
    for (i = 0; i < n; i++) { int y = 29 + i * 20; if (i == menu_i) shade_box(y, y + 20, TEAL, .24f); text(0, 10, y - 1, DAY[i].name, i == menu_i ? CREAM : C(0xc0d0dc), 1, 0); shell(140, y + 10, 5, G.stars[i] & 1); shell(158, y + 10, 5, G.stars[i] >> 1 & 1); shell(176, y + 10, 5, G.stars[i] >> 2 & 1); if (G.best[i]) { snprintf(b, sizeof b, "%d:%02d", G.best[i] / 60, G.best[i] % 60); text(2, 200, y + 1, b, CREAM, 1, 0); } }
    button(12, 219, "A", TEAL); text(0, 34, 216, "play", CREAM, 1, 0); button(120, 219, "B", CREAM); text(0, 142, 216, "back", CREAM, 1, 0);
    if (n && mt > .3f && (pressed[B_A] || pressed[B_START])) { int m = menu_i; go_day(m, 0); replay = 1; } else if (pressed[B_B] || pressed[B_MENU]) enter_title();
}
static void finds_frame(float dt)
{
    int i, n = 0; (void)dt; for (i = 0; i < NFIND; i++) n += gfound >> i & 1; paint_sea(TH_NOON, rt, 30, 300, 170, 0, .2f); light_apply(0); shade_box(0, 240, INK, .66f);
    if (pressed[B_RIGHT]) page = (page + 1) % 24; if (pressed[B_LEFT]) page = (page + 23) % 24; if (pressed[B_DOWN]) page = (page + 6) % 24; if (pressed[B_UP]) page = (page + 18) % 24; for (i = 0; i < 4; i++) if (pressed[i]) sfx(700 + page * 30, .1f, .15f, 2, 1);
    { u32 k1 = sprlight; for (i = 0; i < NFIND; i++) { int x = 22 + (i % 6) * 39, y = 4 + (i / 6) * 36; rect(x - 17, y, 34, 32, i == page ? TEAL : C(0x2a4058), i == page ? .5f : .6f); if (gfound >> i & 1) { sprlight = C(0xffffff); spr(FIND[i].m, x, y + 28, 3 > 2 ? 3 - (1) : 2, -1, 0, 1); } else text(0, x - 4, y + 5, "?", C(0x6a84a0), 1, 0); } sprlight = k1; }
    if (gfound >> page & 1) { textc(1, 150, FIND[page].n, AMBER, 1, 0); wrap(0, FIND[page].t, -1, 177, 224, 17, CREAM, 1, 1); } else { char b[80]; int d = page / 3; if (d == 7) d = 8; textc(1, 150, "Not found yet", C(0xc0d0dc), 1, 0); snprintf(b, sizeof b, "In the sand of \"%s\".", DAY[d].name); textc(0, 177, b, CREAM, 1, 0); textc(0, 194, "Look for a small light.", CREAM, 1, 0); }
    { char b[40]; snprintf(b, sizeof b, "%d of 24", n); text(2, 8, 221, b, DIM, 1, 0); } button(170, 221, "B", CREAM); text(0, 192, 218, "back", CREAM, 1, 0);
    if (pressed[B_B] || pressed[B_MENU] || (pressed[B_A] && mt > .3f)) { if (finds_from == M_PAUSE) mode = M_PAUSE; else enter_title(); }
}
static void pause_frame(void)
{
    static const char *VN[4] = { "off", "low", "middle", "loud" }; char s1[40], s2[40], s3[40]; const char *it[8]; int k, d = pressed[B_RIGHT] ? 1 : pressed[B_LEFT] ? 3 : 0;
    if (pmode == M_PLAY) play_view(0, 0); else story_draw(0); shade_box(0, 240, INK, .74f); textc(1, 6, "Pause", TEAL, 1, 0); snprintf(s1, sizeof s1, "Sound: %s", VN[G.vol]); snprintf(s2, sizeof s2, "Voices: %s", VN[G.voice]); snprintf(s3, sizeof s3, "Guide: %s", G.guide ? "on" : "off");
    it[0] = "Go on"; it[1] = s1; it[2] = s2; it[3] = s3; it[4] = pmode == M_PLAY ? "Start this day again" : "Skip this scene"; it[5] = "Found things"; it[6] = "Title screen"; it[7] = "Save and quit"; k = menu(it, 8, 36, 21, TEAL);
    if (menu_i == 1 && (d || k)) { G.vol = (G.vol + (d ? d : 1)) & 3; sfx(880, .2f, .3f, 2, 1); } else if (menu_i == 2 && (d || k)) { G.voice = (G.voice + (d ? d : 1)) & 3; A.voice = G.voice; if (G.voice) vox(V_a1b); else vox_stop(); } else if (menu_i == 3 && (d || k)) { G.guide ^= 1; sfx(880, .2f, .3f, 2, 1); }
    else if (k && menu_i == 0) { mode = pmode; } else if (k && menu_i == 4) { if (pmode == M_PLAY) { int r = replay; go_day(S.free ? NDAY : S.day, 0); replay = r; } else { mode = M_STORY; story_skip(); } } else if (k && menu_i == 5) { finds_from = M_PAUSE; mode = M_FINDS; page = 0; mt = 0; } else if (k && menu_i == 6) { save_state(); has_save = 1; enter_title(); } else if (k && menu_i == 7) { save_state(); running = 0; }
    if (pressed[B_B] || pressed[B_MENU]) mode = pmode; if (mode != M_PAUSE) { save_state(); mt = maxf(mt, 1); }
}
#include "trailer.h"

static void frame(float dt)
{
    rt += dt; if (rt > 4000) rt -= 3000; mt += dt; toastT = maxf(0, toastT - dt); { static const float V[4] = { 0, .35f, .65f, 1.f }; A.master = V[G.vol]; } A.voice = G.voice;
    switch (mode) {
    case M_TRAILER: trailer_frame(dt); break; case M_TITLE: title_frame(dt); break; case M_HOW: how_frame(dt); break; case M_STORY: story_frame(dt); break; case M_PLAY: play_frame(dt); break;
    case M_WIN: win_frame(dt); break; case M_DAYS: days_frame(dt); break; case M_FINDS: finds_frame(dt); break; case M_PAUSE: pause_frame(); break; default: credits_frame(dt); break; }
    if (fade > 0) { shade_box(0, 240, INK, minf(1, fade)); fade = maxf(0, fade - dt * 1.8f); }
    film565();
}
/* ---- the screen, the lid and the start ---- */
static SDL_Surface *screen; static int scale = 1; static char **g_argv; static volatile sig_atomic_t lid; static void on_usr1(int s) { (void)s; lid = 1; }
static void present(void)
{
    int x, y, i; if (SDL_MUSTLOCK(screen)) SDL_LockSurface(screen);
    if (scale == 1) for (y = 0; y < H; y++) memcpy((uint8_t *)screen->pixels + y * screen->pitch, out + y * W, W * 2);
    else for (y = 0; y < H * scale; y++) { uint16_t *d = (uint16_t *)((uint8_t *)screen->pixels + y * screen->pitch); const uint16_t *s = out + (y / scale) * W; for (x = 0; x < W; x++) for (i = 0; i < scale; i++) *d++ = s[x]; }
    if (SDL_MUSTLOCK(screen)) SDL_UnlockSurface(screen); SDL_Flip(screen);
}
static int in_game(void) { return mode == M_STORY || mode == M_PLAY || mode == M_WIN || mode == M_PAUSE || (mode == M_FINDS && finds_from == M_PAUSE); }
static void quit_for_lid(void)
{
    save_state(); if (in_play()) world_save(); else world_forget(); { char p[480]; FILE *f; snprintf(p, sizeof p, "%s/resume", sdir); if (in_game() && (f = fopen(p, "w"))) fclose(f); } SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
    execlp("instant_play", "instant_play", "save", g_argv[0], (char *)NULL); execlp("powerdown", "powerdown", "now", (char *)NULL);
#endif
    exit(0);
}
static void init_all(void) { sin_init(); noise_init(); vig_init(); audio_init(); theme(TH_GOLD); art_theme(); G.vol = 2; G.voice = 3; G.guide = 1; defaults(); day_build(0); S.day = -1; bi = -1; }
#ifdef TEST
#include "test.h"
#endif
int main(int argc, char **argv)
{
    uint32_t last; int resumed = 0; g_argv = argv; (void)argc;
#ifdef FUNKEY
    { char c[64]; snprintf(c, sizeof c, "pid record %d", (int)getpid()); if (system(c)) { } } snprintf(sdir, sizeof sdir, "/mnt/FunKey/.%s", APP);
    if (getenv("SM_DIR")) snprintf(sdir, sizeof sdir, "%s", getenv("SM_DIR"));
#else
    scale = getenv("SDL_VIDEODRIVER") ? 1 : 3; snprintf(sdir, sizeof sdir, "%s", getenv("SM_DIR") ? getenv("SM_DIR") : ".seamila");
#endif
    snprintf(spath, sizeof spath, "%s/save.txt", sdir); signal(SIGUSR1, on_usr1); init_all();
#ifdef TEST
    return test_main(argc, argv);
#endif
    has_save = load_state(); { char p[480]; FILE *f; snprintf(p, sizeof p, "%s/resume", sdir); if ((f = fopen(p, "r"))) { fclose(f); remove(p); if (has_save) { resume_game(); resumed = 1; } } }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
#ifdef FUNKEY
    screen = SDL_SetVideoMode(240, 240, 16, SDL_HWSURFACE | SDL_DOUBLEBUF);
#else
    screen = SDL_SetVideoMode(240 * scale, 240 * scale, 16, SDL_SWSURFACE); SDL_WM_SetCaption("Sea vs Mila", NULL);
#endif
    if (!screen) return 1;
    SDL_ShowCursor(SDL_DISABLE); if (!resumed) { if (!G.seen_trailer) trailer_start(); else enter_title(); }
    { SDL_AudioSpec w; memset(&w, 0, sizeof w); w.freq = SR; w.format = AUDIO_S16SYS; w.channels = 1; w.samples = 512; w.callback = audio_cb; if (SDL_OpenAudio(&w, NULL) == 0) SDL_PauseAudio(0); }
    last = SDL_GetTicks();
    { int maxf_ = getenv("SM_FRAMES") ? atoi(getenv("SM_FRAMES")) : 0, n = 0;
    while (running) {
        uint32_t now = SDL_GetTicks(); float dt = (now - last) * .001f; SDL_Event e; last = now; if (dt > .066f) dt = .066f; if (dt < .001f) dt = .001f; memset(pressed, 0, sizeof pressed);
        while (SDL_PollEvent(&e)) { if (e.type == SDL_QUIT) running = 0; else if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) { int b = key_to_btn(e.key.keysym.sym); if (b >= 0) { if (e.type == SDL_KEYDOWN && !btn[b]) pressed[b] = 1; btn[b] = e.type == SDL_KEYDOWN; } } }
        if (lid) quit_for_lid();
        frame(dt); present(); if (maxf_ && ++n >= maxf_) running = 0;
        { uint32_t sp_ = SDL_GetTicks() - now; static float av = 20; av += (sp_ - av) * .02f; if (av > 41) lowq = 1; if (sp_ < 32) SDL_Delay(32 - sp_); } } }
    save_state(); if (in_play()) world_save(); SDL_CloseAudio(); SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
#endif
    return 0;
}
