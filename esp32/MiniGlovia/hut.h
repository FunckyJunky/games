// Glovia's hut on the mini board: the room and Glovia are her own (hut_data.h, glovia_body.h, made by tools/mini/glovia/),
// this is what she does all day. No Arduino in here: tools/mini/glovia/test.cpp runs it on a computer.
#pragma once
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "MiniCanvas.h"
#include "hut_data.h"
typedef uint8_t u8; typedef uint32_t u32;
#define W MW
#define RW 886
#define RH 202
enum { BG, CARD, LINE, DIM, INK, HI, PINK, GREEN };
static const u8 HUT_UI[8][3] = {{0x14, 0x0d, 0x10}, {0x2e, 0x1c, 0x24}, {0x5a, 0x34, 0x2a}, {0xb8, 0x9a, 0x88}, {0xf6, 0xd0, 0x80}, {0xff, 0xf0, 0xdc}, {0xe0, 0x8a, 0x96}, {0x9c, 0xc0, 0x80}};
enum { WX_NONE = -1, WX_SUN, WX_GREY, WX_RAIN, WX_WIND, WX_SNOW };

static MiniCanvas* hc = nullptr;                    // the picture it draws in
static float ot = 0, cam = 354, gx = 440, gy = 188, gph = 0, mvs = 0, twt = -1, idt = 0;
static int gdir = 1, light_ = 1, ncap = 0;
static float nowm = -1; static int day_ = 0, mon_ = 0, wday_ = 0, wx = WX_NONE, wtemp = 0; static bool wknown = false;   // the clock: minutes of the day, -1 = not known
static const int OX[15] = {44, 106, 166, 216, 268, 330, 400, 466, 518, 572, 628, 680, 802, 850, 742};   // 1 window, 5 fire, 6 sofa, 8 clock
static float cl(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static int tslot() { int h = nowm < 0 ? 19 : (int)(nowm / 60) % 24; return h >= 5 && h < 8 ? 0 : h >= 8 && h < 12 ? 1 : h >= 12 && h < 18 ? 2 : h >= 18 && h < 23 ? 3 : 4; }
static const u8 B4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
static inline u8 pick(int r, int g, int b) { r = r > 255 ? 255 : r < 0 ? 0 : r; g = g > 255 ? 255 : g < 0 ? 0 : g; b = b > 255 ? 255 : b < 0 ? 0 : b; return HUT_LUT[light_][(r >> 3) << 10 | (g >> 3) << 5 | b >> 3]; }
static inline void put(int x, int y, u32 c) { if (x >= 0 && y >= 0 && x < W && y < RH) hc->px[y * MW + x] = pick(c >> 16 & 255, c >> 8 & 255, c & 255); }
static void fp(int x, int y, u32 c) { put(x, y, c); }
static void fr_(int x, int y, int w, int h, u32 c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) put(x + i, y + j, c); }
// c in the light of the room at that place; a + b/256 * the light (hundredths)
static inline void lit(int x, int y, u32 c, int a, int b) {
  if (x < 0 || y < 0 || x >= W || y >= RH) return;
  int rx = x + (int)cam; if (rx < 0) rx = 0; if (rx >= RW) rx = RW - 1;
  const u8* L = HUT_LUM[light_] + ((y >> 2) * 222 + (rx >> 2)) * 3; int d = (B4[y & 3][x & 3] * 2 + 1 - 16) * 13 / 32;
  hc->px[y * MW + x] = pick((int)(c >> 16 & 255) * (a + (L[0] * b >> 8)) / 100 + d, (int)(c >> 8 & 255) * (a + (L[1] * b >> 8)) / 100 + d, (int)(c & 255) * (a + (L[2] * b >> 8)) / 100 + d);
}
static void words(const char* s, int x, int y, u32 c) { for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) if (a || b) hc->text(x + a, y + b, s, pick(10, 14, 26)); hc->text(x, y, s, pick(c >> 16 & 255, c >> 8 & 255, c & 255)); }
static void TB_(const char* w, int x, int y, int, u32 c) { char t[40]; miniLatin(w, t, sizeof t); words(t, (int)cl(x, 2, W - 2 - 8 * (int)strlen(t)), y, c); }
#include "glovia_body.h"
static const float llvl = 0; static const int lcall = 0; static int katnear = 0; static int katbij() { return katnear; }
static void lq(int x, int y, u32 c) { lit(x, y, c, 6, 243); }
static void blit(int x0, int y0, int, int flip, int, int) { for (int j = 0; j < 72; j++) for (int i = 0; i < 72; i++) { int s = flip ? 71 - i : i; if (sm[j][s]) lit(x0 + i, y0 + j, sp[j][s], 0, 256); } }
#include "glovia_cosy.h"

