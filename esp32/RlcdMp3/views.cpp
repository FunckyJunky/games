// MP3.EXE's five screens. See views.h.
//  DOT MATRIX  the whole screen is an 80x60 LED dot panel: the clock in Oswald figures made of dots, a seconds row,
//              a 40-bar spectrum with falling peaks, the song as a marquee, the song's progress
//  DOS         ERROR-DOS: big block clock with shadows, a 48-band spectrum window, C:\MUSIC> line, progress bar
//  CASSETTE    a C-90 drawn to scale: shell, screws, label with the title, the reels turning in the window (the tape
//              goes from one to the other with the song), the head openings with the tape behind them
//  TAPE DECK   a brushed-metal cassette deck: the cassette behind the smoked door, two VU meters, a rolling tape
//              counter, a VFD with the song, LED peak meters, piano keys (PLAY / PAUSE pressed in)
//  TURNTABLE   from above: plinth, platter with strobe dots, the record with grooves and a still shine, the label
//              turning at 33 1/3 with the title, the tone arm in the groove where the song is, pitch slider
#include "views.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "battery.h"
#include "font.h"
#include "font8x8.h"
#include "gfx.h"

using namespace gfx;

#ifdef ARDUINO
#include <esp_heap_caps.h>
static void* bigAlloc(size_t n) {
  void* p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM);
  return p ? p : malloc(n);
}
#else
static void* bigAlloc(size_t n) { return malloc(n); }
#endif

static const char* const NAMES[V_COUNT] = {"DOT MATRIX", "DOS", "CASSETTE", "TAPE DECK", "TURNTABLE", "VU METERS",
                                          "SPECTRUM", "OSCILLOSCOPE", "REEL TO REEL", "SPEAKER", "SPECTROGRAM", "SKYLINE",
                                          "SCULPTURE", "PLANET", "CRYSTAL", "NOTES", "COMETS"};
const char* viewName(int v) { return v >= 0 && v < V_COUNT ? NAMES[v] : "?"; }

static inline float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static inline uint32_t hash2(int x, int y) {
  uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}
static inline float rnd01(int x, int y) { return (hash2(x, y) & 0xFFFF) / 65535.0f; }
static float prog(const Song& s) { return s.duration > 0 ? clamp01(s.elapsed / s.duration) : 0; }

// UTF-8 -> plain ASCII for the 8x8 / 3x5 fonts (accents dropped, the rest '?')
static void ascii(const char* in, char* out, int cap, bool upper) {
  int o = 0;
  const char* p = in;
  while (o < cap - 1) {
    uint32_t c = utf8Next(p);
    if (!c) break;
    char ch = '?';
    if (c < 0x80) ch = (char)c;
    else if (c >= 0xC0 && c <= 0x17F) {
      static const char* LAT = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
      if (c < 0x100) ch = LAT[c - 0xC0];
      else ch = "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiJjJjKkkLlLlLlLlLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs"[c - 0x100];
    } else if (c == 0x2018 || c == 0x2019) ch = '\'';
    else if (c == 0x201C || c == 0x201D) ch = '"';
    else if (c == 0x2013 || c == 0x2014) ch = '-';
    else if (c >= 0x410 && c <= 0x44F) {  // Cyrillic, roughly
      static const char* CY = "ABVGDEZZIJKLMNOPRSTUFHCCSS'Y'EUA";
      ch = CY[(c - 0x410) % 32];
    }
    if (upper && ch >= 'a' && ch <= 'z') ch -= 32;
    out[o++] = ch;
  }
  out[o] = 0;
}

