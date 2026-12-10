#include "fx.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gfx.h"
#include "battery.h"
#ifdef ARDUINO
#include <esp_heap_caps.h>
static void* bigAlloc(size_t n) {
  void* p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM);
  return p ? p : malloc(n);
}
#else
static void* bigAlloc(size_t n) { return malloc(n); }
#endif

using namespace gfx;

static const char* const NAMES[FX_COUNT] = {"SPECTRUM", "SCOPE", "RADIAL", "WATERFALL", "VU METERS", "STARFIELD",
                                            "HYPERCUBE", "PLASMA", "TUNNEL", "LIFE", "CHAR RAIN", "BLOBS"};
const char* fxName(int m) { return (m >= 0 && m < FX_COUNT) ? NAMES[m] : "?"; }

static const float PI_F = 3.14159265f;
static uint32_t rng = 0x9E3779B9u;
static uint32_t rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static float rndf() { return (rnd() & 0xFFFFFF) / 16777216.0f; }
static inline float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

// band value at p = 0 (40 Hz) .. 1 (7.6 kHz), interpolated
static float bandAt(const AudioFrame& a, float p) {
  float x = clamp01(p) * (AudioFrame::BANDS - 1);
  int i = (int)x;
  if (i >= AudioFrame::BANDS - 1) return a.band[AudioFrame::BANDS - 1];
  float t = x - i;
  return a.band[i] + (a.band[i + 1] - a.band[i]) * t;
}
static float bandPosOfHz(float hz) { return logf(hz / 40.0f) / logf(7600.0f / 40.0f); }

// ---------------------------------------------------------------- 1 SPECTRUM: DOS bars with falling peak caps
static void fxSpectrum(const AudioFrame& a, float dt) {
  static float peak[32], hold[32];
  clear(false);
  box(0, 0, COLS - 1, ROWS - 1, true);
  bool flash = a.beat > 0.6f;
  textCenter(0, COLS - 1, 0, " SPECTRUM ", flash);
  if (a.bpm > 0) {
    char s[16];
    snprintf(s, sizeof s, " %3.0f BPM ", a.bpm);
    text(2, 0, s);  // the battery sits on the right of the frame
  }
  const int bars = 32, bw = 8, gap = 3, segs = 26, pitch = 8, segH = 6;
  const int x0 = (W - (bars * (bw + gap) - gap)) / 2, yBottom = 250;
  for (int i = 0; i < bars; i++) {
    float p0 = (float)i / bars, p1 = (float)(i + 1) / bars;
    float v = 0.5f * (bandAt(a, p0) + bandAt(a, p1));
    int n = (int)(v * segs + 0.5f);
    int x = x0 + i * (bw + gap);
    for (int s = 0; s < n; s++) fill(x, yBottom - s * pitch - segH, bw, segH, true);
    for (int s = n; s < segs; s++) px(x + bw / 2, yBottom - s * pitch - segH / 2, true);  // dim dot where a segment could be
    float pv = (float)n;
    if (pv >= peak[i]) { peak[i] = pv; hold[i] = 0.45f; }
    else if ((hold[i] -= dt) <= 0) peak[i] = fmaxf(pv, peak[i] - dt * 14.0f);
    int ps = (int)(peak[i] + 0.5f);
    if (ps > n && ps < segs) rect(x, yBottom - ps * pitch - segH, bw, segH, true);
  }
  // frequency scale
  const float hz[] = {60, 125, 250, 500, 1000, 2000, 4000};
  const char* lab[] = {"60", "125", "250", "500", "1K", "2K", "4K"};
  for (int k = 0; k < 7; k++) {
    int x = x0 + (int)(bandPosOfHz(hz[k]) * bars * (bw + gap)) - (int)strlen(lab[k]) * 4;
    textSmall(x, yBottom + 8, lab[k]);
  }
  textSmall(x0 + bars * (bw + gap) - 24, yBottom + 8, "Hz");
}

