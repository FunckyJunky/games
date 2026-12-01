// tgfx.cpp: TOLK-CUBE's drawing kit (see tgfx.h): MUSIC-CUBE's mgfx.cpp with TOLK-CUBE's letters
#include "tgfx.h"
#include "tolkfont.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef ARDUINO
#include <esp_heap_caps.h>
static void* psram(size_t n) { void* p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); return p ? p : malloc(n); }
#else
static void* psram(size_t n) { return malloc(n); }
#endif

static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline int A32(float cov, int a32) { int a = (int)(cov * a32 + 0.5f); return a < 0 ? 0 : a > 32 ? 32 : a; }
static inline void put(int x, int y, uint16_t c, int a) { if (a >= 32) pset(x, y, c); else if (a > 0) pblend(x, y, c, a); }

// ------------------------------------------------------------------ letters
static const MFont* FN(int f) { return TOLK_FONTS[f < 0 ? 0 : f >= MF_N ? MF_N - 1 : f]; }
static const MGlyph* glyph(const MFont* f, uint32_t cp) {
  int lo = 0, hi = f->n - 1;
  while (lo <= hi) { int m = (lo + hi) / 2; if (f->g[m].cp == cp) return &f->g[m]; if (f->g[m].cp < cp) lo = m + 1; else hi = m - 1; }
  if (cp != '?') return glyph(f, '?');
  return nullptr;
}
static inline bool combining(uint32_t cp) { return cp >= 0x300 && cp <= 0x36F; }
int mWidth(const char* s, int font) {
  const MFont* f = FN(font); int w = 0;
  while (*s) { uint32_t cp = utf8Next(s); if (combining(cp)) continue; const MGlyph* g = glyph(f, cp); if (g) w += g->adv; }
  return w;
}
int mLineH(int font) { return FN(font)->lh; }
int mAsc(int font) { return FN(font)->asc; }
// the stress mark: a short slanted stroke over the letter before it (centred on its ink, at its top)
static void accent(const MFont* f, const MGlyph* g, int gx, int base, uint16_t c, int alpha, bool grave) {
  if (!g) return;
  float cx = gx + g->x + g->w * 0.5f + 1, top = base + g->y - f->size * 0.12f;
  if (g->h > f->asc * 0.8f) top = base + g->y - f->size * 0.10f;           // a capital or a tall letter: above it
  float s = f->size * 0.22f, t = f->size >= 30 ? 2.2f : f->size >= 20 ? 1.7f : 1.3f;
  if (grave) mThick(cx - s * 0.45f, top - s, cx + s * 0.25f, top, t, c, alpha);
  else mThick(cx - s * 0.25f, top, cx + s * 0.45f, top - s, t, c, alpha);
}
int mText(const char* s, int x, int y, uint16_t c, int font, int align, int alpha) {
  const MFont* f = FN(font);
  int w = mWidth(s, font);
  if (align == 1) x -= w / 2; else if (align == 2) x -= w;
  int base = y + f->asc;
  const MGlyph* prev = nullptr; int prevX = x;
  while (*s) {
    uint32_t cp = utf8Next(s);
    if (combining(cp)) { if (cp == 0x301 || cp == 0x300) accent(f, prev, prevX, base, c, alpha, cp == 0x300); continue; }
    const MGlyph* g = glyph(f, cp);
    if (!g) continue;
    const uint8_t* d = f->data + g->off;
    int gx = x + g->x, gy = base + g->y;
    if (g->w && gx < SCR_W && gx + g->w > 0 && gy < SCR_H && gy + g->h > 0)
      for (int j = 0, k = 0; j < g->h; j++)
        for (int i = 0; i < g->w; i++, k++) {
          int a = (k & 1) ? (d[k >> 1] & 15) : (d[k >> 1] >> 4);
          if (a) put(gx + i, gy + j, c, (a * 2 + 2) * alpha / 32);
        }
    prev = g; prevX = x;
    x += g->adv;
  }
  return w;
}
// words onto lines no wider than w (a word that is too long on its own is cut where it has to be)
int mWrap(const char* s, int font, int w, std::vector<std::string>& out) {
  size_t before = out.size();
  std::string line, word;
  auto fits = [&](const std::string& t) { return mWidth(t.c_str(), font) <= w; };
  auto flushWord = [&]() {
    if (word.empty()) return;
    std::string tryl = line.empty() ? word : line + " " + word;
    if (fits(tryl)) { line = tryl; word.clear(); return; }
    if (!line.empty()) { out.push_back(line); line.clear(); }
    while (!fits(word)) {                                  // cut a long word
      size_t n = word.size();
      while (n > 1) { n--; while (n > 1 && (word[n] & 0xC0) == 0x80) n--; if (fits(word.substr(0, n))) break; }
      if (n <= 1) break;
      out.push_back(word.substr(0, n)); word = word.substr(n);
    }
    line = word; word.clear();
  };
  for (const char* p = s; ; p++) {
    if (*p == ' ' || *p == 0 || *p == '\n') {
      flushWord();
      if (*p == '\n') { out.push_back(line); line.clear(); }
      if (!*p) break;
    } else word += *p;
  }
  if (!line.empty()) out.push_back(line);
  return (int)(out.size() - before);
}
void mFit(char* t, int font, int w) {
  if (mWidth(t, font) <= w) return;
  size_t n = strlen(t);
  while (n > 1) {
    n--; while (n > 1 && (t[n] & 0xC0) == 0x80) n--;
    t[n] = 0; char b[256]; snprintf(b, sizeof(b), "%s…", t);
    if (mWidth(b, font) <= w) { strcpy(t, b); return; }
  }
}

