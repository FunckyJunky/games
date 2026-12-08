// VOYAGE.EXE's screens: the map (left, 264x300) with the ship, her trail, the course, the bases and anomalies;
// the ship's state (right, 16 columns of the ERROR-DOS text grid); the link screen with the code; the info box.
// gfx: a set bit ("lit") is ink here (the screen is shown in PAPER mode: dark on light; KEY hold turns it round).
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "gfx.h"
#include "font8x8.h"
#include "ship.h"

using namespace gfx;

void trailAdd(Trail& t, double x, double y) {
  if (t.n) {
    int last = (t.head + TRAIL_N - 1) % TRAIL_N;
    if (hypot(x - t.x[last], y - t.y[last]) < 6) return;          // (not for every metre)
  }
  t.x[t.head] = x; t.y[t.head] = y;
  t.head = (t.head + 1) % TRAIL_N;
  if (t.n < TRAIL_N) t.n++;
}

// ---------------------------------------------------------------- drawing bits

static void dot(int x, int y, bool ink) { px(x, y, ink); }
static void mdot(int x, int y, bool ink) { if (x >= 0 && x < MAP_W && y >= 0 && y < MAP_H) px(x, y, ink); }   // in the map only

static void disc(int cx, int cy, int r, bool ink, bool inMap = true) {
  for (int y = -r; y <= r; y++)
    for (int x = -r; x <= r; x++)
      if (x * x + y * y <= r * r + r) { if (inMap) mdot(cx + x, cy + y, ink); else dot(cx + x, cy + y, ink); }
}
static void ring(int cx, int cy, int r, bool ink, int dash = 0) {
  int n = (int)(r * 6.3f) + 8;
  for (int i = 0; i < n; i++) {
    if (dash && (i / dash) % 2) continue;
    float a = i * 6.2831853f / n;
    mdot(cx + (int)lroundf(cosf(a) * r), cy + (int)lroundf(sinf(a) * r), ink);
  }
}
// a line, w pixels thick; dash: on/off length in pixels (0 = solid)
static void line(int x0, int y0, int x1, int y1, int w, bool ink, int dash = 0) {
  int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy, k = 0;
  for (int guard = 0; guard < 4000; guard++) {
    if (!dash || (k / dash) % 2 == 0)
      for (int a = 0; a < w; a++) for (int b = 0; b < w; b++) mdot(x0 + a - w / 2, y0 + b - w / 2, ink);
    k++;
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}
static void tri(float ax, float ay, float bx, float by, float cx, float cy, bool ink) {
  int x0 = (int)floorf(fminf(ax, fminf(bx, cx))), x1 = (int)ceilf(fmaxf(ax, fmaxf(bx, cx)));
  int y0 = (int)floorf(fminf(ay, fminf(by, cy))), y1 = (int)ceilf(fmaxf(ay, fmaxf(by, cy)));
  float d = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy);
  if (fabsf(d) < 1e-3f) return;
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++) {
      float px_ = x + 0.5f, py_ = y + 0.5f;
      float l1 = ((by - cy) * (px_ - cx) + (cx - bx) * (py_ - cy)) / d, l2 = ((cy - ay) * (px_ - cx) + (ax - cx) * (py_ - cy)) / d;
      if (l1 >= 0 && l2 >= 0 && l1 + l2 <= 1) mdot(x, y, ink);
    }
}
// 8x8 text (one height), any pixel position; bg: a paper box round it first
static int tinyW(const char* s) { return (int)strlen(s) * 7; }
static void tiny(int x, int y, const char* s, bool ink, bool bg, bool inMap = true) {
  if (bg) for (int j = -1; j < 9; j++) for (int i = -2; i < tinyW(s) + 1; i++) { if (inMap) mdot(x + i, y + j, !ink); else dot(x + i, y + j, !ink); }
  for (; *s; s++, x += 7) {
    uint8_t ch = (uint8_t)*s;
    if (ch < 32 || ch > 126) continue;
    const uint8_t* g = &FONT8[(ch - 32) * 8];
    for (int r = 0; r < 8; r++)
      for (int b = 0; b < 7; b++)
        if (g[r] & (1 << b)) { if (inMap) mdot(x + b, y + r, ink); else dot(x + b, y + r, ink); }
  }
}
// big letters: the 8x8 font, s times
static void big(int x, int y, const char* t, int s, bool ink) {
  for (; *t; t++, x += 8 * s) {
    uint8_t ch = (uint8_t)*t;
    if (ch < 32 || ch > 126) continue;
    const uint8_t* g = &FONT8[(ch - 32) * 8];
    for (int r = 0; r < 8; r++)
      for (int b = 0; b < 8; b++)
        if (g[r] & (1 << b)) fill(x + b * s, y + r * s, s, s, ink);
  }
}

