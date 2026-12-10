// (HOME FRONT: the MP3 app is only on the RLCD board; the other boards build nothing from here)
#if defined(HF_RLCD) && HF_RLCD
#include "font.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fontdata.h"
#include "gfx.h"

const FtFont& FONT_BIG = FT_BIG;
const FtFont& FONT_SMALL = FT_SMALL;

uint32_t utf8Next(const char*& s) {
  const uint8_t* p = (const uint8_t*)s;
  uint32_t c = p[0];
  if (!c) return 0;
  int n = 1;
  if (c >= 0xF0 && p[1] && p[2] && p[3]) { c = ((c & 7) << 18) | ((p[1] & 63) << 12) | ((p[2] & 63) << 6) | (p[3] & 63); n = 4; }
  else if (c >= 0xE0 && p[1] && p[2]) { c = ((c & 15) << 12) | ((p[1] & 63) << 6) | (p[2] & 63); n = 3; }
  else if (c >= 0xC0 && p[1]) { c = ((c & 31) << 6) | (p[1] & 63); n = 2; }
  else if (c >= 0x80) c = '?';
  s += n;
  return c;
}

const FtGlyph* ftFind(const FtFont& f, uint32_t cp) {
  int lo = 0, hi = f.n - 1;
  while (lo <= hi) {
    int m = (lo + hi) >> 1;
    if (f.g[m].cp == cp) return &f.g[m];
    if (f.g[m].cp < cp) lo = m + 1; else hi = m - 1;
  }
  if (cp == 0x2018 || cp == 0x2032) return ftFind(f, '\'');
  return cp == '?' ? &f.g[0] : ftFind(f, '?');
}

bool ftBit(const FtFont& f, const FtGlyph* g, int x, int y) {
  if ((unsigned)x >= g->w || (unsigned)y >= g->h) return false;
  int stride = (g->w + 7) >> 3;
  return f.d[g->off + y * stride + (x >> 3)] & (0x80 >> (x & 7));
}

int ftWidth(const FtFont& f, const char* s) {
  int w = 0;
  while (uint32_t c = utf8Next(s)) w += ftFind(f, c)->adv;
  return w;
}

static void glyphAt(const FtFont& f, const FtGlyph* g, int x, int y, bool lit) {
  for (int j = 0; j < g->h; j++)
    for (int i = 0; i < g->w; i++)
      if (ftBit(f, g, i, j)) gfx::px(x + g->ox + i, y + g->oy + j, lit);
}

int ftDraw(const FtFont& f, int x, int y, const char* s, bool lit) {
  while (uint32_t c = utf8Next(s)) {
    const FtGlyph* g = ftFind(f, c);
    glyphAt(f, g, x, y, lit);
    x += g->adv;
  }
  return x;
}

void ftDrawFit(const FtFont& f, int x, int y, int maxW, const char* s, bool lit, int align) {
  int w = ftWidth(f, s);
  if (w <= maxW) {
    int x0 = align < 0 ? x : (align == 0 ? x - w / 2 : x - w);
    ftDraw(f, x0, y, s, lit);
    return;
  }
  const int dots = ftWidth(f, "...");
  int x0 = align < 0 ? x : (align == 0 ? x - maxW / 2 : x - maxW), cx = x0;
  const char* p = s;
  while (true) {
    const char* q = p;
    uint32_t c = utf8Next(q);
    if (!c) break;
    const FtGlyph* g = ftFind(f, c);
    if (cx + g->adv - x0 > maxW - dots) break;
    glyphAt(f, g, cx, y, lit);
    cx += g->adv;
    p = q;
  }
  ftDraw(f, cx, y, "...", lit);
}

void ftGlyphRot(const FtFont& f, uint32_t cp, float cx, float cy, float ang, float sc, bool lit) {
  const FtGlyph* g = ftFind(f, cp);
  if (!g->w) return;
  // glyph centre (in its own box) goes to (cx, cy)
  float gx = g->w * 0.5f, gy = g->h * 0.5f, r = sqrtf(gx * gx + gy * gy) * sc + 1;
  float c = cosf(ang), s = sinf(ang), inv = 1.0f / sc;
  for (int y = (int)(cy - r); y <= (int)(cy + r); y++)
    for (int x = (int)(cx - r); x <= (int)(cx + r); x++) {
      float dx = x - cx, dy = y - cy;
      float u = (dx * c + dy * s) * inv + gx, v = (-dx * s + dy * c) * inv + gy;
      if (ftBit(f, g, (int)u, (int)v)) gfx::px(x, y, lit);
    }
}

#ifdef ARDUINO
#include <esp_heap_caps.h>
static uint8_t* tbAlloc(size_t n) {
  void* p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM);
  return (uint8_t*)(p ? p : malloc(n));
}
#else
static uint8_t* tbAlloc(size_t n) { return (uint8_t*)malloc(n); }
#endif

static int lineWidth(const FtFont& f, const char* s, const char* end) {
  int w = 0;
  while (s < end) {
    uint32_t c = utf8Next(s);
    if (!c) break;
    w += ftFind(f, c)->adv;
  }
  return w;
}