// ---------------------------------------------------------------- 2 SCOPE: triggered oscilloscope on a graticule
static void fxScope(const AudioFrame& a) {
  clear(false);
  for (int gx = 0; gx <= 8; gx++) {
    int x = gx * 50 - (gx == 8);
    for (int y = 0; y < H; y += 5) px(x, y, true);
  }
  for (int gy = 0; gy <= 6; gy++) {
    int y = gy * 50 - (gy == 6);
    for (int x = 0; x < W; x += 5) px(x, y, true);
  }
  for (int x = 0; x < W; x += 10) { line(x, 147, x, 153); }
  for (int y = 0; y < H; y += 10) { line(197, y, 203, y); }
  // trigger on a rising zero crossing so the wave stands still
  const int n = 400, N = AudioFrame::WAVE;
  int start = N - n - 1;
  for (int i = N - n - 1; i > 300; i--)
    if (a.wave[i - 1] < 0 && a.wave[i] >= 0) { start = i; break; }
  int py = 0;
  for (int x = 0; x < n; x++) {
    int y = 150 - (int)(a.wave[start + x] * 128);
    if (x) thickLine(x - 1, py, x, y);
    py = y;
  }
  textPx(8, 8, " CH1 MIC ", true);
  textPx(W - 8 - 11 * 8, H - 8 - 16, " 3.1 ms/DIV ", true);
  // level on the right edge
  int h = (int)(a.level * 120);
  fill(W - 12, 150 - h, 6, h, true);
}

// ---------------------------------------------------------------- 3 RADIAL: mirrored spectrum around a beating core
static void fxRadial(const AudioFrame& a, float t) {
  clear(false);
  const int cx = 200, cy = 150;
  float r0 = 44 + a.bass * 22 + a.beat * 10;
  const int spokes = 72;
  for (int i = 0; i < spokes; i++) {
    int k = i < spokes / 2 ? i : spokes - 1 - i;
    float v = bandAt(a, (float)k / (spokes / 2 - 1));
    float ang = -PI_F / 2 + (i + 0.5f) * 2 * PI_F / spokes;
    float c = cosf(ang), s = sinf(ang);
    float r1 = r0 + 6, r2 = r1 + 4 + v * 92;
    thickLine(cx + (int)(c * r1), cy + (int)(s * r1), cx + (int)(c * r2), cy + (int)(s * r2));
    if (v > 0.15f) fillCircle(cx + (int)(c * (r2 + 5)), cy + (int)(s * (r2 + 5)), 1);
  }
  circle(cx, cy, (int)r0 + 1);
  circle(cx, cy, (int)r0 + 2);
  for (int k = 0; k < 24; k++) {  // rotating dotted ring
    float ang = k * 2 * PI_F / 24 + t * (0.6f + a.level);
    fillCircle(cx + (int)(cosf(ang) * (r0 - 8)), cy + (int)(sinf(ang) * (r0 - 8)), 1);
  }
  int rc = (int)(r0 - 18);
  if (rc > 2) {
    for (int y = -rc; y <= rc; y++)
      for (int x = -rc; x <= rc; x++)
        if (x * x + y * y <= rc * rc) px(cx + x, cy + y, dith(cx + x, cy + y, 0.18f + a.beat * 0.8f));
  }
}

// ---------------------------------------------------------------- 4 WATERFALL: scrolling spectrogram, dithered
static uint8_t* wfHist = nullptr;  // 200 columns x 100 rows
static int wfHead = 0;
static void fxWaterfall(const AudioFrame& a) {
  const int C = 200, R = 100;
  if (!wfHist) { wfHist = (uint8_t*)bigAlloc(C * R); if (!wfHist) return; memset(wfHist, 0, C * R); }
  uint8_t* col = wfHist + wfHead * R;
  for (int r = 0; r < R; r++) {
    float v = bandAt(a, 1.0f - (float)r / (R - 1));
    col[r] = (uint8_t)(clamp01(v * v * 1.15f) * 255);
  }
  wfHead = (wfHead + 1) % C;
  for (int c = 0; c < C; c++) {
    const uint8_t* src = wfHist + ((wfHead + c) % C) * R;
    for (int r = 0; r < R; r++) {
      float v = src[r] / 255.0f;
      for (int dy = 0; dy < 3; dy++)
        for (int dx = 0; dx < 2; dx++) {
          int x = c * 2 + dx, y = r * 3 + dy;
          px(x, y, dith(x, y, v));
        }
    }
  }
  const float hz[] = {100, 1000, 5000};
  const char* lab[] = {"100", "1K", "5K"};
  for (int k = 0; k < 3; k++) {
    int y = (int)((1.0f - bandPosOfHz(hz[k])) * (R - 1) * 3);
    fill(W - 30, y - 5, 30, 10, false);
    line(W - 30, y, W - 26, y);
    textSmall(W - 24, y - 4, lab[k]);
  }
}