// ---------------------------------------------------------------- the map

struct Proj { double cx, cy, mpp; };
static void w2s(const Proj& p, double wx, double wy, int& sx, int& sy) {
  sx = MAP_W / 2 + (int)lround((wx - p.cx) / p.mpp);
  sy = MAP_H / 2 - (int)lround((wy - p.cy) / p.mpp);
}
static bool inMap(int x, int y, int m = 0) { return x >= -m && x < MAP_W + m && y >= -m && y < MAP_H + m; }

static int nlab;
static int lab[40][4];
static bool labelFree(int x, int y, int w, int h) {
  if (x < 1 || y < 1 || x + w > MAP_W - 1 || y + h > MAP_H - 1) return false;
  for (int i = 0; i < nlab; i++)
    if (x < lab[i][0] + lab[i][2] && lab[i][0] < x + w && y < lab[i][1] + lab[i][3] && lab[i][1] < y + h) return false;
  return true;
}
static void label(int x, int y, const char* s) {      // to the right of the mark, else to the left, else none
  int w = tinyW(s) + 3, h = 10;
  int cand[3][2] = {{x + 8, y - 4}, {x - 8 - w, y - 4}, {x - w / 2, y + 8}};
  for (auto& c : cand)
    if (labelFree(c[0], c[1], w, h)) {
      tiny(c[0] + 2, c[1] + 1, s, true, true);
      if (nlab < 40) { lab[nlab][0] = c[0]; lab[nlab][1] = c[1]; lab[nlab][2] = w; lab[nlab][3] = h; nlab++; }
      return;
    }
}

static void poiMark(int x, int y, int k) {
  switch (k) {
    case 0:                                             // an airport: a square
      for (int j = -5; j <= 5; j++) for (int i = -5; i <= 5; i++) mdot(x + i, y + j, abs(i) >= 4 || abs(j) >= 4 || (abs(i) <= 1 && abs(j) <= 1));
      break;
    case 1:                                             // the base now: a big filled square
      for (int j = -7; j <= 7; j++) for (int i = -7; i <= 7; i++) mdot(x + i, y + j, abs(i) >= 6 || abs(j) >= 6 ? false : true);
      for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) mdot(x + i, y + j, false);
      break;
    case 2:                                             // the harbor: a square with an anchor-ish H
      for (int j = -6; j <= 6; j++) for (int i = -6; i <= 6; i++) mdot(x + i, y + j, abs(i) >= 5 || abs(j) >= 5);
      for (int j = -6; j <= 6; j++) for (int i = -6; i <= 6; i++) if (abs(i) < 5 && abs(j) < 5) mdot(x + i, y + j, false);
      tiny(x - 3, y - 4, "H", true, false);
      break;
    default: {                                          // an anomaly: a diamond (full: found; hollow: catalogued)
      for (int j = -6; j <= 6; j++)
        for (int i = -6; i <= 6; i++) {
          int d = abs(i) + abs(j);
          if (d > 6) continue;
          bool ink = k == 3 ? d <= 5 : k == 5 ? (d >= 5 || i < 0) : d >= 5;
          mdot(x + i, y + j, d == 6 ? false : ink);
        }
      if (k == 4) { mdot(x - 2, y, true); mdot(x - 1, y + 1, true); mdot(x, y + 2, true); mdot(x + 1, y + 1, true); mdot(x + 2, y, true); mdot(x + 3, y - 1, true); }
    }
  }
}