void tbBuild(TextBitmap& tb, const FtFont& f, const char* s, bool wrap) {
  const int H = f.ascent + f.descent;
  const char* end = s + strlen(s);
  const char* split = nullptr;
  if (wrap) {  // the space that makes the two lines most even
    int total = ftWidth(f, s), best = 1 << 30, x = 0;
    const char* p = s;
    while (true) {
      const char* q = p;
      uint32_t c = utf8Next(q);
      if (!c) break;
      int adv = ftFind(f, c)->adv;
      if (c == ' ' && p != s && q < end) {
        int d = abs(2 * x + adv - total);
        if (d < best) { best = d; split = p; }
      }
      x += adv;
      p = q;
    }
  }
  tb.lines = split ? 2 : 1;
  tb.lineH = split ? H * 4 / 5 : H;
  const int rows = split ? tb.lineH + H : H;
  if (!tb.bits || tb.rows < rows) {
    if (tb.bits) free(tb.bits);
    tb.bits = tbAlloc((size_t)TextBitmap::MAXW / 8 * rows);
    tb.rows = rows;
  }
  memset(tb.bits, 0, (size_t)TextBitmap::MAXW / 8 * rows);
  tb.h = rows;
  tb.base = f.ascent;
  tb.n = 0;
  int w1 = split ? lineWidth(f, s, split) : lineWidth(f, s, end);
  int w2 = split ? lineWidth(f, split + 1, end) : 0;
  int maxw = w1 > w2 ? w1 : w2;
  if (maxw > TextBitmap::MAXW - 8) maxw = TextBitmap::MAXW - 8;
  for (int line = 0; line < tb.lines; line++) {
    const char* p = line ? split + 1 : s;
    const char* stop = (line == 0 && split) ? split + 1 : end;  // the space stays with line 1 (as a letter, so the numbers match)
    int x = 2 + (maxw - (line ? w2 : w1)) / 2, y0 = line ? tb.lineH : 0;
    while (p < stop) {
      uint32_t c = utf8Next(p);
      if (!c) break;
      const FtGlyph* g = ftFind(f, c);
      if (x + g->adv + 4 >= TextBitmap::MAXW) break;
      if (tb.n < TextBitmap::MAXL) {
        tb.lx[tb.n] = (int16_t)x; tb.lw[tb.n] = g->adv; tb.ly[tb.n] = (uint8_t)line; tb.lcp[tb.n] = c; tb.n++;
      }
      for (int j = 0; j < g->h; j++)
        for (int i = 0; i < g->w; i++)
          if (ftBit(f, g, i, j)) {
            int X = x + g->ox + i, Y = y0 + g->oy + j;
            if ((unsigned)X < (unsigned)TextBitmap::MAXW && (unsigned)Y < (unsigned)rows)
              tb.bits[Y * (TextBitmap::MAXW / 8) + (X >> 3)] |= 0x80 >> (X & 7);
          }
      x += g->adv;
    }
  }
  tb.w = maxw + 4;
}

float tbCover(const TextBitmap& tb, float u, float v, float step) {
  if (step <= 1.0f) return tb.get((int)u, (int)v) ? 1.0f : 0.0f;
  // 2x2 taps over the square
  float q = step * 0.25f;
  int n = tb.get((int)(u - q), (int)(v - q)) + tb.get((int)(u + q), (int)(v - q)) + tb.get((int)(u - q), (int)(v + q)) +
          tb.get((int)(u + q), (int)(v + q));
  return n * 0.25f;
}

void tbDraw(const TextBitmap& tb, float cx, float cy, float scale, bool lit, float soft) {
  if (tb.w <= 0 || scale <= 0) return;
  const float inv = 1.0f / scale;
  int x0 = (int)(cx - tb.w * scale * 0.5f) - 1, x1 = (int)(cx + tb.w * scale * 0.5f) + 1;
  int y0 = (int)(cy - tb.h * scale * 0.5f) - 1, y1 = (int)(cy + tb.h * scale * 0.5f) + 1;
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 > gfx::W - 1) x1 = gfx::W - 1;
  if (y1 > gfx::H - 1) y1 = gfx::H - 1;
  for (int y = y0; y <= y1; y++) {
    float v = (y + 0.5f - cy) * inv + tb.h * 0.5f;
    for (int x = x0; x <= x1; x++) {
      float u = (x + 0.5f - cx) * inv + tb.w * 0.5f;
      float c = tbCover(tb, u, v, inv);
      if (c >= 0.5f) gfx::px(x, y, lit);
      else if (soft > 0 && c > 0 && gfx::dith(x, y, c * 2 * soft)) gfx::px(x, y, lit);
    }
  }
}

float tbFit(const TextBitmap& tb, float maxW, float maxH, float maxScale) {
  if (tb.w <= 0) return 1;
  float s = maxW / tb.w, t = maxH / tb.h;
  s = s < t ? s : t;
  return s < maxScale ? s : maxScale;
}

void fmtTime(char* out, int n, float s) {
  if (s < 0) s = 0;
  int t = (int)s;
  if (t >= 3600) snprintf(out, n, "%d:%02d:%02d", t / 3600, t / 60 % 60, t % 60);
  else snprintf(out, n, "%d:%02d", t / 60, t % 60);
}

#endif  // HF_RLCD