// ---------- what she does ----------
enum { I_NONE, I_LOOK, I_STRETCH, I_HOP, I_WAVE, I_READ, I_DANCE, I_WARM, I_TEA, I_SKY, I_SPIN, I_THINK, I_COZY, I_HUG, I_LAMP };
static int idl = 0, todo = 0, todok = 0; static float idd = 4, tx = 440, ty = 188; static bool walking = false, marker = false, lampwish = false;
static bool lampsOff = false; static float nextIdle = 5, camHold = 0; static u32 seed_ = 77;
static int rnd(int n) { seed_ = seed_ * 1103515245u + 12345u; return (int)((seed_ >> 16) % (unsigned)n); }
static char sayt[120] = ""; static float sayLeft = 0;
static void say(const char* s) { miniLatin(s, sayt, sizeof sayt); sayLeft = 2.6f + strlen(sayt) * .075f; }
// her questions (tools/erroroffline/assets/klets.json)
static int q_ = -1, qa_ = 0, qgone = 0; static float qt = 0, qwait = 45; static short qlast[NKLETS]; static bool qkeep = false;
static void (*hutAnswer)(const char* q, const char* a) = nullptr;      // an answer that belongs in her journal
static void doing(int i, float d) { idl = i; idt = 0; idd = d; walking = false; }
static void walk(float x, float y, int then, int k = 0) { tx = cl(x, 24, RW - 24); ty = cl(y, 172, 196); todo = then; todok = k; walking = true; idl = I_NONE; idt = 0; }
static bool cozy() { return idl == I_COZY; }
static bool asleep() { return cozy() && (cozk == 4 || cozk == 2); }
static void cozyAt(int k) { walk(k < 3 ? OX[6] : OX[5] + 44, 188, I_COZY, k); }
static bool night() { return nowm >= 0 && (nowm >= 23 * 60 + 30 || nowm < 6 * 60); }
static bool sunUp() { if (nowm < 0) return false; float d = (mon_ - 1) * 30.4f + day_, a = cosf((d + 10) * .0172f), z = d > 88 && d < 299 ? 60 : 0; return nowm > 394 + 136 * a + z && nowm < 1127 - 140 * a + z; }
static bool feast() { return (mon_ == 12 && day_ >= 7) || (mon_ == 1 && day_ <= 6); }
static bool may(const Klets& k, int i) {
  if (!(k.s >> tslot() & 1)) return false;
  if (qkeep && qlast[i] && (mon_ * 31 + day_ - qlast[i] + 372) % 372 < k.rust) return false;
  if (!k.als[0] || !strcmp(k.als, "VUUR")) return true;
  if (!strcmp(k.als, "LICHT")) return !lampsOff && light_ != 0;
  if (!strcmp(k.als, "DONKER")) return light_ == 2;
  if (!strcmp(k.als, "HELDER")) return wx == WX_SUN && !sunUp();
  if (!strcmp(k.als, "BOOM")) return feast();
  if (!strcmp(k.als, "WINTER")) return mon_ == 12 || mon_ == 1 || mon_ == 2;
  if (!strcmp(k.als, "DRUK")) return !strcmp(k.aj, "MEER");
  return false;                                       // (music and the paper: not on this board)
}
static void ask(int i) { q_ = i; qa_ = 0; qt = 0; if (qkeep && mon_) qlast[i] = mon_ * 31 + day_; if (!cozy()) doing(I_THINK, 80); sayLeft = 0; }
static void askOne() {
  int c[NKLETS], n = 0; for (int i = 0; i < NKLETS; i++) if (i != 35 && may(KLETS[i], i)) c[n++] = i;      // (35: another haircut, that needs the options)
  if (n) ask(c[rnd(n)]); else { qwait = 300; say("Zullen we even samen stil zijn?"); }
}
static void answer(bool yes) {
  if (q_ < 0 || qa_) return;
  const Klets& k = KLETS[q_]; qa_ = yes ? 1 : 2; qt = 0; qgone = 0;
  if (!k.doe && hutAnswer) hutAnswer(k.v, yes ? "Ja" : "Nee");
}
static void afterAnswer() {
  const Klets& k = KLETS[q_]; bool yes = qa_ == 1; const char* a = yes ? k.aj : k.an; int next = yes ? k.nj : k.nn;
  q_ = -1; qwait = 240 + rnd(300); if (!cozy()) doing(I_LOOK, 3);
  if (!strcmp(a, "UIT") || !strcmp(a, "AAN")) { lampsOff = a[0] == 'U'; if (!cozy()) doing(I_LAMP, 1.6f); }
  else if (!strcmp(a, "DANS")) doing(I_DANCE, 9);
  else if (!strcmp(a, "RAAM")) walk(OX[1] + 22, 184, I_SKY);
  else if (!strcmp(a, "THEE")) doing(I_TEA, 12);
  else if (!strcmp(a, "BANK")) cozyAt(0);
  else if (!strcmp(a, "DRAAI")) doing(I_SPIN, 1.4f);
  else if (!strcmp(a, "STIL") || !strcmp(a, "PAUZE")) qwait = 2400;
  else if (!strcmp(a, "MEER")) qwait = 1.5f;
  if (next >= 0 && next < NKLETS) ask(next);
}
static void hello(float away) {                       // away: minutes since the last touch, < 0 = the board just started
  static const char* const T[5] = {"Zo vroeg al?", "Goeiemorgen!", "Goeiemiddag!", "Goeienavond.", "Hé... nog wakker?"};
  static const char* const A[4] = {"Daar ben je alweer! Iets vergeten?", "Je bent terug! Ik heb je plekje warm gehouden.", "Fijn, je bent er weer.", "Ik wist dat je zou komen."};
  if (nowm < 0) say(rnd(2) ? "Kom binnen. Het vuur is al aan." : "Daar ben je! Thee staat klaar.");
  else if (away > 240 || away < 0) say(T[tslot()]); else say(A[rnd(4)]);
}
static void weatherWord() {
  const char* eve = "Zo stil, 's avonds. Mooi, hè?";
  switch (wx) {
    case WX_RAIN: say("Hoor je dat? Regen. Lekker binnen blijven."); break;
    case WX_WIND: say("Wat een wind! De deur klappert ervan."); break;
    case WX_SNOW: say("Kijk... sneeuw!"); break;
    case WX_GREY: say("Grijs buiten. Dan maken wij het hier licht."); break;
    case WX_SUN: say(sunUp() ? "De zon schijnt! Zullen we straks even naar buiten?" : eve); break;
    default: say(eve);
  }
}
static void nextThing() {
  if (night()) { if (!cozy() || cozk != 4) cozyAt(4); nextIdle = 60; return; }
  if (cozy() && idt < 90) { nextIdle = 20; return; }
  nextIdle = 14 + rnd(22);
  switch (rnd(12)) {
    case 0: cozyAt(3); break;
    case 1: cozyAt(rnd(2)); break;
    case 2: walk(OX[1] + 22, 184, I_SKY); break;
    case 3: walk(OX[9] - 24, 186, I_READ); nextIdle = 32; break;
    case 4: doing(I_STRETCH, 2.6f); break;
    case 5: doing(I_DANCE, 8); break;
    case 6: walk(OX[5] + 30, 184, I_WARM); break;
    case 7: doing(I_TEA, 12); break;
    case 8: walk(120 + rnd(640), 176 + rnd(18), I_LOOK); break;
    case 9: cozyAt(5); break;
    case 10: doing(I_HOP, 1.6f); break;
    default: doing(I_LOOK, 5);
  }
}
static void arrived() {
  static const float D[15] = {4, 4, 2.6f, 1.5f, 2.2f, 26, 8, 10, 12, 8, 1.4f, 5, 1e9f, 1e9f, 1.6f};
  walking = marker = false; int a = todo ? todo : I_LOOK; todo = 0;
  if (a == I_COZY) cozk = todok;
  if (a == I_LAMP) lampsOff = lampwish;
  if (a == I_SKY && !night()) weatherWord();
  gdir = 1; doing(a, D[a]);
}

