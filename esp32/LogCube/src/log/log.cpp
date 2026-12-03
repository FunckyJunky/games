// log.cpp: LOG-CUBE, the cube as a piece of wood for the LED matrix's fireplace (matrix3d.local/fire).
//   the screen    off most of the time (it saves the battery). A DOUBLE TAP wakes it (SETTINGS: or one tap).
//   HOLD          a finger on the screen: a ring burns down round it, 5 s (SETTINGS: 2-10 s); then the wood
//                 flies off the cube and falls into the fire on the LEDs (it lights the fire if it was out).
//   the woodpile  swipe left / right (or - / +): KINDLING, LOG, BIG LOG, PINE CONE, BIRCH, DRIFTWOOD, PAPER,
//                 XMAS TREE: every kind burns its own way on the matrix.
//   SHAKE         the cube: POKE the fire (sparks fly). Also with the screen off.
//   BLOW          into the cube's microphones: softly, the embers glow; harder, the flames rise, flicker and bend
//                 away from the side you blow at (left or right microphone). Also with the screen off.
//   FIRE SOUNDS   on the cube's speaker: the wood landing, pokes; and a crackling fire (screen on, or always).
//   buttons       - / +: the woodpile; PWR: screen on / off; PWR twice: SETTINGS; held: the cube off.
//   SETTINGS      swipe down (or the gear): the fireplace's address, hold time, shake and blow sensitivity (with
//                 meters to try them), wake with one or two taps, screen-off time, sounds, WiFi, ERROR-BIOS.
// Settings: C:\log.cfg (and the cube's own: brightness, volume). The drawing kit is MUSIC-CUBE's (mgfx.cpp).
#include "log.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string>
#include <algorithm>
#include <stddef.h>
#include <ctype.h>

LogCfg lc;
const uint8_t OFF_S[5] = {10, 20, 30, 60, 120};
static uint32_t lcDirtyAt = 0;
void lcSave() { lcDirtyAt = msNow() | 1; }
static void lcFlush(bool now = false) {
  if (!lcDirtyAt || (!now && msNow() - lcDirtyAt < 3000)) return;
  lcDirtyAt = 0;
  fsWrite("/c/log.cfg", (const uint8_t*)&lc, sizeof(lc));
}
static void lcLoad() {
  LogCfg t; size_t n = 0;
  const size_t OLD = offsetof(LogCfg, via);                // LOG-CUBE 1.0-1.3 saved this much
  if (fsRead("/c/log.cfg", (uint8_t*)&t, sizeof(t), n) && n >= OLD && t.magic == lc.magic) {
    if (n == sizeof(t)) lc = t;
    else memcpy((void*)&lc, &t, OLD);                        // an older file: its settings, the new ones as they start
  }
  lc.hfHome[sizeof(lc.hfHome) - 1] = 0; lc.hfId[sizeof(lc.hfId) - 1] = 0; lc.hfKey[sizeof(lc.hfKey) - 1] = 0;
  if (lc.via > 1) lc.via = 0;
  lc.host[sizeof(lc.host) - 1] = 0;
  if (!lc.host[0]) strcpy(lc.host, "matrix3d.local");
  if (lc.holdSecs < 2 || lc.holdSecs > 10) lc.holdSecs = 5;
  if (lc.shake > 5) lc.shake = 3;
  if (lc.blow > 5) lc.blow = 3;
  if (lc.offIdx > 4) lc.offIdx = 1;
  if (lc.fireSnd > 3) lc.fireSnd = 2;
  if (lc.wood >= WOOD_N) lc.wood = 1;
}
static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

static const char* const WOOD_NAMES[WOOD_N] = {"KINDLING", "LOG", "BIG LOG", "PINE CONE", "BIRCH", "DRIFTWOOD", "PAPER", "XMAS TREE"};
static const char* const WOOD_ABOUT[WOOD_N] = {"catches at once, flares up", "a good log", "slow to catch, burns for ages",
  "pops and sparks", "bright, lively flames", "the sea salt colours the flames", "one big whoosh", "crackles, sparks in every colour"};
const char* woodName(int k) { return WOOD_NAMES[clampi(k, 0, WOOD_N - 1)]; }
const char* woodAbout(int k) { return WOOD_ABOUT[clampi(k, 0, WOOD_N - 1)]; }

// ================================================================== colours
#define C_EMBER rgb(0xff6c00)
#define C_GOLD rgb(0xffc93f)
#define C_WARM rgb(0xffb070)
#define C_DIMW rgb(0x9a7a64)
#define C_GREEN rgb(0x47d16a)
static uint16_t fireCol(int k256) { return mThemeCol(TH_FIRE, k256); }

// ================================================================== sparks (on every screen)
struct Spark { float x, y, vx, vy, life, max; uint8_t hot; };
static Spark sp[48];
static void spark(float x, float y, float vx, float vy, float life) {
  int best = 0; float bl = 1e9f;
  for (int i = 0; i < 48; i++) { if (sp[i].life <= 0) { best = i; break; } if (sp[i].life < bl) { bl = sp[i].life; best = i; } }
  sp[best] = {x, y, vx, vy, life, life, (uint8_t)(150 + rand() % 105)};
}
static void burst(float x, float y, int n, float v) {
  for (int i = 0; i < n; i++) { float a = (rand() % 628) / 100.0f, s = v * (0.3f + (rand() % 70) / 100.0f); spark(x, y, cosf(a) * s, sinf(a) * s - v * 0.3f, 0.5f + (rand() % 60) / 100.0f); }
}
static bool sparksTick(float dt) {
  bool any = false;
  for (Spark& s : sp) {
    if (s.life <= 0) continue;
    any = true;
    s.life -= dt; s.vy += 260 * dt; s.vx *= 1 - 1.5f * dt; s.x += s.vx * dt; s.y += s.vy * dt;
  }
  return any;
}
static void sparksDraw() {
  for (Spark& s : sp) {
    if (s.life <= 0) continue;
    float k = s.life / s.max;
    mDisc(s.x, s.y, 2.5f + 2.5f * k, fireCol((int)(s.hot * (0.5f + 0.5f * k))), (int)(32 * k) + 4);
  }
}

