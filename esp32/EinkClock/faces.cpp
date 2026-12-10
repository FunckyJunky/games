// faces.cpp: the clock faces (see faces.h). Screen: 250 x 122, landscape. Every face draws the whole screen.
#include "faces.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "fonts.h"
#include "gfx.h"

using namespace g;

static const float PI_F = 3.14159265f;

// ---------------------------------------------------------------- names

static const char* const STYLE_NAMES[NSTYLES] = {
  "BIG", "ERROR-DOS", "CLASSIC", "ANALOG", "BAUHAUS", "FLIP", "SEGMENT", "DOT MATRIX", "NIXIE", "WORDS",
  "LETTER GRID", "BINARY", "ROMAN", "SERIF", "POSTER", "CALENDAR", "PROGRESS", "RINGS", "24 HOUR", "WORLD",
  "GEEK", "DOTS", "WEATHER", "FORECAST", "DAY GRAPH", "WEATHER DIAL", "DOS WEATHER", "BIG + WEATHER",
  "SKYLINE", "HORIZON", "ENSO", "WEATHER TYPE", "TOPO", "HALFTONE",
};
const char* styleName(int s) { return s >= 0 && s < NSTYLES ? STYLE_NAMES[s] : "?"; }

static const char* const DAYS[NLANGS][7] = {
  {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"},
  {"zondag", "maandag", "dinsdag", "woensdag", "donderdag", "vrijdag", "zaterdag"},
  {"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"},
};
static const char* const DAYS_SHORT[NLANGS][7] = {
  {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"},
  {"ZO", "MA", "DI", "WO", "DO", "VR", "ZA"},
  {"SO", "MO", "DI", "MI", "DO", "FR", "SA"},
};
static const char* const DAYS_2[NLANGS][7] = {
  {"SU", "MO", "TU", "WE", "TH", "FR", "SA"},
  {"ZO", "MA", "DI", "WO", "DO", "VR", "ZA"},
  {"SO", "MO", "DI", "MI", "DO", "FR", "SA"},
};
static const char* const MONTHS[NLANGS][12] = {
  {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"},
  {"januari", "februari", "maart", "april", "mei", "juni", "juli", "augustus", "september", "oktober", "november", "december"},
  {"Januar", "Februar", "März", "April", "Mai", "Juni", "Juli", "August", "September", "Oktober", "November", "Dezember"},
};
static const char* const MONTHS_SHORT[NLANGS][12] = {
  {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"},
  {"JAN", "FEB", "MRT", "APR", "MEI", "JUN", "JUL", "AUG", "SEP", "OKT", "NOV", "DEC"},
  {"JAN", "FEB", "MÄR", "APR", "MAI", "JUN", "JUL", "AUG", "SEP", "OKT", "NOV", "DEZ"},
};
// little labels in the three languages
enum { L_WEEK, L_DAY, L_HOUR, L_MONTH, L_YEAR, L_SUNRISE, L_SUNSET, L_DAYLIGHT, L_HOURS, L_MINUTES, L_HERE, L_NOTSET,
       L_FEELS, L_RAIN, L_WIND, L_TODAY, L_TOMORROW, L_NOW, L_NOWX, L_NOWX2, L_HUM, NLABELS };
static const char* const LABELS[NLANGS][NLABELS] = {
  {"WEEK", "DAY", "HOUR", "MONTH", "YEAR", "SUNRISE", "SUNSET", "DAYLIGHT", "HOURS", "MINUTES", "HERE", "TIME NOT SET",
   "FEELS", "RAIN", "WIND", "TODAY", "TOMORROW", "NOW", "NO WEATHER YET", "WiFi: error.blue/eink", "HUM"},
  {"WEEK", "DAG", "UUR", "MAAND", "JAAR", "OP", "ONDER", "DAGLICHT", "UREN", "MINUTEN", "HIER", "TIJD NIET INGESTELD",
   "GEVOEL", "REGEN", "WIND", "VANDAAG", "MORGEN", "NU", "NOG GEEN WEER", "WiFi: error.blue/eink", "VOCHT"},
  {"WOCHE", "TAG", "STUNDE", "MONAT", "JAHR", "AUFGANG", "UNTERGANG", "TAGESLICHT", "STUNDEN", "MINUTEN", "HIER", "ZEIT NICHT GESTELLT",
   "GEFÜHLT", "REGEN", "WIND", "HEUTE", "MORGEN", "JETZT", "NOCH KEIN WETTER", "WLAN: error.blue/eink", "FEUCHTE"},
};
static int L(const ClockView& v) { return v.lang >= 0 && v.lang < NLANGS ? v.lang : 0; }
const char* dayName(int lang, int wday) { return DAYS[lang][wday % 7]; }
const char* monName(int lang, int mon) { return MONTHS[lang][(mon + 11) % 12]; }

// upper-case copy (ASCII and ä ö ü)
static void upper(char* dst, const char* src, int n) {
  int i = 0;
  for (; *src && i < n - 1; src++) {
    unsigned char c = (unsigned char)*src;
    if (c >= 'a' && c <= 'z') c -= 32;
    if (c == 0xA4 || c == 0xB6 || c == 0xBC) {  // second byte of ä ö ü
      if (i > 0 && (unsigned char)dst[i - 1] == 0xC3) c -= 0x20;
    }
    dst[i++] = (char)c;
  }
  dst[i] = 0;
}

static int hourShown(const ClockView& v) {
  if (!v.h12) return v.hour;
  int h = v.hour % 12;
  return h == 0 ? 12 : h;
}
static void fmtHM(const ClockView& v, char* b, int n) {
  if (v.h12) snprintf(b, n, "%d:%02d", hourShown(v), v.min);
  else snprintf(b, n, "%02d:%02d", v.hour, v.min);
}
static const char* ampm(const ClockView& v) { return v.hour < 12 ? "AM" : "PM"; }

static void dateLong(const ClockView& v, char* b, int n, bool withDay, bool withYear) {
  const int l = L(v);
  char d[16] = "";
  if (withDay) snprintf(d, sizeof d, "%s%s ", DAYS[l][v.wday], l == LANG_DE ? "," : "");
  if (l == LANG_EN) snprintf(b, n, "%s%d %s%s%d", d, v.mday, MONTHS[l][v.mon - 1], withYear ? " " : "", withYear ? v.year : 0);
  else if (l == LANG_NL) snprintf(b, n, "%s%d %s%s%d", d, v.mday, MONTHS[l][v.mon - 1], withYear ? " " : "", withYear ? v.year : 0);
  else snprintf(b, n, "%s%d. %s%s%d", d, v.mday, MONTHS[l][v.mon - 1], withYear ? " " : "", withYear ? v.year : 0);
  if (!withYear) {  // drop the trailing 0
    int k = (int)strlen(b);
    if (k && b[k - 1] == '0') b[k - 1] = 0;
  }
}

static int daysInMonth(int y, int m) {
  static const int D[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
  return D[(m + 11) % 12];
}
static int daysInYear(int y) { return ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0) ? 366 : 365; }

// 0 = Monday .. 6 = Sunday
static int weekdayOf(int y, int m, int d) {
  static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (m < 3) y -= 1;
  int w = (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;  // 0 = Sunday
  return (w + 6) % 7;
}

int isoWeek(int year, int mon, int mday) {
  int yday = mday - 1;
  for (int m = 1; m < mon; m++) yday += daysInMonth(year, m);
  int wd = weekdayOf(year, mon, mday);  // 0 = Monday
  int wk = (yday - wd + 10) / 7;
  if (wk < 1) {
    int py = year - 1;
    return isoWeek(py, 12, 31);
  }
  if (wk == 53) {
    int jan1 = weekdayOf(year, 1, 1);
    bool has53 = jan1 == 3 || (jan1 == 2 && daysInYear(year) == 366);
    if (!has53) return 1;
  }
  return wk;
}

bool sunTimes(int year, int yday, float lat, float lon, int utcOffMin, int& riseMin, int& setMin) {
  const float gam = 2 * PI_F / daysInYear(year) * yday;
  const float eqt = 229.18f * (0.000075f + 0.001868f * cosf(gam) - 0.032077f * sinf(gam) - 0.014615f * cosf(2 * gam) - 0.040849f * sinf(2 * gam));
  const float decl = 0.006918f - 0.399912f * cosf(gam) + 0.070257f * sinf(gam) - 0.006758f * cosf(2 * gam) + 0.000907f * sinf(2 * gam) -
                     0.002697f * cosf(3 * gam) + 0.00148f * sinf(3 * gam);
  const float la = lat * PI_F / 180;
  float c = cosf(90.833f * PI_F / 180) / (cosf(la) * cosf(decl)) - tanf(la) * tanf(decl);
  if (c > 1 || c < -1) return false;  // polar day / night
  const float ha = acosf(c) * 180 / PI_F;
  riseMin = (int)lroundf(720 - 4 * (lon + ha) - eqt) + utcOffMin;
  setMin = (int)lroundf(720 - 4 * (lon - ha) - eqt) + utcOffMin;
  riseMin = (riseMin % 1440 + 1440) % 1440;
  setMin = (setMin % 1440 + 1440) % 1440;
  return true;
}

// 0 = new moon, 0.5 = full
static float moonPhase(long long utc) {
  double days = utc / 86400.0 - 10962.7597;  // a new moon: 2000-01-06 18:14 UTC
  double p = fmod(days / 29.530588853, 1.0);
  if (p < 0) p += 1;
  return (float)p;
}

static void drawMoon(int cx, int cy, int r, float p) {
  const float k = cosf(2 * PI_F * p);
  for (int dy = -r; dy <= r; dy++) {
    float rr = sqrtf((float)(r * r - dy * dy));
    for (int dx = -r; dx <= r; dx++) {
      if (dx * dx + dy * dy > r * r) continue;
      bool lit = p < 0.5f ? dx > rr * k : dx < -rr * k;
      if (!lit) px(cx + dx, cy + dy, BLACK);
    }
  }
  circle(cx, cy, r, BLACK);
}

// the ERROR-DOS menu bar: ≡ and a title on the left, something on the right
static void titleBar(const char* left, const char* right) {
  fill(0, 0, W, 11, BLACK);
  for (int i = 0; i < 3; i++) hline(3, 3 + i * 2, 7, WHITE);
  text8(14, 2, left, 1, WHITE);
  if (right) text8(W - 3 - text8W(right), 2, right, 1, WHITE);
}

static void tag(const char* s) {  // the little inverted tag at the bottom left (style name etc.)
  if (!s || !*s) return;
  const int w = text8W(s) + 6;
  fill(0, H - 11, w, 11, BLACK);
  text8(3, H - 9, s, 1, WHITE);
}

// the battery: a 19x9 body with a nub, 1-3 bars (low, medium, full), a bolt in front while charging.
// Drawn on a white patch so it reads over patterns.
int batteryIcon(const ClockView& v, int rx, int y) {
  if (v.bat < 0) return rx;
  const int bw = 19, bh = 9;
  const int x = rx - bw - 2;
  const int left = v.charging ? x - 8 : x;
  fill(left - 1, y - 1, rx - left + 2, bh + 2, WHITE);
  rect(x, y, bw, bh, BLACK);
  fill(x + bw, y + 2, 2, bh - 4, BLACK);
  const int bars = v.bat >= 2 ? 3 : v.bat == 1 ? 2 : 1;
  for (int i = 0; i < bars; i++) fill(x + 2 + i * 5, y + 2, 4, bh - 4, BLACK);
  if (v.bat == 0 && !v.charging) {  // low: an exclamation mark in the empty part
    vline(x + 12, y + 2, 3, BLACK);
    px(x + 12, y + 6, BLACK);
  }
  if (v.charging) {
    const float b[12] = {(float)left + 4, (float)y, (float)left, (float)y + 5, (float)left + 3, (float)y + 5,
                         (float)left + 2, (float)y + 9, (float)left + 6, (float)y + 3.5f, (float)left + 3, (float)y + 3.5f};
    poly(b, 6, BLACK);
  }
  return left;
}
static void batTR(const ClockView& v) { batteryIcon(v, W - 2, 1); }

// ---------------------------------------------------------------- 1 BIG

static void faceBig(const ClockView& v) {
  char t[8], top[40], d[24];
  fmtHM(v, t, sizeof t);
  upper(d, DAYS[L(v)][v.wday], sizeof d);
  snprintf(top, sizeof top, "%s  %d %s", d, v.mday, MONTHS_SHORT[L(v)][v.mon - 1]);
  const int tw = textW(F_HUGE, t);
  int x = (W - tw) / 2;
  text(F_HUGE, x, H - 3, t);
  textC(F_B10, W / 2, 13, top);
  if (v.h12) text(F_B10, 4, 13, ampm(v));
  batTR(v);
}

// ---------------------------------------------------------------- 2 ERROR-DOS

static void faceDos(const ClockView& v) {
  titleBar("CLOCK.EXE", "ERROR-DOS");
  text8(2, 15, "C:\\>TIME", 1, BLACK);

  char t[8];
  if (v.h12) snprintf(t, sizeof t, "%2d:%02d", hourShown(v), v.min);
  else snprintf(t, sizeof t, "%02d:%02d", v.hour, v.min);
  const int bw = 7, bh = 8, gap = 0, sp = 8;
  int w = 0;
  for (const char* p = t; *p; p++) w += blockW(*p, bw, gap) + (p[1] ? sp : 0);
  int x = (W - w) / 2, y = 28;
  for (const char* p = t; *p; p++) {  // drop shadow first, then the digits
    setPattern(QUARTER);
    blockChar(x + 4, y + 4, *p, bw, bh, gap, BLACK);
    setPattern(SOLID);
    x += blockW(*p, bw, gap) + sp;
  }
  x = (W - w) / 2;
  for (const char* p = t; *p; p++) {
    // clear the shadow under the digit's own blocks so the digit stays crisp
    blockChar(x, y, *p, bw, bh, gap, BLACK);
    x += blockW(*p, bw, gap) + sp;
  }
  char d[48];
  snprintf(d, sizeof d, "C:\\>DATE %s %02d-%02d-%04d", DAYS_SHORT[0][v.wday], v.mday, v.mon, v.year);
  if (L(v) != LANG_EN) {
    char ds[8];
    upper(ds, DAYS_SHORT[L(v)][v.wday], sizeof ds);
    snprintf(d, sizeof d, "C:\\>DATE %s %02d.%02d.%04d", ds, v.mday, v.mon, v.year);
  }
  text8(2, 96, d, 1, BLACK);
  text8(2, 108, "C:\\>", 1, BLACK);
  fill(2 + 4 * 8, 108 + 6, 7, 2, BLACK);
  batteryIcon(v, W - 3, 108);
  if (v.h12) text8(W - 3 - 16, 15, ampm(v), 1, BLACK);
}

// ---------------------------------------------------------------- 3 CLASSIC

static void faceClassic(const ClockView& v) {
  char t[8], buf[48];
  fmtHM(v, t, sizeof t);
  textC(F_NUM56, W / 2 - (v.h12 ? 10 : 0), 62, t);
  if (v.h12) text(F_B10, W / 2 + textW(F_NUM56, t) / 2 - 6, 62, ampm(v));
  hline(8, 72, W - 16, BLACK);
  hline(8, 73, W - 16, BLACK);
  dateLong(v, buf, sizeof buf, true, false);
  char ub[48];
  upper(ub, buf, sizeof ub);
  textC(textW(F_H18, ub) <= W - 16 ? F_H18 : F_B13, W / 2, 96, ub);
  snprintf(buf, sizeof buf, "%s %d", LABELS[L(v)][L_WEEK], isoWeek(v.year, v.mon, v.mday));
  text(F_M8, 8, 114, buf);
  snprintf(buf, sizeof buf, "%s %d/%d", LABELS[L(v)][L_DAY], v.yday + 1, daysInYear(v.year));
  textC(F_M8, W / 2, 114, buf);
  drawMoon(W - 13, 110, 5, moonPhase(v.utc));
  if (v.bat >= 0) batteryIcon(v, W - 22, 106);
  else { snprintf(buf, sizeof buf, "%d", v.year); textR(F_M8, W - 22, 114, buf); }
}

// ---------------------------------------------------------------- 4 ANALOG

static void hand(float cx, float cy, float angDeg, float len, float back, float w, int ink) {
  const float a = angDeg * PI_F / 180;
  const float sx = sinf(a), cy_ = -cosf(a);
  thick(cx - sx * back, cy - cy_ * back, cx + sx * len, cy + cy_ * len, w, ink);
}

static void dial(float cx, float cy, float r, bool numbers) {
  for (int i = 0; i < 60; i++) {
    const float a = i * 6 * PI_F / 180, s = sinf(a), c = -cosf(a);
    if (i % 5 == 0) thick(cx + s * (r - 9), cy + c * (r - 9), cx + s * (r - 1), cy + c * (r - 1), i % 15 == 0 ? 4 : 2.6f, BLACK, false);
    else line((int)lroundf(cx + s * (r - 4)), (int)lroundf(cy + c * (r - 4)), (int)lroundf(cx + s * (r - 1)), (int)lroundf(cy + c * (r - 1)), BLACK);
  }
  if (numbers) {
    const char* nums[4] = {"12", "3", "6", "9"};
    for (int i = 0; i < 4; i++) {
      const float a = i * 90 * PI_F / 180;
      const int x = (int)lroundf(cx + sinf(a) * (r - 18)), y = (int)lroundf(cy - cosf(a) * (r - 18));
      textC(F_B10, x, y + capH(F_B10) / 2, nums[i]);
    }
  }
}

static void faceAnalog(const ClockView& v) {
  const float cx = 61, cy = 61, r = 58;
  circle((int)cx, (int)cy, (int)r + 1, BLACK);
  dial(cx, cy, r, true);
  const float ma = v.min * 6.0f, ha = (v.hour % 12) * 30.0f + v.min * 0.5f;
  hand(cx, cy, ha, 30, 6, 5.5f, BLACK);
  hand(cx, cy, ma, 46, 8, 3.2f, BLACK);
  fillCircle(cx, cy, 4.5f, BLACK);
  fillCircle(cx, cy, 1.6f, WHITE);

  const int rx = 188;
  char buf[32], ub[32];
  batTR(v);
  upper(ub, DAYS[L(v)][v.wday], sizeof ub);
  textC(F_B13, rx, 26, ub);
  snprintf(buf, sizeof buf, "%d", v.mday);
  textC(F_NUM40, rx, 74, buf);
  upper(ub, MONTHS[L(v)][v.mon - 1], sizeof ub);
  snprintf(buf, sizeof buf, "%s %d", ub, v.year);
  textC(F_B10, rx, 92, buf);
  char t[12];
  fmtHM(v, t, sizeof t);
  if (v.h12) { strcat(t, " "); strcat(t, ampm(v)); }
  const int tw = textW(F_B13, t) + 14;
  roundRect(rx - tw / 2, 100, tw, 19, 4, BLACK, 2);
  textC(F_B13, rx, 115, t);
}

// ---------------------------------------------------------------- 5 BAUHAUS

static void faceBauhaus(const ClockView& v) {
  const float cx = 64, cy = 61, r = 57;
  fillCircle(cx, cy, r, BLACK);
  for (int i = 0; i < 12; i++) {
    const float a = i * 30 * PI_F / 180;
    if (i % 3 == 0) thick(cx + sinf(a) * (r - 12), cy - cosf(a) * (r - 12), cx + sinf(a) * (r - 4), cy - cosf(a) * (r - 4), 5, WHITE, false);
    else fillCircle(cx + sinf(a) * (r - 7), cy - cosf(a) * (r - 7), 2, WHITE);
  }
  const float ma = v.min * 6.0f, ha = (v.hour % 12) * 30.0f + v.min * 0.5f;
  hand(cx, cy, ha, 31, 0, 8, WHITE);
  hand(cx, cy, ma, 47, 0, 4, WHITE);
  fillCircle(cx, cy, 6, WHITE);
  fillCircle(cx, cy, 2.5f, BLACK);

  char buf[16], ub[16];
  const int x = 182;
  upper(ub, DAYS_SHORT[L(v)][v.wday], sizeof ub);
  textC(F_H24, x, 32, ub);
  snprintf(buf, sizeof buf, "%d", v.mday);
  textC(F_POSTER2, x, 78, buf);
  upper(ub, MONTHS_SHORT[L(v)][v.mon - 1], sizeof ub);
  textC(F_H24, x, 114, ub);
  batTR(v);
  snprintf(buf, sizeof buf, "%d", v.year);
  // vertical year on the far right
  for (int i = 0; buf[i]; i++) {
    char c[2] = {buf[i], 0};
    textC(F_B10, W - 9, 34 + i * 14, c);
  }
}

// ---------------------------------------------------------------- 6 FLIP

static void flipCard(int x, int y, int w, int h, char ch) {
  fillRound(x, y, w, h, 6, BLACK);
  char s[2] = {ch, 0};
  const int ch_ = capH(F_FLIP);
  textC(F_FLIP, x + w / 2, y + (h + ch_) / 2, s, WHITE);
  const int my = y + h / 2;
  hline(x, my - 1, w, WHITE);
  hline(x, my, w, WHITE);
  fill(x - 1, my - 4, 3, 8, WHITE);  // hinges
  fill(x + w - 2, my - 4, 3, 8, WHITE);
  fill(x, my - 3, 2, 6, BLACK);
  fill(x + w - 2, my - 3, 2, 6, BLACK);
  // a fine shadow under the top flap
  setPattern(HALF);
  hline(x + 3, my + 1, w - 6, WHITE);
  setPattern(SOLID);
}

static void faceFlip(const ClockView& v) {
  char t[8];
  if (v.h12) snprintf(t, sizeof t, "%2d%02d", hourShown(v), v.min);
  else snprintf(t, sizeof t, "%02d%02d", v.hour, v.min);
  const int cw = 54, ch = 94, gapIn = 4, gapMid = 14;
  const int total = 4 * cw + 2 * gapIn + gapMid;
  int x = (W - total) / 2, y = 4;
  for (int i = 0; i < 4; i++) {
    if (t[i] != ' ') flipCard(x, y, cw, ch, t[i]);
    else { setPattern(QUARTER); fillRound(x, y, cw, ch, 6, BLACK); setPattern(SOLID); }
    x += cw + (i == 1 ? gapMid : gapIn);
  }
  // colon dots in the middle gap
  const int mx = (W - total) / 2 + 2 * cw + gapIn + gapMid / 2;
  fillCircle(mx, y + ch / 2 - 14, 3, BLACK);
  fillCircle(mx, y + ch / 2 + 14, 3, BLACK);
  char d[48], ud[48];
  dateLong(v, d, sizeof d, true, false);
  upper(ud, d, sizeof ud);
  textC(F_B10, W / 2, H - 4, ud);
  if (v.h12) text(F_B10, 4, H - 4, ampm(v));
  batteryIcon(v, W - 3, H - 11);
}

// ---------------------------------------------------------------- 7 SEGMENT (LCD)

// segments a b c d e f g, as in a 7-segment display; x, y = top-left, slanted by skew px over the height
static void seg7(float x, float y, float w, float h, float t, float skew, int mask, bool ghosts) {
  static const uint8_t ORDER[7] = {0, 1, 2, 3, 4, 5, 6};
  (void)ORDER;
  const float hh = h / 2;
  auto P = [&](float px_, float py_, float* o) { o[0] = x + px_ + skew * (1 - py_ / h); o[1] = y + py_; };
  struct S { float x0, y0, x1, y1; bool horiz; } segs[7] = {
    {t / 2 + 1, t / 2, w - t / 2 - 1, t / 2, true},           // a
    {w - t / 2, t / 2 + 1, w - t / 2, hh - 1, false},          // b
    {w - t / 2, hh + 1, w - t / 2, h - t / 2 - 1, false},      // c
    {t / 2 + 1, h - t / 2, w - t / 2 - 1, h - t / 2, true},   // d
    {t / 2, hh + 1, t / 2, h - t / 2 - 1, false},              // e
    {t / 2, t / 2 + 1, t / 2, hh - 1, false},                  // f
    {t / 2 + 1, hh, w - t / 2 - 1, hh, true},                  // g
  };
  for (int i = 0; i < 7; i++) {
    const bool on = mask & (1 << i);
    if (!on && !ghosts) continue;
    const S& s = segs[i];
    float pts[12], a[2], b[2];
    const float k = t / 2;
    // a hexagon along the segment
    if (s.horiz) {
      P(s.x0, s.y0, a); P(s.x1, s.y1, b);
      float q[12] = {a[0], a[1], a[0] + k, a[1] - k, b[0] - k, b[1] - k, b[0], b[1], b[0] - k, b[1] + k, a[0] + k, a[1] + k};
      memcpy(pts, q, sizeof q);
    } else {
      P(s.x0, s.y0, a); P(s.x1, s.y1, b);
      float q[12] = {a[0], a[1], a[0] + k, a[1] + k, b[0] + k, b[1] - k, b[0], b[1], b[0] - k, b[1] - k, a[0] - k, a[1] + k};
      memcpy(pts, q, sizeof q);
    }
    if (!on) setPattern(SPARSE);
    poly(pts, 6, BLACK);
    setPattern(SOLID);
  }
}
static int segMask(char c) {
  static const uint8_t M[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
  if (c >= '0' && c <= '9') return M[c - '0'];
  if (c == '-') return 0x40;
  return 0;
}

static void faceSegment(const ClockView& v) {
  roundRect(1, 1, W - 2, H - 2, 8, BLACK, 2);
  // day row
  const int l = L(v);
  for (int i = 0; i < 7; i++) {
    const int wd = (i + 1) % 7;  // Monday first
    const int x = 12 + i * 22;
    if (wd == v.wday) {
      fill(x - 2, 6, 20, 11, BLACK);
      textC(F_S6, x + 8, 14, DAYS_2[l][wd], WHITE);
    } else {
      textC(F_S6, x + 8, 14, DAYS_2[l][wd], BLACK);
    }
  }
  char sd[8];
  snprintf(sd, sizeof sd, "%2d%02d", l == LANG_EN ? v.mon : v.mday, l == LANG_EN ? v.mday : v.mon);
  float x = 172;
  for (int i = 0; i < 4; i++) {
    if (sd[i] != ' ') seg7(x, 5, 11, 14, 2.4f, 2, segMask(sd[i]), false);
    x += i == 1 ? 21 : 15;
  }
  fillCircle(172 + 15 + 16, 18, 1.4f, BLACK);  // the dot between day and month

  char t[8];
  if (v.h12) snprintf(t, sizeof t, "%2d%02d", hourShown(v), v.min);
  else snprintf(t, sizeof t, "%02d%02d", v.hour, v.min);
  const float dw = 44, dh = 76, th = 9, sk = 6;
  float xs[4] = {12, 64, 128, 180};
  for (int i = 0; i < 4; i++) seg7(xs[i], 29, dw, dh, th, sk, segMask(t[i]), true);
  fillCircle(117, 50, 4, BLACK);
  fillCircle(114, 84, 4, BLACK);
  if (v.h12) text(F_B10, 22, 40, ampm(v));
  batteryIcon(v, W - 7, 108);
}

// ---------------------------------------------------------------- 8 DOT MATRIX

static void dotText8(int x, int y, const char* s, int pitch, float r, bool ghosts) {
  for (; *s; s++, x += 8 * pitch) {
    uint8_t c = (uint8_t)*s;
    for (int rr = 0; rr < 8; rr++)
      for (int b = 0; b < 7; b++) {
        const float cx = x + b * pitch + pitch / 2.0f, cy = y + rr * pitch + pitch / 2.0f;
        if (font8Bit(c, rr, b)) fillCircle(cx, cy, r, BLACK);
        else if (ghosts) px((int)cx, (int)cy, BLACK);
      }
  }
}

static void faceMatrix(const ClockView& v) {
  char t[8];
  if (v.h12) snprintf(t, sizeof t, "%2d:%02d", hourShown(v), v.min);
  else snprintf(t, sizeof t, "%02d:%02d", v.hour, v.min);
  const int bw = 7, gap = 2, sp = 8;
  int w = 0;
  for (const char* p = t; *p; p++) w += blockW(*p, bw, gap) + (p[1] ? sp : 0);
  int x = (W - w) / 2;
  for (const char* p = t; *p; p++) {
    blockChar(x, 10, *p, bw, bw, gap, BLACK, BLACK, true);
    x += blockW(*p, bw, gap) + sp;
  }
  char d[24], ud[24];
  snprintf(d, sizeof d, "%s %02d %s", DAYS_SHORT[L(v)][v.wday], v.mday, MONTHS_SHORT[L(v)][v.mon - 1]);
  upper(ud, d, sizeof ud);
  // only ASCII in the 8x8 font: Ä -> A
  for (char* p = ud; *p; p++) if ((unsigned char)*p == 0xC3) { memmove(p, p + 1, strlen(p)); *p = 'A'; }
  const int pitch = 3;
  const int dw = (int)strlen(ud) * 8 * pitch - pitch;
  dotText8((W - dw) / 2, 88, ud, pitch, 1.2f, false);
  batteryIcon(v, W - 3, 113);
}

// ---------------------------------------------------------------- 9 NIXIE

static void tube(int x, int y, int w, int h, char ch) {
  // glass: a rounded top, mesh inside, a dark base with pins
  roundRect(x, y, w, h, w / 2 - 2, BLACK, 2);
  setPattern(DIAG);
  fillRound(x + 4, y + 8, w - 8, h - 22, 8, BLACK);
  setPattern(SOLID);
  // the "8" ghost behind
  const int cy = y + h / 2 + capH(F_FLIP) / 2 - 6;
  char s[2] = {ch, 0};
  // glow: the digit with a white halo so it stands out from the mesh
  textHalo(F_FLIP, x + w / 2 - textW(F_FLIP, s) / 2, cy, s, BLACK, 2);
  fill(x + 2, y + h - 12, w - 4, 10, BLACK);
  for (int i = 0; i < 5; i++) vline(x + 8 + i * (w - 16) / 4, y + h - 2, 4, BLACK);
}

static void faceNixie(const ClockView& v) {
  char t[8];
  if (v.h12) snprintf(t, sizeof t, "%2d%02d", hourShown(v), v.min);
  else snprintf(t, sizeof t, "%02d%02d", v.hour, v.min);
  const int tw = 52, th = 104, gin = 4, gmid = 16;
  const int total = 4 * tw + 2 * gin + gmid;
  int x = (W - total) / 2;
  for (int i = 0; i < 4; i++) {
    tube(x, 4, tw, th, t[i] == ' ' ? ' ' : t[i]);
    x += tw + (i == 1 ? gmid : gin);
  }
  const int mx = (W - total) / 2 + 2 * tw + gin + gmid / 2;
  ring(mx, 42, 1.5f, 4, BLACK);
  ring(mx, 70, 1.5f, 4, BLACK);
  char d[32], ud[32];
  snprintf(d, sizeof d, "%s %d %s", DAYS_SHORT[L(v)][v.wday], v.mday, MONTHS_SHORT[L(v)][v.mon - 1]);
  upper(ud, d, sizeof ud);
  textC(F_S6, W / 2, H - 2, ud);
  batteryIcon(v, W - 3, H - 9);
}

// ---------------------------------------------------------------- 10 WORDS and 11 LETTER GRID

static const char* const EN_H[12] = {"twelve", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven"};
static const char* const NL_H[12] = {"twaalf", "één", "twee", "drie", "vier", "vijf", "zes", "zeven", "acht", "negen", "tien", "elf"};
static const char* const DE_H[12] = {"zwölf", "eins", "zwei", "drei", "vier", "fünf", "sechs", "sieben", "acht", "neun", "zehn", "elf"};

// the time in words, to five minutes (the minutes past that are dots)
static void words(const ClockView& v, char* b, int n) {
  const int m5 = v.min / 5;
  const int l = L(v);
  int h = v.hour;
  if (l == LANG_EN) {
    static const char* const M[12] = {"", "five past", "ten past", "quarter past", "twenty past", "twenty-five past", "half past",
                                      "twenty-five to", "twenty to", "quarter to", "ten to", "five to"};
    if (m5 >= 7) h++;
    if (m5 == 0) snprintf(b, n, "it's %s o'clock", EN_H[h % 12]);
    else snprintf(b, n, "it's %s %s", M[m5], EN_H[h % 12]);
  } else if (l == LANG_NL) {
    static const char* const M[12] = {"", "vijf over", "tien over", "kwart over", "tien voor half", "vijf voor half", "half",
                                      "vijf over half", "tien over half", "kwart voor", "tien voor", "vijf voor"};
    if (m5 >= 4) h++;
    if (m5 == 0) snprintf(b, n, "het is %s uur", NL_H[h % 12]);
    else snprintf(b, n, "het is %s %s", M[m5], NL_H[h % 12]);
  } else {
    static const char* const M[12] = {"", "fünf nach", "zehn nach", "viertel nach", "zwanzig nach", "fünf vor halb", "halb",
                                      "fünf nach halb", "zwanzig vor", "viertel vor", "zehn vor", "fünf vor"};
    if (m5 >= 5) h++;
    if (m5 == 0) snprintf(b, n, "es ist %s Uhr", h % 12 == 1 ? "ein" : DE_H[h % 12]);
    else snprintf(b, n, "es ist %s %s", M[m5], DE_H[h % 12]);
  }
}

// word-wrap s into lines no wider than maxW; returns the number of lines
static int wrap(const GFXfont* f, const char* s, int maxW, char lines[][48], int maxLines) {
  int nl = 0;
  char cur[48] = "";
  char word[48];
  const char* p = s;
  while (*p) {
    while (*p == ' ') p++;
    int k = 0;
    while (*p && *p != ' ' && k < 47) word[k++] = *p++;
    word[k] = 0;
    if (!k) break;
    char trial[96];
    snprintf(trial, sizeof trial, "%s%s%s", cur, *cur ? " " : "", word);
    if (*cur && textW(f, trial) > maxW) {
      if (nl < maxLines) snprintf(lines[nl++], 48, "%s", cur);
      snprintf(cur, sizeof cur, "%s", word);
    } else {
      snprintf(cur, sizeof cur, "%s", trial);
    }
  }
  if (*cur && nl < maxLines) snprintf(lines[nl++], 48, "%s", cur);
  return nl;
}

static void minuteDots(int x, int y, int n, float r, int pitch) {
  for (int i = 0; i < 4; i++) {
    if (i < n) fillCircle(x + i * pitch, y, r, BLACK);
    else circle(x + i * pitch, y, (int)r, BLACK);
  }
}

static void faceWords(const ClockView& v) {
  char s[96];
  words(v, s, sizeof s);
  // "it's" / "het is" / "es ist" small on top, the rest big
  const char* rest = strchr(s, ' ');
  if (rest && L(v) != LANG_EN) rest = strchr(rest + 1, ' ');
  char head[16] = "";
  if (rest) { int k = (int)(rest - s); if (k > 15) k = 15; memcpy(head, s, k); head[k] = 0; rest++; }
  else rest = s;
  char lines[4][48];
  const GFXfont* f = F_H24;
  int n = wrap(f, rest, W - 16, lines, 4);
  int lh = 30;
  if (n > 3) { f = F_H18; n = wrap(f, rest, W - 16, lines, 4); lh = 23; }
  const int top = 26 + (3 - (n > 3 ? 3 : n)) * lh / 2;
  text(F_ITAL15, 8, 20, head);
  for (int i = 0; i < n; i++) text(f, 8, top + capH(f) + i * lh, lines[i]);
  minuteDots(W - 52, 14, v.min % 5, 3.5f, 13);
  char d[48];
  dateLong(v, d, sizeof d, true, false);
  textR(F_M8, W - 8, H - 4, d);
  batteryIcon(v, 30, H - 11);
}

// letter grids: 11 x 10, upper case, UTF-8
static const char* const GRID[NLANGS][10] = {
  {"ITRISUHALFE", "TENQUARTERY", "TWENTYFIVEX", "PASTKTOMONE", "TWOTHREESIX", "FOURFIVETEN", "SEVENEIGHTQ", "NINEELEVENZ",
   "TWELVEJDAWN", "MOCLOCKBNOW"},
  {"HETKISAVIJF", "TIENBKWARTS", "VOOROVERMEK", "HALFEENTWEE", "DRIEVIERZES", "VIJFZEVENRO", "ACHTNEGENST", "TIENELFDOPS",
   "TWAALFBQUUR", "KLOKWIJZERS"},
  {"ESKISTAFÜNF", "ZEHNZWANZIG", "DREIVIERTEL", "VORFUNKNACH", "HALBAELFÜNF", "EINSXAMZWEI", "DREIPMJVIER", "SECHSNLACHT",
   "SIEBENZWÖLF", "ZEHNEUNKUHR"},
};
struct W3 { int8_t r, c, n; };
static void litWords(const ClockView& v, bool lit[10][11]) {
  memset(lit, 0, 110);
  auto on = [&](W3 w) { for (int i = 0; i < w.n; i++) lit[w.r][w.c + i] = true; };
  const int m5 = v.min / 5;
  int h = v.hour;
  const int l = L(v);
  if (l == LANG_EN) {
    const W3 IT{0, 0, 2}, IS{0, 3, 2}, HALF{0, 6, 4}, TEN{1, 0, 3}, QUARTER{1, 3, 7}, TWENTY{2, 0, 6}, FIVE{2, 6, 4}, PAST{3, 0, 4},
        TO{3, 5, 2}, OCLOCK{9, 1, 6};
    const W3 HRS[12] = {{8, 0, 6}, {3, 8, 3}, {4, 0, 3}, {4, 3, 5}, {5, 0, 4}, {5, 4, 4}, {4, 8, 3}, {6, 0, 5}, {6, 5, 5}, {7, 0, 4}, {5, 8, 3}, {7, 4, 6}};
    on(IT); on(IS);
    switch (m5) {
      case 0: on(OCLOCK); break;
      case 1: on(FIVE); on(PAST); break;
      case 2: on(TEN); on(PAST); break;
      case 3: on(QUARTER); on(PAST); break;
      case 4: on(TWENTY); on(PAST); break;
      case 5: on(TWENTY); on(FIVE); on(PAST); break;
      case 6: on(HALF); on(PAST); break;
      case 7: on(TWENTY); on(FIVE); on(TO); break;
      case 8: on(TWENTY); on(TO); break;
      case 9: on(QUARTER); on(TO); break;
      case 10: on(TEN); on(TO); break;
      case 11: on(FIVE); on(TO); break;
    }
    if (m5 >= 7) h++;
    on(HRS[h % 12]);
  } else if (l == LANG_NL) {
    const W3 HET{0, 0, 3}, IS{0, 4, 2}, VIJF{0, 7, 4}, TIEN{1, 0, 4}, KWART{1, 5, 5}, VOOR{2, 0, 4}, OVER{2, 4, 4}, HALF{3, 0, 4},
        UUR{8, 8, 3};
    const W3 HRS[12] = {{8, 0, 6}, {3, 4, 3}, {3, 7, 4}, {4, 0, 4}, {4, 4, 4}, {5, 0, 4}, {4, 8, 3}, {5, 4, 5}, {6, 0, 4}, {6, 4, 5}, {7, 0, 4}, {7, 4, 3}};
    on(HET); on(IS);
    switch (m5) {
      case 0: on(UUR); break;
      case 1: on(VIJF); on(OVER); break;
      case 2: on(TIEN); on(OVER); break;
      case 3: on(KWART); on(OVER); break;
      case 4: on(TIEN); on(VOOR); on(HALF); break;
      case 5: on(VIJF); on(VOOR); on(HALF); break;
      case 6: on(HALF); break;
      case 7: on(VIJF); on(OVER); on(HALF); break;
      case 8: on(TIEN); on(OVER); on(HALF); break;
      case 9: on(KWART); on(VOOR); break;
      case 10: on(TIEN); on(VOOR); break;
      case 11: on(VIJF); on(VOOR); break;
    }
    if (m5 >= 4) h++;
    on(HRS[h % 12]);
  } else {
    const W3 ES{0, 0, 2}, IST{0, 3, 3}, FUENF{0, 7, 4}, ZEHN{1, 0, 4}, ZWANZIG{1, 4, 7}, VIERTEL{2, 4, 7}, VOR{3, 0, 3}, NACH{3, 7, 4},
        HALB{4, 0, 4}, UHR{9, 8, 3};
    const W3 HRS[12] = {{8, 6, 5}, {5, 0, 4}, {5, 7, 4}, {6, 0, 4}, {6, 7, 4}, {4, 7, 4}, {7, 0, 5}, {8, 0, 6}, {7, 7, 4}, {9, 3, 4}, {9, 0, 4}, {4, 5, 3}};
    on(ES); on(IST);
    switch (m5) {
      case 0: on(UHR); break;
      case 1: on(FUENF); on(NACH); break;
      case 2: on(ZEHN); on(NACH); break;
      case 3: on(VIERTEL); on(NACH); break;
      case 4: on(ZWANZIG); on(NACH); break;
      case 5: on(FUENF); on(VOR); on(HALB); break;
      case 6: on(HALB); break;
      case 7: on(FUENF); on(NACH); on(HALB); break;
      case 8: on(ZWANZIG); on(VOR); break;
      case 9: on(VIERTEL); on(VOR); break;
      case 10: on(ZEHN); on(VOR); break;
      case 11: on(FUENF); on(VOR); break;
    }
    if (m5 >= 5) h++;
    if (m5 == 0 && h % 12 == 1) on(W3{5, 0, 3});  // "EIN UHR"
    else on(HRS[h % 12]);
  }
}

static void faceGrid(const ClockView& v) {
  bool lit[10][11];
  litWords(v, lit);
  const int l = L(v);
  const float cw = 22.4f, chh = 12;
  const int x0 = 2, y0 = 1;
  for (int r = 0; r < 10; r++) {
    const char* p = GRID[l][r];
    for (int c = 0; c < 11 && *p; c++) {
      char one[4] = {0};
      int k = 0;
      one[k++] = *p++;
      if (((unsigned char)one[0] & 0xE0) == 0xC0) one[k++] = *p++;
      const int cx = x0 + (int)(c * cw + cw / 2), by = y0 + r * (int)chh + 10;
      if (lit[r][c]) {
        text(F_GRID, cx - textW(F_GRID, one) / 2, by, one, BLACK);
        text(F_GRID, cx - textW(F_GRID, one) / 2 + 1, by, one, BLACK);
      } else {
        setPattern(HALF);
        text(F_GRID, cx - textW(F_GRID, one) / 2, by, one, BLACK);
        setPattern(SOLID);
      }
    }
  }
  const int m = v.min % 5;
  const int cx[4] = {2, W - 3, W - 3, 2}, cy[4] = {2, 2, H - 3, H - 3};
  for (int i = 0; i < m; i++) fillCircle(cx[i], cy[i], 2, BLACK);
  if (v.bat == 0 || v.charging) batteryIcon(v, W - 6, H - 11);  // no room otherwise: only when it matters
}

// ---------------------------------------------------------------- 12 BINARY

static void faceBinary(const ClockView& v) {
  const int hh = hourShown(v);
  const int digits[4] = {hh / 10, hh % 10, v.min / 10, v.min % 10};
  const int bits[4] = {2, 4, 3, 4};
  const int colX[4] = {36, 64, 104, 132};
  const int rowY[4] = {98, 72, 46, 20};  // 1 2 4 8 from the bottom
  const char* lab[4] = {"1", "2", "4", "8"};
  for (int r = 0; r < 4; r++) textC(F_B10, 12, rowY[r] + 5, lab[r]);
  for (int c = 0; c < 4; c++) {
    for (int b = 0; b < bits[c]; b++) {
      const bool on = digits[c] & (1 << b);
      if (on) fillCircle(colX[c], rowY[b], 10, BLACK);
      else ring(colX[c], rowY[b], 8, 10, BLACK);
    }
    char d[2] = {(char)('0' + digits[c]), 0};
    textC(F_B10, colX[c], 120, d);
  }
  vline(84, 10, 100, BLACK);
  // right: the time and the date, and a pure binary line
  char t[12], buf[40], ub[40];
  fmtHM(v, t, sizeof t);
  batTR(v);
  textC(F_H18, 202, 30, t);
  upper(ub, DAYS[L(v)][v.wday], sizeof ub);
  textC(F_B10, 202, 50, ub);
  dateLong(v, buf, sizeof buf, false, true);
  upper(ub, buf, sizeof ub);
  textC(F_S6, 202, 64, ub);
  // hours and minutes in plain binary
  char hb[8], mb[8];
  for (int i = 0; i < 5; i++) hb[i] = (hh >> (4 - i)) & 1 ? '1' : '0';
  hb[5] = 0;
  for (int i = 0; i < 6; i++) mb[i] = (v.min >> (5 - i)) & 1 ? '1' : '0';
  mb[6] = 0;
  textC(F_MONO9, 202, 90, hb);
  textC(F_MONO9, 202, 106, mb);
  if (v.h12) textC(F_S6, 202, 119, ampm(v));
}

// ---------------------------------------------------------------- 13 ROMAN

static void roman(int n, char* b) {
  static const int V[] = {1000, 900, 500, 400, 100, 90, 50, 40, 10, 9, 5, 4, 1};
  static const char* const S[] = {"M", "CM", "D", "CD", "C", "XC", "L", "XL", "X", "IX", "V", "IV", "I"};
  b[0] = 0;
  if (n == 0) { strcpy(b, "N"); return; }
  for (int i = 0; i < 13; i++)
    while (n >= V[i]) { strcat(b, S[i]); n -= V[i]; }
}

static void faceRoman(const ClockView& v) {
  char h[16], m[16];
  roman(hourShown(v), h);
  roman(v.min, m);
  // the roman font has no N: draw "nulla" as a small word
  if (!strcmp(h, "N")) textC(F_SER13, W / 2, 40, "NVLLA");
  else textC(F_ROMAN, W / 2, 46, h);
  // a divider with a diamond
  hline(30, 55, 82, BLACK);
  hline(W - 112, 55, 82, BLACK);
  tri(W / 2 - 5, 55, W / 2, 50, W / 2 + 5, 55, BLACK);
  tri(W / 2 - 5, 55, W / 2, 60, W / 2 + 5, 55, BLACK);
  if (!strcmp(m, "N")) textC(F_SER13, W / 2, 92, "NVLLA");
  else textC(F_ROMAN, W / 2, 104, m);
  char d[16], mo[16], y[16], line[64];
  roman(v.mday, d); roman(v.mon, mo); roman(v.year, y);
  snprintf(line, sizeof line, "%s · %s · %s", d, mo, y);
  textC(F_B10, W / 2, 120, line);
  if (v.h12) textR(F_B10, W - 6, 14, ampm(v));
  batteryIcon(v, 30, 3);
}

// ---------------------------------------------------------------- 14 SERIF

static void faceSerif(const ClockView& v) {
  char t[8];
  fmtHM(v, t, sizeof t);
  textC(F_SERIF, W / 2, 72, t);
  batTR(v);
  const char* day = DAYS[L(v)][v.wday];
  const int dw = textW(F_ITAL15, day);
  textC(F_ITAL15, W / 2, 98, day);
  hline(16, 93, W / 2 - dw / 2 - 26, BLACK);
  hline(W / 2 + dw / 2 + 10, 93, W / 2 - dw / 2 - 26, BLACK);
  char d[48];
  const int l = L(v);
  if (l == LANG_EN) {
    const int n = v.mday;
    const char* suf = (n % 10 == 1 && n != 11) ? "st" : (n % 10 == 2 && n != 12) ? "nd" : (n % 10 == 3 && n != 13) ? "rd" : "th";
    snprintf(d, sizeof d, "the %d%s of %s, %d", n, suf, MONTHS[l][v.mon - 1], v.year);
  } else if (l == LANG_NL) {
    snprintf(d, sizeof d, "%d %s %d", v.mday, MONTHS[l][v.mon - 1], v.year);
  } else {
    snprintf(d, sizeof d, "%d. %s %d", v.mday, MONTHS[l][v.mon - 1], v.year);
  }
  if (v.h12) { strncat(d, v.hour < 12 ? "  ·  a.m." : "  ·  p.m.", sizeof d - strlen(d) - 1); }
  textC(F_ITAL11, W / 2, 116, d);
}

// ---------------------------------------------------------------- 15 POSTER

static void facePoster(const ClockView& v) {
  char hh[4], mm[4];
  snprintf(hh, sizeof hh, v.h12 ? "%d" : "%02d", hourShown(v));
  snprintf(mm, sizeof mm, "%02d", v.min);
  // the hours as big as they get, running off the top and the bottom
  const int hw = textW(F_POSTER, hh);
  text(F_POSTER, 2 + (hw < 150 ? (150 - hw) / 2 : 0), H + 7, hh);
  // the minutes in a white-edged black disc on top
  const float cx = 200, cy = 61, r = 45;
  batTR(v);
  fillCircle(cx, cy, r + 4, WHITE);
  fillCircle(cx, cy, r, BLACK);
  textC(F_NUM28, (int)cx, (int)cy + 14, mm, WHITE);
  char d[16], ud[16];
  snprintf(d, sizeof d, "%s %d", DAYS_SHORT[L(v)][v.wday], v.mday);
  upper(ud, d, sizeof ud);
  textC(F_B10, (int)cx, (int)cy - 22, ud, WHITE);
  if (v.h12) textC(F_S6, (int)cx, (int)cy + 30, ampm(v), WHITE);
  else {
    upper(ud, MONTHS_SHORT[L(v)][v.mon - 1], sizeof ud);
    textC(F_S6, (int)cx, (int)cy + 30, ud, WHITE);
  }
}

// ---------------------------------------------------------------- 16 CALENDAR

static void faceCalendar(const ClockView& v) {
  const int l = L(v);
  char buf[40], ub[40];
  upper(ub, MONTHS[l][v.mon - 1], sizeof ub);
  snprintf(buf, sizeof buf, "%s %d", ub, v.year);
  text(F_B10, 4, 12, buf);
  const int cw = 17, ch = 15, x0 = 2, y0 = 26;
  for (int i = 0; i < 7; i++) {
    const int wd = (i + 1) % 7;
    char s[3] = {DAYS_2[l][wd][0], 0, 0};
    if (l != LANG_EN) s[1] = DAYS_2[l][wd][1];
    textC(F_S6, x0 + i * cw + cw / 2, 22, l == LANG_EN ? s : DAYS_2[l][wd]);
  }
  hline(x0, 24, 7 * cw, BLACK);
  const int first = weekdayOf(v.year, v.mon, 1);  // 0 = Monday
  const int dim = daysInMonth(v.year, v.mon);
  for (int d = 1; d <= dim; d++) {
    const int idx = first + d - 1, r = idx / 7, c = idx % 7;
    const int cx = x0 + c * cw + cw / 2, by = y0 + r * ch + 11;
    snprintf(buf, sizeof buf, "%d", d);
    if (d == v.mday) {
      fillRound(x0 + c * cw + 1, y0 + r * ch, cw - 2, ch - 1, 3, BLACK);
      textC(F_M8, cx, by, buf, WHITE);
    } else {
      textC(F_M8, cx, by, buf, BLACK);
      if (c >= 5) hline(cx - 4, by + 2, 8, BLACK);
    }
  }
  vline(124, 4, H - 8, BLACK);
  batTR(v);
  const int rx = 187;
  upper(ub, DAYS[l][v.wday], sizeof ub);
  textC(F_B13, rx, 24, ub);
  char t[8];
  fmtHM(v, t, sizeof t);
  textC(F_NUM28, rx, 64, t);
  if (v.h12) textC(F_S6, rx, 74, ampm(v));
  snprintf(buf, sizeof buf, "%s %d", LABELS[l][L_WEEK], isoWeek(v.year, v.mon, v.mday));
  textC(F_B10, rx, 92, buf);
  const float p = moonPhase(v.utc);
  drawMoon(rx, 108, 8, p);
}

// ---------------------------------------------------------------- 17 PROGRESS

static void bar(int y, const char* label, float f, const char* right) {
  text(F_M8, 4, y + 8, label);
  const int x = 58, w = 148, h = 10;
  rect(x, y, w, h, BLACK);
  const int fw = (int)lroundf((w - 4) * (f < 0 ? 0 : f > 1 ? 1 : f));
  fill(x + 2, y + 2, fw, h - 4, BLACK);
  setPattern(QUARTER);
  fill(x + 2 + fw, y + 2, w - 4 - fw, h - 4, BLACK);
  setPattern(SOLID);
  textR(F_M8, W - 4, y + 8, right);
}

static void faceProgress(const ClockView& v) {
  const int l = L(v);
  char t[8], buf[40], ub[40];
  fmtHM(v, t, sizeof t);
  text(F_H24, 4, 26, t);
  int after = 6 + textW(F_H24, t);
  if (v.h12) after = text(F_B10, after, 26, ampm(v)) + 2;
  upper(ub, DAYS[l][v.wday], sizeof ub);
  textR(F_B10, W - 4, 12, ub);
  dateLong(v, buf, sizeof buf, false, true);
  textR(F_M8, W - 4, 26, buf);
  (void)after;
  batteryIcon(v, W - 8 - textW(F_B10, ub), 3);
  hline(4, 32, W - 8, BLACK);
  const float secs = v.hour * 3600.0f + v.min * 60;
  const int wd = (v.wday + 6) % 7;  // Monday = 0
  const float fh = v.min / 60.0f, fd = secs / 86400.0f, fw = (wd + fd) / 7.0f;
  const float fm = (v.mday - 1 + fd) / daysInMonth(v.year, v.mon), fy = (v.yday + fd) / daysInYear(v.year);
  const float fs[5] = {fh, fd, fw, fm, fy};
  const int labels[5] = {L_HOUR, L_DAY, L_WEEK, L_MONTH, L_YEAR};
  for (int i = 0; i < 5; i++) {
    snprintf(buf, sizeof buf, "%d%%", (int)(fs[i] * 100));
    bar(38 + i * 17, LABELS[l][labels[i]], fs[i], buf);
  }
}

// ---------------------------------------------------------------- 18 RINGS

static void ringArc(float cx, float cy, float r0, float r1, float f) {
  setPattern(QUARTER);
  ring(cx, cy, r0, r1, BLACK);
  setPattern(SOLID);
  if (f <= 0) return;
  if (f >= 0.999f) { ring(cx, cy, r0, r1, BLACK); return; }
  arc(cx, cy, r0, r1, 0, 360 * f, BLACK);
  // round caps
  const float rm = (r0 + r1) / 2, rw = (r1 - r0) / 2;
  fillCircle(cx, cy - rm, rw, BLACK);
  const float a = 2 * PI_F * f;
  fillCircle(cx + sinf(a) * rm, cy - cosf(a) * rm, rw, BLACK);
}

static void faceRings(const ClockView& v) {
  const float cx = 61, cy = 61;
  ringArc(cx, cy, 49, 58, v.min / 60.0f);
  ringArc(cx, cy, 36, 45, ((v.hour % 12) + v.min / 60.0f) / 12.0f);
  ringArc(cx, cy, 23, 32, (v.mday - 1 + (v.hour + v.min / 60.0f) / 24.0f) / daysInMonth(v.year, v.mon));
  char buf[40], ub[40], t[8];
  snprintf(buf, sizeof buf, "%d", v.mday);
  textC(F_B13, (int)cx, (int)cy + 6, buf);
  const int l = L(v);
  const int rx = 186;
  batTR(v);
  fmtHM(v, t, sizeof t);
  textC(F_NUM28, rx, 40, t);
  if (v.h12) textC(F_S6, rx, 50, ampm(v));
  upper(ub, DAYS[l][v.wday], sizeof ub);
  textC(F_B13, rx, 70, ub);
  dateLong(v, buf, sizeof buf, false, true);
  upper(ub, buf, sizeof ub);
  textC(F_S6, rx, 84, ub);
  // legend
  const char* names[3] = {LABELS[l][L_MINUTES], LABELS[l][L_HOURS], LABELS[l][L_MONTH]};
  for (int i = 0; i < 3; i++) {
    const int y = 98 + i * 9;
    fillCircle(140, y - 3, 3 - i * 0.6f + 0.5f, BLACK);
    text(F_S6, 147, y, names[i]);
  }
}

// ---------------------------------------------------------------- 19 24 HOUR (sun)

static void sunIcon(float x, float y, float r) {
  fillCircle(x, y, r + 3, WHITE);
  fillCircle(x, y, r, BLACK);
  for (int i = 0; i < 8; i++) {
    const float a = i * PI_F / 4;
    thick(x + sinf(a) * (r + 2), y - cosf(a) * (r + 2), x + sinf(a) * (r + 5), y - cosf(a) * (r + 5), 1.6f, BLACK);
  }
}

static void faceSun(const ClockView& v) {
  const float cx = 61, cy = 61, r = 57;
  int rise = 8 * 60, set = 16 * 60;
  const bool ok = sunTimes(v.year, v.yday, v.lat, v.lon, v.utcOffMin, rise, set);
  // midnight at the bottom, noon at the top: angle = (minutes / 1440) * 360 + 180
  auto ang = [](int m) { return fmodf(m / 1440.0f * 360 + 180, 360); };
  circle((int)cx, (int)cy, (int)r, BLACK);
  if (ok) {
    setPattern(HALF);
    arc(cx, cy, 0, r - 1, ang(set), ang(rise), BLACK);
    setPattern(SOLID);
  }
  for (int hr = 0; hr < 24; hr++) {
    const float a = ang(hr * 60) * PI_F / 180;
    const float r0 = hr % 6 == 0 ? r - 9 : r - 5;
    thick(cx + sinf(a) * r0, cy - cosf(a) * r0, cx + sinf(a) * (r - 1), cy - cosf(a) * (r - 1), hr % 6 == 0 ? 3 : 1.5f, BLACK, false);
  }
  const char* lab[4] = {"12", "18", "0", "6"};
  const float la[4] = {0, 90, 180, 270};
  for (int i = 0; i < 4; i++) {
    const float a = la[i] * PI_F / 180;
    const int x = (int)lroundf(cx + sinf(a) * (r - 18)), y = (int)lroundf(cy - cosf(a) * (r - 18));
    fill(x - 8, y - 6, 16, 12, WHITE);
    textC(F_B10, x, y + 5, lab[i]);
  }
  const int now = v.hour * 60 + v.min;
  const float a = ang(now) * PI_F / 180;
  thick(cx, cy, cx + sinf(a) * (r - 16), cy - cosf(a) * (r - 16), 3, BLACK);
  fillCircle(cx, cy, 4, BLACK);
  const bool day = ok ? (rise < set ? (now >= rise && now < set) : (now >= rise || now < set)) : (v.hour >= 7 && v.hour < 19);
  const float tx = cx + sinf(a) * (r - 13), ty = cy - cosf(a) * (r - 13);
  if (day) sunIcon(tx, ty, 4.5f);
  else { fillCircle(tx, ty, 7, WHITE); fillCircle(tx, ty, 5.5f, BLACK); fillCircle(tx + 2.5f, ty - 1.5f, 4.5f, WHITE); }

  const int l = L(v), rx = 187;
  char t[8], buf[40], ub[40];
  fmtHM(v, t, sizeof t);
  textC(F_NUM28, rx, 38, t);
  batteryIcon(v, W - 2, 0);
  if (v.h12) textC(F_S6, rx, 46, ampm(v));
  upper(ub, DAYS[l][v.wday], sizeof ub);
  snprintf(buf, sizeof buf, "%s %d", ub, v.mday);
  textC(F_B10, rx, 60, buf);
  if (ok) {
    snprintf(buf, sizeof buf, "%02d:%02d", rise / 60, rise % 60);
    text(F_S6, 130, 81, LABELS[l][L_SUNRISE]);
    textR(F_B10, W - 4, 82, buf);
    snprintf(buf, sizeof buf, "%02d:%02d", set / 60, set % 60);
    text(F_S6, 130, 97, LABELS[l][L_SUNSET]);
    textR(F_B10, W - 4, 98, buf);
    int len = set - rise;
    if (len < 0) len += 1440;
    snprintf(buf, sizeof buf, "%dh %02dm", len / 60, len % 60);
    text(F_S6, 130, 113, LABELS[l][L_DAYLIGHT]);
    textR(F_B10, W - 4, 114, buf);
  }
}

// ---------------------------------------------------------------- 20 WORLD

static void faceWorld(const ClockView& v) {
  const int l = L(v);
  char t[8], buf[40], ub[40];
  fmtHM(v, t, sizeof t);
  text(F_NUM40, 4, 46, t);
  if (v.h12) text(F_S6, 6 + textW(F_NUM40, t), 46, ampm(v));
  upper(ub, DAYS[l][v.wday], sizeof ub);
  textR(F_B10, W - 4, 17, ub);
  dateLong(v, buf, sizeof buf, false, false);
  upper(ub, buf, sizeof ub);
  textR(F_M8, W - 4, 31, ub);
  snprintf(buf, sizeof buf, "%s · %s", LABELS[l][L_HERE], v.zone);
  textR(F_S6, W - 4, 45, buf);
  batteryIcon(v, W - 8 - textW(F_S6, buf), 38);
  hline(0, 54, W, BLACK);
  hline(0, 55, W, BLACK);
  const int n = v.nCities > 4 ? 4 : v.nCities;
  for (int i = 0; i < n; i++) {
    const City& c = v.city[i];
    const int col = i % 2, row = i / 2;
    const int x = col * 125, y = 58 + row * 32;
    if (col) vline(124, y, 30, BLACK);
    text(F_S6, x + 6, y + 9, c.name);
    char ct[12];
    if (v.h12) snprintf(ct, sizeof ct, "%d:%02d", c.hour % 12 == 0 ? 12 : c.hour % 12, c.min);
    else snprintf(ct, sizeof ct, "%02d:%02d", c.hour, c.min);
    text(F_H18, x + 6, y + 30, ct);
    // day or night
    const bool night = c.hour < 7 || c.hour >= 19;
    const int ix = x + 112, iy = y + 22;
    if (night) { fillCircle(ix, iy, 5, BLACK); fillCircle(ix + 2.5f, iy - 1.5f, 4, WHITE); }
    else { ring(ix, iy, 2, 4, BLACK); for (int k = 0; k < 8; k++) { float a = k * PI_F / 4; px((int)lroundf(ix + sinf(a) * 6), (int)lroundf(iy - cosf(a) * 6), BLACK); } }
    if (c.dayDiff) {
      snprintf(buf, sizeof buf, "%+d", c.dayDiff);
      textR(F_B10, x + 104, y + 11, buf);
    }
  }
  if (n < 4 && n % 2 == 1) vline(124, 58 + (n / 2) * 32, 30, BLACK);
}

// ---------------------------------------------------------------- 21 GEEK

static void faceGeek(const ClockView& v) {
  char buf[64];
  int y = 11;
  const int lh = 13;
  text(F_MONO9, 2, y, "$ date +%s");
  batTR(v);
  snprintf(buf, sizeof buf, "%lld", v.utc);
  text(F_MONO16, 2, y + 20, buf);
  y += 33;
  snprintf(buf, sizeof buf, "hex  0x%02X:0x%02X", v.hour, v.min);
  text(F_MONO9, 2, y, buf); y += lh;
  const int oh = v.utcOffMin / 60, om = (v.utcOffMin < 0 ? -v.utcOffMin : v.utcOffMin) % 60;
  snprintf(buf, sizeof buf, "iso  %04d-%02d-%02dT%02d:%02d%+03d:%02d", v.year, v.mon, v.mday, v.hour, v.min, oh, om);
  text(F_MONO9, 2, y, buf); y += lh;
  snprintf(buf, sizeof buf, "doy  %03d/%d   wk %02d", v.yday + 1, daysInYear(v.year), isoWeek(v.year, v.mon, v.mday));
  text(F_MONO9, 2, y, buf); y += lh;
  const float fd = (v.hour * 60 + v.min) / 1440.0f;
  snprintf(buf, sizeof buf, "day  %.1f%%   beat @%03d", fd * 100, (int)(fmodf((v.utc + 3600) % 86400 / 86.4f, 1000)));
  text(F_MONO9, 2, y, buf); y += lh;
  // the minutes since midnight as 11 bits
  char b[16];
  const int mins = v.hour * 60 + v.min;
  for (int i = 0; i < 11; i++) b[i] = (mins >> (10 - i)) & 1 ? '1' : '0';
  b[11] = 0;
  snprintf(buf, sizeof buf, "bin  %s", b);
  text(F_MONO9, 2, y, buf);
  text(F_MONO9, 2 + textW(F_MONO9, buf) + 4, y, "_");
}

// ---------------------------------------------------------------- 22 DOTS

static void faceDots(const ClockView& v) {
  const int l = L(v);
  char t[8], buf[40], ub[40];
  fmtHM(v, t, sizeof t);
  text(F_H24, 4, 26, t);
  int after = 6 + textW(F_H24, t);
  if (v.h12) after = text(F_B10, after, 26, ampm(v)) + 2;
  upper(ub, DAYS[l][v.wday], sizeof ub);
  textR(F_B10, W - 4, 12, ub);
  dateLong(v, buf, sizeof buf, false, false);
  textR(F_M8, W - 4, 26, buf);
  (void)after;
  batteryIcon(v, W - 8 - textW(F_B10, ub), 3);
  // 24 hours as squares
  text(F_S6, 4, 44, LABELS[l][L_HOURS]);
  for (int i = 0; i < 24; i++) {
    const int x = 4 + i * 10, y = 48;
    if (i < v.hour) fill(x, y, 8, 8, BLACK);
    else if (i == v.hour) { rect(x, y, 8, 8, BLACK); fill(x + 2, y + 2, 4, 4, BLACK); }
    else rect(x, y, 8, 8, BLACK);
  }
  // 60 minutes as dots, 2 rows of 30
  text(F_S6, 4, 70, LABELS[l][L_MINUTES]);
  for (int i = 0; i < 60; i++) {
    const int x = 7 + (i % 30) * 8, y = 79 + (i / 30) * 9;
    if (i < v.min) fillCircle(x, y, 3, BLACK);
    else circle(x, y, 3, BLACK);
  }
  // the month's days as ticks
  const int dim = daysInMonth(v.year, v.mon);
  for (int d = 1; d <= dim; d++) {
    const int x = 4 + (d - 1) * 242 / dim;
    if (d < v.mday) fill(x, 104, 6, 6, BLACK);
    else if (d == v.mday) { fill(x, 102, 6, 10, BLACK); }
    else { setPattern(HALF); fill(x, 104, 6, 6, BLACK); setPattern(SOLID); }
  }
  upper(ub, MONTHS[l][v.mon - 1], sizeof ub);
  text(F_S6, 4, 120, ub);
}

// ---------------------------------------------------------------- weather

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
static const char* const WX[NLANGS][20] = {
  {"CLEAR", "MOSTLY CLEAR", "PARTLY CLOUDY", "CLOUDY", "FOG", "DRIZZLE", "FREEZING DRIZZLE", "LIGHT RAIN", "RAIN", "HEAVY RAIN",
   "FREEZING RAIN", "LIGHT SNOW", "SNOW", "HEAVY SNOW", "SNOW GRAINS", "SHOWERS", "HEAVY SHOWERS", "SNOW SHOWERS", "THUNDERSTORM",
   "THUNDER + HAIL"},
  {"HELDER", "VRIJWEL HELDER", "HALF BEWOLKT", "BEWOLKT", "MIST", "MOTREGEN", "IJZELMOTREGEN", "LICHTE REGEN", "REGEN", "ZWARE REGEN",
   "IJZEL", "LICHTE SNEEUW", "SNEEUW", "ZWARE SNEEUW", "KORRELSNEEUW", "BUIEN", "ZWARE BUIEN", "SNEEUWBUIEN", "ONWEER", "ONWEER + HAGEL"},
  {"KLAR", "ÜBERWIEGEND KLAR", "TEILS BEWÖLKT", "BEDECKT", "NEBEL", "NIESELREGEN", "GEFRIERENDER NIESEL", "LEICHTER REGEN", "REGEN",
   "STARKREGEN", "GLATTEIS", "LEICHTER SCHNEE", "SCHNEE", "STARKER SCHNEE", "SCHNEEGRIESEL", "SCHAUER", "STARKE SCHAUER",
   "SCHNEESCHAUER", "GEWITTER", "GEWITTER + HAGEL"},
};
const char* wxName(int lang, int code) { return WX[lang >= 0 && lang < NLANGS ? lang : 0][wxIndex(code)]; }

static const char* windName(int lang, int deg) {
  static const char* const D[NLANGS][8] = {{"N", "NE", "E", "SE", "S", "SW", "W", "NW"}, {"N", "NO", "O", "ZO", "Z", "ZW", "W", "NW"},
                                            {"N", "NO", "O", "SO", "S", "SW", "W", "NW"}};
  return D[lang][((deg % 360 + 360) % 360 + 22) / 45 % 8];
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
void weatherIcon(int code, bool day, float cx, float cy, float s) {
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

static void noWeather(const ClockView& v, int cx, int y) {
  const char* t = LABELS[L(v)][L_NOWX];
  textC(textW(F_B10, t) <= 118 ? F_B10 : F_M8, cx, y, t);
  textC(F_S6, cx, y + 12, LABELS[L(v)][L_NOWX2]);
}

// "updated 17:00 · BRÜCK/LEHNIN" (and how old if it's old)
static void wxFoot(const ClockView& v, char* b, int n) {
  if (v.wx.ageMin > 360) snprintf(b, n, "%s · %dh old", v.wx.place, v.wx.ageMin / 60);
  else snprintf(b, n, "%s · %02d:%02d", v.wx.place, v.wx.updHour, v.wx.updMin);
}

// ---------------------------------------------------------------- 23 WEATHER

static void faceWeather(const ClockView& v) {
  const int l = L(v);
  char t[8], buf[48], ub[48];
  fmtHM(v, t, sizeof t);
  text(F_NUM40, 4, 44, t);
  if (v.h12) text(F_S6, 6 + textW(F_NUM40, t), 44, ampm(v));
  upper(ub, DAYS[l][v.wday], sizeof ub);
  textR(F_B10, W - 4, 17, ub);
  dateLong(v, buf, sizeof buf, false, false);
  upper(ub, buf, sizeof ub);
  textR(F_M8, W - 4, 31, ub);
  batteryIcon(v, W - 3, 36);
  hline(0, 51, W, BLACK);
  hline(0, 52, W, BLACK);
  const WeatherView& w = v.wx;
  if (!w.valid) { noWeather(v, W / 2, 84); return; }
  weatherIcon(w.code, w.isDay, 30, 82, 50);
  tStr(w.temp10, buf, sizeof buf);
  const int tx = 62;
  text(F_TEMP44, tx, 104, buf);
  int x = 158;
  const char* name = wxName(l, w.code);
  textR(textW(F_B10, name) <= W - x - 2 ? F_B10 : F_S6, W - 3, 66, name);
  char a[12], b2[12];
  tStr(w.day[0].max10, a, sizeof a);
  tStr(w.day[0].min10, b2, sizeof b2);
  snprintf(buf, sizeof buf, "%s / %s", a, b2);
  textR(F_B13, W - 3, 84, buf);
  tStr(w.feels10, a, sizeof a);
  snprintf(buf, sizeof buf, "%s %s  %s %d%%", LABELS[l][L_FEELS], a, LABELS[l][L_RAIN], w.day[0].pop);
  textR(F_S6, W - 3, 96, buf);
  snprintf(buf, sizeof buf, "%s %d km/h %s", LABELS[l][L_WIND], w.wind, windName(l, w.windDir));
  textR(F_S6, W - 3, 107, buf);
  wxFoot(v, buf, sizeof buf);
  textR(F_S6, W - 3, 119, buf);
}

// ---------------------------------------------------------------- 24 FORECAST

static void faceForecast(const ClockView& v) {
  const int l = L(v);
  char t[8], buf[48], ub[48];
  fmtHM(v, t, sizeof t);
  text(F_H24, 4, 26, t);
  int after = 6 + textW(F_H24, t);
  if (v.h12) after = text(F_B10, after, 26, ampm(v)) + 2;
  const WeatherView& w = v.wx;
  upper(ub, DAYS[l][v.wday], sizeof ub);
  snprintf(buf, sizeof buf, "%s %d", ub, v.mday);
  if (w.valid) {
    char tn[12];
    tStr(w.temp10, tn, sizeof tn);
    const int e = textR(F_H24, W - 4, 26, tn);
    (void)e;
    const int tw = textW(F_H24, tn);
    weatherIcon(w.code, w.isDay, W - 4 - tw - 14, 15, 22);
    textR(F_S6, W - 4 - tw - 30, 26, buf);
  } else {
    textR(F_B10, W - 4, 22, buf);
  }
  batteryIcon(v, after + 30 + (v.charging ? 8 : 0), 3);
  hline(0, 32, W, BLACK);
  if (!w.valid) { noWeather(v, W / 2, 76); return; }
  for (int d = 0; d < 3; d++) {
    const int x0 = d * 84, cx = x0 + 41;
    if (d) vline(x0 - 1, 36, 84, BLACK);
    const char* name = d == 0 ? LABELS[l][L_TODAY] : d == 1 ? LABELS[l][L_TOMORROW] : DAYS[l][(v.wday + 2) % 7];
    upper(ub, name, sizeof ub);
    textC(F_B10, cx, 45, ub);
    weatherIcon(w.day[d].code, true, cx, 66, 32);
    char a[12], b2[12];
    tStr(w.day[d].max10, a, sizeof a);
    tStr(w.day[d].min10, b2, sizeof b2);
    snprintf(buf, sizeof buf, "%s / %s", a, b2);
    textC(F_B13, cx, 102, buf);
    if (w.day[d].rain10 >= 1) snprintf(buf, sizeof buf, "%d%% · %d.%d mm", w.day[d].pop, w.day[d].rain10 / 10, w.day[d].rain10 % 10);
    else snprintf(buf, sizeof buf, "%s %d%%", LABELS[l][L_RAIN], w.day[d].pop);
    textC(F_S6, cx, 115, buf);
  }
}

// ---------------------------------------------------------------- 25 DAY GRAPH

static void faceWxGraph(const ClockView& v) {
  const int l = L(v);
  char t[8], buf[48];
  fmtHM(v, t, sizeof t);
  text(F_H24, 4, 26, t);
  int after = 6 + textW(F_H24, t);
  if (v.h12) after = text(F_B10, after, 26, ampm(v)) + 2;
  const WeatherView& w = v.wx;
  batteryIcon(v, after + 30 + (v.charging ? 8 : 0), 3);
  if (!w.valid || w.nHours < 2) { textR(F_B10, W - 4, 22, DAYS_SHORT[l][v.wday]); noWeather(v, W / 2, 76); return; }
  char tn[12];
  tStr(w.temp10, tn, sizeof tn);
  textR(F_H24, W - 4, 26, tn);
  const int tw = textW(F_H24, tn);
  weatherIcon(w.code, w.isDay, W - 4 - tw - 14, 15, 22);
  textR(F_S6, W - 4 - tw - 30, 26, wxName(l, w.code));
  // the next hours: temperature line over rain-chance bars
  const int gx = 22, gy = 38, gw = W - gx - 4, gh = 66;
  int lo = 9999, hi = -9999;
  for (int i = 0; i < w.nHours; i++) { lo = lo < w.hTemp10[i] ? lo : w.hTemp10[i]; hi = hi > w.hTemp10[i] ? hi : w.hTemp10[i]; }
  int lo1 = (int)floorf(lo / 10.0f) - 1, hi1 = (int)ceilf(hi / 10.0f) + 1;
  if (hi1 - lo1 < 4) { hi1 = lo1 + 4; }
  const float step = (float)gw / (w.nHours - 1);
  auto X = [&](int i) { return gx + i * step; };
  auto Y = [&](int t10) { return gy + gh - (t10 / 10.0f - lo1) * gh / (hi1 - lo1); };
  for (int i = 0; i < w.nHours; i++) {  // rain bars
    const int bh = w.hPop[i] * (gh - 2) / 100;
    if (bh <= 0) continue;
    setPattern(QUARTER);
    fill((int)(X(i) - step / 2) + 1, gy + gh - bh, (int)step - 1 > 1 ? (int)step - 1 : 1, bh, BLACK);
    setPattern(SOLID);
  }
  for (int i = 0; i < w.nHours; i++)  // hour ticks
    if (w.hHour[i] % 6 == 0) {
      dotted((int)X(i), gy, (int)X(i), gy + gh, 3, BLACK);
      snprintf(buf, sizeof buf, "%d", v.h12 ? (w.hHour[i] % 12 == 0 ? 12 : w.hHour[i] % 12) : w.hHour[i]);
      textC(F_S6, (int)X(i), gy + gh + 9, buf);
    }
  hline(gx, gy + gh, gw, BLACK);
  for (int i = 1; i < w.nHours; i++) thick(X(i - 1), Y(w.hTemp10[i - 1]), X(i), Y(w.hTemp10[i]), 2.2f, BLACK);
  // highest and lowest, at their places
  int ih = 0, il = 0;
  for (int i = 0; i < w.nHours; i++) { if (w.hTemp10[i] > w.hTemp10[ih]) ih = i; if (w.hTemp10[i] < w.hTemp10[il]) il = i; }
  tStr(w.hTemp10[ih], buf, sizeof buf);
  int lx = (int)fminf(fmaxf(X(ih), gx + 8), W - 10) - textW(F_B10, buf) / 2;
  textHalo(F_B10, lx, (int)Y(w.hTemp10[ih]) - 5, buf, BLACK, 1);
  tStr(w.hTemp10[il], buf, sizeof buf);
  lx = (int)fminf(fmaxf(X(il), gx + 8), W - 10) - textW(F_B10, buf) / 2;
  textHalo(F_B10, lx, (int)Y(w.hTemp10[il]) + 14, buf, BLACK, 1);
  // the scale
  snprintf(buf, sizeof buf, "%d°", hi1);
  textR(F_S6, gx - 3, gy + 6, buf);
  snprintf(buf, sizeof buf, "%d°", lo1);
  textR(F_S6, gx - 3, gy + gh, buf);
  fillCircle(X(0), Y(w.hTemp10[0]), 3, BLACK);
}

// ---------------------------------------------------------------- 26 WEATHER DIAL

static void faceWxDial(const ClockView& v) {
  const int l = L(v);
  const float cx = 61, cy = 61, r = 58;
  circle((int)cx, (int)cy, (int)r + 1, BLACK);
  for (int i = 0; i < 60; i++) {
    const float a = i * 6 * PI_F / 180;
    if (i % 5 == 0) thick(cx + sinf(a) * (r - 6), cy - cosf(a) * (r - 6), cx + sinf(a) * (r - 1), cy - cosf(a) * (r - 1), 2.4f, BLACK, false);
    else px((int)lroundf(cx + sinf(a) * (r - 2)), (int)lroundf(cy - cosf(a) * (r - 2)), BLACK);
  }
  const WeatherView& w = v.wx;
  // the next 12 hours' weather at their places on the dial
  if (w.valid)
    for (int i = 0; i < w.nHours && i < 12; i++) {
      const float a = (w.hHour[i] % 12) * 30 * PI_F / 180;
      const float ix = cx + sinf(a) * (r - 18), iy = cy - cosf(a) * (r - 18);
      weatherIcon(w.hCode[i], w.hDay[i], ix, iy, 17);
    }
  else
    for (int i = 0; i < 12; i++) {
      char nb[4];
      snprintf(nb, sizeof nb, "%d", i == 0 ? 12 : i);
      const float a = i * 30 * PI_F / 180;
      textC(F_B10, (int)lroundf(cx + sinf(a) * (r - 16)), (int)lroundf(cy - cosf(a) * (r - 16)) + 5, nb);
    }
  const float ma = v.min * 6.0f, ha = (v.hour % 12) * 30.0f + v.min * 0.5f;
  hand(cx, cy, ha, 26, 4, 5.5f, WHITE);
  hand(cx, cy, ha, 26, 4, 3.5f, BLACK);
  hand(cx, cy, ma, 50, 6, 4.2f, WHITE);
  hand(cx, cy, ma, 50, 6, 2.2f, BLACK);
  fillCircle(cx, cy, 4, BLACK);
  fillCircle(cx, cy, 1.5f, WHITE);

  const int rx = 188;
  char buf[48], ub[48], t[12];
  batteryIcon(v, W - 2, H - 10);
  upper(ub, DAYS[l][v.wday], sizeof ub);
  snprintf(buf, sizeof buf, "%s %d", ub, v.mday);
  textC(F_B10, rx, 20, buf);
  if (!w.valid) { fmtHM(v, t, sizeof t); textC(F_NUM28, rx, 60, t); noWeather(v, rx, 86); return; }
  tStr(w.temp10, buf, sizeof buf);
  textC(F_TEMP30, rx, 58, buf);
  const char* name = wxName(l, w.code);
  textC(textW(F_B10, name) <= 120 ? F_B10 : F_S6, rx, 74, name);
  char a[12], b2[12];
  tStr(w.day[0].max10, a, sizeof a);
  tStr(w.day[0].min10, b2, sizeof b2);
  snprintf(buf, sizeof buf, "%s / %s · %s %d%%", a, b2, LABELS[l][L_RAIN], w.day[0].pop);
  textC(F_S6, rx, 88, buf);
  fmtHM(v, t, sizeof t);
  if (v.h12) { strcat(t, " "); strcat(t, ampm(v)); }
  const int tw2 = textW(F_B13, t) + 14;
  roundRect(rx - tw2 / 2, 97, tw2, 19, 4, BLACK, 2);
  textC(F_B13, rx, 112, t);
}

// ---------------------------------------------------------------- 27 DOS WEATHER

static void faceWxDos(const ClockView& v) {
  const int l = L(v);
  titleBar("WEATHER.EXE", "ERROR-DOS");
  char t[8];
  if (v.h12) snprintf(t, sizeof t, "%2d:%02d", hourShown(v), v.min);
  else snprintf(t, sizeof t, "%02d:%02d", v.hour, v.min);
  const int bw = 4, bh = 4, sp = 5;
  int x = 3;
  for (const char* p = t; *p; p++) { blockChar(x, 15, *p, bw, bh, 0, BLACK); x += blockW(*p, bw, 0) + sp; }
  char buf[64], ub[48];
  upper(ub, DAYS_SHORT[l][v.wday], sizeof ub);
  snprintf(buf, sizeof buf, "%s %02d.%02d.%04d", ub, v.mday, v.mon, v.year);
  text(F_MONO9, x + 4, 26, buf);
  if (v.h12) text(F_MONO9, x + 4, 40, ampm(v));
  const WeatherView& w = v.wx;
  int y = 62;
  const int lh = 12;
  upper(ub, w.place, sizeof ub);
  snprintf(buf, sizeof buf, "C:\\>WEATHER %s", w.valid ? ub : "");
  text(F_MONO9, 2, y + 4 - lh, buf);
  batteryIcon(v, W - 3, H - 10);
  if (!w.valid) { text(F_MONO9, 2, y + 4, LABELS[l][L_NOWX]); text(F_MONO9, 2, y + 4 + lh, LABELS[l][L_NOWX2]); return; }
  char a[12], b2[12], f[12];
  tStr(w.temp10, a, sizeof a);
  tStr(w.feels10, f, sizeof f);
  snprintf(buf, sizeof buf, "%-6s%-5s %s", LABELS[l][L_NOW], a, wxName(l, w.code));
  text(F_MONO9, 2, y + 4, buf);
  snprintf(buf, sizeof buf, "%-6s%-5s %s %d km/h %s", LABELS[l][L_FEELS], f, LABELS[l][L_WIND], w.wind, windName(l, w.windDir));
  text(F_MONO9, 2, y + 4 + lh, buf);
  for (int d = 0; d < 2; d++) {
    tStr(w.day[d].max10, a, sizeof a);
    tStr(w.day[d].min10, b2, sizeof b2);
    upper(ub, d == 0 ? LABELS[l][L_TODAY] : DAYS_SHORT[l][(v.wday + 1) % 7], sizeof ub);
    ub[5] = 0;
    snprintf(buf, sizeof buf, "%-6s%s..%-4s%3d%% %s", ub, b2, a, w.day[d].pop, wxName(l, w.day[d].code));
    text(F_MONO9, 2, y + 4 + (2 + d) * lh, buf);
  }
  text(F_MONO9, 2, y + 4 + 4 * lh, "C:\\>");
  fill(2 + textW(F_MONO9, "C:\\>") + 1, y + 4 + 4 * lh - 2, 6, 2, BLACK);
}

// ---------------------------------------------------------------- 28 BIG + WEATHER

static void faceWxBig(const ClockView& v) {
  const int l = L(v);
  char t[8], buf[48], ub[48];
  fmtHM(v, t, sizeof t);
  upper(ub, DAYS[l][v.wday], sizeof ub);
  snprintf(buf, sizeof buf, "%s  %d %s", ub, v.mday, MONTHS_SHORT[l][v.mon - 1]);
  upper(ub, buf, sizeof ub);
  textC(F_B10, W / 2, 12, ub);
  if (v.h12) text(F_B10, 4, 12, ampm(v));
  batTR(v);
  textC(F_FLIP, W / 2, 84, t);
  hline(0, 90, W, BLACK);
  const WeatherView& w = v.wx;
  if (!w.valid) { noWeather(v, W / 2, 104); return; }
  weatherIcon(w.code, w.isDay, 15, 106, 26);
  tStr(w.temp10, buf, sizeof buf);
  const int e = text(F_H24, 32, 118, buf);
  const char* name = wxName(l, w.code);
  text(textW(F_B10, name) <= W - e - 70 ? F_B10 : F_S6, e + 6, 104, name);
  char a[12], b2[12];
  tStr(w.day[0].max10, a, sizeof a);
  tStr(w.day[0].min10, b2, sizeof b2);
  snprintf(buf, sizeof buf, "%s / %s", a, b2);
  textR(F_B13, W - 3, 108, buf);
  snprintf(buf, sizeof buf, "%s %d%% · %s %d", LABELS[l][L_RAIN], w.day[0].pop, LABELS[l][L_WIND], w.wind);
  text(F_S6, e + 6, 117, buf);
}

// ---------------------------------------------------------------- art: only the time and the forecast

enum { WT_CLEAR, WT_PARTLY, WT_CLOUDY, WT_FOG, WT_DRIZZLE, WT_RAIN, WT_SNOW, WT_THUNDER };
static int wtype(int code) {
  const int k = wxIndex(code);
  if (k == 0) return WT_CLEAR;
  if (k <= 2) return WT_PARTLY;
  if (k == 3) return WT_CLOUDY;
  if (k == 4) return WT_FOG;
  if (k == 5 || k == 6) return WT_DRIZZLE;
  if ((k >= 11 && k <= 14) || k == 17) return WT_SNOW;
  if (k >= 18) return WT_THUNDER;
  return WT_RAIN;
}
// how much a type "counts" when a few hours are summed up in one
static int wtWeight(int t) {
  static const int Wt[8] = {0, 1, 2, 3, 4, 5, 6, 7};
  return Wt[t];
}
static bool wtWet(int t) { return t == WT_DRIZZLE || t == WT_RAIN || t == WT_THUNDER || t == WT_SNOW; }

// fixed pseudo-random numbers (the same every minute: no needless e-paper changes)
static uint32_t hsh(int x, int y, int s) {
  uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)s * 2246822519u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}
static float rnd(int x, int y, int s) { return (hsh(x, y, s) & 0xFFFF) / 65535.0f; }

static int artN(const WeatherView& w) { return w.nHours < 24 ? w.nHours : 24; }
static float tempAt(const WeatherView& w, float i) {  // tenths of a degree, i hours from now (between the hours: in between)
  const int n = artN(w);
  if (i <= 0) return (float)w.hTemp10[0];
  if (i >= n - 1) return (float)w.hTemp10[n - 1];
  const int a = (int)i;
  const float f = i - a;
  return w.hTemp10[a] * (1 - f) + w.hTemp10[a + 1] * f;
}
static float popAt(const WeatherView& w, float i) {
  const int n = artN(w);
  if (i <= 0) return (float)w.hPop[0];
  if (i >= n - 1) return (float)w.hPop[n - 1];
  const int a = (int)i;
  const float f = i - a;
  return w.hPop[a] * (1 - f) + w.hPop[a + 1] * f;
}
static void tempRange(const WeatherView& w, int n, int& lo, int& hi, int& ilo, int& ihi) {
  lo = 32767; hi = -32767; ilo = ihi = 0;
  for (int i = 0; i < n; i++) {
    if (w.hTemp10[i] < lo) { lo = w.hTemp10[i]; ilo = i; }
    if (w.hTemp10[i] > hi) { hi = w.hTemp10[i]; ihi = i; }
  }
  if (hi - lo < 20) { const int m = (hi + lo) / 2; lo = m - 10; hi = m + 10; }  // a flat day still has some shape
}
static float norm(float t10, int lo, int hi) { return (t10 - lo) / (float)(hi - lo); }

static void artTime(const ClockView& v, char* b, int n) {
  if (v.h12) snprintf(b, n, "%d:%02d", hourShown(v), v.min);
  else snprintf(b, n, "%02d:%02d", v.hour, v.min);
}
static void artFallback(const ClockView& v) {
  char t[8];
  artTime(v, t, sizeof t);
  textC(F_HUGE, W / 2, H - 14, t);
  textC(F_S6, W / 2, H - 3, LABELS[L(v)][L_NOWX]);
}
static void star(int x, int y, int r) {
  hline(x - r, y, 2 * r + 1, BLACK);
  vline(x, y - r, 2 * r + 1, BLACK);
}
// runs of hours that have clouds: one cloud every few hours, a sun or a moon over the first clear stretch
static void skyRuns(const WeatherView& w, int n, float (*X)(int, int), int y, float size, bool sunToo) {
  bool sunDone = false, moonDone = false;
  for (int i = 0; i < n; i++) {
    const int t = wtype(w.hCode[i]);
    const float x = X(i, n);
    if (t != WT_CLEAR && t != WT_FOG && i % 3 == 0)
      cloud(x, y + (i % 2) * 5, size * (t == WT_PARTLY ? 0.75f : 1.0f), (t >= WT_RAIN || t == WT_DRIZZLE) ? 1 : 0);
    if (sunToo && (t == WT_CLEAR || t == WT_PARTLY)) {
      if (w.hDay[i] && !sunDone && i + 1 < n) { sun(x + 6, y - 2, size * 1.05f); sunDone = true; }
      if (!w.hDay[i] && !moonDone && i + 1 < n) { moon(x + 6, y - 3, size * 0.9f); moonDone = true; }
    }
  }
}

// ---------------------------------------------------------------- 29 SKYLINE: every building an hour, as tall as it's warm

static float skyX(int i, int n) { const int bw = W / n; return (W - bw * n) / 2 + i * bw + bw / 2.0f; }

static void faceSkyline(const ClockView& v) {
  const WeatherView& w = v.wx;
  if (!w.valid || w.nHours < 4) { artFallback(v); return; }
  const int n = artN(w), bw = W / n, x0 = (W - bw * n) / 2;
  int lo, hi, ilo, ihi;
  tempRange(w, n, lo, hi, ilo, ihi);
  int tops[24];
  for (int i = 0; i < n; i++) tops[i] = H - (20 + (int)(norm(w.hTemp10[i], lo, hi) * 33));
  // stars over the clear night hours
  for (int i = 0; i < n; i++) {
    const int t = wtype(w.hCode[i]), x = x0 + i * bw;
    if ((t == WT_CLEAR || t == WT_PARTLY) && !w.hDay[i])
      for (int k = 0; k < 3; k++) {
        const int sx = x + (int)(rnd(i, k, 1) * bw), sy = 3 + (int)(rnd(i, k, 2) * (tops[i] - 10));
        if (k == 0) star(sx, sy, 1); else px(sx, sy, BLACK);
      }
  }
  // the time, high in the sky
  char t[8];
  artTime(v, t, sizeof t);
  textHalo(F_SKY, (W - textW(F_SKY, t)) / 2, 44, t, BLACK, 2);
  // the weather sits on the roofs: a cloud per 3 hours, rain or snow falling from it
  bool sunDone = false, moonDone = false;
  for (int g = 0; g * 3 < n; g++) {
    int worst = WT_CLEAR, top = H, day = 0;
    for (int i = g * 3; i < g * 3 + 3 && i < n; i++) {
      const int ty = wtype(w.hCode[i]);
      if (wtWeight(ty) > wtWeight(worst)) worst = ty;
      if (tops[i] < top) top = tops[i];
      day += w.hDay[i];
    }
    const float cx = x0 + (g * 3 + 1.5f) * bw, cy = top - 17;
    if (worst == WT_CLEAR || worst == WT_FOG) {
      if (worst == WT_CLEAR && day >= 2 && !sunDone) { sun(cx, cy, 20); sunDone = true; }
      if (worst == WT_CLEAR && day < 2 && !moonDone) { moon(cx, cy, 17); moonDone = true; }
      continue;
    }
    cloud(cx, cy, 24, worst >= WT_DRIZZLE ? 1 : 0);
    const int y0 = (int)cy + 8, y1 = top - 2;
    for (int k = 0; k < 5 && y1 > y0; k++) {
      const int rx = (int)cx - 9 + k * 4 + (int)(rnd(g, k, 3) * 2);
      if (worst == WT_RAIN || worst == WT_THUNDER) for (int y = y0 + k % 2 * 3; y < y1; y += 7) line(rx, y, rx - 1, y + 3, BLACK);
      if (worst == WT_DRIZZLE) for (int y = y0 + k % 2 * 3; y < y1; y += 6) px(rx, y, BLACK);
      if (worst == WT_SNOW) for (int y = y0 + k % 2 * 3; y < y1; y += 6) fill(rx, y, 2, 2, BLACK);
    }
    if (worst == WT_THUNDER) {
      const float b[12] = {cx + 3, cy + 6, cx - 2, cy + 14, cx + 1, cy + 14, cx - 1, cy + 21, cx + 5, cy + 11, cx + 2, cy + 11};
      poly(b, 6, BLACK);
    }
  }
  // the buildings: white with dark windows by day, black with lit windows at night
  for (int i = 0; i < n; i++) {
    const int t = wtype(w.hCode[i]), x = x0 + i * bw, wd = bw - 2, top = tops[i], bh = H - top;
    const int roof = hsh(i, 0, 11) % 4;
    if (roof == 1) vline(x + wd / 2, top - 5, 5, BLACK);
    if (roof == 2) fill(x + 2, top - 3, wd - 4, 3, BLACK);
    if (roof == 3) tri(x, top, x + wd / 2.0f, top - 5, x + wd, top, BLACK);
    if (w.hDay[i]) {
      fill(x, top, wd, bh, WHITE);
      rect(x, top, wd, bh + 1, BLACK);
      for (int wy = top + 4; wy < H - 4; wy += 5)
        for (int wx = x + 2; wx < x + wd - 2; wx += 3) fill(wx, wy, 1, 2, BLACK);
    } else {
      fill(x, top, wd, bh, BLACK);
      for (int wy = top + 4; wy < H - 4; wy += 5)
        for (int wx = x + 2; wx < x + wd - 2; wx += 3)
          if (rnd(wx, wy, 9) > 0.4f) fill(wx, wy, 1, 2, WHITE);
    }
    if (t == WT_SNOW) { fillRound(x - 1, top - 2, wd + 2, 4, 2, WHITE); roundRect(x - 1, top - 2, wd + 2, 4, 2, BLACK); }
    if (t == WT_FOG)
      for (int fy = top + 3; fy < H; fy += 6)
        for (int fx = x - 1; fx < x + bw; fx++) if ((fx + fy) % 3) px(fx, fy, FLIP);
  }
  hline(0, H - 1, W, BLACK);
  // now: a flag on the first building
  vline(x0 + 1, tops[0] - 12, 12, BLACK);
  tri(x0 + 2, tops[0] - 12, x0 + 9, tops[0] - 9, x0 + 2, tops[0] - 6, BLACK);
  // the warmest and the coldest, on their buildings
  char b[12];
  tStr(w.hTemp10[ihi], b, sizeof b);
  int bx = (int)skyX(ihi, n);
  textHalo(F_B10, bx - textW(F_B10, b) / 2, H - 4, b, w.hDay[ihi] ? BLACK : WHITE, 1);
  if (abs(ilo - ihi) > 2) {
    tStr(w.hTemp10[ilo], b, sizeof b);
    bx = (int)skyX(ilo, n);
    textHalo(F_B10, bx - textW(F_B10, b) / 2, H - 4, b, w.hDay[ilo] ? BLACK : WHITE, 1);
  }
}

// ---------------------------------------------------------------- 30 HORIZON: the coming day as a landscape, warm hills

static float hzX(int i, int n) { return i * (W - 1) / (float)(n - 1); }

static void faceHorizon(const ClockView& v) {
  const WeatherView& w = v.wx;
  if (!w.valid || w.nHours < 4) { artFallback(v); return; }
  const int n = artN(w);
  int lo, hi, ilo, ihi;
  tempRange(w, n, lo, hi, ilo, ihi);
  const float xs = (W - 1) / (float)(n - 1);
  int ground[W], back[W];
  for (int x = 0; x < W; x++) {
    ground[x] = 50 + (int)((1 - norm(tempAt(w, x / xs), lo, hi)) * 28);
    back[x] = ground[x] - 10 - (int)(7 * (0.5f + 0.5f * sinf(x * 0.06f + 1)));
  }
  // weather in the sky, per hour
  for (int x = 0; x < W; x++) {
    const int i = (int)lroundf(x / xs);
    const int t = wtype(w.hCode[i]);
    if ((t == WT_CLEAR || t == WT_PARTLY) && !w.hDay[i]) {
      if (rnd(x, 0, 21) < 0.10f) {
        const int sy = 4 + (int)(rnd(x, 1, 22) * (back[x] - 12));
        if (rnd(x, 2, 23) < 0.25f) star(x, sy, 1); else px(x, sy, BLACK);
      }
    }
    if ((t == WT_RAIN || t == WT_THUNDER) && x % 4 == 0 && rnd(x, 3, 24) * 100 < w.hPop[i] + 20) {
      const int sy = 26 + (int)(rnd(x, 4, 25) * 8);
      for (int y = sy; y < back[x] - 2; y += 9) line(x, y, x - 2, y + 5, BLACK);
    }
    if (t == WT_DRIZZLE && x % 5 == 0)
      for (int y = 28 + (x % 3) * 3; y < back[x] - 2; y += 8) px(x, y, BLACK);
    if (t == WT_SNOW && x % 5 == 0)
      for (int y = 28 + (int)(rnd(x, 5, 26) * 6); y < back[x] - 3; y += 10) fill(x + (y / 10) % 3 - 1, y, 2, 2, BLACK);
    if (t == WT_FOG)
      for (int k = 1; k <= 3; k++) if ((x / 3 + k) % 3) px(x, back[x] - 3 * k - 1, BLACK);
  }
  skyRuns(w, n, hzX, 16, 30, true);
  // the far ridge, grey, then the near hills, black
  for (int x = 0; x < W; x++) {
    setPattern(HALF);
    vline(x, back[x], ground[x] - back[x], BLACK);
    setPattern(SOLID);
    vline(x, ground[x], H - ground[x], BLACK);
  }
  // a little house at "now"
  const int hx = 6, hy = ground[hx + 3];
  fill(hx, hy - 5, 7, 5, BLACK);
  tri(hx - 1, hy - 5, hx + 3.5f, hy - 9, hx + 8, hy - 5, BLACK);
  // the warmest and the coldest, on the hills
  char b[12];
  tStr(w.hTemp10[ihi], b, sizeof b);
  int lx = (int)fminf(fmaxf(hzX(ihi, n), 12), W - 12);
  textHalo(F_B10, lx - textW(F_B10, b) / 2, back[lx] - 4, b, BLACK, 1);
  tStr(w.hTemp10[ilo], b, sizeof b);
  lx = (int)fminf(fmaxf(hzX(ilo, n), 12), W - 12);
  if (abs(ilo - ihi) > 3) textHalo(F_B10, lx - textW(F_B10, b) / 2, back[lx] - 4, b, BLACK, 1);
  // the time, cut into the land
  char t[8];
  artTime(v, t, sizeof t);
  textC(F_NUM40, W / 2, H - 4, t, WHITE);
}

// ---------------------------------------------------------------- 31 ENSO: a brush circle over the next 11 hours

static void lowerUtf8(char* d, const char* s, int n) {
  int i = 0;
  for (; *s && i < n - 1; s++) {
    unsigned char c = (unsigned char)*s;
    if (c >= 'A' && c <= 'Z') c += 32;
    if ((c == 0x84 || c == 0x96 || c == 0x9C) && i > 0 && (unsigned char)d[i - 1] == 0xC3) c += 0x20;
    d[i++] = (char)c;
  }
  d[i] = 0;
}

static void ensoMark(int t, bool day, float x, float y) {
  switch (t) {
    case WT_CLEAR: if (day) sun(x, y, 12); else { star((int)x, (int)y, 2); px((int)x - 2, (int)y - 2, BLACK); } break;
    case WT_PARTLY: case WT_CLOUDY: cloud(x, y + 1, 12, t == WT_CLOUDY ? 1 : 0); break;
    case WT_FOG: hline((int)x - 4, (int)y - 2, 8, BLACK); hline((int)x - 3, (int)y + 1, 7, BLACK); break;
    case WT_DRIZZLE: px((int)x - 2, (int)y - 2, BLACK); px((int)x + 1, (int)y, BLACK); px((int)x - 1, (int)y + 2, BLACK); break;
    case WT_SNOW: fill((int)x - 3, (int)y - 2, 2, 2, BLACK); fill((int)x + 1, (int)y - 1, 2, 2, BLACK); fill((int)x - 1, (int)y + 2, 2, 2, BLACK); break;
    case WT_THUNDER: {
      const float b[12] = {x + 1, y - 5, x - 3, y + 1, x, y + 1, x - 2, y + 6, x + 3, y - 1, x, y - 1};
      poly(b, 6, BLACK);
      break;
    }
    default: line((int)x - 1, (int)y - 4, (int)x - 3, (int)y + 1, BLACK); line((int)x + 3, (int)y - 3, (int)x + 1, (int)y + 2, BLACK); break;
  }
}

static void faceEnso(const ClockView& v) {
  const WeatherView& w = v.wx;
  const float cx = 62, cy = 61, R = 43;
  const float start = (v.hour % 12) * 30.0f + v.min * 0.5f, sweep = 330;
  const int n = w.valid ? (artN(w) < 12 ? artN(w) : 12) : 0;
  int lo = 0, hi = 20, ilo, ihi;
  if (n >= 2) tempRange(w, n, lo, hi, ilo, ihi);
  auto thickAt = [&](float rel) {  // smooth between the hours
    if (n < 2) return 8.0f;
    const float hr = fminf(rel / 30.0f, n - 1);
    const int a = (int)hr;
    const float f = hr - a, s = f * f * (3 - 2 * f);
    const int b2 = a + 1 < n ? a + 1 : a;
    const float t10 = w.hTemp10[a] * (1 - s) + w.hTemp10[b2] * s;
    return 4.0f + norm(t10, lo, hi) * 9.0f;
  };
  // the stroke: starts at "now" on the dial, runs on for 11 hours, thick where it's warm, drying out at the end
  const int NB = 9;  // bristles across the brush
  for (int y = (int)(cy - R - 10); y <= (int)(cy + R + 10); y++)
    for (int x = (int)(cx - R - 10); x <= (int)(cx + R + 10); x++) {
      const float dx = x - cx, dy = y - cy, d = sqrtf(dx * dx + dy * dy);
      float ang = atan2f(dx, -dy) * 57.29578f;
      if (ang < 0) ang += 360;
      const float rel = fmodf(ang - start + 720, 360);
      if (rel > sweep) continue;
      const float th = thickAt(rel);
      const float wob = 0.9f * sinf(rel * 0.031f + 1) + 0.5f * sinf(rel * 0.077f);
      const float off = d - R - wob;
      if (fabsf(off) > th / 2) continue;
      const float frac = rel / sweep;
      const int br = (int)((off / th + 0.5f) * NB);
      // each bristle runs out of ink at its own point; the outer ones first
      const float edge = fabsf(br - (NB - 1) / 2.0f) / ((NB - 1) / 2.0f);
      const float runOut = 0.97f - 0.35f * edge * rnd(br, 0, 71) - 0.12f * rnd(br, 1, 72);
      if (frac > runOut) continue;
      // and starts to skip a bit before that
      const float skip = frac > runOut - 0.3f ? (frac - (runOut - 0.3f)) / 0.3f : 0;
      if (skip > 0 && rnd(br, (int)(rel / 5), 73) < skip * 0.8f) continue;
      px(x, y, BLACK);
    }
  {  // where the brush went down: a round blot
    const float a = start * 3.14159f / 180;
    fillCircle(cx + sinf(a) * R, cy - cosf(a) * R, thickAt(0) / 2 + 1.5f, BLACK);
  }
  // each hour's weather beside the stroke
  for (int i = 0; i < n && i < 12; i++) {
    const float a = (start + i * 30) * 3.14159f / 180;
    ensoMark(wtype(w.hCode[i]), w.hDay[i], cx + sinf(a) * (R + 14), cy - cosf(a) * (R + 14));
  }
  // the time, and a seal with the temperature
  const int rx = 186;
  char t[8], b[32], lw[32];
  artTime(v, t, sizeof t);
  textC(F_SERIF40, rx, 58, t);
  if (!w.valid) { textC(F_S6, rx, 78, LABELS[L(v)][L_NOWX]); return; }
  lowerUtf8(lw, wxName(L(v), w.code), sizeof lw);
  if (textW(F_ITAL11, lw) <= 122) textC(F_ITAL11, rx, 78, lw);
  else textC(F_S6, rx, 77, wxName(L(v), w.code));
  tStr(w.temp10, b, sizeof b);
  const int sw = textW(F_B13, b) + 12 > 26 ? textW(F_B13, b) + 12 : 26;
  fillRound(rx - sw / 2, 88, sw, 26, 3, BLACK);
  rect(rx - sw / 2 + 2, 90, sw - 4, 22, WHITE);
  textC(F_B13, rx, 106, b, WHITE);
}

// ---------------------------------------------------------------- 32 WEATHER TYPE: each digit filled with its 3 hours

static uint8_t artMask[H * STRIDE];
static bool maskAt(int x, int y) {
  if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)H) return false;
  return artMask[y * STRIDE + (x >> 3)] & (0x80 >> (x & 7));
}

static bool texture(int t, bool day, int x, int y, int cx, int cy) {
  switch (t) {
    case WT_CLEAR:
      if (!day) return rnd(x, y, 31) > 0.035f;  // night: black, with stars
      {
        const float dx = x - cx, dy = y - cy, r = sqrtf(dx * dx + dy * dy);
        if (r < 9) return true;
        const int ray = (int)floorf((atan2f(dy, dx) + 3.14159f) / (3.14159f / 9));
        return (ray & 1) == 0;
      }
    case WT_PARTLY:
      if (y < cy) return day ? (((int)floorf((atan2f((float)y - cy, (float)x - cx) + 3.14159f) / (3.14159f / 9))) & 1) == 0
                             : rnd(x, y, 31) > 0.035f;
      // fall through: clouds below
    case WT_CLOUDY: {  // scallops
      const int row = y / 6;
      const float u = (float)((x + (row & 1) * 4) % 8) - 3.5f, vv = (float)(y % 6) - 6;
      return fabsf(sqrtf(u * u + vv * vv) - 4.5f) < 0.75f;
    }
    case WT_FOG: return y % 4 == 0 && ((x / 5 + y / 4) % 3) != 0;
    case WT_DRIZZLE: return ((x + y / 2) % 5 == 0) && (y % 6) < 2;
    case WT_RAIN: return (x + y / 2) % 4 == 0;
    case WT_SNOW: return !(rnd(x, y, 33) < 0.07f || (rnd(x / 3, y / 3, 34) < 0.05f));
    case WT_THUNDER: return ((x + abs((y % 10) - 5)) % 6) == 0;
  }
  return true;
}

static void faceWxType(const ClockView& v) {
  const WeatherView& w = v.wx;
  if (!w.valid || w.nHours < 4) { artFallback(v); return; }
  char t[8];
  artTime(v, t, sizeof t);
  const int tw = textW(F_HUGE, t), x0 = (W - tw) / 2, base = 110;
  text(F_HUGE, x0, base, t, BLACK);
  memcpy(artMask, fb, sizeof artMask);
  clear(WHITE);
  // where each character is, and which 3 hours each digit shows
  int cx0[8], cx1[8], seg[8], nc = 0, x = x0, d = 0;
  for (const char* p = t; *p && nc < 8; p++, nc++) {
    char one[2] = {*p, 0};
    const int aw = textW(F_HUGE, one);
    cx0[nc] = x; cx1[nc] = x + aw; seg[nc] = *p == ':' ? -1 : d++;
    x += aw;
  }
  int segType[4], segTemp[4];
  bool segDay[4];
  for (int k = 0; k < d && k < 4; k++) {
    int best = WT_CLEAR, sum = 0, cnt = 0;
    for (int h = k * 3; h < k * 3 + 3 && h < artN(w); h++) {
      const int ty = wtype(w.hCode[h]);
      if (wtWeight(ty) > wtWeight(best)) best = ty;
      sum += w.hTemp10[h]; cnt++;
    }
    segType[k] = best;
    segTemp[k] = cnt ? sum / cnt : w.temp10;
    segDay[k] = w.hDay[k * 3 + 1 < artN(w) ? k * 3 + 1 : 0];
  }
  for (int y = 0; y < H; y++)
    for (int xx = 0; xx < W; xx++) {
      if (!maskAt(xx, y)) continue;
      const bool edge = !maskAt(xx - 1, y) || !maskAt(xx + 1, y) || !maskAt(xx, y - 1) || !maskAt(xx, y + 1);
      int c = 0;
      while (c < nc - 1 && xx >= cx1[c]) c++;
      bool ink = true;
      if (!edge && seg[c] >= 0 && seg[c] < 4) ink = texture(segType[seg[c]], segDay[seg[c]], xx, y, (cx0[c] + cx1[c]) / 2, base - 50);
      if (ink) px(xx, y, BLACK);
    }
  // above each digit when, below it how warm
  static const char* const WHEN[4] = {"0-3H", "3-6H", "6-9H", "9-12H"};
  char b[12];
  for (int c = 0; c < nc; c++) {
    if (seg[c] < 0 || seg[c] > 3) continue;
    const int mx = (cx0[c] + cx1[c]) / 2;
    textC(F_S6, mx, 8, WHEN[seg[c]]);
    tStr(segTemp[seg[c]], b, sizeof b);
    textC(F_B10, mx, H - 1, b);
  }
}

// ---------------------------------------------------------------- 33 TOPO: the forecast as a contour map

static int8_t topoLev[H][W];

static void faceTopo(const ClockView& v) {
  const WeatherView& w = v.wx;
  if (!w.valid || w.nHours < 4) { artFallback(v); return; }
  const int n = artN(w);
  int lo, hi, ilo, ihi;
  tempRange(w, n, lo, hi, ilo, ihi);
  const float xs = (W - 1) / (float)(n - 1);
  int minL = 127, maxL = -127;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      const float hx = norm(tempAt(w, x / xs), lo, hi);
      const float dy = (y - 64) / 66.0f;
      const float f = 1.4f * hx * (1 - dy * dy) + 0.3f * sinf(x * 0.05f + 1.6f * sinf(y * 0.045f)) + 0.2f * sinf(y * 0.11f - x * 0.025f + 1);
      const int l = (int)floorf(f * 8);
      topoLev[y][x] = (int8_t)l;
      if (l < minL) minL = l;
      if (l > maxL) maxL = l;
    }
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      const int l = topoLev[y][x];
      const int i = (int)lroundf(x / xs);
      const int t = wtype(w.hCode[i]);
      bool ink = (x + 1 < W && topoLev[y][x + 1] != l) || (y + 1 < H && topoLev[y + 1][x] != l);
      if (!ink && l % 4 == 0 && ((x > 0 && topoLev[y][x - 1] != l) || (y > 0 && topoLev[y - 1][x] != l))) ink = true;  // index lines
      if (!ink) {
        if (wtWet(t) && t != WT_SNOW && l <= minL + 1 && ((x + y) & 1) == 0 && (y & 1) == 0) ink = true;   // rain fills the valleys
        if (t == WT_SNOW && l >= maxL - 1 && rnd(x, y, 41) < 0.06f) ink = true;                             // snow on the tops
        if (t == WT_CLOUDY && (x % 3 == 0) && (y % 3 == 0)) ink = true;                                     // cloud shadow
        if (t == WT_FOG && y % 5 == 0 && (x / 3) % 2) ink = true;
        if (t == WT_THUNDER && rnd(x, y, 42) < 0.05f) ink = true;
      }
      if (ink) px(x, y, BLACK);
    }
  // the warmest hour: a summit, the coldest: a hollow
  char b[12];
  int sx = (int)fminf(fmaxf(ihi * xs, 10), W - 10);
  tri(sx - 5, 70, sx, 61, sx + 5, 70, BLACK);
  tStr(w.hTemp10[ihi], b, sizeof b);
  textHalo(F_B10, sx - textW(F_B10, b) / 2, 59, b, BLACK, 1);
  sx = (int)fminf(fmaxf(ilo * xs, 10), W - 10);
  if (abs(ilo - ihi) > 2) {
    ring(sx, 68, 2, 4.5f, BLACK);
    tStr(w.hTemp10[ilo], b, sizeof b);
    textHalo(F_B10, sx - textW(F_B10, b) / 2, 86, b, BLACK, 1);
  }
  // the legend: the time
  char t[8];
  artTime(v, t, sizeof t);
  const int bw = textW(F_NUM28, t) + 16;
  fill(3, 3, bw, 38, WHITE);
  rect(3, 3, bw, 38, BLACK, 2);
  rect(6, 6, bw - 6, 32, BLACK);
  textC(F_NUM28, 3 + bw / 2, 36, t);
  // a compass rose: where the wind blows to
  const float ccx = W - 15, ccy = H - 15, cr = 11;
  fillCircle(ccx, ccy, cr + 2, WHITE);
  circle((int)ccx, (int)ccy, (int)cr, BLACK);
  const float a = (w.windDir + 180) * 3.14159f / 180;
  const float ax = sinf(a), ay = -cosf(a);
  tri(ccx + ax * (cr - 2), ccy + ay * (cr - 2), ccx - ay * 3, ccy + ax * 3, ccx + ay * 3, ccy - ax * 3, BLACK);
  thick(ccx, ccy, ccx - ax * (cr - 3), ccy - ay * (cr - 3), 1.2f, BLACK);
  textC(F_S6, (int)ccx, (int)(ccy - cr - 3), "N");
}

// ---------------------------------------------------------------- 34 HALFTONE: dots as big as it's warm, rain rising as strokes

static void faceHalftone(const ClockView& v) {
  const WeatherView& w = v.wx;
  if (!w.valid || w.nHours < 4) { artFallback(v); return; }
  const int n = artN(w);
  int lo, hi, ilo, ihi;
  tempRange(w, n, lo, hi, ilo, ihi);
  const float pitch = 7;
  for (int r = 0; r * pitch < H + pitch; r++)
    for (int c = -1; c * pitch < W + pitch; c++) {
      const float x = 3 + c * pitch + (r & 1) * pitch / 2, y = 3 + r * pitch;
      const float hr = fminf(fmaxf(x / W * (n - 1), 0), n - 1);
      const int i = (int)lroundf(hr);
      const int t = wtype(w.hCode[i]);
      const float rad = 0.6f + norm(tempAt(w, hr), lo, hi) * 2.7f;
      const float wetTop = H - popAt(w, hr) / 100.0f * H * 0.9f;
      if (wtWet(t) && y > wetTop) {
        if (t == WT_SNOW) { star((int)x, (int)y, (int)fmaxf(1, rad)); }
        else thick(x + 1.2f, y - rad - 0.8f, x - 1.2f, y + rad + 0.8f, 1.3f, BLACK);
      } else if (t == WT_CLOUDY || t == WT_FOG) {
        ring(x, y, rad - 1.1f, rad + 0.3f, BLACK);
      } else {
        fillCircle(x, y, rad, BLACK);
      }
    }
  // the time, hollow, on top
  char t[8];
  artTime(v, t, sizeof t);
  const int tx = (W - textW(F_HUGE, t)) / 2, ty = 108;
  for (int dy = -3; dy <= 3; dy++)
    for (int dx = -3; dx <= 3; dx++)
      if (dx * dx + dy * dy <= 9) text(F_HUGE, tx + dx, ty + dy, t, WHITE);
  for (int dy = -2; dy <= 2; dy++)
    for (int dx = -2; dx <= 2; dx++)
      if (dx * dx + dy * dy <= 4) text(F_HUGE, tx + dx, ty + dy, t, BLACK);
  text(F_HUGE, tx, ty, t, WHITE);
  // now and in a day
  char b[24], tb[12];
  tStr(w.hTemp10[0], tb, sizeof tb);
  snprintf(b, sizeof b, "%s %s", LABELS[L(v)][L_NOW], tb);
  int bw = textW(F_S6, b) + 6;
  fill(0, H - 9, bw, 9, WHITE);
  text(F_S6, 3, H - 2, b);
  tStr(w.hTemp10[n - 1], tb, sizeof tb);
  snprintf(b, sizeof b, "+%dH %s", n - 1, tb);
  bw = textW(F_S6, b) + 6;
  fill(W - bw, H - 9, bw, 9, WHITE);
  textR(F_S6, W - 3, H - 2, b);
}

// ---------------------------------------------------------------- dispatch

void drawFace(int style, const ClockView& v) {
  clear(WHITE);
  setPattern(SOLID);
  switch (style) {
    case S_BIG: faceBig(v); break;
    case S_DOS: faceDos(v); break;
    case S_CLASSIC: faceClassic(v); break;
    case S_ANALOG: faceAnalog(v); break;
    case S_BAUHAUS: faceBauhaus(v); break;
    case S_FLIP: faceFlip(v); break;
    case S_SEGMENT: faceSegment(v); break;
    case S_MATRIX: faceMatrix(v); break;
    case S_NIXIE: faceNixie(v); break;
    case S_WORDS: faceWords(v); break;
    case S_GRID: faceGrid(v); break;
    case S_BINARY: faceBinary(v); break;
    case S_ROMAN: faceRoman(v); break;
    case S_SERIF: faceSerif(v); break;
    case S_POSTER: facePoster(v); break;
    case S_CALENDAR: faceCalendar(v); break;
    case S_PROGRESS: faceProgress(v); break;
    case S_RINGS: faceRings(v); break;
    case S_SUN: faceSun(v); break;
    case S_WORLD: faceWorld(v); break;
    case S_GEEK: faceGeek(v); break;
    case S_DOTS: faceDots(v); break;
    case S_WEATHER: faceWeather(v); break;
    case S_FORECAST: faceForecast(v); break;
    case S_WXGRAPH: faceWxGraph(v); break;
    case S_WXDIAL: faceWxDial(v); break;
    case S_WXDOS: faceWxDos(v); break;
    case S_WXBIG: faceWxBig(v); break;
    case S_SKYLINE: faceSkyline(v); break;
    case S_HORIZON: faceHorizon(v); break;
    case S_ENSO: faceEnso(v); break;
    case S_WXTYPE: faceWxType(v); break;
    case S_TOPO: faceTopo(v); break;
    case S_HALFTONE: faceHalftone(v); break;
    default: faceBig(v); break;
  }
  setPattern(SOLID);
  tag(v.note);
}

void drawNotSet(const ClockView& v) {
  clear(WHITE);
  titleBar("CLOCK.EXE", "ERROR-DOS");
  textC(F_NUM40, W / 2, 58, "--:--");
  textC(F_B10, W / 2, 74, LABELS[L(v)][L_NOTSET]);
  if (v.syncing && v.wifi && *v.wifi) {
    char b[64];
    snprintf(b, sizeof b, "WIFI %s ...", v.wifi);
    textC(F_M8, W / 2, 92, b);
  } else {
    textC(F_M8, W / 2, 92, "USB + Chrome: error.blue/eink  >  SET TIME");
  }
  textC(F_M8, W / 2, 108, "or press the dial: SET TIME / WIFI");
  batteryIcon(v, W - 3, 15);
  tag(v.note);
}

// ---------------------------------------------------------------- menu, boot, info

void drawMenu(const MenuView& m) {
  clear(WHITE);
  fill(0, 0, W, 12, BLACK);
  text8(3, 2, m.title, 1, WHITE);
  char pos[12];
  snprintf(pos, sizeof pos, "%d/%d", m.sel + 1, m.n);
  text8(W - 3 - text8W(pos), 2, pos, 1, WHITE);
  const int rows = 7, lh = 14, y0 = 14;
  for (int i = 0; i < rows && m.top + i < m.n; i++) {
    const int k = m.top + i;
    const int y = y0 + i * lh;
    const bool sel = k == m.sel;
    if (sel) fill(0, y, W - 6, lh - 1, BLACK);
    const int ink = sel ? WHITE : BLACK;
    text(F_B10, 5, y + 11, m.item[k].label, ink);
    if (m.item[k].value[0]) {
      const int vw = textW(F_B10, m.item[k].value);
      if (sel && m.editing) {
        fill(W - 12 - vw - 4, y + 1, vw + 8, lh - 3, WHITE);
        textR(F_B10, W - 12, y + 11, m.item[k].value, BLACK);
      } else {
        textR(F_B10, W - 12, y + 11, m.item[k].value, ink);
      }
    }
  }
  // scroll bar
  if (m.n > rows) {
    const int th = (rows * lh) * rows / m.n, ty = y0 + (rows * lh - th) * m.top / (m.n - rows);
    vline(W - 3, y0, rows * lh, BLACK);
    fill(W - 5, ty, 5, th, BLACK);
  }
  hline(0, H - 11, W, BLACK);
  text(F_S6, 4, H - 3, m.hint ? m.hint : "");
}

void drawBoot(const BootView& b) {
  clear(BLACK);
  for (int i = 0; i < b.n && i < 10; i++) text8(3, 4 + i * 11, b.lines[i], 1, WHITE);
}

void drawInfo(const char* title, const char* const* keys, const char* const* vals, int n, const char* foot) {
  clear(WHITE);
  fill(0, 0, W, 12, BLACK);
  text8(3, 2, title, 1, WHITE);
  for (int i = 0; i < n && i < 8; i++) {
    const int y = 24 + i * 12;
    text(F_B10, 4, y, keys[i]);
    text(F_M8, 74, y, vals[i]);
  }
  hline(0, H - 11, W, BLACK);
  text(F_S6, 4, H - 3, foot ? foot : "");
}
