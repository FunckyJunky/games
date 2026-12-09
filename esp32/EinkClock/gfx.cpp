// gfx.cpp: see gfx.h.
#include "gfx.h"
#include <math.h>
#include <string.h>
#include "font8x8.h"

namespace g {

uint8_t fb[H * STRIDE];
static int pattern = SOLID;

static inline bool patternDot(int x, int y) {
  switch (pattern) {
    case HALF: return ((x ^ y) & 1) == 0;
    case QUARTER: return (x & 1) == 0 && (y & 1) == 0;
    case THREEQ: return !((x & 1) == 1 && (y & 1) == 1);
    case HLINES: return (y & 1) == 0;
    case DIAG: return ((x + y) & 3) == 0;
    case SPARSE: return (x % 3) == 0 && (y % 3) == 0;
    default: return true;
  }
}

void clear(int ink) { memset(fb, ink == BLACK ? 0xFF : 0x00, sizeof fb); }
void setPattern(int p) { pattern = p; }

void px(int x, int y, int ink) {
  if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)H) return;
  uint8_t* b = &fb[y * STRIDE + (x >> 3)];
  const uint8_t m = 0x80 >> (x & 7);
  if (ink == BLACK) {
    if (patternDot(x, y)) *b |= m;
  } else if (ink == WHITE) {
    *b &= ~m;
  } else {
    *b ^= m;
  }
}

bool get(int x, int y) {
  if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)H) return false;
  return fb[y * STRIDE + (x >> 3)] & (0x80 >> (x & 7));
}

void hline(int x, int y, int w, int ink) { for (int i = 0; i < w; i++) px(x + i, y, ink); }
void vline(int x, int y, int h, int ink) { for (int i = 0; i < h; i++) px(x, y + i, ink); }
void fill(int x, int y, int w, int h, int ink) {
  for (int j = 0; j < h; j++) hline(x, y + j, w, ink);
}
void rect(int x, int y, int w, int h, int ink, int th) {
  for (int t = 0; t < th; t++) {
    hline(x + t, y + t, w - 2 * t, ink);
    hline(x + t, y + h - 1 - t, w - 2 * t, ink);
    vline(x + t, y + t + 1, h - 2 - 2 * t, ink);
    vline(x + w - 1 - t, y + t + 1, h - 2 - 2 * t, ink);
  }
}

static bool inRound(int x, int y, int w, int h, int r, int i, int j) {
  // is pixel (i, j) of a w x h box with corner radius r inside?
  int cx = i < r ? r : (i >= w - r ? w - 1 - r : i);
  int cy = j < r ? r : (j >= h - r ? h - 1 - r : j);
  float dx = i - cx, dy = j - cy;
  (void)x; (void)y;
  return dx * dx + dy * dy <= (r - 0.35f) * (r - 0.35f) + 0.5f;
}

void fillRound(int x, int y, int w, int h, int r, int ink) {
  if (r * 2 > w) r = w / 2;
  if (r * 2 > h) r = h / 2;
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++)
      if (inRound(x, y, w, h, r, i, j)) px(x + i, y + j, ink);
}

void roundRect(int x, int y, int w, int h, int r, int ink, int th) {
  if (r * 2 > w) r = w / 2;
  if (r * 2 > h) r = h / 2;
  int ri = r - th; if (ri < 0) ri = 0;
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++) {
      if (!inRound(x, y, w, h, r, i, j)) continue;
      bool inner = i >= th && j >= th && i < w - th && j < h - th && inRound(0, 0, w - 2 * th, h - 2 * th, ri, i - th, j - th);
      if (!inner) px(x + i, y + j, ink);
    }
}