// ================================================================== the wood, drawn
// a log lying on its side, its cut end on the right; heat 0..1 = it glows (being held)
static void logShape(float cx, float cy, float L, float R, uint32_t bark0, uint32_t bark1, uint32_t end0, uint32_t ring, float heat, int marks) {
  uint16_t b0 = rgb(bark0), b1 = rgb(bark1), e0 = rgb(end0), rg = rgb(ring);
  int x = (int)(cx - L / 2), y = (int)(cy - R), w = (int)L, h = (int)(2 * R);
  mRound(x, y, w, h, (int)R, b1);
  mRound(x + 6, y + 4, w - (int)R, (int)(h * 0.42f), (int)(R * 0.4f), b0, 18);           // the light on top
  for (int i = 0; i < 6; i++) {                                                         // bark lines
    float yy = cy - R * 0.7f + i * R * 0.28f, wob = sinf(i * 2.1f) * 6;
    mLineAA(cx - L / 2 + R * 0.6f, yy, cx + L / 2 - R * 1.3f + wob, yy + sinf(i * 1.3f) * 3, mDim(b1, 140), 22);
  }
  if (marks == 1)                                                                       // birch: black marks
    for (int i = 0; i < 9; i++) mRound((int)(cx - L / 2 + R * 0.5f + i * (L - R * 1.8f) / 9), (int)(cy - R * 0.6f + (i * 37 % 5) * R * 0.22f), 14 + i * 7 % 12, 5, 2, rgb(0x1a1a1a), 28);
  mDisc(cx - L * 0.18f, cy + R * 0.25f, R * 0.12f, mDim(b1, 120));                       // a knot
  // the cut end: rings round the pith, a crack
  float ex = cx + L / 2 - R * 0.95f;
  uint16_t hot = fireCol(150 + (int)(100 * heat));
  mDisc(ex, cy, R * 0.98f, mMix(e0, hot, (int)(180 * heat)));
  for (int i = 1; i <= 5; i++) mCircle(ex, cy, R * 0.98f * i / 6.0f, 1.6f, mMix(rg, hot, (int)(220 * heat)), 20);
  mCircle(ex, cy, R * 0.98f, 3, mDim(b1, 200), 32);
  mLineAA(ex, cy, ex + R * 0.7f, cy - R * 0.45f, mMix(rg, hot, (int)(255 * heat)), 26);
  mDisc(ex, cy, 4, mMix(rg, fireCol(255), (int)(255 * heat)));
  if (heat > 0)                                                                         // embers in the bark
    for (int i = 0; i < 7; i++) {
      float fx = cx - L / 2 + R * 0.5f + (i * 53 % 100) / 100.0f * (L - R * 1.7f), fy = cy + R * (0.15f + (i * 31 % 50) / 100.0f);
      mDisc(fx, fy, 3 + 3 * heat, fireCol(140 + (int)(110 * heat)), (int)(30 * heat));
    }
}
static void drawWood(int k, float cx, float cy, float s, float heat) {
  switch (k) {
    case 0:                                                                             // KINDLING: three sticks
      for (int i = 0; i < 3; i++) {
        float a = -0.18f + i * 0.17f, dx = cosf(a) * 150 * s, dy = sinf(a) * 150 * s, oy = (i - 1) * 22 * s;
        mThick(cx - dx, cy + oy - dy, cx + dx, cy + oy + dy, 12 * s, mMix(rgb(i == 1 ? 0x8a5426 : 0x6e3f1a), fireCol(170), (int)(200 * heat)), 32);
        mDisc(cx + dx, cy + oy + dy, 6 * s, mMix(rgb(0xd9a066), fireCol(220), (int)(255 * heat)));
      }
      break;
    case 2: logShape(cx, cy, 340 * s, 70 * s, 0x6a3a18, 0x3a1a08, 0xd29a5e, 0x8a5a2b, heat, 0); break;    // BIG LOG
    case 3: {                                                                           // PINE CONE: rows of scales
      mDisc(cx, cy, 62 * s, rgb(0x2a1406));
      for (int r = 0; r < 7; r++)
        for (int c = 0; c < 5; c++) {
          float x = cx + (c - 2) * 22 * s + (r & 1) * 11 * s, y = cy - 66 * s + r * 21 * s;
          float d = fabsf(x - cx) / (70 * s) + fabsf(y - cy) / (90 * s);
          if (d > 1) continue;
          mDisc(x, y, 12 * s, mMix(rgb(0x7a4a22), fireCol(180), (int)(190 * heat)));
          mDisc(x, y - 3 * s, 6 * s, mMix(rgb(0xa86a30), fireCol(230), (int)(220 * heat)));
        }
      mThick(cx, cy - 82 * s, cx + 6 * s, cy - 100 * s, 6 * s, rgb(0x5a3418), 32);
      break;
    }
    case 4: logShape(cx, cy, 290 * s, 54 * s, 0xfafaf2, 0xd8d4c8, 0xe8c896, 0xb08a58, heat, 1); break;    // BIRCH
    case 5: {                                                                           // DRIFTWOOD: grey, bent
      mThick(cx - 140 * s, cy + 18 * s, cx - 10 * s, cy - 6 * s, 72 * s, mMix(rgb(0x8d877c), fireCol(150), (int)(120 * heat)), 32);
      mThick(cx - 10 * s, cy - 6 * s, cx + 115 * s, cy + 10 * s, 68 * s, mMix(rgb(0x9d978c), fireCol(150), (int)(120 * heat)), 32);
      for (int i = 0; i < 5; i++) mLineAA(cx - 130 * s, cy - 6 * s + i * 9 * s, cx + 100 * s, cy - 10 * s + i * 10 * s, rgb(0x6c665c), 18);
      float ex = cx + 120 * s;
      mDisc(ex, cy + 10 * s, 33 * s, mMix(rgb(0xd8d2c4), fireCol(210), (int)(220 * heat)));
      for (int i = 1; i <= 3; i++) mCircle(ex, cy + 10 * s, 33 * s * i / 4.0f, 1.5f, rgb(0xa29c90), 20);
      // its colours, a hint of what it does
      mDisc(ex - 6 * s, cy + 4 * s, 4 * s, rgb(0x2fd6a6), 20); mDisc(ex + 8 * s, cy + 16 * s, 4 * s, rgb(0x4a7bff), 20);
      break;
    }
    case 6: {                                                                           // PAPER: a crumpled newspaper
      static const float P[9][2] = {{-60, -40}, {-10, -70}, {50, -50}, {72, 0}, {48, 52}, {-4, 70}, {-56, 50}, {-74, 4}, {-60, -40}};
      for (int i = 0; i < 8; i++) {
        uint16_t c = mMix(rgb(i & 1 ? 0xe8e4da : 0xc8c4ba), fireCol(200), (int)(200 * heat));
        mTri(cx, cy, cx + P[i][0] * s, cy + P[i][1] * s, cx + P[i + 1][0] * s, cy + P[i + 1][1] * s, c);
      }
      for (int i = 0; i < 6; i++) mLineAA(cx - 40 * s, cy - 30 * s + i * 12 * s, cx + 36 * s, cy - 26 * s + i * 12 * s, rgb(0x6a665e), 16);
      mText("NEWS", (int)cx, (int)(cy - 52 * s), rgb(0x3a3a3a), MF_SMALL, 1);
      break;
    }
    case 7: {                                                                           // XMAS TREE: a branch
      mThick(cx - 150 * s, cy + 10 * s, cx + 150 * s, cy - 10 * s, 10 * s, rgb(0x5a3418), 32);
      for (int i = 0; i < 26; i++) {
        float t = -140 + i * 11.2f, bx = cx + t * s, by = cy + 10 * s - (t + 140) / 280 * 20 * s;
        uint16_t g = mMix(rgb(i & 1 ? 0x1d6a24 : 0x2a8a34), fireCol(200), (int)(160 * heat));
        mThick(bx, by, bx + 22 * s, by - 34 * s, 4 * s, g, 30);
        mThick(bx, by, bx + 22 * s, by + 34 * s, 4 * s, g, 30);
      }
      mDisc(cx - 60 * s, cy + 30 * s, 13 * s, rgb(0xd01818)); mDisc(cx - 64 * s, cy + 26 * s, 4 * s, rgb(0xff9090));
      mDisc(cx + 50 * s, cy - 32 * s, 12 * s, rgb(0xf0c020)); mDisc(cx + 46 * s, cy - 36 * s, 4 * s, rgb(0xfff0a0));
      break;
    }
    default: logShape(cx, cy, 300 * s, 56 * s, 0x7a4520, 0x4a240c, 0xe2b07a, 0xa86a30, heat, 0); break;      // LOG
  }
}