// ---------- Clover, her cat ----------
static float kx = 300, ktx = 300; static const float kty = 190; static int kdir = 1, kpose = 3; static float knext = 40;
static void cat_step(float dt) {
  float d = ktx - kx;
  if (fabsf(d) > 2) { kpose = 0; kdir = d > 0 ? 1 : -1; kx += kdir * fminf(44 * dt, fabsf(d)); }
  else if (kpose == 0) kpose = fabsf(kx - 300) < 14 || night() ? 3 : 1 + rnd(3) * 3 / 2;          // 1 sits, 2 eyes closed, 3 curled up, 4 washes
  if ((knext -= dt) < 0) {
    knext = 30 + rnd(70); int k = night() ? 0 : rnd(4);
    if (cozy() && cozk == 5) ktx = gx - 30; else if (kpose == 1 && rnd(2)) kpose = 4;
    else ktx = k == 0 ? 300 : k == 1 ? cl(gx + (rnd(2) ? 34 : -34), 40, RW - 40) : k == 2 ? OX[1] + 34 : 120 + rnd(640);
  }
  katnear = fabsf(kx - gx) < 40 && kpose != 0;
}

// ---------- fingers (x, y on the screen) ----------
static bool fdown = false, fpan = false; static int fx0 = 0, fy0 = 0; static float ft = 0, fcam = 0;
static bool onHer(int x, int y) {
  float hx = gx - cam + (cozy() ? cozx : 0); int top = asleep() ? 146 : cozy() ? 118 : (int)gy - 58;
  return fabsf(x - hx) < (asleep() ? 42 : 20) && y > top && y < RH;
}
static void hutTap(int x, int y) {
  if (y >= RH) { if (q_ >= 0 && !qa_ && y > 262) answer(x < W / 2); else if (q_ < 0 && y > 206) askOne(); return; }
  float at = x + cam; nextIdle = 16;
  if (onHer(x, y)) {
    if (asleep()) { say(rnd(2) ? "Huh? Wie is daar? O, jij." : "Ik sliep niet! Ik dacht na."); doing(I_STRETCH, 2.6f); return; }
    if (cozy()) { say("Mmm... lekker warm hier."); return; }
    if (q_ >= 0) return;
    static const char* const S[5] = {"Hoi!", "Ja ja, ik zie je wel.", "Eentje voor jou. En twee voor mij.", "Daar word ik rood van.", "Fijn, je bent er weer."};
    int k = rnd(5); say(S[k]); if (k == 3) doing(I_SPIN, 1.4f); else doing(k == 0 ? I_WAVE : I_HOP, 2);
    return;
  }
  if (fabsf(at - kx) < 14 && y > 166) { say(kpose == 3 ? "Net een broodje." : "Poes! Kom eens hier."); if (kpose != 3) knext = .5f; return; }
  if (q_ >= 0) return;                                 // she waits for the answer first
  static const int LX[4] = {678, 590, 54, 466};
  if (y < 72) for (int k = 0; k < 4; k++) if (fabsf(at - LX[k]) < 20) { lampwish = !lampsOff; walk(LX[k], 184, I_LAMP); return; }
  if (y > 40 && y < 126 && fabsf(at - OX[1]) < 26) { walk(OX[1] + 22, 184, I_SKY); return; }
  if (y > 84 && y < 170 && fabsf(at - OX[5]) < 34) { cozyAt(rnd(2) ? 3 : 5); return; }
  if (y > 122 && y < 172 && fabsf(at - OX[6]) < 44) { cozyAt(rnd(3)); return; }
  if (y > 60 && y < 172 && fabsf(at - OX[9]) < 26) { walk(OX[9] - 24, 186, I_READ); return; }
  marker = true; walk(at, y < 172 ? 186 : y, rnd(3) ? I_WAVE : I_HOP);
}
static void hutTouch(int n, int x, int y, float dt) {
  if (n) {
    if (!fdown) { fdown = true; fpan = false; fx0 = x; fy0 = y; ft = 0; fcam = cam; }
    ft += dt;
    if (fy0 < RH && !fpan && idl != I_HUG && abs(x - fx0) > 12) fpan = true;
    if (fpan) { cam = cl(fcam - (x - fx0), 0, RW - W); camHold = 5; }
    if (!fpan && ft > .55f && idl != I_HUG && fy0 < RH && q_ < 0 && onHer(fx0, fy0)) { marker = false; doing(I_HUG, 1e9f); sayLeft = 0; }   // his finger: she takes it and hugs it
    return;
  }
  if (!fdown) return;
  fdown = false;
  if (idl == I_HUG) { doing(I_LOOK, 3); nextIdle = 10; return; }
  if (!fpan) hutTap(fx0, fy0);
}

