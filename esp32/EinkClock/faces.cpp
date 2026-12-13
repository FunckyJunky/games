// faces.cpp: everything the clock draws (see faces.h). Screen: 250 x 122, landscape.
// The clock face is black on white (Anton for the time, Inter for the rest); the menu, boot, info and message screens
// are ERROR-DOS: the 8x8 PC font, white on black.
#include "faces.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "fonts.h"
#include "gfx.h"

using namespace g;

static const float PI_F = 3.14159265f;

static int hourShown(const ClockView& v) {
  if (!v.h12) return v.hour;
  const int h = v.hour % 12;
  return h == 0 ? 12 : h;
}
static void fmtHM(const ClockView& v, char* b, int n) {
  if (v.h12) snprintf(b, n, "%d:%02d", hourShown(v), v.min);
  else snprintf(b, n, "%02d:%02d", v.hour, v.min);
}
static const char* ampm(const ClockView& v) { return v.hour < 12 ? "AM" : "PM"; }

static void tag(const char* s) {  // the little inverted message at the bottom left
  if (!s || !*s) return;
  const int w = text8W(s) + 6;
  fill(0, H - 11, w, 11, BLACK);
  text8(3, H - 9, s, 1, WHITE);
}

static void saveMoon(int cx, int cy) {  // power save: a crescent, 9 px
  fillCircle(cx, cy, 4.4f, BLACK);
  fillCircle(cx + 2.3f, cy - 1.6f, 3.7f, WHITE);
}
// the battery: a 19x9 body with a nub, 1-3 bars (low, medium, full), a bolt in front while charging, a moon in
// front of all that in power save. Drawn on a white patch so it reads over patterns.
static int batteryIcon(const ClockView& v, int rx, int y) {
  if (v.bat < 0) {
    if (!v.saving) return rx;
    fill(rx - 11, y - 1, 12, 11, WHITE);
    saveMoon(rx - 5, y + 4);
    return rx - 11;
  }
  const int bw = 19, bh = 9;
  const int x = rx - bw - 2;
  const int left0 = v.charging ? x - 8 : x;
  const int left = v.saving ? left0 - 11 : left0;
  fill(left - 1, y - 1, rx - left + 2, bh + 2, WHITE);
  if (v.saving) saveMoon(left + 4, y + 4);
  rect(x, y, bw, bh, BLACK);
  fill(x + bw, y + 2, 2, bh - 4, BLACK);
  const int bars = v.bat >= 2 ? 3 : v.bat == 1 ? 2 : 1;
  for (int i = 0; i < bars; i++) fill(x + 2 + i * 5, y + 2, 4, bh - 4, BLACK);
  if (v.bat == 0 && !v.charging) {  // low: an exclamation mark in the empty part
    vline(x + 12, y + 2, 3, BLACK);
    px(x + 12, y + 6, BLACK);
  }
  if (v.charging) {
    const float b[12] = {(float)left0 + 4, (float)y, (float)left0, (float)y + 5, (float)left0 + 3, (float)y + 5,
                         (float)left0 + 2, (float)y + 9, (float)left0 + 6, (float)y + 3.5f, (float)left0 + 3, (float)y + 3.5f};
    poly(b, 6, BLACK);
  }
  return left;
}


// ---------------------------------------------------------------- weather pictures

// WMO weather codes (Open-Meteo) -> a word list index
static int wxIndex(int c) {
  switch (c) {
    case 0: return 0;
    case 1: return 1;
    case 2: return 2;
    case 3: return 3;
    case 45: case 48: return 4;
    case 51: case 53: case 55: return 5;
    case 56: case 57: return 6;
    case 61: return 7;
    case 63: return 8;
    case 65: return 9;
    case 66: case 67: return 10;
    case 71: return 11;
    case 73: return 12;
    case 75: return 13;
    case 77: return 14;
    case 80: case 81: return 15;
    case 82: return 16;
    case 85: case 86: return 17;
    case 95: case 97: return 18;
    case 96: case 99: return 19;
    default: return 3;
  }
}
static int tRound(int t10) { return t10 >= 0 ? (t10 + 5) / 10 : -((-t10 + 5) / 10); }
static void tStr(int t10, char* b, int n) { snprintf(b, n, "%d°", tRound(t10)); }