// ================================================================== what all the screens share
static uint32_t lastAct = 0, toastAt = 0, pokeAt = 0, blowAt = 0, thrownAt = 0, lastFrame = 0;
static char toastT[64] = "";
static void lToast(const char* m) { snprintf(toastT, sizeof(toastT), "%s", m); toastAt = msNow() | 1; uiDirty(); }
static void activity() { lastAct = msNow(); uiDirty(); }
static void header(const char* t, const char* right = nullptr) {
  mText(t, 44, 22, M_FG, MF_HEAD);
  if (right) mText(right, 44, 66, M_DIM, MF_SMALL);
}
static void pill(int x, int y, int w, int h, const char* t, bool on, uint16_t c) {
  if (on) mRound(x, y, w, h, h / 2, c); else mRound(x, y, w, h, h / 2, M_CARD);
  mText(t, x + w / 2, y + (h - mLineH(MF_SMALL)) / 2 + 1, on ? M_BG : M_FG, MF_SMALL, 1);
}
static bool inBox(const Ev& e, int x, int y, int w, int h) { return e.x >= x - 8 && e.x < x + w + 8 && e.y >= y - 8 && e.y < y + h + 8; }
static void drawToast() {
  if (!toastAt || msNow() - toastAt > 1800) return;
  int w = mWidth(toastT, MF_SEMI) + 40, x = 240 - w / 2, y = 244;
  mRound(x, y, w, 44, 22, M_CARD, 30); mText(toastT, 240, y + 9, M_FG, MF_SEMI, 1);
}
static void woodSound(bool fly) {
  if (!lc.fireSnd) return;
  senseQuiet(900);                                     // the microphones hear the speaker: not blowing
  if (fly) { tone(300, 90, 60); tone(900, 160, 40); tone(90, 220, 70); }   // whoosh, then the thud
  snd(SND_CRACKLE);
}
static void woodStep(int d) { lc.wood = (uint8_t)((lc.wood + WOOD_N + d) % WOOD_N); lcSave(); if (lc.sounds) { senseQuiet(400); snd(SND_MOVE); } }
// MATCHES: the left button strikes one, like on the side of a matchbox. It takes the matrix's STRIKES before one can
// catch, then each strike catches with its CATCHES chance (the FIREPLACE page). Lit: /fx?light=1 (the fire starts)
static uint32_t strikeAt = 0, matchAt = 0;
static int strikes = 0;
static void strike() {
  uint32_t now = msNow();
  if (matchAt && now - matchAt < 1600) return;           // one is burning (on its way to the fire)
  if (!strikeAt || now - strikeAt > 1800) strikes = 0;   // a pause: start again
  strikes++; strikeAt = now | 1;
  senseQuiet(700);                                       // the speaker isn't a breath
  if (lc.fireSnd || lc.sounds) { tone(2600, 25, 35); tone(1700, 35, 30); tone(3100, 20, 20); }   // scratch
  burst(150, 330, 6 + strikes * 2, 220);
  bool lit = strikes >= fn.mstrikes && rand() % 100 < fn.mluck * 10;
  if (lit) {
    strikes = 0; matchAt = now | 1;
    if (lc.fireSnd || lc.sounds) { tone(500, 60, 50); tone(1100, 140, 35); }   // fsst: it catches
    burst(240, 300, 20, 300);
    fireSend(fn.matches ? "/fx?light=1" : "/fw?w=0");      // an older matrix: kindling lights it
  }
  uiDirty();
}
struct LScreen : Screen {
  bool fullScreen() override { return true; }
  bool plain() override { return true; }
  bool keepAwake() override { return true; }           // logLoop() turns the screen off (SETTINGS: after how long)
  bool noSwipeBack() override { return true; }
};
void logSettingsOpen();

