// HOME FRONT drawing. Kept in step with public/thuisfront/dev/render.js (same numbers, same order),
// so the phone's preview matches the board.
#include "screen.h"
#include "font8x8.h"
#include "config.h"
#include "mem.h"
#if HF_RLCD
#include "battery.h"
#endif
#include <math.h>

#define W LCD_W
#define H LCD_H

uint8_t* FB = nullptr;
bool scrEffects = true;
static uint16_t lut[64], lutDim[64];
static uint8_t* rowTmp = nullptr;

struct Pal { float lo[3], bg[3], fg[3], hi[3], tx[3]; };
static const Pal PALS[4] = {
  { { 2, 12, 5 }, { 3, 18, 8 },   { 57, 255, 122 },  { 190, 255, 210 }, { 57, 255, 122 } },    // DOS GREEN
  { { 12, 8, 1 }, { 20, 13, 2 },  { 255, 196, 48 },  { 255, 240, 190 }, { 255, 200, 52 } },    // DOS YELLOW
  { { 0, 6, 52 }, { 0, 25, 166 }, { 110, 140, 255 }, { 242, 242, 255 }, { 242, 242, 255 } },   // DOS BLUE
  { { 3, 3, 3 },  { 12, 12, 12 }, { 192, 192, 192 }, { 255, 255, 255 }, { 225, 225, 225 } },   // DOS GRAY
};
static const float BLACK3[3] = { 0, 0, 0 };

static inline int rnd(float v) { return (int)floorf(v + 0.5f); }
static void lutSet(int i, const float* c) {
  int r = rnd(c[0]), g = rnd(c[1]), b = rnd(c[2]);
  lut[i] = lcdColor(r, g, b);
  lutDim[i] = lcdColor((int)(r * 0.55f), (int)(g * 0.55f), (int)(b * 0.55f));
}
static void lerp3(const float* a, const float* b, float f, float* o) { for (int k = 0; k < 3; k++) o[k] = a[k] + (b[k] - a[k]) * f; }
static void level(const Pal& p, const float* from, float v, float* o) {
  if (v <= 12) lerp3(from, p.fg, v / 12.0f, o); else lerp3(p.fg, p.hi, (v - 12) / 3.0f, o);
}
static void setTextRamp(int pal, int bg, float k) {
  const Pal& p = PALS[pal & 3];
  float c[3];
  for (int v = 0; v < 16; v++) {
    if (bg == 2) lerp3(p.tx, p.lo, (v / 15.0f) * k, c);
    else lerp3(bg == 1 ? p.bg : BLACK3, p.tx, (v / 15.0f) * k, c);
    lutSet(IX_T + v, c);
  }
}
void scrTextRamp(int pal) { setTextRamp(pal, 0, 1); }   // the 16 text levels in this DOS colour, on black (FOX)
static int vidPal = -1;
static void setVideoRamp(int pal) {
  if (pal == vidPal) return;
  vidPal = pal;
  const Pal& p = PALS[pal & 3];
  float c[3];
  for (int v = 0; v < 16; v++) { level(p, p.lo, v, c); lutSet(IX_V + v, c); }
}