// ---------------------------------------------------------------- 5 VU METERS: two needles, one per microphone
static float vuDeflect(float db) {  // classic VU scale: -20 .. +3
  float lo = powf(10.0f, -20.0f / 20.0f), hi = powf(10.0f, 3.0f / 20.0f);
  return (powf(10.0f, db / 20.0f) - lo) / (hi - lo);
}
static void vuMeter(int x0, int y0, float level, float& pos, float& vel, float& peakT, float dt, const char* label, float t) {
  const int w = 188, h = 150;
  fill(x0, y0, w, h, true);  // the light meter face
  rect(x0 - 3, y0 - 3, w + 6, h + 6);
  rect(x0 - 5, y0 - 5, w + 10, h + 10);
  const int cx = x0 + w / 2, cy = y0 + h - 14;
  const float span = 41 * PI_F / 180;
  auto pt = [&](float p, float r, int& x, int& y) {
    float ang = -PI_F / 2 - span + p * 2 * span;
    x = cx + (int)(cosf(ang) * r);
    y = cy + (int)(sinf(ang) * r);
  };
  // scale arc
  for (float p = 0; p <= 1.0f; p += 0.004f) {
    int x, y;
    pt(p, 104, x, y);
    px(x, y, false);
    if (p >= vuDeflect(0)) { pt(p, 106, x, y); px(x, y, false); pt(p, 107, x, y); px(x, y, false); pt(p, 108, x, y); px(x, y, false); }
  }
  const float marks[] = {-20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3};
  const char* labs[] = {"20", "10", "7", "5", "3", "", "", "0", "", "", "+3"};
  for (int i = 0; i < 11; i++) {
    float p = vuDeflect(marks[i]);
    int xa, ya, xb, yb;
    pt(p, 104, xa, ya);
    pt(p, labs[i][0] ? 113 : 109, xb, yb);
    line(xa, ya, xb, yb, false);
    if (labs[i][0]) {
      int xl, yl;
      pt(p, 117, xl, yl);
      textSmall(xl - (int)strlen(labs[i]) * 4, yl - 4, labs[i], false);
    }
  }
  textSmall(cx - 8, cy - 40, "VU", false);
  textSmall(x0 + 6, y0 + h - 13, label, false);
  // needle: a spring with damping, like the real thing
  float target = clamp01(powf(level, 0.85f) * 1.05f);
  float acc = (target - pos) * 220.0f - vel * 22.0f;
  vel += acc * dt;
  pos += vel * dt;
  if (pos < -0.02f) { pos = -0.02f; vel = 0; }
  if (pos > 1.04f) { pos = 1.04f; vel = 0; }
  int xn, yn;
  pt(pos, 112, xn, yn);
  thickLine(cx, cy, xn, yn, false);
  fillCircle(cx, cy, 6, false);
  // peak lamp
  if (level > 0.93f) peakT = 0.35f;
  peakT -= dt;
  int lx = x0 + w - 14, ly = y0 + h - 9;
  circle(lx, ly, 5, false);
  if (peakT > 0) fillCircle(lx, ly, 3, false);
  textSmall(lx - 44, ly - 4, "PEAK", false);
  (void)t;
}
static void ledBar(int x0, int y0, float v, float& pk, float dt, const char* label) {
  const int segs = 40;
  textSmall(x0, y0 + 1, label);
  int n = (int)(clamp01(v) * segs + 0.5f);
  if (n >= pk) pk = (float)n; else pk = fmaxf((float)n, pk - dt * 20);
  for (int s = 0; s < segs; s++) {
    int x = x0 + 24 + s * 9;
    if (s < n) fill(x, y0, 7, 10, true);
    else if (s == (int)pk) rect(x, y0, 7, 10);
    else px(x + 3, y0 + 5, true);
  }
}
static void fxVU(const AudioFrame& a, float t, float dt) {
  static float pa, va, pb, vb, ta, tb, ka, kb;
  clear(false);
  vuMeter(10, 30, a.levelA, pa, va, ta, dt, "MIC A", t);
  vuMeter(W - 10 - 188, 30, a.levelB, pb, vb, tb, dt, "MIC B", t);
  ledBar(10, 214, a.levelA, ka, dt, "A");
  ledBar(10, 232, a.levelB, kb, dt, "B");
  char s[40];
  snprintf(s, sizeof s, "BASS %3d%%  MID %3d%%  HIGH %3d%%", (int)(a.bass * 100), (int)(a.mid * 100), (int)(a.treble * 100));
  textPx((W - (int)strlen(s) * 8) / 2, 262, s);
}