// ------------------------------------------------------------------ shapes
uint16_t mMix(uint16_t a, uint16_t b, int k) {
  int r = ((a >> 11) * (256 - k) + (b >> 11) * k) >> 8, g = (((a >> 5) & 63) * (256 - k) + ((b >> 5) & 63) * k) >> 8,
      bl = ((a & 31) * (256 - k) + (b & 31) * k) >> 8;
  return (r << 11) | (g << 5) | bl;
}
uint16_t mDim(uint16_t c, int k) { return mMix(0, c, k); }

void mTri(float x0, float y0, float x1, float y1, float x2, float y2, uint16_t c) {
  if (y1 < y0) { float t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; }
  if (y2 < y0) { float t = x0; x0 = x2; x2 = t; t = y0; y0 = y2; y2 = t; }
  if (y2 < y1) { float t = x1; x1 = x2; x2 = t; t = y1; y1 = y2; y2 = t; }
  for (int y = (int)ceilf(y0 - 0.5f); y <= (int)floorf(y2 - 0.5f); y++) {
    float py = y + 0.5f;
    float xa = y2 != y0 ? x0 + (x2 - x0) * (py - y0) / (y2 - y0) : x0;
    float xb = py < y1 ? (y1 != y0 ? x0 + (x1 - x0) * (py - y0) / (y1 - y0) : x0) : (y2 != y1 ? x1 + (x2 - x1) * (py - y1) / (y2 - y1) : x1);
    if (xa > xb) { float t = xa; xa = xb; xb = t; }
    int a = (int)ceilf(xa - 0.5f), b = (int)floorf(xb - 0.5f);
    if (b >= a) hline(a, y, b - a + 1, c);
    // soft ends of the row
    put(a - 1, y, c, A32(clampf(a - 0.5f - xa, 0, 1), 32)); put(b + 1, y, c, A32(clampf(xb - (b + 0.5f), 0, 1), 32));
  }
}
void mRound(int x, int y, int w, int h, int r, uint16_t c, int a32) {
  if (r * 2 > h) r = h / 2; if (r * 2 > w) r = w / 2;
  for (int j = 0; j < h; j++) {
    int yy = y + j;
    float dy = j < r ? r - j - 0.5f : j >= h - r ? j - (h - r) + 0.5f : 0;
    if (dy <= 0) { if (a32 >= 32) hline(x, yy, w, c); else for (int i = 0; i < w; i++) pblend(x + i, yy, c, a32); continue; }
    float dx = sqrtf(fmaxf(0, r * r - dy * dy));
    float edge = r - dx;                               // where the inside starts
    int in0 = (int)ceilf(edge), in1 = w - in0;
    if (in1 > in0) { if (a32 >= 32) hline(x + in0, yy, in1 - in0, c); else for (int i = in0; i < in1; i++) pblend(x + i, yy, c, a32); }
    float cov = in0 - edge;
    if (in0 > 0) { put(x + in0 - 1, yy, c, A32(cov, a32)); put(x + w - in0, yy, c, A32(cov, a32)); }
  }
}
void mRoundLine(int x, int y, int w, int h, int r, uint16_t c) {
  hline(x + r, y, w - 2 * r, c); hline(x + r, y + h - 1, w - 2 * r, c); vline(x, y + r, h - 2 * r, c); vline(x + w - 1, y + r, h - 2 * r, c);
  for (int k = 0; k < 4; k++) {
    float cx = k & 1 ? x + w - r - 0.5f : x + r - 0.5f, cy = k & 2 ? y + h - r - 0.5f : y + r - 0.5f;
    for (int j = 0; j <= r; j++) for (int i = 0; i <= r; i++) {
      int px = k & 1 ? (int)(cx + 0.5f) + i : (int)(cx + 0.5f) - 1 - i + 1, py = k & 2 ? (int)(cy + 0.5f) + j : (int)(cy + 0.5f) - 1 - j + 1;
      float d = sqrtf((px + 0.5f - cx) * (px + 0.5f - cx) + (py + 0.5f - cy) * (py + 0.5f - cy));
      float cov = 1 - fabsf(d - (r - 0.5f)); if (cov > 0) put(px, py, c, A32(cov, 32));
    }
  }
}
void mDisc(float cx, float cy, float r, uint16_t c, int a32) {
  int y0 = (int)floorf(cy - r - 1), y1 = (int)ceilf(cy + r + 1);
  for (int y = y0; y <= y1; y++) {
    float dy = y + 0.5f - cy; if (fabsf(dy) > r + 1) continue;
    float span = sqrtf(fmaxf(0, (r + 1) * (r + 1) - dy * dy));
    int x0 = (int)floorf(cx - span), x1 = (int)ceilf(cx + span);
    float inner = r - 1 > fabsf(dy) ? sqrtf((r - 1) * (r - 1) - dy * dy) : -1;
    for (int x = x0; x <= x1; x++) {
      float dx = x + 0.5f - cx;
      if (inner > 0 && fabsf(dx) < inner) { int a = x; int b = (int)floorf(cx + inner - 0.5f); if (a32 >= 32) hline(a, y, b - a + 1, c); else for (int i = a; i <= b; i++) pblend(i, y, c, a32); x = b; continue; }
      float d = sqrtf(dx * dx + dy * dy), cov = clampf(r + 0.5f - d, 0, 1);
      if (cov > 0) put(x, y, c, A32(cov, a32));
    }
  }
}
void mCircle(float cx, float cy, float r, float t, uint16_t c, int a32) {
  float ro = r + t / 2 + 1;
  int y0 = (int)floorf(cy - ro), y1 = (int)ceilf(cy + ro);
  for (int y = y0; y <= y1; y++) {
    float dy = y + 0.5f - cy;
    float so = sqrtf(fmaxf(0, ro * ro - dy * dy));
    float ri = r - t / 2 - 1, si = ri > fabsf(dy) ? sqrtf(ri * ri - dy * dy) : -1;
    for (int x = (int)floorf(cx - so); x <= (int)ceilf(cx + so); x++) {
      float dx = x + 0.5f - cx;
      if (si > 0 && fabsf(dx) < si - 1) { x = (int)(cx + si - 1); continue; }
      float d = sqrtf(dx * dx + dy * dy), cov = clampf(t / 2 + 0.5f - fabsf(d - r), 0, 1);
      if (cov > 0) put(x, y, c, A32(cov, a32));
    }
  }
}
void mBar(int x, int y, int w, int h, uint16_t top, uint16_t bottom) {
  for (int j = 0; j < h; j++) hline(x, y + j, w, mMix(top, bottom, h > 1 ? j * 256 / (h - 1) : 0));
}
void mLineAA(float x0, float y0, float x1, float y1, uint16_t c, int a32) {   // Wu's line
  bool steep = fabsf(y1 - y0) > fabsf(x1 - x0);
  if (steep) { float t = x0; x0 = y0; y0 = t; t = x1; x1 = y1; y1 = t; }
  if (x0 > x1) { float t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; }
  float dx = x1 - x0, g = dx == 0 ? 1 : (y1 - y0) / dx, y = y0;
  for (int x = (int)roundf(x0); x <= (int)roundf(x1); x++) {
    int iy = (int)floorf(y); float f = y - iy;
    if (steep) { put(iy, x, c, A32(1 - f, a32)); put(iy + 1, x, c, A32(f, a32)); }
    else { put(x, iy, c, A32(1 - f, a32)); put(x, iy + 1, c, A32(f, a32)); }
    y += g;
  }
}
void mThick(float x0, float y0, float x1, float y1, float t, uint16_t c, int a32) {
  float r = t / 2;
  int bx0 = (int)floorf(fminf(x0, x1) - r - 1), bx1 = (int)ceilf(fmaxf(x0, x1) + r + 1);
  int by0 = (int)floorf(fminf(y0, y1) - r - 1), by1 = (int)ceilf(fmaxf(y0, y1) + r + 1);
  float vx = x1 - x0, vy = y1 - y0, L2 = vx * vx + vy * vy;
  for (int y = by0; y <= by1; y++) for (int x = bx0; x <= bx1; x++) {
    float px = x + 0.5f - x0, py = y + 0.5f - y0;
    float k = L2 > 0 ? clampf((px * vx + py * vy) / L2, 0, 1) : 0;
    float ex = px - k * vx, ey = py - k * vy, d = sqrtf(ex * ex + ey * ey);
    float cov = clampf(r + 0.5f - d, 0, 1);
    if (cov > 0) put(x, y, c, A32(cov, a32));
  }
}