void scrBegin() {
#if HF_RLCD
  // 400x300 = 120 KB: in PSRAM. In the internal memory it left too little for the TLS connection to error.blue
  // once the speaker (I2S) was on too (1.19 stayed OFFLINE)
  FB = (uint8_t*)hfMalloc(W * H);
  if (!FB) FB = (uint8_t*)heap_caps_malloc(W * H, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
#else
  FB = (uint8_t*)heap_caps_malloc(W * H, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!FB) FB = (uint8_t*)hfMalloc(W * H);
#endif
  rowTmp = (uint8_t*)malloc(W);
  memset(FB, IX_BLACK, W * H);
  float c[3];
  for (int v = 0; v < 16; v++) { level(PALS[0], PALS[0].bg, v, c); lutSet(IX_U + v, c); }
  const float bk[3] = { 0, 0, 0 }, red[3] = { 255, 40, 40 }, wh[3] = { 255, 255, 255 };
  lutSet(IX_BLACK, bk); lutSet(IX_RED, red); lutSet(IX_WHITE, wh);
  static const float SCENE[13][3] = { { 255, 201, 23 }, { 0, 48, 130 }, { 24, 34, 52 }, { 150, 150, 160 }, { 52, 52, 58 }, { 156, 70, 48 }, { 255, 236, 160 }, { 112, 112, 118 },
    { 150, 52, 36 }, { 56, 158, 64 }, { 28, 100, 46 }, { 110, 74, 44 }, { 232, 220, 190 } };   // the same as SCENE in render.js
  for (int i = 0; i < 13; i++) lutSet(IX_NSY + i, SCENE[i]);
  setTextRamp(0, 0, 1); setVideoRamp(0);
}
void scrFlush(bool scanlines, const uint16_t* plane) { lcdPush(FB, lut, scanlines ? lutDim : nullptr, plane); }
void scrPhotoRamp(int pal, uint16_t* out256) {
  const Pal& p = PALS[pal & 3];
  float c[3];
  for (int y = 0; y < 256; y++) { level(p, p.lo, y * 15.0f / 255.0f, c); out256[y] = lcdColor(rnd(c[0]), rnd(c[1]), rnd(c[2])); }
}

// ---------------- parts ----------------
static int fillOX = 0;                           // the ETA scenes: drawn as for 320 wide, moved by fillOX (OX in render.js)
void scrFill(int x, int y, int w, int h, uint8_t c) {
  x += fillOX;
  int x0 = max(0, x), y0 = max(0, y), x1 = min(W, x + w), y1 = min(H, y + h);
  if (x1 <= x0) return;
  for (int yy = y0; yy < y1; yy++) memset(FB + yy * W + x0, c, x1 - x0);
}
static const uint8_t CYR8[37][8] = {   // А-Я, then Ё Є І Ї Ґ (the same as CYR in render.js)
  { 0x0C, 0x1E, 0x33, 0x33, 0x3F, 0x33, 0x33, 0x00 }, { 0x7F, 0x46, 0x06, 0x3E, 0x66, 0x66, 0x3F, 0x00 },
  { 0x3F, 0x66, 0x66, 0x3E, 0x66, 0x66, 0x3F, 0x00 }, { 0x7F, 0x46, 0x06, 0x06, 0x06, 0x06, 0x0F, 0x00 },
  { 0x7C, 0x66, 0x66, 0x66, 0x66, 0x7F, 0x63, 0x00 }, { 0x7F, 0x46, 0x16, 0x1E, 0x16, 0x46, 0x7F, 0x00 },
  { 0x6B, 0x6B, 0x3E, 0x1C, 0x3E, 0x6B, 0x6B, 0x00 }, { 0x1E, 0x33, 0x30, 0x1C, 0x30, 0x33, 0x1E, 0x00 },
  { 0x63, 0x63, 0x73, 0x6B, 0x67, 0x63, 0x63, 0x00 }, { 0x1C, 0x63, 0x73, 0x6B, 0x67, 0x63, 0x63, 0x00 },
  { 0x67, 0x66, 0x36, 0x1E, 0x36, 0x66, 0x67, 0x00 }, { 0x78, 0x6C, 0x6C, 0x6C, 0x6C, 0x66, 0x63, 0x00 },
  { 0x63, 0x77, 0x7F, 0x7F, 0x6B, 0x63, 0x63, 0x00 }, { 0x33, 0x33, 0x33, 0x3F, 0x33, 0x33, 0x33, 0x00 },
  { 0x1C, 0x36, 0x63, 0x63, 0x63, 0x36, 0x1C, 0x00 }, { 0x7F, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x00 },
  { 0x3F, 0x66, 0x66, 0x3E, 0x06, 0x06, 0x0F, 0x00 }, { 0x3C, 0x66, 0x03, 0x03, 0x03, 0x66, 0x3C, 0x00 },
  { 0x3F, 0x2D, 0x0C, 0x0C, 0x0C, 0x0C, 0x1E, 0x00 }, { 0x33, 0x33, 0x33, 0x3E, 0x30, 0x33, 0x1E, 0x00 },
  { 0x08, 0x3E, 0x6B, 0x6B, 0x3E, 0x08, 0x1C, 0x00 }, { 0x63, 0x63, 0x36, 0x1C, 0x1C, 0x36, 0x63, 0x00 },
  { 0x33, 0x33, 0x33, 0x33, 0x33, 0x7F, 0x60, 0x00 }, { 0x33, 0x33, 0x33, 0x3E, 0x30, 0x30, 0x78, 0x00 },
  { 0x6B, 0x6B, 0x6B, 0x6B, 0x6B, 0x6B, 0x7F, 0x00 }, { 0x6B, 0x6B, 0x6B, 0x6B, 0x6B, 0xFF, 0x80, 0x00 },
  { 0x07, 0x06, 0x06, 0x3E, 0x66, 0x66, 0x3E, 0x00 }, { 0x63, 0x63, 0x63, 0x6F, 0x6B, 0x6B, 0x6F, 0x00 },
  { 0x06, 0x06, 0x06, 0x3E, 0x66, 0x66, 0x3E, 0x00 }, { 0x1E, 0x33, 0x30, 0x3C, 0x30, 0x33, 0x1E, 0x00 },
  { 0x33, 0x4B, 0x4B, 0x4F, 0x4B, 0x4B, 0x33, 0x00 }, { 0x7E, 0x63, 0x63, 0x7E, 0x78, 0x6C, 0x67, 0x00 },
  { 0x12, 0x00, 0x7F, 0x46, 0x1E, 0x46, 0x7F, 0x00 }, { 0x3C, 0x66, 0x03, 0x1F, 0x03, 0x66, 0x3C, 0x00 },
  { 0x1E, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x1E, 0x00 }, { 0x12, 0x00, 0x1E, 0x0C, 0x0C, 0x0C, 0x1E, 0x00 },
  { 0x60, 0x7F, 0x06, 0x06, 0x06, 0x06, 0x0F, 0x00 } };
// a character (code point) -> its glyph: 32-126 the 8x8 font, 0x100 + n Cyrillic glyph n, else '?' (as glyphOf in render.js)
static int glyphOf(uint32_t cp) {
  if (cp >= 32 && cp <= 126) return cp;
  if (cp >= 0x410 && cp <= 0x42F) return 0x100 + cp - 0x410;
  if (cp >= 0x430 && cp <= 0x44F) return 0x100 + cp - 0x430;
  switch (cp) {
    case 0x401: case 0x451: return 0x100 + 32;   // Ё
    case 0x404: case 0x454: return 0x100 + 33;   // Є
    case 0x406: case 0x456: return 0x100 + 34;   // І
    case 0x407: case 0x457: return 0x100 + 35;   // Ї
    case 0x490: case 0x491: return 0x100 + 36;   // Ґ
    case 0x2018: case 0x2019: case 0x2BC: return '\'';
    case 0xAB: case 0xBB: case 0x201C: case 0x201D: case 0x201E: return '"';
    case 0x2013: case 0x2014: return '-';
  }
  return '?';
}
static const uint8_t* glyphBits(int g) { return g >= 0x100 ? CYR8[g - 0x100] : FONT8 + (g - 32) * 8; }
// UTF-8 in, one glyph out per character (0 at the end)
static int nextChar(const char*& s) {
  uint8_t c = (uint8_t)*s;
  if (!c) return 0;
  s++;
  if (c < 0x80) return (c < 32 || c > 126) ? '?' : c;
  uint32_t cp;
  int more;
  if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; more = 1; }
  else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; more = 2; }
  else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; more = 3; }
  else return '?';
  for (; more && ((uint8_t)*s & 0xC0) == 0x80; more--, s++) cp = cp << 6 | ((uint8_t)*s & 0x3F);
  return more ? '?' : glyphOf(cp);
}
static void drawGlyph(int g, int x, int y, int k, uint8_t c) {
  const uint8_t* bits = glyphBits(g);
  for (int r = 0; r < 8; r++) {
    if (!bits[r]) continue;
    for (int b = 0; b < 8; b++) if (bits[r] & (1 << b)) scrFill(x + b * k, y + r * k, k, k, c);
  }
}
int scrTextW(const char* s, int k) { int n = 0; while (nextChar(s)) n++; return n * 8 * k; }
void scrText(const char* s, int x, int y, int k, uint8_t c) {
  int i = 0, ch;
  while ((ch = nextChar(s))) {
    const uint8_t* g = glyphBits(ch);
    for (int r = 0; r < 8; r++) {
      uint8_t bits = g[r];
      if (!bits) continue;
      for (int b = 0; b < 8; b++) if (bits & (1 << b)) scrFill(x + (i * 8 + b) * k, y + r * k, k, k, c);
    }
    i++;
  }
}
void scrCenter(const char* s, int y, int k, uint8_t c) { scrText(s, (W - scrTextW(s, k)) / 2, y, k, c); }
void scrLine(int x0, int y0, int x1, int y1, uint8_t c) {
  int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy, n = 0;
  for (;;) {
    if (x0 >= 0 && y0 >= 0 && x0 < W && y0 < H) FB[y0 * W + x0] = c;
    if ((x0 == x1 && y0 == y1) || ++n > 2000) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}
struct Rng {                      // mulberry32, the same numbers as the web page
  uint32_t a;
  explicit Rng(uint32_t s) : a(s) {}
  double next() {
    a += 0x6D2B79F5u;
    uint32_t t = a;
    t = (t ^ (t >> 15)) * (t | 1u);
    t ^= t + (t ^ (t >> 7)) * (t | 61u);
    return (double)(t ^ (t >> 14)) / 4294967296.0;
  }
};

// ---------------- text pictures ----------------
#if !HF_C6                        // (the C6 board keeps big ones in the flash: media_c6.cpp)
TextPic* textDecode(const uint8_t* d, size_t len) {
  if (len < 16 || memcmp(d, "HFT1", 4)) return nullptr;
  auto u16 = [&](size_t o) { return (uint16_t)(d[o] | (d[o + 1] << 8)); };
  TextPic* t = new TextPic();
  t->w = u16(4); t->h = u16(6); t->x = (int16_t)u16(8); t->y = (int16_t)u16(10); t->n = u16(12);
  if (!t->w || !t->h || (uint32_t)t->w * t->h > 1600000) { delete t; return nullptr; }
  size_t o = 16;
  if (t->n) {
    if (o + (size_t)t->n * 8 > len) t->n = (len - o) / 8;
    t->boxes = (uint16_t*)hfMalloc(t->n * 8);
    for (int i = 0; i < t->n * 4; i++) t->boxes[i] = u16(o + i * 2);
    o += t->n * 8;
  }
  size_t total = (size_t)t->w * t->h, p = 0;
  t->px = (uint8_t*)hfMalloc(total);
  if (!t->px) { textFree(t); return nullptr; }
  while (o < len && p < total) {
    uint8_t b = d[o++], v = b & 15;
    size_t run = (b >> 4) + 1;
    if (run == 16) run = 16 + (o < len ? d[o++] : 0);
    if (p + run > total) run = total - p;
    memset(t->px + p, v, run);
    p += run;
  }
  if (p < total) memset(t->px + p, 0, total - p);
  return t;
}
void textFree(TextPic* t) {
  if (!t) return;
  free(t->boxes); free(t->px);
  delete t;
}
#endif
static void blit(const TextPic* t, int dx, int dy, int sx = 0, int sy = 0, int sw = -1, int sh = -1) {
  if (sw < 0) sw = t->w;
  if (sh < 0) sh = t->h;
  int ya = max(0, -dy), yb = min(sh, H - dy), xa = max(0, -dx), xb = min(sw, W - dx);
  for (int yy = ya; yy < yb; yy++) {
    const uint8_t* row = t->px + (size_t)(sy + yy) * t->w + sx;
    uint8_t* o = FB + (dy + yy) * W + dx;
    for (int xx = xa; xx < xb; xx++) { uint8_t v = row[xx]; if (v) o[xx] = IX_T + v; }
  }
}
static void glitchRows(uint32_t seed, double chance, double maxShift) {
  Rng r(seed);
  if (r.next() < chance) {
    int n = 1 + (int)floor(r.next() * 3);
    for (int s = 0; s < n; s++) {
      int sy = (int)floor(r.next() * H), sh = 2 + (int)floor(r.next() * 10), dx = (int)floor((r.next() - 0.5) * 2 * maxShift + 0.5);
      for (int y = sy; y < min(H, sy + sh); y++) {
        memcpy(rowTmp, FB + y * W, W);
        for (int x = 0; x < W; x++) { int sx = x - dx; FB[y * W + x] = (sx >= 0 && sx < W) ? rowTmp[sx] : rowTmp[0]; }
      }
    }
    if (r.next() < 0.5) {
      int y = (int)floor(r.next() * H);
      for (int x = 0; x < W; x++) if (r.next() < 0.3) FB[y * W + x] = IX_T + 3 + (int)floor(r.next() * 6);
    }
  }
}
// returns the text brightness (pulse), 0-1
static float drawText(const TextPic* t, uint8_t anim, int sp, float tA) {
  switch (anim) {
    case A_SCROLL: {
      float pps = 15 + sp * 15, total = t->w + W;
      blit(t, rnd(W - fmodf(tA * pps, total)), t->y);
      return 1;
    }
    case A_RISE: {
      float pps = 8 + sp * 7, total = t->h + H;
      blit(t, t->x, rnd(H - fmodf(tA * pps, total)));
      return 1;
    }
    case A_TYPE: {
      int n = t->n;
      if (!n) { blit(t, t->x, t->y); return 1; }
      float cps = 2 + sp * 2;
      int steps = n + (int)ceilf(cps * 3);
      int k = (int)floorf(tA * cps) % steps, shown = min(k, n);
      for (int i = 0; i < shown; i++) { const uint16_t* b = t->boxes + i * 4; blit(t, t->x + b[0], t->y + b[1], b[0], b[1], b[2], b[3]); }
      const uint16_t* b = t->boxes + max(0, shown - 1) * 4;
      if (((int)floorf(tA * 2.5f)) % 2 == 0 || shown < n) {
        int cx = shown ? b[0] + b[2] : b[0], ch = max(4, rnd(b[3] * 0.55f));
        scrFill(t->x + cx + 1, t->y + b[1] + rnd((b[3] - ch) / 2.0f), max(2, rnd(b[3] * 0.3f)), ch, IX_T + 15);
      }
      return 1;
    }
    case A_BLINK: {
      float hz = 0.5f + sp * 0.25f;
      if (((int)floorf(tA * hz * 2)) % 2 == 0) blit(t, t->x, t->y);
      return 1;
    }
    case A_WAVE: {
      float w = 1.5f + sp * 0.5f;
      for (int i = 0; i < t->w; i++) {
        int x = t->x + i;
        if (x < 0 || x >= W) continue;
        int dy = rnd(7 * sinf((t->x + i) * 0.055f - tA * w));
        blit(t, x, t->y + dy, i, 0, 1, t->h);
      }
      return 1;
    }
    case A_GLITCH:
      blit(t, t->x, t->y);
      glitchRows((uint32_t)floorf(tA * 12) + 1, 0.12 + sp * 0.045, 6 + sp * 4);
      return 1;
    case A_PULSE:
      blit(t, t->x, t->y);
      return 0.3f + 0.7f * (0.5f + 0.5f * sinf(tA * (1.2f + sp * 0.45f)));
    default:
      blit(t, t->x, t->y);
      return 1;
  }
}

// ---------------- video ----------------
static inline uint8_t nib(const uint8_t* p, int i) { uint8_t b = p[i >> 1]; return (i & 1) ? (b & 15) : (b >> 4); }
static void drawVideo(const uint8_t* f, int fw, int fh) {
  if (fw == W && fh == H) {
    for (int i = 0; i < W * H; i += 2) { uint8_t b = f[i >> 1]; FB[i] = IX_V + (b >> 4); FB[i + 1] = IX_V + (b & 15); }
    return;
  }
  if (fw * 2 == W && fh * 2 == H) {
    for (int y = 0; y < fh; y++) {
      uint8_t* o = FB + y * 2 * W;
      for (int x = 0; x < fw; x++) { uint8_t v = IX_V + nib(f, y * fw + x); o[x * 2] = o[x * 2 + 1] = o[W + x * 2] = o[W + x * 2 + 1] = v; }
    }
    return;
  }
  for (int y = 0; y < H; y++) { int sy = y * fh / H; for (int x = 0; x < W; x++) FB[y * W + x] = IX_V + nib(f, sy * fw + x * fw / W); }
}
static void drawNoSignal(uint32_t now) {
  Rng r(now / 50);
  for (int y = 0; y < H; y += 2) for (int x = 0; x < W; x += 2) {
    uint8_t v = IX_V + (int)floor(r.next() * 7);
    int o = y * W + x;
    FB[o] = FB[o + 1] = FB[o + W] = FB[o + W + 1] = v;
  }
  const int by = (H - 32) >> 1;
  scrFill((W - 160) >> 1, by, 160, 32, IX_BLACK);
  scrCenter("NO SIGNAL", by + 8, 2, IX_U + 15);
}

const uint16_t* scrComm(const CommSet& c, const TextPic* t, const Media& m, float tA, uint32_t nowMs) {
  setVideoRamp(c.vpal == NOFILTER ? 0 : c.vpal);
  const uint16_t* plane = nullptr;
  if (c.mode == M_PHOTO) {
    if (m.photo) { memset(FB, IX_PLANE, W * H); plane = m.photo; }
    else { memset(FB, IX_T, W * H); scrText("NO PHOTO YET", 4, 4, 1, IX_U + 6); }
  } else if (c.mode == M_VIDEO || c.mode == M_BOTH) {
    uint32_t grey = m.gray && m.grayAt && nowMs - m.grayAt < 3000 ? m.grayAt : 0;
    uint32_t col = m.color && m.colorAt && nowMs - m.colorAt < 3000 ? m.colorAt : 0;
    if (col && col >= grey) { memset(FB, IX_PLANE, W * H); plane = m.color; }
    else if (grey) drawVideo(m.gray, m.fw, m.fh);
    else if (c.mode == M_VIDEO) drawNoSignal(scrEffects ? nowMs : 0);
    else { memset(FB, IX_T, W * H); scrText("NO VIDEO", 4, 4, 1, IX_U + 6); }
  } else memset(FB, IX_T, W * H);
  float k = 1;
  if (c.mode != M_VIDEO) {
    if (t) k = drawText(t, scrEffects ? c.anim : (uint8_t)A_STATIC, c.speed, tA);
    else if (c.mode == M_TEXT) scrCenter("NO TEXT YET", (H >> 1) - 4, 1, IX_U + 5);
  }
  setTextRamp(c.tpal, c.mode == M_TEXT ? c.bg : 0, k);
  return plane;
}

// ---------------- CLOCK: big dot-matrix digits (the same as drawClock in render.js) ----------------
// 5x7 glyphs, one byte per row, bit 4 = the left column; index 10 = '-', 11 = ' ', 12 = '+'
static const uint8_t GLYPH[13][7] = {
  { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E }, { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E },
  { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F }, { 0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E },
  { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 }, { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E },
  { 0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E }, { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 },
  { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E }, { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C },
  { 0, 0, 0, 0x1F, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 }, { 0, 0x04, 0x04, 0x1F, 0x04, 0x04, 0 } };
static const uint8_t COLON[7] = { 0, 0, 1, 0, 1, 0, 0 };
static const char* const WDAY[] = { "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT" };
static const char* const MONTH[] = { "JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" };
static void dot(int x, int y, int d, uint8_t c) {
  for (int r = 0; r < d; r++) {
    bool e = r == 0 || r == d - 1, n = r == 1 || r == d - 2;
    int inset = d >= 6 ? (e ? 2 : n ? 1 : 0) : d >= 4 ? (e ? 1 : 0) : 0;
    scrFill(x + inset, y + r, d - 2 * inset, 1, c);
  }
}
static void matrix(const char* s, int x, int y, int p, int d, uint8_t lit, uint8_t ghost, bool colonOn) {
  for (; *s; s++) {
    bool colon = *s == ':';
    int w = colon ? 1 : 5;
    const uint8_t* rows = GLYPH[*s >= '0' && *s <= '9' ? *s - '0' : *s == '-' ? 10 : *s == '+' ? 12 : 11];
    for (int r = 0; r < 7; r++) for (int c = 0; c < w; c++) {
      bool on = colon ? colonOn && COLON[r] : (rows[r] >> (4 - c)) & 1;
      dot(x + c * p, y + r * p, d, on ? lit : ghost);
    }
    x += (w + 1) * p;
  }
}
// an alarm's time: "07:00" (24 h) or "7:00AM"
static void alarmHm(char* b, int n, int mins, bool h24) {
  int h = mins / 60 % 24, m = mins % 60;
  if (h24) snprintf(b, n, "%02d:%02d", h, m);
  else snprintf(b, n, "%d:%02d%s", h % 12 ? h % 12 : 12, m, h < 12 ? "AM" : "PM");
}
// what the clock says about the alarm (as alarmLine in render.js); sleepRow: the dots of the sleep left go under it
static void alarmLine(char* al, int n, const AlarmView* av, bool h24, bool* sleepRow) {
  al[0] = 0; *sleepRow = false;
  if (!av) return;
  char hm[12];
  alarmHm(hm, sizeof(hm), av->at, h24);
  if (av->snoozing) { int s = max(0, (int)av->snoozeSecs); snprintf(al, n, "SNOOZE %d:%02d  ALARM %s", s / 60, s % 60, hm); return; }
  if (av->next < 0) return;
  if (av->sleep) { int m = (int)((av->secs + 59) / 60); snprintf(al, n, "SLEEP %dH%02d  ALARM %s", m / 60, m % 60, hm); *sleepRow = true; return; }
  if (av->wday >= 0) snprintf(al, n, "ALARM %s %s", WDAY[av->wday % 7], hm);
  else snprintf(al, n, "ALARM %s%s", av->tomorrow ? "TOMORROW " : "", hm);
}
void scrClock(const ClockSet& k, const struct tm* t, int ms, const AlarmView* av) {
  memset(FB, IX_T, W * H);
  bool big = k.sec == 2, h24 = k.h24;
  char str[12], line[40] = "", al[48] = "";
  bool sleepRow = false;
  if (!t) { strcpy(str, big ? "--:--:--" : "--:--"); strcpy(line, "NO TIME YET"); }
  else {
    int h = t->tm_hour;
    if (!h24) { h %= 12; if (!h) h = 12; }
    if (h24) snprintf(str, sizeof(str), "%02d:%02d", h, t->tm_min); else snprintf(str, sizeof(str), "%2d:%02d", h, t->tm_min);
    if (big) { size_t n = strlen(str); snprintf(str + n, sizeof(str) - n, ":%02d", t->tm_sec); }
    if (k.date) snprintf(line, sizeof(line), "%s %d %s %d", WDAY[t->tm_wday % 7], t->tm_mday, MONTH[t->tm_mon % 12], t->tm_year + 1900);
    if (!h24) { size_t n = strlen(line); snprintf(line + n, sizeof(line) - n, "%s%s", n ? "  " : "", t->tm_hour < 12 ? "AM" : "PM"); }
    alarmLine(al, sizeof(al), av, h24, &sleepRow);
  }
  // the dots: as big as fit across (320 wide: 12, or 8 with seconds); the row of seconds and the date the same
  int cols = big ? 39 : 25, p = big ? min(8, (W - 6) / 39) : min(12, (W - 8) / 25), d = p - 2;
  int tw = cols * p - (p - d), th = 7 * p - (p - d);
  int ds = min(5, (W - 8) / 60), dd = max(2, ds - 2), rw = 59 * ds + dd;
  int lk = scrTextW(line, 2) <= W - 4 ? 2 : 1, ak = scrTextW(al, 2) <= W - 4 ? 2 : 1;
  bool row = !big && k.sec != 0;
  // the sleep left: a dot for each half hour of the goal (lit: still to sleep), in 90-minute cycles of three
  const int sn = av ? av->goal : 16, sg = (sn + 2) / 3, sd = dd * 2, sstep = min(sd + 6, (rw - (sg - 1) * sd) / max(1, sn));
  const int sw = sn * sstep + (sg - 1) * sd - (sstep - sd);
  int total = th + (row ? 10 + dd : 0) + (line[0] ? 12 + 8 * lk : 0) + (al[0] ? 10 + 8 * ak : 0) + (sleepRow ? 8 + sd : 0);
  int y = rnd((H - total) / 2.0f), x = rnd((W - tw) / 2.0f);
  if (y < 2) y = 2;
  matrix(str, x, y, p, d, IX_T + 15, IX_T + 2, !scrEffects || !t || ms < 500);
  y += th;
  if (row) {
    y += 10;
    int rx = rnd((W - rw) / 2.0f);
    for (int i = 0; i < 60; i++) dot(rx + i * ds, y, dd, t && i <= t->tm_sec ? IX_T + 15 : IX_T + 2);
    y += dd;
  }
  if (line[0]) { y += 12; scrText(line, (W - scrTextW(line, lk)) / 2, y, lk, IX_T + 11); y += 8 * lk; }
  if (al[0]) { y += 10; scrText(al, (W - scrTextW(al, ak)) / 2, y, ak, IX_T + 14); y += 8 * ak; }
  if (sleepRow) {
    y += 8;
    int lit = (int)min((int32_t)sn, (av->secs + 1799) / 1800), sx = rnd((W - sw) / 2.0f);
    for (int i = 0; i < sn; i++) dot(sx + i * sstep + (i / 3) * sd, y, sd, i < lit ? IX_T + 15 : IX_T + 2);
  }
  setTextRamp(k.pal, k.bg ? 1 : 0, 1);
}
// an alarm ringing (as drawAlarm in render.js): a blinking frame, the time, the label, how to stop it
void scrAlarm(const ClockSet& k, const struct tm* t, int ms, const AlarmView& av, const char* hint, uint32_t nowMs) {
  memset(FB, IX_T, W * H);
  const bool on = !scrEffects || (nowMs / 500) % 2 == 0;
  const int b = max(3, W / 80);
  if (on) { scrFill(0, 0, W, b, IX_T + 15); scrFill(0, H - b, W, b, IX_T + 15); scrFill(0, 0, b, H, IX_T + 15); scrFill(W - b, 0, b, H, IX_T + 15); }
  char str[12];
  if (!t) strcpy(str, "--:--");
  else {
    int h = t->tm_hour;
    if (!k.h24) { h %= 12; if (!h) h = 12; }
    if (k.h24) snprintf(str, sizeof(str), "%02d:%02d", h, t->tm_min); else snprintf(str, sizeof(str), "%2d:%02d", h, t->tm_min);
  }
  const char* lb = av.lb[0] ? av.lb : "ALARM";
  int p = min(12, (W - 8) / 25), d = p - 2, tw = 25 * p - (p - d), th = 7 * p - (p - d);
  int lk = scrTextW(lb, 3) <= W - 2 * b - 8 ? 3 : scrTextW(lb, 2) <= W - 2 * b - 8 ? 2 : 1;
  int hk = scrTextW(hint, 2) <= W - 2 * b - 8 ? 2 : 1;
  int total = 8 * lk + 14 + th + 14 + 8 * hk;
  int y = rnd((H - total) / 2.0f);
  scrText(lb, (W - scrTextW(lb, lk)) / 2, y, lk, on ? IX_T + 15 : IX_T + 9);
  y += 8 * lk + 14;
  matrix(str, rnd((W - tw) / 2.0f), y, p, d, IX_T + 15, IX_T + 2, true);
  y += th + 14;
  scrText(hint, (W - scrTextW(hint, hk)) / 2, y, hk, IX_T + 10);
  setTextRamp(k.pal, k.bg ? 1 : 0, 1);
  (void)ms;
}

// ---------------- ETA: when I arrive, with a description and a progress bar (the same as drawEta in render.js) ----------------
// word wrap for the 8x8 font, on glyphs (t, len): lines of at most max letters (a longer word is cut);
// out/outLen get the first `keep` lines; returns how many lines it takes
struct GLine { uint16_t g[40]; int n; };
static int wrapWords(const uint16_t* t, int len, int max, GLine* out, int keep) {
  int n = 0, ll = 0, i = 0;
  uint16_t line[40];
  auto push = [&](const uint16_t* s, int l) { if (n < keep) { memcpy(out[n].g, s, l * 2); out[n].n = l; } n++; };
  while (i < len) {
    while (i < len && t[i] == ' ') i++;
    if (i >= len) break;
    const uint16_t* w = t + i;
    int wl = 0;
    while (i < len && t[i] != ' ') { i++; wl++; }
    while (wl > max) { if (ll) { push(line, ll); ll = 0; } push(w, max); w += max; wl -= max; }
    if (!wl) continue;
    if (!ll) { memcpy(line, w, wl * 2); ll = wl; }
    else if (ll + 1 + wl <= max) { line[ll++] = ' '; memcpy(line + ll, w, wl * 2); ll += wl; }
    else { push(line, ll); memcpy(line, w, wl * 2); ll = wl; }
  }
  if (ll) push(line, ll);
  return n;
}
// a description about a train or a car -> the progress bar is a little scene: 1 = a train going to the station,
// 2 = a car driving home, 3 = a taxi. Whole words ("CAR") or word starts ("TRAIN*"); the first word that matches
// decides (as sceneOf / SCENE_WORDS in render.js). Each list starts with its kind.
static const char* const SCENE_TRAIN[] = { "TRAIN*", "TREIN*", "SPRINTER*", "INTERCITY*", "ПОТЯГ*", "ПОТЯЗ*", "ПОЇЗД*", "ПОЕЗД*", "ЕЛЕКТРИЧК*", "ЭЛЕКТРИЧК*" };
static const char* const SCENE_TAXI[] = { "TAXI*", "ТАКСІ*", "ТАКСИ*" };
static const char* const SCENE_CAR[] = { "CAR", "CARS", "AUTO", "AUTOS", "AUTOMOBIL*", "АВТО", "АВТОМОБІЛ*", "АВТОМОБИЛ*", "АВТІВК*", "МАШИН*" };
static uint16_t upper(uint16_t g) { return g >= 'a' && g <= 'z' ? g - 32 : g; }   // Cyrillic glyphs are capitals already
static bool isLetter(uint16_t g) { return (g >= 'A' && g <= 'Z') || g >= 0x100; }
static bool wordIs(const uint16_t* t, int n, const char* w) {     // t = one word (glyphs, capitals), n long
  uint16_t k[16]; int kn = 0; bool pre = false;
  for (const char* q = w; kn < 16;) { int g = nextChar(q); if (!g) break; if (g == '*') { pre = true; break; } k[kn++] = upper(g); }
  if (pre ? n < kn : n != kn) return false;
  for (int i = 0; i < kn; i++) if (t[i] != k[i]) return false;
  return true;
}
static int sceneOf(const uint16_t* t0, int len) {
  uint16_t t[64]; if (len > 64) len = 64;
  for (int i = 0; i < len; i++) t[i] = upper(t0[i]);
  for (int i = 0; i < len;) {
    if (!isLetter(t[i])) { i++; continue; }
    int j = i; while (j < len && isLetter(t[j])) j++;
    for (const char* w : SCENE_TRAIN) if (wordIs(t + i, j - i, w)) return 1;
    for (const char* w : SCENE_TAXI) if (wordIs(t + i, j - i, w)) return 3;
    for (const char* w : SCENE_CAR) if (wordIs(t + i, j - i, w)) return 2;
    i = j;
  }
  return 0;
}
static void trainCar(int x, int y, int len, bool cab, int wheel) {
  scrFill(x + 1, y + 8, len - 2, 1, IX_DARK);
  scrFill(x, y + 9, len, 12, IX_NSY);
  for (int wx = x + 3; wx + 5 <= x + len - (cab ? 10 : 3); wx += 7) scrFill(wx, y + 11, 5, 4, IX_GLASS);
  scrFill(x, y + 17, len, 2, IX_NSB);
  int door = x + (cab ? 12 : (len >> 1) - 2);
  scrFill(door, y + 11, 4, 9, IX_NSB);
  scrFill(door + 1, y + 12, 2, 3, IX_GLASS);
  scrFill(x + 2, y + 21, len - 4, 1, IX_DARK);
  const int ws[4] = { x + 4, x + 9, x + len - 10, x + len - 5 };
  for (int wx : ws) { scrFill(wx - 1, y + 21, 3, 3, IX_BLACK); scrFill(wx - 1 + wheel, y + 22, 1, 1, IX_RAIL); }
  if (cab) {
    for (int r = 0; r < 4; r++) scrFill(x + len - 4 + r, y + 9 + r, 4 - r, 1, IX_T);
    scrFill(x + len - 9, y + 11, 5, 4, IX_GLASS);
    scrFill(x + len - 3, y + 15, 2, 2, IX_LAMP);
    scrFill(x + 10, y + 7, 8, 1, IX_RAIL);
    scrFill(x + 12, y + 6, 1, 1, IX_RAIL); scrFill(x + 13, y + 5, 1, 1, IX_RAIL); scrFill(x + 14, y + 4, 1, 1, IX_RAIL);
    scrFill(x + 13, y + 3, 1, 1, IX_RAIL); scrFill(x + 12, y + 2, 1, 1, IX_RAIL);
    scrFill(x + 9, y + 1, 7, 1, IX_RAIL);
  }
}
// overhead wire, a platform under a canopy with a clock and a sign, the station with its clock tower, a buffer stop,
// and the train: at p = 0 on the left, at p = 1 at the buffer stop (as drawTrainScene in render.js)
static void trainScene(int y, double p, int wheel) {
  const int SW = 320, ox = W < SW ? W - SW : (W - SW) >> 1;   // drawn for 320 wide; narrower: its right end, wider: in the middle
  fillOX = ox;
  scrFill(0, y, 196, 1, IX_RAIL);
  for (int mx : { 40, 104, 168 }) { scrFill(mx, y, 1, 22, IX_PLAT); scrFill(mx - 3, y + 1, 7, 1, IX_PLAT); }
  scrFill(190, y + 20, 94, 3, IX_PLAT);
  for (int cx : { 198, 230, 262 }) scrFill(cx, y + 4, 2, 16, IX_PLAT);
  const int bx = 284;
  scrFill(bx, y + 8, SW - bx, 16, IX_BRICK);
  scrFill(bx + 1, y + 5, SW - bx - 1, 1, IX_DARK); scrFill(bx - 1, y + 6, SW - bx + 1, 2, IX_DARK);
  scrFill(bx, y + 8, SW - bx, 1, IX_CREAM);
  scrFill(bx + 4, y + 10, 28, 3, IX_NSB);
  for (int x = bx + 6; x < bx + 30; x += 4) scrFill(x, y + 11, 3, 1, IX_WHITE);
  for (int wx : { bx + 3, bx + 9, bx + 23, bx + 29 }) { scrFill(wx + 1, y + 14, 1, 1, IX_LAMP); scrFill(wx, y + 15, 3, 6, IX_LAMP); }
  scrFill(bx + 15, y + 15, 6, 1, IX_CREAM); scrFill(bx + 15, y + 16, 6, 8, IX_GLASS);
  scrFill(bx + 13, y + 1, 10, 7, IX_BRICK);
  scrFill(bx + 15, y, 6, 1, IX_DARK); scrFill(bx + 12, y + 1, 12, 1, IX_DARK);
  scrFill(bx + 16, y + 2, 4, 1, IX_WHITE); scrFill(bx + 15, y + 3, 6, 3, IX_WHITE); scrFill(bx + 16, y + 6, 4, 1, IX_WHITE);
  scrFill(bx + 17, y + 3, 1, 2, IX_BLACK); scrFill(bx + 18, y + 4, 2, 1, IX_BLACK);
  scrFill(279, y + 14, 5, 5, IX_RED);
  scrFill(279, y + 15, 5, 1, IX_WHITE); scrFill(279, y + 17, 5, 1, IX_WHITE);
  scrFill(280, y + 19, 2, 5, IX_DARK);
  scrFill(0, y + 24, bx, 1, IX_RAIL);
  for (int x = 2; x < bx; x += 6) scrFill(x, y + 25, 3, 2, IX_DARK);
  const int L = 66, front = 4 + L + (int)floor(p * (278 + ox - 4 - L)) - ox;   // from x 4 on the screen to the buffer stop
  trainCar(front - L, y, 30, false, wheel);
  scrFill(front - L + 30, y + 15, 2, 2, IX_DARK);
  trainCar(front - 34, y, 34, true, wheel);
  scrFill(194, y + 1, 90, 2, IX_DARK); scrFill(194, y + 3, 90, 1, IX_PLAT);
  scrFill(214, y + 4, 1, 1, IX_RAIL);
  scrFill(213, y + 5, 3, 1, IX_WHITE); scrFill(212, y + 6, 5, 2, IX_WHITE); scrFill(213, y + 8, 3, 1, IX_WHITE);
  scrFill(214, y + 6, 1, 2, IX_BLACK);
  scrFill(244, y + 4, 1, 1, IX_RAIL); scrFill(239, y + 5, 11, 3, IX_NSB); scrFill(241, y + 6, 7, 1, IX_WHITE);
  fillOX = 0;
}
// a car (or a taxi) from the side, x = its left end, 32 long, driving right; phase -1 = standing still (as car() in render.js)
static void carDraw(int x, int y, bool taxi, int phase) {
  const uint8_t body = taxi ? IX_NSY : IX_RED;
  scrFill(x + 10, y + 9, 12, 1, body);
  scrFill(x + 9, y + 10, 15, 1, body); scrFill(x + 8, y + 11, 17, 1, body); scrFill(x + 7, y + 12, 19, 1, body);
  scrFill(x + 10, y + 10, 6, 1, IX_GLASS); scrFill(x + 17, y + 10, 6, 1, IX_GLASS);
  scrFill(x + 9, y + 11, 7, 2, IX_GLASS); scrFill(x + 17, y + 11, 7, 2, IX_GLASS); scrFill(x + 24, y + 12, 1, 1, IX_GLASS);
  scrFill(x + 1, y + 13, 30, 1, body); scrFill(x, y + 14, 32, 2, body);
  scrFill(x, y + 16, 4, 3, body); scrFill(x + 11, y + 16, 11, 3, body); scrFill(x + 29, y + 16, 3, 3, body);
  if (taxi) {
    scrFill(x + 13, y + 7, 6, 2, IX_WHITE); scrFill(x + 14, y + 8, 4, 1, IX_BLACK);
    for (int i = 0; i < 13; i++) scrFill(x + 3 + i * 2, y + 14 + (i & 1), 2, 1, IX_BLACK);
  }
  scrFill(x + 16, y + 13, 1, 5, IX_DARK);
  scrFill(x + 13, y + 15, 2, 1, IX_DARK); scrFill(x + 19, y + 15, 2, 1, IX_DARK);
  scrFill(x + 30, y + 14, 2, 2, IX_LAMP);
  scrFill(x, y + 14, 1, 2, taxi ? IX_RED : IX_ROOF);
  scrFill(x + 1, y + 19, 3, 1, IX_DARK); scrFill(x + 11, y + 19, 11, 1, IX_DARK); scrFill(x + 29, y + 19, 2, 1, IX_DARK);
  for (int cx : { x + 7, x + 25 }) {
    scrFill(cx - 1, y + 16, 3, 1, IX_DARK); scrFill(cx - 2, y + 17, 5, 3, IX_DARK); scrFill(cx - 1, y + 20, 3, 1, IX_DARK);
    scrFill(cx - 1, y + 17, 3, 3, IX_PLAT); scrFill(cx, y + 18, 1, 1, IX_RAIL);
    int sp = phase > 0 ? 1 : 0;
    scrFill(sp ? cx + 1 : cx - 1, y + 17, 1, 1, IX_DARK); scrFill(sp ? cx - 1 : cx + 1, y + 19, 1, 1, IX_DARK);
  }
  if (phase >= 0) { scrFill(x - 3 - phase * 2, y + 18, 2, 1, IX_RAIL); scrFill(x - 7 - phase * 3, y + 16, 2, 2, IX_PLAT); }
}
// a road with lamp posts and a tree, a house with lit windows, and the car: p = 0 on the left, 1 at the house
static void carScene(int y, double p, int phase, bool taxi) {
  const int SW = 320, ox = W < SW ? W - SW : (W - SW) >> 1;   // drawn for 320 wide; narrower: its right end, wider: in the middle
  fillOX = ox;
  for (int lx : { 66, 186 }) { scrFill(lx, y + 4, 1, 18, IX_PLAT); scrFill(lx, y + 3, 4, 1, IX_PLAT); scrFill(lx + 2, y + 4, 3, 1, IX_LAMP); }
  scrFill(125, y + 12, 3, 10, IX_TRUNK);
  scrFill(122, y + 1, 9, 1, IX_LEAF); scrFill(120, y + 2, 13, 2, IX_LEAF); scrFill(119, y + 4, 15, 6, IX_LEAF);
  scrFill(120, y + 10, 13, 2, IX_LEAF); scrFill(122, y + 12, 9, 1, IX_LEAF);
  scrFill(128, y + 6, 5, 4, IX_LEAFD); scrFill(126, y + 10, 6, 2, IX_LEAFD); scrFill(121, y + 3, 2, 1, IX_LEAFD);
  const int hx = 284;
  scrFill(hx + 25, y, 3, 6, IX_BRICK); scrFill(hx + 24, y, 5, 1, IX_DARK);
  for (int r = 0; r < 9; r++) scrFill(hx + 15 - 2 * r, y + r, 4 + 4 * r, 1, IX_ROOF);
  scrFill(hx + 1, y + 9, 32, 13, IX_BRICK);
  scrFill(hx + 15, y + 4, 4, 3, IX_LAMP); scrFill(hx + 17, y + 4, 1, 3, IX_DARK);
  for (int wx : { hx + 3, hx + 24 }) { scrFill(wx, y + 12, 7, 5, IX_LAMP); scrFill(wx + 3, y + 12, 1, 5, IX_DARK); scrFill(wx, y + 14, 7, 1, IX_DARK); scrFill(wx, y + 17, 7, 1, IX_CREAM); }
  scrFill(hx + 14, y + 13, 6, 9, IX_LEAFD); scrFill(hx + 18, y + 17, 1, 1, IX_LAMP);
  scrFill(0, y + 22, SW, 1, IX_PLAT);
  scrFill(0, y + 23, SW, 4, IX_DARK);
  for (int x = 4; x < SW; x += 14) scrFill(x, y + 24, 7, 1, IX_CREAM);
  carDraw(4 + (int)floor(p * (279 + ox - 4 - 32)) - ox, y + 1, taxi, phase);   // from x 4 on the screen to the house
  fillOX = 0;
}
// the words on the ETA screen: 0 = English, 1 = Ukrainian (the same as ETA_TXT in render.js)
static const char* const ETA_TXT[2][11] = {
  { "ETA", "ARRIVES ", "ARRIVED ", "ARRIVED", "ON MY WAY SINCE ", "ON MY WAY", "ON THE WAY SINCE ", "ARRIVING NOW", "LATE", "NO ARRIVAL SET", "WAITING FOR THE TIME" },
  { "ПРИЇЗД", "БУДУ О ", "НА МІСЦІ О ", "НА МІСЦІ", "В ДОРОЗІ З ", "В ДОРОЗІ", "В ДОРОЗІ З ", "ОСЬ-ОСЬ БУДУ", "ЗАПІЗНЮЮСЬ", "ЧАС НЕ ЗАДАНО", "ЧЕКАЮ НА ЧАС" } };
static void hmStr(char* b, const struct tm* t) { snprintf(b, 6, "%02d:%02d", t->tm_hour, t->tm_min); }
void scrEta(const EtaSet& e, int64_t now, bool known, const struct tm* toT, const struct tm* fromT) {
  memset(FB, IX_T, W * H);
  int ms = (int)(((now % 1000) + 1000) % 1000);
  bool blink = !scrEffects || ms < 500;
  scrFill(0, 0, W, 12, IX_T + 12);
  const char* const* L = ETA_TXT[e.lang == 1 ? 1 : 0];
  scrText(L[0], 4, 2, 1, IX_T + 0);
  char top[48] = "", hm[8];
  if (e.to && known && toT) { hmStr(hm, toT); snprintf(top, sizeof(top), "%s%s", e.done ? L[2] : L[1], hm); scrText(top, W - 4 - scrTextW(top, 1), 2, 1, IX_T + 0); }
  uint16_t txt[64]; int tl = 0;
  for (const char* q = e.text; tl < 64;) { int g = nextChar(q); if (!g) break; txt[tl++] = g; }
  GLine lines[3];
  int k = 2, n = wrapWords(txt, tl, (W - 16) >> 4, lines, 3);           // 19 letters (or 38 small ones) on 320
  if (n > 2) { k = 1; n = wrapWords(txt, tl, (W - 16) >> 3, lines, 3); if (n > 3) n = 3; }
  int lh = k == 2 ? 18 : 11, descH = n * lh, gap = n ? 6 : 0;
  int scene = sceneOf(txt, tl);
  int barH = scene ? 28 : 12;
  int total = descH + gap + 54 + 10 + barH + 12 + 8;
  int y = 12 + max(4, rnd((H - 12 - total) / 2.0f));
  for (int i = 0; i < n; i++) {
    int x0 = (W - lines[i].n * 8 * k) / 2;
    for (int j = 0; j < lines[i].n; j++) drawGlyph(lines[i].g[j], x0 + j * 8 * k, y + i * lh, k, IX_T + 15);
  }
  y += descH + gap;
  char str[16] = "--:--", bottom[64];
  strlcpy(bottom, L[9], sizeof(bottom));
  bool colon = false, running = false;
  double p = 0;
  auto fmt = [](char* b, size_t sz, const char* pre, int64_t secs) {
    int h = secs / 3600, m = (secs % 3600) / 60, s = secs % 60;
    if (h) snprintf(b, sz, "%s%d:%02d:%02d", pre, h, m, s); else snprintf(b, sz, "%s%02d:%02d", pre, m, s);
  };
  if (e.to && !known) strlcpy(bottom, L[10], sizeof(bottom));
  else if (e.to && e.done) {
    str[0] = 0; p = 1;
    if (fromT) { hmStr(hm, fromT); snprintf(bottom, sizeof(bottom), "%s%s", L[6], hm); } else bottom[0] = 0;
  } else if (e.to) {
    int64_t span = ((int64_t)e.to - (int64_t)e.from) * 1000, left = (int64_t)e.to * 1000 - now;
    p = span > 0 ? (double)(now - (int64_t)e.from * 1000) / (double)span : 1;
    p = p < 0 ? 0 : p > 1 ? 1 : p;
    if (left > 0) {
      fmt(str, sizeof(str), "", (left + 999) / 1000); colon = true; running = true;
      if (fromT) { hmStr(hm, fromT); snprintf(bottom, sizeof(bottom), "%s%s", L[4], hm); } else strlcpy(bottom, L[5], sizeof(bottom));
    } else {
      int64_t late = (-left) / 1000;
      if (late < 60) { strcpy(str, "00:00"); strlcpy(bottom, L[7], sizeof(bottom)); } else { fmt(str, sizeof(str), "+", late); strlcpy(bottom, L[8], sizeof(bottom)); }
    }
  }
  if (str[0]) {                                  // dots of 8 (smaller on a narrow screen, in the middle of the same 54)
    int cols = -1;
    for (const char* c = str; *c; c++) cols += (*c == ':' ? 1 : 5) + 1;
    const int dp = min(8, (W - 4) / cols);
    matrix(str, rnd((W - (cols * dp - 2)) / 2.0f), y + ((54 - (7 * dp - 2)) >> 1), dp, dp - 2, IX_T + 15, IX_T + 2, colon ? blink : true);
  } else { const int ak = scrTextW(L[3], 4) <= W ? 4 : 3; scrText(L[3], (W - scrTextW(L[3], ak)) / 2, y + 11 + (4 - ak) * 4, ak, IX_T + 15); }
  y += 54 + 10;
  int phase = running && scrEffects ? (int)((ms / 250) % 2) : -1;
  if (scene == 1) trainScene(y, e.to ? p : 0, phase < 0 ? 0 : phase);
  else if (scene) carScene(y, e.to ? p : 0, phase, scene == 3);
  else {
    const int nb = min(50, (W - 20) / 6), bx = (W - nb * 6) >> 1, filled = (int)floor(p * nb);
    for (int i = 0; i < nb; i++) {
      uint8_t c = i < filled ? IX_T + 15 : (i == filled && running && scrEffects) ? (ms < 500 ? IX_T + 15 : IX_T + 6) : IX_T + 2;
      scrFill(bx + i * 6, y, 5, 12, c);
    }
  }
  y += barH + 12;
  if (bottom[0]) scrText(bottom, 10, y, 1, IX_T + 11);
  if (e.to && known) { char pc[8]; snprintf(pc, sizeof(pc), "%d%%", (int)floor(p * 100)); scrText(pc, W - 10 - scrTextW(pc, 1), y, 1, IX_T + 11); }
  setTextRamp(e.pal, 0, 1);
}

// ---------------- menu screens ----------------
#if HF_RLCD
// the battery (RLCD board): in the top bar on HOME FRONT's own screens, else in the top right corner over the picture
static uint8_t batOn = IX_WHITE, batOff = IX_BLACK;
static bool barsDrawn = false;
static void batPx(int x, int y, bool lit) { if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) FB[y * W + x] = lit ? batOn : batOff; }
static int barBattery() {                         // returns the room it takes on the right
  batOn = IX_U + 12; batOff = IX_U + 0;
  barsDrawn = true;
  return battery::width(1) + 8;
}
void scrBattery(bool show) {
  bool bars = barsDrawn;
  barsDrawn = false;
  if (bars) { batOn = IX_U + 12; batOff = IX_U + 0; battery::drawRight(W - 4, 1, batPx, false, 1); return; }
  if (!show) return;
  batOn = IX_WHITE; batOff = IX_BLACK;
  battery::drawRight(W - 11, 2, batPx, true, 1);   // left of the offline dot
}
#endif