static void timeStr(char* o, int n, float s) {
  if (s < 0) s = 0;
  int t = (int)s;
  if (t >= 3600) snprintf(o, n, "%d:%02d:%02d", t / 3600, t / 60 % 60, t % 60);
  else snprintf(o, n, "%d:%02d", t / 60, t % 60);
}
static const char* const DAYS[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
static const char* const MONS[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};

// ---------------------------------------------------------------- drawing helpers
static void dpx(int x, int y, float v) { px(x, y, dith(x, y, v)); }  // a pixel of grey v (0 dark .. 1 light)
static void dfill(int x0, int y0, int w, int h, float v) {
  for (int y = y0; y < y0 + h; y++)
    for (int x = x0; x < x0 + w; x++) dpx(x, y, v);
}
static bool inRound(int x, int y, int x0, int y0, int w, int h, int r) {
  if (x < x0 || y < y0 || x >= x0 + w || y >= y0 + h) return false;
  int cx = x < x0 + r ? x0 + r : x >= x0 + w - r ? x0 + w - r - 1 : x;
  int cy = y < y0 + r ? y0 + r : y >= y0 + h - r ? y0 + h - r - 1 : y;
  int dx = x - cx, dy = y - cy;
  return dx * dx + dy * dy <= r * r;
}
static void roundFill(int x0, int y0, int w, int h, int r, float v) {
  for (int y = y0; y < y0 + h; y++)
    for (int x = x0; x < x0 + w; x++)
      if (inRound(x, y, x0, y0, w, h, r)) dpx(x, y, v);
}
static void roundEdge(int x0, int y0, int w, int h, int r, bool lit) {
  for (int y = y0; y < y0 + h; y++)
    for (int x = x0; x < x0 + w; x++)
      if (inRound(x, y, x0, y0, w, h, r) && !inRound(x, y, x0 + 1, y0 + 1, w - 2, h - 2, r > 0 ? r - 1 : 0)) px(x, y, lit);
}
static void disc(float cx, float cy, float r, float v) {
  for (int y = (int)(cy - r - 1); y <= (int)(cy + r + 1); y++)
    for (int x = (int)(cx - r - 1); x <= (int)(cx + r + 1); x++) {
      float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
      if (dx * dx + dy * dy <= r * r) dpx(x, y, v);
    }
}
static void ringLine(float cx, float cy, float r, bool lit) {
  int n = (int)(r * 6.3f) + 8;
  for (int i = 0; i < n; i++) {
    float a = i * 6.2832f / n;
    px((int)lroundf(cx + cosf(a) * r), (int)lroundf(cy + sinf(a) * r), lit);
  }
}
static void screw(int cx, int cy, int r, float ang) {
  disc(cx + 0.5f, cy + 0.5f, r + 1.0f, 0.08f);
  disc(cx + 0.5f, cy + 0.5f, (float)r, 0.62f);
  // light from the top left
  for (int y = cy - r; y <= cy + r; y++)
    for (int x = cx - r; x <= cx + r; x++) {
      int dx = x - cx, dy = y - cy;
      if (dx * dx + dy * dy <= r * r && dx + dy < -r / 2) px(x, y, true);
    }
  float c = cosf(ang), s = sinf(ang);
  for (int k = -r + 1; k <= r - 1; k++) {
    px(cx + (int)lroundf(c * k), cy + (int)lroundf(s * k), false);
    px(cx + (int)lroundf(-s * k), cy + (int)lroundf(c * k), false);
  }
}
static void textC(int cx, int y, const char* s, bool lit) { textSmall(cx - (int)strlen(s) * 4, y, s, lit); }
// 8x8 text with a 1 px outline of the other colour (readable on anything)
static void textOut(int x, int y, const char* s, bool lit) {
  for (int dy = -1; dy <= 1; dy++)
    for (int dx = -1; dx <= 1; dx++)
      if (dx || dy) textSmall(x + dx, y + dy, s, !lit);
  textSmall(x, y, s, lit);
}

// a small 3x5 font (rows of 3 bits, left bit first), ' ' .. 'Z' and a bolt at '^'
static const char* const F35[59] = {
    "000000000000000", "010010010000010", "101101000000000", "101111101111101", "011110010011110", "101001010100101",
    "010101010101011", "010010000000000", "001010010010001", "100010010010100", "000101010101000", "000010111010000",
    "000000000010100", "000000111000000", "000000000000010", "001001010100100", "111101101101111", "010110010010111",
    "111001111100111", "111001111001111", "101101111001001", "111100111001111", "111100111101111", "111001001010010",
    "111101111101111", "111101111001111", "000010000010000", "000010000010100", "001010100010001", "000111000111000",
    "100010001010100", "111001010000010", "010101111100011", "010101111101101", "110101110101110", "011100100100011",
    "110101101101110", "111100110100111", "111100110100100", "011100101101011", "101101111101101", "111010010010111",
    "001001001101010", "101101110101101", "100100100100111", "101111111101101", "110101101101101", "010101101101010",
    "110101110100100", "010101101110011", "110101110101101", "011100010001110", "111010010010010", "101101101101111",
    "101101101101010", "101101111111101", "101101010101101", "101101010010010", "111001010100111"};
static const char* g35(char c) {
  if (c >= 'a' && c <= 'z') c -= 32;
  if (c == '^') return "001010111010100";
  if (c < ' ' || c > 'Z') return F35[31];
  return F35[c - ' '];
}

// ================================================================ 1 DOT MATRIX: an 80x60 LED panel
static const int DW = 80, DH = 60;
static uint8_t dots[DH][DW];
static uint8_t glow[DH][DW];  // afterglow 0..255
static inline void dset(int x, int y, bool on = true) {
  if ((unsigned)x < (unsigned)DW && (unsigned)y < (unsigned)DH && on) dots[y][x] = 1;
}
static int dText35(int x, int y, const char* s) {
  for (; *s; s++, x += 4) {
    const char* g = g35(*s);
    for (int r = 0; r < 5; r++)
      for (int c = 0; c < 3; c++)
        if (g[r * 3 + c] == '1') dset(x + c, y + r);
  }
  return x;
}
static int dWidth35(const char* s) { return (int)strlen(s) * 4 - 1; }
static void dGlyph8(int x, int y, char ch) {
  if (ch < 32 || ch > 126) ch = '?';
  const uint8_t* g = &FONT8[(ch - 32) * 8];
  for (int r = 0; r < 8; r++)
    for (int b = 0; b < 8; b++)
      if (g[r] & (1 << b)) dset(x + b, y + r);
}

static TextBitmap tbClock[2];
static char clockStr[2][8] = {"", ""};
static int clockCur = 0;
static float clockChangedAt = -10;
struct Fit { int bx0, by0, bw, bh, dx0, dy0, dw, dhh; float s; };
static Fit clockFit[2];

static Fit fitText(const TextBitmap& tb, int dx0, int dy0, int maxW, int maxH) {
  Fit f = {};
  int x0 = tb.w, x1 = -1, y0 = tb.h, y1 = -1;
  for (int y = 0; y < tb.h; y++)
    for (int x = 0; x < tb.w; x++)
      if (tb.get(x, y)) {
        if (x < x0) x0 = x;
        if (x > x1) x1 = x;
        if (y < y0) y0 = y;
        if (y > y1) y1 = y;
      }
  if (x1 < 0) return f;
  f.bx0 = x0; f.by0 = y0; f.bw = x1 - x0 + 1; f.bh = y1 - y0 + 1;
  f.s = (float)f.bh / maxH;
  if (f.bw / f.s > maxW) f.s = (float)f.bw / maxW;
  f.dw = (int)(f.bw / f.s + 0.5f);
  f.dhh = (int)(f.bh / f.s + 0.5f);
  f.dx0 = dx0 + (maxW - f.dw) / 2;
  f.dy0 = dy0 + (maxH - f.dhh) / 2;
  return f;
}
static bool fitOn(const TextBitmap& tb, const Fit& f, int x, int y, int skipLetter) {
  if (f.s <= 0) return false;
  float u = f.bx0 + (x - f.dx0 + 0.5f) * f.s, v = f.by0 + (y - f.dy0 + 0.5f) * f.s;
  if (u < f.bx0 - 1 || u > f.bx0 + f.bw + 1 || v < f.by0 - 1 || v > f.by0 + f.bh + 1) return false;
  if (skipLetter >= 0 && skipLetter < tb.n && u >= tb.lx[skipLetter] && u < tb.lx[skipLetter] + tb.lw[skipLetter]) return false;
  return tbCover(tb, u, v, f.s) >= 0.5f;
}

static float barH[40], peakH[40], peakHold[40];
static char marquee[256];
static int marqueeW = 0;
static uint32_t marqueeKey = 0xFFFFFFFF;

static void viewDots(const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  memset(dots, 0, sizeof dots);
  char b[64];
  // the status line: play state and the song number, the battery
  const char* st = s.playing ? ">" : s.paused ? "II" : "[]";
  int x = dText35(0, 1, st);
  if (s.total > 0) {
    snprintf(b, sizeof b, " %02d/%02d", s.index + 1, s.total);
    x = dText35(x, 1, b);
  }
  if (battery::present()) snprintf(b, sizeof b, "%s%d%%", battery::power() ? "^" : "", battery::percent());
  else snprintf(b, sizeof b, "USB");
  int bx = DW - 8 - dWidth35(b) - 2;
  dText35(bx, 1, b);
  {  // a battery of dots: 6x5 and a nub
    int x0 = DW - 7;
    for (int i = 0; i < 6; i++) dset(x0 + i, 1), dset(x0 + i, 5);
    for (int j = 1; j < 6; j++) dset(x0, j), dset(x0 + 5, j);
    dset(x0 + 6, 3);
    int f = (battery::percent() * 4 + 50) / 100;
    for (int i = 0; i < f; i++) for (int j = 2; j < 5; j++) dset(x0 + 1 + i, j);
  }
  {  // the volume in the middle
    snprintf(b, sizeof b, "VOL%d", s.vol);
    int w = dWidth35(b);
    if (x + 3 < (DW - w) / 2 && (DW + w) / 2 + 3 < bx) dText35((DW - w) / 2, 1, b);
  }

  // the clock: Oswald figures made of dots, the new minute dissolving in
  char hm[8];
  if (c.valid) {
    int h = c.hour;
    if (c.h12) { h %= 12; if (!h) h = 12; }
    snprintf(hm, sizeof hm, c.h12 ? "%d:%02d" : "%02d:%02d", h, c.min);
  } else {
    snprintf(hm, sizeof hm, "--:--");
  }
  if (strcmp(hm, clockStr[clockCur])) {
    int nx = clockCur ^ 1;
    snprintf(clockStr[nx], sizeof clockStr[nx], "%s", hm);
    tbBuild(tbClock[nx], FONT_BIG, hm);
    clockFit[nx] = fitText(tbClock[nx], 0, 7, 80, 24);
    clockChangedAt = clockStr[clockCur][0] ? t : -10;
    clockCur = nx;
  }
  const TextBitmap& tn = tbClock[clockCur];
  const TextBitmap& to = tbClock[clockCur ^ 1];
  float p = clamp01((t - clockChangedAt) / 0.7f);
  bool colonOff = c.valid && c.ms >= 500;
  int colonN = -1, colonO = -1;
  for (int i = 0; i < tn.n; i++) if (tn.lcp[i] == ':') colonN = i;
  for (int i = 0; i < to.n; i++) if (to.lcp[i] == ':') colonO = i;
  for (int y = 7; y < 31; y++)
    for (int xx = 0; xx < DW; xx++) {
      bool on;
      if (p < 1 && rnd01(xx, y) > p) on = fitOn(to, clockFit[clockCur ^ 1], xx, y, colonOff ? colonO : -1);
      else on = fitOn(tn, clockFit[clockCur], xx, y, colonOff ? colonN : -1);
      if (on) dset(xx, y);
    }
  // the seconds: 60 dots, the one now blinks
  for (int i = 0; i < 60; i++) {
    bool on = c.valid && (i < c.sec || (i == c.sec && c.ms < 500));
    if (on) dset(10 + i, 32);
  }
  dset(8, 32); dset(71, 32);

  // the spectrum: 40 bars, falling peaks
  for (int i = 0; i < 40; i++) {
    float f = i * (AudioFrame::BANDS - 1) / 39.0f;
    int k = (int)f;
    float fr = f - k, v = a.band[k] * (1 - fr) + a.band[k < AudioFrame::BANDS - 1 ? k + 1 : k] * fr;
    if (!a.live) v = 0;
    float target = powf(clamp01((v - 0.12f) / 0.88f), 1.3f) * 15;
    if (target > barH[i]) barH[i] = target;
    else barH[i] = fmaxf(target, barH[i] - dt * 40);
    if (barH[i] >= peakH[i]) { peakH[i] = barH[i]; peakHold[i] = 0.4f; }
    else if ((peakHold[i] -= dt) < 0) peakH[i] = fmaxf(barH[i], peakH[i] - dt * 14);
    int hh = (int)(barH[i] + 0.5f), pk = (int)(peakH[i] + 0.5f);
    for (int j = 0; j < hh; j++) dset(i * 2, 48 - j);
    if (pk > 0) dset(i * 2, 48 - (pk < 15 ? pk : 14));
  }
  if (!a.live)  // resting: a slow wave of single dots
    for (int i = 0; i < 40; i++) dset(i * 2, 48 - (int)(1.5f + 1.5f * sinf(t * 1.7f + i * 0.35f)));

  // the marquee: the song and the date
  uint32_t key = s.changes * 1000003u + (uint32_t)(c.valid ? c.mday * 37 + c.mon : 0) + (s.total ? 0 : 7) + (s.index + 1) * 13;
  if (key != marqueeKey) {
    marqueeKey = key;
    char ti[100], ar[70];
    ascii(s.title, ti, sizeof ti, true);
    ascii(s.artist, ar, sizeof ar, true);
    char date[24] = "";
    if (c.valid) snprintf(date, sizeof date, "%s %d %s %d", DAYS[c.wday % 7], c.mday, MONS[(c.mon + 11) % 12], c.year);
    if (s.total <= 0) snprintf(marquee, sizeof marquee, "%s - PUT MP3 FILES ON A TF CARD   *   %s   *   ", s.card, date);
    else if (ar[0]) snprintf(marquee, sizeof marquee, "%s - %s   *   %s   *   ", ti, ar, date);
    else snprintf(marquee, sizeof marquee, "%s   *   %s   *   ", ti, date);
    marqueeW = (int)strlen(marquee) * 8;
  }
  int off = marqueeW ? (int)(t * 18) % marqueeW : 0;
  for (int i = 0; marquee[i]; i++) {
    int gx = i * 8 - off;
    if (gx < -8) gx += marqueeW;
    if (gx < DW) dGlyph8(gx, 51, marquee[i]);
    if (gx + marqueeW < DW) dGlyph8(gx + marqueeW, 51, marquee[i]);
  }
  // the song's progress
  int pw = (int)(prog(s) * DW + 0.5f);
  for (int i = 0; i < pw; i++) dset(i, 59);

  // to the screen: lit dots 4x4 round, fading ones 2x2, dark ones a speck
  clear(false);
  for (int y = 0; y < DH; y++)
    for (int xx = 0; xx < DW; xx++) {
      uint8_t& gl = glow[y][xx];
      if (dots[y][xx]) gl = (y >= 33 && y <= 48) ? 0 : 255;  // (the spectrum: no afterglow, the peaks fall crisp)
      else { int g = gl - (int)(dt * 6 * 255); gl = g > 0 ? g : 0; }
      int X = xx * 5, Y = y * 5;
      if (dots[y][xx]) {
        fill(X + 1, Y, 2, 1, true);
        fill(X, Y + 1, 4, 2, true);
        fill(X + 1, Y + 3, 2, 1, true);
      } else if (gl > 76) {
        fill(X + 1, Y + 1, 2, 2, true);
      } else {
        px(X + 1, Y + 1, true);
      }
    }
}

// ================================================================ 2 DOS
static float dosBar[48], dosPeak[48];

static void viewDos(const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  clear(false);
  char b[96];
  // menu bar
  bar(0, true);
  text(1, 0, "\xF0 MP3.EXE", true);
  if (s.total > 0) {
    snprintf(b, sizeof b, "%s %02d/%02d", s.playing ? "\x10" : s.paused ? "\xBA" : "\xFE", s.index + 1, s.total);
    text(12, 0, b, true);
  }
  int bxl = battery::drawRight((COLS - 1) * 8 - 2, TOP + 1, px, false, 2);
  snprintf(b, sizeof b, "VOL %d", s.vol);
  textRight(bxl / 8 - 2, 0, b, true);

  // the clock window
  box(0, 1, COLS - 1, 8, true);
  textCenter(0, COLS - 1, 1, s.paused ? " PAUSED " : " TIME ", a.beat > 0.6f);
  if (c.valid) {
    snprintf(b, sizeof b, " %s %02d %s ", DAYS[c.wday % 7], c.mday, MONS[(c.mon + 11) % 12]);
    textRight(COLS - 3, 1, b);
  }
  text(2, 1, "[\xFE]");
  char hm[8], ss[4];
  if (c.valid) {
    int h = c.hour;
    if (c.h12) { h %= 12; if (!h) h = 12; }
    snprintf(hm, sizeof hm, "%02d:%02d", h, c.min);
    snprintf(ss, sizeof ss, "%02d", c.sec);
  } else {
    snprintf(hm, sizeof hm, "--:--");
    snprintf(ss, sizeof ss, "--");
  }
  const int BW = 11, BH = 12, GAP = 12, Y = TOP + 2 * 16 + 6;
  for (int pass = 0; pass < 2; pass++) {
    int x = 22;
    for (int i = 0; hm[i]; i++) {
      char ch = hm[i];
      if (ch == ':' && c.valid && c.ms >= 500) ch = ' ';
      bigChar(x, Y, ch, BW, BH, pass == 0, 6, 6);
      x += bigWidth(hm[i], BW) + GAP;
    }
    x = 320;
    for (int i = 0; ss[i]; i++) {
      bigChar(x, Y + 7 * BH - 7 * 6, ss[i], 5, 6, pass == 0, 3, 3);
      x += 5 * 5 + 6;
    }
  }
  text(40, 3, "SEC");

  // the spectrum window: 48 bands, quarter-cell steps, peaks
  box(0, 9, COLS - 1, 14, false);
  textCenter(0, COLS - 1, 9, " SPECTRUM ");
  if (s.kbps) {
    snprintf(b, sizeof b, " %d KBPS ", s.kbps);
    text(2, 9, b);
  }
  if (s.rate) {
    snprintf(b, sizeof b, " %d.%d KHZ ", s.rate / 1000, s.rate % 1000 / 100);
    textRight(COLS - 3, 9, b);
  }
  const int y0 = TOP + 10 * 16, hMax = 64;
  for (int i = 0; i < 48; i++) {
    float v = a.live ? powf(clamp01((a.band[i] - 0.1f) / 0.9f), 1.2f) : 0;
    float target = v * hMax;
    if (target > dosBar[i]) dosBar[i] = target;
    else dosBar[i] = fmaxf(target, dosBar[i] - dt * 160);
    if (dosBar[i] > dosPeak[i]) dosPeak[i] = dosBar[i];
    else dosPeak[i] = fmaxf(dosBar[i], dosPeak[i] - dt * 50);
    int hq = ((int)dosBar[i] / 4) * 4, pq = ((int)dosPeak[i] / 4) * 4;
    int x = 8 + i * 8 + 1;
    fill(x, y0 + hMax - hq, 6, hq, true);
    if (pq >= 4) fill(x, y0 + hMax - pq, 6, 2, true);
    for (int yy = y0; yy < y0 + hMax - hq; yy += 4)  // the empty part: a light DOS shade
      if (((yy >> 2) + i) & 1) px(x + 2, yy + 1, true);
  }

  // the song line, scrolling if it is long
  char ti[100], ar[70], line[200];
  ascii(s.title, ti, sizeof ti, true);
  ascii(s.artist, ar, sizeof ar, true);
  if (s.total <= 0) snprintf(line, sizeof line, "C:\\MUSIC>DIR A:   %s", s.card);
  else if (ar[0]) snprintf(line, sizeof line, "C:\\MUSIC>PLAY %s - %s", ar, ti);
  else snprintf(line, sizeof line, "C:\\MUSIC>PLAY %s", ti);
  int n = (int)strlen(line);
  if (n <= COLS - 1) {
    text(0, 15, line);
    if (((int)(t * 2)) % 2 == 0) cursor(n, 15);
  } else {
    const int pl = 14;  // "C:\MUSIC>PLAY " stays, the rest runs
    text(0, 15, "C:\\MUSIC>PLAY ");
    const char* song = line + pl;
    int sn = n - pl, vis = COLS - pl, span = sn + 5, off = ((int)(t * 5)) % span;
    char wbuf[64];
    for (int i = 0; i < vis; i++) {
      int k = (off + i) % span;
      wbuf[i] = k < sn ? song[k] : ' ';
    }
    wbuf[vis] = 0;
    text(pl, 15, wbuf);
  }
  // progress
  char e[16], r[16];
  timeStr(e, sizeof e, s.elapsed);
  timeStr(r + 1, sizeof r - 1, s.duration - s.elapsed);
  r[0] = '-';
  text(1, 16, e);
  textRight(COLS - 2, 16, r);
  int c0 = 9, c1 = COLS - 10, cells = c1 - c0 + 1;
  int fillN = (int)(prog(s) * cells + 0.5f);
  for (int i = 0; i < cells; i++) cell(c0 + i, 16, i < fillN ? 0xB2 : 0xB0);
  if (fillN > 0 && fillN <= cells) cell(c0 + fillN - 1, 16, 0xDB);
  // status bar
  bar(17, true);
  text(1, 17, "L/R=VOL  2xL/R=SONG  HOLD R=II  HOLD L=MENU", true);
  const char* mode = s.shuffle ? "SHUF" : s.repeat == 1 ? "RPT1" : s.repeat == 2 ? "ONCE" : "ALL";
  textRight(COLS - 2, 17, mode, true);
  (void)dt;
}

// ================================================================ the cassette (also inside the tape deck)
// drawn at any size: k = pixels per mm, (ox, oy) its top left; a real one is 100.4 x 63.8 mm
struct Cas { float k, ox, oy; };
static inline int CX(const Cas& c, float mm) { return (int)lroundf(c.ox + mm * c.k); }
static inline int CY(const Cas& c, float mm) { return (int)lroundf(c.oy + mm * c.k); }
static const float HUB_L = 29.0f, HUB_R = 71.5f, HUB_Y = 31.5f;      // reel centres (mm): 42.5 mm apart
static const float WIN_X0 = 19.0f, WIN_X1 = 81.4f, WIN_Y0 = 23.5f, WIN_Y1 = 39.5f;
static const float PACK_MIN = 11.0f, PACK_MAX = 23.5f;  // the tape on a hub: from the hub's edge to a full reel
static const float HOLE_R = 11.2f;                       // the round holes in the label over the hubs

static TextBitmap tbLabel;
static uint32_t labelKey = 0xFFFFFFFF;

static void casLabelText(const Song& s) {
  if (labelKey == s.changes + 1) return;
  labelKey = s.changes + 1;
  tbBuild(tbLabel, FONT_BIG, s.title[0] ? s.title : (s.total ? "MP3.EXE" : "NO TAPE"), false);
}

// a few cassettes: shell, label and print. The CASSETTE view picks another one with every new song; a dark one lies
// on white, a light one on black. The tape deck always has the first one.
struct CasDesign {
  float shell;        // the shell's grey (0 black .. 1 white)
  float bottom;       // the bottom part with the head openings
  int label;          // 0 paper with a band, 1 stripes, 2 black label, 3 lower half black, 4 a strip only (clear shell),
                      // 5 diagonal stripes on the lower half
  float band;         // the band under the window (where C-90 and the brand are printed)
  const char *len, *brand;
};
static const CasDesign DESIGNS[] = {
  {0.16f, 0.22f, 0, 0.35f, "C-90", "ERROR"},        // smoke, cream label
  {0.97f, 0.85f, 3, 0.00f, "C-60", "ERROR"},        // white shell, the label's lower half black
  {0.04f, 0.14f, 1, 0.08f, "C-90", "ERROR II"},     // jet black, a striped label
  {0.64f, 0.48f, 4, 0.90f, "C-46", "CLEAR"},        // clear grey, just a strip on top
  {0.30f, 0.20f, 2, 0.70f, "C-90", "METAL"},        // dark grey, a black label
  {0.80f, 0.62f, 5, 0.15f, "C-60", "RETRO"},        // light beige, diagonal stripes
};
static const int NDESIGNS = sizeof(DESIGNS) / sizeof(DESIGNS[0]);
static int casDesign = 0;
static bool designDark(int i) { return DESIGNS[i].shell < 0.5f; }

// the song's cover on the label: a printed picture, in black and white with error diffusion (Floyd-Steinberg),
// smoothly scaled from the n x n grey one; a thin frame round it
static void artDraw(int x0, int y0, int size, const uint8_t* g, int n, bool frameInk) {
  static float rows[2][260];
  if (size > 256) size = 256;
  float* e0 = rows[0];
  float* e1 = rows[1];
  for (int i = 0; i < size + 2; i++) e0[i] = e1[i] = 0;
  for (int y = 0; y < size; y++) {
    for (int x = 0; x < size; x++) {
      float gx = (x + 0.5f) * n / size - 0.5f, gy = (y + 0.5f) * n / size - 0.5f;
      int ix = (int)floorf(gx), iy = (int)floorf(gy);
      float fx = gx - ix, fy = gy - iy;
      auto at = [&](int xx, int yy) { xx = xx < 0 ? 0 : xx >= n ? n - 1 : xx; yy = yy < 0 ? 0 : yy >= n ? n - 1 : yy; return g[yy * n + xx] / 255.0f; };
      float v = (at(ix, iy) * (1 - fx) + at(ix + 1, iy) * fx) * (1 - fy) + (at(ix, iy + 1) * (1 - fx) + at(ix + 1, iy + 1) * fx) * fy;
      v += e0[x + 1];
      bool on = v > 0.5f;
      px(x0 + x, y0 + y, on);
      float err = v - (on ? 1.0f : 0.0f);
      e0[x + 2] += err * 7 / 16;
      e1[x] += err * 3 / 16;
      e1[x + 1] += err * 5 / 16;
      e1[x + 2] += err * 1 / 16;
    }
    float* t = e0; e0 = e1; e1 = t;
    for (int i = 0; i < size + 2; i++) e1[i] = 0;
  }
  rect(x0 - 1, y0 - 1, size + 2, size + 2, frameInk);
}

// the shell, screws, the label (with the title) and the bottom; not the window's insides
static void casShell(const Cas& c, const Song& s, bool small, const CasDesign& d = DESIGNS[0]) {
  const int x0 = CX(c, 0), y0 = CY(c, 0), w = CX(c, 100.4f) - x0, h = CY(c, 63.8f) - y0;
  const int r = (int)(3.0f * c.k);
  const bool dark = d.shell < 0.5f;
  // shadow under it (on white)
  if (!small && dark)
    for (int y = y0 + 4; y < y0 + h + 6; y++)
      for (int x = x0 + 6; x < x0 + w + 6; x++)
        if (inRound(x, y, x0 + 6, y0 + 6, w, h, r) && !inRound(x, y, x0, y0, w, h, r)) dpx(x, y, 0.55f);
  // the shell: its plastic, a light edge at the top left, a dark one at the bottom right
  for (int y = y0; y < y0 + h; y++)
    for (int x = x0; x < x0 + w; x++) {
      if (!inRound(x, y, x0, y0, w, h, r)) continue;
      float v = d.shell + 0.05f * (rnd01(x, y) - 0.5f);
      if (!inRound(x, y, x0 + 2, y0 + 2, w - 4, h - 4, r)) v = (x - x0) + (y - y0) < (w + h) / 2 ? fminf(1, d.shell + 0.4f) : fmaxf(0, d.shell - 0.3f);
      dpx(x, y, v);
    }
  roundEdge(x0, y0, w, h, r, dark);
  // the label
  const int lx0 = CX(c, 6.5f), lx1 = CX(c, 93.9f), ly0 = CY(c, 4.0f), ly1 = CY(c, d.label == 4 ? 21.0f : 45.5f);
  const bool blackLabel = d.label == 2;
  for (int y = ly0; y < ly1; y++)
    for (int x = lx0; x < lx1; x++) {
      float mmY = (y - c.oy) / c.k;
      float v = blackLabel ? 0.06f : 0.93f;
      if (d.label == 1 && mmY > 21.0f) {                    // stripes across its lower half
        int band = (int)((mmY - 21.0f) / 2.6f);
        static const float ST[] = {0.08f, 0.55f, 0.85f, 0.3f, 0.7f, 0.15f, 0.95f, 0.45f, 0.6f, 0.2f};
        v = ST[band % 10];
      }
      if (d.label == 3 && mmY > 21.0f) v = 0.0f;           // the lower half black
      if (d.label == 5 && mmY > 21.0f) {                    // diagonal stripes
        float mmX = (x - c.ox) / c.k;
        int k = (int)floorf((mmX + mmY) / 3.2f);
        v = (k & 1) ? 0.9f : 0.25f;
      }
      if (d.label != 4 && mmY > 41.0f && mmY < 44.0f) v = d.band;   // the band
      else if (d.label == 0 && mmY > 39.8f && mmY < 41.0f) v = 0.7f;
      dpx(x, y, v);
    }
  rect(lx0, ly0, lx1 - lx0, ly1 - ly0, blackLabel);
  const bool ink = blackLabel;               // the colour of what is written on the label
  const bool cover = !small && s.art && s.artN > 0;
  float wx = 18.0f;                          // where the writing starts (mm)
  if (cover) {
    // the song's cover, printed on the label's top left
    const int ax = CX(c, 8.4f), ay = CY(c, 4.9f), as = CX(c, 8.4f + 15.2f) - ax;
    artDraw(ax, ay, as, s.art, s.artN, ink);
    wx = 25.4f;
  } else {
    // the side letter, in a box
    int bx = CX(c, 9.0f), by = CY(c, 6.5f), bs = (int)(7.0f * c.k);
    fill(bx, by, bs, bs, ink);
    if (!small) {
      char side[2] = {'A', 0};
      textSmall(bx + bs / 2 - 4, by + bs / 2 - 4, side, !ink);
    }
  }
  // the title, written on the top lines
  {
    const float tx0 = wx, tx1 = 91.0f, ty0 = 4.6f, ty1 = 10.8f;
    float maxW = (tx1 - tx0) * c.k, maxH = (ty1 - ty0) * c.k;
    float sc = tbFit(tbLabel, maxW, maxH, 1.0f);
    tbDraw(tbLabel, (CX(c, tx0) + CX(c, tx1)) * 0.5f, (CY(c, ty0) + CY(c, ty1)) * 0.5f + 1, sc, ink, 0.0f);
    for (int k = 0; k < 2; k++) {  // ruled lines
      int y = CY(c, 14.2f + k * 4.2f);
      for (int x = CX(c, cover ? wx : 9.0f); x < CX(c, 91.0f); x++) if ((x & 1) == 0) px(x, y, ink);
    }
    if (!small) {
      // (as much as fits before the label's right edge)
      int room = (CX(c, 91.0f) - CX(c, wx)) / 8;
      char ar[64];
      ascii(s.artist, ar, sizeof ar, true);
      if ((int)strlen(ar) > room && room > 0) ar[room] = 0;
      if (ar[0]) textSmall(CX(c, wx), CY(c, 14.2f) - 9, ar, ink);
      char alb[64];
      ascii(s.album, alb, sizeof alb, true);
      int room2 = cover ? room : (CX(c, 91.0f) - CX(c, 10.0f)) / 8;
      if ((int)strlen(alb) > room2 && room2 > 0) alb[room2] = 0;
      if (alb[0]) textSmall(CX(c, cover ? wx : 10.0f), CY(c, 18.4f) - 9, alb, ink);
    }
  }
  // small print under the window (on the band, or on the shell for a strip label)
  if (!small) {
    const bool on = d.label == 4 ? d.shell < 0.5f : d.label == 3 ? true : d.band < 0.5f;
    textSmall(CX(c, 7.0f), CY(c, 41.0f) + 1, d.len, on);
    textSmall(CX(c, 50.2f) - (int)strlen(d.brand) * 4, CY(c, 41.0f) + 1, d.brand, on);
  }
  // the window: a hole in the label (its insides are drawn every frame)
  const int wx0 = CX(c, WIN_X0), wx1 = CX(c, WIN_X1), wy0 = CY(c, WIN_Y0), wy1 = CY(c, WIN_Y1);
  const int wr = (int)(2.0f * c.k);
  roundFill(wx0 - 2, wy0 - 2, wx1 - wx0 + 4, wy1 - wy0 + 4, wr + 2, 0.0f);
  // and the two round holes the hubs show through
  disc(c.ox + HUB_L * c.k, c.oy + HUB_Y * c.k, HOLE_R * c.k + 2, 0.0f);
  disc(c.ox + HUB_R * c.k, c.oy + HUB_Y * c.k, HOLE_R * c.k + 2, 0.0f);
  // the bottom: a trapezoid with the head openings
  const float by0 = 47.5f, by1 = 63.8f;
  const bool edge = d.bottom < 0.5f;
  for (int y = CY(c, by0); y < CY(c, by1) - 1; y++) {
    float mm = (y - c.oy) / c.k, f = (mm - by0) / (by1 - by0);
    int xa = CX(c, 17.0f - f * 4.0f), xb = CX(c, 83.4f + f * 4.0f);
    px(xa, y, edge);
    px(xb, y, edge);
    for (int x = xa + 1; x < xb; x++) dpx(x, y, d.bottom);
  }
  for (int x = CX(c, 17.0f); x <= CX(c, 83.4f); x++) px(x, CY(c, by0), edge);
  // the openings: pinch rollers, guides, the head; the brown tape runs behind them
  struct Hole { float x0, x1, y0; };
  static const Hole HOLES[] = {{20.5f, 26.5f, 56.5f}, {31.0f, 35.0f, 58.5f}, {43.0f, 57.4f, 56.0f}, {65.4f, 69.4f, 58.5f}, {73.9f, 79.9f, 56.5f}};
  for (const Hole& hl : HOLES) {
    int hx0 = CX(c, hl.x0), hx1 = CX(c, hl.x1), hy0 = CY(c, hl.y0), hy1 = CY(c, 63.8f) - 1;
    fill(hx0, hy0, hx1 - hx0, hy1 - hy0, false);
    int ty = CY(c, 60.5f), th = (int)(2.2f * c.k + 0.5f);
    for (int y = ty; y < ty + th; y++)
      for (int x = hx0; x < hx1; x++) dpx(x, y, 0.3f);
  }
  disc(CX(c, 12.0f), CY(c, 58.0f), 1.6f * c.k, 0.0f);   // the guide holes
  disc(CX(c, 88.4f), CY(c, 58.0f), 1.6f * c.k, 0.0f);
  // write-protect tabs (top edge), screws
  fill(CX(c, 9.0f), y0 + 1, (int)(4 * c.k), (int)(1.6f * c.k), false);
  fill(CX(c, 87.4f), y0 + 1, (int)(4 * c.k), (int)(1.6f * c.k), false);
  int sr = (int)(1.7f * c.k);
  if (sr < 2) sr = 2;
  screw(CX(c, 3.6f), CY(c, 3.6f), sr, 0.3f);
  screw(CX(c, 96.8f), CY(c, 3.6f), sr, 1.1f);
  screw(CX(c, 3.6f), CY(c, 60.2f), sr, 0.7f);
  screw(CX(c, 96.8f), CY(c, 60.2f), sr, 0.2f);
  screw(CX(c, 50.2f), CY(c, 52.0f), sr, 0.9f);
}

// what is seen through the window: the other side's plastic and the two tape packs (casWindowStatic: it changes only
// as the packs grow and shrink), and the two hubs turning (casHubs: every frame, from a map made once per size)
static float hubX[2], hubY, hubRad;    // where the hubs are (the deck keeps its smoke off them)
static void casWindowStatic(const Cas& c, float p, float dim) {
  const int wx0 = CX(c, WIN_X0), wx1 = CX(c, WIN_X1), wy0 = CY(c, WIN_Y0), wy1 = CY(c, WIN_Y1);
  const int wr = (int)(2.0f * c.k);
  const float rL = sqrtf(PACK_MIN * PACK_MIN + (1 - p) * (PACK_MAX * PACK_MAX - PACK_MIN * PACK_MIN));
  const float rR = sqrtf(PACK_MIN * PACK_MIN + p * (PACK_MAX * PACK_MAX - PACK_MIN * PACK_MIN));
  const float hcx[2] = {c.ox + HUB_L * c.k, c.ox + HUB_R * c.k}, hcy = c.oy + HUB_Y * c.k;
  const float pr[2] = {rL * c.k, rR * c.k};
  const float holeR = HOLE_R * c.k, hubR = (PACK_MIN - 0.4f) * c.k;
  hubX[0] = hcx[0]; hubX[1] = hcx[1]; hubY = hcy; hubRad = hubR;
  const int x0 = (int)(hcx[0] - holeR) - 1, x1 = (int)(hcx[1] + holeR) + 2, y0 = (int)(hcy - holeR) - 1, y1 = (int)(hcy + holeR) + 2;
  for (int y = y0; y < y1; y++)
    for (int x = x0; x < x1; x++) {
      float dxL = x + 0.5f - hcx[0], dxR = x + 0.5f - hcx[1], dy = y + 0.5f - hcy;
      bool inBand = inRound(x, y, wx0, wy0, wx1 - wx0, wy1 - wy0, wr);
      bool inHole = dxL * dxL + dy * dy < holeR * holeR || dxR * dxR + dy * dy < holeR * holeR;
      if (!inBand && !inHole) continue;
      float v = 0.42f;  // the clear plastic, the light through the other side
      for (int i = 0; i < 2; i++) {
        float dx = i ? dxR : dxL, r = sqrtf(dx * dx + dy * dy);
        if (r < pr[i]) {
          // tape: dark, fine rings, a sheen near the outside of the pack
          v = 0.1f + ((int)(r * 1.7f) % 3 == 0 ? 0.06f : 0.0f);
          if (r > pr[i] - 1.2f * c.k) v = 0.32f;
        }
      }
      // the window's own shine: a soft diagonal streak (on the band)
      float d = (x - wx0) - (y - wy0) * 1.4f - (wx1 - wx0) * 0.18f;
      if (inBand && d > 0 && d < 10 * c.k / 3.5f) v = fminf(1, v + 0.25f);
      dpx(x, y, v * dim);
    }
  // the holes' rims in the label
  ringLine(hcx[0], hcy, holeR + 1, true);
  ringLine(hcx[1], hcy, holeR + 1, true);
  // a scale printed on the window
  for (int i = 0; i <= 4; i++) {
    int x = CX(c, 38.0f + i * 6.1f);
    for (int y = wy0 + 1; y < wy0 + 1 + (i % 2 ? 2 : 4); y++) px(x, y, true);
  }
}

// the hubs: white, three dark windows, a drive hole with six teeth; drawn in pure black and white so the turning
// reads clearly. A map per size holds each pixel's angle (0..65535 = one turn) and what it is on the hub, so a frame
// is only a subtraction and a compare per pixel (no atan2 / sqrt): steady frames, smooth turning.
enum : uint8_t { HB_OUT = 0, HB_EDGE, HB_WHITE, HB_WIN, HB_TEETH, HB_DRIVE };
struct HubMap { float k = 0, ox = 0, oy = 0; int side = 0; uint16_t* ang = nullptr; uint8_t* cls = nullptr; };
static HubMap hubMaps[2];
static const HubMap& hubMapFor(const Cas& c) {
  for (HubMap& m : hubMaps)
    if (m.ang && m.k == c.k && m.ox == c.ox && m.oy == c.oy) return m;
  HubMap& m = hubMaps[c.k > 3 ? 0 : 1];          // (the cassette's and the deck's)
  const float hubR = (PACK_MIN - 0.4f) * c.k, driveR = 4.4f * c.k;
  const float cx = c.ox + HUB_L * c.k, cy = c.oy + HUB_Y * c.k;   // (both hubs sit the same on the pixel grid but for
  const int side = 2 * (int)ceilf(hubR) + 3;                       //  their x; the map is per hub-relative pixel)
  if (m.side != side) {
    free(m.ang); free(m.cls);
    m.ang = (uint16_t*)bigAlloc((size_t)side * side * 2);
    m.cls = (uint8_t*)bigAlloc((size_t)side * side);
    m.side = side;
  }
  m.k = c.k; m.ox = c.ox; m.oy = c.oy;
  const int x0 = (int)floorf(cx) - side / 2, y0 = (int)floorf(cy) - side / 2;
  for (int j = 0; j < side; j++)
    for (int i = 0; i < side; i++) {
      float dx = x0 + i + 0.5f - cx, dy = y0 + j + 0.5f - cy, r = sqrtf(dx * dx + dy * dy);
      float a = atan2f(dy, dx);
      if (a < 0) a += 6.2831853f;
      uint8_t k = HB_OUT;
      if (r < hubR) {
        k = HB_WHITE;
        if (r > 5.6f * c.k && r < hubR - 1.0f * c.k) k = HB_WIN;
        if (r < driveR) k = r > driveR * 0.45f ? HB_TEETH : HB_DRIVE;
        if (r > hubR - 0.7f) k = HB_EDGE;
      }
      m.ang[j * side + i] = (uint16_t)(a * (65536.0f / 6.2831853f));
      m.cls[j * side + i] = k;
    }
  return m;
}
static void casHubs(const Cas& c, float angL, float angR) {
  const HubMap& m = hubMapFor(c);
  if (!m.ang) return;
  const float hx[2] = {c.ox + HUB_L * c.k, c.ox + HUB_R * c.k}, cy = c.oy + HUB_Y * c.k;
  const float angs[2] = {angL, angR};
  const uint16_t WIN = (uint16_t)(0.62f / 2.0944f * 65536), TOOTH = (uint16_t)(0.24f / 1.0472f * 65536);
  // (the map was made for the left hub; the right one is the same pattern, its own sub-pixel offset aside)
  for (int h = 0; h < 2; h++) {
    float a = fmodf(angs[h], 6.2831853f);
    if (a < 0) a += 6.2831853f;
    const uint16_t aq = (uint16_t)(a * (65536.0f / 6.2831853f));
    const int x0 = (int)floorf(hx[h]) - m.side / 2, y0 = (int)floorf(cy) - m.side / 2;
    for (int j = 0; j < m.side; j++)
      for (int i = 0; i < m.side; i++) {
        const uint8_t k = m.cls[j * m.side + i];
        if (k == HB_OUT) continue;
        const uint16_t pa = (uint16_t)(m.ang[j * m.side + i] - aq);   // its angle on the hub, as the hub has turned
        bool lit;
        switch (k) {
          case HB_WIN: lit = (uint16_t)(pa * 3) >= WIN; break;          // three windows, 120 degrees apart
          case HB_TEETH: { uint16_t m6 = (uint16_t)(pa * 6); lit = m6 < TOOTH || m6 > (uint16_t)(65535 - TOOTH); break; }
          case HB_WHITE: lit = true; break;
          default: lit = false;                                         // the edge, the drive hole
        }
        px(x0 + i, y0 + j, lit);
      }
  }
}
static void casWindow(const Cas& c, float p, float angL, float angR, float dim) {
  casWindowStatic(c, p, dim);
  casHubs(c, angL, angR);
}

// both reels turn the same, half a turn a second (clockwise), a little each frame; a frame's step is capped so a slow
// one never jumps (and on the board the frames come every 33 ms: an even step)
static float reelL = 0, reelR = 0;
static void spinReels(const Song& s, float dt, float speedMul) {
  if (s.playing && !s.paused) {
    float step = 3.14159f * speedMul * fminf(dt, 0.05f);
    reelL = fmodf(reelL + step, 6.2831853f);
    reelR = reelL;
  }
}

// ================================================================ 3 CASSETTE
static uint8_t* casBg = nullptr;
static uint32_t casBgKey = 0xFFFFFFFF;

static void viewCassette(const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  const Cas cs = {3.85f, 7.0f, 27.0f};  // only the cassette, as big as the screen allows: 387 x 246 px
  casLabelText(s);
  if (!casBg) casBg = (uint8_t*)bigAlloc(sizeof fb);
  static bool casHadArt = false;
  const bool newSong = casBgKey != s.changes + 1;
  if (newSong || casHadArt != (s.art != nullptr)) {   // a new song, or its cover came
    casHadArt = s.art != nullptr;
    // a new song: another cassette (not the same one twice in a row)
    if (newSong && casBgKey != 0xFFFFFFFF) {                  // (a shuffled bag: all of them once, then a new order)
      static int bag[NDESIGNS], left = 0;
      static uint32_t seed = 12345;
      if (!left) {
        seed = seed * 1664525u + 1013904223u + s.changes * 2654435761u;
        for (int i = 0; i < NDESIGNS; i++) bag[i] = i;
        for (int i = NDESIGNS - 1; i > 0; i--) {
          seed = seed * 1664525u + 1013904223u;
          int j = (int)((seed >> 8) % (uint32_t)(i + 1));
          int tmp = bag[i]; bag[i] = bag[j]; bag[j] = tmp;
        }
        if (bag[NDESIGNS - 1] == casDesign) { int tmp = bag[0]; bag[0] = bag[NDESIGNS - 1]; bag[NDESIGNS - 1] = tmp; }
        left = NDESIGNS;
      }
      casDesign = bag[--left];
    }
    casBgKey = s.changes + 1;
    clear(designDark(casDesign));                // a dark one lies on white, a light one on black
    casShell(cs, s, false, DESIGNS[casDesign]);
    memcpy(casBg, fb, sizeof fb);
  }
  // the window with the tape packs: drawn on the background again only when the packs have grown or shrunk a little
  static uint8_t* casWin = nullptr;
  static int winKey = -1;
  static uint32_t winBg = 0xFFFFFFFF;
  if (!casWin) casWin = (uint8_t*)bigAlloc(sizeof fb);
  const int key = (int)(prog(s) * 400);          // (a pack's edge moves well under a pixel per step)
  if (casWin && (key != winKey || winBg != casBgKey + (casHadArt ? 1u << 31 : 0))) {
    winKey = key;
    winBg = casBgKey + (casHadArt ? 1u << 31 : 0);
    memcpy(fb, casBg, sizeof fb);
    casWindowStatic(cs, prog(s), 1.0f);
    memcpy(casWin, fb, sizeof fb);
  }
  memcpy(fb, casWin ? casWin : casBg, sizeof fb);
  if (!casWin) casWindowStatic(cs, prog(s), 1.0f);
  spinReels(s, dt, 1.0f);
  casHubs(cs, reelL, reelR);
  (void)a; (void)t; (void)c;
}

// ================================================================ 4 TAPE DECK
static uint8_t* deckBg = nullptr;
static uint32_t deckBgKey = 0xFFFFFFFF;
static float vuL = 0, vuR = 0, pkL = 0, pkR = 0, pkLHold = 0, pkRHold = 0;

static const int VU_W = 88, VU_H = 64;
static void vuFace(int x0, int y0, const char* ch) {
  // bezel and the light face
  fill(x0 - 3, y0 - 3, VU_W + 6, VU_H + 6, false);
  rect(x0 - 3, y0 - 3, VU_W + 6, VU_H + 6, true);
  dfill(x0, y0, VU_W, VU_H, 0.9f);
  const float cx = x0 + VU_W / 2.0f, cy = y0 + VU_H + 22.0f, R = 66;
  // the scale: -20 .. +3 dB over 100 degrees; the red part (0 .. +3) thick
  static const float DB[] = {-20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3};
  for (float d = -50; d <= 50; d += 0.5f) {
    float a = (d - 90) * 0.017453f;
    int x = (int)(cx + cosf(a) * R), y = (int)(cy + sinf(a) * R);
    px(x, y, false);
    if (d > 21) { px(x, y - 1, false); px(x, y - 2, false); px(x + 1, y - 1, false); }
  }
  for (float db : DB) {
    float frac = powf(10.0f, db / 20.0f) / powf(10.0f, 3.0f / 20.0f);  // the needle follows the voltage
    float d = -50 + 100 * frac;
    float a = (d - 90) * 0.017453f;
    for (int k = 0; k < 5; k++) px((int)(cx + cosf(a) * (R + k)), (int)(cy + sinf(a) * (R + k)), false);
  }
  textSmall(x0 + 4, y0 + 4, "-20", false);
  textSmall(x0 + VU_W - 20, y0 + 4, "+3", false);
  textSmall(x0 + VU_W / 2 - 8, y0 + VU_H - 22, "VU", false);
  textSmall(x0 + 4, y0 + VU_H - 11, ch, false);
}
static void vuNeedle(int x0, int y0, float v) {
  const float cx = x0 + VU_W / 2.0f, cy = y0 + VU_H + 22.0f;
  float d = -50 + 100 * clamp01(v);
  float a = (d - 90) * 0.017453f;
  for (int k = 26; k < 72; k++) {
    int x = (int)lroundf(cx + cosf(a) * k), y = (int)lroundf(cy + sinf(a) * k);
    if (x > x0 && x < x0 + VU_W - 1 && y > y0 && y < y0 + VU_H - 1) { px(x, y, false); px(x + 1, y, false); }
  }
  // the pivot cover at the bottom
  for (int y = y0 + VU_H - 6; y < y0 + VU_H; y++)
    for (int x = (int)cx - 14; x <= (int)cx + 14; x++) px(x, y, false);
}

static void deckKey(int x, int y, int w, int h, int sym, bool down) {
  int dy = down ? 3 : 0;
  fill(x, y, w, h + 4, false);                   // the slot
  dfill(x + 1, y + 1 + dy, w - 2, h - 2, down ? 0.62f : 0.97f);
  if (!down) dfill(x + 1, y + h - 1, w - 2, 4, 0.25f);  // its front edge, in shadow
  rect(x + 1, y + 1 + dy, w - 2, h - 2, false);
  int cx = x + w / 2, cy = y + h / 2 + dy;
  auto tri = [&](int tx, int dir) {              // a triangle 9 wide, 15 high, its back at tx, pointing dir
    for (int i = 0; i < 9; i++)
      for (int j = -(7 - i * 7 / 9); j <= 7 - i * 7 / 9; j++) px(tx + dir * i, cy + j, false);
  };
  switch (sym) {
    case 0: disc(cx + 0.5f, cy + 0.5f, 6, 0); break;          // REC
    case 1: tri(cx - 1, -1); tri(cx + 9, -1); break;           // REW: two pointing left
    case 2: tri(cx - 4, 1); break;                             // PLAY
    case 3: tri(cx - 8, 1); tri(cx + 1, 1); break;             // FF: two pointing right
    case 4: fill(cx - 6, cy - 6, 12, 12, false); break;       // STOP
    case 5: fill(cx - 6, cy - 7, 4, 15, false); fill(cx + 2, cy - 7, 4, 15, false); break;  // PAUSE
  }
}

// an 8x16 figure clipped to rows [cy0, cy1)
static void digitClip(int x, int y, char ch, int cy0, int cy1, bool lit) {
  const uint8_t* g = &FONT8[(ch - 32) * 8];
  for (int r = 0; r < 16; r++) {
    int yy = y + r;
    if (yy < cy0 || yy >= cy1) continue;
    for (int b = 0; b < 8; b++) if (g[r / 2] & (1 << b)) px(x + b, yy, lit);
  }
}

static void viewDeck(const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  const Cas cs = {1.62f, 22.0f, 44.0f};  // the cassette behind the door: 163 x 103 px
  casLabelText(s);
  if (!deckBg) deckBg = (uint8_t*)bigAlloc(sizeof fb);
  if (deckBgKey != s.changes + 1) {
    deckBgKey = s.changes + 1;
    clear(false);
    // brushed aluminium: light, each row its own shade
    for (int y = 0; y < H; y++) {
      float row = 0.86f + 0.12f * (rnd01(0, y) - 0.5f);
      for (int x = 0; x < W; x++) dpx(x, y, row + 0.05f * (rnd01(x / 11, y) - 0.5f));
    }
    // the maker and the model
    textSmall(12, 8, "ERROR-DECK", false);
    textSmall(13, 8, "ERROR-DECK", false);
    textSmall(104, 8, "TC-400 STEREO CASSETTE DECK", false);
    fill(0, 21, W, 1, false);
    // the door: a dark smoked window, the cassette behind it, a frame
    fill(12, 26, 184, 132, false);
    rect(12, 26, 184, 132, true);
    rect(14, 28, 180, 128, false);
    casShell(cs, s, true);
    textSmall(18, 30, "AUTO REVERSE", true);
    // EJECT under the door
    fill(78, 164, 52, 16, false);
    dfill(79, 165, 50, 13, 0.97f);
    for (int i = 0; i < 6; i++) for (int j = -i; j <= i; j++) px(104 + j, 167 + i, false);
    fill(97, 175, 15, 2, false);
    textSmall(18, 168, "EJECT", false);
    // VU meters
    vuFace(214, 28, "L");
    vuFace(308, 28, "R");
    // the counter window and the VFD
    fill(211, 105, 62, 24, false);
    textSmall(212, 132, "COUNTER", false);
    fill(277, 103, 122, 32, false);
    // the peak LED scale
    textSmall(212, 146, "L", false);
    textSmall(212, 156, "R", false);
    static const char* MK[] = {"-20", "-10", "-5", "0", "+3"};
    static const int MX[] = {222, 262, 302, 342, 372};
    for (int i = 0; i < 5; i++) textSmall(MX[i], 166, MK[i], false);
    // TAPE lamps
    textSmall(208, 184, "TAPE", false);
    textSmall(256, 184, "NORMAL", false);
    textSmall(312, 184, "CRO2", false);
    textSmall(356, 184, "METAL", false);
    // the key labels, POWER, PHONES
    static const char* KL[] = {"REC", "REW", "PLAY", "FF", "STOP", "PAUSE"};
    for (int i = 0; i < 6; i++) textC(12 + i * 64 + 30, 268, KL[i], false);
    fill(12, 284, 30, 12, false);
    textSmall(48, 286, "POWER", false);
    disc(330, 290, 6, 0.0f);
    ringLine(330, 290, 7, false);
    textSmall(344, 286, "PHONES", false);
    memcpy(deckBg, fb, sizeof fb);
  }
  memcpy(fb, deckBg, sizeof fb);
  // the cassette behind the smoked door: reels turning
  spinReels(s, dt, 1.0f);
  casWindow(cs, prog(s), reelL, reelR, 0.75f);
  for (int y = 30; y < 156; y++)  // smoked plastic: every fourth light pixel goes (not on the hubs: they must read)
    for (int x = 16; x < 194; x++) {
      if (((x + y) & 3) != 0) continue;
      float a0 = x + 0.5f - hubX[0], a1 = x + 0.5f - hubX[1], b = y + 0.5f - hubY, rr = (hubRad + 1) * (hubRad + 1);
      if (a0 * a0 + b * b < rr || a1 * a1 + b * b < rr) continue;
      px(x, y, false);
    }
  // the tape's progress: elapsed, a bar, what is left
  {
    char e[16], l[16];
    timeStr(e, sizeof e, s.elapsed);
    timeStr(l + 1, sizeof l - 1, fmaxf(0, s.duration - s.elapsed));
    l[0] = '-';
    const int y = 196, bx = 250, bw = 96;
    fill(206, y - 3, 194, 15, false);            // a dark strip, like the VFD
    textSmall(209, y, e, true);
    rect(bx, y, bw, 8, true);
    fill(bx + 2, y + 2, (int)((bw - 4) * prog(s) + 0.5f), 4, true);
    for (int i = 1; i < 10; i++) px(bx + bw * i / 10, y + 8, true);   // tenths under it
    textSmall(bx + bw + 4, y, l, true);
  }
  // VU needles (300 ms ballistics), peak LEDs
  float tl = a.live ? clamp01(a.levelA * 0.9f) : 0, tr = a.live ? clamp01(a.levelB * 0.9f) : 0;
  float kk = 1 - expf(-dt / 0.3f);
  vuL += (tl - vuL) * kk;
  vuR += (tr - vuR) * kk;
  vuNeedle(214, 28, vuL);
  vuNeedle(308, 28, vuR);
  if (tl > pkL) { pkL = tl; pkLHold = 0.5f; } else if ((pkLHold -= dt) < 0) pkL = fmaxf(tl, pkL - dt * 1.2f);
  if (tr > pkR) { pkR = tr; pkRHold = 0.5f; } else if ((pkRHold -= dt) < 0) pkR = fmaxf(tr, pkR - dt * 1.2f);
  for (int ch = 0; ch < 2; ch++) {
    float lv = ch ? tr : tl, pk = ch ? pkR : pkL;
    int n = (int)(lv * 16 + 0.5f), pn = (int)(pk * 16);
    if (pn > 15) pn = 15;
    for (int i = 0; i < 16; i++) {
      int x = 222 + i * 11, y = 146 + ch * 10;
      bool on = i < n || i == pn;
      // LCD-like: lit segments dark, the red ones with a light dot
      fill(x, y, 9, 7, false);
      if (!on) fill(x + 1, y + 1, 7, 5, true);
      else if (i >= 13) fill(x + 4, y + 3, 1, 1, true);
    }
  }
  // the counter: three drums, the last one rolling
  {
    float cnt = fmodf(s.elapsed * 1.3f, 1000.0f);
    int whole = (int)cnt;
    float fr = cnt - whole;
    for (int d = 0; d < 3; d++) {
      int x = 214 + d * 19, y = 108;
      fill(x, y, 16, 18, true);
      int digit = d == 0 ? whole / 100 : d == 1 ? whole / 10 % 10 : whole % 10;
      int roll = d == 2 ? (int)(fr * 18) : 0;
      digitClip(x + 4, y + 1 - roll, (char)('0' + digit), y, y + 18, false);
      if (roll) digitClip(x + 4, y + 1 - roll + 18, (char)('0' + (digit + 1) % 10), y, y + 18, false);
      for (int xx = x; xx < x + 16; xx++) { px(xx, y, false); px(xx, y + 17, false); }  // the drum's curve
    }
  }
  // the VFD: light figures on black: number, play state, time, the title running
  {
    char b[64], e[16];
    timeStr(e, sizeof e, s.elapsed);
    snprintf(b, sizeof b, "%02d %s %s", s.total ? s.index + 1 : 0, s.playing ? "PLAY" : s.paused ? "PAUS" : "STOP", e);
    textSmall(282, 108, b, true);
    char ti[100];
    ascii(s.title[0] ? s.title : s.card, ti, sizeof ti, true);
    int n = (int)strlen(ti), vis = 14;
    char win[20];
    int span = n + 4, off = n > vis ? ((int)(t * 4)) % span : 0;
    for (int i = 0; i < vis; i++) {
      int k = off + i;
      win[i] = k < n ? ti[k] : (k - span >= 0 && k - span < n) ? ti[k - span] : ' ';
    }
    win[vis] = 0;
    textSmall(282, 120, win, true);
    for (int y = 106; y < 132; y += 2)  // the VFD's mesh
      for (int x = 280; x < 396; x++) if (get(x, y) && (x & 1)) px(x, y, false);
  }
  // lamps: NORMAL on; POWER on
  disc(249.5f, 187.5f, 3.5f, 0.0f);
  ringLine(305, 187, 3, false);
  ringLine(349, 187, 3, false);
  fill(14, 286, 26, 8, true);
  // the transport keys: PLAY or PAUSE pressed in
  for (int i = 0; i < 6; i++) {
    bool down = (i == 2 && (s.playing || s.paused)) || (i == 5 && s.paused) || (i == 4 && !s.playing && !s.paused);
    deckKey(12 + i * 64, 212, 60, 46, i, down);
  }
  battery::drawRight(W - 4, 5, px, false, 1);
  (void)c;
}

// ================================================================ 5 TURNTABLE
static uint8_t* ttBg = nullptr;
static uint8_t* ttLabel = nullptr;  // the label, drawn straight, turned every frame
static uint32_t ttLabelKey = 0xFFFFFFFF;
static const int TCX = 150, TCY = 150, LBR = 40, LBS = 2 * LBR + 2;
static float platAng = 0, platSpeed = 0, armA = -1;

static bool ttLabelGet(int x, int y) {
  if ((unsigned)x >= (unsigned)LBS || (unsigned)y >= (unsigned)LBS) return false;
  return ttLabel[y * ((LBS + 7) / 8) + (x >> 3)] & (0x80 >> (x & 7));
}

static void ttMakeLabel(const Song& s) {
  // draw it into the screen buffer at the top left, then copy the bits out
  clear(false);
  const float cx = LBR + 1, cy = LBR + 1;
  for (int y = 0; y < LBS; y++)
    for (int x = 0; x < LBS; x++) {
      float dx = x + 0.5f - cx, dy = y + 0.5f - cy, r2 = dx * dx + dy * dy;
      if (r2 > LBR * LBR) continue;
      float v = 0.92f;
      if (r2 > (LBR - 3) * (LBR - 3)) v = 0.6f;            // the edge
      if (fabsf(dy - 6) < 1 && fabsf(dx) < LBR - 4) v = 0.2f;  // a line through the middle
      dpx(x, y, v);
    }
  // the title over two lines in the top half, the artist under the line
  static TextBitmap tb;
  tbBuild(tb, FONT_SMALL, s.title[0] ? s.title : "MP3.EXE", true);
  float sc = tbFit(tb, 2 * LBR - 16, LBR - 14, 0.6f);
  tbDraw(tb, cx, cy - 16, sc, false, 0.0f);
  char ar[40];
  ascii(s.artist, ar, sizeof ar, true);
  ar[9] = 0;
  textSmall((int)cx - (int)strlen(ar) * 4, (int)cy + 10, ar, false);
  textSmall((int)cx - 16, (int)cy + 22, "33", false);
  textSmall((int)cx + 8, (int)cy + 22, "A", false);
  // the spindle hole
  disc(cx, cy, 3.5f, 0.0f);
  if (!ttLabel) ttLabel = (uint8_t*)bigAlloc((size_t)((LBS + 7) / 8) * LBS);
  memset(ttLabel, 0, (size_t)((LBS + 7) / 8) * LBS);
  for (int y = 0; y < LBS; y++)
    for (int x = 0; x < LBS; x++)
      if (get(x, y)) ttLabel[y * ((LBS + 7) / 8) + (x >> 3)] |= 0x80 >> (x & 7);
}

static void ttMakeBg() {
  clear(false);
  // the plinth: satin black with a fine grain
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) dpx(x, y, 0.12f + 0.08f * rnd01(x, y / 2));
  roundEdge(1, 1, W - 2, H - 2, 10, true);
  // the platter: an aluminium rim with strobe dots, the rubber mat, the record
  for (int y = TCY - 136; y <= TCY + 136; y++)
    for (int x = TCX - 136; x <= TCX + 136; x++) {
      float dx = x + 0.5f - TCX, dy = y + 0.5f - TCY, r = sqrtf(dx * dx + dy * dy);
      if (r > 136) continue;
      float v;
      if (r > 128) {                                  // the rim, lit from the top left
        float a = atan2f(dy, dx);
        v = 0.55f + 0.35f * cosf(a + 2.36f);
        if (r > 131 && r < 134) {                      // strobe dots: 180 around
          float m = fmodf((a + 3.1416f) * 180 / 6.2832f, 1.0f);
          if (m < 0.45f) v = 0.05f;
        }
      } else if (r > 125) {
        v = 0.03f;                                     // the mat's edge
      } else {
        // the record: grooves, the gaps between the songs, a lead-in, the run-out; a still shine
        int ri = (int)r;
        bool gap = ri == 74 || ri == 88 || ri == 101 || ri == 113;
        float base = r > 61 ? ((ri % 2) ? 0.1f : 0.04f) : 0.03f;
        if (gap || ri >= 122) base = 0.02f;
        float a = atan2f(dy, dx);
        float shine = powf(fabsf(cosf(a - 0.75f)), 18.0f) * 0.55f * (r > 61 ? 1 : 0.3f);
        v = base + shine;
      }
      dpx(x, y, v);
    }
  // the strobe lamp, bottom left of the platter
  disc(30, 266, 9, 0.85f);
  ringLine(30, 266, 10, false);
  // START STOP, 33 45
  fill(8, 280, 56, 16, true);
  rect(8, 280, 56, 16, false);
  textSmall(12, 284, "START", false);
  fill(70, 284, 22, 12, true);
  textSmall(73, 286, "33", false);
  rect(96, 284, 22, 12, true);
  textSmall(99, 286, "45", true);
  // the tone arm's base: a ring, the anti-skate dial; the arm rest
  disc(334, 60, 26, 0.35f);
  ringLine(334, 60, 26, true);
  ringLine(334, 60, 20, false);
  disc(334, 60, 15, 0.8f);
  disc(372, 98, 8, 0.6f);
  ringLine(372, 98, 8, true);
  textSmall(352, 112, "ANTI", true);
  disc(330, 232, 5, 0.7f);                              // the rest post
  fill(326, 230, 9, 3, false);
  // the pitch slider
  fill(378, 140, 8, 110, false);
  rect(377, 139, 10, 112, true);
  for (int i = 0; i <= 8; i++) fill(366, 142 + i * 13, 8, 1, true);
  textSmall(352, 138, "+8", true);
  textSmall(360, 191, "0", true);
  textSmall(352, 246, "-8", true);
  memcpy(ttBg, fb, sizeof fb);
}

