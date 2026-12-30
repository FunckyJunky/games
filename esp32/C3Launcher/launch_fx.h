// launch_fx.h: what the LAUNCHER shows on the 16x16 panel. Plain C++, no Arduino: the PC draws the same (sim/).
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace lf {
typedef float Img[16][16][3];
// an icon: 256 letters 0-f, row by row, in these 16 colours (error.blue/c3/launch/apps.json carries every app's own)
const uint8_t PAL[16][3] = {
  {0,0,0}, {24,40,110}, {120,40,150}, {0,110,60}, {150,75,35}, {70,65,75}, {165,170,185}, {255,250,240},
  {255,30,60}, {255,130,0}, {255,215,40}, {40,225,80}, {40,150,255}, {130,110,200}, {255,105,160}, {255,190,140} };
const char ICON_NONE[] =
  "0000000000000000" "0000000000000000" "000cccccccccc000" "00c0000000000c00" "00c0000000000c00" "00c000c00c000c00"
  "00c000c00c000c00" "00c0000000000c00" "00c0000000000c00" "00c0c000000c0c00" "00c00cccccc00c00" "00c0000000000c00"
  "000cccccccccc000" "0000000000000000" "0000000000000000" "0000000000000000";
const char ICON_WIFI[] =
  "0000000000000000" "0000000000000000" "00000cccccc00000" "000cc000000cc000" "00c0000000000c00" "0c0000cccc0000c0"
  "0000cc0000cc0000" "000c00000000c000" "0000000cc0000000" "00000cc00cc00000" "0000000000000000" "0000000770000000"
  "0000000770000000" "0000000000000000" "0000000000000000" "0000000000000000";

enum { S_BOOT, S_CHECK, S_INSTALL, S_SETUP, S_JOIN, S_OK, S_FAIL, S_MENU, S_START };
struct State {
  uint8_t what; float pct; char icon[257], prev[257];
  float slide;          // MENU: 1 = the new icon is still outside, 0 = in place
  int8_t dir; uint8_t sel, n; bool onBoard;
};

inline int hx(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : 0; }
inline void clear(Img m) { memset(m, 0, sizeof(Img)); }
inline void px(Img m, int x, int y, float r, float g, float b) {
  if (x < 0 || y < 0 || x > 15 || y > 15) return;
  m[y][x][0] = r; m[y][x][1] = g; m[y][x][2] = b;
}
inline void icon(Img m, const char* s, int dx, int dy, float k) {
  if (strlen(s) < 256) s = ICON_NONE;
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
    int c = hx(s[y * 16 + x]);
    if (c) px(m, x + dx, y + dy, PAL[c][0] / 255.f * k, PAL[c][1] / 255.f * k, PAL[c][2] / 255.f * k);
  }
}
inline float h1(int i) { float v = sinf(i * 127.1f + 311.7f) * 43758.5453f; return v - floorf(v); }

inline void draw(Img m, const State& s, float t) {
  clear(m);
  switch (s.what) {
    case S_BOOT: case S_CHECK: {
      icon(m, s.icon, 0, 0, 0.75f + 0.25f * sinf(t * 3.f));
      float p = fmodf(t * 10.f, 22.f) - 3.f;       // looking: a light runs along the bottom
      if (s.what == S_CHECK) for (int x = 0; x < 16; x++) {
        float k = 1.f - fabsf(x - p) / 3.f;
        if (k > 0.f) px(m, x, 15, 0.1f * k, 0.6f * k, k);
      }
      break;
    }
    case S_INSTALL: {                               // the app comes in: dots rain down and the icon fills from below
      float top = 16.f - s.pct / 100.f * 16.f;
      icon(m, s.icon, 0, 0, 1.f);
      for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
        float k = y >= top ? 1.f : 0.07f;
        for (int c = 0; c < 3; c++) m[y][x][c] *= k;
      }
      for (int i = 0; i < 9; i++) {
        float sp = 9.f + 8.f * h1(i), life = 20.f / sp, u = t / life + h1(i + 40);
        int gen = (int)floorf(u);
        int x = (int)(h1(i * 31 + gen * 7) * 16.f), y = (int)((u - gen) * 20.f) - 2;
        if (y < top) { px(m, x, y, 0.25f, 0.8f, 1.f); px(m, x, y - 1, 0.03f, 0.2f, 0.35f); }
      }
      int ty = (int)top;
      if (ty >= 0 && ty < 16 && s.pct > 0) for (int x = 0; x < 16; x++) { float g = 0.35f + 0.3f * sinf(t * 9.f + x); px(m, x, ty, 0.1f, g, 0.7f); }
      break;
    }
    case S_SETUP: case S_JOIN: {                    // the WiFi sign: its bows light one after the other
      int step = (int)(t * (s.what == S_JOIN ? 5.f : 2.f)) % 4;
      for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
        int c = hx(ICON_WIFI[y * 16 + x]);
        if (!c) continue;
        int ring = y >= 11 ? 0 : y >= 8 ? 1 : y >= 5 && x > 2 && x < 13 ? 2 : 3;
        float k = ring <= step ? 1.f : 0.12f;
        px(m, x, y, (s.what == S_JOIN ? 1.f : 0.1f) * k, 0.65f * k, (s.what == S_JOIN ? 0.1f : 1.f) * k);
      }
      break;
    }
    case S_OK: {
      static const int8_t P[][2] = { {3,8},{4,9},{5,10},{6,11},{7,10},{8,9},{9,8},{10,7},{11,6},{12,5} };
      for (auto& p : P) { px(m, p[0], p[1], 0.1f, 1.f, 0.35f); px(m, p[0], p[1] - 1, 0.05f, 0.6f, 0.2f); }
      break;
    }
    case S_FAIL:
      for (int i = 0; i < 9; i++) for (int d = 0; d < 2; d++) {
        float k = 0.6f + 0.4f * sinf(t * 6.f);
        px(m, 3 + i + d, 3 + i, k, 0.05f, 0.1f); px(m, 12 - i - d + 0, 3 + i, k, 0.05f, 0.1f);
      }
      break;
    case S_MENU: {
      float e = s.slide * s.slide * (3.f - 2.f * s.slide);
      int off = (int)lroundf(e * 17.f) * s.dir;
      icon(m, s.icon, off, -1, 1.f);
      if (s.slide > 0.f) icon(m, s.prev, off - 17 * s.dir, -1, 1.f);
      for (int x = 0; x < 16; x++) m[15][x][0] = m[15][x][1] = m[15][x][2] = 0.f;
      int n = s.n > 16 ? 16 : s.n, gap = n <= 8 ? 2 : 1, x0 = (16 - (n - 1) * gap) / 2;
      for (int i = 0; i < n; i++) {
        bool on = i == s.sel;
        if (on && s.onBoard) px(m, x0 + i * gap, 15, 0.1f, 1.f, 0.35f);    // green: this one is on the board
        else if (on) px(m, x0 + i * gap, 15, 1.f, 1.f, 1.f);
        else px(m, x0 + i * gap, 15, 0.12f, 0.16f, 0.28f);
      }
      break;
    }
    case S_START: {                                 // the icon in a ring that opens to the dark
      icon(m, s.icon, 0, 0, 1.f);
      float r = t * 26.f;
      for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
        float d = sqrtf((x - 7.5f) * (x - 7.5f) + (y - 7.5f) * (y - 7.5f));
        if (d < r - 1.2f) px(m, x, y, 0, 0, 0);
        else if (d < r) px(m, x, y, 0.5f, 0.85f, 1.f);
      }
      break;
    }
  }
}
}  // namespace lf