static void bars(const char* left, const char* right) {
  scrFill(0, 0, W, 12, IX_U + 12);
  scrText(left, 4, 2, 1, IX_U + 0);
#if HF_RLCD
  const int rb = barBattery();
#else
  const int rb = 0;
#endif
  if (!right || !*right) return;
  char r[48];                                    // what fits next to it (whole letters)
  const char* q = right;
  for (int i = 0, fit = max(0, (W - 16 - rb - scrTextW(left, 1)) >> 3); i < fit && *q; i++) nextChar(q);
  const int bytes = min((int)(q - right), (int)sizeof(r) - 1);
  memcpy(r, right, bytes); r[bytes] = 0;
  scrText(r, W - 4 - rb - scrTextW(r, 1), 2, 1, IX_U + 0);
}
static const float HV[20][3] = { { -1, 0, -0.8f }, { 1, 0, -0.8f }, { 1, 1.2f, -0.8f }, { -1, 1.2f, -0.8f }, { -1, 0, 0.8f }, { 1, 0, 0.8f }, { 1, 1.2f, 0.8f }, { -1, 1.2f, 0.8f },
  { -1, 2.05f, 0 }, { 1, 2.05f, 0 }, { -0.25f, 0, -0.8f }, { -0.25f, 0.7f, -0.8f }, { 0.25f, 0.7f, -0.8f }, { 0.25f, 0, -0.8f },
  { 0.42f, 0.5f, -0.8f }, { 0.8f, 0.5f, -0.8f }, { 0.8f, 0.88f, -0.8f }, { 0.42f, 0.88f, -0.8f }, { 0.55f, 1.62f, -0.25f }, { 0.55f, 2.35f, -0.25f } };
