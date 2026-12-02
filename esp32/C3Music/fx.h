// fx.h: global filters over every MUSIC scene of the 16x16 LED matrix, reacting to the music.
//   COLOUR     HUE DRIFT  NEON  DUOTONE  THERMAL  INVERT
//   GRAPHIC    MIRROR  QUAD  PIXELS  GLITCH  SCANLINES
//   ANIMATION  TRAILS  ZOOM  SPIN  WOBBLE  FEEDBACK
// fxApply() works on an RGB float picture (16x16x3, 0..255, row by row, y down).
// on: which filters (bit i = FX_NAMES[i]), amt 0..1 how strong, react 0..1: 0 = steady, 1 = only with the music.
// Needs scenes3d.h first (S3D, s3dPal). Its two pictures (this one and the last, 16-bit) are made on the heap
// the first time a filter is used: 3 KB.
#pragma once
#include <math.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>

#define FX_COUNT 15
static const char* const FX_NAMES[FX_COUNT] = {"HUE DRIFT", "NEON", "DUOTONE", "THERMAL", "INVERT",
                                               "MIRROR", "QUAD", "PIXELS", "GLITCH", "SCANLINES",
                                               "TRAILS", "ZOOM", "SPIN", "WOBBLE", "FEEDBACK"};
enum { FX_HUE = 1 << 0, FX_NEON = 1 << 1, FX_DUO = 1 << 2, FX_THERMAL = 1 << 3, FX_INVERT = 1 << 4,
       FX_MIRROR = 1 << 5, FX_QUAD = 1 << 6, FX_PIXELS = 1 << 7, FX_GLITCH = 1 << 8, FX_SCAN = 1 << 9,
       FX_TRAILS = 1 << 10, FX_ZOOM = 1 << 11, FX_SPIN = 1 << 12, FX_WOBBLE = 1 << 13, FX_FEEDBACK = 1 << 14 };
// a few that go well together, for FILTER ROULETTE
static const uint16_t FX_COMBOS[] = {
  FX_HUE, FX_NEON | FX_TRAILS, FX_QUAD, FX_MIRROR | FX_HUE, FX_FEEDBACK, FX_DUO | FX_SCAN, FX_THERMAL | FX_ZOOM,
  FX_GLITCH | FX_NEON, FX_SPIN | FX_TRAILS, FX_WOBBLE | FX_HUE, FX_PIXELS | FX_NEON, FX_INVERT | FX_QUAD,
  FX_FEEDBACK | FX_SPIN, FX_ZOOM | FX_MIRROR, FX_TRAILS | FX_WOBBLE | FX_DUO, FX_SCAN | FX_GLITCH, 0};
#define FX_NCOMBOS (sizeof(FX_COMBOS) / sizeof(FX_COMBOS[0]))

namespace fx {
static uint16_t *src, *prev;                          // x100
static float spinA = 0;
static int glLeft = 0, glSplit = 0, glN = 0; static int8_t glRows[4][3];
static uint32_t seed = 12345;
static inline float rnd() { seed = seed * 1103515245u + 12345u; return ((seed >> 8) & 0xFFFFFF) / 16777216.f; }
static inline float mixf(float a, float b, float u) { return a + (b - a) * u; }
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }

static void keep(uint16_t* d, const float* fb) {      // a picture, 16-bit
  for (int i = 0; i < 768; i++) { float v = fb[i] * 100.f; d[i] = v <= 0 ? 0 : v >= 65000.f ? 65000 : (uint16_t)v; }
}
static inline void pix(float* o, const uint16_t* b, int i) { o[0] = b[i] * 0.01f; o[1] = b[i + 1] * 0.01f; o[2] = b[i + 2] * 0.01f; }
static void sample(const uint16_t* b, float fx, float fy, float* o) {   // between pixels, black outside
  int x0 = (int)floorf(fx), y0 = (int)floorf(fy); float ax = fx - x0, ay = fy - y0;
  o[0] = o[1] = o[2] = 0;
  for (int k = 0; k < 4; k++) {
    int x = x0 + (k & 1), y = y0 + (k >> 1); if ((unsigned)x > 15 || (unsigned)y > 15) continue;
    float w = (k & 1 ? ax : 1 - ax) * (k >> 1 ? ay : 1 - ay) * 0.01f; const uint16_t* p = b + (y * 16 + x) * 3;
    o[0] += p[0] * w; o[1] += p[1] * w; o[2] += p[2] * w;
  }
}
// fb <- fb seen through a map: for every pixel, where to look
template <typename F> static void warp(float* fb, F map) {
  keep(src, fb);
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) { float sx, sy; map(x, y, sx, sy); sample(src, sx, sy, fb + (y * 16 + x) * 3); }
}
static inline float lum(const float* p) { return p[0] * 0.3f + p[1] * 0.59f + p[2] * 0.11f; }
}  // namespace fx

