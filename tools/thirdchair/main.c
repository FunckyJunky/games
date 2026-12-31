/* THE THIRD CHAIR - a game for the FunKey S (SDL 1.2, 240x240).  Two giants, two languages, one small chair between them. */
#include <SDL/SDL.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
static float rt;
#include "gfx.h"
#include "audio.h"
#include "clay.h"
#include "cast.h"
#include "hall.h"
#include "glyph.h"
#define APP "thirdchair"
enum { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_A, B_B, B_X, B_Y, B_L, B_R, B_START, B_FN, B_MENU, NBTN };
static int btn[NBTN], pressed[NBTN], running = 1;
static int key_to_btn(SDLKey k)
{
    switch (k) {
    case SDLK_u: case SDLK_UP: return B_UP; case SDLK_d: case SDLK_DOWN: return B_DOWN; case SDLK_l: case SDLK_LEFT: return B_LEFT; case SDLK_r: case SDLK_RIGHT: return B_RIGHT;
    case SDLK_a: return B_A; case SDLK_b: case SDLK_SPACE: return B_B; case SDLK_x: return B_X; case SDLK_y: return B_Y; case SDLK_m: return B_L; case SDLK_n: return B_R;
    case SDLK_s: case SDLK_RETURN: return B_START; case SDLK_k: return B_FN; case SDLK_q: case SDLK_ESCAPE: return B_MENU; default: return -1; }
}
#include "ui.h"
#include "script.h"
#include "game.h"
#include "play.h"
enum { M_TRAILER, M_TITLE, M_HOW, M_PLAY, M_PAUSE, M_WORDS, M_DAYS, M_CREDITS, M_ENDLESS, M_TALK };
static int mode, pmode, menu_i, page, has_save, confirm, replay; static float mt, fade;
static void enter_title(void), save_state(void);
static char sdir[400], spath[460];
static void title_scene(void) { memset(&SC, 0, sizeof SC); SC.vis = A_O | A_K; SC.mood = 2; SC.cam = CM_TITLE; SC.pick = -1; SC.who = -1; SC.nth = 1; SC.th[0] = TH_CHAIR; if (G.finished) { SC.vis |= A_KO | A_KK; SC.mood = 1; } tgt_mood[0] = tgt_mood[1] = 0; AP.x = 0; cam_jump(); }
static void scene_draw_with_chair(float t) { SC.nth = 1; SC.th[0] = TH_CHAIR; SC.vis = 0; (void)t; scene_draw(); SC.nth = 0; clay_clear(0, H); person(26 + maxf(0, 30 - t * 22), 34, .85f, -1, t < 1.4f ? t * 7 : 0, 0, 0); hall_bake(SC.mood); clay_light(120, .02f); }
#include "trailer.h"
static u32 keepkn[2]; static int keepstep;                       /* what the save keeps while an extra (a day again, small talk, the word storm) is played */
static void save_state(void)
{
    char tmp[480]; FILE *f; int stp = replay ? keepstep : G.step; u32 k0 = replay ? keepkn[0] : G.kn[0], k1 = replay ? keepkn[1] : G.kn[1]; mkdir(sdir, 0755); snprintf(tmp, sizeof tmp, "%s.new", spath); f = fopen(tmp, "w"); if (!f) return;
    fprintf(f, "1 %d %d %d %d %d %d %d %d %d %d %d %u %u %u %u %d %d %d %d %d %d %d %d\n", stp, G.vol, G.voice, G.guide, G.seen_trailer, G.finished, G.na, G.nb, G.choice, G.best, G.done, k0, k1, G.t2[0], G.t2[1], G.chairs, G.half, G.mk[0], G.mk[1], G.mk[2], G.mk[3], G.mk[4], G.mk[5]); fclose(f); remove(spath); rename(tmp, spath);
}
static void defaults(void) { memset(&G, 0, sizeof G); G.vol = 2; G.voice = 3; G.guide = 1; G.na = C_HEART; G.nb = C_STONE; }
static int load_state(void)
{
    FILE *f = fopen(spath, "r"); int v = 0, ok; if (!f) return 0; ok = fscanf(f, "%d %d %d %d %d %d %d %d %d %d %d %d %u %u %u %u %d %d %d %d %d %d %d %d", &v, &G.step, &G.vol, &G.voice, &G.guide, &G.seen_trailer, &G.finished, &G.na, &G.nb, &G.choice, &G.best, &G.done, &G.kn[0], &G.kn[1], &G.t2[0], &G.t2[1], &G.chairs, &G.half, &G.mk[0], &G.mk[1], &G.mk[2], &G.mk[3], &G.mk[4], &G.mk[5]) == 24 && v == 1; fclose(f);
    if (!ok || G.step < 0 || G.step >= NST || G.na < 0 || G.na >= NC || G.nb < 0 || G.nb >= NC || G.mk[0] >= NC || G.mk[1] >= NC || G.mk[2] >= NC || G.mk[3] >= NC || G.mk[4] >= NC || G.mk[5] >= NC || G.mk[0] < 0 || G.mk[1] < 0 || G.mk[2] < 0 || G.mk[3] < 0 || G.mk[4] < 0 || G.mk[5] < 0) { defaults(); return 0; } G.vol &= 3; G.voice &= 3; G.guide &= 1; G.finished &= 1; if (instant(ST[G.step].k)) G.step = chapter_of(G.step); return 1;
}
/* ---- film look: a soft curve, cool shade, warm light, a little grain ---- */
static uint8_t lut_[3][256]; static uint16_t out[W * H];
static void grade(void) { int i, k; static const float SH_[3] = { .008f, .000f, .030f }, WM[3] = { .016f, .004f, -.014f }; for (i = 0; i < 256; i++) { float x = i / 255.f, y = x * 1.08f, s; y = y * (2.51f * y * .6f + .45f) / (y * (2.43f * y * .6f + .59f) + .44f) * 1.05f; y = mixf(x, y, .55f); s = (1 - x) * (1 - x); for (k = 0; k < 3; k++) lut_[k][i] = (uint8_t)(cl01(y + SH_[k] * s + WM[k] * x * x) * 255); } }
static void film565(void)
{
    static const uint8_t B[4][4] = { { 0, 4, 1, 5 }, { 6, 2, 7, 3 }, { 1, 5, 0, 4 }, { 7, 3, 6, 2 } }; int x, y; static u32 g_; g_ = g_ * 1664525u + 1013904223u;
    for (y = 0; y < H; y++) { const u32 *p = fb + y * W; uint16_t *q = out + y * W; const uint8_t *b = B[y & 3], *n = ntex + ((y * 5 + (g_ >> 24)) & 255) * 256; int o = (g_ >> 16) & 255;
        for (x = 0; x < W; x++) { u32 c = p[x]; int d = b[x & 3] + ((n[(x * 7 + o) & 255] - 128) >> 6), r = lut_[0][(c >> 16) & 255] + d, g = lut_[1][(c >> 8) & 255] + (d >> 1), l = lut_[2][c & 255] + d;
            r = r > 255 ? 255 : r < 0 ? 0 : r; g = g > 255 ? 255 : g < 0 ? 0 : g; l = l > 255 ? 255 : l < 0 ? 0 : l; q[x] = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (l >> 3)); } }
}
/* ---- modes ---- */
static void replay_end(void) { if (replay) { replay = 0; G.step = keepstep; G.kn[0] = keepkn[0]; G.kn[1] = keepkn[1]; } }
static void extra(int r) { keepkn[0] = G.kn[0]; keepkn[1] = G.kn[1]; keepstep = G.step; replay = r; }
static void enter_title(void) { replay_end(); mode_endless = 0; mode = M_TITLE; mt = 0; menu_i = 0; confirm = 0; fade = 1; vox_stop(); av_stop(); why = 0; rdT = 0; title_scene(); song(SG_TITLE, 96, .8f); }
static void go_play(int i) { mode = M_PLAY; mt = 0; fade = 1; rebuild(i); }
static void finish(void) { if (replay) replay_end(); else { G.done = 1; G.step = 0; } G.finished = 1; mode = M_CREDITS; mt = 0; newname = "sorry"; save_state(); }
static void words_day(int day) { int k, d = 0; for (k = 0; k < NST; k++) { const Step *s = &ST[k]; if (s->k == K_DAY) d = s->v; if (d >= day) break; if (s->k == K_MEAN) learn(s->v, s->who); if (s->k == K_PICK || s->k == K_PAIRS || (s->k == K_TALK && s->w[0] < C_YOU)) { int i; for (i = 0; i < 6 && s->w[i] >= 0; i++) learn(s->w[i], s->k == K_PAIRS ? L_BOTH : s->who); } } }
static int menu_move(int n) { if (pressed[B_UP]) { menu_i = (menu_i + n - 1) % n; snd_tap(.6f); confirm = 0; } if (pressed[B_DOWN]) { menu_i = (menu_i + 1) % n; snd_tap(.6f); confirm = 0; } if (menu_i >= n) menu_i = n - 1; return pressed[B_A] || pressed[B_START]; }
static void menu_draw(const char **it, int n, int y, int lh, int x0, int w) { int i; for (i = 0; i < n; i++) { int on = i == menu_i, xx = x0 + w / 2 - tw(0, it[i], 0) / 2; const char *p; rbox(x0, y + i * lh, w, lh - 3, on ? AMBER : INK, on ? 1 : .62f); if (on) for (p = it[i]; *p; p++) xx += glyph(0, xx, y + i * lh + (lh - 22) / 2, *p, INK, 1); else text(0, xx, y + i * lh + (lh - 22) / 2, it[i], CREAM, 1, 0); } }
static void title_frame(float dt)
{
    const char *it[9]; int id[9], n = 0, go; scene_step(dt); scene_draw(); logo(2, cl01(mt * 1.4f)); if (has_save && !G.done && G.step > 0) { it[n] = "Go on"; id[n++] = 0; } it[n] = confirm ? "Sure? A: yes" : G.step > 0 && !G.done ? "New game" : G.finished ? "Play again" : "Start"; id[n++] = 1; if (G.finished) { it[n] = "Word storm"; id[n++] = 2; it[n] = "Small talk"; id[n++] = 3; it[n] = "Days"; id[n++] = 4; } it[n] = "Trailer"; id[n++] = 5; it[n] = "Quit"; id[n++] = 6; go = menu_move(n) && mt > .2f; if (n > 5) { const char *a[4], *b_[4]; int i, m = menu_i, q = 0, r = 0; for (i = 0; i < n; i++) if (i < 4) a[q++] = it[i]; else b_[r++] = it[i]; menu_i = m < 4 ? m : 99; menu_draw(a, q, 154, 21, 8, 108); menu_i = m >= 4 ? m - 4 : 99; menu_draw(b_, r, 154, 21, 124, 108); menu_i = m; if (pressed[B_RIGHT] && m < 4) menu_i = minf(n - 1, m + 4); if (pressed[B_LEFT] && m >= 4) menu_i = m - 4; } else menu_draw(it, n, 238 - n * 21, 21, 66, 108);
    if (go) { int k = id[menu_i]; chime_ok(); if (k == 0) go_play(G.step); else if (k == 1) { if (G.step > 0 && !G.done && !confirm) { confirm = 1; return; } G.step = 0; G.done = 0; if (!G.finished) { G.t2[0] = G.t2[1] = 0; G.half = 0; G.chairs = 0; } G.kn[0] = G.kn[1] = 0; has_save = 1; mode = M_HOW; page = 0; mt = 0; fade = 1; } else if (k == 2) { mode = M_ENDLESS; mt = 0; fade = 1; SC.vis = A_O | A_K; SC.nth = 0; SC.mood = 2; extra(3); words_day(10); si = 0; Z.assist = 0; mode_endless = 1; storm_start(L_O, 999, 1); Z.endless = 1; Z.assist = 0; storm_next(); song(SG_STORM, 116, .7f); } else if (k == 3) { int i; extra(2); words_day(10); for (i = 0; i < NST; i++) if (ST[i].k == K_CHAT && ST[i].who == L_BOTH) break; mode = M_PLAY; mt = 0; fade = 1; SC.vis = A_O | A_K; SC.nth = 0; si = i; step_enter(); } else if (k == 4) { mode = M_DAYS; menu_i = 0; mt = 0; } else if (k == 5) trailer_start(); else running = 0; }
    if (pressed[B_MENU]) menu_i = n - 1;
}
static void how_frame(float dt)
{
    static const char *H_[3] = { "What is this?", "The goal", "The buttons" }; int i; scene_step(dt); if (mt < .05f) { title_scene(); SC.mood = page == 1 ? 1 : 2; SC.cam = page == 0 ? CM_WIDE : CM_WIDE; } SC.act = page == 1 ? AC_HAPPY : 0; scene_draw(); shade_box(0, 24, INK, .7f); textc(1, 1, H_[page], AMBER, 1, 0);
    if (page == 0) { panel(116); wrap(0, "Two giants are at war. They do not speak the same language. You sit between them, on the third chair, and you help them talk.", 9, 122, 224, 18, CREAM, 1, 1); }
    else if (page == 1) { panel(116); wrap(0, "Find out what their words mean. Look at their hands and eyes. Then say it in the other language. You can always try again.", 9, 122, 224, 18, CREAM, 1, 1); }
    else { static const char *B_[6][2] = { { "+", "arrows: choose, or walk" }, { "A", "yes, take, go on" }, { "B", "back" }, { "X", "hear the words again" }, { "Y", "help! What now?" }, { "MENU", "pause, my words, sound" } }; shade_box(24, 240, INK, .80f); for (i = 0; i < 6; i++) { button(10, 36 + i * 29, B_[i][0], i == 1 ? ROSE : i == 4 ? AMBER : CREAM); text(0, 62, 33 + i * 29, B_[i][1], CREAM, 1, 0); } }
    button(9, 221, "A", ROSE); text(0, 30, 218, page < 2 ? "next" : "start", CREAM, 1, 0); { char b[8]; snprintf(b, sizeof b, "%d/3", page + 1); text(2, 212, 221, b, DIM, 1, 0); }
    if (mt > .4f && (pressed[B_A] || pressed[B_START])) { page++; mt = 0; chime_ok(); if (page > 2) go_play(0); } else if (pressed[B_B] && page) { page--; mt = 0; } else if (pressed[B_MENU]) enter_title();
}
static void open_pause(void) { pmode = mode; mode = M_PAUSE; menu_i = 0; mt = 0; confirm = 0; vox_stop(); av_stop(); save_state(); }
static float hold_bpm;
static void pause_frame(void)
{
    static const char *V3[4] = { "off", "low", "mid", "loud" }; char a[9][34]; const char *it[9]; int n = 0, id[9], go, k, d; if (mt < .04f) { hold_bpm = A.bpm; A.bpm = 0; } draw_world(); shade_box(0, 240, INK, .74f); textc(1, 3, "Pause", AMBER, 1, 0);
#define IT(k_, ...) do { snprintf(a[n], 34, __VA_ARGS__); it[n] = a[n]; id[n++] = k_; } while (0)
    IT(0, "Go on"); IT(4, "My words"); IT(1, "< Sound: %s >", V3[G.vol]); IT(2, "< Voices: %s >", V3[G.voice]); IT(3, "< Guide: %s >", G.guide ? "on" : "off"); if (pmode == M_PLAY && replay != 2) IT(5, "This day again"); IT(6, "Title screen"); IT(7, "Quit game");
    go = menu_move(n); menu_draw(it, n, 28, 24, 30, 180); textc(2, 224, "The game saves by itself", DIM, 1, 0); d = pressed[B_RIGHT] || (go && id[menu_i] >= 1 && id[menu_i] <= 3) ? 1 : pressed[B_LEFT] ? 3 : 0; if (d) { if (id[menu_i] == 1) { G.vol = (G.vol + d) & 3; snd_tap(1); } else if (id[menu_i] == 2) { G.voice = (G.voice + d) & 3; A.voice = G.voice; if (G.voice) vox(V_a1); else vox_stop(); } else if (id[menu_i] == 3) { G.guide ^= 1; snd_tap(1); } }
    if (pressed[B_MENU] || pressed[B_B] || (go && id[menu_i] == 0) || (pressed[B_START] && !(id[menu_i] > 3))) { vox_stop(); mode = pmode; A.bpm = hold_bpm; memset(pressed, 0, sizeof pressed); save_state(); if (mode == M_PLAY && ST[si].k == K_VO) stt = 0; return; } if (!go) return; k = id[menu_i];
    if (k == 4) { mode = M_WORDS; page = 0; mt = 0; snd_page(); } else if (k == 5) { A.bpm = hold_bpm; go_play(chapter_of(si)); } else if (k == 6) { A.bpm = hold_bpm; enter_title(); } else if (k == 7) running = 0;
}
static void words_frame(void)
{
    int8_t l[NC]; int n = 0, i, c, np; char b[20]; for (c = 0; c < NC; c++) if (c != C_TAKE && c != C_COME && (known(c, L_O) || known(c, L_K))) l[n++] = c; else if ((c == C_TAKE || c == C_COME) && known(c, L_K)) l[n++] = c; np = (n + 7) / 8; if (np < 1) np = 1; draw_world(); shade_box(0, 240, INK, .84f); textc(1, 0, "My words", AMBER, 1, 0); if (!n) textc(0, 100, "No words yet.", CREAM, 1, 0); if (pressed[B_RIGHT] || pressed[B_A]) { page = (page + 1) % np; snd_page(); } if (pressed[B_LEFT]) { page = (page + np - 1) % np; snd_page(); }
    for (i = page * 8; i < n && i < page * 8 + 8; i++) { int q = i - page * 8, x = q >= 4 ? 126 : 8, y = 27 + (q % 4) * 47, w; const char *g; c = l[i]; g = c == C_GIVE && !known(c, L_K) ? "give" : known(c, L_K) ? gloss(c, L_K) : gloss(c, L_O); w = tw(0, g, 0); if (known(c, L_O)) tile_draw(1, c, L_O, x, y, 1, 1); if (known(c, L_K)) tile_draw(1, c, L_K, x + 34, y, 1, 1); if (G.half && known(c, L_O) && known(c, L_K)) tile_draw(1, c, L_BOTH, x + 74, y, 1, 1); text(0, x + (G.half ? 51 : 31) - w / 2, y + 27, g, CREAM, 1, 0); }
    button(9, 221, "B", CREAM); text(0, 30, 218, "back", CREAM, 1, 0); if (np > 1) { snprintf(b, sizeof b, "< %d/%d >", page + 1, np); text(0, 232 - tw(0, b, 0), 218, b, CREAM, 1, 0); } if (mt > .2f && (pressed[B_B] || pressed[B_MENU] || pressed[B_START])) { mode = M_PAUSE; mt = .1f; menu_i = 1; }
}
static void days_frame(float dt)
{
    static char nm[9][40]; const char *it[9]; int id[9], n = 0, i; for (i = 0; i < NST && n < 9; i++) if (ST[i].k == K_DAY) { snprintf(nm[n], 40, "%s", ST[i].goal); it[n] = nm[n]; id[n++] = i; } scene_step(dt); scene_draw(); shade_box(0, 240, INK, .6f); textc(1, 2, "Days", AMBER, 1, 0); if (menu_move(n) && mt > .25f) { extra(1); G.kn[0] = G.kn[1] = 0; words_day(ST[id[menu_i]].v); go_play(id[menu_i]); return; } menu_draw(it, n, 28, 24, 24, 192); button(9, 221, "B", CREAM); text(0, 30, 218, "back", CREAM, 1, 0); if (pressed[B_B] || pressed[B_MENU]) enter_title();
}
static void endless_frame(float dt)
{
    char b[60]; int r; if (pressed[B_MENU] || pressed[B_START]) { open_pause(); return; } if (confirm == 7) { scene_step(dt); scene_draw(); shade_box(50, 190, INK, .8f); textc(1, 60, "Enough words!", ROSE, 1, 0); snprintf(b, sizeof b, "%d points", Z.score); textc(1, 90, b, CREAM, 1, 0); snprintf(b, sizeof b, page ? "Your best storm!" : "Best: %d", G.best); textc(0, 122, b, AMBER, 1, 0); button(50, 156, "A", ROSE); text(0, 72, 153, "again", CREAM, 1, 0); button(130, 156, "B", CREAM); text(0, 152, 153, "title", CREAM, 1, 0); if (mt > .6f && pressed[B_A]) { confirm = 0; storm_start(L_O, 999, 1); Z.endless = 1; Z.assist = 0; storm_next(); } else if (mt > .6f && pressed[B_B]) { confirm = 0; enter_title(); } return; }
    r = storm_frame(dt); A.bpm = minf(168, 108 + Z.i * .8f); scene_step(dt); scene_draw(); storm_draw(1); if (r == 2) { page = Z.score > G.best; if (page) G.best = Z.score; save_state(); confirm = 7; mt = 0; snd_boom(1); }
}
static void credits_frame(float dt)
{
    static const char *T_[] = { "THE THIRD CHAIR", "", "Nobody knows who said", "the new word first.", "", "It is in both books now.", "It means:", "@", "", "In your language:", "sorry.", "", "", "Voices", "made with ElevenLabs", "", "Letters", "Rubik, Chango", "(SIL Open Font License)", "", "Everything else", "clay, and one night", "for Oleksiy", "31 December 2026", "", "", "New on the title screen:", "Word storm", "Small talk", "Days", "", "", "Good night, interpreter.", 0 }; int i, n = 0; char b[60]; float y0 = 200 - mt * 17; scene_step(dt); SC.vis = A_O | A_K | A_P | A_KO | A_KK | A_CH; SC.cam = CM_WIDE; SC.mood = 1; SC.nth = 0; scene_draw(); shade_box(0, 240, INK, .52f * cl01(mt)); for (i = 0; T_[i]; i++) n++;
    for (i = 0; i < n; i++) { float y = y0 + i * 22; const char *s = T_[i]; if (y < -30 || y > 244) continue; if (s[0] == '@') { snprintf(b, sizeof b, "%s %s", gloss(G.na, L_K), gloss(G.nb, L_K)); s = b; } textc(i == 0 ? 1 : 0, (int)y, s, i == 0 || i == 7 ? AMBER : i > 26 && i < 30 ? TEAL : CREAM, 1, 0); if (i == 8) tile_draw(0, C_NEW, 2, 14, (int)y - 42, 1, 1); }
    if (mt > 3) button(218, 222, "A", ROSE); if ((mt > 3 && (pressed[B_A] || pressed[B_START] || pressed[B_MENU])) || y0 + n * 22 < -10) enter_title();
}
static void frame(float dt)
{
    rt += dt; if (rt > 6000) rt -= 6000; mt += dt; A.voice = G.voice; A.master = (float[4]){ 0, .4f, .8f, 1.3f }[G.vol]; A.water = SC.cell && mode == M_PLAY ? .03f : 0; A.wind = SC.mood == 3 && mode != M_TITLE && !SC.cell ? .05f : 0;
    switch (mode) { case M_TRAILER: trailer_frame(dt); break; case M_TITLE: title_frame(dt); break; case M_HOW: how_frame(dt); break; case M_PAUSE: pause_frame(); break; case M_WORDS: words_frame(); break; case M_DAYS: days_frame(dt); break; case M_CREDITS: credits_frame(dt); break; case M_ENDLESS: endless_frame(dt); break;
    case M_PLAY: if (pressed[B_MENU] || pressed[B_START]) { open_pause(); break; } scene_step(dt); { int o = si; step_frame(dt); if (mfade > 0) { fade = .8f; mfade = 0; } if (replay == 2 && (si != o || mode != M_PLAY)) { enter_title(); } } break; default: break; }
    if (fade > 0) { shade_box(0, 240, INK, minf(1, fade)); fade -= dt * 2.4f; } film565();
}
static volatile sig_atomic_t lid; static void on_usr1(int s) { (void)s; lid = 1; }
static SDL_Surface *screen; static int scale = 1; static char **g_argv;
static void present(void)
{
    int x, y; if (SDL_MUSTLOCK(screen)) SDL_LockSurface(screen);
    if (scale == 1) for (y = 0; y < H; y++) memcpy((uint8_t *)screen->pixels + y * screen->pitch, out + y * W, W * 2);
    else for (y = 0; y < H * scale; y++) { uint16_t *d = (uint16_t *)((uint8_t *)screen->pixels + y * screen->pitch); const uint16_t *s = out + (y / scale) * W; for (x = 0; x < W * scale; x++) d[x] = s[x / scale]; }
    if (SDL_MUSTLOCK(screen)) SDL_UnlockSurface(screen); SDL_Flip(screen);
}
static int in_game(void) { return mode == M_PLAY || mode == M_PAUSE || mode == M_WORDS; }
static void quit_for_lid(void)
{
    if (replay) replay_end(); save_state(); { char p[480]; FILE *f; snprintf(p, sizeof p, "%s/resume", sdir); if (in_game() && (f = fopen(p, "w"))) fclose(f); } SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
    execlp("instant_play", "instant_play", "save", g_argv[0], (char *)NULL); execlp("powerdown", "powerdown", "now", (char *)NULL);
#endif
    exit(0);
}
static void resume_game(void) { if (G.done || G.step < 0 || G.step >= NST) enter_title(); else go_play(G.step); }
static void init_all(void) { sin_init(); noise_init(); vig_init(); finger_init(); clay_init(); audio_init(); grade(); defaults(); tiles_bake(); SC.pick = -1; SC.who = -1; cam_jump(); }
#ifdef TEST
#include "test.h"
#endif
int main(int argc, char **argv)
{
    uint32_t last; int resumed = 0, nosound = 0; g_argv = argv; (void)argc;
#ifdef FUNKEY
    { char c[64]; snprintf(c, sizeof c, "pid record %d", (int)getpid()); if (system(c)) { } } snprintf(sdir, sizeof sdir, "/mnt/FunKey/.%s", APP);
    if (getenv("TC_DIR")) snprintf(sdir, sizeof sdir, "%s", getenv("TC_DIR"));
#else
    scale = getenv("SDL_VIDEODRIVER") ? 1 : 3; snprintf(sdir, sizeof sdir, "%s", getenv("TC_DIR") ? getenv("TC_DIR") : ".thirdchair");
#endif
    snprintf(spath, sizeof spath, "%s/save.txt", sdir); signal(SIGUSR1, on_usr1); init_all();
#ifdef TEST
    return test_main(argc, argv);
#endif
    has_save = load_state(); bake_new(); { char p[480]; FILE *f; snprintf(p, sizeof p, "%s/resume", sdir); if ((f = fopen(p, "r"))) { fclose(f); remove(p); if (has_save) { resume_game(); resumed = 1; } } }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
#ifdef FUNKEY
    screen = SDL_SetVideoMode(240, 240, 16, SDL_HWSURFACE | SDL_DOUBLEBUF);
#else
    screen = SDL_SetVideoMode(240 * scale, 240 * scale, 16, SDL_SWSURFACE); SDL_WM_SetCaption("The Third Chair", NULL);
#endif
    if (!screen) return 1;
    SDL_ShowCursor(SDL_DISABLE); if (!resumed) { if (!G.seen_trailer) trailer_start(); else enter_title(); }
    { SDL_AudioSpec w; memset(&w, 0, sizeof w); w.freq = SR; w.format = AUDIO_S16SYS; w.channels = 1; w.samples = 512; w.callback = audio_cb; if (SDL_OpenAudio(&w, NULL) == 0) SDL_PauseAudio(0); else nosound = 1; }
    last = SDL_GetTicks();
    { int maxf_ = getenv("TC_FRAMES") ? atoi(getenv("TC_FRAMES")) : 0, n = 0;
    while (running) {
        uint32_t now = SDL_GetTicks(); float dt = (now - last) * .001f; SDL_Event e; last = now; if (dt > .066f) dt = .066f; if (dt < .001f) dt = .001f; memset(pressed, 0, sizeof pressed);
        while (SDL_PollEvent(&e)) { if (e.type == SDL_QUIT) running = 0; else if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) { int b = key_to_btn(e.key.keysym.sym); if (b >= 0) { if (e.type == SDL_KEYDOWN && !btn[b]) pressed[b] = 1; btn[b] = e.type == SDL_KEYDOWN; } } }
        if (lid) quit_for_lid();
        if (nosound) { static int16_t nb[1600]; audio_cb(0, (Uint8 *)nb, (int)(dt * SR) * 2); }      /* the clock of the band lives in the sound: without sound it is turned by hand */
        frame(dt); present(); if (maxf_ && ++n >= maxf_) running = 0;
        { uint32_t sp_ = SDL_GetTicks() - now; if (sp_ < 28) SDL_Delay(28 - sp_); } } }
    if (replay) replay_end(); save_state(); SDL_CloseAudio(); SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
#endif
    return 0;
}