static const uint8_t HE[25][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 },
  { 3, 8 }, { 7, 8 }, { 2, 9 }, { 6, 9 }, { 8, 9 }, { 10, 11 }, { 11, 12 }, { 12, 13 }, { 14, 15 }, { 15, 16 }, { 16, 17 }, { 17, 14 }, { 18, 19 } };
static void drawHouse(float t, float cx, float cy, float f, uint8_t c) {
  float yaw = t * 0.7f, pitch = 0.12f, cy0 = cosf(yaw), sy0 = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch);
  float P[20][2];
  for (int i = 0; i < 20; i++) {
    float x = HV[i][0], y = HV[i][1] - 1.0f, z = HV[i][2];
    float x1 = x * cy0 + z * sy0, z1 = -x * sy0 + z * cy0;
    float y2 = y * cp - z1 * sp, z2 = y * sp + z1 * cp + 5.5f;
    P[i][0] = cx + (x1 * f) / z2; P[i][1] = cy - (y2 * f) / z2;
  }
  for (auto& e : HE) scrLine((int)P[e[0]][0], (int)P[e[0]][1], (int)P[e[1]][0], (int)P[e[1]][1], c);
  float ph = fmodf(t * 1.2f, 1);
  for (int k = 0; k < 2; k++) {
    float r = 3 + fmodf(ph + k * 0.5f, 1) * 12, ax = P[19][0], ay = P[19][1];
    for (float a = -0.9f; a < 0.9f; a += 0.15f) {
      int x = (int)(ax + cosf(a - (float)M_PI / 2) * r), y = (int)(ay + sinf(a - (float)M_PI / 2) * r);
      if (x >= 0 && y >= 0 && x < W && y < H) FB[y * W + x] = IX_U + 9;
    }
  }
}
// 320 wide: the house on the left, the words next to it; narrower: the house above the words, all in the middle
void scrIdle(float t, const ScreenInfo& in) {
  memset(FB, IX_U, W * H);
  bars("HOME FRONT", in.name[0] ? in.name : in.id);
  static const char* WAIT = "WAITING FOR A WEB APP";
  if (W >= 320) {                                // (taller than 172: in the middle, wider: x0 moves it in)
    const int y0 = (H - 172) >> 1, x0 = (W - 320) >> 1;
    drawHouse(t, x0 + 66, y0 + 92, 150, IX_U + 12);
    scrText("HOME FRONT", x0 + 128, y0 + 40, 2, IX_U + 15);
    scrText(WAIT, x0 + 128, y0 + 66, 1, IX_U + 12);
    if (((int)floorf(t * 1.9f)) % 2 == 0) scrFill(x0 + 128 + scrTextW(WAIT, 1) + 2, y0 + 66, 7, 8, IX_U + 12);
    scrText("CONTROL IT FROM", x0 + 128, y0 + 92, 1, IX_U + 6);
    scrText("error.blue/thuisfront", x0 + 128, y0 + 104, 1, IX_U + 13);
  } else {
    const int y0 = (H - 172) >> 1, wx = (W - scrTextW(WAIT, 1)) >> 1;
    drawHouse(t, W >> 1, y0 + 62, 110, IX_U + 12);
    scrCenter("HOME FRONT", y0 + 92, 2, IX_U + 15);
    scrText(WAIT, wx, y0 + 114, 1, IX_U + 12);
    if (((int)floorf(t * 1.9f)) % 2 == 0) scrFill(wx + scrTextW(WAIT, 1) + 2, y0 + 114, 7, 8, IX_U + 12);
    scrCenter("CONTROL IT FROM", y0 + 130, 1, IX_U + 6);
    scrCenter("error.blue/thuisfront", y0 + 142, 1, IX_U + 13);
  }
  scrFill(0, H - 14, W, 1, IX_U + 4);
  const char* st = in.online ? "ONLINE" : "OFFLINE";
  char left[64];
  const int fit = min(26, (W - 16 - scrTextW(st, 1)) >> 3);   // the WiFi and the IP, or only the IP if both don't fit
  if (in.wifi[0]) snprintf(left, sizeof(left), "%s %s", in.wifi, in.ip); else snprintf(left, sizeof(left), "%s", in.ip);
  if ((int)strlen(left) > fit && in.wifi[0]) snprintf(left, sizeof(left), "%s", in.ip);
  left[fit] = 0;
  scrText(left, 4, H - 10, 1, IX_U + 7);
  scrText(st, W - 4 - scrTextW(st, 1), H - 10, 1, in.online ? IX_U + 11 : IX_RED);
  if (((int)floorf(t / 4)) % 3 == 0 && fmodf(t, 4) < 0.12f) glitchRows((uint32_t)floorf(t * 30), 1, 14);
}
void scrUpdate(float t, int pct, const char* msg) {   // 320 wide: the house on the right; narrower: below
  memset(FB, IX_U, W * H);
  bars("HOME FRONT", "UPDATE");
  const bool wide = W >= 320;
  const int x = wide ? 14 : 8, bw = wide ? 200 : W - 56;
  if (wide) drawHouse(t, 268, 100, 90, IX_U + 9); else drawHouse(t, W - 34, H - 34, 60, IX_U + 9);
  scrText("NEW FIRMWARE", x, 34, 2, IX_U + 15);
  scrText(msg, x, 60, 1, pct == -2 ? IX_RED : IX_U + 12);
  if (pct >= 0) {
    scrFill(x, 82, bw, 14, IX_U + 6); scrFill(x + 2, 84, bw - 4, 10, IX_U + 0);
    scrFill(x + 2, 84, (bw - 4) * pct / 100, 10, IX_U + 13);
    char b[8]; snprintf(b, sizeof(b), "%d%%", pct); scrText(b, x + bw + 6, 85, 1, IX_U + 13);
    scrText(wide ? "OVER WIFI, NO CABLE NEEDED" : "OVER WIFI, NO CABLE", x, 112, 1, IX_U + 7);
    scrText("DON'T TURN IT OFF", x, 126, 1, IX_U + 10);
  } else scrText(wide ? "IT GOES ON WITH THE OLD ONE" : "IT GOES ON WITH THE OLD", x, 112, 1, IX_U + 7);
}
void scrConnected(float t, const ScreenInfo& in) {
  memset(FB, IX_U, W * H);
  bars("HOME FRONT", in.name);
  const int k = scrTextW("CONNECTED", 3) + 34 <= W - 8 ? 3 : 2, y0 = (H - 172) >> 1;
  int w = scrTextW("CONNECTED", k) + 34, x = (W - w) / 2;
  scrFill(x, y0 + 44, 26, 26, IX_U + 12); scrFill(x + 3, y0 + 47, 20, 20, IX_U + 0);
  scrLine(x + 7, y0 + 57, x + 11, y0 + 62, IX_U + 15); scrLine(x + 8, y0 + 57, x + 12, y0 + 62, IX_U + 15);
  scrLine(x + 11, y0 + 62, x + 19, y0 + 50, IX_U + 15); scrLine(x + 12, y0 + 62, x + 20, y0 + 50, IX_U + 15);
  scrText("CONNECTED", x + 34, y0 + 45 + (3 - k) * 4, k, IX_U + 15);
  char b[64];
  if (in.wifi[0]) { snprintf(b, sizeof(b), "WIFI %s", in.wifi); scrCenter(b, y0 + 90, 1, IX_U + 12); }
  if (in.ip[0]) { snprintf(b, sizeof(b), "IP %s", in.ip); scrCenter(b, y0 + 104, 1, IX_U + 8); }
  static const char* LD = "LOADING error.blue/thuisfront/dev";
  if (scrTextW(LD, 1) <= W - 8) scrCenter(LD, y0 + 124, 1, IX_U + 7);
  else { scrCenter("LOADING", y0 + 118, 1, IX_U + 7); scrCenter("error.blue/thuisfront/dev", y0 + 129, 1, IX_U + 7); }
  float left = max(0.0f, 1 - t / 3);
  const int bw = W - 80;
  scrFill(40, y0 + 142, bw, 6, IX_U + 3); scrFill(40, y0 + 142, rnd(bw * left), 6, IX_U + 12);
}
void scrConnecting(float t, const ScreenInfo& in) {
  memset(FB, IX_U, W * H);
  bars("HOME FRONT", in.name);
  const int y0 = (H - 172) >> 1;
  drawHouse(t, W >> 1, y0 + 70, 120, IX_U + 10);
  char b[24];
  snprintf(b, sizeof(b), "CONNECTING%.*s", ((int)floorf(t * 3)) % 4, "...");
  scrCenter(b, y0 + 120, 2, IX_U + 14);
  scrCenter("error.blue", y0 + 146, 1, IX_U + 7);
}
void scrBoot(float t, const char* const* lines, int n) {
  memset(FB, IX_U, W * H);
  bars("HOME FRONT BIOS", "v" HF_VERSION);
  int shown = min(n, (int)(t / 0.09f) + 1);
  for (int i = 0; i < shown; i++) scrText(lines[i], 6, 20 + i * 12, 1, i == shown - 1 ? IX_U + 14 : IX_U + 9);
  if (((int)floorf(t * 3)) % 2 == 0) scrFill(6 + scrTextW(lines[shown - 1], 1) + 2, 20 + (shown - 1) * 12, 7, 8, IX_U + 12);
  if (W >= 320) drawHouse(t, W - 52, H - 42, 90, IX_U + 8); else drawHouse(t, W - 22, H - 22, 44, IX_U + 8);   // (below the lines)
}
void scrJoining(float t, const ScreenInfo& in, const char* ssid, bool lowPower) {
  memset(FB, IX_U, W * H);
  bars("HOME FRONT", in.name);
  const int y0 = (H - 172) >> 1;
  drawHouse(t, W >> 1, y0 + 66, 110, IX_U + 10);
  char b[24];
  snprintf(b, sizeof(b), "JOINING%.*s", ((int)floorf(t * 3)) % 4, "...");
  scrCenter(b, y0 + 112, 2, IX_U + 14);
  scrCenter(ssid, y0 + 134, 1, IX_U + 12);
  if (lowPower) scrCenter("(LOW POWER)", y0 + 148, 1, IX_U + 6);
}
void scrSetup(float t, const ScreenInfo& in, const char* status) {
  memset(FB, IX_U, W * H);
  bars("HOME FRONT", "WIFI SETUP");
  scrText(W >= 320 ? "1. ON YOUR PHONE, JOIN WIFI" : "1. ON A PHONE, JOIN WIFI", 8, 22, 1, IX_U + 7);
  scrText(in.ap, scrTextW(in.ap, 2) <= W - 16 ? 8 : max(0, (W - scrTextW(in.ap, 2)) / 2), 34, 2, IX_U + 15);
  scrText("2. OPEN THIS PAGE", 8, 60, 1, IX_U + 7);
  scrText("192.168.4.1", 8, 72, 2, IX_U + 15);
  scrText("3. PICK YOUR WIFI", 8, 98, 1, IX_U + 7);
  scrText("   AND TYPE ITS PASSWORD", 8, 110, 1, IX_U + 7);
  if (W >= 320) drawHouse(t, 272, 96, 80, IX_U + 9); else drawHouse(t, W - 30, H - 34, 48, IX_U + 9);
  scrFill(0, H - 14, W, 1, IX_U + 4);
  scrText(status, 4, H - 10, 1, IX_U + 10);
}
void scrInfoBox(const ScreenInfo& in, const char* extra) {   // 268x128 in the middle (on 320x172: at 26, 22)
  int w = min(268, W - 8), h = 128, x = (W - w) / 2, y = (H - h) / 2;
  scrFill(x, y, w, h, IX_U + 12); scrFill(x + 2, y + 2, w - 4, h - 4, IX_U + 0);
  scrFill(x + 2, y + 2, w - 4, 12, IX_U + 12);
  scrText("HOME FRONT", x + 6, y + 4, 1, IX_U + 0);
  char b[64];
  int yy = y + 22;
  const int cut = min(32, (w - 12) >> 3);
  auto ln = [&](const char* k, const char* v) { snprintf(b, sizeof(b), "%-6s%s", k, v); b[cut] = 0; scrText(b, x + 8, yy, 1, IX_U + 13); yy += 12; };
  ln("NAME", in.name); ln("ID", in.id); ln("WIFI", in.wifi[0] ? in.wifi : "-"); ln("IP", in.ip[0] ? in.ip : "-");
  ln("VER", HF_VERSION); ln("NET", in.online ? "ONLINE" : "OFFLINE");
#if HF_RLCD
  { char bv[40]; battery::describe(bv, sizeof bv); ln("BAT", bv); }
#endif
  scrText(extra, x + 8, yy + 4, 1, IX_U + 7);
}
void scrNoMp3() {
  memset(FB, IX_U, W * H);
  bars("HOME FRONT", "MP3");
  scrCenter("MP3", H / 2 - 30, 3, IX_U + 15);
  scrCenter("ONLY ON THE 4.2\" RLCD BOARD", H / 2 + 6, 1, IX_U + 11);
  scrCenter("(SD CARD + SPEAKER)", H / 2 + 20, 1, IX_U + 8);
}
void scrBanner(const char* s) {
  scrFill(0, H - 12, W, 12, IX_U + 12);
  scrText(s, 4, H - 10, 1, IX_U + 0);
}
void scrOfflineDot(uint32_t nowMs) { if (!scrEffects || (nowMs / 600) % 2 == 0) scrFill(W - 7, 2, 5, 5, IX_RED); }