// ---------------------------------------------------------------- 6 STARFIELD: warp speed follows the music
struct Star { float x, y, z; };
static Star stars[240];
static bool starsReady = false;
static void fxStars(const AudioFrame& a, float t, float dt) {
  if (!starsReady) {
    for (Star& s : stars) { s.x = rndf() * 2 - 1; s.y = rndf() * 2 - 1; s.z = 0.05f + rndf(); }
    starsReady = true;
  }
  clear(false);
  float speed = 0.22f + a.level * 0.9f + a.beat * 1.6f;
  float spin = (0.05f + a.treble * 0.5f) * dt, cs = cosf(spin), sn = sinf(spin);
  for (Star& s : stars) {
    float zPrev = s.z;
    s.z -= speed * dt;
    float x = s.x * cs - s.y * sn, y = s.x * sn + s.y * cs;
    s.x = x; s.y = y;
    int sx = 200 + (int)(s.x / s.z * 110), sy = 150 + (int)(s.y / s.z * 110);
    if (s.z <= 0.03f || sx < -20 || sx > W + 20 || sy < -20 || sy > H + 20) {
      s.x = rndf() * 2 - 1; s.y = rndf() * 2 - 1; s.z = 0.8f + rndf() * 0.3f;
      continue;
    }
    float zTail = fminf(zPrev + speed * 0.05f, 1.2f);
    int tx = 200 + (int)(s.x / zTail * 110), ty = 150 + (int)(s.y / zTail * 110);
    if (speed > 0.6f) line(tx, ty, sx, sy);
    int size = s.z < 0.2f ? 3 : (s.z < 0.45f ? 2 : 1);
    fill(sx, sy, size, size, true);
  }
  (void)t;
}

// ---------------------------------------------------------------- 7 HYPERCUBE: a 4D cube turning through 3D
static void fxHyper(const AudioFrame& a, float dt) {
  static float ph1, ph2, ph3, ph4;
  float sp = 0.5f + a.level * 1.6f + a.beat * 1.2f;
  ph1 += dt * 0.55f * sp; ph2 += dt * 0.37f * sp; ph3 += dt * 0.23f * sp; ph4 += dt * 0.16f;
  clear(false);
  int sx[16], sy[16];
  float wv[16];
  float scale = 66 + a.beat * 12 + a.bass * 8;
  for (int i = 0; i < 16; i++) {
    float v[4] = {(i & 1) ? .6f : -.6f, (i & 2) ? .6f : -.6f, (i & 4) ? .6f : -.6f, (i & 8) ? .6f : -.6f};
    auto rot = [&](int p, int q, float ang) {
      float c = cosf(ang), s = sinf(ang), x = v[p] * c - v[q] * s, y = v[p] * s + v[q] * c;
      v[p] = x; v[q] = y;
    };
    rot(0, 3, ph1); rot(1, 3, ph2); rot(2, 3, ph3); rot(0, 1, ph4); rot(1, 2, ph4 * 0.7f);
    float k = 3.2f / (3.2f - v[3]);
    float x = v[0] * k, y = v[1] * k, z = v[2] * k;
    float p = 4.0f / (4.0f + z);
    sx[i] = 200 + (int)(x * p * scale);
    sy[i] = 150 + (int)(y * p * scale);
    wv[i] = v[3];
  }
  for (int i = 0; i < 16; i++)
    for (int b = 0; b < 4; b++) {
      int j = i ^ (1 << b);
      if (j < i) continue;
      if (wv[i] + wv[j] > 0) thickLine(sx[i], sy[i], sx[j], sy[j]);
      else line(sx[i], sy[i], sx[j], sy[j]);
    }
  for (int i = 0; i < 16; i++) fillCircle(sx[i], sy[i], wv[i] > 0 ? 4 : 2);
}