// ------------------------------------------------------------------ icons
void iconPlay(int cx, int cy, int s, uint16_t c) { float h = s * 0.55f; mTri(cx - h * 0.45f, cy - h, cx - h * 0.45f, cy + h, cx + h * 0.95f, cy, c); }
void iconPause(int cx, int cy, int s, uint16_t c) { int w = s * 0.28f, h = s * 1.1f; mRound(cx - w - s * 0.1f, cy - h / 2, w, h, w / 3, c); mRound(cx + s * 0.1f, cy - h / 2, w, h, w / 3, c); }
void iconNext(int cx, int cy, int s, uint16_t c) {
  float h = s * 0.45f; mTri(cx - h * 1.1f, cy - h, cx - h * 1.1f, cy + h, cx + h * 0.4f, cy, c);
  mRound(cx + h * 0.45f, cy - h, s * 0.16f, h * 2, 2, c);
}
void iconPrev(int cx, int cy, int s, uint16_t c) {
  float h = s * 0.45f; mTri(cx + h * 1.1f, cy - h, cx + h * 1.1f, cy + h, cx - h * 0.4f, cy, c);
  mRound(cx - h * 0.45f - s * 0.16f, cy - h, s * 0.16f, h * 2, 2, c);
}
static void arrowHead(float x, float y, float dx, float dy, float s, uint16_t c) {
  float L = sqrtf(dx * dx + dy * dy); dx /= L; dy /= L;
  mTri(x + dx * s, y + dy * s, x - dy * s * 0.7f, y + dx * s * 0.7f, x + dy * s * 0.7f, y - dx * s * 0.7f, c);
}
void iconShuffle(int cx, int cy, int s, uint16_t c) {
  float w = s * 0.55f, h = s * 0.35f, t = s * 0.11f;
  mThick(cx - w, cy - h, cx - w * 0.3f, cy - h, t, c); mThick(cx - w * 0.3f, cy - h, cx + w * 0.3f, cy + h, t, c); mThick(cx + w * 0.3f, cy + h, cx + w * 0.75f, cy + h, t, c);
  mThick(cx - w, cy + h, cx - w * 0.3f, cy + h, t, c); mThick(cx - w * 0.3f, cy + h, cx + w * 0.3f, cy - h, t, c); mThick(cx + w * 0.3f, cy - h, cx + w * 0.75f, cy - h, t, c);
  arrowHead(cx + w * 0.75f, cy - h, 1, 0, s * 0.22f, c); arrowHead(cx + w * 0.75f, cy + h, 1, 0, s * 0.22f, c);
}
void iconRepeat(int cx, int cy, int s, uint16_t c, bool one) {
  float w = s * 0.55f, h = s * 0.32f, t = s * 0.11f;
  mThick(cx - w * 0.55f, cy - h, cx + w * 0.75f, cy - h, t, c); mThick(cx + w * 0.75f, cy - h, cx + w * 0.75f, cy + h * 0.2f, t, c);
  mThick(cx + w * 0.55f, cy + h, cx - w * 0.75f, cy + h, t, c); mThick(cx - w * 0.75f, cy + h, cx - w * 0.75f, cy - h * 0.2f, t, c);
  arrowHead(cx + w * 0.55f, cy - h, 1, 0, s * 0.2f, c); arrowHead(cx - w * 0.55f, cy + h, -1, 0, s * 0.2f, c);
  if (one) mText("1", cx, cy - mAsc(MF_SMALL) / 2 - 3, c, MF_SMALL, 1);
}
void iconSpeaker(int cx, int cy, int s, uint16_t c, int level) {
  float u = s / 10.0f;
  mRound(cx - 5 * u, cy - 2 * u, 3 * u, 4 * u, 1, c);
  mTri(cx - 3 * u, cy - 2 * u, cx + 1 * u, cy - 5 * u, cx + 1 * u, cy + 5 * u, c);
  mTri(cx - 3 * u, cy - 2 * u, cx + 1 * u, cy + 5 * u, cx - 3 * u, cy + 2 * u, c);
  if (!level) { mThick(cx + 3 * u, cy - 2.5f * u, cx + 7 * u, cy + 2.5f * u, u * 0.9f, c); mThick(cx + 3 * u, cy + 2.5f * u, cx + 7 * u, cy - 2.5f * u, u * 0.9f, c); return; }
  for (int k = 0; k < level && k < 3; k++) {
    float r = (3.2f + k * 2.2f) * u;
    for (int a = -40; a < 40; a += 4) {
      float a0 = a * 0.01745f, a1 = (a + 4) * 0.01745f;
      mThick(cx + 0.5f * u + cosf(a0) * r, cy + sinf(a0) * r, cx + 0.5f * u + cosf(a1) * r, cy + sinf(a1) * r, u * 0.8f, c);
    }
  }
}
void iconNote(int cx, int cy, int s, uint16_t c) {
  float u = s / 10.0f;
  mDisc(cx - 2.5f * u, cy + 3.5f * u, 2.3f * u, c);
  mThick(cx - 0.4f * u, cy + 3.5f * u, cx - 0.4f * u, cy - 5 * u, u * 0.9f, c);
  mThick(cx - 0.4f * u, cy - 5 * u, cx + 3.5f * u, cy - 3 * u, u * 1.1f, c);
}
void iconBattery(int x, int y, int pct, bool chg, uint16_t c) {
  mRoundLine(x, y, 24, 12, 3, c); fillRect(x + 24, y + 3, 2, 6, c);
  int w = pct < 0 ? 0 : pct > 100 ? 20 : pct * 20 / 100;
  if (w) mRound(x + 2, y + 2, w, 8, 2, pct <= 15 && !chg ? M_RED : c);
  if (chg) { mTri(x + 13, y - 1, x + 8, y + 7, x + 12, y + 7, M_FG); mTri(x + 11, y + 13, x + 16, y + 5, x + 12, y + 5, M_FG); }
}
void iconEq(int cx, int cy, int s, uint16_t c, uint32_t t, bool moving) {
  for (int k = 0; k < 3; k++) {
    float h = moving ? (0.35f + 0.65f * fabsf(sinf(t * (0.006f + k * 0.0023f) + k * 1.7f))) : 0.4f;
    int bh = (int)(s * h), bw = s / 4;
    mRound(cx - s / 2 + k * (bw + s / 8), cy + s / 2 - bh, bw, bh, 1, c);
  }
}

