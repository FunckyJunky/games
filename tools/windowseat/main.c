/* WINDOW SEAT - a game for the FunKey S (SDL 1.2, 240x240).  A night train, two drops on a window, and the oldest race in the world. */
#include <SDL/SDL.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include "gfx.h"
#include "audio.h"
#include "glass.h"
#include "outside.h"
#include "figures.h"
#include "race.h"
#define APP "windowseat"
#define INK C(0x0c1020)
#define CREAM C(0xfff2dc)
#define TEAL C(0x7ce8f4)
#define AMBER C(0xffae40)
#define ROSE C(0xff8a78)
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
enum { M_TRAILER, M_TITLE, M_HOW, M_STORY, M_CARD, M_RACE, M_WIN, M_ALBUM, M_LEGS, M_PAUSE, M_CREDITS };
static struct { int stage, guide, vol, voice, seen_trailer, mem, finished, best[NLEG], stars[NLEG]; } G;      /* stage = leg * 4 + (0 story before, 1 race, 2 result, 3 story after); 0..35, then 36 the end */
static int mode, pmode, menu_i, page, has_save, confirm, replay, whyon, resume_y, resume_m, resume_t, resume_g, resume_l, album_from; static float rt, mt, fade, bgt; static int bgth = -1;
static float dist, spd = 150;
static char toastS[90]; static float toastT; static void toast(const char *s, float t) { snprintf(toastS, sizeof toastS, "%s", s); toastT = t; }

/* ---- saving ---- */
static char sdir[400], spath[460];
static int in_race(void) { return mode == M_RACE || (mode == M_PAUSE && pmode == M_RACE) || (mode == M_ALBUM && album_from == M_PAUSE && pmode == M_RACE); }
static void save_state(void)
{
    char tmp[480]; FILE *f; int i, live = in_race() && (phase_ == PH_RUN || (phase_ == PH_READY && D[me].y > 100)) && !replay, st = G.stage + (in_race() && phase_ == PH_DONE && !replay), rl = in_race() && replay ? leg + 1 : 0; mkdir(sdir, 0755); snprintf(tmp, sizeof tmp, "%s.new", spath); f = fopen(tmp, "w"); if (!f) return;
    fprintf(f, "2 %d %d %d %d %d %d %d %d %d %d %d %d\n", rl, st, G.guide, G.vol, G.voice, G.seen_trailer, G.mem, G.finished, live ? (int)D[me].y : resume_y, live ? (int)D[me].m : resume_m, live ? (int)(raceT * 10) : resume_t, live ? memgot : resume_g);
    for (i = 0; i < NLEG; i++) fprintf(f, "%d %d ", G.best[i], G.stars[i]); fprintf(f, "\n"); fclose(f); remove(spath); rename(tmp, spath);
}
static void defaults(void) { int a = G.guide, v = G.vol, o = G.voice, t = G.seen_trailer; memset(&G, 0, sizeof G); G.guide = a; G.vol = v; G.voice = o; G.seen_trailer = t; replay = 0; resume_y = 0; }
static int load_state(void)
{
    FILE *f = fopen(spath, "r"); int v = 0, i, bad = 0; if (!f) return 0;
    if (fscanf(f, "%d %d %d %d %d %d %d %d %d %d %d %d %d", &v, &resume_l, &G.stage, &G.guide, &G.vol, &G.voice, &G.seen_trailer, &G.mem, &G.finished, &resume_y, &resume_m, &resume_t, &resume_g) != 13 || v != 2) bad = 1;
    for (i = 0; i < NLEG && !bad; i++) if (fscanf(f, "%d %d", &G.best[i], &G.stars[i]) != 2) bad = 1;
    fclose(f); if (!bad && (G.stage < 0 || G.stage > 37)) bad = 1;
    if (bad) { G.guide = 1; G.vol = 2; G.voice = 3; G.seen_trailer = 0; defaults(); return 0; }
    G.guide &= 1; G.vol &= 3; G.voice &= 3; G.mem &= 0xffff; if (resume_y < 0 || resume_y > 9000) resume_y = 0; resume_m = resume_m < 5 ? 20 : resume_m > 84 ? 84 : resume_m; return 1;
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
static void arrow(float x, float y, int dir, float s, u32 c, float a) { static const float A[4][6] = { { 0, -1, -.9f, .6f, .9f, .6f }, { 0, 1, -.9f, -.6f, .9f, -.6f }, { -1, 0, .6f, -.9f, .6f, .9f }, { 1, 0, -.6f, -.9f, -.6f, .9f } }; const float *q = A[dir]; tri(x + q[0] * s * 1.4f + 1, y + q[1] * s * 1.4f + 1, x + q[2] * s * 1.4f + 1, y + q[3] * s * 1.4f + 1, x + q[4] * s * 1.4f + 1, y + q[5] * s * 1.4f + 1, C(0), a * .5f); tri(x + q[0] * s, y + q[1] * s, x + q[2] * s, y + q[3] * s, x + q[4] * s, y + q[5] * s, c, a); }
static void star(float x, float y, float r, int on) { u32 c = on ? TEAL : C(0x3a4660); disc(x, y + r * .25f, r * .78f, c, 1); tri(x - r * .62f, y - r * .1f, x + r * .62f, y - r * .1f, x, y - r * 1.35f, c, 1); if (on) disc(x - r * .28f, y + r * .1f, r * .2f, C(0xffffff), 1); }      /* a drop, not a star: this is a window */

/* ---- the look of film: a soft S curve, cool in the shade and warm in the light, and fine grain ---- */
static uint8_t lut_[3][256]; static int lutth = -1;
static void grade(int th)
{
    int i; static const float SH[NTH][3] = { { .01f, 0, .035f }, { -.005f, .008f, .03f }, { .008f, .002f, .022f }, { .006f, .002f, .0f }, { -.004f, .014f, .006f }, { -.008f, .004f, .04f }, { -.008f, .014f, .016f }, { .022f, .010f, .012f }, { .026f, .004f, .03f }, { .02f, .004f, .03f } }; if (lutth == th) return; lutth = th;
    for (i = 0; i < 256; i++) { float x = i / 255.f, y = x * 1.12f, c, s; int k; y = y * (2.51f * y * .6f + .03f + .42f) / (y * (2.43f * y * .6f + .59f) + .14f + .30f) * 1.02f; y = mixf(x, y, .55f); s = (1 - x) * (1 - x); for (k = 0; k < 3; k++) { static const float WM[3] = { .018f, .006f, -.02f }; c = y + SH[th][k] * s + WM[k] * x * x; lut_[k][i] = (uint8_t)(cl01(c) * 255); } }
}
static uint16_t out[W * H];
static void film565(void)
{
    static const uint8_t B[4][4] = { { 0, 4, 1, 5 }, { 6, 2, 7, 3 }, { 1, 5, 0, 4 }, { 7, 3, 6, 2 } }; int x, y; static u32 gs; gs = gs * 1664525u + 1013904223u;
    for (y = 0; y < H; y++) { const u32 *p = fb + y * W; uint16_t *q = out + y * W; const uint8_t *b = B[y & 3], *n = ntex + ((y * 5 + (gs >> 24)) & 255) * 256; int o = (gs >> 16) & 255;
        for (x = 0; x < W; x++) { u32 c = p[x]; int d = b[x & 3] + ((n[(x * 7 + o) & 255] - 128) >> 5), r = lut_[0][(c >> 16) & 255] + d, g = lut_[1][(c >> 8) & 255] + (d >> 1), l = lut_[2][c & 255] + d;
            r = r > 255 ? 255 : r < 0 ? 0 : r; g = g > 255 ? 255 : g < 0 ? 0 : g; l = l > 255 ? 255 : l < 0 ? 0 : l; q[x] = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (l >> 3)); } }
}

