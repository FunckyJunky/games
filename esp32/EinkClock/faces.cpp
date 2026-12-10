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
  "BIG", "SIDE", "NEXT HOURS", "BLACK BAND", "STATION", "SERIF", "FLIP", "RAIN",
  "WEATHER", "FORECAST", "DAY GRAPH", "WEATHER DIAL", "DOS WEATHER",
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
enum { L_NOTSET, L_FEELS, L_RAIN, L_WIND, L_TODAY, L_TOMORROW, L_NOW, L_NOWX, L_NOWX2, L_HUM,
       L_DRYAT, L_RAINAT, L_SNOWAT, L_DRY12, NLABELS };
static const char* const LABELS[NLANGS][NLABELS] = {
  {"TIME NOT SET", "FEELS", "RAIN", "WIND", "TODAY", "TOMORROW", "NOW", "NO WEATHER YET", "WiFi: error.blue/eink", "HUM",
   "DRY AT", "RAIN AT", "SNOW AT", "DRY NEXT 12 HOURS"},
  {"TIJD NIET INGESTELD", "GEVOEL", "REGEN", "WIND", "VANDAAG", "MORGEN", "NU", "NOG GEEN WEER", "WiFi: error.blue/eink", "VOCHT",
   "DROOG OM", "REGEN OM", "SNEEUW OM", "12 UUR DROOG"},
  {"ZEIT NICHT GESTELLT", "GEFÜHLT", "REGEN", "WIND", "HEUTE", "MORGEN", "JETZT", "NOCH KEIN WETTER", "WLAN: error.blue/eink", "FEUCHTE",
   "TROCKEN UM", "REGEN UM", "SCHNEE UM", "12 STD. TROCKEN"},
};
static int L(const ClockView& v) { return v.lang >= 0 && v.lang < NLANGS ? v.lang : 0; }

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