// ================================================================== the main screen: the wood in your hand
struct LogPage : LScreen {
  bool holding = false; uint32_t holdAt = 0; int hx = 240, hy = 260, hx0 = 0, hy0 = 0;
  float wind = 0; int windTo = 0;                    // the WIND gauge: how hard (0..1, smoothed), where the flames lean
  float fly = 0;                                     // the thrown piece: 0 .. 1 on its way up
  int thrownK = 1;
  const char* name() override { return "LOG"; }
  void enter() override { fireWatch(true); }
  void leave() override { holding = false; }
  void cancel() { if (holding) { holding = false; uiDirty(); } }
  void tick() override {
    uint32_t now = msNow();
    float dt = lastFrame ? (now - lastFrame) / 1000.0f : 0.03f; if (dt > 0.1f) dt = 0.1f;
    lastFrame = now;
    bool anim = sparksTick(dt);
    if (holding) {
      lastAct = now;
      float p = (now - holdAt) / (lc.holdSecs * 1000.0f);
      if (rand() % 3 == 0) {                         // the ring sheds sparks
        float a = -1.5708f + p * 6.2832f;
        spark(hx + cosf(a) * 92, hy + sinf(a) * 92, cosf(a) * 40, sinf(a) * 40 - 60, 0.5f);
      }
      if (p >= 1) {                                  // on the fire!
        holding = false; thrownAt = now; thrownK = lc.wood; fly = 0;
        char path[16]; snprintf(path, sizeof(path), "/fw?w=%d", lc.wood); fireSend(path);
        burst(240, 250, 26, 380);
        woodSound(true);
        // the screen stays on for a moment, then goes off again (the battery)
        lastAct = now - OFF_S[lc.offIdx] * 1000u + 4000;
      }
      anim = true;
    }
    if (thrownAt && now - thrownAt < 1600) anim = true;
    if (pokeAt && now - pokeAt < 900) anim = true;
    if (blowAt && now - blowAt < 600) anim = true;
    if ((strikeAt && now - strikeAt < 2000) || (matchAt && now - matchAt < 2400)) anim = true;
    wind += ((senseBlowing() ? senseBlowStrength() / 100.0f : 0.0f) - wind) * (senseBlowing() ? 0.35f : 0.12f);
    if (senseBlowing()) windTo = senseBlowDir() > 15 ? -1 : senseBlowDir() < -15 ? 1 : 0;   // the flames lean away from d
    if (wind > 0.01f) anim = true;
    if (toastAt && now - toastAt < 1900) anim = true;
    redrawIn(anim ? 30 : 500);
  }
  void draw() override {
    uint32_t now = msNow();
    gfxClearTo(M_BG);
    // the warm glow from below (stronger while holding)
    float hp = holding ? (now - holdAt) / (lc.holdSecs * 1000.0f) : 0;
    for (int i = 0; i < 6; i++) mDisc(240, 560, 220 + i * 40, fireCol(60 + (int)(60 * hp)), 3 + (int)(4 * hp));
    // the fireplace: how it is
    bool hf = lc.via == 0, locked = hf && fn.hf == HF_LOCKED && !(fn.link == FL_OK && !fn.viaHf);
    bool bad = fn.link == FL_FAIL || locked;
    uint16_t dot = fn.link == FL_OK && !locked ? C_GREEN : bad ? M_RED : C_GOLD;
    mDisc(36, 36, 7, dot);
    mText(fn.link == FL_OK && fn.viaHf ? "FIREPLACE · HOME FRONT" : "FIREPLACE", 54, 24, C_WARM, MF_SEMI);
    char line[80];
    if (S.net != NET_UP) snprintf(line, sizeof(line), "no WiFi: SETTINGS > WiFi");
    else if (locked) snprintf(line, sizeof(line), "Home Front: open the matrix there, tap LET LOG-CUBE IN");
    else if (fn.link == FL_FAIL) snprintf(line, sizeof(line), "%s", hf && fn.hfErr[0] ? fn.hfErr : fn.err[0] ? fn.err : "can't find the matrix");
    else if (fn.link != FL_OK) {
      if (hf) snprintf(line, sizeof(line), "%s", fn.hfErr[0] ? fn.hfErr : "linking with Home Front…");
      else snprintf(line, sizeof(line), "looking for %s…", lc.host);
    }
    else if (!fn.at) { if (fn.viaHf) snprintf(line, sizeof(line), "linked: %s", fn.hfName); else snprintf(line, sizeof(line), "found it: %s", fn.ip); }
    else if (fn.unlit) snprintf(line, sizeof(line), "laid and ready · left button: strike a match");
    else if (!fn.lit) snprintf(line, sizeof(line), fn.mneed ? "the fire is out · left button: strike a match" : "the fire is out · hold, or strike a match");
    else {
      char pcs[24];
      snprintf(pcs, sizeof(pcs), fn.wood == 1 ? "1 piece" : "%d pieces", fn.wood);
      if (fn.dying) snprintf(line, sizeof(line), "%d° · going out · %s", fn.heat, pcs);
      else if (fn.left < 0) snprintf(line, sizeof(line), "%d° · kept burning · %s", fn.heat, pcs);
      else snprintf(line, sizeof(line), "%d° · %d min left · %s", fn.heat, fn.left, pcs);
    }
    mFit(line, MF_SMALL, 340);
    mText(line, 54, 52, fn.link == FL_FAIL ? M_RED : C_DIMW, MF_SMALL);
    if (fn.link == FL_OK && fn.at && fn.lit) {
      mRound(54, 78, 300, 6, 3, M_FAINT);
      int w = clampi(fn.fuel * 300 / 160, 0, 300);
      if (w > 4) mRound(54, 78, w, 6, 3, fireCol(200));
    }
    // BLOW: how hard you blow now, which way the flames lean (the matrix bends them that way), and whether it gets there
    if (lc.blow) {
      int y = 104, x0 = 130, x1 = 426, cx = (x0 + x1) / 2;
      mText("BLOW", 54, y - 10, wind > 0.05f ? C_WARM : M_DIM, MF_SMALL);
      bool reach = fn.link == FL_OK && (!fn.viaHf || fn.hfOnline);
      if (wind > 0.05f && !reach)
        mText(S.net != NET_UP ? "no WiFi: it doesn't reach the fire" : "the matrix is offline: it doesn't reach the fire", 240, y + 12, M_RED, MF_SMALL, 1);
      mRound(x0, y - 2, x1 - x0, 4, 2, M_FAINT);
      mRound(cx - 1, y - 7, 3, 14, 1, M_DIM);         // the middle: calm
      if (wind > 0.02f) {
        int len = (int)(wind * (x1 - x0 - 30) / 2);
        uint16_t c = mMix(rgb(0xcfe6ff), C_EMBER, (int)(wind * 255));
        if (windTo >= 0) mRound(cx, y - 3, len, 6, 3, c);
        if (windTo <= 0) mRound(cx - len, y - 3, len, 6, 3, c);
        if (windTo) { int tip = cx + windTo * len; mTri(tip + windTo * 14, y, tip, y - 9, tip, y + 9, c); }
        else { mTri(cx + len + 12, y, cx + len, y - 8, cx + len, y + 8, c); mTri(cx - len - 12, y, cx - len, y - 8, cx - len, y + 8, c); }
      }
    }
    // the gear: SETTINGS
    mCircle(436, 40, 13, 4, M_DIM); mDisc(436, 40, 5, M_BG);
    for (int i = 0; i < 6; i++) { float a = i * 1.0472f; mThick(436 + cosf(a) * 13, 40 + sinf(a) * 13, 436 + cosf(a) * 19, 40 + sinf(a) * 19, 5, M_DIM, 32); }
    // the piece of wood (flying off when thrown)
    float cy = 236, s = 1, heat = hp;
    int k = lc.wood;
    bool lit = matchAt && now - matchAt < 2400, striking = !lit && strikeAt && now - strikeAt < 1500;
    if (lit || striking) {                           // MATCHES: the box, the match scraping along it; lit, it flies to the fire
      float t = lit ? (now - matchAt) / 1000.0f : (now - strikeAt) / 1000.0f;
      if (!lit || t < 0.5f) {                        // the matchbox: a red box, its brown striker along the bottom
        mRound(130, 196, 220, 84, 10, rgb(0x9c2f1c));
        mRound(146, 206, 188, 46, 6, rgb(0xe8d6a8));
        mText("MATCHES", 240, 214, rgb(0x9c2f1c), MF_SEMI, 1);
        mRound(130, 266, 220, 14, 5, rgb(0x5a3a22));
        for (int i = 0; i < 20; i++) mDisc(138 + i * 11, 273, 2, rgb(0x3a2412));
      }
      if (!lit) {                                    // the match, its head scraping right along the striker
        float u = t < 0.15f ? t / 0.15f : 1;
        int hxm = 150 + (int)(170 * u), hym = 288;
        mThick(hxm - 150, hym + 16, hxm - 8, hym + 2, 7, rgb(0xd9b27a), 32);
        mDisc(hxm, hym, 10, rgb(0xb3261a));
        if (t < 0.25f) for (int i = 0; i < 4; i++) mDisc(hxm + 6 + rand() % 24, hym - 6 - rand() % 18, 2 + rand() % 3, fireCol(200 + rand() % 55));
        char c[24];
        if (strikes < fn.mstrikes) snprintf(c, sizeof(c), "STRIKE! %d / %d", strikes, fn.mstrikes);
        else snprintf(c, sizeof(c), "again!");
        mText(c, 240, 330, C_GOLD, MF_TITLE, 1);
        mText("left button: strike the match", 240, 372, C_DIMW, MF_SMALL, 1);
      } else {                                       // lit: a little flame grows, then the match flies off to the fire
        float fly = t < 0.9f ? 0 : (t - 0.9f) / 0.7f;
        if (fly < 1) {
          float mx = 240, my = 300 - 420 * fly * fly, sc = 1 - 0.6f * fly, grow = t < 0.4f ? t / 0.4f : 1;
          mThick(mx, my + 10 * sc, mx, my + 120 * sc, 7 * sc, rgb(0xd9b27a), 32);
          mDisc(mx, my + 6 * sc, 9 * sc, rgb(0x3a1a10));
          for (int i = 0; i < 5; i++) {              // the flame: discs that rise and narrow, flickering
            float fy = my - (6 + i * 11) * sc * grow, r = (22 - i * 4) * sc * grow * (0.9f + 0.1f * sinf(now / 45.0f + i));
            mDisc(mx + sinf(now / 70.0f + i * 1.3f) * 3 * i * sc, fy, r, i < 2 ? fireCol(150 + i * 40) : fireCol(230 + i * 5), 30);
          }
          mDisc(mx, my - 8 * sc * grow, 7 * sc * grow, rgb(0xfff4c0));
        }
        int a = clampi((int)((now - matchAt) * 255 / 400), 0, 255);
        mText(fn.lit || !fn.at ? "IT'S LIT!" : "IT'S LIT! ON THE FIRE", 240, 360, mMix(M_BG, C_GOLD, a), MF_HEAD, 1);
      }
    } else if (thrownAt && now - thrownAt < 1600) {
      float t = (now - thrownAt) / 900.0f;
      if (t < 1) { k = thrownK; cy = 236 - 420 * t * t; s = 1 - 0.55f * t; heat = 1; drawWood(k, 240, cy, s, heat); }
      float a = clampi((int)((now - thrownAt) * 255 / 400), 0, 255);
      mText("ON THE FIRE!", 240, 300, mMix(M_BG, C_GOLD, (int)a), MF_HEAD, 1);
      mText(woodName(thrownK), 240, 346, mMix(M_BG, C_DIMW, (int)a), MF_SEMI, 1);
    } else {
      drawWood(k, 240, cy, s, heat);
      if (!holding) {
        mText(woodName(k), 240, 318, M_FG, MF_TITLE, 1);
        mText(woodAbout(k), 240, 354, C_DIMW, MF_SMALL, 1);
        mText("\xE2\x86\x90", 40, 222, M_DIM, MF_TITLE, 1);   // ← →
        mText("\xE2\x86\x92", 440, 222, M_DIM, MF_TITLE, 1);
        for (int i = 0; i < WOOD_N; i++) mDisc(240 - (WOOD_N - 1) * 9 + i * 18, 390, i == k ? 5 : 3, i == k ? C_WARM : M_FAINT);
        char hint[80];
        snprintf(hint, sizeof(hint), "hold %d s: on the fire  ·  left button: a match", lc.holdSecs);
        mText(hint, 240, 414, C_DIMW, MF_SMALL, 1);
        snprintf(hint, sizeof(hint), "%s%s%s", lc.shake ? "shake: poke" : "", lc.shake && lc.blow ? "  ·  " : "", lc.blow ? "blow into it: the fire flares up" : "");
        mText(hint, 240, 438, M_FAINT, MF_SMALL, 1);
      }
    }
    // the countdown ring round the finger
    if (holding) {
      float p = hp > 1 ? 1 : hp;
      int left = (int)ceilf(lc.holdSecs * (1 - p));
      mDisc(hx, hy, 90 * (0.3f + 0.7f * p), fireCol(90 + (int)(80 * p)), 8 + (int)(10 * p));   // the glow fills up
      mCircle(hx, hy, 92, 10, M_FAINT, 20);
      int n = (int)(96 * (1 - p));                   // what is left of the ring, burning down clockwise
      for (int i = 0; i < n; i++) {
        float a = -1.5708f + 6.2832f * (p + (1 - p) * i / 96.0f);
        float fl = 5 + 2.5f * sinf(now / 60.0f + i * 1.7f);
        mDisc(hx + cosf(a) * 92, hy + sinf(a) * 92, fl, fireCol(150 + (i * 105) / 96), 30);
      }
      float a = -1.5708f + 6.2832f * p;              // its burning tip
      mDisc(hx + cosf(a) * 92, hy + sinf(a) * 92, 11, fireCol(255));
      char t[8]; snprintf(t, sizeof(t), "%d", left);
      int ty = hy - 186 < 90 ? hy + 108 : hy - 186;
      mText(t, hx, ty, C_GOLD, MF_VOL, 1);
    }
    sparksDraw();
    if (pokeAt && now - pokeAt < 900) {              // POKE!
      int a = 255 - (int)((now - pokeAt) * 255 / 900);
      mText("POKE!", 240, 140, mMix(M_BG, C_GOLD, a), MF_HEAD, 1);
    }
    if (blowAt && now - blowAt < 600) {              // blowing: wind from that side; soft = the embers glow
      int a = 255 - (int)((now - blowAt) * 255 / 600), st = senseBlowStrength(), dr = senseBlowDir();
      int sgn = dr < -15 ? 1 : dr > 15 ? -1 : 0;     // from the left: it blows to the right
      int n = 2 + st / 20;
      for (int i = 0; i < n; i++) {
        float y = 130 + i * 260 / n + sinf(now / 90.0f + i) * 8;
        int sp = 1 + st / 30, x0 = sgn >= 0 ? (int)((now * sp / 2 + i * 97) % 480) : 480 - (int)((now * sp / 2 + i * 97) % 480);
        int len = 40 + st;
        mThick(x0 - len * (sgn >= 0 ? 1 : -1), y, x0, y - 6, 3, mMix(M_BG, rgb(0xcfe6ff), a), 24);
      }
      const char* w = st < 35 ? "the embers glow" : st < 70 ? "WHOOSH" : "WHOOOSH!";
      mText(w, 240, 140, mMix(M_BG, st < 35 ? C_EMBER : rgb(0xcfe6ff), a), st < 35 ? MF_TITLE : MF_HEAD, 1);
    }
    drawToast();
  }
  bool ev(const Ev& e) override {
    activity();
    if (e.t == EV_DOWN) {
      if (thrownAt && msNow() - thrownAt < 900) return true;
      if (e.y < 90 || ((e.x < 80 || e.x > 400) && e.y > 170 && e.y < 290)) return true;   // the gear, the arrows: taps
      holding = true; holdAt = msNow(); hx = hx0 = clampi(e.x, 100, 380); hy = hy0 = clampi(e.y, 110, 380);
      if (lc.sounds) { senseQuiet(300); snd(SND_KEY); }
      return true;
    }
    if (e.t == EV_MOVE && holding) {
      if (abs(e.x - hx0) > 40 || abs(e.y - hy0) > 40) cancel();   // a swipe, not a hold
      else { hx = clampi(e.x, 100, 380); hy = clampi(e.y, 110, 380); }
      return true;
    }
    if (e.t == EV_UP) { cancel(); return true; }
    if (e.t == EV_SWIPE) {
      cancel();
      if (e.dir == SW_LEFT) woodStep(1);
      else if (e.dir == SW_RIGHT) woodStep(-1);
      else if (e.dir == SW_DOWN) logSettingsOpen();
      return true;
    }
    if (e.t == EV_TAP) {
      cancel();
      if (inBox(e, 410, 14, 52, 52)) { logSettingsOpen(); return true; }
      if (e.y > 170 && e.y < 290 && e.x < 80) woodStep(-1);
      else if (e.y > 170 && e.y < 290 && e.x > 400) woodStep(1);
      return true;
    }
    return true;                                     // EV_LONG: still holding
  }
};
static LogPage* page = nullptr;