// ---------------- CHAT (the same as drawChat in render.js) ----------------
// skins: 0 DOS, 1 PAPER (a notebook page written with a pen; its colours in the video entries, see PAPER in render.js)
static const float PAPER[11][3] = { { 248, 242, 226 }, { 178, 200, 232 }, { 226, 120, 120 }, { 28, 52, 140 }, { 176, 40, 40 }, { 32, 32, 40 },
  { 150, 140, 120 }, { 255, 252, 240 }, { 200, 186, 150 }, { 236, 228, 206 }, { 120, 120, 130 } };
enum { P_PAPER = IX_V, P_RULE, P_MARGIN, P_BLUE, P_RED, P_BLACK, P_SHADOW, P_CARD, P_EDGE, P_SPECK, P_PENCIL };
static void glyphPen(int g, int x, int y, int k, uint8_t c) {   // a letter written with a pen: its top rows pushed right
  const uint8_t* bits = glyphBits(g);
  for (int r = 0; r < 8; r++) {
    if (!bits[r]) continue;
    const int sh = ((7 - r) * k) >> 2;
    for (int b = 0; b < 8; b++) if (bits[r] & (1 << b)) scrFill(x + sh + b * k, y + r * k, k, k, c);
  }
}
static int toGlyphs(const char* s, uint16_t* g, int max) { int n = 0; while (n < max) { int c = nextChar(s); if (!c) break; g[n++] = c; } return n; }
static int utf8Len(const char* s) { int n = 0; while (nextChar(s)) n++; return n; }
uint32_t chatCardMs(const ChatMsg& m) { return 250 + utf8Len(m.x) * 25 + 1500 + 300; }
static inline int lerpI(int a, int b, int f) { return a + (b - a) * f / 1000; }
static void chatCard(const ChatMsg& m, uint32_t age, int skin, int bottom) {
  const int L = utf8Len(m.x), T1 = 250 + L * 25 + 1500, CX = 16, CY = 14, CW = W - 32, CH = H - 28;   // 288x144 on 320x172
  int x = CX, y = CY, w = CW, h = CH;
  bool full = true;
  if (age < 250) { int f = age * 1000 / 250; x = lerpI(3, CX, f); y = lerpI(3, CY, f); w = lerpI(19, CW, f); h = lerpI(13, CH, f); full = false; }
  else if ((int)age >= T1) { int f = min(1000, (int)((age - T1) * 1000 / 300)); x = lerpI(CX, 8, f); y = lerpI(CY, bottom - 24, f); w = lerpI(CW, W - 16, f); h = lerpI(CH, 24, f); full = false; }
  if (skin) { scrFill(x + 3, y + 3, w, h, P_SHADOW); scrFill(x, y, w, h, P_EDGE); scrFill(x + 1, y + 1, w - 2, h - 2, P_CARD); }
  else { scrFill(x, y, w, h, IX_T + 12); scrFill(x + 1, y + 1, w - 2, h - 2, IX_T + 1); scrFill(x + 3, y + 3, w - 6, h - 6, IX_T + 12); scrFill(x + 4, y + 4, w - 8, h - 8, IX_T + 1); }
  if (!full) return;
  static uint16_t g[CHAT_LEN + 8];
  int n = toGlyphs(m.f, g, min(24, (CW - 20) >> 3));
  for (int i = 0; i < n; i++) (skin ? glyphPen : drawGlyph)(g[i], x + 10 + i * 8, y + 8, 1, skin ? P_RED : IX_T + 15);
  n = toGlyphs(m.x, g, CHAT_LEN + 8);
  static GLine lines[10];
  const int c2 = (CW - 12) >> 4, c1 = (CW - 12) >> 3, n2 = (CH - 30) / 22, n1 = min(10, (CH - 30) / 11);   // 17 / 34 letters, 5 / 10 lines
  int k = 2, nl = wrapWords(g, n, c2, lines, 10);
  if (nl > n2) { k = 1; nl = wrapWords(g, n, c1, lines, 10); }
  nl = min(nl, k == 2 ? n2 : n1);
  const int lh = k == 2 ? 22 : 11, shown = (int)(age > 250 ? (age - 250) / 25 : 0);
  int cnt = 0;
  for (int li = 0; li < nl; li++) {
    const int ly = y + 26 + li * lh;
    if (skin) scrFill(x + 8, ly + 8 * k + 2, w - 16, 1, P_RULE);
    for (int i = 0; i < lines[li].n; i++, cnt++) {
      if (cnt >= shown) break;
      (skin ? glyphPen : drawGlyph)(lines[li].g[i], x + 10 + i * 8 * k, ly, k, skin ? P_BLUE : IX_T + 14);
    }
  }
}
void scrChat(const ChatMsg* list, int n, int k, uint32_t now, bool fx, bool keys, int scroll, int skin) {
  k = k == 2 ? 2 : 1;
  skin = skin ? 1 : 0;
  const int cw = 8 * k, bottom = keys ? H - 12 : H - 1;
  const int lh = skin ? 8 * k + 4 : 8 * k + 2, left = skin ? 26 : 3, cols = (W - left - (skin ? 6 : 3)) / cw;
  if (skin) {
    memset(FB, P_PAPER, W * H);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if ((x * 37 + y * 91) % 97 == 0) FB[y * W + x] = P_SPECK;
    for (int y = bottom; y > 0; y -= lh) scrFill(0, y, W, 1, P_RULE);
    scrFill(22, 0, 1, H, P_MARGIN);
  } else memset(FB, IX_T, W * H);
  void (*draw)(int, int, int, int, uint8_t) = skin ? glyphPen : drawGlyph;
  const ChatMsg* card = nullptr;
  if (n <= 0) scrCenter("NO MESSAGES YET", (bottom - 8) / 2, 1, skin ? P_PENCIL : IX_T + 6);
  else {
    const ChatMsg& last = list[n - 1];
    if (fx && last.at && !last.s && (uint32_t)(now - last.at) < chatCardMs(last)) card = &last;
    int y = bottom + max(0, scroll) * lh;
    static uint16_t g[CHAT_LEN + 32];
    static GLine lines[16];
    for (int mi = n - 1; mi >= 0 && y > 0; mi--) {
      const ChatMsg& m = list[mi];
      const bool mine = m.s;
      int gl = 0, nameN = 0;
      if (!mine) {
        for (const char* q = m.f; gl < 24;) { int c = nextChar(q); if (!c) break; g[gl++] = c; }
        nameN = gl + 1;
        g[gl++] = ':'; g[gl++] = ' ';
      }
      for (const char* q = m.x; gl < (int)(sizeof(g) / 2);) { int c = nextChar(q); if (!c) break; g[gl++] = c; }
      const int nl = min(wrapWords(g, gl, mine ? cols - 1 : cols, lines, 16), 16);
      int shown = 1000000;
      if (fx && mi == n - 1 && m.at && mine) shown = (int)((uint32_t)(now - m.at) * 6 / 100);
      const int top = y - nl * lh;
      int cnt = 0;
      for (int li = 0; li < nl; li++) {
        const GLine& Ln = lines[li];
        const int ly = top + li * lh + (skin ? lh - 8 * k - 2 : 1), x0 = mine ? W - (skin ? 6 : 5) - Ln.n * cw : left;
        for (int i = 0; i < Ln.n; i++, cnt++) {
          if (cnt >= shown) break;
          draw(Ln.g[i], x0 + i * cw, ly, k, skin ? (mine ? P_BLACK : cnt < nameN ? P_RED : P_BLUE) : IX_T + (mine || cnt < nameN ? 15 : 11));
        }
      }
      if (mine && !skin) scrFill(W - 3, top + 1, 2, nl * lh - 2, IX_T + 7);
      y = top - (skin ? (mi > 0 && (bool)list[mi - 1].s != mine ? lh : 0) : 3);
    }
  }
  if (keys) {
    if (skin) { scrFill(0, H - 11, W, 11, P_PAPER); scrFill(22, H - 11, 1, 11, P_MARGIN); scrCenter("TAP TO WRITE", H - 9, 1, P_PENCIL); }
    else { scrFill(0, H - 11, W, 11, IX_T); scrCenter("TAP TO WRITE", H - 9, 1, IX_T + 6); }
  }
  if (card) chatCard(*card, now - card->at, skin, bottom);
}
// a new message waits (not on the screen yet): a small envelope in the top left corner, the count next to it
void scrChatIcon(int n, uint32_t now, bool fx) {
  char ns[4]; snprintf(ns, sizeof(ns), "%d", min(n, 99));
  const int wide = n > 1 ? scrTextW(ns, 1) + 6 : 0;
  scrFill(1, 1, 22 + wide, 16, IX_BLACK);
  const int x = 4, y = 4;
  const bool on = !fx || (now / 700) % 2 == 0;
  scrFill(x, y, 15, 1, IX_WHITE); scrFill(x, y + 9, 15, 1, IX_WHITE); scrFill(x, y, 1, 10, IX_WHITE); scrFill(x + 14, y, 1, 10, IX_WHITE);
  scrLine(x, y, x + 7, y + 5, IX_WHITE); scrLine(x + 14, y, x + 7, y + 5, IX_WHITE);
  if (on) scrFill(x + 16, y - 2, 3, 3, IX_RED);
  if (n > 1) { scrFill(22, 3, wide, 12, IX_RED); scrText(ns, 25, 5, 1, IX_WHITE); }
}