// a cloud: three circles and a flat bottom. Is (x, y) inside it, grown by g px?
static bool inCloud(float x, float y, float cx, float cy, float w, float g) {
  const float c[3][3] = {{cx - 0.24f * w, cy + 0.06f * w, 0.20f * w}, {cx, cy - 0.08f * w, 0.28f * w}, {cx + 0.26f * w, cy + 0.07f * w, 0.19f * w}};
  for (const auto& k : c) {
    const float dx = x - k[0], dy = y - k[1], r = k[2] + g;
    if (r > 0 && dx * dx + dy * dy <= r * r) return true;
  }
  return x >= cx - 0.24f * w - g && x <= cx + 0.26f * w + g && y >= cy + 0.05f * w - g && y <= cy + 0.26f * w + g;
}
// mode 0: white inside, 1: grey inside, 2: black
static void cloud(float cx, float cy, float w, int mode) {
  const float t = fmaxf(1.3f, w * 0.075f);
  for (int y = (int)(cy - 0.4f * w) - 2; y <= (int)(cy + 0.3f * w) + 2; y++)
    for (int x = (int)(cx - 0.5f * w) - 2; x <= (int)(cx + 0.5f * w) + 2; x++) {
      if (!inCloud(x, y, cx, cy, w, 0)) continue;
      bool edge = mode == 2;
      for (int k = 0; k < 8 && !edge; k++) {  // an edge if anything within t is outside
        const float a = k * PI_F / 4;
        if (!inCloud(x + cosf(a) * t, y + sinf(a) * t, cx, cy, w, 0)) edge = true;
      }
      if (edge) { px(x, y, BLACK); continue; }
      if (mode == 1 && ((x ^ y) & 1) == 0) px(x, y, BLACK);
      else px(x, y, WHITE);
    }
}
static void sun(float cx, float cy, float s) {
  const float r = s * 0.2f, w = fmaxf(1.3f, s * 0.06f);
  if (s < 22) fillCircle(cx, cy, r, BLACK);
  else ring(cx, cy, r - w, r, BLACK);
  for (int i = 0; i < 8; i++) {
    const float a = i * PI_F / 4;
    thick(cx + sinf(a) * s * 0.3f, cy - cosf(a) * s * 0.3f, cx + sinf(a) * s * 0.42f, cy - cosf(a) * s * 0.42f, w, BLACK);
  }
}
static void moon(float cx, float cy, float s) {
  const float r = s * 0.3f;
  fillCircle(cx, cy, r, BLACK);
  fillCircle(cx + r * 0.55f, cy - r * 0.35f, r * 0.85f, WHITE);
}
static void sunOrMoon(float cx, float cy, float s, bool day) { if (day) sun(cx, cy, s); else moon(cx, cy, s); }

