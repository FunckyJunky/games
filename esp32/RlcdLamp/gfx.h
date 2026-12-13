// RLCD 400x300 1-bit framebuffer with an ERROR-DOS text grid (shared by the RLCD programs; this copy adds
// lines, circles, Bayer dithering and free-positioned text for VISUAL.EXE).
// Bit 1 = "lit" (light text in DOS colours). PAPER mode just inverts it when it goes to the screen.
// Text grid: 50 columns x 18 rows of 8x16 cells, starting 6 px from the top (the rest is the dark DOS border).
// Characters 0x80-0xFF follow code page 437 for the box-drawing, block and shade characters this program uses.
#pragma once
#include <stdint.h>

namespace gfx {

constexpr int W = 400, H = 300, STRIDE = W / 8;
constexpr int COLS = 50, ROWS = 18, TOP = 6;

extern uint8_t fb[H * STRIDE];

void clear(bool lit = false);
void px(int x, int y, bool lit);
bool get(int x, int y);
void fill(int x, int y, int w, int h, bool lit);
// level 1 = light shade (25 %), 2 = medium (50 %), 3 = dark (75 %); only sets the lit pixels of the pattern
void shade(int x, int y, int w, int h, int level);

void cell(int col, int row, uint8_t ch, bool inv = false);
void text(int col, int row, const char* s, bool inv = false);
int  textLen(const char* s);
void textRight(int lastCol, int row, const char* s, bool inv = false);
void textCenter(int col0, int col1, int row, const char* s, bool inv = false);
void bar(int row, bool inv = true);  // a whole row of cells in one colour
void box(int c0, int r0, int c1, int r1, bool dbl, bool inv = false);
void boxShadow(int c0, int r0, int c1, int r1);  // ░ one column right and one row below
void cursor(int col, int row, bool inv = false);  // DOS underline cursor

// big 5x7 block digits, one block = bw x bh pixels. ch: '0'-'9', ':' or ' '
int  bigWidth(char ch, int bw);
void bigChar(int x, int y, char ch, int bw, int bh, bool shadowOnly, int sx, int sy);

// free drawing
void line(int x0, int y0, int x1, int y1, bool lit = true);
void thickLine(int x0, int y0, int x1, int y1, bool lit = true);  // 2 px wide
void rect(int x, int y, int w, int h, bool lit = true);
void circle(int cx, int cy, int r, bool lit = true);
void fillCircle(int cx, int cy, int r, bool lit = true);
// ordered (Bayer 8x8) dithering: v 0..1 -> lit when v is above the threshold for (x, y)
int  bayer(int x, int y);  // 0..63
inline bool dith(int x, int y, float v) { return v * 64.0f > bayer(x, y) + 0.5f; }
void ditherRect(int x, int y, int w, int h, float v);
// text at any pixel position: 8x16 (double-height 8x8 font, like the grid) or plain 8x8
void textPx(int x, int y, const char* s, bool inv = false);
void textSmall(int x, int y, const char* s, bool lit = true);  // transparent background
void invertRect(int x, int y, int w, int h);

// the screen's own buffer layout (ST7305, landscape, as in Waveshare's examples): 15000 bytes, bit 1 = white
constexpr int PACKED = W * H / 8;
void pack(uint8_t* out, bool paper, bool rot180 = false);  // rot180: upside down (1.9)

}  // namespace gfx
