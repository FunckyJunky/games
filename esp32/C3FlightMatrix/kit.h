// kit.h: the small shared pieces of FLIGHT MATRIX: colours as floats, random numbers, tiling value noise, a sine table.
// No Arduino in here, so flight.h also builds on a computer (sim/).
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>

#define W 16
#define H 16

struct Col { float r, g, b; };
static inline Col col(float r, float g, float b) { Col c = { r, g, b }; return c; }
static inline Col cmul(Col a, float s) { return col(a.r * s, a.g * s, a.b * s); }
static inline Col cadd(Col a, Col b) { return col(a.r + b.r, a.g + b.g, a.b + b.b); }
static inline Col cmix(Col a, Col b, float t) { return col(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t); }
static inline float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline int32_t ifloor(float v) { int32_t i = (int32_t)v; return (v < (float)i) ? i - 1 : i; }

Col outBuf[H][W];                                     // the picture: x 0..15 left to right, y 0..15 top to bottom

uint32_t rngState = 0x9E3779B9u;
static inline float frand() {
  rngState ^= rngState << 13; rngState ^= rngState >> 17; rngState ^= rngState << 5;
  return (rngState & 0xFFFFFF) * (1.0f / 16777215.0f);
}
static inline int rndi(int n) { return (int)(frand() * n) % n; }
static inline uint32_t hash32(uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }

// value noise that tiles every `per` lattice cells (the world wraps round)
static float noiseT(float x, float y, int per, uint32_t seed) {
  int32_t ix = ifloor(x), iy = ifloor(y);
  float fx = x - ix, fy = y - iy;
  fx = fx * fx * (3.f - 2.f * fx);
  fy = fy * fy * (3.f - 2.f * fy);
  auto hv = [&](int32_t a, int32_t b) {
    a = ((a % per) + per) % per; b = ((b % per) + per) % per;
    return (hash32((uint32_t)a * 374761393u + (uint32_t)b * 668265263u + seed * 2246822519u) & 0xFFFF) * (1.f / 65535.f);
  };
  float v00 = hv(ix, iy), v10 = hv(ix + 1, iy), v01 = hv(ix, iy + 1), v11 = hv(ix + 1, iy + 1);
  float a = v00 + (v10 - v00) * fx, b = v01 + (v11 - v01) * fx;
  return a + (b - a) * fy;
}

static float kSin[257];
static void kitInit() { for (int i = 0; i <= 256; i++) kSin[i] = sinf(i * 6.2831853f / 256.f); }
static inline float fsin(float a) {
  float t = a * 40.743665f;                           // 256 / 2 pi
  int32_t i = ifloor(t);
  float f = t - (float)i;
  i &= 255;
  return kSin[i] + (kSin[i + 1] - kSin[i]) * f;
}
static inline float fcos(float a) { return fsin(a + 1.5707963f); }
static inline float wrapAng(float a) { while (a > 3.14159265f) a -= 6.2831853f; while (a < -3.14159265f) a += 6.2831853f; return a; }