// ================================================================== WiFi (on the cube itself)
struct WifiPage : LScreen {
  WifiNet nets[16]; int nn = -1, mode = 0; uint32_t joinAt = 0, scanAt = 0; char joining[33] = "", fail[64] = "";
  const char* name() override { return "LWIFI"; }
  void enter() override { scan(); }
  void leave() override { netHold = false; }
  void scan() {
    netHold = true; mode = 0;
    if (cfg.offline) { cfg.offline = 0; cfgSave(); netOffline(false); }
    if (!cfg.wifiOn || S.net == NET_OFF) { cfg.wifiOn = 1; cfgSave(); netWifi(true); }
    if (S.net != NET_UP) netStopTrying();
    nn = -1; scanAt = msNow(); netScan(); uiDirty();
  }
  void pick(int i) {
    if (i < 0 || i >= nn) return;
    std::string ss = nets[i].ssid; bool saved = nets[i].saved;
    auto join = [this](const std::string& s, const char* p) { netHold = true; snprintf(joining, sizeof(joining), "%s", s.c_str()); fail[0] = 0; netJoin(s.c_str(), p); mode = 1; joinAt = msNow(); uiDirty(); };
    if (nets[i].open) { join(ss, ""); return; }
    kbOpen(saved ? "PASSWORD (EMPTY = THE SAVED ONE)" : "PASSWORD", "", 63, [join, ss, saved](const char* p) {
      if (!p[0] && !saved) return;
      join(ss, p[0] ? p : nullptr);
    }, false);
  }
  void tick() override {
    uint32_t now = msNow();
    lastAct = now;
    if (mode == 1) {
      if (S.net == NET_UP && !strcmp(S.ssid, joining)) { netHold = false; mode = 0; lToast("Connected"); fireRelookup(); uiBack(); return; }
      if (S.net == NET_FAIL || S.net == NET_NOSAVED || now - joinAt > 25000 || (netReason()[0] && now - joinAt > 7000)) {
        snprintf(fail, sizeof(fail), "%s: %s", joining, netReason()[0] ? netReason() : "couldn't connect"); netStopTrying(); scan();
      }
    } else if (nn < 0) {
      int k = netScanResults(nets, 16);
      if (k >= 0) {
        nn = k;
        for (int a = 0; a < nn; a++) for (int b = a + 1; b < nn; b++)
          if ((nets[b].saved && !nets[a].saved) || (nets[b].saved == nets[a].saved && nets[b].rssi > nets[a].rssi)) std::swap(nets[a], nets[b]);
        uiDirty();
      } else if (now - scanAt > 12000) scan();
    }
    redrawIn(250);
  }
  void draw() override {
    gfxClearTo(M_BG);
    header("WiFi", S.net == NET_UP ? S.ssid : "the same WiFi as the LED matrix");
    pill(340, 26, 96, 38, "Done", true, C_WARM);
    if (mode == 1) {
      char t[64]; snprintf(t, sizeof(t), "Connecting to %s", joining); mFit(t, MF_SEMI, 400);
      mText(t, 240, 220, M_FG, MF_SEMI, 1);
      int k = (msNow() / 250) % 8; for (int i = 0; i < 8; i++) mDisc(184 + i * 16, 270, 4, i == k ? C_WARM : M_FAINT);
      return;
    }
    if (fail[0]) { char f[64]; snprintf(f, sizeof(f), "%s", fail); mFit(f, MF_SMALL, 400); mText(f, 44, 92, M_RED, MF_SMALL); }
    if (nn < 0) { mText("Looking for WiFi…", 240, 230, M_DIM, MF_SEMI, 1); return; }
    if (!nn) mText("No WiFi found", 240, 230, M_DIM, MF_SEMI, 1);
    for (int i = 0; i < nn && i < 5; i++) {
      int y = 120 + i * 56;
      char s[40]; snprintf(s, sizeof(s), "%s", nets[i].ssid); mFit(s, MF_SEMI, 290);
      mText(s, 44, y + 12, M_FG, MF_SEMI);
      if (nets[i].saved) mText("saved", 44 + mWidth(s, MF_SEMI) + 10, y + 16, M_DIM, MF_SMALL);
      int bars = nets[i].rssi > -55 ? 4 : nets[i].rssi > -67 ? 3 : nets[i].rssi > -78 ? 2 : 1;
      for (int b = 0; b < 4; b++) mRound(398 + b * 9, y + 36 - (6 + b * 5), 6, 6 + b * 5, 2, b < bars ? M_FG : M_FAINT);
      if (!nets[i].open) mText("•", 380, y + 12, M_DIM, MF_SEMI, 1);
      hline(44, y + 55, 392, M_FAINT);
    }
    pill(170, 416, 140, 40, "Scan again", false, C_WARM);
  }
  bool ev(const Ev& e) override {
    activity();
    if (e.t == EV_SWIPE && e.dir == SW_RIGHT) { uiBack(); return true; }
    if (e.t != EV_TAP) return true;
    if (inBox(e, 340, 26, 96, 38)) { uiBack(); return true; }
    if (mode == 1) return true;
    if (inBox(e, 170, 416, 140, 40)) { fail[0] = 0; scan(); return true; }
    if (e.y >= 120 && e.y < 120 + 5 * 56) pick((e.y - 120) / 56);
    return true;
  }
};