// ---------------------------------------------------------------- 8 PLASMA: sine plasma, Bayer-dithered
static int8_t SIN8[256];
static uint8_t* plasmaDist = nullptr;  // 200 x 150
static bool sinReady = false;
static void makeSin() {
  for (int i = 0; i < 256; i++) SIN8[i] = (int8_t)lrintf(sinf(i * 2 * PI_F / 256) * 127);
  sinReady = true;
}
static void fxPlasma(const AudioFrame& a, float dt) {
  static float p1, p2, p3, p4;
  if (!sinReady) makeSin();
  const int w = 200, h = 150;
  if (!plasmaDist) {
    plasmaDist = (uint8_t*)bigAlloc(w * h);
    if (!plasmaDist) return;
    for (int y = 0; y < h; y++)
      for (int x = 0; x < w; x++) plasmaDist[y * w + x] = (uint8_t)(sqrtf((float)((x - 100) * (x - 100) + (y - 75) * (y - 75))) * 2.2f);
  }
  float sp = 1.0f + a.level * 2.5f + a.beat * 3.0f;
  p1 += dt * 40 * sp; p2 += dt * 31 * sp; p3 += dt * 23 * sp; p4 += dt * 57 * sp;
  int t1 = (int)p1, t2 = (int)p2, t3 = (int)p3, t4 = (int)p4;
  // the sum of four sines (-508..508) becomes rings of light and dark; the bass shifts the rings
  static float lut[1024];
  float shift = p1 * 0.02f + a.bass * 1.5f, bands = 1.6f + a.mid * 0.8f;
  for (int i = 0; i < 1024; i++) lut[i] = 0.5f + 0.5f * sinf((i - 512) / 508.0f * PI_F * bands + shift);
  for (int y = 0; y < h; y++) {
    int sy = SIN8[(y * 3 + t2) & 255];
    for (int x = 0; x < w; x++) {
      int v = SIN8[(x * 2 + t1) & 255] + sy + SIN8[((x + y) * 2 + t3) & 255] + SIN8[(plasmaDist[y * w + x] + t4) & 255];
      float f = lut[v + 512];
      int X = x * 2, Y = y * 2;
      px(X, Y, dith(X, Y, f)); px(X + 1, Y, dith(X + 1, Y, f));
      px(X, Y + 1, dith(X, Y + 1, f)); px(X + 1, Y + 1, dith(X + 1, Y + 1, f));
    }
  }
}

