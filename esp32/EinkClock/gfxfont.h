// gfxfont.h: the font layout of the Adafruit GFX library (same fields and meaning; the offsets are 16-bit here so
// glyphs can be taller than 128 px), so fonts.h needs no library.
#pragma once
#include <stdint.h>
#ifndef PROGMEM
#define PROGMEM
#endif

typedef struct {
  uint16_t bitmapOffset;  // index of the glyph's first byte in the font's bitmap
  uint8_t width, height;  // bitmap size in pixels
  uint8_t xAdvance;       // how far the pen moves on
  int16_t xOffset;        // from the pen to the bitmap's top-left corner
  int16_t yOffset;        // (yOffset is negative: the baseline is under the glyph). int16, not Adafruit's int8: big digits
} GFXglyph;

typedef struct {
  uint8_t* bitmap;
  GFXglyph* glyph;
  uint16_t first, last;
  uint8_t yAdvance;
} GFXfont;