// the stylus at radius rs from the centre, the arm from (PX, PY) with length L
static void armPos(float rs, float& sx, float& sy) {
  const float PX = 334, PY = 60, L = 200;
  float dx = TCX - PX, dy = TCY - PY, d = sqrtf(dx * dx + dy * dy);
  // circle-circle: the point at distance L from the pivot and rs from the centre (the one to the left)
  float a = (L * L - rs * rs + d * d) / (2 * d), hh = sqrtf(fmaxf(0, L * L - a * a));
  float mx = PX + a * dx / d, my = PY + a * dy / d;
  sx = mx + hh * dy / d;
  sy = my - hh * dx / d;
}

static void viewTurntable(const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  if (!ttBg) {
    ttBg = (uint8_t*)bigAlloc(sizeof fb);
    ttMakeBg();
  }
  if (ttLabelKey != s.changes + 1) {
    ttLabelKey = s.changes + 1;
    ttMakeLabel(s);
  }
  memcpy(fb, ttBg, sizeof fb);
  // the platter speeds up / runs down
  float want = s.playing ? 3.4907f : 0;
  platSpeed += (want - platSpeed) * (1 - expf(-dt / 0.45f));
  platAng = fmodf(platAng + platSpeed * dt, 6.2831853f);
  // the label, turned
  const float ca = cosf(-platAng), sa = sinf(-platAng);
  for (int y = TCY - LBR; y <= TCY + LBR; y++)
    for (int x = TCX - LBR; x <= TCX + LBR; x++) {
      float dx = x + 0.5f - TCX, dy = y + 0.5f - TCY;
      if (dx * dx + dy * dy > LBR * LBR) continue;
      float u = dx * ca - dy * sa + LBR + 1, v = dx * sa + dy * ca + LBR + 1;
      px(x, y, ttLabelGet((int)u, (int)v));
    }
  // the spindle
  disc(TCX + 0.5f, TCY + 0.5f, 2.6f, 0.9f);
  // the speed lamp
  disc(18, 30, 3, s.playing ? 1.0f : 0.15f);
  // the arm: rest -> the lead-in -> the run-out with the song
  float target;
  if (!s.playing && !s.paused) target = -1;                // on the rest
  else target = 122 - prog(s) * (122 - 64);
  if (armA < 0 && target >= 0) armA = 0;                   // swing over from the rest
  float sx, sy;
  float restX = 330, restY = 232;
  static float armBlend = 0;                               // 0 rest .. 1 on the record
  armBlend += ((target >= 0 ? 1.0f : 0.0f) - armBlend) * (1 - expf(-dt / 0.35f));
  armPos(target >= 0 ? target : 124, sx, sy);
  sx = restX + (sx - restX) * armBlend;
  sy = restY + (sy - restY) * armBlend;
  const float PX = 334, PY = 60;
  float ax = sx - PX, ay = sy - PY, al = sqrtf(ax * ax + ay * ay);
  float ux = ax / al, uy = ay / al;
  // the headshell turns in by about 22 degrees at the end
  float hc = cosf(0.38f), hs = sinf(0.38f);
  float hx = ux * hc + uy * hs, hy = -ux * hs + uy * hc;
  float jx = sx - hx * 26, jy = sy - hy * 26;              // where the tube meets the headshell
  bool lifted = s.paused || armBlend < 0.95f;
  int lift = lifted ? 5 : 2;
  // shadow, then the tube, the counterweight, the headshell
  thickLine((int)PX + lift, (int)PY + lift, (int)jx + lift, (int)jy + lift, false);
  thickLine((int)PX, (int)PY, (int)jx, (int)jy, true);
  line((int)PX + 1, (int)PY - 1, (int)jx + 1, (int)jy - 1, true);
  disc(PX - ux * 26, PY - uy * 26, 11, 0.55f);
  ringLine(PX - ux * 26, PY - uy * 26, 11, true);
  disc(PX, PY, 7, 0.95f);
  for (int k = 0; k < 26; k++)
    for (int w2 = -4; w2 <= 4; w2++) {
      float bx = jx + hx * k - hy * w2, by = jy + hy * k + hx * w2;
      px((int)bx, (int)by, abs(w2) < 4 && k < 24);
    }
  thickLine((int)(jx - hy * 4), (int)(jy + hx * 4), (int)(jx - hy * 8), (int)(jy + hx * 8), true);  // the finger lift
  // a little light where the needle is in the groove
  if (!lifted && s.playing) disc(sx, sy, 1.5f, 1.0f);
  // the cue lever: up when paused
  fill(352, 18, 22, 6, !s.paused);
  rect(352, 18, 22, 6, true);
  // the pitch slider's knob at 0
  fill(374, 186, 16, 10, true);
  rect(374, 186, 16, 10, false);
  // what plays: bottom right
  char b[64], ti[100], e[16], r[16];
  ascii(s.title[0] ? s.title : s.card, ti, sizeof ti, true);
  ti[12] = 0;
  textOut(288, 262, ti, true);
  timeStr(e, sizeof e, s.elapsed);
  timeStr(r, sizeof r, s.duration);
  snprintf(b, sizeof b, "%s/%s", e, r);
  textOut(288, 276, b, true);
  if (c.valid) {
    snprintf(b, sizeof b, "%02d:%02d", c.hour, c.min);
    textOut(288, 248, b, true);
  }
  battery::drawRight(W - 4, 3, px, true, 1);
  (void)a;
}