// ---------------------------------------------------------------- 9 TUNNEL: flying through a checkered tube
static uint8_t* tunAng = nullptr;   // 300 x 225 virtual view, half resolution
static uint8_t* tunDep = nullptr;
static uint8_t* tunShade = nullptr;
static void fxTunnel(const AudioFrame& a, float t, float dt) {
  static float move, turn;
  const int LW = 300, LH = 225, w = 200, h = 150;
  if (!tunAng) {
    tunAng = (uint8_t*)bigAlloc(LW * LH);
    tunDep = (uint8_t*)bigAlloc(LW * LH);
    tunShade = (uint8_t*)bigAlloc(LW * LH);
    if (!tunAng || !tunDep || !tunShade) return;
    for (int y = 0; y < LH; y++)
      for (int x = 0; x < LW; x++) {
        float dx = x - LW / 2.0f, dy = (y - LH / 2.0f) * 1.0f, r = sqrtf(dx * dx + dy * dy) + 0.5f;
        tunAng[y * LW + x] = (uint8_t)(int)((atan2f(dy, dx) / (2 * PI_F) + 0.5f) * 256.0f * 2);
        tunDep[y * LW + x] = (uint8_t)(int)(2400.0f / r);
        tunShade[y * LW + x] = (uint8_t)(clamp01((r - 8) / 115.0f) * 255);
      }
  }
  move += dt * (70 + a.level * 160 + a.beat * 120);
  turn += dt * (14 + a.bass * 50);
  int ox = (LW - w) / 2 + (int)(sinf(t * 0.7f) * 44), oy = (LH - h) / 2 + (int)(cosf(t * 0.53f) * 32);
  int mv = (int)move, tn = (int)turn;
  for (int y = 0; y < h; y++) {
    const int base = (y + oy) * LW + ox;
    for (int x = 0; x < w; x++) {
      int i = base + x;
      int u = (tunAng[i] + tn) & 255, v = (tunDep[i] + mv) & 255;
      bool tile = ((u >> 5) ^ (v >> 5)) & 1;
      float f = (tile ? 0.95f : 0.22f) * (tunShade[i] / 255.0f);
      int X = x * 2, Y = y * 2;
      px(X, Y, dith(X, Y, f)); px(X + 1, Y, dith(X + 1, Y, f));
      px(X, Y + 1, dith(X, Y + 1, f)); px(X + 1, Y + 1, dith(X + 1, Y + 1, f));
    }
  }
}

// ---------------------------------------------------------------- 10 LIFE: Conway's Game of Life, beats drop gliders
static const int LW_ = 100, LH_ = 75;
static uint8_t lifeA[LH_][LW_], lifeB[LH_][LW_], lifeTrail[LH_][LW_];
static bool lifeReady = false;
static void lifeSet(int x, int y) { lifeA[(y + LH_) % LH_][(x + LW_) % LW_] = 1; }
static void lifeSeed(float density) {
  for (int y = 0; y < LH_; y++) for (int x = 0; x < LW_; x++) lifeA[y][x] = rndf() < density;
}
static void lifeDrop() {
  int x = rnd() % LW_, y = rnd() % LH_, kind = rnd() % 4, sx = (rnd() & 1) ? 1 : -1, sy = (rnd() & 1) ? 1 : -1;
  if (kind == 0) {  // glider
    const int g[5][2] = {{1, 0}, {2, 1}, {0, 2}, {1, 2}, {2, 2}};
    for (auto& p : g) lifeSet(x + p[0] * sx, y + p[1] * sy);
  } else if (kind == 1) {  // R-pentomino
    const int g[5][2] = {{1, 0}, {2, 0}, {0, 1}, {1, 1}, {1, 2}};
    for (auto& p : g) lifeSet(x + p[0] * sx, y + p[1] * sy);
  } else if (kind == 2) {  // lightweight spaceship
    const int g[9][2] = {{1, 0}, {4, 0}, {0, 1}, {0, 2}, {4, 2}, {0, 3}, {1, 3}, {2, 3}, {3, 3}};
    for (auto& p : g) lifeSet(x + p[0] * sx, y + p[1] * sy);
  } else {
    for (int j = 0; j < 6; j++) for (int i = 0; i < 6; i++) if (rnd() & 1) lifeSet(x + i, y + j);
  }
}
static void fxLife(const AudioFrame& a, float dt) {
  static float acc;
  static uint32_t lastBeats = 0;
  static int lastPop = -1, samePop = 0;
  if (!lifeReady) { lifeSeed(0.22f); lifeReady = true; }
  if (a.beats != lastBeats) {
    int n = 1 + (int)(a.beat * 2);
    for (int i = 0; i < n; i++) lifeDrop();
    lastBeats = a.beats;
  }
  acc += dt;
  float stepT = 0.11f - a.level * 0.06f;
  while (acc > stepT) {
    acc -= stepT;
    int pop = 0;
    for (int y = 0; y < LH_; y++)
      for (int x = 0; x < LW_; x++) {
        int n = 0;
        for (int dy = -1; dy <= 1; dy++)
          for (int dx = -1; dx <= 1; dx++)
            if (dx || dy) n += lifeA[(y + dy + LH_) % LH_][(x + dx + LW_) % LW_];
        uint8_t alive = lifeA[y][x] ? (n == 2 || n == 3) : (n == 3);
        lifeB[y][x] = alive;
        pop += alive;
        if (lifeA[y][x] && !alive) lifeTrail[y][x] = 255;
        else if (lifeTrail[y][x] > 40) lifeTrail[y][x] -= 40;
        else lifeTrail[y][x] = 0;
      }
    memcpy(lifeA, lifeB, sizeof lifeA);
    samePop = (pop == lastPop) ? samePop + 1 : 0;
    lastPop = pop;
    if (pop < 40 || samePop > 60) { lifeSeed(0.18f); samePop = 0; }
  }
  clear(false);
  for (int y = 0; y < LH_; y++)
    for (int x = 0; x < LW_; x++) {
      if (lifeA[y][x]) fill(x * 4, y * 4, 3, 3, true);
      else if (lifeTrail[y][x]) px(x * 4 + 1, y * 4 + 1, true);
    }
}