void line(int x0, int y0, int x1, int y1, int ink) {
  int dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
  int dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;
  for (;;) {
    px(x0, y0, ink);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

void dotted(int x0, int y0, int x1, int y1, int gap, int ink) {
  int dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
  int dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
  int err = dx + dy, n = 0;
  for (;;) {
    if (n++ % gap == 0) px(x0, y0, ink);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

// distance from point p to segment ab
static float segDist(float px_, float py_, float ax, float ay, float bx, float by, bool clampEnds) {
  float vx = bx - ax, vy = by - ay, wx = px_ - ax, wy = py_ - ay;
  float l2 = vx * vx + vy * vy;
  float t = l2 > 0 ? (wx * vx + wy * vy) / l2 : 0;
  if (clampEnds) { if (t < 0) t = 0; if (t > 1) t = 1; }
  else if (t < 0 || t > 1) return 1e9f;
  float dx = ax + t * vx - px_, dy = ay + t * vy - py_;
  return sqrtf(dx * dx + dy * dy);
}

void thick(float x0, float y0, float x1, float y1, float w, int ink, bool roundCaps) {
  float r = w / 2.0f;
  int xa = (int)floorf(fminf(x0, x1) - r - 1), xb = (int)ceilf(fmaxf(x0, x1) + r + 1);
  int ya = (int)floorf(fminf(y0, y1) - r - 1), yb = (int)ceilf(fmaxf(y0, y1) + r + 1);
  for (int y = ya; y <= yb; y++)
    for (int x = xa; x <= xb; x++)
      if (segDist(x, y, x0, y0, x1, y1, roundCaps) <= r) px(x, y, ink);
}

void circle(int cx, int cy, int r, int ink) {
  int x = r, y = 0, e = 1 - r;
  while (x >= y) {
    px(cx + x, cy + y, ink); px(cx + y, cy + x, ink); px(cx - y, cy + x, ink); px(cx - x, cy + y, ink);
    px(cx - x, cy - y, ink); px(cx - y, cy - x, ink); px(cx + y, cy - x, ink); px(cx + x, cy - y, ink);
    y++;
    if (e < 0) e += 2 * y + 1;
    else { x--; e += 2 * (y - x) + 1; }
  }
}

void fillCircle(float cx, float cy, float r, int ink) { ring(cx, cy, -1, r, ink); }

void ring(float cx, float cy, float r0, float r1, int ink) {
  int xa = (int)floorf(cx - r1 - 1), xb = (int)ceilf(cx + r1 + 1);
  int ya = (int)floorf(cy - r1 - 1), yb = (int)ceilf(cy + r1 + 1);
  float a = r0 > 0 ? r0 * r0 : -1, b = r1 * r1;
  for (int y = ya; y <= yb; y++)
    for (int x = xa; x <= xb; x++) {
      float dx = x - cx, dy = y - cy, d = dx * dx + dy * dy;
      if (d <= b && d > a) px(x, y, ink);
    }
}

void arc(float cx, float cy, float r0, float r1, float a0, float a1, int ink) {
  while (a1 < a0) a1 += 360;
  int xa = (int)floorf(cx - r1 - 1), xb = (int)ceilf(cx + r1 + 1);
  int ya = (int)floorf(cy - r1 - 1), yb = (int)ceilf(cy + r1 + 1);
  for (int y = ya; y <= yb; y++)
    for (int x = xa; x <= xb; x++) {
      float dx = x - cx, dy = y - cy, d = sqrtf(dx * dx + dy * dy);
      if (d > r1 || d < r0) continue;
      float ang = atan2f(dx, -dy) * 57.29578f;  // 0 = up, clockwise
      if (ang < 0) ang += 360;
      float t = ang;
      while (t < a0) t += 360;
      if (t <= a1) px(x, y, ink);
    }
}

void poly(const float* xy, int n, int ink) {
  float ymin = 1e9, ymax = -1e9;
  for (int i = 0; i < n; i++) { ymin = fminf(ymin, xy[2 * i + 1]); ymax = fmaxf(ymax, xy[2 * i + 1]); }
  float xs[32];
  for (int y = (int)floorf(ymin); y <= (int)ceilf(ymax); y++) {
    float sy = y + 0.5f;
    int k = 0;
    for (int i = 0; i < n && k < 32; i++) {
      float ax = xy[2 * i], ay = xy[2 * i + 1];
      float bx = xy[2 * ((i + 1) % n)], by = xy[2 * ((i + 1) % n) + 1];
      if ((ay <= sy && by > sy) || (by <= sy && ay > sy)) xs[k++] = ax + (sy - ay) / (by - ay) * (bx - ax);
    }
    for (int i = 1; i < k; i++)
      for (int j = i; j > 0 && xs[j - 1] > xs[j]; j--) { float t = xs[j]; xs[j] = xs[j - 1]; xs[j - 1] = t; }
    for (int i = 0; i + 1 < k; i += 2) {
      int xa = (int)ceilf(xs[i] - 0.5f), xb = (int)floorf(xs[i + 1] - 0.5f);
      for (int x = xa; x <= xb; x++) px(x, y, ink);
    }
  }
}

void tri(float x0, float y0, float x1, float y1, float x2, float y2, int ink) {
  float p[6] = {x0, y0, x1, y1, x2, y2};
  poly(p, 3, ink);
}

void invert(int x, int y, int w, int h) {
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++) px(x + i, y + j, FLIP);
}

// ---------------------------------------------------------------- GFX fonts

// next character of a UTF-8 string, as a font code (extras from 0x7F, see tools/mkfonts.py)
static int nextCode(const char*& s) {
  const uint8_t c = (uint8_t)*s++;
  if (c < 0x80) return c;
  uint32_t cp = 0;
  if ((c & 0xE0) == 0xC0 && *s) cp = ((c & 0x1F) << 6) | ((uint8_t)*s++ & 0x3F);
  else if ((c & 0xF0) == 0xE0 && s[0] && s[1]) { cp = ((c & 0x0F) << 12) | (((uint8_t)s[0] & 0x3F) << 6) | ((uint8_t)s[1] & 0x3F); s += 2; }
  else return '?';
  static const uint16_t EXTRA[] = {0xC4, 0xD6, 0xDC, 0xE4, 0xF6, 0xFC, 0xDF, 0xE9, 0xEB, 0xB0, 0xB7};
  for (int i = 0; i < (int)(sizeof EXTRA / sizeof EXTRA[0]); i++)
    if (EXTRA[i] == cp) return 0x7F + i;
  if (cp == 0x2019) return '\'';
  if (cp == 0x2013 || cp == 0x2014) return '-';
  return '?';
}

static const GFXglyph* glyph(const GFXfont* f, int c) {
  if (c < f->first || c > f->last) {
    if (c >= 'a' && c <= 'z' && 'A' >= f->first && 'Z' <= f->last) c -= 32;  // upper-case-only fonts
    else return nullptr;
  }
  const GFXglyph* gl = &f->glyph[c - f->first];
  if (!gl->xAdvance && !gl->width) {
    if (c >= 'a' && c <= 'z') return glyph(f, c - 32);
    return nullptr;
  }
  return gl;
}

int textW(const GFXfont* f, const char* s) {
  int w = 0;
  while (*s) {
    const GFXglyph* gl = glyph(f, nextCode(s));
    if (gl) w += gl->xAdvance;
  }
  return w;
}

int capH(const GFXfont* f) {
  const GFXglyph* gl = glyph(f, 'H');
  if (!gl) gl = glyph(f, '0');
  if (!gl) gl = glyph(f, 'X');
  return gl ? -gl->yOffset : f->yAdvance;
}

static void drawGlyph(const GFXfont* f, const GFXglyph* gl, int x, int y, int ink) {
  const uint8_t* bm = f->bitmap + gl->bitmapOffset;
  uint32_t bit = 0;
  for (int j = 0; j < gl->height; j++)
    for (int i = 0; i < gl->width; i++, bit++)
      if (bm[bit >> 3] & (0x80 >> (bit & 7))) px(x + gl->xOffset + i, y + gl->yOffset + j, ink);
}

int text(const GFXfont* f, int x, int y, const char* s, int ink) {
  while (*s) {
    const GFXglyph* gl = glyph(f, nextCode(s));
    if (!gl) continue;
    drawGlyph(f, gl, x, y, ink);
    x += gl->xAdvance;
  }
  return x;
}

int textC(const GFXfont* f, int cx, int y, const char* s, int ink) { return text(f, cx - textW(f, s) / 2, y, s, ink); }
int textR(const GFXfont* f, int rx, int y, const char* s, int ink) { return text(f, rx - textW(f, s), y, s, ink); }

void textHalo(const GFXfont* f, int x, int y, const char* s, int ink, int halo) {
  const int other = ink == BLACK ? WHITE : BLACK;
  for (int dy = -halo; dy <= halo; dy++)
    for (int dx = -halo; dx <= halo; dx++)
      if (dx || dy) text(f, x + dx, y + dy, s, other);
  text(f, x, y, s, ink);
}

// ---------------------------------------------------------------- 8x8 PC font

void text8(int x, int y, const char* s, int scale, int ink) {
  for (; *s; s++, x += 8 * scale) {
    uint8_t c = (uint8_t)*s;
    if (c < 32 || c > 126) c = '?';
    const uint8_t* g8 = &FONT8[(c - 32) * 8];
    for (int r = 0; r < 8; r++)
      for (int b = 0; b < 8; b++)
        if (g8[r] & (1 << b)) fill(x + b * scale, y + r * scale, scale, scale, ink);
  }
}
int text8W(const char* s, int scale) { return (int)strlen(s) * 8 * scale; }
bool font8Bit(uint8_t ch, int row, int col) {
  if (ch < 32 || ch > 126) ch = '?';
  if (row < 0 || row > 7 || col < 0 || col > 7) return false;
  return FONT8[(ch - 32) * 8 + row] & (1 << col);
}

// ---------------------------------------------------------------- 5x7 block digits

static const uint8_t BLOCK[12][7] = {
  {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E},  // 0
  {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E},  // 1
  {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F},  // 2
  {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E},  // 3
  {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02},  // 4
  {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E},  // 5
  {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E},  // 6
  {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},  // 7
  {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E},  // 8
  {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C},  // 9
  {0x00, 0x00, 0x04, 0x00, 0x04, 0x00, 0x00},  // :
  {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},  // space
};

static int blockIndex(char ch) {
  if (ch >= '0' && ch <= '9') return ch - '0';
  if (ch == ':') return 10;
  return 11;
}

int blockW(char ch, int bw, int gap) {
  const int cols = ch == ':' ? 1 : 5;
  return cols * bw + (cols - 1) * gap;
}

void blockChar(int x, int y, char ch, int bw, int bh, int gap, int ink, int offInk, bool round) {
  const int idx = blockIndex(ch);
  const int c0 = ch == ':' ? 2 : 0, cols = ch == ':' ? 1 : 5;
  for (int r = 0; r < 7; r++)
    for (int c = 0; c < cols; c++) {
      const bool on = BLOCK[idx][r] & (0x10 >> (c + c0));
      const int bx = x + c * (bw + gap), by = y + r * (bh + gap);
      if (on) {
        if (round) fillCircle(bx + (bw - 1) / 2.0f, by + (bh - 1) / 2.0f, bw / 2.0f, ink);
        else fill(bx, by, bw, bh, ink);
      } else if (offInk >= 0 && ch != ':') {
        if (round) fillCircle(bx + (bw - 1) / 2.0f, by + (bh - 1) / 2.0f, bw / 5.0f, offInk);
        else { setPattern(QUARTER); fill(bx, by, bw, bh, offInk); setPattern(SOLID); }
      }
    }
}

}  // namespace g
