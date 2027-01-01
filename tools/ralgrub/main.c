/* RALGRUB - a burglar, backwards.  A game for the FunKey S (SDL 1.2, 240x240). */
#include <SDL/SDL.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
static float rt;
#include "gfx.h"
#include "audio.h"
#define APP "ralgrub"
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
#include "geo.h"
#include "houses.h"
#include "world.h"
#include "people.h"
#include "items.h"
#include "sim.h"
#include "roof.h"
#include "game.h"
static char sdir[400], spath[460];
static void save_state(void)
{
    char t[480]; FILE *f; int i; mkdir(sdir, 0755); snprintf(t, sizeof t, "%s.new", spath); f = fopen(t, "w"); if (!f) return; fprintf(f, "1 %d %d %d %d %d %d %d %d %d %d %d", G.lev, G.oi, G.stage, G.vol, G.voice, G.guide, G.seen, G.finished, G.best, G.dreams, G.woke); for (i = 0; i < 8; i++) fprintf(f, " %d %d %d", G.found[i], G.star[i], G.water[i]); fprintf(f, "\n"); fflush(f); fsync(fileno(f)); fclose(f); rename(t, spath);
}
static void defaults(void) { memset(&G, 0, sizeof G); G.vol = 2; G.voice = 3; G.guide = 1; }
static int load_state(void)
{
    FILE *f = fopen(spath, "r"); int v = 0, ok, i; if (!f) return 0; ok = fscanf(f, "%d %d %d %d %d %d %d %d %d %d %d %d", &v, &G.lev, &G.oi, &G.stage, &G.vol, &G.voice, &G.guide, &G.seen, &G.finished, &G.best, &G.dreams, &G.woke) == 12 && v == 1; for (i = 0; i < 8; i++) ok = ok && fscanf(f, "%d %d %d", &G.found[i], &G.star[i], &G.water[i]) == 3; fclose(f);
    if (!ok || G.lev < 0 || G.lev > 7 || G.oi < 0 || G.oi > 11) { defaults(); return 0; } G.vol &= 3; G.voice &= 3; G.guide &= 1; G.stage &= 1; for (i = 0; i < 8; i++) { G.found[i] &= 15; G.star[i] &= 15; G.water[i] &= 63; } return 1;
}
static uint16_t out[W * H];
static void film565(void)                                           /* a little grain and the small colours of the screen */
{
    static const uint8_t B[4][4] = { { 0, 4, 1, 5 }, { 6, 2, 7, 3 }, { 1, 5, 0, 4 }, { 7, 3, 6, 2 } }; int x, y; static u32 g_; g_ = g_ * 1664525u + 1013904223u;
    for (y = 0; y < H; y++) { const u32 *p = fb + y * W; uint16_t *q = out + y * W; const uint8_t *b = B[y & 3], *n = ntex + ((y * 5 + (g_ >> 24)) & 255) * 256; int o = (g_ >> 16) & 255;
        for (x = 0; x < W; x++) { u32 c = p[x]; int d = b[x & 3] + ((n[(x * 7 + o) & 255] - 128) >> 6), r = ((c >> 16) & 255) + d, g = ((c >> 8) & 255) + (d >> 1), l = (c & 255) + d; r = r > 255 ? 255 : r < 0 ? 0 : r; g = g > 255 ? 255 : g < 0 ? 0 : g; l = l > 255 ? 255 : l < 0 ? 0 : l; q[x] = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (l >> 3)); } }
}
#include "trailer.h"
/* ---- the other screens ---- */
static int started(void) { return G.lev > 0 || G.stage > 0; }
static void enter_title(void) { replay = post = 0; mode = M_TITLE; mt = 0; menu_i = 0; confirm = 0; fade = 1; vox_stop(); why = 0; sc = SC_NONE; gd_btn = -1; rx_ = 400; roof_end = 9999; bag = .95f; FW.T = 8; FW.ph = 2; key_back = G.finished || G.lev > 2 || (G.lev == 2 && G.oi > 3); song(SG_TITLE, 100, .7f); }
static int menu_move(int n) { if (pressed[B_UP]) { menu_i = (menu_i + n - 1) % n; snd_tap(.6f); confirm = 0; } if (pressed[B_DOWN]) { menu_i = (menu_i + 1) % n; snd_tap(.6f); confirm = 0; } if (menu_i >= n) menu_i = n - 1; return pressed[B_A] || pressed[B_START]; }
static void menu_draw(const char **it, int n, int y, int lh, int x0, int w) { int i; for (i = 0; i < n; i++) { int on = i == menu_i, xx = x0 + w / 2 - tw(0, it[i], 0) / 2; const char *p; rbox(x0, y + i * lh, w, lh - 3, on ? AMBER : INK, on ? 1 : .66f); if (on) for (p = it[i]; *p; p++) xx += glyph(0, xx, y + i * lh + (lh - 22) / 2, *p, INK, 1); else text(0, xx, y + i * lh + (lh - 22) / 2, it[i], CREAM, 1, 0); } }
static void roofs_behind(float dt) { FW.ph += dt; if (FW.ph >= FW.T) { FW.ph -= FW.T; } if (FW.ph > FLASH0 - .55f && FW.ph - dt <= FLASH0 - .55f) FW.n++; if (mode == M_TITLE && FW.ph > BANG0 && FW.ph - dt <= BANG0) snd_boom(.45f); rk = flash_at(FW.ph); { u32 q = RCOL[FW.n % 6]; rkc[0] = (q >> 16 & 255) / 255.f; rkc[1] = (q >> 8 & 255) / 255.f; rkc[2] = (q & 255) / 255.f; } roof_draw(rx_ - 120, -1); roof_people(rx_ - 120, rx_ + 74, 0, 0, -1); roof_front(rx_ - 120); light_apply(0); }
static void title_frame(float dt)
{
    const char *it[8]; int id[8], n = 0, go; roofs_behind(dt); shade_box(0, 72, INK, .42f); logo(4, 1, 1); textc(0, 48, "A burglar, backwards", CREAM, 1, 0); if (has_save && started()) { it[n] = "Go on"; id[n++] = 0; } it[n] = confirm ? "Sure? A: yes" : started() ? "New game" : G.finished ? "Play again" : "Start"; id[n++] = 1; if (G.finished) { it[n] = "Houses"; id[n++] = 2; it[n] = "Night post"; id[n++] = 3; } it[n] = "Trailer"; id[n++] = 4; it[n] = "Quit"; id[n++] = 5; go = menu_move(n) && mt > .2f; menu_draw(it, n, 236 - n * 22, 22, 8, 112);
    if (go) { int k = id[menu_i], i; chime_ok(); if (k == 0) { if (G.stage) { dreams = wokeups = 0; go_house(G.lev, G.oi); } else go_roof(G.lev); } else if (k == 1) { if (started() && !confirm) { confirm = 1; return; } G.lev = G.oi = G.stage = 0; G.dreams = G.woke = 0; if (!G.finished) for (i = 0; i < 8; i++) G.found[i] = G.star[i] = G.water[i] = 0; key_back = 0; has_save = 1; mode = M_HOW; page = 0; mt = 0; fade = 1; go_house(0, 0); mode = M_HOW; sc = SC_NONE; } else if (k == 2) { mode = M_HOUSES; menu_i = 0; mt = 0; } else if (k == 3) { post = replay = 1; post_n = post_d = 0; PL.x = -9; go_house(hsh((int)(rt * 100), 5) % 7, 0); } else if (k == 4) trailer_start(); else running = 0; }
    if (pressed[B_MENU]) menu_i = n - 1;
}
static void how_frame(float dt)
{
    static const char *H_[4] = { "What is this?", "The goal", "Be quiet, stay dark", "The buttons" }; int i; if (mt <= dt * 1.5f) { FW.ph = page == 2 ? BANG0 - 2.2f : 1; oi = 99; sim_reset(1.2f, 1.2f); } sim_calm = 0; people_step(dt); if (page == 0) { PL.ang = sn(mt) * .6f; cam_to(1.8f, 3.4f, 1); } else if (page == 1) { PL.x = 3.3f; PL.y = 7.4f; PL.ang = NORTH; PL.cx = 2.7f; PL.cy = 7.3f; PL.putT = 1; cam_to(3.4f, 5.9f, 1); } else if (page == 2) { int w = mask_at(FW.ph) && PL.x < 7.6f; if (mt < .1f) { PL.x = 5.6f; PL.y = 2; PL.cx = 5.3f; PL.cy = 1.9f; } player_step(dt, w, 0, 0); if (FW.ph < 1 && mt > 3) { FW.ph = BANG0 - 2.2f; PL.x = 5.6f; } cam_to(6.9f, 1.2f, 1); } else cam_to(1.8f, 3.4f, 1); world_draw(0); PL.putT = 0; shade_box(0, 24, INK, .8f); text(0, 8, 1, H_[page], AMBER, 1, 0);
    if (page == 0) { panel(112); wrap(0, "You are Greta, 76. Long ago you stole things from your neighbours. Tonight you climb in again, to put it all back.", 9, 118, 224, 18, CREAM, 1, 1); }
    else if (page == 1) { panel(112); wrap(0, "Follow the yellow steps, put one thing back, leave by the window. If somebody sees you, you go back a few steps. You can not lose.", 9, 116, 224, 17, CREAM, 1, 1); }
    else if (page == 2) { panel(130); wrap(0, "Old light wood is loud. Cross it while a rocket bangs. And stay out of the orange light: that is where people look.", 9, 134, 224, 17, CREAM, 1, 1); }
    else { static const char *B_[6][2] = { { "+", "arrows: walk softly" }, { "B", "hold: fast, but loud" }, { "A", "put back, look, water" }, { "X", "meow! People look" }, { "Y", "help! What now?" }, { "MENU", "pause, sound, quit" } }; shade_box(24, 240, INK, .84f); for (i = 0; i < 6; i++) { button(10, 36 + i * 29, B_[i][0], i == 2 ? ROSE : i == 4 ? AMBER : CREAM); text(0, 60, 33 + i * 29, B_[i][1], CREAM, 1, 0); } }
    button(9, 222, "A", ROSE); text(0, 31, 218, page < 3 ? "next" : "start", CREAM, 1, 0); { char b[8]; snprintf(b, sizeof b, "%d/4", page + 1); text(2, 212, 221, b, DIM, 1, 0); } gd_btn = B_A;
    if (mt > .4f && (pressed[B_A] || pressed[B_START])) { page++; mt = 0; chime_ok(); if (page > 3) go_roof(0); } else if (pressed[B_B] && page) { page--; mt = 0; } else if (pressed[B_MENU]) enter_title();
}
static void open_pause(void) { pmode = mode; mode = M_PAUSE; menu_i = 0; mt = 0; confirm = 0; vox_stop(); save_state(); }
static float hold_bpm;
static void pause_frame(void)
{
    static const char *V3[4] = { "off", "low", "mid", "loud" }; static u32 keep[W * H]; char a[9][34]; const char *it[9]; int n = 0, id[9], go, k, d; if (mt < .05f) { hold_bpm = A.bpm ? A.bpm : hold_bpm; A.bpm = 0; memcpy(keep, fb, sizeof keep); } else memcpy(fb, keep, sizeof keep); shade_box(0, 240, INK, .88f); textc(1, 3, "Pause", AMBER, 1, 0);
#define IT(k_, ...) do { snprintf(a[n], 34, __VA_ARGS__); it[n] = a[n]; id[n++] = k_; } while (0)
    IT(0, "Go on"); IT(1, "< Sound: %s >", V3[G.vol]); IT(2, "< Voices: %s >", V3[G.voice]); IT(3, "< Guide: %s >", G.guide ? "on" : "off"); if (pmode == M_PLAY && !post) IT(5, "This house again"); IT(6, "Title screen"); IT(7, "Quit game");
    go = menu_move(n); menu_draw(it, n, 34, 25, 30, 180); textc(2, 222, "The game saves by itself", DIM, 1, 0); d = pressed[B_RIGHT] || (go && id[menu_i] >= 1 && id[menu_i] <= 3) ? 1 : pressed[B_LEFT] ? 3 : 0; if (d) { if (id[menu_i] == 1) { G.vol = (G.vol + d) & 3; snd_tap(1); } else if (id[menu_i] == 2) { G.voice = (G.voice + d) & 3; A.voice = G.voice; if (G.voice) vox(V_a3); else vox_stop(); } else if (id[menu_i] == 3) { G.guide ^= 1; snd_tap(1); } }
    if (pressed[B_MENU] || pressed[B_B] || (go && id[menu_i] == 0) || (pressed[B_START] && !(id[menu_i] > 3))) { vox_stop(); mode = pmode; A.bpm = hold_bpm; memset(pressed, 0, sizeof pressed); save_state(); return; } if (!go) return; k = id[menu_i]; if (k < 5) return; A.bpm = hold_bpm;
    if (k == 5) { dreams = wokeups = 0; if (!replay) { G.oi = 0; } go_house(lev < 0 ? G.lev : lev, 0); } else if (k == 6) enter_title(); else running = 0;
}
static void houses_frame(float dt)
{
    int i; roofs_behind(dt); shade_box(0, 240, INK, .70f); text(1, 9, 2, "Houses", AMBER, 1, 0); if (menu_move(7) && mt > .25f) { replay = 1; dreams = wokeups = 0; go_house(menu_i, 0); return; }
    for (i = 0; i < 7; i++) { int y = 28 + i * 27, on = i == menu_i, k; rbox(6, y, 228, 25, on ? AMBER : C(0x1c1a3c), on ? 1 : .8f); item_draw(i, 9, y + 4, 1, 1); if (on) { const char *p; int x = 32; for (p = INFO[i].who; *p; p++) x += glyph(0, x, y + 1, *p, INK, 1); } else text(0, 32, y + 1, INFO[i].who, CREAM, 1, 0); for (k = 0; k < 4; k++) { disc(170 + k * 17, y + 12.5f, 6, INK, 1); disc(170 + k * 17, y + 12.5f, 4.5f, G.star[i] >> k & 1 ? C(0xfff0b0) : C(0x4a466c), 1); } }
    button(9, 222, "B", CREAM); text(0, 31, 218, "back", CREAM, 1, 0); text(2, 88, 222, "woke/seen/notes/plants", DIM, 1, 0); gd_btn = B_A; if (pressed[B_B] || pressed[B_MENU]) enter_title();
}
static void over_frame(float dt) { char b[60]; roofs_behind(dt); shade_box(0, 240, INK, .6f); textc(1, 50, "Good morning!", AMBER, 1, 0); snprintf(b, 60, "%d things brought", post_n); textc(0, 86, b, CREAM, 1, 0); snprintf(b, 60, "Your best night: %d", G.best); textc(0, 108, b, TEAL, 1, 0); button(50, 156, "A", ROSE); text(0, 72, 153, "again", CREAM, 1, 0); button(130, 156, "B", CREAM); text(0, 152, 153, "title", CREAM, 1, 0); gd_btn = B_B; if (mt > .6f && pressed[B_A]) { post_n = post_d = 0; go_house(hsh((int)(rt * 100), 5) % 7, 0); } else if (mt > .6f && (pressed[B_B] || pressed[B_MENU])) enter_title(); }
/* ---- the morning ---- */
static void go_end(void) { house_load(8); sim_calm = 1; mode = M_END; mt = 0; page = 0; sct = 0; fade = 1; FW.ph = 0; rk = 0; bag = 0; key_back = 1; G.finished = 1; G.lev = 0; G.stage = 0; G.oi = 0; save_state(); song(SG_END, 92, .85f); cam_to(4.5f, 3.0f, 1); }
static void end_frame(float dt)
{
    static const struct { int look; float x, y, t, a; } P_[11] = { { LK_BAKER, 3.3f, 4.5f, 1.5f, -1.4f }, { LK_BAKERF, 2.6f, 4.1f, 2.6f, -1.0f }, { LK_TEACH, 5.7f, 4.5f, 3.8f, -1.7f }, { LK_KID, 5.1f, 4.3f, 4.8f, -1.6f }, { LK_PIAN, 6.4f, 4.2f, 6, -2.1f }, { LK_LADY, 2.0f, 3.5f, 7.2f, -.6f }, { LK_TV, 7.0f, 3.5f, 8.4f, -2.5f }, { LK_INSP, 4.35f, 4.75f, 9.8f, -1.57f }, { LK_G1, 1.6f, 2.7f, 11, -.4f }, { LK_G2, 7.3f, 2.6f, 12, -2.7f }, { LK_DOG, 2.7f, 2.3f, 7.8f, .2f } }; static const int VV[3] = { V_m1, V_m2, V_m3 };
    int i, j, n = 0, o[14]; float X[13], Y_[13], A_[13], M[13], sx, sy; rt += 0; sct += dt; if (mt > 1.2f && page == 0) { page = 1; sct = 0; vox(VV[0]); } cam_to(4.5f, 3.1f - .25f * sst(0, 12, mt), .1f); house_draw();
    for (i = 0; i < 11; i++) { float k = (mt - P_[i].t) / 3.6f, e; if (k < 0) continue; k = minf(k, 1); e = k; { float mx = 4.5f, my = 1.3f; if (e < .4f) { float q = e / .4f; X[i] = mx; Y_[i] = mixf(-.3f, my, q); A_[i] = NORTH; } else { float q = (e - .4f) / .6f; float sd = P_[i].x < 4.5f ? 2.3f : 6.7f; if (q < .5f) { X[i] = mixf(mx, sd, q * 2); Y_[i] = mixf(my, 2.6f, q * 2); A_[i] = atan2_(2.6f - my, sd - mx); } else { X[i] = mixf(sd, P_[i].x, q * 2 - 1); Y_[i] = mixf(2.6f, P_[i].y, q * 2 - 1); A_[i] = k >= 1 ? P_[i].a : atan2_(P_[i].y - 2.6f, P_[i].x - sd); } } M[i] = k < 1; } o[n++] = i; } X[11] = 3.1f; Y_[11] = 3.35f; A_[11] = EAST; M[11] = 0; o[n++] = 11; X[12] = 5.9f; Y_[12] = 3.35f; A_[12] = WEST; M[12] = 0; o[n++] = 12;
    for (i = 1; i < n; i++) for (j = i; j > 0 && Y_[o[j]] > Y_[o[j - 1]]; j--) { int t = o[j]; o[j] = o[j - 1]; o[j - 1] = t; }
    for (i = 0; i < n; i++) { int k = o[i]; float z = k >= 11 ? .16f : 0; light_here(X[k], maxf(.3f, Y_[k])); proj(X[k], Y_[k], z, &sx, &sy); if (k < 11) shadow_(sx, sy, 8, .4f); fbegin(sx, sy, A_[k]); if (k == 11) fig_greta(0, 0, 0); else if (k == 12) fig_man(LK_HANNA, 0, 0, 0); else if (P_[k].look == LK_DOG) fig_dog(mt * 1.2f, M[k], 1); else fig_man(P_[k].look, mt * 1.1f + k, M[k], 0); fend((Y_[k] + 3 - (k >= 11 ? .25f : 0)) * 16, 1, 0); }
    light_here(4.3f, 3.4f); proj(4.62f, 3.55f, .76f, &sx, &sy); fbegin(sx, sy, -1.2f); fig_cat(0, 0, 1); fend((3.55f - .76f + 2.9f) * 16, 1, 0); proj(4.5f, 3.4f, 1.6f, &sx, &sy); glow(sx, sy, 60, C(0xffb060), .25f); light_apply(0);
    { float hold = page == 1 ? 5.5f : 2.2f; gd_btn = page && sct > hold ? B_A : -1; if (page) { say_bar(WHO_[VO[VV[page - 1]].who], VO[VV[page - 1]].t, cl01(sct * 3)); if (sct > hold) button(215, 222, "A", ROSE); if (sct > hold && pressed[B_A]) { if (page == 3) { mode = M_CREDITS; mt = 0; vox_stop(); } else { page++; sct = 0; vox(VV[page - 1]); } } } }
}
static void credits_frame(float dt)
{
    static const char *T_[] = { "RALGRUB", "", "Eight things came home.", "One street slept badly,", "and nobody saw a thing.", "", "", "Voices", "made with ElevenLabs", "", "Letters", "Rubik, Bowlby One", "(SIL Open Font License)", "", "Everything else", "one long night,", "for Oleksiy", "1 January 2027", "", "", "New on the title screen:", "Houses", "Night post", "", "", "Happy new year.", 0 }; int i, n = 0; float y0 = 200 - mt * 17, sx, sy; (void)dt; house_draw(); light_here(3.1f, 3.35f); proj(3.1f, 3.35f, .16f, &sx, &sy); fbegin(sx, sy, EAST); fig_greta(0, 0, 0); fend((3.1f + 3) * 16, 1, 0); light_here(5.9f, 3.35f); proj(5.9f, 3.35f, .16f, &sx, &sy); fbegin(sx, sy, WEST); fig_man(LK_HANNA, 0, 0, 0); fend((3.1f + 3) * 16, 1, 0); light_apply(0); shade_box(0, 240, INK, .55f * cl01(mt)); for (i = 0; T_[i]; i++) n++;
    for (i = 0; i < n; i++) { float y = y0 + i * 22; if (y < -30 || y > 244) continue; textc(i == 0 ? 1 : 0, (int)y, T_[i], i == 0 || i == n - 1 ? AMBER : i == 21 || i == 22 ? TEAL : CREAM, 1, i == 0 ? 2 : 0); } gd_btn = B_A;
    if (mt > 3) button(215, 222, "A", ROSE); if ((mt > 3 && (pressed[B_A] || pressed[B_START] || pressed[B_MENU])) || y0 + n * 22 < -10) enter_title();
}
static void frame(float dt)
{
    rt += dt; if (rt > 6000) rt -= 6000; mt += dt; A.voice = G.voice; A.master = (float[4]){ 0, .4f, .8f, 1.3f }[G.vol]; A.wind = mode == M_ROOF || mode == M_TITLE || (mode == M_PLAY && lev == 7) ? .05f : 0;
    switch (mode) { case M_TRAILER: trailer_frame(dt); break; case M_TITLE: title_frame(dt); break; case M_HOW: how_frame(dt); break; case M_PAUSE: pause_frame(); break; case M_HOUSES: houses_frame(dt); break; case M_OVER: over_frame(dt); break; case M_RESULT: result_frame(dt); break; case M_CREDITS: credits_frame(dt); break; case M_END: if (pressed[B_MENU] || pressed[B_START]) { open_pause(); break; } end_frame(dt); break;
    case M_ROOF: if (pressed[B_MENU] || pressed[B_START]) { open_pause(); break; } roof_step(dt); break; case M_PLAY: if (pressed[B_MENU] || pressed[B_START]) { open_pause(); break; } play_step(dt); if (mode == M_PLAY) play_draw(); break; default: break; }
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
static int in_game(void) { return mode == M_PLAY || mode == M_PAUSE || mode == M_ROOF || mode == M_RESULT || mode == M_HOW; }
static void quit_for_lid(void)
{
    save_state(); { char p[480]; FILE *f; snprintf(p, sizeof p, "%s/resume", sdir); if (in_game() && (f = fopen(p, "w"))) fclose(f); } SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
    execlp("instant_play", "instant_play", "save", g_argv[0], (char *)NULL); execlp("powerdown", "powerdown", "now", (char *)NULL);
#endif
    exit(0);
}
static void resume_game(void) { key_back = G.finished || G.lev > 2 || (G.lev == 2 && G.oi > 3); if (!started()) enter_title(); else if (G.stage) go_house(G.lev, G.oi); else go_roof(G.lev); }
static void init_all(void) { sin_init(); noise_init(); vig_init(); audio_init(); film_init(); defaults(); }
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
    scale = getenv("SDL_VIDEODRIVER") ? 1 : 3; snprintf(sdir, sizeof sdir, "%s", getenv("TC_DIR") ? getenv("TC_DIR") : ".ralgrub");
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
    screen = SDL_SetVideoMode(240 * scale, 240 * scale, 16, SDL_SWSURFACE); SDL_WM_SetCaption("Ralgrub", NULL);
#endif
    if (!screen) return 1;
    SDL_ShowCursor(SDL_DISABLE); if (!resumed) { if (!G.seen) trailer_start(); else enter_title(); }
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
    save_state(); SDL_CloseAudio(); SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
#endif
    return 0;
}