// ---------------------------------------------------------------- 11 CHAR RAIN: DOS characters pouring down
struct Drop { float head, speed; int len; };
static Drop drops[COLS];
static uint8_t rainCh[ROWS][COLS];
static bool rainReady = false;
static const char RAIN_SET[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ#$%&*+=<>?/\\|@";
static uint8_t rainChar() {
  uint32_t r = rnd() % 60;
  if (r < sizeof(RAIN_SET) - 1) return (uint8_t)RAIN_SET[r];
  const uint8_t extra[] = {0xF0, 0xFE, 0x10, 0x11, 0xF8, 0xB3, 0xC4, 0xBA, 0xCD, 0xB1};
  return extra[r % 10];
}
static void dropReset(Drop& d, bool anywhere) {
  d.head = anywhere ? -(float)(rnd() % 30) : -(float)(rnd() % 6);
  d.speed = 5 + rndf() * 11;
  d.len = 4 + rnd() % 12;
}
static void fxRain(const AudioFrame& a, float dt) {
  static uint32_t lastBeats = 0;
  static int wordCol = -1;
  static float wordHead = 0;
  if (!rainReady) {
    for (Drop& d : drops) dropReset(d, true);
    for (int r = 0; r < ROWS; r++) for (int c = 0; c < COLS; c++) rainCh[r][c] = rainChar();
    rainReady = true;
  }
  if (a.beats != lastBeats) {
    lastBeats = a.beats;
    for (int i = 0; i < 4; i++) { Drop& d = drops[rnd() % COLS]; d.head = 0; d.speed = 12 + rndf() * 10; }
    if (wordCol < 0 && (a.beats % 8) == 0) { wordCol = rnd() % COLS; wordHead = 0; }
  }
  float sp = 0.55f + a.level * 1.4f;
  for (int i = 0; i < 12; i++) rainCh[rnd() % ROWS][rnd() % COLS] = rainChar();  // glyphs flicker
  clear(false);
  for (int c = 0; c < COLS; c++) {
    Drop& d = drops[c];
    d.head += d.speed * sp * dt;
    if (d.head - d.len > ROWS) dropReset(d, false);
    int hr = (int)d.head;
    for (int k = 0; k <= d.len; k++) {
      int r = hr - k;
      if (r < 0 || r >= ROWS) continue;
      if (k == 0) cell(c, r, rainCh[r][c], true);
      else if (k < d.len * 2 / 3) cell(c, r, rainCh[r][c]);
      else cell(c, r, k == d.len ? 0xB0 : 0xB1);
    }
  }
  if (wordCol >= 0) {  // now and then a column spells it out
    static const char* WORD = "ERROR-DOS";
    wordHead += 9 * dt;
    int n = (int)wordHead;
    for (int i = 0; i < 9 && i <= n; i++) {
      int r = 4 + i;
      if (r < ROWS) cell(wordCol, r, (uint8_t)WORD[i], i == n);
    }
    if (wordHead > 16) wordCol = -1;
  }
}

// ---------------------------------------------------------------- 12 BLOBS: metaballs, each one listening to its own part of the sound
static void fxBlobs(const AudioFrame& a, float t) {
  const int w = 200, h = 150, n = 5;
  float bx[n], by[n], r2[n];
  const float fa[n] = {0.31f, 0.47f, 0.23f, 0.38f, 0.52f}, fb[n] = {0.41f, 0.29f, 0.37f, 0.53f, 0.33f};
  const float bandPos[n] = {0.05f, 0.25f, 0.45f, 0.65f, 0.85f};
  for (int i = 0; i < n; i++) {
    bx[i] = 100 + 72 * sinf(t * fa[i] + i * 1.3f);
    by[i] = 75 + 52 * sinf(t * fb[i] + i * 2.1f);
    float r = 13 + bandAt(a, bandPos[i]) * 15 + a.beat * 5;
    r2[i] = r * r;
  }
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      float f = 0;
      for (int i = 0; i < n; i++) {
        float dx = x - bx[i], dy = y - by[i];
        f += r2[i] / (dx * dx + dy * dy + 1.0f);
      }
      int X = x * 2, Y = y * 2;
      if (f >= 1.0f) {
        bool ring = f < 1.12f;  // a dark contour just inside the edge
        fill(X, Y, 2, 2, !ring);
      } else {
        float g = clamp01((f - 0.45f) / 0.55f) * 0.45f;  // glow
        px(X, Y, dith(X, Y, g)); px(X + 1, Y, dith(X + 1, Y, g));
        px(X, Y + 1, dith(X, Y + 1, g)); px(X + 1, Y + 1, dith(X + 1, Y + 1, g));
      }
    }
}

