// MP3.EXE 1.9: six visualizers that look like the real thing (see views.h for the list).
//  VU METERS     two big analogue meters: a backlit face, the printed dB and % scales, needles with weight and
//                overshoot (and their shadows), peak lamps, the song below on a brushed panel
//  SPECTRUM      a 24-band hi-fi LED analyzer: segments with the dim unlit ones showing, falling peaks, Hz and dB scales
//  OSCILLOSCOPE  a CRT with graticule: the waveform held still by the trigger, the phosphor's afterglow, knobs,
//                the frequency read from the wave
//  REEL TO REEL  an open-reel deck from above: metal reels with cut-outs, the tape moving from one to the other (the
//                emptier reel turns faster), tape path over the heads, a rolling counter
//  SPEAKER       a woofer and a tweeter, shaded: the cone pumps with the bass, the dome shivers with the treble
//  SPECTROGRAM   the sound's frequencies scrolling by over the last 8 seconds, with Hz and time scales
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "battery.h"
#include "font.h"
#include "gfx.h"
#include "views.h"

using namespace gfx;

#ifdef ARDUINO
#include <esp_heap_caps.h>
static void* bigAlloc(size_t n) {
  void* p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM);
  return p ? p : malloc(n);
}
#else
static void* bigAlloc(size_t n) { return malloc(n); }
#endif

static const float DEG = 0.0174533f;
static inline float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static inline uint32_t hash2(int x, int y) {
  uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}
static inline float rnd01(int x, int y) { return (hash2(x, y) & 0xFFFF) / 65535.0f; }
static float prog(const Song& s) { return s.duration > 0 ? clamp01(s.elapsed / s.duration) : 0; }
static bool running(const Song& s) { return s.playing && !s.paused; }

static inline void dpx(int x, int y, float v) { px(x, y, dith(x, y, v)); }
static void disc(float cx, float cy, float r, float v) {
  for (int y = (int)(cy - r - 1); y <= (int)(cy + r + 1); y++)
    for (int x = (int)(cx - r - 1); x <= (int)(cx + r + 1); x++) {
      float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
      if (dx * dx + dy * dy <= r * r) dpx(x, y, v);
    }
}
static void ringLine(float cx, float cy, float r, bool lit) {
  int n = (int)(r * 6.3f) + 8;
  for (int i = 0; i < n; i++) {
    float a = i * 6.2832f / n;
    px((int)lroundf(cx + cosf(a) * r), (int)lroundf(cy + sinf(a) * r), lit);
  }
}
static void screw(int cx, int cy, int r, float ang) {
  disc(cx + 0.5f, cy + 0.5f, r + 1.0f, 0.08f);
  disc(cx + 0.5f, cy + 0.5f, (float)r, 0.62f);
  for (int y = cy - r; y <= cy + r; y++)
    for (int x = cx - r; x <= cx + r; x++) {
      int dx = x - cx, dy = y - cy;
      if (dx * dx + dy * dy <= r * r && dx + dy < -r / 2) px(x, y, true);
    }
  float c = cosf(ang), s = sinf(ang);
  for (int k = -r + 1; k <= r - 1; k++) {
    px(cx + (int)lroundf(c * k), cy + (int)lroundf(s * k), false);
    px(cx + (int)lroundf(-s * k), cy + (int)lroundf(c * k), false);
  }
}
static void textC(int cx, int y, const char* s, bool lit) { textSmall(cx - (int)strlen(s) * 4, y, s, lit); }
static void textR(int xr, int y, const char* s, bool lit) { textSmall(xr - (int)strlen(s) * 8, y, s, lit); }

// UTF-8 -> plain upper-case ASCII for the 8x8 font (accents dropped)
static void ascii(const char* in, char* out, int cap) {
  int o = 0;
  const char* p = in;
  while (o < cap - 1) {
    uint32_t c = utf8Next(p);
    if (!c) break;
    char ch = '?';
    if (c < 0x80) ch = (char)c;
    else if (c >= 0xC0 && c <= 0xFF) ch = "AAAAAAACEEEEIIIIDNOOOOOXOUUUUYTSAAAAAAACEEEEIIIIDNOOOOO/OUUUUYTY"[c - 0xC0];
    else if (c >= 0x100 && c <= 0x17F) ch = "AAAAAACCCCCCCCDDDDEEEEEEEEEEGGGGGGGGHHHHIIIIIIIIIIJJJJKKKLLLLLLLLLLNNNNNNNNNOOOOOORRRRRRSSSSSSSSTTTTTTUUUUUUUUUUUUWWYYYZZZZZZS"[c - 0x100];
    else if (c == 0x2018 || c == 0x2019) ch = '\'';
    else if (c == 0x2013 || c == 0x2014) ch = '-';
    if (ch >= 'a' && ch <= 'z') ch -= 32;
    out[o++] = ch;
  }
  out[o] = 0;
}
static void timeStr(char* o, int n, float s) {
  if (s < 0) s = 0;
  int t = (int)s;
  if (t >= 3600) snprintf(o, n, "%d:%02d:%02d", t / 3600, t / 60 % 60, t % 60);
  else snprintf(o, n, "%d:%02d", t / 60, t % 60);
}
static void songText(const Song& s, char* out, int cap) {
  char ti[120], ar[80];
  ascii(s.title[0] ? s.title : s.card, ti, sizeof ti);
  ascii(s.artist, ar, sizeof ar);
  out[0] = 0;
  strncat(out, ti, cap - 1);
  if (ar[0] && (int)strlen(out) + 3 < cap) { strcat(out, " - "); strncat(out, ar, cap - 1 - strlen(out)); }
}
static void cut(char* s, int maxChars) {
  if ((int)strlen(s) > maxChars && maxChars > 3) { s[maxChars - 3] = '.'; s[maxChars - 2] = '.'; s[maxChars - 1] = '.'; s[maxChars] = 0; }
}

// a drawn background kept between frames (it is redrawn when its key changes)
struct Bg {
  uint8_t* buf = nullptr;
  uint32_t key = 0xFFFFFFFF;
};
static bool bgRestore(Bg& b, uint32_t key) {
  if (!b.buf) b.buf = (uint8_t*)bigAlloc(sizeof fb);
  if (!b.buf || b.key != key) return false;
  memcpy(fb, b.buf, sizeof fb);
  return true;
}
static void bgStore(Bg& b, uint32_t key) {
  if (!b.buf) return;
  memcpy(b.buf, fb, sizeof fb);
  b.key = key;
}