static void saveMoon(int cx, int cy) {  // power save: a crescent, 9 px
  fillCircle(cx, cy, 4.4f, BLACK);
  fillCircle(cx + 2.3f, cy - 1.6f, 3.7f, WHITE);
}
// the battery: a 19x9 body with a nub, 1-3 bars (low, medium, full), a bolt in front while charging, a moon in
// front of all that in power save. Drawn on a white patch so it reads over patterns.
int batteryIcon(const ClockView& v, int rx, int y) {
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

static int batteryW(const ClockView& v) { return v.bat < 0 ? (v.saving ? 11 : 0) : 21 + (v.charging ? 8 : 0) + (v.saving ? 11 : 0); }

// ---------------------------------------------------------------- drawing helpers the faces share

static void hand(float cx, float cy, float angDeg, float len, float back, float w, int ink) {
  const float a = angDeg * PI_F / 180;
  const float sx = sinf(a), cy_ = -cosf(a);
  thick(cx - sx * back, cy - cy_ * back, cx + sx * len, cy + cy_ * len, w, ink);
}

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

// ---------------------------------------------------------------- 9 WEATHER

static void faceWeather(const ClockView& v) {
  const int l = L(v);
  char t[8], buf[48], ub[48];
  fmtHM(v, t, sizeof t);
  if (v.date) {
    text(F_NUM40, 4, 44, t);
    if (v.h12) text(F_S6, 6 + textW(F_NUM40, t), 44, ampm(v));
    upper(ub, DAYS[l][v.wday], sizeof ub);
    textR(F_B10, W - 4, 17, ub);
    dateLong(v, buf, sizeof buf, false, false);
    upper(ub, buf, sizeof ub);
    textR(F_M8, W - 4, 31, ub);
    batteryIcon(v, W - 3, 36);
  } else {
    const int tw = textW(F_NUM40, t);
    textC(F_NUM40, W / 2, 44, t);
    if (v.h12) text(F_S6, W / 2 + tw / 2 + 3, 44, ampm(v));
    batteryIcon(v, W - 3, 3);
  }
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

// ---------------------------------------------------------------- 10 FORECAST

static void faceForecast(const ClockView& v) {
  const int l = L(v);
  char t[8], buf[48], ub[48];
  fmtHM(v, t, sizeof t);
  text(F_H24, 4, 26, t);
  int after = 6 + textW(F_H24, t);
  if (v.h12) after = text(F_B10, after, 26, ampm(v)) + 2;
  const WeatherView& w = v.wx;
  upper(ub, DAYS[l][v.wday], sizeof ub);
  if (v.date) snprintf(buf, sizeof buf, "%s %d", ub, v.mday);
  else buf[0] = 0;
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
  batteryIcon(v, after + 9 + batteryW(v), 3);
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

// ---------------------------------------------------------------- 11 DAY GRAPH

static void faceWxGraph(const ClockView& v) {
  const int l = L(v);
  char t[8], buf[48];
  fmtHM(v, t, sizeof t);
  text(F_H24, 4, 26, t);
  int after = 6 + textW(F_H24, t);
  if (v.h12) after = text(F_B10, after, 26, ampm(v)) + 2;
  const WeatherView& w = v.wx;
  batteryIcon(v, after + 9 + batteryW(v), 3);
  if (!w.valid || w.nHours < 2) {
    if (v.date) textR(F_B10, W - 4, 22, DAYS_SHORT[l][v.wday]);
    noWeather(v, W / 2, 76);
    return;
  }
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

// ---------------------------------------------------------------- 12 WEATHER DIAL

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
  batteryIcon(v, W - 2, 2);
  if (v.date) {
    upper(ub, DAYS[l][v.wday], sizeof ub);
    snprintf(buf, sizeof buf, "%s %d", ub, v.mday);
    textC(F_B10, rx, 25, buf);
  }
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

// ---------------------------------------------------------------- 13 DOS WEATHER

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
  if (v.date) {
    upper(ub, DAYS_SHORT[l][v.wday], sizeof ub);
    snprintf(buf, sizeof buf, "%s %02d.%02d.%04d", ub, v.mday, v.mon, v.year);
    text(F_MONO9, x + 4, 26, buf);
  }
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

// ---------------------------------------------------------------- 14 SKYLINE: every building an hour, as tall as it's warm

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

// ---------------------------------------------------------------- 15 HORIZON: the coming day as a landscape, warm hills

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

// ---------------------------------------------------------------- 16 ENSO: a brush circle over the next 11 hours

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

// ---------------------------------------------------------------- 17 WEATHER TYPE: each digit filled with its 3 hours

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

// ---------------------------------------------------------------- 18 TOPO: the forecast as a contour map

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

// ---------------------------------------------------------------- 19 HALFTONE: dots as big as it's warm, rain rising as strokes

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

// ---------------------------------------------------------------- the time big and clear, with the weather

static void dateShort(const ClockView& v, char* b, int n) {  // "THU 10 DEC"
  const int l = L(v);
  if (l == LANG_DE) snprintf(b, n, "%s %d. %s", DAYS_SHORT[l][v.wday], v.mday, MONTHS_SHORT[l][v.mon - 1]);
  else snprintf(b, n, "%s %d %s", DAYS_SHORT[l][v.wday], v.mday, MONTHS_SHORT[l][v.mon - 1]);
}
static const GFXfont* fits(const char* s, int maxW, const GFXfont* a, const GFXfont* b) { return textW(a, s) <= maxW ? a : b; }
static void maxMin(const WeatherView& w, char* b, int n) {  // "7° / 1°" (today)
  char a[12], c[12];
  tStr(w.day[0].max10, a, sizeof a);
  tStr(w.day[0].min10, c, sizeof c);
  snprintf(b, n, "%s / %s", a, c);
}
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

// ---------------------------------------------------------------- 1 BIG: the time as big as it gets, the weather in a line

static void faceBigWx(const ClockView& v) {
  const int l = L(v);
  const WeatherView& w = v.wx;
  char t[8], buf[48], mm[24];
  fmtHM(v, t, sizeof t);
  textC(F_HUGE, W / 2, 101, t);
  const int y = H - 3;
  int x = 3;
  int rx = batteryIcon(v, W - 2, H - 11) - 6;
  if (v.h12) x = text(F_B10, x, y, ampm(v)) + 6;
  if (!w.valid) {
    if (v.date) { dateShort(v, buf, sizeof buf); text(F_B10, x, y, buf); }
    else text(F_B10, x, y, LABELS[l][L_NOWX]);
    return;
  }
  weatherIcon(w.code, w.isDay, x + 9, H - 9, 19);
  x += 21;
  tStr(w.temp10, buf, sizeof buf);
  x = text(F_B13, x, y, buf) + 7;
  maxMin(w, mm, sizeof mm);
  rx = textR(F_B10, rx, y, mm) - textW(F_B10, mm) - 7;  // (textR returns its right end)
  if (v.date) dateShort(v, buf, sizeof buf);
  else snprintf(buf, sizeof buf, "%s", wxName(l, w.code));
  const GFXfont* f = fits(buf, rx - x, F_B10, F_S6);
  if (textW(f, buf) <= rx - x) text(f, x, y, buf);
}

// ---------------------------------------------------------------- 2 SIDE: the time left, the weather in a panel

static void faceSide(const ClockView& v) {
  const int l = L(v);
  const WeatherView& w = v.wx;
  const int px0 = 168, rx = (px0 + W) / 2 + 1;
  char buf[48];
  bigTime(v, F_FLIP, 0, px0 - 2, 84);
  if (v.date) { dateShort(v, buf, sizeof buf); text(F_B10, 6, H - 5, buf); }
  batteryIcon(v, px0 - 7, H - 14);
  vline(px0, 4, H - 8, BLACK);
  vline(px0 + 2, 4, H - 8, BLACK);
  if (!w.valid) {
    textC(F_TEMP30, rx, 66, "--°");
    const char* s2 = LABELS[l][L_NOWX];
    textC(fits(s2, W - px0 - 6, F_B10, F_S6), rx, 86, s2);
    return;
  }
  weatherIcon(w.code, w.isDay, rx, 28, 46);
  tStr(w.temp10, buf, sizeof buf);
  textC(fits(buf, W - px0 - 6, F_TEMP30, F_H24), rx, 82, buf);
  const char* name = wxName(l, w.code);
  textC(fits(name, W - px0 - 6, F_B10, F_S6), rx, 98, name);
  maxMin(w, buf, sizeof buf);
  textC(fits(buf, W - px0 - 6, F_B13, F_B10), rx, 115, buf);
}

// ---------------------------------------------------------------- 3 NEXT HOURS: the time, then now and the next 9 hours

static void faceHours(const ClockView& v) {
  const int l = L(v);
  const WeatherView& w = v.wx;
  char buf[48];
  batteryIcon(v, W - 2, 2);
  if (v.date) { dateShort(v, buf, sizeof buf); text(F_M8, 3, 9, buf); }
  bigTime(v, F_FLIP, 0, W, v.date ? 74 : 72, BLACK, false);
  const int y0 = 80;
  hline(0, y0, W, BLACK);
  if (!w.valid || w.nHours < 10) { noWeather(v, W / 2, 99); return; }
  for (int k = 0; k < 4; k++) {
    const int i = k * 3, x0 = k * W / 4, cw = W / 4;
    if (k) dotted(x0, y0 + 4, x0, H - 3, 2, BLACK);
    if (k == 0) {
      const int lw = textW(F_S6, LABELS[l][L_NOW]) + 6;
      fill(x0 + cw / 2 - lw / 2, y0 + 2, lw, 9, BLACK);
      textC(F_S6, x0 + cw / 2, y0 + 9, LABELS[l][L_NOW], WHITE);
    } else {
      hourLabel(v, w.hHour[i], buf, sizeof buf);
      textC(F_S6, x0 + cw / 2, y0 + 9, buf);
    }
    weatherIcon(w.hCode[i], w.hDay[i], x0 + 17, y0 + 26, 25);
    tStr(k == 0 ? w.temp10 : w.hTemp10[i], buf, sizeof buf);
    text(fits(buf, cw - 34, F_H18, F_B13), x0 + 32, y0 + 33, buf);
  }
}

// ---------------------------------------------------------------- 4 BLACK BAND: white time on black, the weather below

static void faceBand(const ClockView& v) {
  const int l = L(v);
  const WeatherView& w = v.wx;
  char buf[48];
  const int bandH = 86;
  fill(0, 0, W, bandH, BLACK);
  if (v.date) { dateShort(v, buf, sizeof buf); text(F_B10, 5, 13, buf, WHITE); }
  batteryIcon(v, W - 3, 3);
  bigTime(v, F_FLIP, 0, W, 80, WHITE);
  if (!w.valid) { noWeather(v, W / 2, 103); return; }
  weatherIcon(w.code, w.isDay, 19, 104, 32);
  tStr(w.temp10, buf, sizeof buf);
  const int e = text(F_TEMP30, 40, 117, buf) + 8;
  const char* name = wxName(l, w.code);
  text(fits(name, W - e - 3, F_B13, F_B10), e, 102, name);
  char mm[24];
  maxMin(w, mm, sizeof mm);
  snprintf(buf, sizeof buf, "%s  ·  %s %d%%", mm, LABELS[l][L_RAIN], w.day[0].pop);
  if (textW(F_B10, buf) > W - e - 3) snprintf(buf, sizeof buf, "%s", mm);
  text(F_B10, e, 117, buf);
}

// ---------------------------------------------------------------- 5 STATION: a weather station's LCD

static void faceStation(const ClockView& v) {
  const int l = L(v);
  const WeatherView& w = v.wx;
  roundRect(1, 1, W - 2, H - 2, 8, BLACK, 2);
  char t[8], buf[48];
  if (v.h12) snprintf(t, sizeof t, "%2d%02d", hourShown(v), v.min);
  else snprintf(t, sizeof t, "%02d%02d", v.hour, v.min);
  const float dw = 42, dh = 64, th = 8.5f, sk = 5, y = 8;
  const float xs[4] = {16, 66, 136, 186};
  for (int i = 0; i < 4; i++) seg7(xs[i], y, dw, dh, th, sk, segMask(t[i]), true);
  fillCircle(126, y + 19, 4, BLACK);
  fillCircle(123.5f, y + 46, 4, BLACK);
  if (v.h12) text(F_S6, 7, 16, ampm(v));
  for (int x = 6; x < W - 6; x += 3) px(x, 79, BLACK);
  batteryIcon(v, W - 8, 75);
  // the lower line: sky, temperature in segments, max and min, the words
  const int by = 86;
  if (!w.valid) {
    text(F_TEMP30, 46, by + 27, "--°");
    noWeather(v, 170, 98);
    return;
  }
  weatherIcon(w.code, w.isDay, 24, 100, 30);
  tStr(w.temp10, buf, sizeof buf);
  text(fits(buf, 84, F_TEMP30, F_H24), 46, by + 27, buf);
  const int mx = 134;
  char a[12];
  tri(mx, by + 9, mx + 4, by + 2, mx + 8, by + 9, BLACK);
  tStr(w.day[0].max10, a, sizeof a);
  text(F_B10, mx + 11, by + 10, a);
  tri(mx, by + 17, mx + 8, by + 17, mx + 4, by + 24, BLACK);
  tStr(w.day[0].min10, a, sizeof a);
  text(F_B10, mx + 11, by + 25, a);
  const int wx0 = 172, ww = W - 6 - wx0;
  if (v.date) dateShort(v, buf, sizeof buf);
  else snprintf(buf, sizeof buf, "%s %d%%", LABELS[l][L_RAIN], w.day[0].pop);
  text(fits(buf, ww, F_B10, F_S6), wx0, by + 25, buf);
  const char* name = wxName(l, w.code);
  text(fits(name, ww, F_B10, F_S6), wx0, by + 10, name);
}

// ---------------------------------------------------------------- 6 SERIF: the time in a book face, the weather in words

static void faceSerifWx(const ClockView& v) {
  const int l = L(v);
  const WeatherView& w = v.wx;
  batteryIcon(v, W - 2, 2);
  char t[8], buf[64], lw[40], a[12];
  fmtHM(v, t, sizeof t);
  const int tw = textW(F_SERIF, t);
  if (v.h12) {
    const char* ap = v.hour < 12 ? "a.m." : "p.m.";
    const int tx = (W - tw - 3 - textW(F_ITAL11, ap)) / 2;
    text(F_SERIF, tx, 72, t);
    text(F_ITAL11, tx + tw + 3, 72, ap);
  } else {
    textC(F_SERIF, W / 2, 72, t);
  }
  if (w.valid) {
    lowerUtf8(lw, wxName(l, w.code), sizeof lw);
    tStr(w.temp10, a, sizeof a);
    snprintf(buf, sizeof buf, "%s, %s", lw, a);
  } else {
    lowerUtf8(buf, LABELS[l][L_NOWX], sizeof buf);
  }
  const GFXfont* f = fits(buf, W - 50, F_ITAL15, F_ITAL11);
  const int bw = textW(f, buf);
  textC(f, W / 2, 97, buf);
  hline(10, 92, W / 2 - bw / 2 - 18, BLACK);
  hline(W / 2 + bw / 2 + 8, 92, W - 18 - (W / 2 + bw / 2), BLACK);
  if (v.date) {
    dateLong(v, buf, sizeof buf, true, false);
  } else if (w.valid) {
    char c[12];
    tStr(w.day[0].max10, a, sizeof a);
    tStr(w.day[0].min10, c, sizeof c);
    snprintf(buf, sizeof buf, "max %s  ·  min %s", a, c);
  } else {
    buf[0] = 0;
  }
  textC(F_ITAL11, W / 2, 115, buf);
}

// ---------------------------------------------------------------- 7 FLIP: flip cards, the last one the weather

static void faceFlipWx(const ClockView& v) {
  const int l = L(v);
  const WeatherView& w = v.wx;
  char t[8], buf[48];
  if (v.h12) snprintf(t, sizeof t, "%2d%02d", hourShown(v), v.min);
  else snprintf(t, sizeof t, "%02d%02d", v.hour, v.min);
  const int cw = 40, ch = 92, y = 3;
  int x = 3;
  for (int i = 0; i < 4; i++) {
    if (t[i] != ' ') flipCard(x, y, cw, ch, t[i]);
    else { setPattern(QUARTER); fillRound(x, y, cw, ch, 6, BLACK); setPattern(SOLID); }
    x += cw + (i == 1 ? 12 : 4);
  }
  const int mx = 3 + 2 * cw + 4 + 6;
  fillCircle(mx, y + ch / 2 - 13, 3, BLACK);
  fillCircle(mx, y + ch / 2 + 13, 3, BLACK);
  // the weather card
  const int wx0 = x + 2, ww = W - 3 - wx0, wcx = wx0 + ww / 2;
  roundRect(wx0, y, ww, ch, 6, BLACK, 2);
  const int my = y + ch / 2;
  hline(wx0, my, ww, BLACK);
  fill(wx0 - 1, my - 3, 3, 7, BLACK);
  fill(wx0 + ww - 2, my - 3, 3, 7, BLACK);
  if (w.valid) {
    weatherIcon(w.code, w.isDay, wcx, y + 23, 34);
    tStr(w.temp10, buf, sizeof buf);
    textC(fits(buf, ww - 6, F_H24, F_H18), wcx, my + 28, buf);
    maxMin(w, buf, sizeof buf);
    textC(fits(buf, ww - 6, F_B10, F_S6), wcx, y + ch - 6, buf);
  } else {
    textC(F_H24, wcx, my - 10, "--°");
  }
  // under the cards
  const int by = H - 4;
  int lx = 4;
  if (v.h12) lx = text(F_B10, lx, by, ampm(v)) + 8;
  const int rx = batteryIcon(v, W - 3, H - 12) - 6;
  if (v.date) { dateShort(v, buf, sizeof buf); lx = text(F_B10, lx, by, buf) + 10; }
  const char* name = w.valid ? wxName(l, w.code) : LABELS[l][L_NOWX];
  const GFXfont* f = fits(name, rx - lx, F_B10, F_S6);
  if (textW(f, name) <= rx - lx) text(f, lx, by, name);
}

// ---------------------------------------------------------------- 8 RAIN: the time, and when it rains in the next 12 hours

static void faceRain(const ClockView& v) {
  const int l = L(v);
  const WeatherView& w = v.wx;
  char buf[48], hb[16];
  batteryIcon(v, W - 2, 2);
  if (v.date) { dateShort(v, buf, sizeof buf); text(F_M8, 3, 9, buf); }
  bigTime(v, F_FLIP, 0, W, 70, BLACK, false);
  if (!w.valid || w.nHours < 4) { hline(0, 78, W, BLACK); noWeather(v, W / 2, 100); return; }
  const int n = w.nHours < 12 ? w.nHours : 12;
  // the line: now, and what's coming
  const int ly = 88;
  weatherIcon(w.code, w.isDay, 10, ly - 5, 17);
  tStr(w.temp10, buf, sizeof buf);
  int x = text(F_B13, 21, ly, buf) + 6;
  auto wet = [&](int i) { return wtWet(wtype(w.hCode[i])); };
  int j = -1;
  for (int i = 1; i < n && j < 0; i++) if (wet(i) != wet(0)) j = i;
  if (wet(0) && j > 0) { hourLabel(v, w.hHour[j], hb, sizeof hb); snprintf(buf, sizeof buf, "%s %s", LABELS[l][L_DRYAT], hb); }
  else if (wet(0)) snprintf(buf, sizeof buf, "%s", wxName(l, w.code));
  else if (j > 0) {
    hourLabel(v, w.hHour[j], hb, sizeof hb);
    snprintf(buf, sizeof buf, "%s %s", LABELS[l][wtype(w.hCode[j]) == WT_SNOW ? L_SNOWAT : L_RAINAT], hb);
  } else snprintf(buf, sizeof buf, "%s", LABELS[l][L_DRY12]);
  textR(fits(buf, W - x - 3, F_B13, F_B10), W - 3, ly, buf);
  (void)x;
  // a bar per hour: as high as the chance of rain; black when it's meant to rain, grey when not
  const int by = 113, bh = 20, step = (W - 4) / n, bw = step - 3, x0 = (W - step * n) / 2 + 1;
  hline(0, by + 1, W, BLACK);
  for (int i = 0; i < n; i++) {
    const int bx = x0 + i * step;
    const int hgt = w.hPop[i] * bh / 100;
    if (hgt > 0) {
      if (!wet(i)) setPattern(HALF);
      fill(bx, by + 1 - hgt, bw, hgt, BLACK);
      setPattern(SOLID);
      if (wtype(w.hCode[i]) == WT_SNOW) for (int yy = by - hgt + 3; yy < by; yy += 4) px(bx + bw / 2 + (yy & 1), yy, WHITE);
    }
    if (i % 3 == 0) {
      snprintf(hb, sizeof hb, "%d", v.h12 ? (w.hHour[i] % 12 == 0 ? 12 : w.hHour[i] % 12) : w.hHour[i]);
      text(F_S6, bx, H - 1, hb);
    }
  }
}

// ---------------------------------------------------------------- dispatch

void drawFace(int style, const ClockView& v) {
  clear(WHITE);
  setPattern(SOLID);
  switch (style) {
    case S_SIDE: faceSide(v); break;
    case S_HOURS: faceHours(v); break;
    case S_BAND: faceBand(v); break;
    case S_STATION: faceStation(v); break;
    case S_SERIF: faceSerifWx(v); break;
    case S_FLIP: faceFlipWx(v); break;
    case S_RAIN: faceRain(v); break;
    case S_WEATHER: faceWeather(v); break;
    case S_FORECAST: faceForecast(v); break;
    case S_WXGRAPH: faceWxGraph(v); break;
    case S_WXDIAL: faceWxDial(v); break;
    case S_WXDOS: faceWxDos(v); break;
    case S_SKYLINE: faceSkyline(v); break;
    case S_HORIZON: faceHorizon(v); break;
    case S_ENSO: faceEnso(v); break;
    case S_WXTYPE: faceWxType(v); break;
    case S_TOPO: faceTopo(v); break;
    case S_HALFTONE: faceHalftone(v); break;
    default: faceBigWx(v); break;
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
