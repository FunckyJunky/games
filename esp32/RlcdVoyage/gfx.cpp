#include "gfx.h"
#include <string.h>
#include "font8x8.h"

namespace gfx {

uint8_t fb[H * STRIDE];

void clear(bool lit) { memset(fb, lit ? 0xFF : 0x00, sizeof fb); }

void px(int x, int y, bool lit) {
  if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)H) return;
  uint8_t m = 0x80 >> (x & 7);
  uint8_t& b = fb[y * STRIDE + (x >> 3)];
  if (lit) b |= m; else b &= ~m;
}

bool get(int x, int y) {
  if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)H) return false;
  return fb[y * STRIDE + (x >> 3)] & (0x80 >> (x & 7));
}

void fill(int x, int y, int w, int h, bool lit) {
  for (int j = y; j < y + h; j++)
    for (int i = x; i < x + w; i++) px(i, j, lit);
}

static bool shadeOn(int x, int y, int level) {
  bool light = (y & 1) == 0 && ((x + ((y >> 1) & 1)) & 1) == 0;  // 25 %, diagonal grain like ░
  if (level == 1) return light;
  if (level == 2) return ((x + y) & 1) == 0;                     // 50 % ▒
  return !((y & 1) == 1 && ((x + ((y >> 1) & 1)) & 1) == 0);     // 75 % ▓
}

void shade(int x, int y, int w, int h, int level) {
  for (int j = y; j < y + h; j++)
    for (int i = x; i < x + w; i++)
      if (shadeOn(i, j, level)) px(i, j, true);
}

// 8x8 extras (lowest bit = leftmost pixel), drawn double height like the font
static const uint8_t* extra(uint8_t ch) {
  static const uint8_t DEG[8]   = {0x1c, 0x36, 0x36, 0x1c, 0x00, 0x00, 0x00, 0x00};  // °
  static const uint8_t MENU[8]  = {0x00, 0x3f, 0x00, 0x3f, 0x00, 0x3f, 0x00, 0x00};  // ≡
  static const uint8_t SQ[8]    = {0x00, 0x00, 0x3c, 0x3c, 0x3c, 0x3c, 0x00, 0x00};  // ■
  static const uint8_t RIGHT[8] = {0x01, 0x07, 0x1f, 0x7f, 0x1f, 0x07, 0x01, 0x00};  // ►
  static const uint8_t LEFT[8]  = {0x40, 0x70, 0x7c, 0x7f, 0x7c, 0x70, 0x40, 0x00};  // ◄
  switch (ch) {
    case 0xF8: return DEG;
    case 0xF0: return MENU;
    case 0xFE: return SQ;
    case 0x10: return RIGHT;
    case 0x11: return LEFT;
  }
  return nullptr;
}

void cell(int col, int row, uint8_t ch, bool inv) {
  if (col < 0 || col >= COLS || row < 0 || row >= ROWS) return;
  const int x0 = col * 8, y0 = TOP + row * 16;
  const bool fg = !inv;
  fill(x0, y0, 8, 16, inv);
  auto P  = [&](int x, int y) { px(x0 + x, y0 + y, fg); };
  auto HL = [&](int y, int a, int b) { for (int x = a; x <= b; x++) P(x, y); };
  auto VL = [&](int x, int a, int b) { for (int y = a; y <= b; y++) P(x, y); };
  auto SH = [&](int level) {
    for (int y = 0; y < 16; y++)
      for (int x = 0; x < 8; x++)
        if (shadeOn(x0 + x, y0 + y, level)) P(x, y);
  };
  // double lines at x = 2,5 / y = 6,9; single lines at x = 3 / y = 7
  switch (ch) {
    case 0xC9: HL(6, 2, 7); VL(2, 6, 15); HL(9, 5, 7); VL(5, 9, 15); return;  // ╔
    case 0xBB: HL(6, 0, 5); VL(5, 6, 15); HL(9, 0, 2); VL(2, 9, 15); return;  // ╗
    case 0xC8: VL(2, 0, 9); HL(9, 2, 7); VL(5, 0, 6); HL(6, 5, 7); return;    // ╚
    case 0xBC: VL(5, 0, 9); HL(9, 0, 5); VL(2, 0, 6); HL(6, 0, 2); return;    // ╝
    case 0xCD: HL(6, 0, 7); HL(9, 0, 7); return;                              // ═
    case 0xBA: VL(2, 0, 15); VL(5, 0, 15); return;                            // ║
    case 0xC7: VL(2, 0, 15); VL(5, 0, 15); HL(7, 5, 7); return;               // ╟
    case 0xB6: VL(2, 0, 15); VL(5, 0, 15); HL(7, 0, 2); return;               // ╢
    case 0xC4: HL(7, 0, 7); return;                                           // ─
    case 0xB3: VL(3, 0, 15); return;                                          // │
    case 0xDA: HL(7, 3, 7); VL(3, 7, 15); return;                             // ┌
    case 0xBF: HL(7, 0, 3); VL(3, 7, 15); return;                             // ┐
    case 0xC0: VL(3, 0, 7); HL(7, 3, 7); return;                              // └
    case 0xD9: VL(3, 0, 7); HL(7, 0, 3); return;                              // ┘
    case 0xDB: fill(x0, y0, 8, 16, fg); return;                               // █
    case 0xDF: fill(x0, y0, 8, 8, fg); return;                                // ▀
    case 0xDC: fill(x0, y0 + 8, 8, 8, fg); return;                            // ▄
    case 0xDD: fill(x0, y0, 4, 16, fg); return;                               // ▌
    case 0xDE: fill(x0 + 4, y0, 4, 16, fg); return;                           // ▐
    case 0xB0: SH(1); return;                                                 // ░
    case 0xB1: SH(2); return;                                                 // ▒
    case 0xB2: SH(3); return;                                                 // ▓
  }
  const uint8_t* g = extra(ch);
  if (!g && ch >= 32 && ch < 127) g = &FONT8[(ch - 32) * 8];
  if (!g) return;
  for (int r = 0; r < 8; r++)
    for (int b = 0; b < 8; b++)
      if (g[r] & (1 << b)) { P(b, r * 2); P(b, r * 2 + 1); }
}