/* ---- Nora in the glass: her reflection, painted once ---- */
static uint8_t refl[2][120 * 120];
static void refl_make(void) { int k, x, y; for (k = 0; k < 2; k++) { for (x = 0; x < W * H; x++) fb[x] = C(0); nora(6, 2, .80f, 0, k, C(0xffd8a0), 1, C(0xc0d8ff), .8f, 1); for (y = 0; y < 120; y++) for (x = 0; x < 120; x++) { u32 p = fb[y * W + x]; refl[k][y * 120 + x] = (((p >> 16) & 255) * 5 + ((p >> 8) & 255) * 8 + (p & 255) * 3) >> 4; } } }
static void refl_draw(int ox, int oy, float k, int flip, u32 tint) { int x, y, K = (int)(k * 256), bl = (rt - fli(rt / 4.3f) * 4.3f) < .16f; const uint8_t *s = refl[bl]; int tr = (tint >> 16) & 255, tg = (tint >> 8) & 255, tb = tint & 255; if (K <= 2) return; for (y = 0; y < 240; y++) { int yy = y + oy; const uint8_t *q = s + (y >> 1) * 120; if ((unsigned)yy >= H) continue; for (x = 0; x < 240; x++) { int xx = x + ox, v = q[flip ? 119 - (x >> 1) : x >> 1]; if ((unsigned)xx >= W || v < 3) continue; v = (v * K) >> 8; fb[yy * W + xx] = addc(fb[yy * W + xx], (v * tr) >> 8, (v * tg) >> 8, (v * tb) >> 8); } } }

static void set_song(int s, int bpm, float mus) { if (A.song != s) { A.song = s; mu_i = -1; mu_t = 1; } A.bpm = bpm; A.music = mus; }
static void ambience(float rain, float wnd, float rails, float speed) { A.rain = rain; A.wind = wnd; A.rails = rails; A.speed = speed; }
/* the world outside, painted twelve times a second */
static int cleaner_on; static float cleaner_y;
static void world_tick(int th, float dt, float rain, int blurs)
{
    dist += spd * dt; bgt -= dt; if (bgt > 0 && bgth == th) return;
    bgt = 1.f / 12; bgth = th; outside(th, dist, rt); if (rain > 0) rain_far(rt, th == TH_STATION ? 0 : .5f, (int)(26 * rain), mixc(C(PL[th].s2), C(0xffffff), .5f), .35f);
    if (cleaner_on) { u32 *s = fb; fb = scn; cleaner(mode == M_STORY ? 74 + 8 * sn(rt * 1.3f) : 120 + 34 * sn(rt * 1.3f), cleaner_y, rt, .5f + .5f * sn(rt * 2.6f)); fb = s; }
    if (gustk > .02f && (leg == L_WIND) && th == TH_YARD) other_train(gustk, rt);
    blur_make(blurs); grade(th);
}
#include "scenes.h"