// a spring with a little overshoot: pos follows target like a meter needle or a speaker cone
static void spring(float& pos, float& vel, float target, float dt, float k, float damp) {
  int steps = (int)(dt / 0.004f) + 1;
  float h = dt / steps;
  for (int i = 0; i < steps; i++) {
    vel += (k * (target - pos) - damp * vel) * h;
    pos += vel * h;
  }
}

// brushed metal: light streaks along x (v = mean grey)
static void brushed(int x0, int y0, int w, int h, float v, float streak) {
  for (int y = y0; y < y0 + h; y++) {
    float row = v + streak * (rnd01(7, y) - 0.5f);
    for (int x = x0; x < x0 + w; x++) dpx(x, y, row + 0.12f * (rnd01(x >> 3, y) - 0.5f));
  }
}

// ================================================================ VU METERS

static const int VM_W = 176, VM_H = 128, VM_Y = 24;
static const int VM_X[2] = {16, 208};
static const float VM_R = 116;  // the scale's radius
static float vmPos[2] = {0, 0}, vmVel[2] = {0, 0}, vmPeakT[2] = {0, 0};
static Bg vmBg;

static float vuFrac(float db) { return powf(10.0f, db / 20.0f) / powf(10.0f, 3.0f / 20.0f); }  // the needle follows the voltage
static void vmPivot(int m, float& cx, float& py) { cx = VM_X[m] + VM_W / 2.0f; py = VM_Y + VM_H + 26.0f; }
static void vmPoint(int m, float frac, float r, float& x, float& y) {
  float cx, py;
  vmPivot(m, cx, py);
  float a = (-36 + 72 * frac) * DEG;
  x = cx + sinf(a) * r;
  y = py - cosf(a) * r;
}
static bool inFace(int m, int x, int y) { return x > VM_X[m] && x < VM_X[m] + VM_W - 1 && y > VM_Y && y < VM_Y + VM_H - 1; }

static void vmFace(int m) {
  const int x0 = VM_X[m], y0 = VM_Y, w = VM_W, h = VM_H;
  // a moulded bezel: dark, lit on its top/left outer edge and its bottom/right inner edge
  for (int y = y0 - 9; y < y0 + h + 9; y++)
    for (int x = x0 - 9; x < x0 + w + 9; x++) px(x, y, dith(x, y, 0.16f));
  for (int k = 0; k < 2; k++) {
    line(x0 - 9 + k, y0 - 9 + k, x0 + w + 8 - k, y0 - 9 + k, true);
    line(x0 - 9 + k, y0 - 9 + k, x0 - 9 + k, y0 + h + 8 - k, true);
  }
  line(x0 - 2, y0 + h + 1, x0 + w + 1, y0 + h + 1, true);
  line(x0 + w + 1, y0 - 2, x0 + w + 1, y0 + h + 1, true);
  rect(x0 - 1, y0 - 1, w + 2, h + 2, false);
  // the face, lit from behind: brightest in the middle
  const float fcx = x0 + w / 2.0f, fcy = y0 + h * 0.55f;
  for (int y = y0; y < y0 + h; y++)
    for (int x = x0; x < x0 + w; x++) {
      float dx = (x - fcx) / (w * 0.62f), dy = (y - fcy) / (h * 0.8f);
      dpx(x, y, 0.97f - 0.34f * (dx * dx + dy * dy));
    }
  // the dB scale: an arc, the red part (0 .. +3) as a thick band, ticks and figures
  for (float f = 0; f <= 1.0001f; f += 0.002f) {
    float x, y;
    vmPoint(m, f, VM_R, x, y);
    px((int)x, (int)y, false);
    if (f >= vuFrac(0)) for (float r = VM_R + 1; r < VM_R + 7; r += 0.7f) { vmPoint(m, f, r, x, y); px((int)x, (int)y, false); }
  }
  static const float DB[] = {-20, -10, -7, -5, -4, -3, -2, -1, 0, 1, 2, 3};
  static const char* const LB[] = {"20", "10", "7", "5", "", "3", "", "", "0", "", "", "3"};  // (the rest: ticks only)
  for (int i = 0; i < 12; i++) {
    float f = vuFrac(DB[i]), len = (LB[i][0] || DB[i] > 0) ? 10 : 6, x, y;
    for (float r = VM_R - 1; r < VM_R + len; r += 0.6f) {
      vmPoint(m, f, r, x, y);
      px((int)x, (int)y, false);
      px((int)x + 1, (int)y, false);
    }
    if (LB[i][0]) {
      vmPoint(m, f, VM_R + 20, x, y);
      textC((int)x + 1, (int)y - 5, LB[i], false);
    }
  }
  float x, y;
  vmPoint(m, 0.0f, VM_R + 4, x, y);
  textSmall((int)x - 14, (int)y - 4, "-", false);
  vmPoint(m, 1.0f, VM_R + 4, x, y);
  textSmall((int)x + 6, (int)y - 4, "+", false);
  // the % scale inside: 0 .. 100 % (= 0 dB)
  for (int p = 0; p <= 100; p += 10) {
    float f = vuFrac(0) * p / 100.0f;
    for (float r = VM_R - 9; r < VM_R - 3; r += 0.6f) { vmPoint(m, f, r, x, y); px((int)x, (int)y, false); }
  }
  static const int PL[] = {0, 50, 100};
  for (int p : PL) {
    char b[8];
    snprintf(b, sizeof b, "%d", p);
    vmPoint(m, vuFrac(0) * p / 100.0f, VM_R - 18, x, y);
    textC((int)x, (int)y - 4, b, false);
  }
  vmPoint(m, vuFrac(0) * 1.18f, VM_R - 18, x, y);
  textSmall((int)x - 2, (int)y - 4, "%", false);
  // VU in big letters, the channel, the maker
  ftDraw(FONT_SMALL, x0 + w / 2 - ftWidth(FONT_SMALL, "VU") / 2, y0 + 50, "VU", false);
  textSmall(x0 + 6, y0 + h - 12, m ? "R" : "L", false);
  // the black cover over the needle's pivot
  float cx, py;
  vmPivot(m, cx, py);
  for (int yy = y0 + h - 22; yy < y0 + h; yy++)
    for (int xx = (int)cx - 40; xx <= (int)cx + 40; xx++) {
      float dx = (xx - cx) / 40.0f, dy = (yy - (y0 + h + 6)) / 28.0f;
      if (dx * dx + dy * dy <= 1) px(xx, yy, (dx * dx + dy * dy > 0.86f && dy < -0.4f && dx < 0));  // a thin shine on its top
    }
}