// ---------------- the keyboard (the same as kbKeys / kbAct / drawKeys in render.js) ----------------
// a key: a letter (code point, lower case) or KB_*, and its width in half keys
struct KbDef { uint16_t c; uint8_t w; };
#define L2(c) { c, 2 }
static const KbDef KB_ROW3[] = { { KB_NUM, 3 }, { KB_LANG, 3 }, L2(','), { KB_SPACE, 6 }, L2('.'), { KB_SEND, 4 } };
static const KbDef EN0[] = { L2('q'), L2('w'), L2('e'), L2('r'), L2('t'), L2('y'), L2('u'), L2('i'), L2('o'), L2('p') };
static const KbDef EN1[] = { { KB_PAD, 1 }, L2('a'), L2('s'), L2('d'), L2('f'), L2('g'), L2('h'), L2('j'), L2('k'), L2('l'), { KB_PAD, 1 } };
static const KbDef EN2[] = { { KB_SHIFT, 3 }, L2('z'), L2('x'), L2('c'), L2('v'), L2('b'), L2('n'), L2('m'), { KB_DEL, 3 } };
static const KbDef UA0[] = { L2(0x439), L2(0x446), L2(0x443), L2(0x43A), L2(0x435), L2(0x43D), L2(0x433), L2(0x448), L2(0x449), L2(0x437), L2(0x445), L2(0x457) };   // йцукенгшщзхї
static const KbDef UA1[] = { L2(0x444), L2(0x456), L2(0x432), L2(0x430), L2(0x43F), L2(0x440), L2(0x43E), L2(0x43B), L2(0x434), L2(0x436), L2(0x454), L2(0x491) };   // фівапролджєґ
static const KbDef UA2[] = { { KB_SHIFT, 3 }, L2(0x44F), L2(0x447), L2(0x441), L2(0x43C), L2(0x438), L2(0x442), L2(0x44C), L2(0x431), L2(0x44E), L2('\''), { KB_DEL, 3 } };   // ячсмитьбю'
static const KbDef NU0[] = { L2('1'), L2('2'), L2('3'), L2('4'), L2('5'), L2('6'), L2('7'), L2('8'), L2('9'), L2('0') };
static const KbDef NU1[] = { L2('-'), L2('/'), L2(':'), L2(';'), L2('('), L2(')'), L2('!'), L2('?'), L2('@'), L2('"') };
static const KbDef NU2[] = { { '#', 3 }, L2('\''), L2('&'), L2('%'), L2('+'), L2('='), L2('*'), L2('_'), { KB_DEL, 3 } };
struct KbRow { const KbDef* k; int n; };
#define R(a) { a, (int)(sizeof(a) / sizeof(a[0])) }
static const KbRow KB_LAYOUTS[3][4] = { { R(EN0), R(EN1), R(EN2), R(KB_ROW3) }, { R(UA0), R(UA1), R(UA2), R(KB_ROW3) }, { R(NU0), R(NU1), R(NU2), R(KB_ROW3) } };
#define KB_TOP 28
#define KB_Y0 29
#define KB_RH ((H - KB_Y0 + 1) >> 2)              // a row of keys: 36 on a 172 high screen
int kbKeys(const Kb& kb, KbKey* out) {
  int n = 0;
  out[n++] = { KB_CLOSE, W - 24, 0, 24, KB_TOP };
  const KbRow* rows = KB_LAYOUTS[kb.num ? 2 : kb.lang ? 1 : 0];
  for (int r = 0; r < 4; r++) {
    int total = 0, cum = 0;
    for (int i = 0; i < rows[r].n; i++) total += rows[r].k[i].w;
    for (int i = 0; i < rows[r].n; i++) {
      const KbDef& d = rows[r].k[i];
      int x0 = cum * W / total, x1 = (cum + d.w) * W / total;
      cum += d.w;
      if (d.c != KB_PAD) out[n++] = { d.c, (int16_t)x0, (int16_t)(KB_Y0 + r * KB_RH), (int16_t)(x1 - x0), (int16_t)(KB_RH - 1) };
    }
  }
  return n;
}
int kbKeyAt(const Kb& kb, int x, int y) {
  KbKey k[48];
  int n = kbKeys(kb, k);
  for (int i = 0; i < n; i++) if (x >= k[i].x && x < k[i].x + k[i].w && y >= k[i].y && y < k[i].y + k[i].h) return i;
  return -1;
}
static uint32_t upperCp(uint32_t c) {
  if (c >= 'a' && c <= 'z') return c - 32;
  if (c >= 0x430 && c <= 0x44F) return c - 0x20;
  if (c >= 0x450 && c <= 0x45F) return c - 0x50;
  if (c == 0x491) return 0x490;
  return c;
}
static bool kbAuto(const Kb& kb) {             // a capital next: at the start, after . ! ? and a space
  if (!kb.n) return true;
  return kb.n >= 2 && kb.d[kb.n - 1] == ' ' && (kb.d[kb.n - 2] == '.' || kb.d[kb.n - 2] == '!' || kb.d[kb.n - 2] == '?');
}
bool kbAct(Kb& kb, uint32_t c, char* out, int max) {
  if (c >= 32 && c != KB_PAD) {                  // (KB_* are all below 32)
    if (kb.n < CHAT_LEN) kb.d[kb.n++] = kb.shift ? upperCp(c) : c;
    kb.shift = kbAuto(kb);
  } else if (c == KB_SHIFT) kb.shift = !kb.shift;
  else if (c == KB_DEL) { if (kb.n) kb.n--; kb.shift = kbAuto(kb); }
  else if (c == KB_NUM) kb.num = !kb.num;
  else if (c == KB_LANG) { kb.lang = kb.lang ? 0 : 1; kb.num = false; }
  else if (c == KB_SPACE) { if (kb.n && kb.d[kb.n - 1] != ' ' && kb.n < CHAT_LEN) kb.d[kb.n++] = ' '; kb.shift = kbAuto(kb); }
  else if (c == KB_CLOSE) kb.open = false;
  else if (c == KB_SEND) {
    int a = 0, b = kb.n;
    while (a < b && kb.d[a] == ' ') a++;
    while (b > a && kb.d[b - 1] == ' ') b--;
    if (a == b) return false;
    int o = 0;
    for (int i = a; i < b; i++) {                // UTF-8
      uint32_t u = kb.d[i];
      if (u < 0x80) { if (o + 1 >= max) break; out[o++] = (char)u; }
      else { if (o + 2 >= max) break; out[o++] = (char)(0xC0 | (u >> 6)); out[o++] = (char)(0x80 | (u & 0x3F)); }
    }
    out[o] = 0;
    kb.n = 0; kb.shift = true; kb.open = false;
    return true;
  }
  return false;
}
static int kbLabel(const Kb& kb, uint32_t c, char* b) {   // -> the label as glyphs in b (UTF-8 for the specials)
  const char* s = c == KB_SHIFT ? "^" : c == KB_DEL ? "DEL" : c == KB_NUM ? (kb.num ? "ABC" : "123") : c == KB_LANG ? (kb.lang ? "EN" : "UA")
                : c == KB_SPACE ? "SPACE" : c == KB_SEND ? "SEND" : c == KB_CLOSE ? "X" : nullptr;
  if (s) { strcpy(b, s); return 0; }
  int g = glyphOf(upperCp(c));
  return g;
}
void scrKeys(const Kb& kb, uint32_t now, bool fx) {
  memset(FB, IX_T, W * H);
  scrFill(0, 0, W, KB_TOP, IX_T + 1);
  const int per = (W - 32) >> 3, nl = max(1, (kb.n + 1 + per - 1) / per), first = max(0, nl - 2) * per;
  if (!kb.n) scrText("TYPE A MESSAGE", 4, 4, 1, IX_T + 5);
  for (int i = first; i < kb.n; i++) drawGlyph(glyphOf(kb.d[i]), 4 + ((i - first) % per) * 8, 4 + ((i - first) / per) * 11, 1, IX_T + 14);
  const int ci = kb.n - first;
  if (!fx || (now / 500) % 2 == 0) scrFill(4 + (ci % per) * 8, 4 + (ci / per) * 11 + 7, 7, 2, IX_T + 15);
  KbKey keys[48];
  const int n = kbKeys(kb, keys);
  int bubble = -1;
  int minW[5] = { 999, 999, 999, 999, 999 };     // a row's letters all big (2x) or all small: its narrowest letter key
  for (int i = 0; i < n; i++) if (keys[i].c >= 32 && keys[i].y >= KB_Y0) { int r = min(4, (keys[i].y - KB_Y0) / KB_RH); minW[r] = min(minW[r], (int)keys[i].w); }
  for (int i = 0; i < n; i++) {
    const KbKey& k = keys[i];
    const bool pressed = kb.press == i, on = k.c == KB_SHIFT && kb.shift && !kb.num;
    scrFill(k.x + 1, k.y + 1, k.w - 2, k.h - 2, IX_T + (pressed ? 12 : on ? 8 : 3));
    char lb[12];
    const int g = kbLabel(kb, k.c, lb);
    const bool big = k.c >= 32 || k.c == KB_SHIFT;
    const int kk = big && k.w >= 18 && (k.y < KB_Y0 || minW[min(4, (k.y - KB_Y0) / KB_RH)] >= 18) ? 2 : 1;
    const uint8_t col = IX_T + (pressed ? 0 : 14);
    if (g) drawGlyph(g, k.x + ((k.w - 8 * kk) >> 1), k.y + ((k.h - 8 * kk) >> 1), kk, col);
    else scrText(lb, k.x + ((k.w - scrTextW(lb, kk)) >> 1), k.y + ((k.h - 8 * kk) >> 1), kk, col);
    if (pressed && k.c >= 32) bubble = i;
  }
  if (bubble >= 0) {                             // what you are on, big, above your finger
    const KbKey& k = keys[bubble];
    const int bx = max(0, min(W - 34, k.x + (k.w >> 1) - 17)), by = max(0, k.y - 36);
    scrFill(bx, by, 34, 34, IX_T + 15); scrFill(bx + 2, by + 2, 30, 30, IX_T + 1);
    drawGlyph(glyphOf(upperCp(k.c)), bx + 5, by + 5, 3, IX_T + 15);
  }
}
void scrCommChat(const CommSet& c, const ChatMsg* list, int n, const Kb* kb, uint32_t now, bool fx, bool keys, int scroll) {
  const bool paper = c.cskin != 0;
  if (kb && kb->open) scrKeys(*kb, now, fx);
  else scrChat(list, n, c.csize, now, fx, keys, scroll, paper ? 1 : 0);
  if (paper) {                                   // the paper's colours where video's are, the keyboard in ink on paper
    for (int i = 0; i < 11; i++) lutSet(IX_V + i, PAPER[i]);
    vidPal = -1;
    const float a[3] = { 248, 242, 226 }, b[3] = { 20, 35, 110 };
    float c3[3];
    for (int v = 0; v < 16; v++) { lerp3(a, b, v / 15.0f, c3); lutSet(IX_T + v, c3); }
  } else setTextRamp(c.tpal, c.bg, 1);
}