// ================================================================== SETTINGS
enum { R_VIA, R_STATUS, R_HFCODE, R_HFPW, R_HOST, R_HOLD, R_SHAKE, R_BLOW, R_SWAP, R_FIRESND, R_VOL, R_WAKE, R_OFF, R_LIGHT, R_SOUND,
       R_BRIGHT, R_WIFI, R_BIOS, R_POWER, R_ABOUT, N_ROWS };
static const char* const ROW_NAME[N_ROWS] = {"Fireplace via", "Status", "Home Front code", "Home Front password",
  "Matrix at home", "Hold time", "Shake to poke", "Blow sensitivity", "Flames bend",
  "Fire sounds", "Volume", "Wake with", "Screen off after", "Light up when used", "Button sounds", "Brightness", "WiFi",
  "Firmware menu", "Turn off", "LOG-CUBE"};
static const char* const FIRESND[4] = {"Off", "Effects", "Crackle · screen on", "Crackle · always"};
static const char* const SENS[6] = {"Off", "1 · hard", "2", "3", "4", "5 · soft"};
struct SettingsPage : LScreen {
  float top = 0; int lastY = 0; bool drag = false, moved = false;
  static const int Y0 = 88, Y1 = 474, RH = 56;
  const char* name() override { return "LSETUP"; }
  void val(int r, char* o) {
    o[0] = 0;
    switch (r) {
      case R_VIA: snprintf(o, 24, "%s", lc.via ? "WiFi at home" : "Home Front"); break;
      case R_STATUS:
        if (lc.via == 0 && fn.hf == HF_UP) snprintf(o, 48, fn.hfOnline ? "%s · linked" : "%s · offline", fn.hfName);
        else if (lc.via == 0 && fn.hf == HF_LOCKED) snprintf(o, 48, "waits: LET LOG-CUBE IN");
        else if (fn.link == FL_OK && !fn.viaHf) snprintf(o, 48, "at home: %s", fn.ip);
        else if (lc.via == 0) snprintf(o, 48, "%s", fn.hf == HF_FAIL ? "not linked" : "linking…");
        else snprintf(o, 48, "%s", fn.link == FL_FAIL ? "not found" : "looking…");
        break;
      case R_HFCODE: snprintf(o, 16, "%s", lc.hfHome[0] ? lc.hfHome : "none"); break;
      case R_HFPW: snprintf(o, 24, "%s", fn.hf == HF_LOCKED ? "type it · or let in" : lc.hfKey[0] ? "kept" : "not needed"); break;
      case R_HOST: snprintf(o, 40, "%s", lc.host); break;
      case R_HOLD: snprintf(o, 16, "%d s", lc.holdSecs); break;
      case R_SHAKE: snprintf(o, 16, "%s", SENS[lc.shake]); break;
      case R_BLOW: snprintf(o, 16, "%s", SENS[lc.blow]); break;
      case R_SWAP: snprintf(o, 24, "%s", lc.leanAway ? "Away from the mic" : "Toward the mic"); break;
      case R_FIRESND: snprintf(o, 24, "%s", FIRESND[lc.fireSnd & 3]); break;
      case R_VOL: snprintf(o, 16, "%d %%", cfg.vol); break;
      case R_WAKE: snprintf(o, 16, "%s", lc.dtap ? "Double tap" : "One tap"); break;
      case R_OFF: snprintf(o, 16, "%d s", OFF_S[lc.offIdx]); break;
      case R_LIGHT: snprintf(o, 16, "%s", lc.lightUp ? "On" : "Off"); break;
      case R_SOUND: snprintf(o, 16, "%s", lc.sounds ? "On" : "Off"); break;
      case R_BRIGHT: snprintf(o, 16, "%d %%", cfg.bright); break;
      case R_WIFI: snprintf(o, 40, "%s", S.net == NET_UP ? S.ssid : "not connected"); break;
      case R_BIOS: snprintf(o, 16, "ERROR-BIOS"); break;
      case R_ABOUT: snprintf(o, 24, "%s", CUBE_VERSION); break;
    }
  }
  void change(int r, int d) {
    switch (r) {
      case R_VIA: lc.via ^= 1; lcSave(); fireHfRelink(); fireRelookup(); return;
      case R_HFCODE:
        kbOpen("HOME FRONT CODE (EMPTY: NONE)", lc.hfHome, 12, [](const char* s) {
          char c[13]; int k = 0;
          for (; *s && k < 12; s++) if (isalnum((unsigned char)*s)) c[k++] = (char)toupper((unsigned char)*s);
          c[k] = 0;
          snprintf(lc.hfHome, sizeof(lc.hfHome), "%s", c); lc.hfId[0] = 0; lc.hfKey[0] = 0; lcSave(); fireHfRelink();
        });
        return;
      case R_HFPW:
        kbOpen("THE MATRIX'S HOME FRONT PASSWORD", "", 63, [](const char* s) {
          if (s[0]) { fireHfPassword(s); lToast("Linking with Home Front"); }
        }, true);
        return;
      case R_HOST:
        kbOpen("THE MATRIX (NAME.local OR IP)", lc.host, 39, [](const char* s) { if (s[0]) { snprintf(lc.host, sizeof(lc.host), "%s", s); lcSave(); fireRelookup(); } });
        return;
      case R_STATUS: fireHfRelink(); fireRelookup(); lToast(lc.via ? "Looking again" : "Linking again"); return;
      case R_HOLD: lc.holdSecs = (uint8_t)clampi(lc.holdSecs + (d ? d : 1), 2, 10); if (!d && lc.holdSecs == 10) lc.holdSecs = 2; break;
      case R_SHAKE: lc.shake = (uint8_t)((lc.shake + (d < 0 ? 5 : 1)) % 6); break;
      case R_BLOW: lc.blow = (uint8_t)((lc.blow + (d < 0 ? 5 : 1)) % 6); break;
      case R_SWAP: lc.leanAway ^= 1; break;
      case R_FIRESND: lc.fireSnd = (uint8_t)((lc.fireSnd + (d < 0 ? 3 : 1)) % 4); if (lc.fireSnd) snd(SND_CRACKLE); break;
      case R_VOL: cfg.vol = (uint8_t)clampi(cfg.vol + (d < 0 ? -10 : 10), 0, 100); if (!d && cfg.vol == 100) cfg.vol = 0; cfgSave(); senseQuiet(400); snd(SND_CRACKLE); break;
      case R_WAKE: lc.dtap ^= 1; break;
      case R_OFF: lc.offIdx = (uint8_t)((lc.offIdx + (d < 0 ? 4 : 1)) % 5); break;
      case R_LIGHT: lc.lightUp ^= 1; break;
      case R_SOUND: lc.sounds ^= 1; break;
      case R_BRIGHT: cfg.bright = (uint8_t)clampi(cfg.bright + (d < 0 ? -10 : 10), 10, 100); if (!d && cfg.bright == 100) cfg.bright = 10; cfgSave(); break;
      case R_WIFI: uiOpen(new WifiPage()); return;
      case R_BIOS: if (!biosMenu()) lToast("No ERROR-BIOS on this cube"); return;
      case R_POWER: lcFlush(true); sysPowerOff(); return;
      default: return;
    }
    lcSave();
  }
  void tick() override { lastAct = msNow(); redrawIn(r_meter() ? 50 : 300); }
  bool r_meter() { int a = (int)(top / RH); return a <= R_SWAP && a + 7 >= R_SHAKE; }
  float maxTop() { float m = N_ROWS * RH - (Y1 - Y0); return m > 0 ? m : 0; }
  void draw() override {
    gfxClearTo(M_BG);
    for (int r = 0; r < N_ROWS; r++) {
      int y = Y0 + r * RH - (int)top;
      if (y < Y0 - 24 || y > Y1) continue;              // a row half under the title: not at all
      mText(ROW_NAME[r], 44, y + 10, r == R_ABOUT ? M_DIM : M_FG, MF_SEMI);
      char v[64]; val(r, v);
      bool red = (r == R_STATUS && fn.link != FL_OK && !(lc.via == 0 && fn.hf == HF_UP && fn.hfOnline)) || (r == R_HFPW && fn.hf == HF_LOCKED);
      if (v[0]) { mFit(v, MF_BODY, 200); mText(v, 436, y + 12, red ? M_RED : C_WARM, MF_BODY, 2); }
      if (r == R_SHAKE || r == R_BLOW) {             // try it: the meter, and where it starts to count
        bool sh = r == R_SHAKE;
        int lvl = sh ? clampi((int)(senseJolt() * 100 / 20), 0, 100) : senseMicLevel();
        int gate = sh ? clampi((int)(senseShakeGate() * 100 / 20), 0, 100) : senseMicGate();
        bool on = sh ? false : senseBlowing();
        mRound(44, y + 40, 392, 6, 3, M_FAINT);
        if (lvl) mRound(44, y + 40, 392 * lvl / 100, 6, 3, on || lvl >= gate ? C_EMBER : M_DIM);
        if ((sh ? lc.shake : lc.blow)) mRound(44 + 392 * gate / 100 - 2, y + 34, 4, 18, 2, C_GOLD);
      } else if (r == R_SWAP) {                       // where the breath comes from: blow at one side to see it
        mRound(44, y + 42, 392, 4, 2, M_FAINT);
        if (senseBlowing()) mDisc(240 + senseBlowDir() * 190 / 100, y + 44, 7, C_EMBER);
        mText("L", 36, y + 34, M_DIM, MF_SMALL, 2); mText("R", 444, y + 34, M_DIM, MF_SMALL, 0);
      } else hline(44, y + RH - 1, 392, M_FAINT);
    }
    if (maxTop() > 0) {                              // where in the list
      float vh = (float)(Y1 - Y0), total = N_ROWS * RH, hh = vh * vh / total, hy = Y0 + (vh - hh) * top / maxTop();
      mRound(462, (int)hy, 5, (int)hh, 2, M_FAINT);
    }
    mRound(0, 0, SCR_W, Y0 - 4, 0, M_BG);             // the rows slide under the title
    header("Settings", "LOG-CUBE · the LED matrix's fireplace");
    pill(340, 26, 96, 38, "Done", true, C_WARM);
    drawToast();
  }
  bool ev(const Ev& e) override {
    activity();
    if (e.t == EV_SWIPE && (e.dir == SW_RIGHT || (e.dir == SW_UP && top <= 0 && !moved))) { uiBack(); return true; }
    if (e.t == EV_DOWN) { drag = true; moved = false; lastY = e.y; return true; }
    if (e.t == EV_MOVE && drag) {
      if (abs(e.y - e.y0) > 10) moved = true;
      top -= e.y - lastY; lastY = e.y;
      if (top < 0) top = 0; if (top > maxTop()) top = maxTop();
      uiDirty(); return true;
    }
    if (e.t == EV_UP) { drag = false; return true; }
    if (e.t != EV_TAP || moved) return true;
    if (inBox(e, 340, 26, 96, 38)) { uiBack(); return true; }
    if (e.y < Y0) return true;
    int r = (int)((e.y - Y0 + top) / RH);
    if (r < 0 || r >= N_ROWS) return true;
    int d = e.x < 240 ? -1 : e.x > 330 ? 1 : 0;
    if (r == R_HOST || r == R_HFCODE || r == R_HFPW || r == R_WIFI || r == R_BIOS || r == R_POWER || r == R_STATUS) d = 0;
    change(r, d);
    uiDirty();
    return true;
  }
};
void logSettingsOpen() { uiWake(); activity(); uiOpen(new SettingsPage()); }