void text(int col, int row, const char* s, bool inv) {
  for (; *s; s++, col++) cell(col, row, (uint8_t)*s, inv);
}

int textLen(const char* s) { return (int)strlen(s); }

void textRight(int lastCol, int row, const char* s, bool inv) {
  text(lastCol - textLen(s) + 1, row, s, inv);
}

void textCenter(int col0, int col1, int row, const char* s, bool inv) {
  int w = col1 - col0 + 1, n = textLen(s);
  text(col0 + (w - n) / 2, row, s, inv);
}

void bar(int row, bool inv) {
  for (int c = 0; c < COLS; c++) cell(c, row, ' ', inv);
}

void box(int c0, int r0, int c1, int r1, bool dbl, bool inv) {
  for (int r = r0; r <= r1; r++)
    for (int c = c0; c <= c1; c++) {
      uint8_t ch = ' ';
      bool top = r == r0, bot = r == r1, lft = c == c0, rgt = c == c1;
      if (top && lft) ch = dbl ? 0xC9 : 0xDA;
      else if (top && rgt) ch = dbl ? 0xBB : 0xBF;
      else if (bot && lft) ch = dbl ? 0xC8 : 0xC0;
      else if (bot && rgt) ch = dbl ? 0xBC : 0xD9;
      else if (top || bot) ch = dbl ? 0xCD : 0xC4;
      else if (lft || rgt) ch = dbl ? 0xBA : 0xB3;
      cell(c, r, ch, inv);
    }
}

void boxShadow(int c0, int r0, int c1, int r1) {
  for (int r = r0 + 1; r <= r1 + 1; r++) cell(c1 + 1, r, 0xB0);
  for (int c = c0 + 1; c <= c1 + 1; c++) cell(c, r1 + 1, 0xB0);
}

void cursor(int col, int row, bool inv) {
  fill(col * 8, TOP + row * 16 + 13, 8, 2, !inv);
}

// 5x7 square block digits (bit 4 = leftmost column)
static const uint8_t BIG[10][7] = {
  {0x1F, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1F},  // 0
  {0x0C, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E},  // 1
  {0x1F, 0x01, 0x01, 0x1F, 0x10, 0x10, 0x1F},  // 2
  {0x1F, 0x01, 0x01, 0x0F, 0x01, 0x01, 0x1F},  // 3
  {0x11, 0x11, 0x11, 0x1F, 0x01, 0x01, 0x01},  // 4
  {0x1F, 0x10, 0x10, 0x1F, 0x01, 0x01, 0x1F},  // 5
  {0x1F, 0x10, 0x10, 0x1F, 0x11, 0x11, 0x1F},  // 6
  {0x1F, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01},  // 7
  {0x1F, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x1F},  // 8
  {0x1F, 0x11, 0x11, 0x1F, 0x01, 0x01, 0x1F},  // 9
};
static const uint8_t DASH[7] = {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00};

int bigWidth(char ch, int bw) { return ch == ':' ? bw : 5 * bw; }

void bigChar(int x, int y, char ch, int bw, int bh, bool shadowOnly, int sx, int sy) {
  auto block = [&](int bx, int by) {
    if (shadowOnly) shade(x + bx + sx, y + by + sy, bw, bh, 2);
    else fill(x + bx, y + by, bw, bh, true);
  };
  if (ch == ':') {
    block(0, 2 * bh);
    block(0, 4 * bh);
    return;
  }
  const uint8_t* rows = nullptr;
  if (ch >= '0' && ch <= '9') rows = BIG[ch - '0'];
  else if (ch == '-') rows = DASH;
  if (!rows) return;
  for (int r = 0; r < 7; r++)
    for (int c = 0; c < 5; c++)
      if (rows[r] & (0x10 >> c)) block(c * bw, r * bh);
}

// Landscape layout from Waveshare's ESP32-S3-RLCD-4.2 LVGL example: one byte holds 2 columns x 4 rows,
// rows counted from the bottom; byte index = (x / 2) * 75 + (299 - y) / 4.
void pack(uint8_t* out, bool paper) {
  memset(out, 0, PACKED);
  for (int y = 0; y < H; y++) {
    const int iy = H - 1 - y, by = iy >> 2, ly = iy & 3;
    const uint8_t* row = &fb[y * STRIDE];
    for (int x = 0; x < W; x++) {
      bool lit = row[x >> 3] & (0x80 >> (x & 7));
      if (lit != paper) out[(x >> 1) * (H / 4) + by] |= 1 << (7 - ((ly << 1) | (x & 1)));
    }
  }
}

}  // namespace gfx