// ------------------------------------------------------------------ colours
const char* const THEME_NAMES[TH_N] = {"Aurora", "Sunset", "Neon", "Fire", "Ice", "Mono"};
static const uint32_t STOPS[TH_N][6] = {
  {0x000000, 0x06204a, 0x0b6f8c, 0x2fd6a6, 0xb9ffe0, 0xffffff},   // aurora: deep blue, teal, mint
  {0x000000, 0x2b0a3d, 0x8f1d6b, 0xf04a5a, 0xffae47, 0xfff2c9},   // sunset: plum, magenta, coral, gold
  {0x000000, 0x140a40, 0x4a2be0, 0xb13cf5, 0xff5fd0, 0xffe8fb},   // neon: indigo, violet, pink
  {0x000000, 0x3c0600, 0xae2100, 0xff6c00, 0xffc93f, 0xffffff},   // fire
  {0x000000, 0x041c36, 0x0e508d, 0x3ea8f6, 0xa9e6ff, 0xffffff},   // ice
  {0x000000, 0x1e1e1e, 0x5a5a5a, 0x9a9a9a, 0xd6d6d6, 0xffffff},   // mono
};
uint16_t mThemeCol(int th, int k) {
  if (th < 0 || th >= TH_N) th = 0;
  k = k < 0 ? 0 : k > 255 ? 255 : k;
  float p = k / 255.0f * 5; int i = (int)p; if (i > 4) i = 4; float f = p - i;
  uint32_t a = STOPS[th][i], b = STOPS[th][i + 1];
  int r = (int)(((a >> 16) & 255) * (1 - f) + ((b >> 16) & 255) * f), g = (int)(((a >> 8) & 255) * (1 - f) + ((b >> 8) & 255) * f), bl = (int)((a & 255) * (1 - f) + (b & 255) * f);
  return rgb3(r, g, bl);
}
void mPalette(int th, uint16_t* pal) { for (int k = 0; k < 256; k++) pal[k] = mThemeCol(th, k); }