static void hutStep(float dt) {
  if (dt > .2f) dt = .2f;
  ot += dt; idt += dt; if (ot > 7200) ot -= 7200;
  if (sayLeft > 0) sayLeft -= dt;
  light_ = lampsOff || night() ? 2 : sunUp() ? 0 : 1; ncap = night();
  if (q_ >= 0) {
    qt += dt;
    if (!qa_ && qt > 60) { q_ = -1; if (qgone < 8) qgone++; qwait = 400 * (1 + qgone); if (!cozy()) doing(I_LOOK, 3); }      // no answer: she waits longer
    else if (qa_ && qt > 4.5f) afterAnswer();
  } else if (!night() && (qwait -= dt) < 0 && !walking && idl != I_HUG) askOne();
  if (walking) {
    float d = tx - gx, e = ty - gy, sp_ = fabsf(d) > 90 ? 128 : 84; mvs += (1 - mvs) * fminf(1, dt * 12); if (fabsf(d) > 1.5f) gdir = d > 0 ? 1 : -1;
    gx += cl(d, -sp_ * dt, sp_ * dt); gy += cl(e, -40 * dt, 40 * dt); gph += dt * (sp_ > 100 ? 15 : 11); if (gph > 628) gph -= 628;
    if (fabsf(tx - gx) < 1.5f && fabsf(ty - gy) < 1.5f) { mvs = 0; arrived(); }
  } else {
    mvs = 0; if (idl && idt > idd) doing(I_NONE, 1e9f);
    if (q_ < 0 && (idl == I_NONE || idl == I_LOOK || cozy()) && (nextIdle -= dt) < 0) nextThing();
  }
  twt = idl == I_SPIN && !walking ? cl(idt / 1.3f, 0, 1) : -1;
  cat_step(dt);
  if ((camHold -= dt) < 0 && !fpan) { float c = cl(gx - W / 2 + (walking ? gdir * 18 : 0), 0, RW - W); cam += (c - cam) * fminf(1, dt * 3.2f); }
}