/* ---- one race on the screen ---- */
static void path_dots(const Now_ *n) { const Drop *p = &D[me]; int k; float y; if (!G.guide || n->act == 2) return; for (k = 0; k < 6; k++) { float a = .85f - k * .11f, x; y = fli((p->y + 34 + k * 17) / 17) * 17; if (n->warn == 2 || leg == L_DAWN || (n->warn == 1 && n->ty < p->y + 91 && absf(n->tx - spine(n->ty)) > 6)) { float u = (k + 1) / 6.f; x = mixf(p->x, n->tx, u); y = mixf(p->y, n->ty, u); if (k > 4) break; } else x = spine(y); if (y < fin - 6) { disc(x + .5f, y - camy + 1, 2.6f, C(0), a * .4f); disc(x, y - camy, 2.f, n->warn == 2 ? AMBER : CREAM, a); } } }
static void race_view(float dt, int hud)
{
    int th = LEG[leg].th, cam = (int)camy, i, k, len = fin, sy; const Pal *P = &PL[th]; float R; int day = th >= TH_SUMMER; Drop *p = &D[me], *q = &D[1 - me]; Now_ n; now_(&n);
    cleaner_on = leg == L_SPONGE; cleaner_y = clf(blade - camy - 40, 34, 110); spd += (bspeed - spd) * minf(1, dt);
    storm_glow = leg == L_RIVER ? .5f * maxf(0, sn(raceT * .5f)) * maxf(0, sn(raceT * .5f)) : 0; if (leg == L_SPONGE) spd = 0;
    world_tick(th, dt, day || leg == L_TUNNEL ? 0 : leg == L_RIVER ? 1.6f : .8f, leg == L_SPONGE ? 1 : 2); glass_base(leg == L_SPONGE ? .42f : 0); bokeh(day ? .42f : leg == L_SPONGE ? .5f : P->spec * .9f);
    if (leg == L_TUNNEL) refl_draw(6, 22, .50f + .1f * sn(rt * .4f), 1, C(0xffd0a0)); else if (leg < L_CAR && leg != L_SPONGE) refl_draw(6, 22, .17f, 1, C(0xc8d8ff));
    if (leg == L_SPONGE) for (i = cam; i < (int)blade + 2 && i < cam + H; i++) { memset(fog[i & 255], 0, W); memset(mat[i & 255], 0, W); }
    { static int rf; rf = (rf + 7) % 240; if (leg != L_SPONGE) refog(cam + rf, cam + rf + 7, 5); }
    dirt_c = day ? C(0xc09a58) : C(0x54422e); glass_fog(cam, C(P->tint), leg == L_TUNNEL ? .55f : .80f, .72f + .4f * lampk);
    if (leg == L_RIVER) { int y; for (y = 0; y < H; y++) { int wy = y + cam; float cx; for (k = 0; k < 2; k++) { int kk = fli(wy / 330.f) - k; static const float LX[5] = { 62, 150, 96, 190, 120 }; float e = kk * 330.f, b, w, f; if (wy < 150 || wy > len - 50 || wy < e - 40 || wy > e + 342) continue; b = LX[(kk + 300) % 5] + 15 * sn(wy * .021f); w = 11 * sst(e - 44, e - 4, wy) * (1 - sst(e + 286, e + 338, wy)); f = ntex[(((wy - (int)(rt * 190)) & 255) * 256) + 40 + k * 9] / 255.f; cx = b + 2 * sn(wy * .09f - rt * 7); { int x0 = (int)(cx - w) - 1, x1 = (int)(cx + w) + 2, x; for (x = x0; x < x1; x++) if ((unsigned)x < W && w > .5f) { float u = (x + .5f - cx) / w, au = absf(u), cv = cl01(w * (1 - au) + .5f); int sx = clf(120 - u * 80, 4, 235), rr = clf(120 - sn(wy * .05f) * 60, 10, 230); u32 c = scn[rr * W + sx]; float hl = .62f * sst(.55f, .8f, -u) * (1 - sst(.86f, 1, -u)) + .55f * f * (1 - sst(.08f, .32f, absf(u - .15f + .1f * sn(wy * .13f - rt * 9)))) + .3f * sst(.7f, .95f, u); if (cv > 0) fb[y * W + x] = mixc(fb[y * W + x], mixc(mixc(fb[y * W + x], c, .5f), C(0xe8fff8), hl), cv); } } } } }
    /* things on the glass */
    for (i = 0; i < nhd; i++) { float hy = hd[i].y - cam, a = .5f + .5f * sn(rt * 2); if (hy > -60 && hy < 300) { glow(hd[i].x, hy - 8, 74, C(0xff8a40), .30f + .12f * a); if (hd[i].y - p->y > 120) hand(hd[i].x, hy, 1.35f, mixc(SKIN, C(P->s1), .25f), .92f * sst(120, 150, hd[i].y - p->y)); } }
    for (i = 0; i < nsg; i++) {                                 /* what lies across the glass: rubber, tape, icicles, and in the summer car: crayons */
        float x0 = sg[i].x0, y0 = sg[i].y0 - cam, x1 = sg[i].x1, y1 = sg[i].y1 - cam, dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy) + .01f, ux = dx / l, uy = dy / l; int wide_ = x0 < 0 || x0 > 240; if (maxf(y0, y1) < -20 || minf(y0, y1) > 260) continue;
        cap(x0 + 2, y0 + 5, 4, x1 + 2, y1 + 5, 4, C(0x02030a), .38f);
        if (leg == L_WIND && !wide_) { u32 c = C(0xe8d8a8); cap(x0, y0, 4.4f, x1, y1, 4.4f, c, .92f); cap(x0, y0 - 2.4f, .8f, x1, y1 - 2.4f, .8f, C(0xfff8e0), .8f); for (k = 0; k < 4; k++) { float u = (k + .7f) / 4.4f; cap(x0 + dx * u + 2, y0 + dy * u - 3.6f, .4f, x0 + dx * u - 2, y0 + dy * u + 3.6f, .4f, C(0xb8a070), .6f); } }
        else if (leg == L_FROST) { cap(x0, y0, wide_ ? 5 : 4.4f, x1, y1, 2.6f, C(0x5a86c8), 1); cap(x0, y0 - .8f, wide_ ? 4 : 3.2f, x1, y1 - .8f, 1.6f, C(0xc4e0fa), 1); cap(x0, y0 - 2.6f, 1, x1, y1 - 1.8f, .6f, C(0xffffff), 1); for (k = 1; k < (int)(l / 15); k++) { float u = k * 15 / l, h = 5 + 6 * rnd(k, (int)sg[i].y0); cap(x0 + dx * u, y0 + dy * u + 2, 2, x0 + dx * u, y0 + dy * u + 3 + h, .5f, C(0xa8cef4), .95f); } }
        else if (leg == L_CAR) { static const u32 CR_[5] = { 0xe04a3c, 0x3a8ad0, 0x48a850, 0xe89030, 0x9058b8 }; u32 c = C(CR_[(int)(sg[i].y0 * 7 + x0) % 5 < 0 ? 0 : (int)(sg[i].y0 * 7 + maxf(0, x0)) % 5]), d = mixc(c, C(0x20102a), .4f); cap(x0, y0, 4.6f, x1, y1, 4.6f, d, 1); cap(x0, y0 - .5f, 3.9f, x1, y1 - .5f, 3.9f, c, 1); cap(x0 + ux * 3, y0 - 2.4f, .9f, x1 - ux * 3, y1 - 2.4f, .9f, C(0xffffff), .5f); for (k = 0; k < 2; k++) { float u = k ? 1 - 14 / l : 16 / l; cap(x0 + dx * u - uy * 4, y0 + dy * u + ux * 4, .7f, x0 + dx * u + uy * 4, y0 + dy * u - ux * 4, .7f, d, 1); } if (!wide_) cap(x1, y1, 3.4f, x1 + ux * 8, y1 + uy * 8, .8f, c, 1); }
        else { cap(x0, y0, 4, x1, y1, 4, C(0x1c1e28), 1); cap(x0, y0 - 2.f, .8f, x1, y1 - 2.f, .8f, mixc(C(P->tint), C(0xffffff), .2f), .75f); if (leg == L_DAWN && !wide_) cap(x0, y0 - 1, 1.4f, x1, y1 - 1, 1.4f, C(0xffc890), .7f); }
    }
    for (i = 0; i < nbl; i++) { float x = bl_[i].x, y = bl_[i].y - cam, r = bl_[i].r; if (y < -30 || y > 270) continue; ell(x + 2, y + 4, bl_[i].k == BL_MOTH ? r * .6f : r, r * (bl_[i].k == BL_STICKER ? .95f : .7f), C(0x02030a), .30f);
        switch (bl_[i].k) {
        case BL_STICKER: { static const u32 SC_[4] = { 0xe85848, 0x3a9ab0, 0xf0b040, 0x7a5ab0 }; u32 c = C(SC_[(int)bl_[i].y & 3]); disc(x, y, r, C(0xf4ead4), 1); disc(x, y, r - 2.5f, c, 1); star(x, y + 1, r * .5f, 1); tri(x + r * .3f, y - r * .95f, x + r * .95f, y - r * .3f, x + r * .35f, y - r * .35f, C(0xd8ccb4), 1); } break;
        case BL_GUM: disc(x, y, r * .8f, C(0xe890b0), 1); disc(x - r * .4f, y + r * .3f, r * .55f, C(0xe890b0), 1); disc(x + r * .45f, y - r * .2f, r * .5f, C(0xd87898), 1); ell(x - r * .2f, y - r * .35f, r * .3f, r * .16f, C(0xffd0e0), .9f); break;
        case BL_LEAF: { static const short LF[] = { -20,10, -16,-3, -6,-12, 8,-15, 22,-12, 17,2, 6,12, -8,15 }, LH[] = { -20,10, -8,4, 8,-5, 22,-12, 17,2, 6,12, -8,15 }; u32 c = leg == L_FROST ? C(0xb85040) : C(0xe09a40), v = mixc(c, C(0x401810), .5f); float s_ = r / 17; int j; cap(x - 27 * s_, y + 15 * s_, 1.1f, x - 18 * s_, y + 9 * s_, 1.1f, v, 1); POLYS(LF, x, y, s_, s_, c, 1); polyS(LH, 7, x, y, s_, s_, mixc(c, C(0x601c10), .24f), 1); cap(x - 19 * s_, y + 9.5f * s_, 1, x + 20 * s_, y - 11 * s_, .5f, v, 1); for (j = 0; j < 4; j++) { float u = -11 + j * 8.f; cap(x + u * s_, y + (5.2f - j * 4.2f) * s_, .5f, x + (u + 1) * s_, y + (-4.5f - j * 3) * s_, .4f, v, .8f); cap(x + u * s_, y + (5.2f - j * 4.2f) * s_, .5f, x + (u + 8) * s_, y + (8 - j * 3.4f) * s_, .4f, v, .8f); } } break;
        default: { float w = .62f + .38f * absf(sn(rt * 5 + i)); int s_; u32 a1 = C(0xe0cca0), a2 = C(0xb89468), a3 = C(0x6a4a34); for (s_ = -1; s_ <= 1; s_ += 2) { float X = x + s_ * r * .5f * w; tri(x, y - r * .35f, x + s_ * r * 1.05f * w, y - r * .85f, x + s_ * r * .8f * w, y + r * .15f, a2, 1); ell(X, y - r * .25f, r * .5f * w, r * .42f, a1, 1); ell(x + s_ * r * .36f * w, y + r * .42f, r * .36f * w, r * .40f, a2, 1); disc(X + s_ * 2, y - r * .3f, r * .17f, a3, 1); disc(X + s_ * 2, y - r * .3f, r * .08f, C(0xfff0d0), 1); cap(x + s_ * 2, y - r * .1f, .5f, x + s_ * r * .9f * w, y - r * .05f, .4f, a3, .6f); cap(x, y - r * .6f, .5f, x + s_ * 6, y - r * 1.05f, .4f, a3, 1); } cap(x, y - r * .55f, 2.2f, x, y + r * .55f, 1.5f, a3, 1); cap(x, y - r * .4f, 1, x, y + r * .4f, .8f, C(0xa88058), 1); } break; } }
    /* the window sill: the finish */
    sy = len - cam; if (sy < 250) { rect(0, sy + 4, W, 60, C(0x2a1a18), 1); rect(0, sy + 4, W, 3, C(0x8a5a3c), 1); rect(0, sy + 12, W, 44, C(0x4a2c22), 1); for (k = 0; k < 5; k++) rect(0, sy + 16 + k * 8, W, 1, C(0x3a2018), .7f); rect(0, sy - 3, W, 7, C(0x15161e), 1); for (i = 0; i < 16; i++) rect(i * 15, sy - 3, 7.5f, 3, i & 1 ? C(0xf4ead8) : C(0x15161e), 1), rect(i * 15 + 7.5f, sy, 7.5f, 3, i & 1 ? C(0xf4ead8) : C(0x15161e), 1); }
    if (leg == L_TUNNEL) { static int gl[31]; int x, y; for (x = 0; x < 31; x++) { float g = .20f; for (i = 0; i < nbk; i++) g += .92f * maxf(0, 1 - absf(BK[i].x - x * 8) / 120); g += .34f * maxf(0, 1 - absf(p->x - x * 8) / 60); gl[x] = (int)(minf(1, g) * 256); } for (y = 0; y < H; y++) { u32 *o = fb + y * W; for (x = 0; x < W; x++) { int g = gl[x >> 3] + (((gl[(x >> 3) + 1] - gl[x >> 3]) * (x & 7)) >> 3); o[x] = mix(C(0x020204), o[x], g); } } }
    path_dots(&n);
    for (i = 0; i < nbd; i++) { float y = bd[i].y - cam; if (y < -14 || y > 254) continue; if (bd[i].k == BD_MEM) { float g = .5f + .5f * sn(rt * 3); glow(bd[i].x, y, 60, C(0xffb040), day ? .2f : .7f + .3f * g); caustic(bd[i].x, y, 10, C(0xffc860), .9f, rt); lens_t = C(0xffb030); lens_m = 90; lens_draw((int)bd[i].x, (int)y, 10, 0, C(0xffd070), day ? .95f : 1.25f); lens_m = 0; ring(bd[i].x, y, 14 + 2 * g, 1.4f, C(0xffd070), .8f); } else { if (bd[i].r > 2.4f) ell(bd[i].x + 1, y + bd[i].r, bd[i].r, bd[i].r * .5f, C(0x02040a), .28f); lens_draw((int)bd[i].x, (int)y, bd[i].r, 0, bd[i].k == BD_CRUMB ? C(0x9098a8) : C(0xffffff), day ? .9f : 1.15f + .3f * lampk); } }
    /* the two drops */
    for (k = 0; k < 2; k++) {
        int w = k ? me : 1 - me; Drop *d = &D[w]; float y = d->y - cam, r = RAD(d->m), st = clf(d->vy / 26, 0, 4); u32 c = w ? AMBER : TEAL; if (d->y > len + 2 || y < -40 || y > 270) continue; r += d->wob * 1.4f * sn(rt * 26); caustic(d->x, y, r, mixc(c, C(0xffffff), .3f), 1.1f, rt);
        glow(d->x, y + r * 1.4f, r * 3.4f, c, day ? .10f : .32f); lens_t = w ? C(0xff9020) : C(0x30b8e8); lens_m = 74; lens_draw((int)(d->x + .5f), (int)(y + .5f), r, (int)st, c, day ? .92f : 1.3f); lens_m = 0; if (w == me) ring(d->x, y, r + 1.8f, 1.1f, c, .55f);
        if (leg == L_FROST && w == me && (frozen > 0 || cold < .5f)) { ring(d->x, y, r + 1, 2.5f, C(0xeaf6ff), frozen > 0 ? 1 : 1 - cold * 2); if (frozen > 0) for (i = 0; i < 6; i++) cap(d->x + (r - 1) * cs(i * 1.047f), y + (r - 1) * sn(i * 1.047f), 1.4f, d->x + (r + 6) * cs(i * 1.047f), y + (r + 6) * sn(i * 1.047f), .5f, C(0xeaf6ff), 1); }
        if (hud && (phase_ == PH_READY || raceT < 3.5f)) { const char *nm = w ? "KIT" : "NORA"; text(2, (int)d->x - tw(2, nm, 0) / 2, (int)(y - r * 2.1f) - 15, nm, c, minf(1, 3.5f - raceT), 0); }
        if (hud && leg == L_DAWN && w == 1 && kitfull < 1) { rect(d->x - 15, y - r - 11, 30, 5, INK, .8f); rect(d->x - 14, y - r - 10, 28 * cl01(d->m / 85), 3, AMBER, 1); }
    }
    if (hud && combo >= 3 && comboT > 0) { char b[8]; float y = p->y - cam - RAD(p->m) * 2 - 20 - (.85f - comboT) * 8; snprintf(b, sizeof b, "%d", combo + 1); text(combo > 8 ? 1 : 0, (int)p->x - tw(combo > 8 ? 1 : 0, b, 0) / 2, (int)y, b, combo > 8 ? AMBER : CREAM, minf(1, comboT * 3), 0); }
    if (leg == L_BREATH && phase_ == PH_RUN && roadY < len - 41) fingertip(spine(roadY), roadY - cam, mixc(SKIN, C(P->s1), .22f), .96f);
    if (leg == L_SPONGE && blade > camy - 20) { float y = blade - camy; for (i = 0; i < 26; i++) { float u = i * 9.6f + 4 * sn(i * 2.1f + rt * 3); disc(u, y + 5 + 3 * sn(i * 1.7f + rt * 4), 4 + 2.4f * rnd(i, 3), C(0xf4fcff), .82f); } rect(0, y - 6, W, 8, C(0x20242c), 1); rect(0, y - 9, W, 4, C(0xb8c0c8), 1); rect(0, y - 9, W, 1, C(0xffffff), .8f); rect(108, y - 60, 24, 52, C(0xc89850), 1); rect(108, y - 60, 6, 52, C(0xe8c080), 1); }
    if (gustk > 0 && (leg == L_WIND || leg == L_RIVER)) for (i = 0; i < 16; i++) { float x = rnd(i, 5) * 300 + rt * 420 * gdir, y = rnd(i, 6) * 240; x = x - fli(x / 300) * 300 - 30; cap(x, y, .4f, x - 36 * gdir, y + 2, .3f, C(0xffffff), .30f * gustk); }
    if (leg == L_CAR || leg == L_DAWN) { for (k = 0; k < 3; k++) { int y; float x0 = 210 - k * 58 - (dist * .1f - fli(dist * .1f / 58) * 58) * .3f; for (y = 0; y < H; y += 1) span(y, x0 - y * .55f, x0 - y * .55f + 22, C(0xfff0c0), .055f); } }
    if (lampk > 0) glow(lampx, 70, 150, C(P->acc), (day ? .06f : .22f) * lampk);
    bloom_th = day ? 250 : 222; light_apply(0); bloom_th = 222;
    if (!hud) return;
    /* the words */
    R = RAD(p->m); { float px_ = p->x, py = p->y - camy; if (G.guide && phase_ == PH_RUN) { float bob = 2 * sn(rt * 8); if (n.act == -1) { arrow(px_ - R - 11, py + bob, 0, 7, ROSE, 1); arrow(px_ + R + 11, py + bob, 0, 7, ROSE, 1); } else { if (n.act == 1) { arrow(px_ - R - 10, py + bob, 1, 6, CREAM, .95f); arrow(px_ + R + 10, py + bob, 1, 6, CREAM, .95f); } if (n.tx - px_ > 15) arrow(px_ + R + 12 + bob, py + 12, 3, 7, n.warn == 2 ? AMBER : CREAM, .95f); else if (px_ - n.tx > 15) arrow(px_ - R - 12 - bob, py + 12, 2, 7, n.warn == 2 ? AMBER : CREAM, .95f); } } }
    { float gy = q->y - camy; if (phase_ == PH_RUN && q->y < len && (gy > 222 || gy < 14)) { char b[16]; int up = gy < 14; arrow(clf(q->x, 14, 214), up ? 32 : 206, up ? 0 : 1, 6, me ? TEAL : AMBER, 1); snprintf(b, sizeof b, "%s", me ? "Nora" : "Kit"); text(2, (int)clf(q->x, 14, 214) - tw(2, b, 0) / 2, up ? 37 : 184, b, me ? TEAL : AMBER, 1, 0); } }
    soft_box(0, 24, .72f); text(0, 5, -1, LEG[leg].goal, CREAM, 1, 0);
    { float y0 = 34, h = 168; rect(233, y0, 3, h, INK, .55f); rect(231, y0 + h, 7, 3, CREAM, .9f); disc(234.5f, y0 + h * cl01(D[1].y / len), 4, INK, .8f); disc(234.5f, y0 + h * cl01(D[1].y / len), 3, AMBER, 1); disc(234.5f, y0 + h * cl01(D[0].y / len), 4, INK, .8f); disc(234.5f, y0 + h * cl01(D[0].y / len), 3, TEAL, 1); if (leg == L_SPONGE) rect(230, y0 + h * cl01(blade / len), 9, 2, C(0xffffff), 1); }
    if (leg == L_FROST) { rect(4, 34, 5, 60, INK, .6f); rect(5, 35 + 58 * (1 - cold), 3, 58 * cold, cold < .4f ? ROSE : AMBER, 1); }
    if (leg == L_CAR && sus > .05f) { rect(80, 28, 80, 6, INK, .6f); rect(81, 29, 78 * sus, 4, ROSE, 1); }
    if (G.guide) { soft_box(214, 240, .78f); if (n.act == 2) button(6, 220, "A", TEAL); { u32 c = n.warn == 1 ? C(0xffb0a0) : n.warn == 2 ? AMBER : CREAM; text(0, n.act == 2 ? 28 : 6, 217, n.s, c, 1, 0); } text(2, 236 - tw(2, "Y: help", 0), 219, "Y: help", C(0xb8c4d8), .9f, 0); }
    else if (phase_ == PH_READY) { button(98, 200, "A: go", TEAL); }
}
static void race_frame(float dt)
{
    int i; Now_ n; if (pressed[B_MENU] || pressed[B_START]) { pmode = M_RACE; mode = M_PAUSE; menu_i = 0; confirm = 0; save_state(); return; }
    if (whyon) { race_view(0, 1); shade_box(24, 214, INK, .86f); textc(1, 30, LEG[leg].name, me ? AMBER : TEAL, 1, 1); { int l = wrap(0, LEG[leg].help, 12, 60, 218, 18, CREAM, 1, 1); now_(&n); (void)l; } button(12, 194, "A", TEAL); text(0, 34, 191, "go on", CREAM, 1, 0); if (pressed[B_A] || pressed[B_B] || pressed[B_Y]) { whyon = 0; pressed[B_A] = pressed[B_B] = 0; } return; }
    if (mem_open >= 0) {                                        /* a memory: the drop becomes a round picture that turns itself the right way up */
        float a, s; helpK += dt; a = sst(0, .9f, helpK); race_view(0, 0); shade_box(0, 240, INK, .66f * a); s = .2f + 1.12f * a; mem_pic(mem_open, 120, 92, s);
        if (a < 1) { int x, y, R = (int)(50 * s); for (y = 0; y < (a < .6f ? R : 0); y++) for (x = -R; x < R; x++) { int ya = 92 - y, yb = 92 + y, xa = 120 + x, xb = 120 - x; if (x * x + y * y < R * R && ya >= 0 && yb < H && xa >= 0 && xa < W && xb >= 0 && xb < W) { u32 t = fb[ya * W + xa]; fb[ya * W + xa] = fb[yb * W + xb]; fb[yb * W + xb] = t; } } }
        ring(120, 92, 50 * s, 3, C(0xffe0a0), a); ring(120, 92, 50 * s - 4, 2, C(0xffffff), .35f * a); ell(98, 58, 13 * a, 7 * a, C(0xffffff), .5f * a); glow(120, 92, 120, C(0xffb050), .06f * a); bloom_th = 255; light_apply(0); bloom_th = 222;
        if (a > .8f) { textc(1, 160, MEM[mem_open].t, AMBER, 1, 0); wrap(0, MEM[mem_open].s, -1, 185, 224, 17, CREAM, 1, 1); if (helpK > 1.2f) { button(218, 3, "A", TEAL); } }
        if (helpK > 1.2f && (pressed[B_A] || pressed[B_B])) { mem_open = -1; }
        return;
    }
    up_ = btn[B_UP] || btn[B_B]; dn_ = btn[B_DOWN] || btn[B_A]; lf_ = btn[B_LEFT] || btn[B_L]; rt_i = btn[B_RIGHT] || btn[B_R];
    if (phase_ == PH_READY) { dn_ = 0; if (fair && mt < .1f) toast("Kit does not stop any more. Race him!", 4); if (pressed[B_A] || pressed[B_DOWN]) { phase_ = PH_RUN; sfx(520, .2f, .4f, 2, 1); hiss(.1f, .3f, .4f, .2f); } }
    if (G.guide && pressed[B_Y]) { whyon = 1; sfx(880, .1f, .3f, 2, .6f); return; }
    if (phase_ == PH_CAUGHT) { cutT += dt; if (cutT > 1.6f) { float t = raceT, y = maxf(ck, 60); race_at(y); D[0].m = 50; raceT = maxf(t, 2.6f); bladev = 20; blade = y - 200; toast("Again from here. Run!", 2.2f); } }
    { float left = dt; while (left > 0) { float s = minf(left, .017f); race_step(s); left -= s + .0001f; if (mem_open >= 0) break; } }
    if (mem_open >= 0) { helpK = 0; if (!(G.mem >> mem_open & 1)) { G.mem |= 1 << mem_open; } for (i = 0; i < 6; i++) drop_note(i + 2, .11f); save_state(); }
    A.wind = leg == L_WIND || leg == L_RIVER ? .08f + .9f * gustk : A.wind; A.roll = leg == L_WIND ? gustk * 1.4f : leg == L_RIVER ? storm_glow * .9f : 0;
    race_view(dt, 1);
    if (phase_ == PH_CAUGHT) { shade_box(96, 146, INK, .75f * minf(1, cutT * 3)); textc(1, 98, "Wiped away!", CREAM, minf(1, cutT * 3), 0); textc(0, 122, "You start again a little higher.", CREAM, minf(1, cutT * 3), 0); }
    if (toastT > 0 && phase_ != PH_CAUGHT) { float a = minf(1, toastT * 3); int l = wrap(0, toastS, 0, 0, 200, 17, 0, 0, 0); shade_box(40, 48 + l * 17, INK, .78f * a); wrap(0, toastS, -1, 42, 200, 17, AMBER, a, 1); }
    if (leg == L_CAR && phase_ == PH_DONE && !cried) { doneT = minf(doneT, 1.1f); shade_box(84, 158, INK, .8f); textc(1, 86, "She won!", TEAL, 1, 0); textc(0, 112, "Now cry, so that she believes it.", CREAM, 1, 0); button(88, 134, "A: cry", AMBER); if (pressed[B_A] && doneT > .6f) { cried = 1; doneT = 0; sweep(620, 380, .9f, .22f, 1); sfx(760, .1f, .8f, 1.01f, 1); toast("Waaah!", 1.5f); } }
    if (phase_ == PH_DONE && doneT > (leg == L_CAR ? 1.5f : 1.4f)) {
        int s = !kitwon, t = (int)(raceT * 10); if (raceT <= LEG[leg].par && !(leg == L_CAR && tries_)) s |= 2; if (leg == L_DAWN ? 1 : (G.mem >> (leg * 2) & 3) == 3) s |= 4; if (leg == L_CAR && !tries_) s |= 2; G.stars[leg] |= s; if (!G.best[leg] || t < G.best[leg]) G.best[leg] = t; page = s; mode = M_WIN; mt = 0; fade = 1; if (!replay) G.stage = leg * 4 + 2; save_state(); set_song(SG_NIGHT, 72, .7f);
    }
}