// ================================================================== the buttons, the dark screen
struct Btn { bool down = false; uint32_t at = 0; };
static Btn bs[2];
static bool pwrPending = false; static uint32_t pwrAt = 0;
static bool hook(int id, bool down) {
  uint32_t now = msNow();
  if (id == 2) {                                         // the power chip tells a press when it's let go
    if (pwrPending && now - pwrAt < 450) { pwrPending = false; logSettingsOpen(); }
    else { pwrPending = true; pwrAt = now; }
    return true;
  }
  if (id < 0 || id > 1) return false;
  if (cfg.btnSwap) id ^= 1;
  Btn& b = bs[id];
  if (down && !b.down) { b.down = true; b.at = now; }
  else if (!down && b.down) {
    b.down = false;
    if (id == 0) {                                       // the left button: strike a match (also with the screen off)
      if (!uiAwake()) uiWake();
      activity();
      for (int i = 0; i < 6 && uiCurrent() && uiCurrent() != page; i++) uiBack();
      strike();
      return true;
    }
    if (!uiAwake()) { uiWake(); activity(); return true; }
    activity();
    if (uiCurrent() == page) woodStep(1);                // the right one: the next piece of wood (swipe: either way)
  }
  return true;
}
static uint32_t tapAt = 0; static int tapX = 0, tapY = 0;
static bool sleepTouch(int x, int y) {                   // a touch on the dark screen: a double tap wakes it
  uint32_t now = msNow();
  if (!lc.dtap) { lastAct = now; return true; }
  bool two = tapAt && now - tapAt < 500 && abs(x - tapX) < 120 && abs(y - tapY) < 120;
  tapAt = two ? 0 : now; tapX = x; tapY = y;
  if (two) lastAct = now;
  return two;
}