static void vmNeedle(int m, float frac) {
  float cx, py;
  vmPivot(m, cx, py);
  float a = (-36 + 72 * frac) * DEG, sa = sinf(a), ca = cosf(a);
  // its shadow on the face, then the needle
  for (int pass = 0; pass < 2; pass++) {
    float ox = pass ? 0 : 3.0f, oy = pass ? 0 : 3.0f;
    for (float r = 40; r < VM_R + 12; r += 0.5f) {
      int x = (int)lroundf(cx + sa * r + ox), y = (int)lroundf(py - ca * r + oy);
      if (!inFace(m, x, y) || y > VM_Y + VM_H - 22) continue;
      if (pass == 0) { if ((x + y) & 1) px(x, y, false); }
      else { px(x, y, false); if (r < VM_R - 10) px(x + 1, y, false); }
    }
  }
}

static void viewVu(const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  if (!bgRestore(vmBg, 1)) {
    clear(false);
    for (int y = 0; y < H; y++)  // brushed black aluminium
      for (int x = 0; x < W; x++) px(x, y, rnd01(x, y) < 0.03f + 0.04f * rnd01(1, y));
    vmFace(0);
    vmFace(1);
    screw(8, 8, 4, 0.6f);
    screw(W - 9, 8, 4, 1.3f);
    screw(8, H - 9, 4, 0.2f);
    screw(W - 9, H - 9, 4, 1.0f);
    textSmall(18, 282, "error.blue  VU-2  STEREO LEVEL METER", true);
    bgStore(vmBg, 1);
  }
  const bool on = running(s) && a.live;
  const float lv[2] = {a.levelA, a.levelB};
  for (int m = 0; m < 2; m++) {
    float db = on ? -20 + 24 * lv[m] : -30;
    float target = db < -20 ? -0.03f : vuFrac(db);
    spring(vmPos[m], vmVel[m], target, dt, 120.0f, 16.0f);
    float f = vmPos[m] < -0.04f ? -0.04f : (vmPos[m] > 1.06f ? 1.06f : vmPos[m]);
    vmNeedle(m, f);
    if (on && db > 1.0f) vmPeakT[m] = 0.6f;
    vmPeakT[m] -= dt;
    // the peak lamp under the meter
    int lx = VM_X[m] + 14, ly = VM_Y + VM_H + 20;
    bool lit = vmPeakT[m] > 0;
    if (lit) disc(lx + 0.5f, ly + 0.5f, 9, 0.35f);  // its glow
    disc(lx + 0.5f, ly + 0.5f, 5, lit ? 1.0f : 0.0f);
    ringLine(lx + 0.5f, ly + 0.5f, 5, true);
    textSmall(lx + 12, ly - 3, "PEAK", true);
    textR(VM_X[m] + VM_W - 4, ly - 3, m ? "RIGHT" : "LEFT", true);
  }
  // the song on the panel
  fill(16, 196, W - 32, 82, false);
  const char* ti = s.title[0] ? s.title : s.card;
  ftDrawFit(FONT_SMALL, W / 2, 196, W - 40, ti, true, 0);
  char ar[80], b[48], e[16], d[16];
  ascii(s.artist, ar, sizeof ar);
  cut(ar, 44);
  textC(W / 2, 236, ar, true);
  // the song's progress: a slot with a knob
  const int px0 = 64, pw = W - 128, py0 = 258;
  rect(px0, py0, pw, 5, true);
  int kx = px0 + (int)(prog(s) * (pw - 10));
  fill(px0 + 1, py0 + 1, kx - px0, 3, true);
  fill(kx, py0 - 4, 10, 13, true);
  line(kx + 5, py0 - 3, kx + 5, py0 + 7, false);
  timeStr(e, sizeof e, s.elapsed);
  timeStr(d, sizeof d, s.duration);
  textR(px0 - 6, py0 - 1, e, true);
  textSmall(px0 + pw + 6, py0 - 1, d, true);
  if (s.paused) textR(W - 18, 282, "PAUSED", true);
  else if (c.valid) { snprintf(b, sizeof b, "%02d:%02d", c.hour, c.min); textR(W - 18, 282, b, true); }
  battery::drawRight(W - 18, 4, px, true, 1);
  (void)t;
}

// ================================================================ SPECTRUM (LED analyzer)

static const int SB = 24, SSEG = 20, SX0 = 52, SCOLW = 13, SSEGW = 10, SY0 = 30, SPITCH = 10, SSEGH = 7;
static float sbLvl[SB], sbPk[SB], sbHold[SB];
static Bg sbBg;

static int segY(int k) { return SY0 + (SSEG - 1 - k) * SPITCH; }  // k = 0 the bottom one