static void shipMark(int x, int y, int hdg, bool blink) {
  float a = hdg * 0.01745329f, fx = sinf(a), fy = -cosf(a), rx = -fy, ry = fx;
  auto P = [&](float f, float r, float& ox, float& oy) { ox = x + 0.5f + fx * f + rx * r; oy = y + 0.5f + fy * f + ry * r; };
  float ax, ay, bx, by, cx, cy, dx, dy;
  // paper outline, then ink: a dart pointing where she heads
  P(14, 0, ax, ay); P(-9, 9, bx, by); P(-4, 0, cx, cy); P(-9, -9, dx, dy);
  for (int o = 0; o < 8; o++) {
    float ox = (o % 3 - 1) * 2.2f, oy = (o / 3 - 1) * 2.2f;
    if (o == 4) continue;
    tri(ax + ox, ay + oy, bx + ox, by + oy, cx + ox, cy + oy, false);
    tri(ax + ox, ay + oy, cx + ox, cy + oy, dx + ox, dy + oy, false);
  }
  P(12, 0, ax, ay); P(-7, 7, bx, by); P(-3, 0, cx, cy); P(-7, -7, dx, dy);
  tri(ax, ay, bx, by, cx, cy, true);
  tri(ax, ay, cx, cy, dx, dy, true);
  if (blink) disc(x, y, 1, false);
}

static void scaleBar(const Proj& p) {
  static const int NICE[] = {50, 100, 200, 250, 500, 1000, 2000, 2500, 5000, 10000};
  double want = MAP_W * p.mpp / 3.2;
  int L = NICE[0];
  for (int v : NICE) if (v <= want) L = v;
  int px_ = (int)lround(L / p.mpp), x0 = 6, y0 = MAP_H - 12;
  char t[16];
  if (L >= 1000) snprintf(t, sizeof t, "%d KM", L / 1000); else snprintf(t, sizeof t, "%d M", L);
  for (int j = -3; j <= 12; j++) for (int i = -3; i <= px_ + 3 + (tinyW(t) + 4 > px_ ? tinyW(t) - px_ + 4 : 0); i++) mdot(x0 + i, y0 - 10 + j, false);
  fill(x0, y0, px_, 2, true);
  fill(x0, y0 - 3, 2, 5, true); fill(x0 + px_ - 2, y0 - 3, 2, 5, true); fill(x0 + px_ / 2 - 1, y0 - 2, 1, 3, true);
  tiny(x0, y0 - 10, t, true, false);
}

static void north() {
  for (int j = 0; j < 22; j++) for (int i = 0; i < 14; i++) mdot(4 + i, 4 + j, false);
  for (int j = 0; j < 8; j++) for (int i = -j / 2; i <= j / 2; i++) mdot(11 + i, 6 + j, true);
  tiny(7, 16, "N", true, false);
}