// ================================================================== start, loop
Screen* logStart() {
  cfg.tapWake = 0;                                       // the dark screen: sleepTouch decides (one or two taps)
  cfg.aodWifi = 0;                                       // WiFi as normal with the screen off: pokes and breaths go at once
  cfg.link = 0;                                          // no error.blue/cube control page: Home Front's link to the
  cfg.online = 0;                                        //   fireplace is the one TLS connection kept open (RAM, battery)
  uiSleepTouch = sleepTouch;
  btnHook = hook;
  lastAct = msNow();
  page = new LogPage();
  return page;
}
void logLoop() {
  static bool started = false; static uint32_t shakesSeen = 0, blowSent = 0; static bool wasAwake = true;
  uint32_t now = msNow();
  if (!started) {
    started = true;
    lcLoad();
    senseBegin();
    fireBegin();
    shakesSeen = senseShakes();
    lastAct = now;
    if (S.net == NET_NOSAVED) uiOpen(new WifiPage());    // the first start: WiFi first
    uiDirty();
  }
  if (pwrPending && now - pwrAt > 450) {                 // PWR once: the screen on / off
    pwrPending = false;
    if (uiAwake()) uiSleep(); else { uiWake(); activity(); }
  }
  senseTick(now);
  if (senseShakes() != shakesSeen) {                     // SHAKE: poke the fire
    shakesSeen = senseShakes();
    fireSend("/fx?poke=1");
    pokeAt = now | 1;
    if (uiAwake()) { burst(240, 470, 20, 420); uiDirty(); }
    if (lc.fireSnd && (uiAwake() || lc.fireSnd == 3)) { snd(SND_CRACKLE); snd(SND_CRACKLE); }   // high crackles: not blowing
    else if (lc.lightUp) { uiWake(); lastAct = now - OFF_S[lc.offIdx] * 1000u + 2500; }
  }
  if (senseBlowing() && now - blowSent > 250) {          // BLOW: how hard, and from which side
    blowSent = now;
    char path[40];
    snprintf(path, sizeof(path), "/fx?blow=1&s=%d&d=%d", senseBlowStrength(), senseBlowDir());
    fireSend(path);
    blowAt = now | 1;
    if (uiAwake()) uiDirty();
    else if (lc.lightUp) { uiWake(); lastAct = now - OFF_S[lc.offIdx] * 1000u + 2500; }
  }
  if (uiAwake() != wasAwake) {                           // woke up (or went off): the fireplace is only asked while the screen shows it
    wasAwake = uiAwake();
    fireWatch(wasAwake);
    if (wasAwake) { lastAct = now; uiDirty(); }
  }
  // the screen goes off by itself (not while a finger holds the wood, nor with the keyboard open)
  bool holding = page && page->holding;
  if (uiAwake() && !holding && !kbIsOpen() && now - lastAct > OFF_S[lc.offIdx] * 1000u) {
    for (int i = 0; i < 6 && uiCurrent() != page && uiCurrent(); i++) uiBack();
    uiSleep();
  }
  // the crackling fire on the cube (FIRE SOUNDS): while it burns on the matrix, livelier with more wood on it
  static uint32_t crackAt = 0;
  bool crackle = lc.fireSnd >= 2 && fn.link == FL_OK && fn.at && fn.lit && (uiAwake() || lc.fireSnd == 3);
  if (crackle && (int32_t)(now - crackAt) >= 0) {
    float f = fn.fuel / 100.0f; if (f > 1.4f) f = 1.4f; if (f < 0.15f) f = 0.15f;
    snd(SND_CRACKLE);                                    // short and high: the microphones don't take it for blowing
    if (rand() % 14 == 0) { tone(1800 + rand() % 1500, 12, 70); }   // a pop
    crackAt = now + (uint32_t)((150 + rand() % 650) / f);
  }
  lcFlush();
}
