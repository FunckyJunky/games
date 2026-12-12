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

static void glyphAt(int x0, int y0, uint8_t ch, bool inv);

void cell(int col, int row, uint8_t ch, bool inv) {
  if (col < 0 || col >= COLS || row < 0 || row >= ROWS) return;
  glyphAt(col * 8, TOP + row * 16, ch, inv);
}

void textPx(int x, int y, const char* s, bool inv) {
  for (; *s; s++, x += 8) glyphAt(x, y, (uint8_t)*s, inv);
}

void textSmall(int x, int y, const char* s, bool lit) {
  for (; *s; s++, x += 8) {
    uint8_t ch = (uint8_t)*s;
    const uint8_t* g = (ch >= 32 && ch < 127) ? &FONT8[(ch - 32) * 8] : nullptr;
    if (!g) continue;
    for (int r = 0; r < 8; r++)
      for (int b = 0; b < 8; b++)
        if (g[r] & (1 << b)) px(x + b, y + r, lit);
  }
}

static void glyphAt(int x0, int y0, uint8_t ch, bool inv) {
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


void line(int x0, int y0, int x1, int y1, bool lit) {
  int dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
  int dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;
  for (int n = 0; n < 2000; n++) {
    px(x0, y0, lit);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

void thickLine(int x0, int y0, int x1, int y1, bool lit) {
  line(x0, y0, x1, y1, lit);
  line(x0 + 1, y0, x1 + 1, y1, lit);
  line(x0, y0 + 1, x1, y1 + 1, lit);
  line(x0 + 1, y0 + 1, x1 + 1, y1 + 1, lit);
}

void rect(int x, int y, int w, int h, bool lit) {
  for (int i = x; i < x + w; i++) { px(i, y, lit); px(i, y + h - 1, lit); }
  for (int j = y; j < y + h; j++) { px(x, j, lit); px(x + w - 1, j, lit); }
}

void circle(int cx, int cy, int r, bool lit) {
  int x = r, y = 0, err = 1 - r;
  while (x >= y) {
    px(cx + x, cy + y, lit); px(cx - x, cy + y, lit); px(cx + x, cy - y, lit); px(cx - x, cy - y, lit);
    px(cx + y, cy + x, lit); px(cx - y, cy + x, lit); px(cx + y, cy - x, lit); px(cx - y, cy - x, lit);
    y++;
    if (err < 0) err += 2 * y + 1;
    else { x--; err += 2 * (y - x) + 1; }
  }
}

void fillCircle(int cx, int cy, int r, bool lit) {
  for (int y = -r; y <= r; y++)
    for (int x = -r; x <= r; x++)
      if (x * x + y * y <= r * r + r) px(cx + x, cy + y, lit);
}

static const uint8_t BAYER8[64] = {
   0, 32,  8, 40,  2, 34, 10, 42,
  48, 16, 56, 24, 50, 18, 58, 26,
  12, 44,  4, 36, 14, 46,  6, 38,
  60, 28, 52, 20, 62, 30, 54, 22,
   3, 35, 11, 43,  1, 33,  9, 41,
  51, 19, 59, 27, 49, 17, 57, 25,
  15, 47,  7, 39, 13, 45,  5, 37,
  63, 31, 55, 23, 61, 29, 53, 21};

int bayer(int x, int y) { return BAYER8[((y & 7) << 3) | (x & 7)]; }

void ditherRect(int x, int y, int w, int h, float v) {
  for (int j = y; j < y + h; j++)
    for (int i = x; i < x + w; i++) px(i, j, dith(i, j, v));
}

void invertRect(int x, int y, int w, int h) {
  for (int j = y; j < y + h; j++)
    for (int i = x; i < x + w; i++) px(i, j, !get(i, j));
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
void pack(uint8_t* out, bool paper, bool rot180) {
  static uint8_t rev[256];  // bits in the other order (for upside down)
  static bool revReady = false;
  if (!revReady) {
    for (int i = 0; i < 256; i++) {
      uint8_t r = 0;
      for (int b = 0; b < 8; b++) if (i & (1 << b)) r |= 0x80 >> b;
      rev[i] = r;
    }
    revReady = true;
  }
  memset(out, 0, PACKED);
  const uint8_t flip = paper ? 0xFF : 0x00;
  for (int y = 0; y < H; y++) {
    const int iy = H - 1 - y, by = iy >> 2, sh = 6 - ((iy & 3) << 1);  // bit 7 - (ly*2 + lx) for lx = 0, minus 1 for lx = 1
    const uint8_t* row = &fb[(rot180 ? H - 1 - y : y) * STRIDE];
    for (int xb = 0; xb < STRIDE; xb++) {
      uint8_t v = (rot180 ? rev[row[STRIDE - 1 - xb]] : row[xb]) ^ flip;
      if (!v) continue;
      uint8_t* o = out + (xb * 4) * (H / 4) + by;  // columns x = xb*8 .. xb*8+7 -> 4 column pairs
      for (int k = 0; k < 4; k++, o += H / 4) {
        uint8_t pair = (v >> (6 - 2 * k)) & 3;  // bit1 = even x (left), bit0 = odd x
        if (pair) *o |= (uint8_t)(((pair >> 1) << (sh + 1)) | ((pair & 1) << sh));
      }
    }
  }
}

}  // namespace gfx