/* ---- going through the night ---- */
static void go_race(int l, int y) { race_start(l); if (y > 100 && y < LEG[l].len - 40) { race_at(y); phase_ = PH_READY; D[me].m = resume_m; raceT = resume_t * .1f; memgot = resume_g; } resume_y = 0; mode = M_RACE; mt = 0; fade = 1; whyon = 0; mem_open = -1; toastT = 0; bgth = -1; vox_stop(); set_song(LEG[l].song, LEG[l].bpm, .8f); ambience(l == L_CAR || l == L_DAWN || l == L_TUNNEL ? 0 : l == L_RIVER ? .75f : .4f, .06f, l == L_SPONGE ? 0 : l == L_CAR ? .05f : .35f, l == L_TUNNEL ? 1.2f : 1); A.roll = 0; cleaner_on = 0; }
static void go_stage(void)
{
    int l = G.stage >> 2, k = G.stage & 3; replay = 0; cleaner_on = 0; gustk = 0; save_state();
    if (G.stage >= 36) { story_start(8, 9); return; }
    if (k == 0) story_start(l, 0); else if (k == 1) go_race(l, 0); else if (k == 2) { G.stage++; go_stage(); } else story_start(l, 1);
}
static void advance(void) { G.stage++; go_stage(); }
static void enter_title(void) { mode = M_TITLE; mt = 0; menu_i = 0; confirm = 0; fade = 1; vox_stop(); set_song(SG_NIGHT, 72, .75f); ambience(.35f, .05f, .25f, 1); A.roll = 0; glass_fill(205); bgth = -1; spd = 90; cleaner_on = 0; gustk = 0; replay = 0; title_drops(); }
static int menu(const char **it, int n, int y, int lh, u32 c) { int i; if (pressed[B_UP]) { menu_i = (menu_i + n - 1) % n; sfx(700, .1f, .1f, 2, 1); confirm = 0; } if (pressed[B_DOWN]) { menu_i = (menu_i + 1) % n; sfx(760, .1f, .1f, 2, 1); confirm = 0; } if (menu_i >= n) menu_i = n - 1; for (i = 0; i < n; i++) { if (i == menu_i) { shade_box(y + i * lh - 1, y + i * lh + lh - 1, c, .26f); disc(120 - tw(0, it[i], 0) / 2 - 12, y + i * lh + 10, 3.4f, c, 1); } textc(0, y + i * lh - 1, it[i], i == menu_i ? CREAM : C(0xb8c4d8), 1, 0); } return pressed[B_A] || pressed[B_START]; }
static void title_frame(float dt)
{
    const char *it[6]; int id[6], n = 0; title_view(dt); if (has_save && G.stage < 37) { it[n] = "Go on"; id[n++] = 0; } it[n] = confirm ? "Really start again? A: yes" : has_save ? "New journey" : "Start"; id[n++] = 1; if (has_save) { it[n] = "Race again"; id[n++] = 2; } if (G.mem) { it[n] = "Memories"; id[n++] = 3; } it[n] = "Trailer"; id[n++] = 4; it[n] = "Quit"; id[n++] = 5;
    soft_box(236 - n * 18, 240, .62f);
    if (menu(it, n, 239 - n * 18, 18, TEAL)) { int k = id[menu_i]; sfx(990, .16f, .3f, 2, 1);
        if (k == 0) { resume_l = 0; go_stage_resume(); } else if (k == 1) { if (has_save && !confirm && G.stage > 0 && G.stage < 37) { confirm = 1; return; } { int m = G.mem, f = G.finished, b[NLEG], s[NLEG]; memcpy(b, G.best, sizeof b); memcpy(s, G.stars, sizeof s); defaults(); if (f) { G.mem = m; G.finished = f; memcpy(G.best, b, sizeof b); memcpy(G.stars, s, sizeof s); } } has_save = 1; mode = M_HOW; page = 0; mt = 0; fade = 1; }
        else if (k == 2) { mode = M_LEGS; menu_i = 0; mt = 0; fade = 1; } else if (k == 3) { mode = M_ALBUM; album_from = M_TITLE; page = 0; mt = 0; fade = 1; } else if (k == 4) { trailer_start(); } else running = 0; }
    if (pressed[B_MENU]) { menu_i = n - 1; }
}
static void go_stage_resume(void) { int l = G.stage >> 2; if (resume_l > 0 && resume_l <= NLEG) { go_race(resume_l - 1, 0); resume_l = 0; replay = 1; fair = G.finished && leg < L_CAR; return; } if (G.stage >= 37) { enter_title(); return; } if (G.stage < 36 && (G.stage & 3) == 1) { cleaner_on = 0; replay = 0; go_race(l, resume_y); resume_y = 0; } else go_stage(); }
static void how_frame(float dt)
{
    static const char *H_[3] = { "What is this?", "The goal", "The buttons" }; int i; how_view(dt, page); shade_box(0, 240, INK, .38f); textc(1, 4, H_[page], TEAL, 1, 0);
    if (page == 0) wrap(0, "You are Nora. You sit at the window of a night train. As a child you raced raindrops with your brother Kit. Tonight you play it again.", 12, 122, 218, 18, CREAM, 1, 1);
    else if (page == 1) wrap(0, "The blue drop is yours. The orange drop is Kit's. Bring your drop to the bottom of the window. Eat small drops on the way: a big drop is fast.", 12, 124, 218, 18, CREAM, 1, 1);
    else { static const char *B_[7][2] = { { "< >", "steer left and right" }, { "DOWN", "run faster (or A)" }, { "UP", "hold on (or B)" }, { "Y", "help: what now?" }, { "MENU", "pause, sound, quit" }, { 0, 0 } }; for (i = 0; B_[i][0]; i++) { button(12, 98 + i * 21, B_[i][0], i == 0 ? CREAM : TEAL); text(0, 70, 95 + i * 21, B_[i][1], CREAM, 1, 0); } }
    button(12, 220, "A", TEAL); text(0, 34, 217, page < 2 ? "next" : "go", CREAM, 1, 0); { char b[8]; snprintf(b, sizeof b, "%d/3", page + 1); text(2, 214, 219, b, C(0xb8c4d8), 1, 0); }
    if (mt > .4f && (pressed[B_A] || pressed[B_START])) { page++; mt = 0; sfx(880, .14f, .3f, 2, 1); if (page > 2) { G.stage = 0; story_start(0, 8); } } else if (pressed[B_B] && page) { page--; mt = 0; } else if (pressed[B_MENU]) enter_title();
}
static void win_frame(float dt)
{
    char b[60]; int s = page, i; win_view(dt); shade_box(112, 240, INK, .58f); snprintf(b, sizeof b, "Time %d:%02d", (int)raceT / 60, (int)raceT % 60); textc(0, 114, b, CREAM, 1, 0);
    { const char *T_[3] = { leg == L_CAR ? "Nora won" : leg == L_DAWN ? "Kit won" : fair ? "Before Kit" : "At the bottom", leg == L_CAR ? "She saw nothing" : "Fast", leg == L_DAWN ? "All your water" : "Both memories" }; for (i = 0; i < 3; i++) { float a = sst(.3f + i * .35f, .6f + i * .35f, mt); star(48, 146 + i * 23, 7 * (1.6f - .6f * a) * (a > 0), s >> i & 1); text(0, 66, 135 + i * 23, T_[i], s >> i & 1 ? CREAM : C(0x8a96ac), a, 0); { static int lp; int p_ = (int)(mt / .35f); if (mt < .05f) lp = 0; if (p_ != lp && p_ >= 1 && p_ <= 3) { lp = p_; if (s >> (p_ - 1) & 1) drop_note(p_ * 2, .14f); } } if (i == 1 && !(s & 2) && leg != L_CAR) { snprintf(b, sizeof b, "(under %d:%02d)", (int)LEG[leg].par / 60, (int)LEG[leg].par % 60); text(2, 112, 137 + i * 23, b, C(0x8a96ac), a, 0); } } }
    button(12, 218, "A", TEAL); text(0, 34, 215, replay ? "back" : "go on", CREAM, 1, 0); button(120, 218, "X", CREAM); text(0, 142, 215, "race again", CREAM, 1, 0);
    if (mt > .9f && pressed[B_X]) { int r = replay; go_race(leg, 0); replay = r; fair = r && G.finished && leg < L_CAR; if (!r) G.stage = leg * 4 + 1; return; }
    if (mt > .9f && (pressed[B_A] || pressed[B_START])) { sfx(990, .15f, .3f, 2, 1); if (replay) { replay = 0; mode = M_LEGS; menu_i = leg; mt = 0; fade = 1; } else advance(); }
}
static int legs_open(void) { return G.finished ? NLEG : G.stage >> 2 > NLEG - 1 ? NLEG : (G.stage >> 2) + ((G.stage & 3) >= 2); }
static void legs_frame(float dt)
{
    int n = legs_open(), i; char b[60]; card_bg(dt, n ? LEG[menu_i % (n ? n : 1)].th : TH_CITY); shade_box(0, 240, INK, .52f); textc(1, 2, "Race again", TEAL, 1, 0);
    if (!n) { textc(0, 90, "Finish the first window,", CREAM, 1, 0); textc(0, 110, "then you can race it again here.", CREAM, 1, 0); }
    if (n && pressed[B_UP]) { menu_i = (menu_i + n - 1) % n; sfx(700, .1f, .1f, 2, 1); } if (n && pressed[B_DOWN]) { menu_i = (menu_i + 1) % n; sfx(760, .1f, .1f, 2, 1); }
    for (i = 0; i < n; i++) { int y = 30 + i * 20; if (i == menu_i) shade_box(y, y + 20, TEAL, .24f); text(0, 10, y - 1, LEG[i].place, i == menu_i ? CREAM : C(0xb8c4d8), 1, 0); star(150, y + 10, 5, G.stars[i] & 1); star(166, y + 10, 5, G.stars[i] >> 1 & 1); star(182, y + 10, 5, G.stars[i] >> 2 & 1); if (G.best[i]) { snprintf(b, sizeof b, "%d:%02d", G.best[i] / 600, G.best[i] / 10 % 60); text(2, 204, y + 1, b, CREAM, 1, 0); } }
    button(12, 218, "A", TEAL); text(0, 34, 215, "race", CREAM, 1, 0); button(120, 218, "B", CREAM); text(0, 142, 215, "back", CREAM, 1, 0);
    if (n && mt > .3f && (pressed[B_A] || pressed[B_START])) { go_race(menu_i, 0); replay = 1; fair = G.finished && leg < L_CAR; } else if (pressed[B_B] || pressed[B_MENU]) enter_title();
}
static void album_frame(float dt)
{
    int i, n = 0; for (i = 0; i < NMEM; i++) n += G.mem >> i & 1; card_bg(dt, TH_SUMMER); shade_box(0, 240, INK, .72f);
    if (pressed[B_RIGHT]) page = (page + 1) % 16; if (pressed[B_LEFT]) page = (page + 15) % 16; if (pressed[B_DOWN]) page = (page + 4) % 16; if (pressed[B_UP]) page = (page + 12) % 16; for (i = 0; i < 4; i++) if (pressed[i]) sfx(700 + page * 30, .1f, .15f, 2, 1);
    for (i = 0; i < 16; i++) { float x = 30 + (i & 3) * 60, y = 24 + (i >> 2) * 37; if (i == page) ring(x, y, 19, 2.4f, TEAL, 1); if (G.mem >> i & 1) mem_pic(i, x, y, .32f); else { disc(x, y, 16, C(0x24304a), 1); textc(0, -40, "", 0, 0, 0); text(0, (int)x - 4, (int)y - 11, "?", C(0x6a7a98), 1, 0); } }
    shade_box(158, 240, INK, .7f); if (G.mem >> page & 1) { textc(1, 158, MEM[page].t, AMBER, 1, 0); wrap(0, MEM[page].s, -1, 182, 226, 17, CREAM, 1, 1); } else { char b[80]; textc(1, 158, "Not found yet", C(0xb8c4d8), 1, 0); snprintf(b, sizeof b, "A gold drop in \"%s\".", LEG[page >> 1].place); textc(0, 184, b, CREAM, 1, 0); snprintf(b, sizeof b, "You have %d of 16. B: back", n); textc(0, 204, b, C(0xb8c4d8), 1, 0); }
    if (pressed[B_B] || pressed[B_MENU] || (pressed[B_A] && mt > .3f)) { if (album_from == M_PAUSE) { mode = M_PAUSE; } else enter_title(); }
}
static void pause_frame(void)
{
    static const char *VN[4] = { "off", "low", "middle", "loud" }; char s1[40], s2[40], s3[40]; const char *it[8]; int k, d = pressed[B_RIGHT] ? 1 : pressed[B_LEFT] ? 3 : 0;
    if (pmode == M_RACE) race_view(0, 0); else story_draw(0); shade_box(0, 240, INK, .74f); textc(1, 6, "Pause", TEAL, 1, 0); snprintf(s1, sizeof s1, "Sound: %s", VN[G.vol]); snprintf(s2, sizeof s2, "Voices: %s", VN[G.voice]); snprintf(s3, sizeof s3, "Guide: %s", G.guide ? "on" : "off");
    it[0] = "Go on"; it[1] = s1; it[2] = s2; it[3] = s3; it[4] = pmode == M_RACE ? "Start this window again" : "Skip this scene"; it[5] = "Memories"; it[6] = "Title screen"; it[7] = "Save and quit"; k = menu(it, 8, 36, 21, TEAL);
    if (menu_i == 1 && (d || k)) { G.vol = (G.vol + (d ? d : 1)) & 3; sfx(880, .2f, .3f, 2, 1); } else if (menu_i == 2 && (d || k)) { G.voice = (G.voice + (d ? d : 1)) & 3; A.voice = G.voice; if (G.voice) vox(V_n2); else vox_stop(); } else if (menu_i == 3 && (d || k)) { G.guide ^= 1; sfx(880, .2f, .3f, 2, 1); }
    else if (k && menu_i == 0) { mode = pmode; } else if (k && menu_i == 4) { if (pmode == M_RACE) { int r = replay; go_race(leg, 0); replay = r; fair = r && G.finished && leg < L_CAR; } else { mode = M_STORY; vox_stop(); story_skip(); } } else if (k && menu_i == 5) { album_from = M_PAUSE; mode = M_ALBUM; page = 0; mt = 0; } else if (k && menu_i == 6) { save_state(); resume_keep(); has_save = 1; enter_title(); } else if (k && menu_i == 7) { save_state(); running = 0; }
    if (pressed[B_B] || pressed[B_MENU]) mode = pmode; if (mode != M_PAUSE) save_state();
}
static void resume_keep(void) { if (pmode == M_RACE && (phase_ == PH_RUN || (phase_ == PH_READY && D[me].y > 100)) && !replay) { resume_y = (int)D[me].y; resume_m = (int)clf(D[me].m, 20, 84); resume_t = (int)(raceT * 10); resume_g = memgot; } else resume_y = 0; }
#include "trailer.h"

