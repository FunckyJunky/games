#include "screen.h"
#include <stdio.h>
#include <string.h>
#include "gfx.h"
#include "battery.h"

using namespace gfx;

static const char* const DAYS[7] = {"SUNDAY", "MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY"};
static const char* const MONTHS[12] = {"JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE",
                                       "JULY", "AUGUST", "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER"};

static int weeksInYear(int y) {
  auto p = [](int y) { return (y + y / 4 - y / 100 + y / 400) % 7; };
  return (p(y) == 4 || p(y - 1) == 3) ? 53 : 52;
}

int isoWeek(int year, int yday, int wday) {
  int wd = (wday + 6) % 7;  // Monday = 0
  int w = (yday - wd + 10) / 7;
  if (w < 1) return weeksInYear(year - 1);
  if (w > weeksInYear(year)) return 1;
  return w;
}

int batteryPercent(float v) {  // Waveshare's own curve for the 18650: 3.00 V = 0 %, 4.12 V = 100 %
  if (v < 3.0f) return 0;
  if (v > 4.12f) return 100;
  return (int)((v - 3.0f) / 1.12f * 100.0f);
}

// window: columns 0-48, rows 1-14, shadow in column 49 and row 15
static const int WC0 = 0, WR0 = 1, WC1 = 48, WR1 = 14;
static const int BW = 14, BH = 16, GAP = 16;  // big digit blocks and the space between characters
static const int DIGIT_Y = TOP + 2 * 16 + 4;

static void bigTime(const ClockView& v) {
  char s[24];
  if (!v.valid) {
    snprintf(s, sizeof s, "--:--");
  } else {
    int h = v.hour;
    if (v.h12) { h %= 12; if (h == 0) h = 12; }
    if (v.h12) snprintf(s, sizeof s, "%d:%02d", h, v.min);  // 12-hour: no leading zero, centred
    else snprintf(s, sizeof s, "%02d:%02d", h, v.min);
  }
  const int n = (int)strlen(s);
  int total = 0;
  for (int i = 0; i < n; i++) total += bigWidth(s[i], BW) + (i ? GAP : 0);
  const int innerX = (WC0 + 1) * 8, innerW = (WC1 - WC0 - 1) * 8;
  const int x0 = innerX + (innerW - total) / 2;
  for (int pass = 0; pass < 2; pass++) {  // all shadows first, then the blocks on top
    int x = x0;
    for (int i = 0; i < n; i++) {
      char ch = s[i];
      if (ch == ':' && v.valid && !v.blinkOn) ch = ' ';
      bigChar(x, DIGIT_Y, ch, BW, BH, pass == 0, 6, 6);
      x += bigWidth(s[i], BW) + GAP;
    }
  }
}

static void secondsBar(const ClockView& v) {
  const int row = 10, c0 = 2, cells = 30;
  for (int i = 0; i < cells; i++) {
    uint8_t ch = 0xB0;
    if (v.valid) {
      int s2 = v.sec - i * 2;  // each cell is 2 seconds
      if (s2 >= 2) ch = 0xDB;
      else if (s2 == 1) ch = 0xDD;
    }
    cell(c0 + i, row, ch);
  }
  char s[16];
  if (v.valid) snprintf(s, sizeof s, "%02d SEC", v.sec);
  else snprintf(s, sizeof s, "-- SEC");
  text(c0 + cells + 2, row, s);
  if (v.valid && v.zone && *v.zone) textRight(WC1 - 2, row, v.zone);
}

static void dateLines(const ClockView& v) {
  char s[48];
  if (v.valid) {
    snprintf(s, sizeof s, "%s %02d %s %d", DAYS[v.wday % 7], v.mday, MONTHS[(v.mon + 11) % 12], v.year);
    text(2, 12, s);
    snprintf(s, sizeof s, "WEEK %02d", isoWeek(v.year, v.yday, v.wday));
    textRight(WC1 - 2, 12, s);
  } else {
    text(2, 12, "TIME NOT SET");
  }

  if (v.haveSensor) {
    snprintf(s, sizeof s, "ROOM %4.1f\xF8" "C  %2.0f%%", v.tempC, v.hum);
  } else {
    snprintf(s, sizeof s, "ROOM --.-\xF8" "C");
  }
  text(2, 13, s);

  // BAT ▐████░▌ 87%  (CHARGING / FULL on USB power)
  int last = WC1 - 2;
  if (battery::present()) {
    int pct = battery::percent();
    snprintf(s, sizeof s, " %3d%%", pct);
    int c = last - textLen(s) + 1;
    text(c, 13, s);
    c -= 7;
    const char* lab = battery::full() ? "FULL" : battery::charging() ? "CHARGING" : "BAT";
    text(c - textLen(lab) - 1, 13, lab);
    cell(c, 13, '[');
    int full = (pct + 10) / 20;  // 0-5 cells
    for (int i = 0; i < 5; i++) cell(c + 1 + i, 13, i < full ? 0xDB : 0xB0);
    cell(c + 6, 13, ']');
  } else {
    textRight(last, 13, "BAT --");
  }
}