static void viewSpectrum(const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  if (!bgRestore(sbBg, 1)) {
    clear(false);
    // the window: a bevelled frame around dark glass
    rect(6, 14, W - 12, 238, true);
    rect(8, 16, W - 16, 234, true);
    for (int y = 18; y < 250; y++)
      for (int x = 10; x < W - 10; x++) px(x, y, rnd01(x, y) < 0.015f);  // dust on the glass
    // the dB scale
    static const int DBS[] = {0, -10, -20, -30, -40};
    for (int i = 0; i < 5; i++) {
      char b[8];
      snprintf(b, sizeof b, "%d", DBS[i]);
      int k = SSEG - 1 - i * 5;
      if (k < 0) k = 0;
      textR(SX0 - 8, segY(k) - 1, b, true);
      line(SX0 - 5, segY(k) + 3, SX0 - 2, segY(k) + 3, true);
    }
    textSmall(14, 22, "dB", true);
    // the frequencies under the bars
    static const char* const HZ[] = {"40", "", "", "", "100", "", "", "", "250", "", "", "", "600", "", "", "", "1.4K", "", "", "",
                                     "3.4K", "", "", "7K"};
    for (int b = 0; b < SB; b++) {
      int x = SX0 + b * SCOLW + SSEGW / 2;
      px(x, segY(0) + SSEGH + 2, true);
      if (HZ[b][0]) textC(x, segY(0) + SSEGH + 6, HZ[b], true);
    }
    textSmall(SX0 + SB * SCOLW + 4, segY(0) - 1, "L+R", true);
    textSmall(SX0 + SB * SCOLW + 4, segY(SSEG - 1) - 1, "OVER", true);
    // the panel under the window
    textSmall(10, 258, "error.blue  SA-24", true);
    textSmall(10, 270, "SPECTRUM ANALYZER", true);
    fill(196, 258, 82, 12, true);
    textSmall(200, 260, "PEAK HOLD", false);
    rect(284, 258, 34, 12, true);
    textSmall(288, 260, "AGC", true);
    bgStore(sbBg, 1);
  }
  const bool on = running(s) && a.live;
  for (int b = 0; b < SB; b++) {
    float v = on ? fmaxf(a.band[2 * b], a.band[2 * b + 1]) : 0;
    float segs = powf(clamp01(v), 1.25f) * SSEG;
    if (segs > sbLvl[b]) sbLvl[b] = segs;
    else sbLvl[b] = fmaxf(segs, sbLvl[b] - 32 * dt);
    if (sbLvl[b] >= sbPk[b]) { sbPk[b] = sbLvl[b]; sbHold[b] = 0.6f; }
    else if ((sbHold[b] -= dt) < 0) sbPk[b] = fmaxf(0, sbPk[b] - 9 * dt);
    int lit = (int)(sbLvl[b] + 0.5f), pk = (int)sbPk[b];
    int x0 = SX0 + b * SCOLW;
    for (int k = 0; k < SSEG; k++) {
      int y0 = segY(k);
      bool isLit = k < lit || (k == pk && pk > 0 && sbPk[b] > 0.5f);
      bool over = k >= SSEG - 4;
      for (int y = y0; y < y0 + SSEGH; y++)
        for (int x = x0; x < x0 + SSEGW; x++) {
          bool corner = (x == x0 || x == x0 + SSEGW - 1) && (y == y0 || y == y0 + SSEGH - 1);
          if (corner) continue;
          bool p;
          if (isLit) p = over ? ((x + y) % 3 != 0) : (y != y0 + SSEGH / 2 || (x & 1));  // the red ones look different
          else p = ((x * 3 + y * 5) % 11) == 0;                                              // an unlit segment, faint
          px(x, y, p);
        }
    }
  }
  // the song and the time on the panel
  char b[100], e[16], d[16];
  songText(s, b, sizeof b);
  cut(b, 22);
  textR(W - 10, 274, b, true);
  timeStr(e, sizeof e, s.elapsed);
  timeStr(d, sizeof d, s.duration);
  snprintf(b, sizeof b, "%s / %s", e, d);
  textR(W - 10, 286, b, true);
  if (s.paused) textSmall(10, 286, "PAUSED", true);
  else if (c.valid) { snprintf(b, sizeof b, "%02d:%02d", c.hour, c.min); textSmall(10, 286, b, true); }
  battery::drawRight(W - 10, 258, px, true, 1);
  (void)t;
}

// ================================================================ OSCILLOSCOPE

static const int OX = 14, OY = 18, OWD = 290, OHT = 224;  // the screen; 10 x 8 divisions of 29 x 28
static uint8_t* oI = nullptr;                               // the phosphor's brightness
static Bg oBg;

static void knob(int cx, int cy, int r, float turn, const char* label) {
  textC(cx, cy - r - 14, label, true);
  for (int i = 0; i <= 8; i++) {  // the scale dots around it
    float an = (-135 + 270.0f * i / 8) * DEG;
    px(cx + (int)lroundf(sinf(an) * (r + 5)), cy - (int)lroundf(cosf(an) * (r + 5)), true);
  }
  for (int y = cy - r; y <= cy + r; y++)
    for (int x = cx - r; x <= cx + r; x++) {
      float dx = (x - cx) / (float)r, dy = (y - cy) / (float)r, d2 = dx * dx + dy * dy;
      if (d2 > 1) continue;
      float v = 0.42f + 0.45f * (-dx * 0.6f - dy * 0.8f);
      if (d2 > 0.8f) v *= 0.55f;  // the knurled edge
      dpx(x, y, v);
    }
  float an = (-135 + 270 * turn) * DEG;
  thickLine(cx, cy, cx + (int)lroundf(sinf(an) * (r - 3)), cy - (int)lroundf(cosf(an) * (r - 3)), true);
}