static void frame(float dt)
{
    rt += dt; mt += dt; toastT = maxf(0, toastT - dt); { static const float V[4] = { 0, .35f, .65f, 1.f }; A.master = V[G.vol]; } A.voice = G.voice;
    switch (mode) {
    case M_TRAILER: trailer_frame(dt); break; case M_TITLE: title_frame(dt); break; case M_HOW: how_frame(dt); break; case M_STORY: story_frame(dt); break; case M_CARD: mode = M_STORY; break; case M_RACE: race_frame(dt); break;
    case M_WIN: win_frame(dt); break; case M_LEGS: legs_frame(dt); break; case M_ALBUM: album_frame(dt); break; case M_PAUSE: pause_frame(); break; default: credits_frame(dt); break; }
    if (fade > 0) { shade_box(0, 240, INK, fade); fade = maxf(0, fade - dt * 1.8f); }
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
static int in_game(void) { return mode == M_STORY || mode == M_RACE || mode == M_WIN || mode == M_PAUSE || (mode == M_ALBUM && album_from == M_PAUSE); }
static void quit_for_lid(void)
{
    save_state(); { char p[480]; FILE *f; snprintf(p, sizeof p, "%s/resume", sdir); if (in_game() && (f = fopen(p, "w"))) fclose(f); } SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
    execlp("instant_play", "instant_play", "save", g_argv[0], (char *)NULL); execlp("powerdown", "powerdown", "now", (char *)NULL);
#endif
    exit(0);
}
static void init_all(void) { sin_init(); noise_init(); vig_init(); audio_init(); mist_init(); lens_make(); refl_make(); grade(0); G.vol = 2; G.voice = 3; G.guide = 1; defaults(); }
#ifdef TEST
#include "test.h"
#endif
int main(int argc, char **argv)
{
    uint32_t last; int resumed = 0; g_argv = argv; (void)argc;
#ifdef FUNKEY
    { char c[64]; snprintf(c, sizeof c, "pid record %d", (int)getpid()); if (system(c)) { } } snprintf(sdir, sizeof sdir, "/mnt/FunKey/.%s", APP);
    if (getenv("WS_DIR")) snprintf(sdir, sizeof sdir, "%s", getenv("WS_DIR"));
#else
    scale = getenv("SDL_VIDEODRIVER") ? 1 : 3; snprintf(sdir, sizeof sdir, "%s", getenv("WS_DIR") ? getenv("WS_DIR") : ".windowseat");
#endif
    snprintf(spath, sizeof spath, "%s/save.txt", sdir); signal(SIGUSR1, on_usr1); init_all();
#ifdef TEST
    return test_main(argc, argv);
#endif
    has_save = load_state(); { char p[480]; FILE *f; snprintf(p, sizeof p, "%s/resume", sdir); if ((f = fopen(p, "r"))) { fclose(f); remove(p); if (has_save) { go_stage_resume(); resumed = 1; } } }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
#ifdef FUNKEY
    screen = SDL_SetVideoMode(240, 240, 16, SDL_HWSURFACE | SDL_DOUBLEBUF);
#else
    screen = SDL_SetVideoMode(240 * scale, 240 * scale, 16, SDL_SWSURFACE); SDL_WM_SetCaption("Window Seat", NULL);
#endif
    if (!screen) return 1;
    SDL_ShowCursor(SDL_DISABLE); if (!resumed) { if (!G.seen_trailer) trailer_start(); else enter_title(); }
    { SDL_AudioSpec w; memset(&w, 0, sizeof w); w.freq = SR; w.format = AUDIO_S16SYS; w.channels = 1; w.samples = 512; w.callback = audio_cb; if (SDL_OpenAudio(&w, NULL) == 0) SDL_PauseAudio(0); }
    last = SDL_GetTicks();
    { int maxf_ = getenv("WS_FRAMES") ? atoi(getenv("WS_FRAMES")) : 0, n = 0;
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