// ---------- the picture ----------
static void laid(const u8* p, int c) {
  while (*p != 255) { int y = p[0], x = p[1] | p[2] << 8, n = p[3]; p += 4; int a = x - c, i = a < 0 ? -a : 0, m = a + n > W ? W - a : n; if (m > i) memcpy(hc->px + y * MW + a + i, p + i, m - i); p += n; }
}
static void her(int x, int y, bool speak) {
  float talk = speak ? sinf(ot * 19) > -.2f : 0, ix = 0, iy = 0, wv = 0, t = idt; int blink = fmodf(ot, 3.7f) < .13f, flip = gdir < 0; sit = arm = 0; sway = 0; opkijk = 0;
  if (cozy()) { cozydraw(x, y, blink, talk); return; }
  if (!walking) switch (idl) {                       // (ipose of app.c)
    case I_LOOK: flip = ((int)(t / 1.1f)) & 1; sway = 1.6f * sinf(t * 2.85f); break;
    case I_STRETCH: if (t < 2.3f) { arm = 1; blink = 1; talk = t > .5f && t < 1.9f; iy = t > .5f && t < 1.9f ? -1 : 0; } break;
    case I_HOP: { float a = fmodf(t, .5f) / .5f; iy = -roundf(9 * 4 * a * (1 - a)); arm = 1; break; }
    case I_WAVE: wv = 1; if (t > .4f && t < 1.2f) talk = 1; break;
    case I_READ: sit = 1; arm = 3; sway = .6f * sinf(t * .9f); break;
    case I_DANCE: { float b = t * 4.6f; sway = 1.8f * sinf(b); ix = roundf(3 * sinf(b * .5f)); iy = -fabsf(roundf(2.4f * sinf(b))); arm = ((int)(b / 6.283f)) & 1 ? 1 : 5; flip = ((int)(b / 12.566f)) & 1; break; }
    case I_WARM: arm = 2; if (t > 3 && t < 5) blink = 1; flip = gx > OX[5]; break;
    case I_TEA: { float z = fmodf(t, 2.4f); arm = 3; if (z > 1.3f && z < 2) blink = 1; sway = z > 1.2f && z < 2 ? .8f : 0; break; }
    case I_SKY: arm = 2; flip = gx > OX[1]; sway = 2.2f; iy = t < .3f ? -2 : 0; break;
    case I_THINK: arm = qa_ == 1 ? 1 : qa_ == 2 ? 0 : t < 1 ? 0 : 5; sway = 1.3f * sinf(t * 1.3f); if (qa_ == 1) iy = -roundf(5 * fabsf(sinf(qt * 7)) * (qt < 1.3f)); break;
    case I_HUG: arm = 3; sway = 1.4f * sinf(t * 1.6f); blink = t > .5f; break;
    case I_LAMP: arm = 1; iy = t > .3f && t < .8f ? -roundf(9 * sinf((t - .3f) * 6.28f)) : 0; break;
  }
  glovia(floorf(gph * 2) / 2, mvs, twt, wv, blink, mvs > .2f, talk); blit(x - 36 + (int)ix, y - 66 + (int)iy, 1, flip, 1, 0);
  int hd = sit ? y - 42 : y - 50; if (walking) return;
  switch (idl) {                                     // (iprops of app.c)
    case I_STRETCH: if (t > .6f && t < 2) TB_("gaap", x + 17, hd - 2, 1, 0xfff0dc); break;
    case I_HOP: for (int k = 0; k < 4; k++) { float a = fmodf(t * 1.1f + k * .25f, 1); int s = a < .5f ? 2 : 1; fr_(x - 20 + k * 13, hd - 4 - a * 12, s, s, 0xf6d080); } break;
    case I_DANCE: notes(x, hd + 8, t); break;
    case I_READ: {
      int by = y - 15; fr_(x - 9, by - 1, 18, 10, 0x6a2438); fr_(x - 8, by - 2, 8, 9, 0xfff6e0); fr_(x + 1, by - 2, 8, 9, 0xf4e6c8); fr_(x, by - 1, 1, 9, 0xb09a78);
      for (int k = 0; k < 3; k++) { fr_(x - 7, by + k * 2, 5, 1, 0x9a8a90); fr_(x + 2, by + k * 2, 5, 1, 0x9a8a90); }
      if (fmodf(t, 2.6f) < .24f) for (int j = 0; j < 9; j++) fr_(x - 2 + j / 4, by - 7 + j, 4, 1, 0xffffff);
      if (t > 5.2f && t < 6.8f) TB_("hihi", x + 14, hd, 1, 0xfff0dc); break; }
    case I_WARM: for (int k = 0; k < 5; k++) { float a = fmodf(t * .7f + k * .2f, 1); fp(x + (flip ? -1 : 1) * (16 + 3 * sinf(a * 6 + k)), y - 14 - a * 20, a < .5f ? 0xf6b050 : 0xc8603a); } break;
    case I_TEA: {
      float z = fmodf(t, 2.4f); int my = y - 27 - (z > 1.2f && z < 2 ? 6 : 0); fr_(x - 4, my, 8, 8, 0xe8e0d0); fr_(x - 4, my, 8, 2, 0xffffff); fr_(x + 4, my + 2, 2, 4, 0xd8ccb8); fr_(x - 3, my + 3, 6, 1, 0xc8505a);
      for (int k = 0; k < 4; k++) { float a = fmodf(t * .55f + k * .25f, 1); if (a < .85f) fr_(x - 2 + k % 2 * 4 + 2.5f * sinf(a * 6 + k), my - 3 - a * 18, a < .4f ? 2 : 1, 2, a < .5f ? 0xf4ead8 : 0xa89a90); } break; }
    case I_THINK: if (!qa_) words("?", x + 17, hd - 8 + (int)(2 * sinf(ot * 3)), 0xf6d080); if (qa_ != 1) break; [[fallthrough]];
    case I_HUG: for (int k = 0; k < 4; k++) { float a = fmodf(t * .6f + k * .25f, 1); if (t > k * .2f && a < .85f) heart(x - 18 + k * 10 + 3 * sinf(a * 6 + k), hd + 4 - a * 22, k & 1 ? 0xf6d080 : 0xe86a86); } break;
  }
}
static void hutPanel(MiniCanvas& c, const char* net) {     // under the room: the clock, or what she says
  char b[48], t[120]; c.rect(0, RH, MW, MH - RH, BG); c.rect(0, RH, MW, 2, LINE);
  if (q_ >= 0) {
    const Klets& k = KLETS[q_]; miniLatin(qa_ == 1 ? k.j : qa_ == 2 ? k.n : k.v, t, sizeof t); c.wrap(8, 210, 20, qa_ ? 5 : 3, t, HI, 18);
    if (!qa_) for (int i = 0; i < 2; i++) { bool p = fdown && fy0 > 262 && (fx0 >= W / 2) == (i == 1); int x = i ? 89 : 5; u8 k2 = i ? PINK : GREEN; c.rect(x, 268, 78, 46, p ? k2 : CARD); c.frame(x, 268, 78, 46, k2); c.mid(x + 39, 281, i ? "NEE" : "JA", p ? BG : k2); }
    return;
  }
  if (sayLeft > 0) { c.wrap(8, 212, 20, 5, sayt, HI, 19); return; }
  c.rect(8, 276, 156, 36, CARD); c.frame(8, 276, 156, 36, LINE, 1); c.mid(86, 285, "praat met haar", HI);
  if (nowm < 0) { c.mid(86, 212, "GLOVIA", INK, 2); c.mid(86, 252, net[0] ? net : "klok: via wifi", DIM); return; }
  static const char* const WN[5] = {"zon", "grijs", "regen", "wind", "sneeuw"}, *const WD[7] = {"zondag", "maandag", "dinsdag", "woensdag", "donderdag", "vrijdag", "zaterdag"},
    *const MN[12] = {"jan", "feb", "maart", "april", "mei", "juni", "juli", "aug", "sept", "okt", "nov", "dec"};
  snprintf(b, sizeof b, "%02d:%02d", (int)nowm / 60 % 24, (int)nowm % 60); c.text(8, 208, b, INK, 2);
  if (wknown) { snprintf(b, sizeof b, "%d\xB0", wtemp); c.right(MW - 8, 210, b, HI); if (wx >= 0) c.right(MW - 8, 228, wx == WX_SUN && !sunUp() ? "helder" : WN[wx], DIM); }
  snprintf(b, sizeof b, "%s %d %s", WD[wday_ % 7], day_, MN[(mon_ + 11) % 12]); c.text(8, 251, b, DIM);
}
static void hutDraw(MiniCanvas& c, const char* net) {     // net: a word about the WiFi, or ""
  hc = &c; int cm = (int)cam, S = feast() ? 1 : 0;
  for (int y = 0; y < RH; y++) memcpy(c.px + y * MW, HUT_ROOM[light_] + y * RW + cm, MW);
  if (S) laid(HUT_FEAST[light_], cm);
  laid(HUT_MOVE[light_][S] + HUT_AT[light_][S][(int)(ot * 12) % 24], cm);
  if (wx == WX_RAIN || wx == WX_SNOW) for (int i = 0; i < 20; i++) {
    float v = wx == WX_RAIN ? 80 + i % 5 * 8 : 13 + i % 4 * 3; int y = 52 + (int)fmodf(i * 17.3f + ot * v, 54), d = -15 + (i * 13) % 31 + (wx == WX_SNOW ? (int)(2 * sinf(ot + i)) : 0), x = OX[1] - cm + d;
    if (abs(d) < 2 || abs(d) > 16) continue;
    put(x, y, wx == WX_SNOW ? 0xffffff : 0x9db0c4); if (wx == WX_RAIN) put(x, y + 1, 0x7d8896);
  }
  if (nowm >= 0) { int X = OX[8] - cm; float ma = fmodf(nowm, 60) * .10472f, ha = fmodf(nowm, 720) * .0087266f; for (int k = 0; k < 8; k++) put(X + (int)roundf(sinf(ma) * k), 79 - (int)roundf(cosf(ma) * k), 0x3a241c); for (int k = 0; k < 5; k++) put(X + (int)roundf(sinf(ha) * k), 79 - (int)roundf(cosf(ha) * k), 0xb0323a); }
  int kX = (int)kx - cm, X = (int)gx - cm; bool front = kty > gy || cozy(), seen = kX > -30 && kX < W + 30;
  if (seen && !front) cat(kX, (int)kty, kdir, kpose, ot);
  if (marker) { int mx = (int)tx - cm, my = (int)ty, r = 4 + (int)(ot * 4) % 4; fr_(mx - 2, my - 2, 5, 5, 0x0a0e1a); fr_(mx - 1, my - 1, 3, 3, 0xf6d080); for (int k = 0; k < 20; k++) if (k % 5 < 3) put(mx + r * cosf(k * .314f), my + r * sinf(k * .314f), 0xf6d080); }
  if (X > -90 && X < W + 90) her(X, (int)gy, q_ >= 0 ? qt < 2.2f : sayLeft > 1.6f);
  if (X < -8 || X > W + 8) words(X > 0 ? ">" : "<", X > 0 ? W - 12 : 4, 150, 0xf6d080);
  if (seen && front) cat(kX, (int)kty, kdir, kpose, ot);
  hutPanel(c, net);
}