// ------------------------------------------------------------------ the glow buffer
uint8_t* ink = nullptr;
bool inkReady() { if (!ink) { ink = (uint8_t*)psram(INK_W * INK_H); if (ink) memset(ink, 0, INK_W * INK_H); } return ink != nullptr; }
void inkClear() { if (ink) memset(ink, 0, INK_W * INK_H); }
void inkFade(int keep) {
  if (!ink) return;
  uint32_t* p = (uint32_t*)ink;
  for (int i = 0; i < INK_W * INK_H / 4; i++) {
    uint32_t v = p[i]; if (!v) continue;
    uint32_t a = ((v & 0xFF) * keep) >> 8, b = (((v >> 8) & 0xFF) * keep) >> 8, c = (((v >> 16) & 0xFF) * keep) >> 8, d = ((v >> 24) * keep) >> 8;
    p[i] = a | b << 8 | c << 16 | d << 24;
  }
}
void inkAdd(int x, int y, int v) {
  if (!ink || (unsigned)x >= INK_W || (unsigned)y >= INK_H) return;
  int t = ink[y * INK_W + x] + v; ink[y * INK_W + x] = t > 255 ? 255 : t < 0 ? 0 : t;
}
void inkLine(float x0, float y0, float x1, float y1, int v) {
  float dx = x1 - x0, dy = y1 - y0; int n = (int)fmaxf(fabsf(dx), fabsf(dy)) + 1;
  for (int i = 0; i <= n; i++) {
    int x = (int)(x0 + dx * i / n), y = (int)(y0 + dy * i / n);
    inkAdd(x, y, v); inkAdd(x + 1, y, v / 3); inkAdd(x - 1, y, v / 3); inkAdd(x, y + 1, v / 3); inkAdd(x, y - 1, v / 3);
  }
}
void inkBlob(float cx, float cy, float r, int v) {
  int x0 = (int)(cx - r), x1 = (int)(cx + r) + 1, y0 = (int)(cy - r), y1 = (int)(cy + r) + 1;
  float r2 = r * r;
  for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
    float d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy); if (d2 >= r2) continue;
    float k = 1 - d2 / r2; inkAdd(x, y, (int)(v * k * k));
  }
}
void inkRing(float cx, float cy, float r, int v) {
  int n = (int)(r * 6.3f) + 8;
  for (int i = 0; i < n; i++) { float a = i * 6.2832f / n; inkAdd((int)(cx + cosf(a) * r), (int)(cy + sinf(a) * r), v); }
}
void inkShow(const uint16_t* pal, int y0, int y1) {
  if (!ink || !fb) return;
  static uint16_t row[SCR_W];
  y0 &= ~1;
  for (int y = y0; y < y1; y += 2) {
    const uint8_t* s = ink + (y >> 1) * INK_W;
    for (int x = 0; x < INK_W; x++) { uint16_t c = pal[s[x]]; row[x * 2] = c; row[x * 2 + 1] = c; }
    memcpy(fb + y * SCR_W, row, sizeof(row));
    if (y + 1 < y1) memcpy(fb + (y + 1) * SCR_W, row, sizeof(row));
  }
}