static void infoWindow(const ClockView& v) {
  const int c0 = 7, r0 = 2, c1 = 42, r1 = 14;
  box(c0, r0, c1, r1, true, true);
  for (int r = r0 + 1; r < r1; r++)
    for (int c = c0 + 1; c < c1; c++) cell(c, r, ' ', true);
  boxShadow(c0, r0, c1, r1);
  textCenter(c0, c1, r0, " SYSTEM INFO ", true);

  const int lc = c0 + 2, vc = c0 + 12, maxv = c1 - vc - 1;
  char s[64];
  auto line = [&](int r, const char* label, const char* val) {
    text(lc, r, label, true);
    char t[40];
    snprintf(t, sizeof t, "%.*s", maxv, val);
    text(vc, r, t, true);
  };
  snprintf(s, sizeof s, "CLOCK.EXE %s", v.version);
  line(r0 + 2, "PROGRAM", s);
  line(r0 + 3, "TIME", v.timeSrc);
  line(r0 + 4, "ZONE", v.tz);
  line(r0 + 5, "WIFI", v.wifi);
  if (v.haveSensor) snprintf(s, sizeof s, "%.1f\xF8" "C  %.0f%%", v.tempC, v.hum);
  else snprintf(s, sizeof s, "NO SENSOR");
  line(r0 + 6, "ROOM", s);
  if (battery::present())
    snprintf(s, sizeof s, "%.2fV %d%% %s", battery::volts(), battery::percent(),
             battery::full() ? "FULL" : battery::charging() ? "CHARGING" : "IN USE");
  else
    snprintf(s, sizeof s, "NONE (USB POWER)");
  line(r0 + 7, "BATTERY", s);
  uint32_t u = v.uptimeS;
  snprintf(s, sizeof s, "%ud %02u:%02u:%02u", (unsigned)(u / 86400), (unsigned)(u / 3600 % 24),
           (unsigned)(u / 60 % 60), (unsigned)(u % 60));
  line(r0 + 8, "UP", s);
  line(r0 + 9, "BOARD", "ESP32-S3-RLCD-4.2");
  textCenter(c0, c1, r0 + 10, "NEW CODE: error.blue/rlcd", true);
  // the OK button, in normal colours inside the light window
  textCenter(c0, c1, r1 - 1, " OK ", false);
  int okc = c0 + ((c1 - c0 + 1) - 4) / 2;
  cell(okc - 1, r1 - 1, 0x10, true);
  cell(okc + 4, r1 - 1, 0x11, true);
}

void drawClock(const ClockView& v) {
  clear(false);

  // menu bar
  bar(0, true);
  text(1, 0, "\xF0 CLOCK.EXE", true);
  textRight(COLS - 2, 0, "ERROR-DOS", true);
  battery::drawRight((COLS - 2 - 9) * 8 - 9, TOP + 1, gfx::px, false, 2);  // dark on the light bar

  // the clock window
  box(WC0, WR0, WC1, WR1, true);
  boxShadow(WC0, WR0, WC1, WR1);
  text(WC0 + 2, WR0, "[\xFE]");
  textCenter(WC0, WC1, WR0, " TIME ");
  const char* mode = v.h12 ? (v.valid ? (v.hour < 12 ? "[AM]" : "[PM]") : "[12H]") : "[24H]";
  textRight(WC1 - 2, WR0, mode);

  bigTime(v);
  secondsBar(v);
  cell(WC0, 11, 0xC7);
  for (int c = WC0 + 1; c < WC1; c++) cell(c, 11, 0xC4);
  cell(WC1, 11, 0xB6);
  dateLines(v);

  // prompt
  char p[64];
  snprintf(p, sizeof p, "C:\\CLOCK>%s", v.prompt ? v.prompt : "");
  text(0, 16, p);
  if (v.blinkOn && !v.info) cursor(textLen(p), 16);

  // status bar
  bar(17, true);
  text(1, 17, "KEY=12/24H  HOLD KEY=PAPER  BOOT=INFO", true);
  char ver[12];
  snprintf(ver, sizeof ver, "v%s", v.version);
  textRight(COLS - 2, 17, ver, true);

  if (v.info) infoWindow(v);
}

void drawBoot(const char* const* lines, int n, bool cursorOn) {
  clear(false);
  int r = 0;
  for (int i = 0; i < n && r < ROWS; i++, r++) text(0, r, lines[i]);
  if (cursorOn && n > 0) cursor(textLen(lines[n - 1]), n - 1);
}