static void drawMap(const View& v) {
  const Ship& s = *v.s;
  const MapFrame* m = v.m && v.m->have ? v.m : nullptr;
  Proj p;
  if (m) { p.cx = m->cx; p.cy = m->cy; p.mpp = m->mpp; }
  else { p.cx = s.x; p.cy = s.y; p.mpp = ZOOM_MPP[v.zoom & 3]; }
  // the picture
  if (m && m->w == MAP_W && m->h == MAP_H) {
    const int rb = MAP_W / 8;
    for (int y = 0; y < MAP_H; y++) memcpy(&fb[y * STRIDE], &m->bits[y * rb], rb);
  } else if (m) {
    fill(0, 0, MAP_W, MAP_H, false);
    const int rb = m->w / 8, ox = (MAP_W - m->w) / 2, oy = (MAP_H - m->h) / 2;
    for (int y = 0; y < m->h; y++)
      for (int x = 0; x < m->w; x++)
        if (m->bits[y * rb + (x >> 3)] & (0x80 >> (x & 7))) mdot(ox + x, oy + y, true);
  } else {
    fill(0, 0, MAP_W, MAP_H, false);
    shade(0, 0, MAP_W, MAP_H, 1);
    tiny(MAP_W / 2 - tinyW("WAITING FOR THE MAP") / 2, MAP_H / 2 + 30, "WAITING FOR THE MAP", true, true);
  }
  nlab = 0;
  int sx, sy;
  w2s(p, s.x, s.y, sx, sy);
  lab[nlab][0] = sx - 16; lab[nlab][1] = sy - 16; lab[nlab][2] = 32; lab[nlab][3] = 32; nlab++;   // (no label on her)
  lab[nlab][0] = 0; lab[nlab][1] = 0; lab[nlab][2] = 22; lab[nlab][3] = 30; nlab++;                // (nor on N)
  // the trail: dots, oldest first
  if (v.tr) {
    const Trail& t = *v.tr;
    int lx = -9999, ly = -9999;
    for (int i = 0; i < t.n; i++) {
      int k = (t.head - t.n + i + TRAIL_N) % TRAIL_N, x, y;
      w2s(p, t.x[k], t.y[k], x, y);
      if (abs(x - lx) + abs(y - ly) < 5) continue;
      lx = x; ly = y;
      disc(x, y, 2, false);
      disc(x, y, 1, true);
    }
  }
  // the course: a dashed line to its end, a ring and cross there
  if (s.crs) {
    int tx, ty;
    w2s(p, s.cx, s.cy, tx, ty);
    line(sx, sy, tx, ty, 4, false);
    line(sx, sy, tx, ty, 2, true, 5);
    if (inMap(tx, ty, 12)) {
      disc(tx, ty, 8, false); ring(tx, ty, 7, true); ring(tx, ty, 6, true);
      line(tx - 3, ty, tx + 3, ty, 1, true); line(tx, ty - 3, tx, ty + 3, 1, true);
    }
  }
  // GLOVIA's expedition: a dashed double ring
  if (s.gt) {
    int gx, gy;
    w2s(p, s.gtx, s.gty, gx, gy);
    if (inMap(gx, gy, 14)) { ring(gx, gy, 12, false); ring(gx, gy, 11, true, 3); ring(gx, gy, 9, true, 3); }
  }
  // the bases and anomalies; then their names where there is room
  for (int i = s.npoi - 1; i >= 0; i--) {
    int x, y;
    w2s(p, s.poi[i].x, s.poi[i].y, x, y);
    if (inMap(x, y, 6)) poiMark(x, y, s.poi[i].k);
  }
  if (s.crs) { int tx, ty; w2s(p, s.cx, s.cy, tx, ty); if (inMap(tx, ty)) label(tx, ty, s.cname); }
  if (s.gt) { int gx, gy; w2s(p, s.gtx, s.gty, gx, gy); char t[24]; snprintf(t, sizeof t, "G %s", s.gtname); if (inMap(gx, gy)) label(gx + 4, gy, t); }
  for (int i = 0; i < s.npoi; i++) {
    int x, y;
    w2s(p, s.poi[i].x, s.poi[i].y, x, y);
    if (inMap(x, y)) label(x, y, s.poi[i].name);
  }
  // her: on the map, or an arrow at its edge toward her
  bool blink = (v.now / 500) % 2;
  if (inMap(sx, sy, -2)) shipMark(sx, sy, s.hdg, blink);
  else {
    int ex = sx < 10 ? 10 : sx > MAP_W - 11 ? MAP_W - 11 : sx, ey = sy < 10 ? 10 : sy > MAP_H - 11 ? MAP_H - 11 : sy;
    shipMark(ex, ey, (int)(atan2(sx - ex, -(sy - ey)) * 57.2958), blink);
  }
  north();
  scaleBar(p);
  char z[20];
  snprintf(z, sizeof z, "Z%d %.1fKM", (m ? m->zoom : v.zoom) + 1, MAP_W * p.mpp / 1000);
  tiny(MAP_W - tinyW(z) - 4, MAP_H - 12, z, true, true);
}