static void fxApply(float* fb, const S3D& S, uint16_t on, float a, float r) {
  using namespace fx;
  if (!src) { src = (uint16_t*)calloc(768 * 2, sizeof(uint16_t)); if (!src) return; prev = src + 768; }
  const float C = 7.5f;
  auto drive = [&](float m) { return mixf(1, m, r); };              // steady when react is 0, only the music when 1
  // --- move ---
  if (on & FX_ZOOM) { float z = 1 + a * (0.12f + 0.55f * drive(S.kick)); warp(fb, [&](int x, int y, float& sx, float& sy) { sx = C + (x - C) / z; sy = C + (y - C) / z; }); }
  if (on & FX_SPIN) {
    spinA += S.dt * a * (0.5f + r * S.kick * 5); if (spinA > 6283.f) spinA -= 6283.1853f;
    float c = cosf(spinA), s = sinf(spinA);
    warp(fb, [&](int x, int y, float& sx, float& sy) { float dx = x - C, dy = y - C; sx = C + dx * c - dy * s; sy = C + dx * s + dy * c; });
  }
  if (on & FX_WOBBLE) {
    float w = a * 1.6f * drive(0.25f + S.vol * 1.2f + S.kick * 0.5f);
    warp(fb, [&](int x, int y, float& sx, float& sy) { sx = x + sinf(y * 0.8f + S.t * 5) * w; sy = y + sinf(x * 0.6f + S.t * 3.7f) * w * 0.4f; });
  }
  // --- shape ---
  if (on & FX_MIRROR) {
    bool flip = r > 0.5f && ((S.beat / 4) & 1); keep(src, fb);
    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
      int sx = flip ? (x < 8 ? 15 - x : x) : (x >= 8 ? 15 - x : x);
      pix(fb + (y * 16 + x) * 3, src, (y * 16 + sx) * 3);
    }
  }
  if (on & FX_QUAD) {
    int turn = r > 0.5f ? (S.beat & 3) : 0; keep(src, fb);   // which corner is the source turns on the beat
    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
      int sx = x < 8 ? x : 15 - x, sy = y < 8 ? y : 15 - y;
      if (turn & 1) sx = 15 - sx;
      if (turn & 2) sy = 15 - sy;
      pix(fb + (y * 16 + x) * 3, src, (sy * 16 + sx) * 3);
    }
  }
  if (on & FX_PIXELS) {
    int bs = r * S.kick > 0.45f ? 4 : 2; float k = 0.6f + a * 0.6f;   // big blocks on a strong beat
    for (int by = 0; by < 16; by += bs) for (int bx = 0; bx < 16; bx += bs) {
      float s0 = 0, s1 = 0, s2 = 0;
      for (int y = by; y < by + bs; y++) for (int x = bx; x < bx + bs; x++) { float* p = fb + (y * 16 + x) * 3; s0 += p[0]; s1 += p[1]; s2 += p[2]; }
      float n = bs * bs;
      for (int y = by; y < by + bs; y++) for (int x = bx; x < bx + bs; x++) {
        float* p = fb + (y * 16 + x) * 3, e = (x == bx + bs - 1 || y == by + bs - 1) ? 0.55f : 1;
        p[0] = s0 / n * k * e; p[1] = s1 / n * k * e; p[2] = s2 / n * k * e;
      }
    }
  }
  if (on & FX_GLITCH) {
    if (glLeft <= 0 && rnd() < a * (0.02f + mixf(0.05f, S.kick * S.kick * 0.5f + S.vol * 0.05f, r))) {
      glLeft = 2 + (int)(rnd() * 5); glN = 1 + (int)(rnd() * 4); glSplit = 1 + (int)(rnd() * 2);
      for (int k = 0; k < glN; k++) { glRows[k][0] = (int8_t)(rnd() * 16); glRows[k][1] = 1 + (int8_t)(rnd() * 4); glRows[k][2] = (int8_t)lroundf((rnd() - 0.5f) * 8); }
    }
    if (glLeft > 0) {
      glLeft--; keep(src, fb);
      for (int k = 0; k < glN; k++) for (int y = glRows[k][0]; y < 16 && y < glRows[k][0] + glRows[k][1]; y++)
        for (int x = 0; x < 16; x++) { int sx = (x - glRows[k][2] + 32) & 15; pix(fb + (y * 16 + x) * 3, src, (y * 16 + sx) * 3); }
      keep(src, fb);                                                // colour split: red one way, blue the other
      for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
        int xr = x + glSplit > 15 ? 15 : x + glSplit, xb = x - glSplit < 0 ? 0 : x - glSplit;
        fb[(y * 16 + x) * 3] = src[(y * 16 + xr) * 3] * 0.01f; fb[(y * 16 + x) * 3 + 2] = src[(y * 16 + xb) * 3 + 2] * 0.01f;
      }
    }
  }
  // --- colour ---
  if (on & FX_HUE) {
    float u = fminf(1, S.bp * 3), e = 1 - (1 - u) * (1 - u) * (1 - u);
    float h = a * (S.t * 0.25f + S.prog * 6.2832f) + r * a * ((S.beat & 1023) + e) * 0.5f;
    float c = cosf(h), s = sinf(h), k = 1 / 3.f, q = sqrtf(k);
    float m0 = c + (1 - c) * k, m1 = k * (1 - c) - q * s, m2 = k * (1 - c) + q * s;   // turn colours round the grey axis
    for (int i = 0; i < 768; i += 3) {
      float cr = fb[i], cg = fb[i + 1], cb = fb[i + 2];
      fb[i] = fmaxf(0, cr * m0 + cg * m1 + cb * m2); fb[i + 1] = fmaxf(0, cr * m2 + cg * m0 + cb * m1); fb[i + 2] = fmaxf(0, cr * m1 + cg * m2 + cb * m0);
    }
  }
  if (on & FX_NEON) {
    float sat = 1 + a * 1.5f * drive(0.4f + S.vol * 1.2f), boost = 1 + a * 0.5f * drive(S.kick);
    for (int i = 0; i < 768; i += 3) {
      float g = (fb[i] + fb[i + 1] + fb[i + 2]) / 3;
      for (int k = 0; k < 3; k++) { float v = clampf((g + (fb[i + k] - g) * sat) / 255.f, 0, 1); fb[i + k] = 255.f * powf(v, 0.75f) * boost; }
    }
  }
  if (on & FX_DUO) {
    float off = r * (S.beat / 4) * 0.17f, c0[3], c1[3]; off -= floorf(off);
    s3dPal(off, 0.9f, c0); s3dPal(fmodf(off + 0.6f, 1.f), 1, c1);
    for (int i = 0; i < 768; i += 3) {
      float l = clampf(lum(fb + i) / 200.f, 0, 1);
      for (int k = 0; k < 3; k++) { float d = l < 0.5f ? c0[k] * l * 2 : mixf(c0[k], c1[k], (l - 0.5f) * 2); fb[i + k] = mixf(fb[i + k], d, a); }
    }
  }
  if (on & FX_THERMAL) {
    static const float ramp[5][3] = {{0, 0, 0}, {60, 0, 120}, {220, 0, 60}, {255, 140, 0}, {255, 255, 160}};
    float gain = drive(0.7f + S.vol * 0.7f + S.kick * 0.3f);
    for (int i = 0; i < 768; i += 3) {
      float l = clampf(lum(fb + i) / 255.f * gain * 1.3f, 0, 0.999f) * 4; int s = (int)l; float u = l - s;
      for (int k = 0; k < 3; k++) fb[i + k] = mixf(fb[i + k], mixf(ramp[s][k], ramp[s + 1][k], u), a);
    }
  }
  if (on & FX_INVERT) {
    float k = a * drive(S.kick * S.kick);                           // the opposite colours, blacks stay black
    if (k > 0.01f) for (int i = 0; i < 768; i += 3) {
      float r0 = fminf(255, fb[i]), g0 = fminf(255, fb[i + 1]), b0 = fminf(255, fb[i + 2]);
      float s = fmaxf(r0, fmaxf(g0, b0)) + fminf(r0, fminf(g0, b0));
      fb[i] = mixf(r0, s - r0, k); fb[i + 1] = mixf(g0, s - g0, k); fb[i + 2] = mixf(b0, s - b0, k);
    }
  }
  if (on & FX_SCAN) {
    float roll = fmodf(((S.beat & 1023) + S.bp) * (r > 0.3f ? 4 : 1) * 4, 20.f) - 2;   // a bright line rolls down, faster with the beat
    for (int y = 0; y < 16; y++) {
      float dim = (y & 1) ? 1 - a * 0.65f : 1, d = y - roll, k = dim * (1 + a * 1.2f * expf(-d * d * 0.8f));
      for (int x = 0; x < 16; x++) { float* p = fb + (y * 16 + x) * 3; p[0] *= k; p[1] *= k; p[2] *= k; }
    }
  }
  // --- time ---
  if (on & FX_TRAILS) {
    float d = clampf(0.55f + a * 0.4f * drive(0.4f + S.vol * 0.8f), 0, 0.95f);
    for (int i = 0; i < 768; i++) fb[i] = fmaxf(fb[i], prev[i] * 0.01f * d);
  }
  if (on & FX_FEEDBACK) {
    float z = 0.86f, ang = 0.06f + r * S.kick * 0.15f, c = cosf(ang), s = sinf(ang), k = a * 0.8f * drive(0.4f + S.kick * 0.6f), o[3];
    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {     // the last picture, smaller and turned: a tunnel
      float dx = (x - C) / z, dy = (y - C) / z; sample(prev, C + dx * c - dy * s, C + dx * s + dy * c, o);
      float* p = fb + (y * 16 + x) * 3; p[0] += o[0] * k; p[1] += o[1] * k; p[2] += o[2] * k;
    }
  }
  for (int i = 0; i < 768; i++) { if (fb[i] > 255) fb[i] = 255; if (fb[i] < 0) fb[i] = 0; }
  keep(prev, fb);
}