// the weather as a picture in an s x s box around (cx, cy)
static void weatherIcon(int code, bool day, float cx, float cy, float s) {
  const int k = wxIndex(code);
  const float lw = fmaxf(1.2f, s * 0.055f);
  if (k == 0) { sunOrMoon(cx, cy, s, day); return; }
  if (k == 1) { sunOrMoon(cx - s * 0.06f, cy - s * 0.06f, s * 0.95f, day); cloud(cx + s * 0.2f, cy + s * 0.2f, s * 0.5f, 0); return; }
  if (k == 2) { sunOrMoon(cx - s * 0.16f, cy - s * 0.14f, s * 0.75f, day); cloud(cx + s * 0.07f, cy + s * 0.1f, s * 0.82f, 0); return; }
  if (k == 3) { cloud(cx + s * 0.14f, cy - s * 0.1f, s * 0.68f, 1); cloud(cx - s * 0.06f, cy + s * 0.08f, s * 0.86f, 0); return; }
  if (k == 4) {  // fog: a cloud and lines
    cloud(cx, cy - s * 0.16f, s * 0.8f, 0);
    for (int i = 0; i < 3; i++) {
      const float y = cy + s * (0.16f + i * 0.12f), x0 = cx - s * (0.42f - i * 0.06f), x1 = cx + s * (0.38f - (i % 2) * 0.1f);
      thick(x0, y, x1, y, lw, BLACK);
    }
    return;
  }
  // something falls out of a cloud
  const bool showers = k >= 15 && k <= 17;
  if (showers) sunOrMoon(cx - s * 0.2f, cy - s * 0.2f, s * 0.65f, day);
  cloud(cx + (showers ? s * 0.06f : 0), cy - s * 0.12f, s * 0.9f, k >= 18 || k == 9 || k == 13 ? 1 : 0);
  const float top = cy + s * 0.2f, bot = cy + s * 0.46f;
  const bool snow = (k >= 11 && k <= 14) || k == 17, drizzle = k == 5 || k == 6;
  const bool freezing = k == 6 || k == 10;
  if (k >= 18) {  // a bolt
    const float b[12] = {cx + s * 0.04f, top - s * 0.02f, cx - s * 0.12f, top + s * 0.16f, cx - s * 0.01f, top + s * 0.16f,
                         cx - s * 0.08f, bot + s * 0.04f, cx + s * 0.14f, top + s * 0.09f, cx + s * 0.02f, top + s * 0.09f};
    poly(b, 6, BLACK);
    return;
  }
  const int n = (k == 9 || k == 13 || k == 16) ? 4 : 3;
  for (int i = 0; i < n; i++) {
    const float x = cx - s * 0.24f + i * s * 0.48f / (n - 1);
    if (snow) {
      const float yy = (top + bot) / 2 + ((i & 1) ? s * 0.06f : -s * 0.04f), r = s * 0.075f;
      for (int a = 0; a < 3; a++) {
        const float an = a * PI_F / 3;
        thick(x - cosf(an) * r, yy - sinf(an) * r, x + cosf(an) * r, yy + sinf(an) * r, fmaxf(1, lw * 0.8f), BLACK, false);
      }
    } else if (drizzle) {
      fillCircle(x, top + s * 0.06f, lw * 0.8f, BLACK);
      fillCircle(x - s * 0.05f, bot - s * 0.02f, lw * 0.8f, BLACK);
    } else {
      thick(x + s * 0.05f, top, x - s * 0.05f, bot, lw, BLACK);
    }
  }
  if (freezing) hline((int)(cx - s * 0.32f), (int)(bot + s * 0.04f), (int)(s * 0.64f), BLACK);
}

static void noWeather(int cx, int y) {
  textC(F_B10, cx, y, "NO WEATHER YET");
  textC(F_S6, cx, y + 12, "WiFi: error.blue/eink");
}

// ---------------------------------------------------------------- the clock: NEXT HOURS

static const GFXfont* fits(const char* s, int maxW, const GFXfont* a, const GFXfont* b) { return textW(a, s) <= maxW ? a : b; }
static void hourLabel(const ClockView& v, int h, char* b, int n) {  // "15:00" or "3 PM"
  if (v.h12) snprintf(b, n, "%d %s", h % 12 == 0 ? 12 : h % 12, h < 12 ? "AM" : "PM");
  else snprintf(b, n, "%02d:00", h);
}
// the time, centred in [x0, x1], with AM/PM small beside it (top or baseline) when there's room, else under its right end
static int bigTime(const ClockView& v, const GFXfont* f, int x0, int x1, int base, int ink = BLACK, bool apTop = true) {
  char t[8];
  fmtHM(v, t, sizeof t);
  const int tw = textW(f, t), cx = (x0 + x1) / 2;
  if (!v.h12) { textC(f, cx, base, t, ink); return tw; }
  const int aw = textW(F_B10, "PM") + 3;
  if (tw + aw <= x1 - x0) {
    const int tx = cx - (tw + aw) / 2;
    text(f, tx, base, t, ink);
    text(F_B10, tx + tw + 3, apTop ? base - capH(f) + capH(F_B10) : base, ampm(v), ink);
  } else {
    textC(f, cx, base, t, ink);
    textR(F_B10, cx + tw / 2, base + 13, ampm(v), ink);
  }
  return tw;
}

