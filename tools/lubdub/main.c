/* LUB DUB - a game for the FunKey S (SDL 1.2, 240x240).  You are a heart. */
#include <SDL/SDL.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
static float rt;
#include "gfx.h"
#include "audio.h"
#include "lit.h"
#include "art.h"
#include "sets.h"
#include "tunnel.h"
#define APP "lubdub"
enum { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_A, B_B, B_X, B_Y, B_L, B_R, B_START, B_FN, B_MENU, NBTN };
static int btn[NBTN], pressed[NBTN], running = 1;
static int key_to_btn(SDLKey k)
{
    switch (k) {
    case SDLK_u: case SDLK_UP: return B_UP; case SDLK_d: case SDLK_DOWN: return B_DOWN; case SDLK_l: case SDLK_LEFT: return B_LEFT; case SDLK_r: case SDLK_RIGHT: return B_RIGHT;
    case SDLK_a: return B_A; case SDLK_b: case SDLK_SPACE: return B_B; case SDLK_x: return B_X; case SDLK_y: return B_Y; case SDLK_m: return B_L; case SDLK_n: return B_R;
    case SDLK_s: case SDLK_RETURN: return B_START; case SDLK_k: return B_FN; case SDLK_q: case SDLK_ESCAPE: return B_MENU; default: return -1; }
}
#include "play.h"
#include "view.h"
/* ---- state ---- */
enum { M_TRAILER, M_TITLE, M_HOW, M_STORY, M_PLAY, M_WIN, M_KEPT, M_LIFE, M_PAUSE, M_CREDITS };
static int mode, pmode, menu_i, page, has_save, confirm, replay, whyon, kept_from; static float mt, fade; static int introT;
static void enter_title(void), open_pause(void), save_state(void);
#include "story.h"
#include "trailer.h"
static char sdir[400], spath[460];
/* ---- a chapter of this moment, for the lid ---- */
static void world_save(void)
{
    char p[480], r[480]; FILE *f; int i = 0x1ab0004, z = sizeof S; float a = A.bpm; snprintf(p, sizeof p, "%s/world.new", sdir); if (!(f = fopen(p, "wb"))) return; fwrite(&i, 4, 1, f); fwrite(&z, 4, 1, f); fwrite(&G.stage, 4, 1, f); fwrite(&replay, 4, 1, f); fwrite(&S, sizeof S, 1, f); fwrite(&a, 4, 1, f); fwrite(taken, 1, 64, f); i = 0x600d; fwrite(&i, 4, 1, f); fclose(f); snprintf(r, sizeof r, "%s/world.bin", sdir); remove(r); rename(p, r);
}
static void world_forget(void) { char p[480]; snprintf(p, sizeof p, "%s/world.bin", sdir); remove(p); }
static int okf(float x) { return x > -1e5f && x < 1e5f; }
static int world_load(void)
{
    char p[480]; FILE *f; int i = 0, st = -1, rp = 0, ok = 0; float a = 0; static uint8_t keep[sizeof S], tk[64]; snprintf(p, sizeof p, "%s/world.bin", sdir); if (!(f = fopen(p, "rb"))) return 0;
    if (fread(&i, 4, 1, f) == 1 && i == 0x1ab0004 && fread(&i, 4, 1, f) == 1 && i == (int)sizeof S && fread(&st, 4, 1, f) == 1 && fread(&rp, 4, 1, f) == 1 && (rp || st == G.stage)) ok = fread(keep, sizeof S, 1, f) == 1 && fread(&a, 4, 1, f) == 1 && fread(tk, 1, 64, f) == 64 && fread(&i, 4, 1, f) == 1 && i == 0x600d; fclose(f); if (!ok) return 0;
    { int ch, seg; memcpy(&ch, keep + ((char *)&S.ch - (char *)&S), 4); memcpy(&seg, keep + ((char *)&S.seg - (char *)&S), 4); if (ch < 0 || ch > C_NIGHT || seg < 0 || seg > 2 || (!rp && ch != G.stage / 3)) return 0; play_start(ch); if (seg) go_seg(seg == 2 ? 0 : seg); memcpy(&S, keep, sizeof S); memcpy(taken, tk, 64); S.goldT = -1; S.gold &= 15; if ((S.gold & 3) > 2) S.gold = 2; if (S.step < 0 || S.step > 7 || S.assist < 0 || S.assist > 4 || !okf(S.z) || !okf(S.x) || !okf(S.y) || !okf(S.ph) || !okf(S.dist) || S.won || (ch == C_ICE && dsolid(S.x, S.y))) { play_start(ch); return replay = rp, 1; } }
    replay = rp; barkQ = -1; barkT = 0; dist_for = -1; if (S.ch == C_STAIRS && S.seg == 2) set_go(ST_PARK);
    if (nmk && loopbars) { song_at(-4); S.ph = -4; S.mi = 0; } else if (nmk && S.ph > 0) { float b = fli(S.ph / 4) * 4.f; for (i = 0; i < nmk && mk[i].b < b; i++) mk[i].st = 1; S.mi = i; song_at(b - 4); S.ph = b - 4; } else if (nmk) { S.mi = 0; song_at(-4); S.ph = -4; }
    if (CP[S.ch].gm == GM_ZONE) { SDL_LockAudio(); A.ph = 0; A.lim = 0; mu_i = -1; SDL_UnlockAudio(); S.est = maxf(S.est, 60); S.lastT = 0; } return 1;
}
static void save_state(void)
{
    char tmp[480]; FILE *f; int i; mkdir(sdir, 0755); snprintf(tmp, sizeof tmp, "%s.new", spath); f = fopen(tmp, "w"); if (!f) return;
    fprintf(f, "1 %d %d %d %d %d %d %d %u %u\n", G.stage, G.guide, G.vol, G.voice, G.seen_trailer, G.finished, G.night, G.kept, G.beats); for (i = 0; i < NCH; i++) fprintf(f, "%d ", G.stars[i]); fprintf(f, "\n"); fclose(f); remove(spath); rename(tmp, spath);
}
static int load_state(void)
{
    FILE *f = fopen(spath, "r"); int v = 0, i, bad = 0; if (!f) return 0;
    if (fscanf(f, "%d %d %d %d %d %d %d %d %u %u", &v, &G.stage, &G.guide, &G.vol, &G.voice, &G.seen_trailer, &G.finished, &G.night, &G.kept, &G.beats) != 10 || v != 1) bad = 1; for (i = 0; i < NCH && !bad; i++) if (fscanf(f, "%d", &G.stars[i]) != 1) bad = 1; else G.stars[i] &= 7;
    fclose(f); if (!bad && (G.stage < 0 || G.stage > ENDST)) bad = 1; if (bad) { memset(&G, 0, sizeof G); G.guide = 1; G.vol = 2; G.voice = 3; return 0; } G.guide &= 1; G.vol &= 3; G.voice &= 3; G.finished &= 1; G.kept &= 0xffffff; if (G.night < 0) G.night = 0; return 1;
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
/* ---- going through a life ---- */
static void song_story(int ch, int post)
{
    static const uint8_t SO[NCH][2] = { { SG_NONE, SG_LULL }, { SG_TITLE, SG_TITLE }, { SG_STAGE, SG_TITLE }, { SG_STAGE, SG_TITLE }, { SG_LULL, SG_TITLE }, { SG_TITLE, SG_DANCE }, { SG_LULL, SG_LULL }, { SG_ALONE, SG_TITLE }, { SG_ALONE, SG_TITLE }, { SG_RADIO, SG_ALONE }, { SG_NONE, SG_TITLE }, { SG_LULL, SG_END } }; A.muf = ch == 0 && !post ? .4f : ch == C_SONG && !post ? .8f : 1; A.water = ch == 0 && !post ? .08f : 0; A.wind = ch == C_ICE ? .05f : ch == C_STAIRS && !post ? .02f : 0; mu_layers = .5f; song(SO[ch][post], ch == 3 || ch == 2 ? 80 : ch == C_SONG && post ? 50 : 72, .55f);
}
static void go_chapter(int ch, int resume) { vox_stop(); toastT = 0; whyon = 0; menu_i = 0; if (!resume) { play_start(ch); introT = 1; } else introT = 0; mode = M_PLAY; mt = 0; fade = 1; }
static void go_stage(void)
{
    int ch, k; for (;;) { ch = G.stage / 3; k = G.stage % 3; if (G.stage >= ENDST) { mode = M_CREDITS; G.finished = 1; mt = 0; fade = 1; song(SG_END, 88, .9f); mu_layers = 1; A.muf = 1; A.water = A.wind = 0; save_state(); return; } if (k == 1) { save_state(); go_chapter(ch, 0); return; } song_story(ch, k == 2); if (story_start(ch * 2 + (k == 2))) { mode = M_STORY; mt = 0; fade = 1; save_state(); return; } G.stage++; }
}
static void advance(void) { G.stage++; go_stage(); }
static void enter_title(void) { mode = M_TITLE; mt = 0; menu_i = 0; confirm = 0; fade = 1; vox_stop(); song(SG_TITLE, 80, .8f); mu_layers = .5f; A.muf = 1; A.water = .02f; A.wind = .02f; replay = 0; sbeat = 0; }
static void resume_play(void) { if (mode == M_PLAY) { /* a moment to find the beat again */ if (nmk && !S.won) { if (loopbars) { song_at(-4); S.ph = -4; S.mi = 0; { int i; for (i = 0; i < nmk; i++) mk[i].st = 0; } } else { float b = maxf(0, fli(S.ph / 4) * 4.f); int i; for (i = 0; i < nmk; i++) if (mk[i].b >= b) mk[i].st = 0; for (i = 0; i < nmk && mk[i].b < b; i++) { } S.mi = i; song_at(b - 4); S.ph = b - 4; } } A.bpm = CP[S.ch].gm == GM_ZONE ? S.est : nmk ? CP[S.ch].bpm * (1 - .05f * S.assist) : CP[S.ch].bpm; if (S.ch == C_SONG && S.seg == 1) A.bpm = 60; } }
static void hold_band(int on) { static float b; if (on) { if (A.bpm > 0) b = A.bpm; A.bpm = 0; } else A.bpm = b; }
static void open_pause(void) { pmode = mode; mode = M_PAUSE; menu_i = 0; confirm = 0; hold_band(1); vox_stop(); barkQ = -1; barkT = 0; if (pmode == M_PLAY && !S.won) world_save(); save_state(); }
static void close_pause(void) { mode = pmode; hold_band(0); memset(pressed, 0, sizeof pressed); resume_play(); }
static int menu_move(int n) { if (pressed[B_UP]) { menu_i = (menu_i + n - 1) % n; sfx(700, .1f, .1f, 2, 1); confirm = 0; } if (pressed[B_DOWN]) { menu_i = (menu_i + 1) % n; sfx(760, .1f, .1f, 2, 1); confirm = 0; } if (menu_i >= n) menu_i = n - 1; return pressed[B_A] || pressed[B_START]; }
static void story_beat(float dt, float per) { static float b; b += dt; sbeat = maxf(0, sbeat - dt * 2.4f); if (b > per) { b = 0; sbeat = 1; snd_lub(.28f); } }
static void title_frame(float dt)
{
    const char *it[8]; int id[8], n = 0, i; story_beat(dt, .75f); title_picture(rt, sbeat);
    if (has_save && G.stage < ENDST && G.stage > 0) { it[n] = "Go on"; id[n++] = 0; } it[n] = confirm ? "Again? A: yes" : G.stage > 0 ? "New life" : "Start"; id[n++] = 1; if (G.finished) { it[n] = "Night shift"; id[n++] = 2; } if (G.stage > 2 || G.finished) { it[n] = "Chapters"; id[n++] = 3; } if (G.kept) { it[n] = "Kept"; id[n++] = 4; } it[n] = "Trailer"; id[n++] = 5; it[n] = "Quit"; id[n++] = 6;
    logo(18, 56, 3.55f, cl01(mt / 1.6f)); { int go = menu_move(n) && mt > .2f, y0 = 234 - n * 19, x = 126; for (i = 0; i < n; i++) { float w = tw(0, it[i], 0); rect(x - 8, y0 + i * 19, w + 26, 18, INK, i == menu_i ? .85f : .55f); if (i == menu_i) mini_heart(x + 1, y0 + i * 19 + 9, 5 + sbeat, ROSE, 1, 0); text(0, x + 12, y0 + i * 19, it[i], i == menu_i ? CREAM : DIM, 1, 0); }
      if (go) { int k = id[menu_i]; sfx(990, .16f, .3f, 2, 1);
        if (k == 0) { if (G.stage % 3 == 1 && world_load() && !replay) go_chapter(S.ch, 1); else { replay = 0; go_stage(); } } else if (k == 1) { if (G.stage > 0 && G.stage < ENDST && !confirm) { confirm = 1; return; } G.stage = 0; G.beats = 0; if (!G.finished) { G.kept = 0; memset(G.stars, 0, sizeof G.stars); } world_forget(); has_save = 1; mode = M_HOW; page = 0; mt = 0; fade = 1; }
        else if (k == 2) { replay = 1; go_chapter(C_NIGHT, 0); } else if (k == 3) { mode = M_LIFE; menu_i = 0; mt = 0; fade = 1; } else if (k == 4) { mode = M_KEPT; kept_from = M_TITLE; page = 0; mt = 0; fade = 1; } else if (k == 5) trailer_start(); else running = 0; } }
    if (pressed[B_MENU]) menu_i = n - 1;
}
static void how_frame(float dt)
{
    static const char *H_[3] = { "What is this?", "The goal", "The buttons" }; int i; story_beat(dt, .8f); if (page == 0) body_view(-1, rt, 0); else if (page == 1) { if (mt < .04f) { play_start(C_VERA); song(SG_NONE, 60, 0); } S.ph += dt * 1.5f; if (S.ph > 26) S.ph = 4; S.beat = sbeat; play_view(0); } else title_picture(rt, sbeat); shade_box(0, 240, INK, page == 2 ? .62f : .16f); shade_box(0, 28, INK, .6f); textc(1, 1, H_[page], ROSE, 1, 0);
    if (page == 0) { shade_box(118, 214, INK, .80f); wrap(0, "You are the heart of a boy, Emil. You are with him from the start. Brain and Stomach work here too. He does not even know your name.", 10, 120, 222, 18, CREAM, 1, 1); }
    else if (page == 1) { shade_box(118, 214, INK, .80f); wrap(0, "Beat. That is all. When you beat well, there is light, music and life. When you beat badly, it gets dark, but you always get a new chance.", 10, 121, 222, 18, CREAM, 1, 1); }
    else { static const char *B_[6][2] = { { "A", "one heartbeat" }, { "B", "second beat, or jump" }, { "< >", "move (sometimes)" }, { "X", "keep a golden moment" }, { "Y", "help: what now?" }, { "MENU", "pause, sound, quit" } }; for (i = 0; i < 6; i++) { button(12, 38 + i * 28, B_[i][0], i == 0 ? ROSE : i == 1 ? AMBER : i == 3 ? SKYB : CREAM); text(0, 66, 35 + i * 28, B_[i][1], CREAM, 1, 0); } }
    shade_box(214, 240, INK, .7f); button(12, 220, "A", ROSE); text(0, 34, 218, page < 2 ? "next" : "go", CREAM, 1, 0); { char b[8]; snprintf(b, sizeof b, "%d/3", page + 1); text(2, 210, 220, b, DIM, 1, 0); }
    if (mt > .4f && (pressed[B_A] || pressed[B_START])) { page++; mt = 0; sfx(880, .14f, .3f, 2, 1); if (page > 2) { G.stage = 0; go_stage(); } } else if (pressed[B_B] && page) { page--; mt = 0; } else if (pressed[B_MENU]) enter_title();
}
static void end_chapter(void)
{
    int s = 1, tot = S.hits + S.miss; if (tot && S.hits * 100 >= tot * 80 && S.fails == 0) s |= 2; if (S.ch < NCH && (S.gold & 12) == 12) s |= 4; world_forget(); page = s; if (S.ch < NCH) { G.stars[S.ch] |= s; if (!replay) G.stage = S.ch * 3 + 2; } else if ((int)(S.z * 4) > G.night) { G.night = (int)(S.z * 4); page |= 8; } save_state(); if (!replay && (S.ch == C_SONG || S.ch == C_BENCH || S.ch == C_WOMB)) { go_stage(); return; } mode = M_WIN; mt = 0; fade = .6f; vox_stop(); song(SG_TITLE, 84, .8f); mu_layers = .5f; A.muf = 1; A.water = A.wind = 0;
}
static void play_frame(float dt)
{
    int w_; if (pressed[B_MENU] || pressed[B_START]) { open_pause(); return; }
    if (whyon) { play_view(0); shade_box(0, 240, INK, .82f); textc(1, 3, CP[S.ch].name, ROSE, 1, 0); wrap(0, CP[S.ch].help, 10, 33, 222, 18, CREAM, 1, 1); button(12, 221, "A", ROSE); text(0, 34, 219, "go on", CREAM, 1, 0); if (pressed[B_A] || pressed[B_B] || pressed[B_Y]) { whyon = 0; hold_band(0); resume_play(); } return; }
    if (pressed[B_Y] && !S.won) { whyon = 1; hold_band(1); vox_stop(); barkT = 0; barkQ = -1; return; }
    if (introT) { char b[60]; float a = minf(1, mt * 4); S.t = 0; if (nmk) { song_at(-4); S.ph = -4; } play_view(0); shade_box(0, 240, INK, .30f); shade_box(62, 176, INK, .72f * a); textc(0, 66, CP[S.ch].age, AMBER, a, 0); textc(1, 84, CP[S.ch].name, CREAM, a, 0); textc(0, 114, CP[S.ch].goal, CREAM, a, 0); { static const char *T_[5] = { "A on the marks", "A makes the speed", "Arrows move, A beats", "Arrows swim, A is light", "Arrows send blood" }; snprintf(b, sizeof b, "%s", S.ch == C_WOMB ? "One button: A" : S.ch == C_VERA ? "A: red   B: yellow" : T_[CP[S.ch].gm]); } textc(0, 134, b, AMBER, a, 0); { int x = 120 - (24 + tw(0, "start", 0)) / 2; button(x, 156, "A", ROSE); text(0, x + 24, 154, "start", CREAM, a, 0); } if (mt > .3f && pressed[B_A]) { introT = 0; mt = 0; sfx(990, .12f, .3f, 2, 1); } return; }
    w_ = S.won; step_play(dt); if (S.won && !w_) { world_forget(); }
    play_view(1); if (S.ch == C_GOOSE) slope(S.tilt); if ((CP[S.ch].gm == GM_MARK && S.ch != C_WOMB) || CP[S.ch].gm == GM_ZONE) lift(25); hud(); bark_box(); if (toastT > 0 && barkT <= 0) { float a = minf(1, toastT * 3); int wd = S.ch == C_WED, l = wrap(0, toastS, 0, 0, wd ? 154 : 210, 17, 0, 0, 0), y = 44; rect(0, y - 2, wd ? 167 : W, 6 + l * 17, INK, .74f * a); wrap(0, toastS, wd ? 10 : -1, y - 1, wd ? 154 : 210, 17, AMBER, a, 1); }
    if (S.won) { if (S.ch != C_SONG && S.ch != C_BENCH && S.ch != C_NIGHT) { int i; for (i = 0; i < 26; i++) { float a = i * 2.39f, r = S.winT * (34 + 66 * rnd(i, 3)); disc(120 + cs(a) * r, 100 + sn(a) * r * .8f + S.winT * S.winT * 12, 1.7f, i & 1 ? AMBER : ROSE, maxf(0, 1 - S.winT * .45f)); } } if (S.winT > 2.4f) end_chapter(); }
}
static void win_frame(float dt)
{
    char b[70]; int s = page, i, n = S.lubs, nt = S.ch == C_NIGHT; story_beat(dt, .8f); body_view(-1, rt, S.ch == C_STAIRS); shade_box(0, 240, INK, .30f); shade_box(40, 212, INK, .62f); textc(1, 44, nt ? "End of the night" : CP[S.ch].name, ROSE, 1, 0);
    if (nt) { snprintf(b, sizeof b, "%d meters", (int)(S.z * 4)); textc(1, 84, b, CREAM, 1, 0); snprintf(b, sizeof b, s & 8 ? "Your best night!" : "Best: %d", G.night); textc(0, 116, b, AMBER, 1, 0); snprintf(b, sizeof b, "%d bubbles of air", S.items); textc(0, 140, b, CREAM, 1, 0); }
    else { snprintf(b, sizeof b, "%d beats", (int)(n * cl01(mt * 1.2f))); textc(0, 72, b, CREAM, 1, 0); { static const char *T_[3] = { "Done", "Steady and strong", "Both moments kept" }; for (i = 0; i < 3; i++) { float a = sst(.3f + i * .35f, .6f + i * .35f, mt); static int lp; int q = (int)(mt / .35f); if (a > 0) mini_heart(42, 107 + i * 26, 8 * (1.6f - .6f * a), s >> i & 1 ? ROSE : DIM, 1, !(s >> i & 1)); text(0, 62, 97 + i * 26, T_[i], s >> i & 1 ? CREAM : DIM, a, 0); if (mt < .05f) lp = 0; if (q != lp && q >= 1 && q <= 3) { lp = q; if (s >> (q - 1) & 1) ding(q * 2, .14f); } } } snprintf(b, sizeof b, "All your beats: %u", G.beats); textc(0, 184, b, AMBER, sst(1.6f, 2, mt), 0); }
    shade_box(214, 240, INK, .75f); button(12, 220, "A", ROSE); text(0, 34, 218, nt ? "again" : replay ? "back" : "go on", CREAM, 1, 0); button(130, 220, nt ? "B" : "X", CREAM); text(0, 152, 218, nt ? "title" : "again", CREAM, 1, 0); if (mt < .8f) return;
    if (nt) { if (pressed[B_A]) go_chapter(C_NIGHT, 0); else if (pressed[B_B] || pressed[B_MENU]) enter_title(); return; } if (pressed[B_X]) { int r = replay, c = S.ch; if (!r) G.stage = c * 3 + 1; go_chapter(c, 0); replay = r; return; }
    if (pressed[B_A] || pressed[B_START]) { sfx(990, .15f, .3f, 2, 1); if (replay) { int c = S.ch; replay = 0; mode = M_LIFE; menu_i = c; mt = 0; fade = 1; } else go_stage(); }
}
static void life_frame(float dt)
{
    int n = G.finished ? NCH : (G.stage + 1) / 3, i, top; if (n > NCH) n = NCH; if (n < 1) n = 1; story_beat(dt, .8f); title_picture(rt, sbeat); shade_box(0, 240, INK, .70f); textc(1, 0, "Chapters", ROSE, 1, 0); { int go = menu_move(n); top = menu_i > 7 ? menu_i - 7 : 0; for (i = top; i < n && i < top + 8; i++) { int y = 30 + (i - top) * 23, k; if (i == menu_i) shade_box(y, y + 22, ROSE, .28f); text(2, 8, y + 3, CP[i].age, AMBER, 1, 0); text(0, 58, y + 1, CP[i].name, i == menu_i ? CREAM : DIM, 1, 0); for (k = 0; k < 3; k++) mini_heart(192 + k * 16, y + 11, 6, G.stars[i] >> k & 1 ? ROSE : DIM, 1, !(G.stars[i] >> k & 1)); }
      button(12, 221, "A", ROSE); text(0, 34, 219, "play", CREAM, 1, 0); button(120, 221, "B", CREAM); text(0, 142, 219, "back", CREAM, 1, 0); if (go && mt > .3f) { replay = 1; go_chapter(menu_i, 0); return; } } if (pressed[B_B] || pressed[B_MENU]) enter_title();
}
static void kept_frame(float dt)
{
    int n = 0, i, shown = 0, np, per = 4; char b[50]; for (i = 0; i < NCH * 2; i++) n += G.kept >> i & 1; np = (n + per - 1) / per; if (np < 1) np = 1; story_beat(dt, .8f); title_picture(rt, sbeat); shade_box(0, 240, INK, .72f); snprintf(b, sizeof b, "Kept: %d of 24", n); textc(1, 0, b, ROSE, 1, 0); if (pressed[B_RIGHT] || pressed[B_A]) { page = (page + 1) % np; sfx(760, .1f, .1f, 2, 1); } if (pressed[B_LEFT]) { page = (page + np - 1) % np; sfx(700, .1f, .1f, 2, 1); } if (page >= np) page = 0;
    for (i = 0; i < NCH * 2; i++) if (G.kept >> i & 1) { if (shown / per == page) { int y = 30 + (shown % per) * 47; disc(12, y + 10, 3.5f, AMBER, 1); glow(12, y + 10, 16, AMBER, .5f); text(0, 24, y, KEPT[i].n, AMBER, 1, 0); wrap(2, KEPT[i].t, 24, y + 18, 208, 13, CREAM, 1, 1); } shown++; } if (!n) textc(0, 100, "Nothing yet. Press X", CREAM, 1, 0), textc(0, 118, "when you see gold light.", CREAM, 1, 0);
    button(12, 221, "B", CREAM); text(0, 34, 219, "back", CREAM, 1, 0); if (np > 1) { snprintf(b, sizeof b, "< %d/%d >", page + 1, np); text(0, 230 - tw(0, b, 0), 219, b, CREAM, 1, 0); } if (pressed[B_B] || pressed[B_MENU] || pressed[B_START]) { if (kept_from == M_PAUSE) { mode = M_PAUSE; menu_i = 0; } else enter_title(); }
}
static void pause_frame(void)
{
    static const char *V3[4] = { "off", "low", "mid", "loud" }; char a[8][30]; const char *it[8]; int n = 0, id[8], i, go; if (pmode == M_PLAY) play_view(0); else scene_draw(ST_[si].sc, -1, rt); shade_box(0, 240, INK, .74f); textc(1, 6, "Pause", ROSE, 1, 0);
#define IT(k, ...) do { snprintf(a[n], 30, __VA_ARGS__); it[n] = a[n]; id[n++] = k; } while (0)
    IT(0, "Go on"); IT(1, "< Sound: %s >", V3[G.vol]); IT(2, "< Voices: %s >", V3[G.voice]); IT(3, "< Guide: %s >", G.guide ? "on" : "off"); if (pmode == M_PLAY) IT(4, "Chapter again"); if (G.kept) IT(5, "Kept moments"); IT(6, "Title screen"); IT(7, "Quit game");
    go = menu_move(n); for (i = 0; i < n; i++) { int y = 40 + i * 23; if (i == menu_i) shade_box(y, y + 22, ROSE, .28f); textc(0, y + 1, it[i], i == menu_i ? CREAM : DIM, 1, 0); } textc(2, 224, "The game saves by itself", DIM, 1, 0);
    { int d = pressed[B_RIGHT] || (go && id[menu_i] >= 1 && id[menu_i] <= 3) ? 1 : pressed[B_LEFT] ? 3 : 0; if (d) { if (id[menu_i] == 1) { G.vol = (G.vol + d) & 3; A.master = (float[4]){ 0, .4f, .8f, 1.3f }[G.vol]; sfx(880, .15f, .2f, 2, 1); } else if (id[menu_i] == 2) { G.voice = (G.voice + d) & 3; A.voice = G.voice; if (G.voice) vox(V_a2); else vox_stop(); } else if (id[menu_i] == 3) G.guide ^= 1; } }
    if (pressed[B_MENU] || pressed[B_B] || (go && id[menu_i] == 0) || (pressed[B_START] && id[menu_i] != 0)) { vox_stop(); close_pause(); save_state(); return; }
    if (pressed[B_A]) { int k = id[menu_i]; if (k == 4) { hold_band(0); go_chapter(S.ch, 0); } else if (k == 5) { mode = M_KEPT; kept_from = M_PAUSE; page = 0; mt = 0; } else if (k == 6) { hold_band(0); enter_title(); } else if (k == 7) running = 0; }
}
static void credits_frame(float dt)
{
    static const char *T_[] = { "LUB DUB", "", "A heart beats", "two billion times", "in one life.", "", "You gave @ beats.", "", "Kept moments: #", "", "", "Voices", "made with ElevenLabs", "", "Letters", "Rubik, Bowlby One", "(SIL Open Font License)", "", "Everything else", "made in one night", "for Oleksiy", "30 December 2026", "", "", "New on the title screen:", "Night shift", "", "Press your finger", "on your neck.", "", "Lub. Dub.", 0 }; int i, k, n = 0; char b[60]; float y0 = 236 - mt * 17;
    story_beat(dt, .72f); set_go(ST_RIVER); { Pose p; float f = rt * .6f, sw = 5 * sn(f * 1.57f), hx, hy, vx, vy; if (mt < .05f) { mat(LANT, 0xffe8b0, 0); light_set(.35f, -.75f, .55f, .60f, .70f, 0xffe8d8, 0x685098, 0x6860a0, 1.1f); } set_back(40, rt); shadow(120 + sw, GY + 1, 30, 4, 140); p = p_dance(f, 1); person(&EMIL19, &p, 106 + sw, GY, 1); hx = HTX; hy = HTY; p = p_dance(f + 1, 0); person(&VERA19, &p, 131 + sw, GY, -1); vx = HTX; vy = HTY; set_front(40); warm_light(vx, vy, 17, 120, .8f, -1, 0); warm_light(hx, hy, 30, 150, 1.1f + .3f * sbeat, sbeat > 0 ? 1 - sbeat : -1, 1.6f); lit_resolve(); glow(hx, hy, 26, C(0xff5020), .5f); for (k = 0; k < NCH * 2; k++) if (G.kept >> k & 1) { float q = k * .285f + rt * .25f, r = 70 + 20 * sn(k * 1.3f); glow(118 + cs(q) * r * 1.3f, 120 + sn(q) * r, 14, C(0xffa030), .6f); } light_apply(0); heart_sprite(hx, hy, .9f, sbeat, C(0xff9060)); for (k = 0; k < NCH * 2; k++) if (G.kept >> k & 1) { float q = k * .285f + rt * .25f, r = 70 + 20 * sn(k * 1.3f); disc(118 + cs(q) * r * 1.3f, 120 + sn(q) * r, 1.7f, AMBER, 1); } }
    for (i = 0; i < 240; i++) span(i, 0, W, INK, .44f); for (i = 0; T_[i]; i++) n++; for (i = 0; i < n; i++) { float y = y0 + i * 22; const char *s = T_[i]; if (y < -30 || y > 244) continue; if (strchr(s, '@')) { snprintf(b, sizeof b, "You gave %u beats.", G.beats); s = b; } else if (strchr(s, '#')) { int q = 0; for (k = 0; k < NCH * 2; k++) q += G.kept >> k & 1; snprintf(b, sizeof b, "Kept moments: %d of 24", q); s = b; } textc(i == 0 ? 1 : 0, (int)y, s, i == 0 || i == 25 || i == 30 ? ROSE : i == 6 ? AMBER : CREAM, 1, 0); }
    if (mt > 3) { button(212, 222, "A", ROSE); } if ((mt > 3 && (pressed[B_A] || pressed[B_START] || pressed[B_MENU])) || y0 + n * 22 < -10) { curset = -1; enter_title(); }
}
static void frame(float dt)
{
    rt += dt; if (rt > 6000) rt -= 6000; mt += dt; if (toastT > 0) toastT -= dt; A.voice = G.voice; A.master = (float[4]){ 0, .4f, .8f, 1.3f }[G.vol];
    switch (mode) { case M_TRAILER: trailer_frame(dt); break; case M_TITLE: title_frame(dt); break; case M_HOW: how_frame(dt); break; case M_PLAY: play_frame(dt); break; case M_WIN: win_frame(dt); break; case M_KEPT: kept_frame(dt); break; case M_LIFE: life_frame(dt); break; case M_PAUSE: pause_frame(); break; case M_CREDITS: credits_frame(dt); break;
    case M_STORY: if (pressed[B_MENU]) { open_pause(); break; } story_frame(dt); if (story_done) advance(); break; }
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
static int in_game(void) { return mode == M_STORY || mode == M_PLAY || mode == M_WIN || mode == M_PAUSE || (mode == M_KEPT && kept_from == M_PAUSE); }
static int in_chapter(void) { return ((mode == M_PLAY || (mode == M_PAUSE && pmode == M_PLAY) || (mode == M_KEPT && kept_from == M_PAUSE && pmode == M_PLAY)) && !S.won && !introT); }
static void quit_for_lid(void)
{
    if (mode == M_PLAY && S.won) { end_chapter(); } save_state(); if (in_chapter()) world_save(); else world_forget(); { char p[480]; FILE *f; snprintf(p, sizeof p, "%s/resume", sdir); if (in_game() && (f = fopen(p, "w"))) fclose(f); } SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
    execlp("instant_play", "instant_play", "save", g_argv[0], (char *)NULL); execlp("powerdown", "powerdown", "now", (char *)NULL);
#endif
    exit(0);
}
static void resume_game(void) { if (world_load()) { go_chapter(S.ch, 1); toast("Go on!", 1); return; } if (G.stage >= ENDST) enter_title(); else { replay = 0; go_stage(); } }
static void init_all(void) { sin_init(); noise_init(); vig_init(); lit_init(); audio_init(); tunnel_init(); grade(); G.vol = 2; G.voice = 3; G.guide = 1; S.ch = -1; }
#ifdef TEST
#include "test.h"
#endif
int main(int argc, char **argv)
{
    uint32_t last; int resumed = 0, nosound = 0; g_argv = argv; (void)argc;
#ifdef FUNKEY
    { char c[64]; snprintf(c, sizeof c, "pid record %d", (int)getpid()); if (system(c)) { } } snprintf(sdir, sizeof sdir, "/mnt/FunKey/.%s", APP);
    if (getenv("LD_DIR")) snprintf(sdir, sizeof sdir, "%s", getenv("LD_DIR"));
#else
    scale = getenv("SDL_VIDEODRIVER") ? 1 : 3; snprintf(sdir, sizeof sdir, "%s", getenv("LD_DIR") ? getenv("LD_DIR") : ".lubdub");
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
    screen = SDL_SetVideoMode(240 * scale, 240 * scale, 16, SDL_SWSURFACE); SDL_WM_SetCaption("Lub Dub", NULL);
#endif
    if (!screen) return 1;
    SDL_ShowCursor(SDL_DISABLE); if (!resumed) { if (!G.seen_trailer) trailer_start(); else enter_title(); }
    { SDL_AudioSpec w; memset(&w, 0, sizeof w); w.freq = SR; w.format = AUDIO_S16SYS; w.channels = 1; w.samples = 512; w.callback = audio_cb; if (SDL_OpenAudio(&w, NULL) == 0) SDL_PauseAudio(0); else nosound = 1; }
    last = SDL_GetTicks();
    { int maxf_ = getenv("LD_FRAMES") ? atoi(getenv("LD_FRAMES")) : 0, n = 0;
    while (running) {
        uint32_t now = SDL_GetTicks(); float dt = (now - last) * .001f; SDL_Event e; last = now; if (dt > .066f) dt = .066f; if (dt < .001f) dt = .001f; memset(pressed, 0, sizeof pressed);
        while (SDL_PollEvent(&e)) { if (e.type == SDL_QUIT) running = 0; else if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) { int b = key_to_btn(e.key.keysym.sym); if (b >= 0) { if (e.type == SDL_KEYDOWN && !btn[b]) pressed[b] = 1; btn[b] = e.type == SDL_KEYDOWN; } } }
        if (lid) quit_for_lid();
        if (nosound) { static int16_t nb[1600]; audio_cb(0, (Uint8 *)nb, (int)(dt * SR) * 2); }      /* the clock of the band lives in the sound: without sound it is turned by hand */
        frame(dt); present(); if (maxf_ && ++n >= maxf_) running = 0;
        { uint32_t sp_ = SDL_GetTicks() - now; if (sp_ < 28) SDL_Delay(28 - sp_); } } }
    save_state(); if (in_chapter()) world_save(); SDL_CloseAudio(); SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
#endif
    return 0;
}
