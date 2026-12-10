#include "views.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "battery.h"
#include "font.h"
#include "gfx.h"

using gfx::W;
using gfx::H;

static void px(int x, int y, bool lit) { gfx::px(x, y, lit); }

// ---------------------------------------------------------------- icons (16 x 16, drawn at 1x, 2x or 4x)

static const char* const ICONS[CAT_COUNT][16] = {
  {"................", ".......##.......", ".....######.....", "....########....", "...##########...", "...##########...",  // other: bell
   "...##########...", "...##########...", "..############..", "..############..", ".##############.", "################",
   "................", "......####......", ".......##.......", "................"},
  {"................", "..###...........", ".#####..........", ".######.........", ".#####..........", "..###...........",  // call
   "..###...........", "..####..........", "...####.........", "....####..###...", ".....#########..", "......#########.",
   "........#######.", "..........####..", "................", "................"},
  {"..........#...#.", "...........#.#..", "............#...", "...........#.#..", "..###.....#...#.", ".#####..........",  // missed call
   ".#####..........", "..###...........", "..###...........", "..####..........", "...####.........", "....####..###...",
   ".....#########..", "......#########.", "........######..", "................"},
  {"................", "................", "................", "................", "..####....####..", ".##..##..##..##.",  // voicemail
   "##....##.##...##", "##....##.##...##", ".##..##..##..##.", "..############..", "..############..", "................",
   "................", "................", "................", "................"},
  {"................", "..############..", ".##############.", "################", "################", "###..##..##..###",  // social
   "###..##..##..###", "################", "################", ".##############.", "..############..", "...###..........",
   "..###...........", ".##.............", "................", "................"},
  {"....#......#....", "....#......#....", "################", "################", "#..............#", "#.##..##..##...#",  // schedule
   "#.##..##..##...#", "#..............#", "#.##..##..##...#", "#.##..##..##...#", "#..............#", "#.##..##.......#",
   "#.##..##.......#", "#..............#", "################", "................"},
  {"................", "................", "################", "##............##", "#.#..........#.#", "#..#........#..#",  // email
   "#...#......#...#", "#....#....#....#", "#.....#..#.....#", "#......##......#", "#..............#", "#..............#",
   "################", "................", "................", "................"},
  {"................", "##############..", "#............#..", "#.#####.####.###", "#.#####......#.#", "#.#####.####.#.#",  // news
   "#.#####......#.#", "#............#.#", "#.##########.#.#", "#............#.#", "#.##########.#.#", "#............#.#",
   "##############.#", ".###############", "................", "................"},
  {"................", "................", "..####....####..", ".######..######.", "################", "################",  // health
   "################", "################", ".##############.", "..############..", "...##########...", "....########....",
   ".....######.....", "......####......", ".......##.......", "................"},
  {"................", "............##..", "............##..", "............##..", "........##..##..", "........##..##..",  // finance
   "........##..##..", "....##..##..##..", "....##..##..##..", "....##..##..##..", "##..##..##..##..", "##..##..##..##..",
   "##..##..##..##..", "................", "################", "................"},
  {"................", ".....######.....", "....########....", "...###....###...", "...##......##...", "...##......##...",  // location
   "...###....###...", "....########....", ".....######.....", "......####......", "......####......", ".......##.......",
   ".......##.......", "................", "...##########...", "................"},
  {"................", ".......##.......", ".......##.......", "......####......", "......####......", "################",  // fun
   ".##############.", "...##########...", "....########....", "....########....", "...####..####...", "...###....###...",
   "..###......###..", "..#..........#..", "................", "................"},
};

static const char* const RUNE[15] = {"....##......", "....###.....", "....##.#....", "#...##..#...", ".#..##...#..",
                                     "..#.##..#...", "...###.#....", "....###.....", "...###.#....", "..#.##..#...",
                                     ".#..##...#..", "#...##..#...", "....##.#....", "....###.....", "....##......"};

static void bitmap(const char* const* rows, int w, int h, int x, int y, int sc, bool lit) {
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++)
      if (rows[j][i] == '#') gfx::fill(x + i * sc, y + j * sc, sc, sc, lit);
}

void iconDraw(int cat, int x, int y, int scale, bool lit) {
  if (cat < 0 || cat >= CAT_COUNT) cat = 0;
  bitmap(ICONS[cat], 16, 16, x, y, scale, lit);
}