// the time big, under it the weather now and in 3, 6 and 9 hours: sky and temperature
void drawFace(const ClockView& v) {
  const WeatherView& w = v.wx;
  char buf[48];
  clear(WHITE);
  batteryIcon(v, W - 2, 2);
  bigTime(v, F_FLIP, 0, W, 72, BLACK, false);
  const int y0 = 80;
  hline(0, y0, W, BLACK);
  if (!w.valid || w.nHours < 10) {
    noWeather(W / 2, 99);
  } else {
    for (int k = 0; k < 4; k++) {
      const int i = k * 3, x0 = k * W / 4, cw = W / 4;
      if (k) dotted(x0, y0 + 4, x0, H - 3, 2, BLACK);
      if (k == 0) {
        const int lw = textW(F_S6, "NOW") + 6;
        fill(x0 + cw / 2 - lw / 2, y0 + 2, lw, 9, BLACK);
        textC(F_S6, x0 + cw / 2, y0 + 9, "NOW", WHITE);
      } else {
        hourLabel(v, w.hHour[i], buf, sizeof buf);
        textC(F_S6, x0 + cw / 2, y0 + 9, buf);
      }
      weatherIcon(w.hCode[i], w.hDay[i], x0 + 17, y0 + 26, 25);
      tStr(k == 0 ? w.temp10 : w.hTemp10[i], buf, sizeof buf);
      text(fits(buf, cw - 32, F_H18, F_B13), x0 + 31, y0 + 33, buf);  // (two digits or a minus: the smaller font)
    }
  }
  setPattern(SOLID);
  tag(v.note);
}

// ---------------------------------------------------------------- ERROR-DOS screens (white on black)

static const int BG = BLACK, FG = WHITE;
static const char* const HEADER = "ERROR-BIOS 1.1  (C) error.blue";

static void line8(int y, const char* s, int ink = FG) { text8(3, y, s, 1, ink); }

// "KEY ...... value": dots out to column 11, like the boot screen
static void dotted8(int y, const char* key, const char* val) {
  char b[48];
  int n = snprintf(b, sizeof b, "%s ", key);
  while (n < 11 && n < (int)sizeof b - 1) b[n++] = '.';
  b[n] = 0;
  snprintf(b + n, sizeof b - n, " %s", val);
  b[30] = 0;  // 30 characters fit across
  line8(y, b);
}

// the prompt with a block cursor, or a message after it
static void prompt(int y, const char* msg) {
  char b[48];
  snprintf(b, sizeof b, "C:\\>%s", msg && *msg ? msg : "");
  b[30] = 0;
  line8(y, b);
  if (!msg || !*msg) fill(3 + 8 * 4 + 1, y, 6, 8, FG);
}

static void dosMoon(float cx, float cy) {  // power save: a crescent, 9 px
  fillCircle(cx, cy, 4.4f, FG);
  fillCircle(cx + 2.3f, cy - 1.6f, 3.7f, BG);
}

// the battery in white on black: a 19x9 body with a nub, 1-3 bars (low, medium, full), a bolt in front while charging,
// a moon in front of that in power save. Right edge at rx, top at y; returns the left edge.
static int battery(const ClockView& v, int rx, int y) {
  int x = rx;
  if (v.bat >= 0) {
    const int bw = 19, bh = 9;
    x = rx - 2 - bw;
    rect(x, y, bw, bh, FG);
    fill(x + bw, y + 3, 2, 3, FG);
    for (int i = 0; i <= v.bat && i < 3; i++) fill(x + 2 + i * 5, y + 2, 4, bh - 4, FG);
    if (v.bat == 0 && !v.charging) { vline(x + 12, y + 2, 3, FG); px(x + 12, y + 6, FG); }  // low: "!"
    if (v.charging) {
      x -= 8;
      const float b[12] = {(float)x + 4, (float)y, (float)x, (float)y + 5, (float)x + 3, (float)y + 5,
                           (float)x + 2, (float)y + 9, (float)x + 6, (float)y + 3.5f, (float)x + 3, (float)y + 3.5f};
      poly(b, 6, FG);
    }
  }
  if (v.saving) {
    x -= 11;
    dosMoon(x + 4, y + 4);
  }
  return x;
}

