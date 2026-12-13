// Drawing helpers shared by views2.cpp and views3.cpp (each gets its own copy: all static).
#pragma once
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "battery.h"
#include "font.h"
#include "gfx.h"
#include "views.h"

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif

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

static const float DEG = 0.0174533f;
static inline float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static inline uint32_t hash2(int x, int y) {
  uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}
static inline float rnd01(int x, int y) { return (hash2(x, y) & 0xFFFF) / 65535.0f; }
static float prog(const Song& s) { return s.duration > 0 ? clamp01(s.elapsed / s.duration) : 0; }
static bool running(const Song& s) { return s.playing && !s.paused; }

static inline void dpx(int x, int y, float v) { px(x, y, dith(x, y, v)); }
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
static void textR(int xr, int y, const char* s, bool lit) { textSmall(xr - (int)strlen(s) * 8, y, s, lit); }

// UTF-8 -> plain upper-case ASCII for the 8x8 font (accents dropped)
static void ascii(const char* in, char* out, int cap) {
  int o = 0;
  const char* p = in;
  while (o < cap - 1) {
    uint32_t c = utf8Next(p);
    if (!c) break;
    char ch = '?';
    if (c < 0x80) ch = (char)c;
    else if (c >= 0xC0 && c <= 0xFF) ch = "AAAAAAACEEEEIIIIDNOOOOOXOUUUUYTSAAAAAAACEEEEIIIIDNOOOOO/OUUUUYTY"[c - 0xC0];
    else if (c >= 0x100 && c <= 0x17F) ch = "AAAAAACCCCCCCCDDDDEEEEEEEEEEGGGGGGGGHHHHIIIIIIIIIIJJJJKKKLLLLLLLLLLNNNNNNNNNOOOOOORRRRRRSSSSSSSSTTTTTTUUUUUUUUUUUUWWYYYZZZZZZS"[c - 0x100];
    else if (c == 0x2018 || c == 0x2019) ch = '\'';
    else if (c == 0x2013 || c == 0x2014) ch = '-';
    if (ch >= 'a' && ch <= 'z') ch -= 32;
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
static void songText(const Song& s, char* out, int cap) {
  char ti[120], ar[80];
  ascii(s.title[0] ? s.title : s.card, ti, sizeof ti);
  ascii(s.artist, ar, sizeof ar);
  out[0] = 0;
  strncat(out, ti, cap - 1);
  if (ar[0] && (int)strlen(out) + 3 < cap) { strcat(out, " - "); strncat(out, ar, cap - 1 - strlen(out)); }
}
static void cut(char* s, int maxChars) {
  if ((int)strlen(s) > maxChars && maxChars > 3) { s[maxChars - 3] = '.'; s[maxChars - 2] = '.'; s[maxChars - 1] = '.'; s[maxChars] = 0; }
}

// a drawn background kept between frames (it is redrawn when its key changes)
struct Bg {
  uint8_t* buf = nullptr;
  uint32_t key = 0xFFFFFFFF;
};
static bool bgRestore(Bg& b, uint32_t key) {
  if (!b.buf) b.buf = (uint8_t*)bigAlloc(sizeof fb);
  if (!b.buf || b.key != key) return false;
  memcpy(fb, b.buf, sizeof fb);
  return true;
}
static void bgStore(Bg& b, uint32_t key) {
  if (!b.buf) return;
  memcpy(b.buf, fb, sizeof fb);
  b.key = key;
}

// a spring with a little overshoot: pos follows target like a meter needle or a speaker cone
static void spring(float& pos, float& vel, float target, float dt, float k, float damp) {
  int steps = (int)(dt / 0.004f) + 1;
  float h = dt / steps;
  for (int i = 0; i < steps; i++) {
    vel += (k * (target - pos) - damp * vel) * h;
    pos += vel * h;
  }
}

// brushed metal: light streaks along x (v = mean grey)
static void brushed(int x0, int y0, int w, int h, float v, float streak) {
  for (int y = y0; y < y0 + h; y++) {
    float row = v + streak * (rnd01(7, y) - 0.5f);
    for (int x = x0; x < x0 + w; x++) dpx(x, y, row + 0.12f * (rnd01(x >> 3, y) - 0.5f));
  }
}


#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
