// MUSIC.EXE text: two Oswald bitmap fonts (fontdata.h, made by tools/mkfont.py) with UTF-8 titles (Latin, accents,
// Cyrillic). Small text is drawn straight; the big font goes into a TextBitmap that the effects scale, bend and sample.
#pragma once
#include <stdint.h>

struct FtGlyph { uint16_t cp; uint8_t w, h; int8_t ox, oy; uint8_t adv; uint32_t off; };  // oy: from the top of the ascent
struct FtFont { const FtGlyph* g; int n; const uint8_t* d; int ascent, descent; };

extern const FtFont& FONT_BIG;
extern const FtFont& FONT_SMALL;

uint32_t utf8Next(const char*& s);                 // next code point (0 at the end)
const FtGlyph* ftFind(const FtFont& f, uint32_t cp);  // unknown characters -> '?'
bool ftBit(const FtFont& f, const FtGlyph* g, int x, int y);
int  ftWidth(const FtFont& f, const char* s);
// draws with the top of the ascent at y; returns the x after the text
int  ftDraw(const FtFont& f, int x, int y, const char* s, bool lit = true);
// fits in maxW (cut with "..."), left / centred / right at x (align -1 / 0 / 1)
void ftDrawFit(const FtFont& f, int x, int y, int maxW, const char* s, bool lit = true, int align = -1);
// one glyph turned by ang (radians) around its centre, at (cx, cy), scaled by sc
void ftGlyphRot(const FtFont& f, uint32_t cp, float cx, float cy, float ang, float sc, bool lit = true);

// a line of big text as a 1-bit picture, with where each letter sits
struct TextBitmap {
  static const int MAXW = 4096, MAXL = 96;
  uint8_t* bits = nullptr;   // MAXW/8 bytes a row
  int w = 0, h = 0, base = 0;  // size used, baseline (of the first line)
  int rows = 0;                // rows allocated
  int lines = 1, lineH = 0;    // 1 or 2 lines; the second starts lineH below the first
  int n = 0;                   // letters
  int16_t lx[MAXL], lw[MAXL];  // each letter's x and advance
  uint8_t ly[MAXL];            // each letter's line
  uint32_t lcp[MAXL];
  inline bool get(int x, int y) const {
    return (unsigned)x < (unsigned)w && (unsigned)y < (unsigned)h && (bits[y * (MAXW / 8) + (x >> 3)] & (0x80 >> (x & 7)));
  }
};
// wrap: break into two centred lines at the space nearest the middle (if there is one)
void tbBuild(TextBitmap& tb, const FtFont& f, const char* s, bool wrap = false);
// smoothed coverage (0..1) of the square of side `step` (in text pixels) at (u, v)
float tbCover(const TextBitmap& tb, float u, float v, float step);
// draws tb centred at (cx, cy), scaled; cover above `cut` is solid, below it dithered by `soft` (0 = no soft edge)
void tbDraw(const TextBitmap& tb, float cx, float cy, float scale, bool lit = true, float soft = 0.0f);
// the scale that fits tb into maxW x maxH (never above maxScale)
float tbFit(const TextBitmap& tb, float maxW, float maxH, float maxScale = 1.0f);

// text helpers
void fmtTime(char* out, int n, float s);  // 3:07 / 1:02:03
