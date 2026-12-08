// RLCD board: Home Front's colour picture (index buffer + colour table + photo plane) -> the ST7305's 1-bit layout.
// Header-only and plain C++, so a PC test can use the very same code (see lcd_rlcd.cpp for the screen itself).
#pragma once
#include <stdint.h>
#include <string.h>

#define MONO_W 400
#define MONO_H 300
#define MONO_BYTES (MONO_W * MONO_H / 8)

// brightness (0-255) of an RGB565 colour
static inline int monoLum565(uint16_t c) {
  int r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
  return (r * 527 * 77 + g * 259 * 150 + b * 527 * 29) >> 14;   // r,g,b back to 0-255, then 0.30 R + 0.59 G + 0.11 B
}
// how much white (0-64) for Home Front's own colours: its DOS ramps run from about 0 to 180, so 130 and up is solid
// white, under 20 black, the dim steps in between a pattern
static inline int monoLevelUi(int lum) { int v = (lum - 20) * 64 / 110; return v < 0 ? 0 : (v > 64 ? 64 : v); }
// photos and video: the whole range, a little contrast
static inline int monoLevelPic(int lum) { int v = (lum - 10) * 64 / 225; return v < 0 ? 0 : (v > 64 ? 64 : v); }

static const uint8_t MONO_BAYER[64] = {
   0, 32,  8, 40,  2, 34, 10, 42, 48, 16, 56, 24, 50, 18, 58, 26,
  12, 44,  4, 36, 14, 46,  6, 38, 60, 28, 52, 20, 62, 30, 54, 22,
   3, 35, 11, 43,  1, 33,  9, 41, 51, 19, 59, 27, 49, 17, 57, 25,
  15, 47,  7, 39, 13, 45,  5, 37, 63, 31, 55, 23, 61, 29, 53, 21};

// fb: MONO_W x MONO_H colour numbers; lut: number (0-63) -> RGB565; plane: RGB565 picture for number 255 (or null).
// flip: turned round. out: MONO_BYTES, the ST7305 landscape layout (Waveshare's): byte (x/2)*75 + (299-y)/4,
// bit 7 - ((299-y)%4*2 + x%2), 1 = white.
static inline void monoPack(const uint8_t* fb, const uint16_t* lut, const uint16_t* plane, bool flip, uint8_t* out) {
  uint8_t lev[256] = {};
  for (int i = 0; i < 64; i++) lev[i] = (uint8_t)monoLevelUi(monoLum565(lut[i]));
  memset(out, 0, MONO_BYTES);
  for (int y = 0; y < MONO_H; y++) {
    const int ty = flip ? MONO_H - 1 - y : y, iy = MONO_H - 1 - ty, by = iy >> 2, sh = 6 - ((iy & 3) << 1);
    const uint8_t* row = fb + y * MONO_W;
    const uint16_t* prow = plane ? plane + y * MONO_W : nullptr;
    const uint8_t* bay = MONO_BAYER + ((ty & 7) << 3);
    for (int x = 0; x < MONO_W; x++) {
      const int tx = flip ? MONO_W - 1 - x : x;
      const uint8_t ix = row[x];
      const int v = (ix == 255 && prow) ? monoLevelPic(monoLum565(prow[x])) : lev[ix];
      if (v > bay[tx & 7]) out[(tx >> 1) * (MONO_H / 4) + by] |= (uint8_t)(1 << (sh + 1 - (tx & 1)));
    }
  }
}