// ================================================================ drawing a frame

void viewDraw(int v, const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  if (dt > 0.2f) dt = 0.2f;
  switch (v) {
    case V_DOTS: viewDots(s, c, a, t, dt); break;
    case V_DOS: viewDos(s, c, a, t, dt); break;
    case V_CASSETTE: viewCassette(s, c, a, t, dt); break;
    case V_DECK: viewDeck(s, c, a, t, dt); break;
    case V_TURNTABLE: viewTurntable(s, c, a, t, dt); break;
    default: if (v >= V_SKYLINE) views3Draw(v, s, c, a, t, dt); else views2Draw(v, s, c, a, t, dt); break;
  }
}

void toastDraw(const char* msg, float age) {
  if (!msg || !msg[0] || age < 0 || age > 2) return;
  int n = (int)strlen(msg), w = n * 8 + 24, h = 28, x = (W - w) / 2, y = H - 44;
  fill(x, y, w, h, false);
  rect(x, y, w, h, true);
  rect(x + 2, y + 2, w - 4, h - 4, true);
  textPx(x + 12, y + 6, msg);
}

// ---------------------------------------------------------------- the alarm clock
static TextBitmap tbAlarm;
static char alarmTb[12] = "";
void alarmDraw(const char* hhmm, const char* song, bool snoozing, int snoozeSecs, float t) {
  if (snoozing) {                                 // a strip at the top: when it rings again
    char b[48];
    snprintf(b, sizeof b, "Zz SNOOZE  %s  AGAIN IN %d:%02d", hhmm, snoozeSecs / 60, snoozeSecs % 60);
    int w = (int)strlen(b) * 8 + 16;
    fill((W - w) / 2, 0, w, 16, false);
    rect((W - w) / 2, 0, w, 16, true);
    textSmall((W - w) / 2 + 8, 4, b, true);
    return;
  }
  // ringing: a box that flashes, the time big, the song, how to stop it
  const bool flash = fmodf(t, 1.0f) < 0.5f;
  const int bx = 24, by = 46, bw = W - 48, bh = 200;
  fill(bx, by, bw, bh, flash);
  rect(bx, by, bw, bh, !flash);
  rect(bx + 3, by + 3, bw - 6, bh - 6, !flash);
  textC(W / 2, by + 14, "* ALARM *", !flash);
  if (strcmp(alarmTb, hhmm)) { snprintf(alarmTb, sizeof alarmTb, "%s", hhmm); tbBuild(tbAlarm, FONT_BIG, alarmTb, false); }
  float sc = tbFit(tbAlarm, bw - 60, 96, 4.0f);
  tbDraw(tbAlarm, W / 2.0f, by + 84, sc, !flash, 0.0f);
  char so[44];
  ascii(song && song[0] ? song : "", so, sizeof so, true);
  if ((int)strlen(so) > 38) so[38] = 0;
  textC(W / 2, by + 146, so, !flash);
  textC(W / 2, by + 172, "LEFT: SNOOZE    RIGHT: STOP", !flash);
}