static void viewScope(const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  if (!oI) { oI = (uint8_t*)bigAlloc(OWD * OHT); if (oI) memset(oI, 0, OWD * OHT); }
  if (!bgRestore(oBg, 1)) {
    clear(false);
    // the case: grey, the screen's bezel rounded
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) dpx(x, y, 0.30f + 0.06f * (rnd01(x >> 2, y >> 2) - 0.5f));
    for (int y = OY - 10; y < OY + OHT + 10; y++)
      for (int x = OX - 10; x < OX + OWD + 10; x++) {
        int ex = x < OX - 10 + 16 ? OX - 10 + 16 - x : (x > OX + OWD + 9 - 16 ? x - (OX + OWD + 9 - 16) : 0);
        int ey = y < OY - 10 + 16 ? OY - 10 + 16 - y : (y > OY + OHT + 9 - 16 ? y - (OY + OHT + 9 - 16) : 0);
        if (ex * ex + ey * ey > 256) continue;
        bool edge = ex * ex + ey * ey > 225 || x == OX - 10 || y == OY - 10;
        px(x, y, edge ? (x + y < OX + OY + 120) : dith(x, y, 0.12f));
      }
    rect(OX - 1, OY - 1, OWD + 2, OHT + 2, true);
    // the panel on the right
    fill(312, 8, 80, 18, false);
    textSmall(316, 10, "error.blue", true);
    textSmall(316, 20, "OS-400", true);
    disc(382.5f, 23.5f, 3.5f, 1.0f);  // the power lamp
    knob(352, 78, 17, 0.55f, "VOLTS/DIV");
    knob(352, 146, 17, 0.38f, "TIME/DIV");
    knob(352, 214, 13, 0.5f, "POSITION");
    for (int y = 252; y < 298; y++)
      for (int x = 6; x < W - 6; x++) px(x, y, false);
    rect(6, 252, W - 12, 46, true);
    bgStore(oBg, 1);
  }
  const bool on = running(s) && a.live;
  // the trigger: the wave crossing zero going up, so the picture stands still
  const int N = 360, WAVE = AudioFrame::WAVE;
  int start = WAVE - N;
  if (on)
    for (int i = 64; i < WAVE - N; i++)
      if (a.wave[i - 1] < 0 && a.wave[i] >= 0) { start = i; break; }
  // the phosphor fades, the new trace is drawn bright with a soft edge
  if (oI) {
    int keep = (int)(256 * expf(-dt / 0.07f));
    for (int i = 0; i < OWD * OHT; i++) oI[i] = (uint8_t)((oI[i] * keep) >> 8);
    int lastY = -1;
    for (int x = 0; x < OWD; x++) {
      float v = on ? a.wave[start + x * N / OWD] : 0.0f;
      int y = OHT / 2 - (int)lroundf(v * OHT * 0.42f);
      if (y < 1) y = 1;
      if (y > OHT - 2) y = OHT - 2;
      int y0 = lastY < 0 ? y : (lastY < y ? lastY : y), y1 = lastY < 0 ? y : (lastY > y ? lastY : y);
      for (int yy = y0; yy <= y1; yy++) {
        oI[yy * OWD + x] = 255;
        for (int k = -1; k <= 1; k += 2) {
          if (x + k >= 0 && x + k < OWD && oI[yy * OWD + x + k] < 150) oI[yy * OWD + x + k] = 150;
          if (yy + k >= 0 && yy + k < OHT && oI[(yy + k) * OWD + x] < 150) oI[(yy + k) * OWD + x] = 150;
        }
      }
      lastY = y;
    }
    for (int y = 0; y < OHT; y++)
      for (int x = 0; x < OWD; x++) px(OX + x, OY + y, oI[y * OWD + x] > bayer(x, y) * 4 + 2);
  }
  // the graticule, etched: dotted lines, ticks on the centre lines
  for (int i = 1; i < 10; i++)
    for (int y = 0; y < OHT; y += 4) px(OX + i * 29, OY + y, true);
  for (int j = 1; j < 8; j++)
    for (int x = 0; x < OWD; x += 4) px(OX + x, OY + j * 28, true);
  for (int x = 0; x < OWD; x += 6) { px(OX + x, OY + OHT / 2 - 1, true); px(OX + x, OY + OHT / 2 + 1, true); }
  for (int y = 0; y < OHT; y += 6) { px(OX + OWD / 2 - 1, OY + y, true); px(OX + OWD / 2 + 1, OY + y, true); }
  // readouts on the screen
  textSmall(OX + 4, OY + 4, "CH1", true);
  textR(OX + OWD - 4, OY + 4, on ? "TRIG'D" : "STOP", true);
  // the frequency, from the zero crossings
  int cross = 0;
  bool below = true;
  for (int i = 0; i < WAVE; i++) {
    if (below && a.wave[i] > 0.06f) { cross++; below = false; }
    else if (!below && a.wave[i] < -0.06f) below = true;
  }
  float hz = cross / (WAVE / 14700.0f);
  char b[64], e[16], d[16];
  if (on && cross > 1) snprintf(b, sizeof b, "~%d Hz", (int)(hz + 0.5f));
  else snprintf(b, sizeof b, "-- Hz");
  textSmall(OX + 4, OY + OHT - 12, b, true);
  textR(OX + OWD - 4, OY + OHT - 12, "2.5 ms/DIV", true);
  // the song under it
  songText(s, b, sizeof b);
  cut(b, 46);
  textSmall(14, 258, b, true);
  timeStr(e, sizeof e, s.elapsed);
  timeStr(d, sizeof d, s.duration);
  snprintf(b, sizeof b, "%s / %s", e, d);
  textSmall(14, 274, b, true);
  int pw = W - 14 - 150 - 12;
  rect(150, 276, pw, 5, true);
  fill(151, 277, (int)((pw - 2) * prog(s)), 3, true);
  if (s.paused) textR(W - 12, 258, "PAUSED", true);
  battery::drawRight(W - 12, 286, px, true, 1);
  (void)t;
  (void)c;
}

// ================================================================ REEL TO REEL

static const int RR = 86, RCY = 98;              // the reels: radius, centre height
static const int RCX[2] = {104, 296};
static const float PACK_HUB = 22, PACK_MAX = 79;  // tape on a reel: from the hub to full
static uint16_t* rAng = nullptr;                  // angle of every pixel of a reel's box (0..65535, from +x, clockwise)
static uint8_t* rRad = nullptr;                   // its distance from the centre, in half pixels
static uint8_t spinLut[256];                      // spun aluminium: the light across the reel's face
static float reelAng[2] = {0, 0};
static Bg rBg;

static void reelTables() {
  const int D = 2 * RR + 1;
  rAng = (uint16_t*)bigAlloc(D * D * 2);
  rRad = (uint8_t*)bigAlloc(D * D);
  if (!rAng || !rRad) return;
  for (int j = 0; j < D; j++)
    for (int i = 0; i < D; i++) {
      float dx = i - RR, dy = j - RR, r = sqrtf(dx * dx + dy * dy);
      rRad[j * D + i] = (uint8_t)(r * 2 > 255 ? 255 : r * 2);
      float an = atan2f(dy, dx);
      if (an < 0) an += 6.2832f;
      rAng[j * D + i] = (uint16_t)(an / 6.2832f * 65535.0f);
    }
  for (int k = 0; k < 256; k++) {
    float an = k * 6.2832f / 256;
    float c = fabsf(cosf(an - 0.785f));                      // a bright "bow tie" across the light
    spinLut[k] = (uint8_t)(255 * (0.50f + 0.45f * powf(c, 6)));
  }
}

static void reelDraw(int m, float angle, float pack) {
  if (!rAng) return;
  const int D = 2 * RR + 1, cx = RCX[m], cy = RCY;
  const uint16_t rot = (uint16_t)((int32_t)(angle / 6.2832f * 65536.0f) & 0xFFFF);
  const int pack2 = (int)(pack * 2);
  for (int j = 0; j < D; j++) {
    const int y = cy - RR + j;
    for (int i = 0; i < D; i++) {
      const int k = j * D + i, r2 = rRad[k];
      if (r2 > RR * 2) continue;
      const int x = cx - RR + i;
      const uint16_t ab = rAng[k], rel = (uint16_t)(ab - rot);
      float v;
      if (r2 >= (RR - 2) * 2) v = 0.0f;                     // the rim's dark edge
      else if (r2 >= (RR - 5) * 2) v = 0.95f;               // the rolled rim
      else if (r2 < 9) v = 0.0f;                            // the spindle hole
      else if (r2 < 40) {                                   // the hub with its three drive slots
        const uint16_t k3 = (uint16_t)(rel * 3u + 10923u);
        v = (r2 > 18 && (k3 < 2600 || k3 > 62936)) ? 0.05f : 0.82f - (r2 > 34 ? 0.5f : 0.0f);
      } else {
        const uint16_t k3 = (uint16_t)(rel * 3u);           // three cut-outs, 120 degrees apart
        const bool sector = k3 < 16000 || k3 > 49536;
        const bool radial = r2 > 2 * 28 && r2 < 2 * 76;
        if (sector && radial) {
          const bool edge = (k3 > 15000 && k3 < 16000) || (k3 > 49536 && k3 < 50536) || r2 < 2 * 29 || r2 > 2 * 75;
          if (edge) v = 0.02f;
          else if (r2 < pack2) v = 0.10f + ((r2 & 2) ? 0.06f : 0.0f);   // the tape, wound round
          else v = 0.40f;                                               // the deck through the hole
        } else {
          v = spinLut[ab >> 8] / 255.0f;
          if ((r2 % 9) == 0) v -= 0.18f;                    // fine turning marks
        }
      }
      px(x, y, dith(x, y, v));
    }
  }
}