// ---------------------------------------------------------------- the panel (text columns 34-49)

constexpr int PC = 34, PW = 16;
static void ptext(int row, const char* s, bool inv = false) {
  char b[PW + 1];
  snprintf(b, sizeof b, "%-16s", s);
  text(PC, row, b, inv);
}
static void pwrap(int row, int rows, const char* s) {
  const char* p = s;
  for (int r = 0; r < rows; r++) {
    while (*p == ' ') p++;
    char b[PW + 1] = "";
    int n = (int)strlen(p);
    if (n > PW) { n = PW; while (n > 0 && p[n] != ' ') n--; if (n == 0) n = PW; }
    memcpy(b, p, n); b[n] = 0;
    if (r == rows - 1 && (int)strlen(p) > n && n >= PW - 1) b[PW - 1] = '>';
    ptext(row + r, b);
    p += n;
  }
}
static void phead(int row, const char* title, const char* right = "") {
  char b[PW + 1];
  for (int i = 0; i < PW; i++) b[i] = (char)0xC4;
  b[PW] = 0;
  int n = (int)strlen(title);
  memcpy(b + 1, title, n);
  int rn = (int)strlen(right);
  if (rn) memcpy(b + PW - 1 - rn, right, rn);
  for (int i = 0; i < PW; i++) cell(PC + i, row, (uint8_t)b[i]);
}
// a bar row: "CELL" [########    ] " 64"; the bar in pixels, 8 cells wide
static void pbar(int row, const char* labl, int pct, bool flag) {
  char b[8];
  snprintf(b, sizeof b, "%-4s", labl);
  text(PC, row, b);
  if (flag) cell(PC + 4, row, '+');
  snprintf(b, sizeof b, "%3d", pct < 0 ? 0 : pct > 999 ? 999 : pct);
  text(PC + 13, row, b);
  int x0 = (PC + 5) * 8 - 2, y0 = TOP + row * 16 + 3, w = 8 * 8 - 2, h = 10;
  fill(x0, y0, w, h, true);
  fill(x0 + 1, y0 + 1, w - 2, h - 2, false);
  int f = (w - 4) * (pct < 0 ? 0 : pct > 100 ? 100 : pct) / 100;
  fill(x0 + 2, y0 + 2, f, h - 4, true);
  if (pct < 15 && pct >= 0) for (int x = x0 + 2 + f; x < x0 + w - 2; x += 3) fill(x, y0 + 2, 1, h - 4, true);   // (low: hatched)
}

