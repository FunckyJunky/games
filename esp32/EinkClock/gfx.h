// gfx.h: the clock's 250x122 1-bit drawing surface (landscape, as you look at the board with the dial on the right).
// Bit 1 = black ink. epd.cpp turns it into what the screen chip wants (rotated, inverted, flipped).
// No Arduino in here: sim/ builds the same file on a PC to draw the faces into PNGs.
#pragma once
#include <stdint.h>
#include "gfxfont.h"

namespace g {

constexpr int W = 250, H = 122, STRIDE = 32;
extern uint8_t fb[H * STRIDE];

enum { WHITE = 0, BLACK = 1, FLIP = 2 };
// Patterns for "grey" (BLACK ink only lands where the pattern has a dot):
enum { SOLID = 0, HALF = 1, QUARTER = 2, THREEQ = 3, HLINES = 4, DIAG = 5, SPARSE = 6 };

void clear(int ink = WHITE);
void setPattern(int p);
void px(int x, int y, int ink);
bool get(int x, int y);
void hline(int x, int y, int w, int ink);
void vline(int x, int y, int h, int ink);
void fill(int x, int y, int w, int h, int ink);
void rect(int x, int y, int w, int h, int ink, int th = 1);
void fillRound(int x, int y, int w, int h, int r, int ink);
void roundRect(int x, int y, int w, int h, int r, int ink, int th = 1);
void line(int x0, int y0, int x1, int y1, int ink);
void thick(float x0, float y0, float x1, float y1, float w, int ink, bool roundCaps = true);
void circle(int cx, int cy, int r, int ink);
void fillCircle(float cx, float cy, float r, int ink);
void ring(float cx, float cy, float r0, float r1, int ink);
// a thick arc from a0 to a1 degrees, clockwise from 12 o'clock
void arc(float cx, float cy, float r0, float r1, float a0, float a1, int ink);
void tri(float x0, float y0, float x1, float y1, float x2, float y2, int ink);
void poly(const float* xy, int n, int ink);  // n points, even-odd fill
void dotted(int x0, int y0, int x1, int y1, int gap, int ink);
void invert(int x, int y, int w, int h);

// text with a GFX font; y is the baseline. UTF-8: Ä Ö Ü ä ö ü ß é ë ° · work in the full fonts.
int textW(const GFXfont* f, const char* s);
int capH(const GFXfont* f);  // height of 'H' (or '0' for digit-only fonts)
int text(const GFXfont* f, int x, int y, const char* s, int ink = BLACK);
int textC(const GFXfont* f, int cx, int y, const char* s, int ink = BLACK);
int textR(const GFXfont* f, int rx, int y, const char* s, int ink = BLACK);
// text with a outline: ink inside, halo around it (for text over patterns/pictures)
void textHalo(const GFXfont* f, int x, int y, const char* s, int ink, int halo);

// the 8x8 PC font (DOS screens), scaled
void text8(int x, int y, const char* s, int scale = 1, int ink = BLACK);
int text8W(const char* s, int scale = 1);
bool font8Bit(uint8_t ch, int row, int col);  // one pixel of the 8x8 font

// 5x7 block digits ('0'-'9', ':', ' '): each dot is a bw x bh block with gap px between
int blockW(char ch, int bw, int gap);
void blockChar(int x, int y, char ch, int bw, int bh, int gap, int ink, int offInk = -1, bool round = false);

}  // namespace g