// a tangent from point (px0, py0) to the circle (cx, cy, r): the touching point on the side `side` (+1 / -1)
static void tangent(float px0, float py0, float cx, float cy, float r, int side, float& tx, float& ty) {
  float dx = px0 - cx, dy = py0 - cy, d = sqrtf(dx * dx + dy * dy);
  if (d <= r) { tx = cx; ty = cy + r; return; }
  float base = atan2f(dy, dx), off = acosf(r / d);
  float an = base + side * off;
  tx = cx + cosf(an) * r;
  ty = cy + sinf(an) * r;
}

static void viewReel(const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  if (!rAng) reelTables();
  if (!bgRestore(rBg, 1)) {
    clear(false);
    brushed(0, 0, W, 240, 0.74f, 0.16f);
    for (int x = 0; x < W; x++) px(x, 240, false);
    screw(8, 8, 4, 0.4f);
    screw(W - 9, 8, 4, 1.1f);
    screw(8, 230, 4, 0.9f);
    screw(W - 9, 230, 4, 0.2f);
    // the head block, the capstan and the pinch roller
    for (int y = 214; y < 238; y++)
      for (int x = 160; x < 240; x++) dpx(x, y, 0.22f + (y < 217 ? 0.5f : 0.0f));
    textC(200, 224, "error.blue", true);
    for (int k = 0; k < 3; k++) {
      int hx = 168 + k * 24;
      for (int y = 203; y < 214; y++)
        for (int x = hx; x < hx + 16; x++) dpx(x, y, 0.88f - 0.3f * (x == hx || x == hx + 15));
    }
    disc(250.5f, 214.5f, 4, 0.9f);
    disc(250.5f, 228.5f, 9, 0.08f);
    disc(250.5f, 228.5f, 3, 0.8f);
    textSmall(14, 190, "7 1/2", false);
    textSmall(14, 202, "  15 IPS", false);
    textR(W - 14, 190, "1/4 IN", false);
    // the control strip: dark
    for (int y = 241; y < H; y++)
      for (int x = 0; x < W; x++) px(x, y, rnd01(x, y) < 0.02f);
    bgStore(rBg, 1);
  }
  const float p = prog(s);
  const float packL = sqrtf(PACK_HUB * PACK_HUB + (PACK_MAX * PACK_MAX - PACK_HUB * PACK_HUB) * (1 - p));
  const float packR = sqrtf(PACK_HUB * PACK_HUB + (PACK_MAX * PACK_MAX - PACK_HUB * PACK_HUB) * p);
  if (running(s)) {  // the tape runs at one speed: the emptier reel turns faster
    reelAng[0] += 150.0f / packL * dt;
    reelAng[1] += 150.0f / packR * dt;
    for (int m = 0; m < 2; m++) if (reelAng[m] > 6.2832f) reelAng[m] -= 6.2832f;
  }
  // the tape path: from the left reel down round the guide, over the heads, round the right guide up to the right reel
  const float gx[2] = {146, 254}, gy = 204, gr = 7;
  for (int m = 0; m < 2; m++) {
    disc(gx[m] + 0.5f, gy + 0.5f, gr + 1, 0.05f);
    disc(gx[m] + 0.5f, gy + 0.5f, gr - 1, 0.85f);
  }
  float tx, ty;
  tangent(gx[0] - gr, gy, RCX[0], RCY, packL, -1, tx, ty);
  thickLine((int)(gx[0] - gr), (int)gy, (int)tx, (int)ty, false);
  tangent(gx[1] + gr, gy, RCX[1], RCY, packR, 1, tx, ty);
  thickLine((int)(gx[1] + gr), (int)gy, (int)tx, (int)ty, false);
  for (int x = (int)gx[0]; x <= (int)gx[1]; x++) { px(x, (int)gy + gr, false); px(x, (int)gy + gr - 1, false); }
  reelDraw(0, reelAng[0], packL);
  reelDraw(1, reelAng[1], packR);
  // the counter: four white figures on black wheels, the last one rolling
  const int cx0 = 14, cy0 = 252;
  fill(cx0 - 3, cy0 - 3, 4 * 12 + 6, 24, false);
  rect(cx0 - 3, cy0 - 3, 4 * 12 + 6, 24, true);
  float turns = s.elapsed * 2.4f;
  int whole = (int)turns;
  float frac = turns - whole;
  for (int dgt = 0; dgt < 4; dgt++) {
    int place = 3 - dgt, pw10 = 1;
    for (int q = 0; q < place; q++) pw10 *= 10;
    int dv = (whole / pw10) % 10;
    float roll = place == 0 ? frac : ((whole % pw10) == pw10 - 1 ? frac : 0);
    int off = (int)(roll * 16);
    char ch[2] = {(char)('0' + dv), 0}, nx[2] = {(char)('0' + (dv + 1) % 10), 0};
    int x = cx0 + dgt * 12;
    textPx(x, cy0 + 1 - off, ch, false);
    if (off) textPx(x, cy0 + 17 - off, nx, false);
    fill(x, cy0 - 18, 10, 18, false);  // only the window shows
    fill(x, cy0 + 18, 10, 18, false);
    rect(x - 1, cy0, 10, 18, true);
  }
  fill(cx0 - 3, cy0 + 21, 4 * 12 + 6, 20, false);
  rect(cx0 - 3, cy0 - 3, 4 * 12 + 6, 24, true);
  textSmall(cx0, cy0 + 27, "COUNTER", true);
  // the lamps and the song
  const bool play = running(s);
  fill(76, 252, 46, 12, play);
  rect(76, 252, 46, 12, true);
  textSmall(82, 254, "PLAY", !play);
  fill(76, 268, 46, 12, s.paused);
  rect(76, 268, 46, 12, true);
  textSmall(78, 270, "PAUSE", !s.paused);
  char b[100], e[16], d[16];
  songText(s, b, sizeof b);
  cut(b, 33);
  textSmall(132, 254, b, true);
  timeStr(e, sizeof e, s.elapsed);
  timeStr(d, sizeof d, s.duration);
  snprintf(b, sizeof b, "%s / %s", e, d);
  textSmall(132, 270, b, true);
  if (c.valid) { snprintf(b, sizeof b, "%02d:%02d", c.hour, c.min); textR(W - 8, 286, b, true); }
  battery::drawRight(W - 8, 254, px, true, 1);
  (void)a;
  (void)t;
}