static void drawPanel(const View& v) {
  const Ship& s = *v.s;
  char b[64];
  fill(MAP_W, 0, gfx::W - MAP_W, gfx::H, false);
  fill(MAP_W, 0, 1, gfx::H, true);
  fill(MAP_W + 2, 0, 2, gfx::H, true);
  ptext(0, " AP-7 LEVIATHAN ", true);
  snprintf(b, sizeof b, "HDG %03d\xF8 %3dKM/H", (s.hdg % 360 + 360) % 360, s.spd);
  ptext(1, b);
  if (s.st == 2) { snprintf(b, sizeof b, "AT %.13s", s.base[0] ? s.base : "THE BASE"); ptext(2, b); }
  else if (s.st == 1) ptext(2, "LANDED");
  else {
    snprintf(b, sizeof b, "ALT %4dM", s.agl);
    ptext(2, b);
    snprintf(b, sizeof b, "%c%.1f", s.vs > 0.2f ? 0x1E : s.vs < -0.2f ? 0x1F : ' ', fabsf(s.vs));
    if (s.vs > 0.2f || s.vs < -0.2f) { snprintf(b, sizeof b, "%s%.1f", s.vs > 0 ? "+" : "-", fabsf(s.vs)); textRight(PC + PW - 1, 2, b); }
  }
  pbar(3, "CELL", s.cells, s.chg && (v.now / 500) % 2);
  pbar(4, "GAS", s.gas, false);
  pbar(5, s.leaks ? "HUL!" : "HULL", s.hull, false);
  snprintf(b, sizeof b, "WIND %03d\xF8 %2dKN", s.wfrom % 360, s.wkn);
  ptext(6, b);
  snprintf(b, sizeof b, "%-9.9s%s", s.wx[0] ? s.wx : "-", !s.pwr ? "PWR OFF" : s.ap ? "  AUTO" : " HAND");
  ptext(7, b);
  phead(8, "COURSE");
  if (s.crs) {
    ptext(9, s.cname);
    char d[12], e[12] = "";
    if (s.cdist >= 1000) snprintf(d, sizeof d, "%.1fKM", s.cdist / 1000.0); else snprintf(d, sizeof d, "%dM", s.cdist);
    if (s.eta >= 0) { if (s.eta >= 3600) snprintf(e, sizeof e, "%dH%02d", s.eta / 3600, s.eta / 60 % 60); else snprintf(e, sizeof e, "%dMIN", (s.eta + 59) / 60); }
    snprintf(b, sizeof b, "%-7s ETA %s", d, s.eta >= 0 ? e : "-");
    ptext(10, b);
  } else { ptext(9, "NONE SET"); ptext(10, ""); }
  phead(11, s.rk[0] ? s.rk : "RUN");
  pwrap(12, 2, s.run[0] ? s.run : "NO RUN ON");
  phead(14, "GLOVIA", !s.gl ? "" : !s.gon ? "OFF" : s.gheld ? "HOLD" : "ON");
  pwrap(15, 2, s.gl ? s.doing : "");
  // the bottom line: yours to do (blinking), else what is under way with how far along (not the flying: that is
  // GLOVIA's line), else the game's day and time
  const Todo* td = nullptr;
  for (int i = 0; i < s.ntodo && !td; i++) if (s.todo[i].tag == 3) td = &s.todo[i];
  for (int i = 0; i < s.ntodo && !td; i++) if (s.todo[i].tag == 1 && s.todo[i].prog >= 0 && strncmp(s.todo[i].text, "FLY", 3)) td = &s.todo[i];
  if (td) {
    snprintf(b, sizeof b, "%s%s", td->tag == 3 ? "YOU: " : "", td->text);
    ptext(17, b, td->tag == 3 && (v.now / 600) % 2);
    if (td->prog >= 0) { int y = TOP + 17 * 16 + 14, w = (int)(PW * 8 * (td->prog > 1 ? 1 : td->prog)); fill(PC * 8, y, w, 2, true); }
  } else {
    snprintf(b, sizeof b, "%-10s%s", s.tm, v.link == LK_UP && v.game ? "  LIVE" : "");
    ptext(17, b);
    if (v.link == LK_UP && v.game && (v.now / 500) % 2) fill((PC + 11) * 8 + 2, TOP + 17 * 16 + 5, 5, 5, true);
  }
}

// ---------------------------------------------------------------- the link screen (no game yet), the info box

static void drawLink(const View& v) {
  clear(false);
  bar(0, true);
  text(1, 0, "VOYAGE.EXE", true);
  textRight(48, 0, "LEVIATHAN VOYAGE", true);
  text(2, 2, "SCREEN LINK CODE:");
  // the code, big, in a double box
  box(4, 3, 45, 7, true);
  int cw = 5 * 8 + 6, x0 = 200 - (6 * cw - 6) / 2;
  for (int i = 0; v.code[i] && i < 6; i++) { char c[2] = {v.code[i], 0}; big(x0 + i * cw, TOP + 3 * 16 + 20, c, 5, true); }
  text(2, 9, "IN THE GAME (error.blue/voyage/realworld):");
  text(2, 10, "SCREEN, AT THE TOP OF THE PAGE: TYPE THE");
  text(2, 11, "CODE, LINK. THE MAP AND THE SHIP COME HERE.");
  const char* st;
  char b[52];
  switch (v.link) {
    case LK_NOWIFI: st = "NO WIFI YET: SEND IT FROM error.blue/rlcd"; break;
    case LK_WIFI: snprintf(b, sizeof b, "JOINING WIFI %.24s ...", v.wifi); st = b; break;
    case LK_SERVER: st = "WIFI OK. CONNECTING TO error.blue ..."; break;
    default: st = v.game ? "THE GAME IS HERE: THE MAP IS ON ITS WAY" : "ONLINE. WAITING FOR THE GAME ..."; break;
  }
  box(1, 13, 48, 15, false);
  text(3, 14, st);
  if ((v.now / 500) % 2 && v.link != LK_NOWIFI) cursor(3 + (int)strlen(st), 14);
  text(1, 17, "KEY: ZOOM  HOLD KEY: DARK/LIGHT  BOOT: INFO");
}

