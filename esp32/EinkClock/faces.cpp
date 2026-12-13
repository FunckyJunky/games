// faces.cpp: everything the clock draws (see faces.h). Screen: 250 x 122, landscape. All in the 8x8 PC font, white on
// black, like the boot screen: ERROR-DOS.
#include "faces.h"
#include <stdio.h>
#include <string.h>
#include "gfx.h"

using namespace g;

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

static void moon(float cx, float cy) {  // power save: a crescent, 9 px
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
    moon(x + 4, y + 4);
  }
  return x;
}

static const char* powerText(const ClockView& v) {
  static const char* const LV[3] = {"BATTERY LOW", "BATTERY MEDIUM", "BATTERY FULL"};
  if (v.usb) return v.charging ? "CHARGING (USB)" : "USB";
  return v.bat >= 0 && v.bat <= 2 ? LV[v.bat] : "BATTERY";
}

// ---------------------------------------------------------------- the clock

void drawFace(const ClockView& v) {
  clear(BG);
  line8(3, HEADER);
  line8(14, "C:\\>CLOCK.EXE");
  // the time, in the same font, big
  char t[8];
  if (v.h12) {
    snprintf(t, sizeof t, "%d:%02d", v.hour % 12 == 0 ? 12 : v.hour % 12, v.min);
    const char* ap = v.hour < 12 ? "AM" : "PM";
    const int s = 5, tw = text8W(t, s), aw = text8W(ap, 2), x = (W - tw - 6 - aw) / 2, y = 30;
    text8(x, y, t, s, FG);
    text8(x + tw + 6, y + 8 * s - 16, ap, 2, FG);
  } else {
    snprintf(t, sizeof t, "%02d:%02d", v.hour, v.min);
    const int s = 6;
    text8((W - text8W(t, s)) / 2, 26, t, s, FG);
  }
  dotted8(85, "POWER", powerText(v));
  battery(v, W - 3, 84);
  dotted8(96, "TIME", v.syncing ? "WIFI ..." : (v.timeSrc && *v.timeSrc ? v.timeSrc : "OK"));
  prompt(110, v.note);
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