// ================================================================ SPEAKER

static const float WCX = 200, WCY = 188;                                   // the woofer
static const float R_FRAME = 108, R_SURR_O = 97, R_SURR_I = 80, R_CAP = 29;
static const float TCX = 200, TCY = 42, T_PLATE = 30, T_DOME = 16;          // the tweeter
static float coneE = 0, coneV = 0, domeE = 0, domeV = 0;
static Bg spBg;
static const float LX = -0.48f, LY = -0.58f, LZ = 0.66f;                    // light from the top left, in front

static void viewSpeaker(const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  if (!bgRestore(spBg, 1)) {
    clear(false);
    for (int y = 0; y < H; y++)  // black vinyl, a light edge round the baffle
      for (int x = 0; x < W; x++) px(x, y, rnd01(x, y) < 0.045f);
    rect(0, 0, W, H, true);
    line(1, 1, W - 2, 1, true);
    // the woofer's cast frame (metal) and its screws
    for (int y = (int)(WCY - R_FRAME); y <= (int)(WCY + R_FRAME); y++)
      for (int x = (int)(WCX - R_FRAME); x <= (int)(WCX + R_FRAME); x++) {
        float dx = x - WCX, dy = y - WCY, r = sqrtf(dx * dx + dy * dy);
        if (r > R_FRAME || r < R_SURR_O) continue;
        float u = (r - R_SURR_O) / (R_FRAME - R_SURR_O);           // a rounded rim
        float nz = sinf(u * 3.1416f), nr = cosf(u * 3.1416f);
        float l = (dx / r * nr * LX + dy / r * nr * LY) + nz * LZ;
        dpx(x, y, 0.15f + 0.8f * clamp01(l));
      }
    for (int k = 0; k < 6; k++) {
      float an = (30 + k * 60) * DEG;
      screw((int)(WCX + cosf(an) * 103), (int)(WCY + sinf(an) * 103), 4, an);
    }
    // the tweeter's plate
    for (int y = (int)(TCY - T_PLATE); y <= (int)(TCY + T_PLATE); y++)
      for (int x = (int)(TCX - T_PLATE); x <= (int)(TCX + T_PLATE); x++) {
        float dx = x - TCX, dy = y - TCY, r = sqrtf(dx * dx + dy * dy);
        if (r > T_PLATE || r < T_DOME + 3) continue;
        float slope = (r - T_DOME) / (T_PLATE - T_DOME);           // a shallow horn
        float l = -(dx / r * LX + dy / r * LY) * 0.7f * (1 - slope) + LZ * 0.6f;
        dpx(x, y, 0.1f + 0.85f * clamp01(l) - (r > T_PLATE - 2 ? 0.6f : 0));
      }
    textSmall(10, 286, "error.blue  2-WAY", true);
    bgStore(spBg, 1);
  }
  const bool on = running(s) && a.live;
  spring(coneE, coneV, on ? clamp01(a.bass * 1.15f + a.beat * 0.35f) : 0, dt, 700.0f, 26.0f);
  spring(domeE, domeV, on ? a.treble : 0, dt, 2400.0f, 30.0f);
  const float e = coneE < -0.4f ? -0.4f : (coneE > 1.3f ? 1.3f : coneE);
  const float sc = 1.0f + 0.17f * e;               // forward: the cone and the cap look bigger
  const float rCap = R_CAP * sc, rIn = R_SURR_I + 5.0f * e;
  for (int y = (int)(WCY - R_SURR_O); y <= (int)(WCY + R_SURR_O); y++)
    for (int x = (int)(WCX - R_SURR_O); x <= (int)(WCX + R_SURR_O); x++) {
      float dx = x - WCX, dy = y - WCY, r2 = dx * dx + dy * dy;
      if (r2 > R_SURR_O * R_SURR_O) continue;
      float r = sqrtf(r2) + 0.001f, ux = dx / r, uy = dy / r, v;
      if (r < rCap) {                              // the dust cap: a dome, dark fabric, a soft shine
        float q = r / rCap, nz = sqrtf(1 - q * q), nx = ux * q, ny = uy * q;
        float l = nx * LX + ny * LY + nz * LZ;
        v = 0.08f + 0.62f * clamp01(l);
        float hx = nx - (-0.35f), hy = ny - (-0.42f);
        if (hx * hx + hy * hy < 0.035f) v = 0.95f;
      } else if (r < rIn) {                        // the cone: leans in towards the middle
        const float k = 0.42f;
        float n2 = sqrtf(1 + k * k), nx = -ux * k / n2, ny = -uy * k / n2, nz = 1 / n2;
        float l = nx * LX + ny * LY + nz * LZ;
        float rr = r / sc;
        v = 0.06f + 0.58f * clamp01(l) + 0.05f * e + 0.06f * (rnd01(x, y) - 0.5f);
        if (fabsf(rr - 46) < 1.0f || fabsf(rr - 62) < 1.0f) v *= 0.45f;  // pressed rings in the paper
      } else {                                     // the rubber surround: a half roll
        float u = (r - rIn) / (R_SURR_O - rIn);
        float ph = (u - 0.5f) * 3.1416f;
        float nx = ux * sinf(ph), ny = uy * sinf(ph), nz = cosf(ph);
        float l = nx * LX + ny * LY + nz * LZ;
        v = 0.03f + 0.72f * clamp01(l) * clamp01(l);
      }
      dpx(x, y, v);
    }
  // the tweeter's dome, shivering with the treble
  const float jx = (domeE - 0.3f) * 1.6f * sinf(t * 70), jy = (domeE - 0.3f) * 1.2f * cosf(t * 53);
  for (int y = (int)(TCY - T_DOME - 3); y <= (int)(TCY + T_DOME + 3); y++)
    for (int x = (int)(TCX - T_DOME - 3); x <= (int)(TCX + T_DOME + 3); x++) {
      float dx = x - TCX, dy = y - TCY, r2 = dx * dx + dy * dy;
      if (r2 > (T_DOME + 3) * (T_DOME + 3)) continue;
      if (r2 > T_DOME * T_DOME) { px(x, y, false); continue; }  // the dark ring round it
      float q2 = r2 / (T_DOME * T_DOME), nz = sqrtf(1 - q2), nx = dx / T_DOME, ny = dy / T_DOME;
      float v = 0.12f + 0.75f * clamp01(nx * LX + ny * LY + nz * LZ);
      float hx = dx - (-5 + jx), hy = dy - (-6 + jy);
      if (hx * hx + hy * hy < 10) v = 1.0f;
      dpx(x, y, v);
    }
  // the song: top left; the time and the battery top right
  char b[100], ti[100], ar[80], e2[16], d[16];
  ascii(s.title[0] ? s.title : s.card, ti, sizeof ti);
  ascii(s.artist, ar, sizeof ar);
  cut(ti, 18);
  cut(ar, 18);
  textSmall(10, 10, ti, true);
  textSmall(10, 22, ar, true);
  timeStr(e2, sizeof e2, s.elapsed);
  timeStr(d, sizeof d, s.duration);
  snprintf(b, sizeof b, "%s/%s", e2, d);
  textR(W - 10, 22, b, true);
  int pw = 140;
  rect(10, 36, pw, 4, true);
  fill(11, 37, (int)((pw - 2) * prog(s)), 2, true);
  if (s.paused) textR(W - 10, 36, "PAUSED", true);
  else if (c.valid) { snprintf(b, sizeof b, "%02d:%02d", c.hour, c.min); textR(W - 10, 36, b, true); }
  battery::drawRight(W - 10, 6, px, true, 1);
}

