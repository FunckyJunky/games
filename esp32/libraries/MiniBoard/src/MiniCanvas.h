// The picture of the mini board (172x320), one byte a pixel: a number in the program's palette. No Arduino in here, so
// tools/mini/ can draw the same screens on a computer.
#pragma once
#include <stdint.h>
#include <string.h>
#include "MiniFont.h"
#define MW 172
#define MH 320
struct MiniCanvas {
  uint8_t px[MW * MH];
  void clear(uint8_t c) { memset(px, c, sizeof px); }
  inline void dot(int x, int y, uint8_t c) { if (x >= 0 && y >= 0 && x < MW && y < MH) px[y * MW + x] = c; }
  void rect(int x, int y, int w, int h, uint8_t c) {
    if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; }
    if (x + w > MW) w = MW - x; if (y + h > MH) h = MH - y;
    if (w <= 0) return;
    for (int j = 0; j < h; j++) memset(px + (y + j) * MW + x, c, w);
  }
  void frame(int x, int y, int w, int h, uint8_t c, int t = 2) { rect(x, y, w, t, c); rect(x, y + h - t, w, t, c); rect(x, y, t, h, c); rect(x + w - t, y, t, h, c); }
  void disc(int cx, int cy, int r, uint8_t c) { for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) if (i * i + j * j <= r * r + r / 2) dot(cx + i, cy + j, c); }
  void ring(int cx, int cy, int r, int t, uint8_t c) { int a = r * r + r / 2, b = (r - t) * (r - t) + (r - t) / 2; for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) { int d = i * i + j * j; if (d <= a && d > b) dot(cx + i, cy + j, c); } }
  void ch(int x, int y, uint8_t k, uint8_t c, int s) {
    if (k < 32) return;
    const uint8_t* g = MINI_FONT[k - 32];
    for (int j = 0; j < 20; j++) for (int i = 0; i < 8; i++) if (g[j] & (0x80 >> i)) { if (s == 1) dot(x + i, y + j, c); else rect(x + i * s, y + j * s, s, s, c); }
  }
  // text in Latin-1 (miniLatin turns UTF-8 into that)
  int text(int x, int y, const char* t, uint8_t c, int s = 1) { for (; *t; t++, x += 8 * s) ch(x, y, (uint8_t)*t, c, s); return x; }
  void mid(int cx, int y, const char* t, uint8_t c, int s = 1) { text(cx - (int)strlen(t) * 4 * s, y, t, c, s); }
  void right(int x, int y, const char* t, uint8_t c) { text(x - (int)strlen(t) * 8, y, t, c); }
  // words over at most `rows` lines of `cols` letters; false = it didn't all fit (the last line then ends in ...)
  bool wrap(int x, int y, int cols, int rows, const char* t, uint8_t c, int lh = 18) {
    char b[48]; if (cols > 47) cols = 47;
    for (int r = 0; r < rows; r++) {
      while (*t == ' ' || *t == '\n') t++;
      if (!*t) return true;
      int n = 0, sp = 0;
      while (t[n] && t[n] != '\n' && n < cols) { if (t[n] == ' ') sp = n; n++; }
      if (t[n] && t[n] != '\n' && t[n] != ' ' && sp > 0) n = sp;
      memcpy(b, t, n); b[n] = 0; t += n;
      const char* q = t; while (*q == ' ' || *q == '\n') q++;
      bool more = *q != 0;
      if (r == rows - 1 && more) { int k = n > cols - 3 ? cols - 3 : n; strcpy(b + k, "..."); }
      text(x, y + r * lh, b, c);
      if (r == rows - 1) return !more;
    }
    return true;
  }
};
// UTF-8 to what the font has: Latin-1 stays, Ukrainian and Russian letters are spelled out, the rest becomes ?
inline void miniLatin(const char* s, char* out, int n) {
  static const char* const CY[] = {"A","B","V","H","D","E","Zh","Z","Y","Y","K","L","M","N","O","P","R","S","T","U","F","Kh","Ts","Ch","Sh","Shch","","Y","","E","Yu","Ya",
                                   "a","b","v","h","d","e","zh","z","y","y","k","l","m","n","o","p","r","s","t","u","f","kh","ts","ch","sh","shch","","y","","e","yu","ya"};
  int o = 0;
  while (*s && o < n - 5) {
    uint8_t a = *s++;
    if (a < 0x80) { out[o++] = a == '\n' ? '\n' : a < 32 ? ' ' : a; continue; }
    uint32_t u = 0; int k = a >= 0xF0 ? 3 : a >= 0xE0 ? 2 : a >= 0xC0 ? 1 : 0;
    if (!k) continue;
    u = a & (0x3F >> k);
    while (k-- && (*s & 0xC0) == 0x80) u = u << 6 | (*s++ & 0x3F);
    const char* r = nullptr;
    if (u >= 0xA1 && u <= 0xFF) { out[o++] = (char)u; continue; }
    else if (u >= 0x410 && u <= 0x44F) r = CY[u - 0x410];
    else switch (u) { case 0x406: r = "I"; break; case 0x456: r = "i"; break; case 0x407: r = "Yi"; break; case 0x457: r = "i"; break; case 0x404: r = "Ye"; break; case 0x454: r = "ie"; break;
      case 0x490: r = "G"; break; case 0x491: r = "g"; break; case 0xA0: r = " "; break; case 0x2018: case 0x2019: r = "'"; break; case 0x201C: case 0x201D: r = "\""; break;
      case 0x2013: case 0x2014: r = "-"; break; case 0x2026: r = "..."; break; case 0x2022: r = "*"; break; case 0xFE0F: case 0x200D: r = ""; break; default: r = "?"; }
    while (*r) out[o++] = *r++;
  }
  if (*s) { out[o++] = '.'; out[o++] = '.'; out[o++] = '.'; }
  out[o] = 0;
}