static void drawInfo(const View& v) {
  const int c0 = 5, r0 = 3, c1 = 44, r1 = 14;
  for (int r = r0; r <= r1; r++) for (int c = c0; c <= c1; c++) cell(c, r, ' ');
  box(c0, r0, c1, r1, true);
  boxShadow(c0, r0, c1, r1);
  textCenter(c0, c1, r0, " SYSTEM INFO ", true);
  char b[48];
  snprintf(b, sizeof b, "VOYAGE.EXE %s  (C) error.blue", v.ver); text(c0 + 2, r0 + 2, b);
  snprintf(b, sizeof b, "LINK CODE   %s", v.code); text(c0 + 2, r0 + 3, b);
  snprintf(b, sizeof b, "WIFI        %.22s", v.wifi[0] ? v.wifi : "NONE"); text(c0 + 2, r0 + 4, b);
  snprintf(b, sizeof b, "IP          %s  %d DBM", v.ip[0] ? v.ip : "-", v.rssi); text(c0 + 2, r0 + 5, b);
  static const char* L[4] = {"NO WIFI", "JOINING WIFI", "CONNECTING", "CONNECTED"};
  snprintf(b, sizeof b, "error.blue  %s", L[v.link & 3]); text(c0 + 2, r0 + 6, b);
  snprintf(b, sizeof b, "GAME        %s", v.game ? "STREAMING" : "NOT THERE"); text(c0 + 2, r0 + 7, b);
  if (v.m && v.m->have) snprintf(b, sizeof b, "MAP         #%u  %.1f KM  %lus AGO", v.m->seq, MAP_W * v.m->mpp / 1000, (unsigned long)((v.now - v.m->at) / 1000));
  else snprintf(b, sizeof b, "MAP         NONE YET");
  text(c0 + 2, r0 + 8, b);
  snprintf(b, sizeof b, "MEMORY      %luK FREE", (unsigned long)v.heapK); text(c0 + 2, r0 + 9, b);
  text(c0 + 2, r1 - 1, "BOOT: CLOSE   HOLD BOOT 3 S: NEW CODE");
}

void drawScreen(const View& v) {
  if (!v.s || !v.s->have) { drawLink(v); if (v.info) drawInfo(v); return; }
  drawMap(v);
  drawPanel(v);
  if (!v.game || v.link != LK_UP) {                      // the last picture, and why it stands still
    const char* t = v.link != LK_UP ? " NO CONNECTION " : " GAME OFF: LAST SEEN ";
    char b[40];
    snprintf(b, sizeof b, "%s%s ", t, v.link != LK_UP ? "" : v.s->tm);
    tiny(MAP_W / 2 - tinyW(b) / 2, 4, b, false, true);
    for (int i = 0; i < tinyW(b) + 3; i++) { mdot(MAP_W / 2 - tinyW(b) / 2 - 2 + i, 3, true); mdot(MAP_W / 2 - tinyW(b) / 2 - 2 + i, 13, true); }
  }
  if (v.toast && v.toast[0]) tiny(MAP_W / 2 - tinyW(v.toast) / 2, MAP_H - 28, v.toast, false, true);
  if (v.info) drawInfo(v);
}