// ================================================================ SPECTROGRAM

static const int GX = 48, GY = 18, GW = 336, GH = 222;  // 40 px a second: 8.4 s
static uint8_t* gHist = nullptr;                        // GW columns of GH rows, a ring
static int gHead = 0;
static float gAcc = 0;
static Bg gBg;

static void viewSpectro(const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  if (!gHist) { gHist = (uint8_t*)bigAlloc(GW * GH); if (gHist) memset(gHist, 0, GW * GH); }
  if (!bgRestore(gBg, 1)) {
    clear(false);
    rect(GX - 1, GY - 1, GW + 2, GH + 2, true);
    // the frequency scale (the bands go 40 Hz .. 7.6 kHz, log)
    static const int HZ[] = {50, 100, 200, 500, 1000, 2000, 5000};
    static const char* const HL[] = {"50", "100", "200", "500", "1K", "2K", "5K"};
    for (int i = 0; i < 7; i++) {
      float b = logf(HZ[i] / 40.0f) / logf(7600.0f / 40.0f);  // 0..1 up the scale
      int y = GY + GH - 1 - (int)(b * (GH - 1));
      line(GX - 5, y, GX - 2, y, true);
      textR(GX - 7, y - 3, HL[i], true);
    }
    textSmall(4, GY, "Hz", true);
    // seconds ago, along the bottom
    for (int sgo = 0; sgo <= 8; sgo += 2) {
      int x = GX + GW - 1 - sgo * 40;
      line(x, GY + GH + 1, x, GY + GH + 4, true);
      char b[8];
      snprintf(b, sizeof b, sgo ? "-%ds" : "0", sgo);
      textC(x, GY + GH + 7, b, true);
    }
    // how loud: a scale at the right
    for (int y = 0; y < GH; y++)
      for (int x = 0; x < 6; x++) px(GX + GW + 6 + x, GY + y, dith(x, y, 1.0f - (float)y / GH));
    rect(GX + GW + 5, GY - 1, 8, GH + 2, true);
    textSmall(4, 262, "SPECTROGRAM  40 Hz - 7.6 kHz", true);
    bgStore(gBg, 1);
  }
  if (gHist && running(s) && a.live) {  // new columns as time goes by
    gAcc += dt * 40.0f;
    while (gAcc >= 1.0f) {
      gAcc -= 1.0f;
      uint8_t* col = gHist + gHead * GH;
      for (int row = 0; row < GH; row++) {
        float pos = (float)(GH - 1 - row) / (GH - 1) * (AudioFrame::BANDS - 1);
        int b0 = (int)pos;
        float f = pos - b0, v = a.band[b0] * (1 - f) + (b0 + 1 < AudioFrame::BANDS ? a.band[b0 + 1] : a.band[b0]) * f;
        v = powf(clamp01(v), 1.4f);
        col[row] = (uint8_t)(v * 255);
      }
      gHead = (gHead + 1) % GW;
    }
  }
  if (gHist)
    for (int x = 0; x < GW; x++) {
      const uint8_t* col = gHist + ((gHead + x) % GW) * GH;
      for (int row = 0; row < GH; row++) px(GX + x, GY + row, col[row] > bayer(x, row) * 4 + 3);
    }
  if (s.paused) {
    fill(GX + GW / 2 - 36, GY + GH / 2 - 9, 72, 18, false);
    rect(GX + GW / 2 - 36, GY + GH / 2 - 9, 72, 18, true);
    textC(GX + GW / 2, GY + GH / 2 - 4, "PAUSED", true);
  }
  char b[100], e[16], d[16];
  songText(s, b, sizeof b);
  cut(b, 48);
  textSmall(4, 274, b, true);
  timeStr(e, sizeof e, s.elapsed);
  timeStr(d, sizeof d, s.duration);
  snprintf(b, sizeof b, "%s / %s", e, d);
  textSmall(4, 286, b, true);
  if (c.valid) { snprintf(b, sizeof b, "%02d:%02d", c.hour, c.min); textR(W - 30, 286, b, true); }
  battery::drawRight(W - 4, 260, px, true, 1);
  (void)t;
}

// ================================================================

void views2Draw(int v, const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  switch (v) {
    case V_VU: viewVu(s, c, a, t, dt); break;
    case V_SPECTRUM: viewSpectrum(s, c, a, t, dt); break;
    case V_SCOPE: viewScope(s, c, a, t, dt); break;
    case V_REEL: viewReel(s, c, a, t, dt); break;
    case V_SPEAKER: viewSpeaker(s, c, a, t, dt); break;
    default: viewSpectro(s, c, a, t, dt); break;
  }
}