// ---------------------------------------------------------------- time

static int64_t daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (int64_t)era * 146097 + (int64_t)doe - 719468;
}

static bool parseDate(const char* d, int& y, int& mo, int& da, int& h, int& mi) {
  if (strlen(d) < 13) return false;
  int s = 0;
  if (sscanf(d, "%4d%2d%2dT%2d%2d%2d", &y, &mo, &da, &h, &mi, &s) < 5) return false;
  return mo >= 1 && mo <= 12 && da >= 1 && da <= 31 && h < 24 && mi < 60;
}

static void clockText(bool h12, int h, int m, char* out, int cap) {
  if (h12) snprintf(out, cap, "%d:%02d %s", h % 12 ? h % 12 : 12, m, h < 12 ? "AM" : "PM");
  else snprintf(out, cap, "%02d:%02d", h, m);
}

static const char* const MON3[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
static const char* const DAY3[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
static const char* const DAYS[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
static const char* const MONTHS[] = {"January", "February", "March", "April", "May", "June", "July", "August",
                                     "September", "October", "November", "December"};

void agoText(const Status& s, const char* date, char* out, int cap) {
  int y, mo, d, h, mi;
  out[0] = 0;
  if (!parseDate(date, y, mo, d, h, mi)) return;
  int64_t days = daysFromCivil(y, mo, d);
  int64_t then = days * 86400 + h * 3600 + mi * 60;
  if (!s.timeOk) { clockText(s.h12, h, mi, out, cap); return; }
  int64_t ago = s.nowLocal - then, today = daysFromCivil(s.year, s.mon, s.mday);
  if (ago < 60) snprintf(out, cap, "NOW");
  else if (ago < 3600) snprintf(out, cap, "%d MIN", (int)(ago / 60));
  else if (days == today) clockText(s.h12, h, mi, out, cap);
  else if (days == today - 1) snprintf(out, cap, "YESTERDAY");
  else if (days > today - 7 && days < today) snprintf(out, cap, "%s", DAY3[(int)((days + 4) % 7 + 7) % 7]);
  else snprintf(out, cap, "%d %s", d, MON3[mo - 1]);
}

// ---------------------------------------------------------------- bars

static const int BAR = 22, FOOT = 286;

// the top bar: light, with dark text: label (DOS letters) on the left, the phone and the board's battery on the right
static void topBar(const Status& s, const char* label, bool showClock, const char* extra = nullptr) {
  gfx::fill(0, 0, W, BAR, true);
  int x = 6;
  if (label) { gfx::textPx(x, 3, label, true); x += 8 * (int)strlen(label) + 8; }
  if (extra) ftDrawFit(F_SMALL, x, 2, 170, extra, false);
  int xr = battery::drawRight(W - 5, 5, px, false, 1) - 8;
  char b[40];
  if (showClock && s.timeOk) {
    clockText(s.h12, s.hh, s.mm, b, sizeof b);
    int w = ftWidth(F_SMALL, b);
    ftDraw(F_SMALL, xr - w, 2, b, false);
    xr -= w + 10;
  }
  if (s.mute) {  // a crossed-out note: no chimes now
    int x0 = xr - 12;
    gfx::fill(x0 + 7, 5, 2, 9, false);
    gfx::fill(x0 + 3, 12, 5, 4, false);
    gfx::fill(x0 + 8, 5, 3, 2, false);
    gfx::line(x0, 4, x0 + 12, 17, false);
    xr = x0 - 8;
  }
  if (s.link == 3 && s.phoneBat >= 0) {
    snprintf(b, sizeof b, "%d%%", s.phoneBat);
    int w = ftWidth(F_SMALL, b);
    ftDraw(F_SMALL, xr - w, 2, b, false);
    xr -= w + 3;
  }
  // Bluetooth: the rune, crossed out with no phone
  bitmap(RUNE, 12, 15, xr - 12, 4, 1, false);
  if (s.link < 3) gfx::line(xr - 13, 18, xr + 1, 3, false), gfx::line(xr - 12, 18, xr + 2, 3, false);
}

// the bottom bar: [KEY] label  [BOOT] label ... (key names light boxes, labels light text)
static int hint(int x, const char* key, const char* label) {
  int kw = 8 * (int)strlen(key) + 6;
  gfx::fill(x, FOOT + 2, kw, 12, true);
  gfx::textSmall(x + 3, FOOT + 4, key, false);
  x += kw + 4;
  gfx::textSmall(x, FOOT + 4, label, true);
  return x + 8 * (int)strlen(label) + 10;
}
static void footRight(const char* s) { gfx::textSmall(W - 4 - 8 * (int)strlen(s), FOOT + 4, s, true); }

static void dots(int x0, int x1, int y, bool lit) {
  for (int x = x0; x < x1; x += 3) gfx::px(x, y, lit);
}

// ---------------------------------------------------------------- home: the clock and the newest one

static void noteCard(const Status& s, const Note* n, int y0) {
  const int x0 = 4, w = W - 8, h = FOOT - 6 - y0;
  gfx::rect(x0, y0, w, h, true);
  gfx::fill(x0 + w, y0 + 3, 3, h, true);  // shadow
  gfx::fill(x0 + 3, y0 + h, w, 3, true);
  if (!n) {
    if (s.link == 3) {
      iconDraw(CAT_OTHER, 22, y0 + (h - 32) / 2, 2, true);
      ftDraw(F_TITLE, 70, y0 + (h - 27) / 2 - 10, "No notifications", true);
      ftDraw(F_SMALL, 70, y0 + (h - 27) / 2 + 18, "New ones pop up here.", true);
    } else {
      bitmap(RUNE, 12, 15, 24, y0 + (h - 30) / 2, 2, true);
      ftDraw(F_TITLE, 70, y0 + 16, s.link == 2 ? "Notifications not shared" : "Phone away", true);
      ftDrawWrapped(F_SMALL, 70, y0 + 44, w - 76, 3, 18,
                    s.link == 2 ? "On the iPhone: Settings > Bluetooth > RLCD NOTIFY (i) > Share System Notifications."
                                : "It reconnects by itself when it is back in reach, with Bluetooth on.",
                    true);
    }
    return;
  }
  iconDraw(n->cat, x0 + 8, y0 + 10, 2, true);
  const int tx = x0 + 48, tw = w - 56;
  char ago[24];
  agoText(s, n->date, ago, sizeof ago);
  int aw = ftWidth(F_SMALL, ago);
  ftDraw(F_SMALL, x0 + w - 8 - aw, y0 + 6, ago, true);
  ftDrawFit(F_SMALL, tx, y0 + 6, tw - aw - 12, n->appName, true);
  ftDrawFit(F_TITLE, tx, y0 + 24, tw, n->title[0] ? n->title : n->appName, true);
  const char* body = n->msg[0] ? n->msg : n->sub;
  ftDrawWrapped(F_BODY, tx, y0 + 52, tw, (h - 56) / 23, 23, body, true);
  if (s.fresh > 1) {  // more new ones: a tab on the card's top edge
    char b[16];
    snprintf(b, sizeof b, " +%d NEW ", s.fresh - 1);
    int bw = 8 * (int)strlen(b);
    gfx::fill(x0 + w - bw - 60, y0 - 7, bw, 14, true);
    gfx::textSmall(x0 + w - bw - 60, y0 - 3, b, false);
  }
}

void viewHome(const Status& s, const Note* latest, float t) {
  gfx::clear(false);
  char nb[24] = "";
  if (s.fresh) snprintf(nb, sizeof nb, "%d NEW", s.fresh);
  topBar(s, "NOTIFY.EXE", false, nb[0] ? nb : nullptr);
  // the big clock: digits about 100 px high, the colon blinks with the seconds
  const FtGlyph* zero = ftFind(F_CLOCK, '0');
  const int top = 30, y = top - zero->oy;
  char hm[12];
  if (!s.timeOk) snprintf(hm, sizeof hm, "--:--");
  else if (s.h12) snprintf(hm, sizeof hm, "%d:%02d", s.hh % 12 ? s.hh % 12 : 12, s.mm);
  else snprintf(hm, sizeof hm, "%02d:%02d", s.hh, s.mm);
  int w = ftWidth(F_CLOCK, hm), ampm = s.h12 && s.timeOk ? ftWidth(F_TITLE, "PM") + 8 : 0;
  int x = (W - w - ampm) / 2;
  const char* colon = strchr(hm, ':');
  int x1 = ftDraw(F_CLOCK, x, y, hm, true, (int)(colon - hm));
  const int cw = ftFind(F_CLOCK, ':')->adv;
  if (!s.timeOk || (s.ss & 1) == 0) ftDraw(F_CLOCK, x1, y, ":", true);
  int x2 = ftDraw(F_CLOCK, x1 + cw, y, colon + 1, true);
  if (ampm) ftDraw(F_TITLE, x2 + 8, top + 100 - F_TITLE.ascent, s.hh < 12 ? "AM" : "PM", true);
  char date[48];
  if (s.timeOk) snprintf(date, sizeof date, "%s %d %s", DAYS[s.wday % 7], s.mday, MONTHS[(s.mon + 11) % 12]);
  else snprintf(date, sizeof date, "%s", s.link == 3 ? "Asking the phone for the time" : "The phone sets the time");
  ftDrawFit(F_BODY, W / 2, 138, W - 20, date, true, 0);
  noteCard(s, latest, 172);
  if (latest) hint(hint(4, "KEY", "INBOX"), "BOOT", "OPEN NEWEST");
  else hint(4, "HOLD KEY", "TEST");
  if (s.total) {
    char b[16];
    snprintf(b, sizeof b, "%d", s.total);
    footRight(b);
  }
  (void)t;
}

// ---------------------------------------------------------------- the inbox

void viewList(const Status& s, const Note* rows, int n, int first, int sel, int total, float t) {
  gfx::clear(false);
  char b[32];
  snprintf(b, sizeof b, "%d of %d", total ? sel + 1 : 0, total);
  topBar(s, "INBOX", true, b);
  const int RH = 52, y00 = BAR + 2;
  for (int i = 0; i < n; i++) {
    const Note& m = rows[i];
    const int y0 = y00 + i * RH;
    const bool on = first + i == sel, ink = !on;
    if (on) gfx::fill(0, y0, W - 7, RH - 1, true);
    else if (i < n - 1) dots(8, W - 10, y0 + RH - 1, true);
    if (m.fresh) gfx::fill(0, y0 + 6, 3, RH - 13, ink);  // new: a bar on the left
    iconDraw(m.cat, 8, y0 + 10, 2, ink);
    char ago[24];
    agoText(s, m.date, ago, sizeof ago);
    int aw = ftWidth(F_SMALL, ago);
    ftDraw(F_SMALL, W - 14 - aw, y0 + 4, ago, ink);
    ftDrawFit(F_SMALL, 48, y0 + 4, W - 70 - aw - 48, m.appName, ink);
    char line[520];
    if (m.title[0] && (m.msg[0] || m.sub[0])) snprintf(line, sizeof line, "%s: %s", m.title, m.msg[0] ? m.msg : m.sub);
    else snprintf(line, sizeof line, "%s", m.title[0] ? m.title : m.msg);
    ftDrawFit(F_BODY, 48, y0 + 24, W - 48 - 14, line, ink);
  }
  if (!n) {
    iconDraw(CAT_OTHER, W / 2 - 16, 110, 2, true);
    ftDrawFit(F_TITLE, W / 2, 150, W - 20, "No notifications", true, 0);
  }
  // scroll bar
  if (total > 5) {
    const int y0 = y00, h = RH * 5 - 2;
    for (int y = y0; y < y0 + h; y += 2) gfx::px(W - 3, y, true);
    int th = h * 5 / total, ty = y0 + (h - th) * first / (total - 5);
    gfx::fill(W - 5, ty, 4, th < 8 ? 8 : th, true);
  }
  int hx = hint(4, "KEY", "NEXT");
  hx = hint(hx, "BOOT", "OPEN");
  hint(hx, "HOLD BOOT", "CLEAR");
  (void)t;
}

// ---------------------------------------------------------------- one notification

struct Layout {
  uint16_t st[48], ln[48];
  int lines = 0, firstPage = 0, perPage = 0, pages = 1, msgY = 0;
};

static const int LH = 23;

static void layout(const Note& n, Layout& L, int& titleLines, uint16_t* tst, uint16_t* tln) {
  bool more = false;
  titleLines = ftWrap(F_TITLE, n.title[0] ? n.title : n.appName, W - 56, 2, tst, tln, &more);
  if (titleLines < 1) titleLines = 1;
  int y = BAR + 8 + titleLines * 27 + 2;
  if (n.sub[0]) y += 24;
  L.msgY = y + 8;
  L.lines = ftWrap(F_BODY, n.msg, W - 20, 48, L.st, L.ln, &more);
  L.firstPage = (FOOT - 4 - L.msgY) / LH;
  if (L.firstPage < 1) L.firstPage = 1;
  L.perPage = (FOOT - 4 - (BAR + 8)) / LH;
  L.pages = 1 + (L.lines > L.firstPage ? (L.lines - L.firstPage + L.perPage - 1) / L.perPage : 0);
}

int viewDetail(const Status& s, const Note& n, int page, float popupLeft, int index, int total, float t) {
  gfx::clear(false);
  Layout L;
  uint16_t tst[2], tln[2];
  int tl = 1;
  layout(n, L, tl, tst, tln);
  if (page >= L.pages) page = L.pages - 1;
  if (page < 0) page = 0;
  const bool popup = popupLeft >= 0;
  char ago[24];
  agoText(s, n.date, ago, sizeof ago);
  topBar(s, nullptr, true, nullptr);
  // the app's name in the bar; NEW (blinking) on a pop-up
  int x = 6;
  if (popup) {
    gfx::textPx(x - 2, 3, " NEW ", fmodf(t, 1.0f) >= 0.6f);  // dark box with light letters, blinking
    x += 46;
  }
  char head[64];
  snprintf(head, sizeof head, "%s  \xC2\xB7  %s", n.appName, ago);
  ftDrawFit(F_SMALL, x, 2, 220, head, false);
  if (popup) gfx::fill(0, BAR, (int)(W * popupLeft), 2, true);  // the time it stays up
  if (page == 0) {
    iconDraw(n.cat, 8, BAR + 10, 2, true);
    const char* title = n.title[0] ? n.title : n.appName;
    bool moreTitle = false;
    uint16_t a[2], b[2];
    int k = ftWrap(F_TITLE, title, W - 56, 2, a, b, &moreTitle);
    for (int i = 0; i < k; i++) ftDrawFit(F_TITLE, 48, BAR + 8 + i * 27, W - 56, title + a[i], true, -1, b[i], moreTitle && i == k - 1);
    int y = BAR + 8 + (k ? k : 1) * 27 + 2;
    if (n.sub[0]) { ftDrawFit(F_BODY, 48, y, W - 56, n.sub, true); y += 24; }
    dots(10, W - 10, L.msgY - 5, true);
    for (int i = 0; i < L.firstPage && i < L.lines; i++)
      ftDraw(F_BODY, 10, L.msgY + i * LH, n.msg + L.st[i], true, L.ln[i]);
    (void)tl;
  } else {
    int from = L.firstPage + (page - 1) * L.perPage;
    for (int i = 0; i < L.perPage && from + i < L.lines; i++)
      ftDraw(F_BODY, 10, BAR + 8 + i * LH, n.msg + L.st[from + i], true, L.ln[from + i]);
  }
  if (L.pages > 1 && page < L.pages - 1) {  // more below: a small arrow
    for (int i = 0; i < 6; i++) gfx::fill(W - 16 + i, FOOT - 12 + i, 12 - 2 * i, 1, true);
  }
  int hx;
  if (popup) {
    hx = hint(4, "KEY", "CLOSE");
    hx = hint(hx, "BOOT", "KEEP");
  } else {
    hx = hint(4, "KEY", page < L.pages - 1 ? "MORE" : "NEXT");
    hx = hint(hx, "BOOT", "BACK");
  }
  hint(hx, "HOLD BOOT", "CLEAR");
  char pg[24];
  if (L.pages > 1) snprintf(pg, sizeof pg, "%d/%d", page + 1, L.pages);
  else if (!popup && total) snprintf(pg, sizeof pg, "%d/%d", index + 1, total);
  else pg[0] = 0;
  if (pg[0] && !popup) footRight(pg);
  return L.pages;
}

// ---------------------------------------------------------------- a call

void viewCall(const Status& s, const Note& n, float t) {
  gfx::clear(false);
  topBar(s, "INCOMING CALL", true, nullptr);
  // the handset, shaking, with rings going out
  const int cx = W / 2, cy = 70;
  int shake = (fmodf(t, 1.4f) < 0.7f) ? ((int)(t * 20) & 1 ? 2 : -2) : 0;
  iconDraw(CAT_CALL, cx - 32 + shake, cy - 32, 4, true);
  float ph = fmodf(t, 1.4f) / 1.4f;
  for (int k = 0; k < 3; k++) {
    if (ph * 3 < k) continue;
    int r = 46 + k * 10;
    for (int a = -40; a <= 40; a += 3) {
      float ang = a * 0.01745f;
      gfx::fill((int)(cx + r * cosf(ang)), (int)(cy + r * sinf(ang)), 2, 2, true);
      gfx::fill((int)(cx - r * cosf(ang)), (int)(cy + r * sinf(ang)), 2, 2, true);
    }
  }
  const char* who = n.title[0] ? n.title : "Unknown";
  int lines = ftDrawWrapped(F_NAME, 10, 112, W - 20, 2, 40, who, true, 0);
  const char* sub = n.sub[0] ? n.sub : (n.msg[0] ? n.msg : n.appName);
  ftDrawFit(F_BODY, W / 2, 112 + lines * 40 + 4, W - 20, sub, true, 0);
  if (strcmp(n.appName, "Phone") && n.appName[0]) ftDrawFit(F_SMALL, W / 2, 112 + lines * 40 + 28, W - 20, n.appName, true, 0);
  // the two buttons
  const int by = 236, bh = 46;
  gfx::fill(8, by, 188, bh, true);
  gfx::textSmall(16, by + 6, "BOOT", false);
  ftDrawFit(F_TITLE, 8 + 94, by + 16, 176, n.pos[0] ? n.pos : "Answer", false, 0);
  gfx::rect(204, by, 188, bh, true);
  gfx::rect(205, by + 1, 186, bh - 2, true);
  gfx::textSmall(212, by + 6, "KEY", true);
  ftDrawFit(F_TITLE, 204 + 94, by + 16, 176, n.neg[0] ? n.neg : "Decline", true, 0);
}

// ---------------------------------------------------------------- pairing

void viewPair(const Status& s, float t) {
  gfx::clear(false);
  topBar(s, "NOTIFY.EXE", true, "Bluetooth");
  bitmap(RUNE, 12, 15, 18, 54, 6, true);
  const int x = 112, w = W - x - 10;
  if (s.link == 2) {
    ftDraw(F_TITLE, x, 34, "Almost there", true);
    ftDrawWrapped(F_BODY, x, 66, w, 8, 23,
                  "Paired, but the iPhone does not share its notifications yet. Open Settings > Bluetooth, tap (i) next to "
                  "RLCD NOTIFY and turn on Share System Notifications.",
                  true);
  } else {
    ftDraw(F_TITLE, x, 34, "Pair your iPhone", true);
    const char* steps[] = {"Settings > Bluetooth", "Tap RLCD NOTIFY under Other Devices", "Pair, then Allow notifications"};
    int y = 70;
    for (int i = 0; i < 3; i++) {
      char num[4];
      snprintf(num, sizeof num, "%d", i + 1);
      gfx::fill(x, y + 1, 20, 20, true);
      ftDraw(F_SMALL, x + 6, y + 2, num, false);
      y += 23 * ftDrawWrapped(F_BODY, x + 28, y, w - 28, 2, 23, steps[i], true) + 8;
    }
  }
  const char* st = s.link == 0 ? (s.adv ? "WAITING FOR THE IPHONE" : "BLUETOOTH NOT STARTED: RESTART")
                                 : (s.link == 1 ? "PAIRING... TAP PAIR ON THE PHONE" : "WAITING FOR NOTIFICATIONS");
  gfx::fill(0, 236, W, 1, true);
  gfx::textPx(10, 244, st, false);
  if (fmodf(t, 1.0f) < 0.5f) gfx::fill(10 + 8 * (int)strlen(st), 256, 8, 3, true);
  char a[48];
  snprintf(a, sizeof a, "SHOWN AS \"RLCD NOTIFY\"  %s", s.addr);
  gfx::textSmall(10, 268, a, true);
  int hx = hint(4, "HOLD KEY", "TEST");
  (void)hx;
}

void viewToast(const char* msg) {
  int w = ftWidth(F_TITLE, msg) + 40;
  if (w > W - 20) w = W - 20;
  const int h = 50, x = (W - w) / 2, y = (H - h) / 2 + 10;
  gfx::fill(x - 4, y - 4, w + 8, h + 8, false);
  gfx::fill(x, y, w, h, true);
  gfx::rect(x + 3, y + 3, w - 6, h - 6, false);
  ftDrawFit(F_TITLE, W / 2, y + (h - 27) / 2 + 1, w - 20, msg, false, 0);
}