void drawNotSet(const ClockView& v) {
  clear(BG);
  line8(3, HEADER);
  line8(14, "C:\\>CLOCK.EXE");
  text8((W - text8W("--:--", 5)) / 2, 28, "--:--", 5, FG);
  line8(77, "TIME NOT SET");
  battery(v, W - 3, 76);
  if (v.syncing && v.wifi && *v.wifi) {
    char b[48];
    snprintf(b, sizeof b, "WIFI ...... %s", v.wifi);
    b[30] = 0;
    line8(88, b);
  } else {
    line8(88, "USB: error.blue/eink SET TIME");
  }
  line8(99, "OR PRESS THE DIAL: SET TIME");
  prompt(111, v.note);
}

void drawEmpty(const ClockView& v) {
  clear(BG);
  line8(3, HEADER);
  line8(14, "C:\\>CLOCK.EXE");
  text8((W - text8W("BATTERY", 3)) / 2, 30, "BATTERY", 3, FG);
  text8((W - text8W("EMPTY", 3)) / 2, 58, "EMPTY", 3, FG);
  line8(90, "CHARGE IT, THEN PRESS A");
  line8(100, "BUTTON (OR THE RESET KEY)");
  prompt(112, v.note);
}

// ---------------------------------------------------------------- menu, boot, info

void drawMenu(const MenuView& m) {
  clear(BG);
  fill(0, 0, W, 11, FG);
  text8(3, 2, m.title, 1, BG);
  char pos[24];
  snprintf(pos, sizeof pos, "%d/%d", m.sel + 1, m.n);
  text8(W - 3 - text8W(pos), 2, pos, 1, BG);
  const int rows = 7, lh = 14, y0 = 13;
  for (int i = 0; i < rows && m.top + i < m.n; i++) {
    const int k = m.top + i, y = y0 + i * lh;
    const bool sel = k == m.sel;
    if (sel) fill(0, y, W - 6, lh - 1, FG);
    const int ink = sel ? BG : FG;
    text8(4, y + 3, m.item[k].label, 1, ink);
    char val[24];
    snprintf(val, sizeof val, "%s", m.item[k].value);
    val[16] = 0;
    if (val[0]) {
      const int vw = text8W(val);
      if (sel && m.editing) {  // being changed: the value inverted again
        fill(W - 12 - vw - 3, y + 1, vw + 6, lh - 3, BG);
        text8(W - 12 - vw, y + 3, val, 1, FG);
      } else {
        text8(W - 12 - vw, y + 3, val, 1, ink);
      }
    }
  }
  if (m.n > rows) {  // scroll bar
    const int th = (rows * lh) * rows / m.n, ty = y0 + (rows * lh - th) * m.top / (m.n - rows);
    vline(W - 3, y0, rows * lh, FG);
    fill(W - 5, ty, 5, th, FG);
  }
  hline(0, H - 11, W, FG);
  text8(3, H - 9, m.hint ? m.hint : "", 1, FG);
}

void drawBoot(const BootView& b) {
  clear(BG);
  for (int i = 0; i < b.n && i < 10; i++) text8(3, 4 + i * 11, b.lines[i], 1, FG);
}

void drawInfo(const char* title, const char* const* keys, const char* const* vals, int n, const char* foot) {
  clear(BG);
  fill(0, 0, W, 11, FG);
  text8(3, 2, title, 1, BG);
  for (int i = 0; i < n && i < 8; i++) {
    const int y = 15 + i * 11;
    char k[12], v[24];
    snprintf(k, sizeof k, "%s", keys[i]);
    snprintf(v, sizeof v, "%s", vals[i]);
    v[19] = 0;  // 19 characters after the key
    text8(3, y, k, 1, FG);
    text8(3 + 8 * 11, y, v, 1, FG);
  }
  hline(0, H - 11, W, FG);
  text8(3, H - 9, foot ? foot : "", 1, FG);
}