// ----------------------------------------------------------------

void fxDraw(int mode, const AudioFrame& a, float t, float dt) {
  if (dt > 0.2f) dt = 0.2f;
  switch (mode) {
    case FX_SPECTRUM: fxSpectrum(a, dt); break;
    case FX_SCOPE: fxScope(a); break;
    case FX_RADIAL: fxRadial(a, t); break;
    case FX_WATERFALL: fxWaterfall(a); break;
    case FX_VU: fxVU(a, t, dt); break;
    case FX_STARS: fxStars(a, t, dt); break;
    case FX_HYPER: fxHyper(a, dt); break;
    case FX_PLASMA: fxPlasma(a, dt); break;
    case FX_TUNNEL: fxTunnel(a, t, dt); break;
    case FX_LIFE: fxLife(a, dt); break;
    case FX_RAIN: fxRain(a, dt); break;
    default: fxBlobs(a, t); break;
  }
}

// the battery, always on: top right (on the SPECTRUM frame's top line there); in the HUD bar while that shows
void batteryDraw(int mode) {
  if (mode == FX_SPECTRUM) {
    int bx = battery::drawRight((COLS - 2) * 8 - 2, TOP + 2, px, true, 1);
    fill(bx - 5, TOP + 1, 4, 13, false);  // a gap in the frame line, like the other labels
  } else battery::drawRight(W - 3, 2, px, true, 1);
}

void hudDraw(const HudInfo& hd) {
  bar(0, true);
  char s[48];
  snprintf(s, sizeof s, "\xF0 VISUAL %02d/%02d %s", hd.mode + 1, FX_COUNT, fxName(hd.mode));
  text(1, 0, s, true);
  int bx = battery::drawRight((COLS - 1) * 8 - 2, TOP + 1, px, false, 2);  // dark on the light bar
  int lastCol = bx / 8 - 2;
  if (!hd.micOk) {
    textRight(lastCol, 0, "NO MIC", true);
  } else {
    // AUTO ▐████░░▌
    int c = lastCol - 7;
    cell(c, 0, '[', true);
    int n = (int)(hd.level * 6 + 0.5f);
    for (int i = 0; i < 6; i++) cell(c + 1 + i, 0, i < n ? 0xFE : '-', true);
    cell(c + 7, 0, ']', true);
    if (hd.autoOn && 1 + textLen(s) < c - 5) text(c - 5, 0, "AUTO", true);  // when there is room
  }
}
