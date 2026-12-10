// VOYAGE.EXE's screens: the map (left, 264x300) with the ship, her trail, the course, the bases and anomalies;
// the ship's state (right, 16 columns of the ERROR-DOS text grid); the link screen with the code; and the other
// screens (RIGHT button): SHIP (compass, numbers), VOYAGE (course, run, GLOVIA, to-do), NEAR, RADIO, SYSTEM.
// gfx: a set bit ("lit") is ink here (the screen is shown in PAPER mode: dark on light; KEY hold turns it round).
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "gfx.h"
#include "battery.h"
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
static int CX0 = 0, CX1 = MAP_W, CY0 = 0, CY1 = MAP_H;     // where mdot draws: the map (the panel's instruments: the panel)
static void mdot(int x, int y, bool ink) { if (x >= CX0 && x < CX1 && y >= CY0 && y < CY1) px(x, y, ink); }   // in the map only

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
static void occupy(int x, int y, int w, int h) {      // (a mark labels keep off)
  if (nlab < 40) { lab[nlab][0] = x; lab[nlab][1] = y; lab[nlab][2] = w; lab[nlab][3] = h; nlab++; }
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

// the yard round her base at a close zoom (the game's base, 1.5): the pad with its H, the buildings, the radio mast, the
// gas tower, the charger, the loaders with the crates they carry; and how the loading goes
static void quad(const Proj& p, const float* q, bool hatch) {
  int x[4], y[4];
  for (int i = 0; i < 4; i++) w2s(p, q[2 * i], q[2 * i + 1], x[i], y[i]);
  tri(x[0], y[0], x[1], y[1], x[2], y[2], false); tri(x[0], y[0], x[2], y[2], x[3], y[3], false);   // (paper under it: clear on the photo)
  for (int i = 0; i < 4; i++) { line(x[i], y[i], x[(i + 1) & 3], y[(i + 1) & 3], 3, false); }
  for (int i = 0; i < 4; i++) { line(x[i], y[i], x[(i + 1) & 3], y[(i + 1) & 3], hatch ? 2 : 1, true); }
  if (hatch) {                                        // (a roof: hatched, a line each 3 px or so)
    int len = abs(x[1] - x[0]) + abs(y[1] - y[0]), n = len / 3 < 2 ? 2 : len / 3 > 20 ? 20 : len / 3;
    for (int k = 1; k < n; k++) {
      float t = (float)k / n;
      int ax = (int)(x[0] + (x[1] - x[0]) * t), ay = (int)(y[0] + (y[1] - y[0]) * t), bx = (int)(x[3] + (x[2] - x[3]) * t), by = (int)(y[3] + (y[2] - y[3]) * t);
      line(ax, ay, bx, by, 1, true);
    }
  }
}
static void botMark(int x, int y, int hdg, int r, bool fillIt) {     // a small square on its way, a tick for its nose
  for (int dy = -r; dy <= r; dy++) for (int dx = -r; dx <= r; dx++) mdot(x + dx, y + dy, (abs(dx) == r || abs(dy) == r) ? true : fillIt);
  float a = hdg * 0.0174533f;
  line(x, y, x + (int)lroundf(sinf(a) * (r + 3)), y - (int)lroundf(cosf(a) * (r + 3)), 1, true);
}
static void drawYard(const Proj& p, const Ship& s, uint32_t now) {
  const Yard& y = s.yd;
  if (!y.have || p.mpp > 8) return;
  for (int i = 0; i < y.nbl; i++) quad(p, y.bl[i], true);
  // the pad: its square, an H in it, turned as the pad is
  quad(p, y.pad, false);
  int qx[4], qy[4], bx0 = 9999, by0 = 9999, bx1 = -9999, by1 = -9999;
  float cx = 0, cy = 0;
  for (int i = 0; i < 4; i++) {
    w2s(p, y.pad[2 * i], y.pad[2 * i + 1], qx[i], qy[i]); cx += qx[i] / 4.f; cy += qy[i] / 4.f;
    bx0 = qx[i] < bx0 ? qx[i] : bx0; bx1 = qx[i] > bx1 ? qx[i] : bx1; by0 = qy[i] < by0 ? qy[i] : by0; by1 = qy[i] > by1 ? qy[i] : by1;
  }
  occupy(bx0, by0, bx1 - bx0 + 1, by1 - by0 + 1);
  int pr = (int)(14.4f / p.mpp);
  if (pr >= 6) {                                       // the H: its legs along one side, a third in from the others
    float ax = (qx[1] - qx[0]) / 2.f, ay = (qy[1] - qy[0]) / 2.f, vx = (qx[3] - qx[0]) / 2.f, vy = (qy[3] - qy[0]) / 2.f;
    int w2 = pr > 12 ? 3 : 2;
    auto P = [&](float a, float b, int& ox, int& oy) { ox = (int)lroundf(cx + a * ax + b * vx); oy = (int)lroundf(cy + a * ay + b * vy); };
    int x0, y0, x1, y1;
    P(-0.4f, -0.55f, x0, y0); P(-0.4f, 0.55f, x1, y1); line(x0, y0, x1, y1, w2, true);
    P(0.4f, -0.55f, x0, y0); P(0.4f, 0.55f, x1, y1); line(x0, y0, x1, y1, w2, true);
    P(-0.4f, 0, x0, y0); P(0.4f, 0, x1, y1); line(x0, y0, x1, y1, w2, true);
  }
  int mx, my;                                          // the radio mast: a cross
  w2s(p, y.mx, y.my, mx, my);
  line(mx - 3, my - 3, mx + 3, my + 3, 1, true); line(mx - 3, my + 3, mx + 3, my - 3, 1, true);
  bool close = p.mpp <= 2.5f;
  // the loaders: a crate on one: filled; at the hatch: blinking (true to scale near enough: they work close together)
  const int lr = p.mpp <= 1.5f ? 2 : 1;
  for (int i = 0; i < y.nld; i++) {
    const Bot& b = y.ld[i];
    int x, yy; w2s(p, b.x, b.y, x, yy);
    if (!inMap(x, yy, 6)) continue;
    occupy(x - lr - 1, yy - lr - 1, 2 * lr + 3, 2 * lr + 3);
    if (b.st == 2 && (now / 400) % 2) continue;
    for (int dy = -lr - 1; dy <= lr + 1; dy++) for (int dx = -lr - 1; dx <= lr + 1; dx++) mdot(x + dx, yy + dy, false);
    botMark(x, yy, b.hdg, lr, b.load);
  }
  // the gas tower and the charger: a letter in a ring / a box (filled: on her); their names off the pad
  int gx = -99, gy = -99, chx = -99, chy = -99;
  if (y.hasgt) {
    w2s(p, y.gt.x, y.gt.y, gx, gy);
    if (inMap(gx, gy, 8)) {
      bool on = y.gt.st == 4;
      disc(gx, gy, 7, !on); ring(gx, gy, 7, true);
      tiny(gx - 3, gy - 4, "G", on, false);
      occupy(gx - 8, gy - 8, 17, 17);
    }
  }
  if (y.hasch) {
    w2s(p, y.ch.x, y.ch.y, chx, chy);
    if (inMap(chx, chy, 8)) {
      bool on = y.ch.st == 4;
      fill(chx - 6, chy - 6, 13, 13, true); fill(chx - 5, chy - 5, 11, 11, on);
      tiny(chx - 3, chy - 4, "C", !on, false);
      occupy(chx - 7, chy - 7, 15, 15);
    }
  }
  if (close && inMap(gx, gy, 8)) label(gx, gy, y.gt.st == 4 ? "GAS IN" : "GAS TOWER");
  if (close && inMap(chx, chy, 8)) label(chx, chy, y.ch.st == 4 ? "CHARGING" : "CHARGER");
}

static void drawMap(const View& v) {
  const Ship& s = *v.s;
  const MapFrame* m = v.m && v.m->have ? v.m : nullptr;
  Proj p;
  if (m) { p.cx = m->cx; p.cy = m->cy; p.mpp = m->mpp; }
  else { p.cx = s.x; p.cy = s.y; p.mpp = v.zoom == ZOOM_AUTO ? 10 : zoomMpp(v.zoom); }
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
  drawYard(p, s, v.now);
  // the bases and anomalies; then their names where there is room (her base's mark not over its own yard)
  bool yard = s.yd.have && p.mpp <= 8;
  for (int i = s.npoi - 1; i >= 0; i--) {
    int x, y;
    w2s(p, s.poi[i].x, s.poi[i].y, x, y);
    if (yard && s.poi[i].k == 1) continue;
    if (inMap(x, y, 6)) poiMark(x, y, s.poi[i].k);
  }
  if (s.crs) { int tx, ty; w2s(p, s.cx, s.cy, tx, ty); if (inMap(tx, ty)) label(tx, ty, s.cname); }
  if (s.gt) { int gx, gy; w2s(p, s.gtx, s.gty, gx, gy); char t[24]; snprintf(t, sizeof t, "G %s", s.gtname); if (inMap(gx, gy)) label(gx + 4, gy, t); }
  for (int i = 0; i < s.npoi; i++) {
    int x, y;
    w2s(p, s.poi[i].x, s.poi[i].y, x, y);
    if (inMap(x, y)) label(x, y, s.poi[i].name);
  }
  // close (8 m a pixel or less): her hull as it is, 260 m by 48 (ship.c ship_hull_r), dashed, her dart in its middle
  if (p.mpp <= 8 && inMap(sx, sy, (int)(140 / p.mpp))) {
    const float hd = s.hdg * 0.0174533f, fx = sinf(hd), fy = cosf(hd);
    auto hullR = [](float x) {
      float u = (x + 130.f) / 260.f;
      if (u <= 0 || u >= 1) return 0.f;
      if (u >= 0.8f) { float q = (u - 0.8f) / 0.2f; return 24.f * sqrtf(fmaxf(0, 1 - q * q)); }
      if (u >= 0.35f) return 24.f;
      float w = (0.35f - u) / 0.35f; return 24.f * (1 - 0.94f * w * w);
    };
    const int N = 24;
    int hx[2][N + 1], hy[2][N + 1];
    for (int i = 0; i <= N; i++) {
      float xs = -130.f + 260.f * i / N, r = hullR(xs);
      for (int side = 0; side < 2; side++) {
        float rr = side ? -r : r;
        int qx, qy; w2s(p, s.x + fx * xs + fy * rr, s.y + fy * xs - fx * rr, qx, qy);
        hx[side][i] = qx; hy[side][i] = qy;
      }
    }
    for (int pass = 0; pass < 2; pass++)                                // a paper edge, then the line: clear on the photo
      for (int side = 0; side < 2; side++)
        for (int i = 1; i <= N; i++) line(hx[side][i - 1], hy[side][i - 1], hx[side][i], hy[side][i], pass ? (p.mpp <= 3 ? 2 : 1) : (p.mpp <= 3 ? 4 : 3), pass == 1);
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
  if (m && m->kind == 1) snprintf(z, sizeof z, "THE WAY %.0fKM", MAP_W * p.mpp / 1000);
  else {
    int zz = m ? m->zoom : v.zoom;
    float km = MAP_W * p.mpp / 1000;
    const char* w = m && m->kind == 2 ? "END " : zz == ZOOM_AUTO ? "AUTO " : "";
    if (km < 1) snprintf(z, sizeof z, "%s%.0fM", w, km * 1000); else snprintf(z, sizeof z, "%s%.1fKM", w, km);
  }
  tiny(MAP_W - tinyW(z) - 4, MAP_H - 12, z, true, true);
}

// ---------------------------------------------------------------- the panel (text columns 34-49)

// ---- the panel as a flight deck's navigation display (1.5): the heading tape, the speed and height tapes with the
// climb in between, the mode and the phase of flight; the ship's systems as gauges; the run's steps and the way to go;
// GLOVIA. All drawn in the panel's 132 pixels (x 268-399).
constexpr int PX0 = MAP_W + 4, PXW = gfx::W - PX0;          // 268, 132
static void pclip(bool on) { if (on) { CX0 = PX0; CX1 = gfx::W; CY0 = 0; CY1 = gfx::H; } else { CX0 = 0; CX1 = MAP_W; CY0 = 0; CY1 = MAP_H; } }
static void ptxt(int x, int y, const char* t, bool ink = true) { tiny(x, y, t, ink, false); }
static void fitWords(char* o, int n, const char* t, int maxW) {    // as much of it as fits, cut at a word
  snprintf(o, n, "%s", t);
  int fit = maxW / 7;
  if ((int)strlen(o) <= fit) return;
  o[fit] = 0;
  char* sp = strrchr(o, ' ');
  if (sp && sp - o > fit / 2) *sp = 0;
  static const char* const SMALL[] = {"FOR", "TO", "AT", "OF", "THE", "IN", "ON", "A", "AND"};   // (not left hanging)
  for (int k = 0; k < 2; k++) {
    sp = strrchr(o, ' ');
    if (!sp || sp - o <= fit / 3) break;
    bool small = false;
    for (const char* w : SMALL) small |= !strcmp(sp + 1, w);
    if (!small) break;
    *sp = 0;
  }
}
static void ptxtC(int cx, int y, const char* t, bool ink = true) { tiny(cx - tinyW(t) / 2, y, t, ink, false); }
static void ptxtR(int rx, int y, const char* t, bool ink = true) { tiny(rx - tinyW(t), y, t, ink, false); }
static void pframe(int x, int y, int w, int h) { fill(x, y, w, 1, true); fill(x, y + h - 1, w, 1, true); fill(x, y, 1, h, true); fill(x + w - 1, y, 1, h, true); }
static void ptag(int x, int y, const char* t, bool on) {     // an annunciator: lit (inverse) when on, framed when not
  int w = tinyW(t) + 5;
  if (on) { fill(x, y, w, 11, true); ptxt(x + 3, y + 2, t, false); } else { pframe(x, y, w, 11); ptxt(x + 3, y + 2, t); }
}
static void sectionHead(int y, const char* t, const char* r = "") {
  fill(PX0, y + 4, PXW, 1, true);
  int w = tinyW(t) + 4;
  fill(PX0 + 3, y, w, 9, false); ptxt(PX0 + 5, y + 1, t);
  if (r[0]) { int rw = tinyW(r) + 4; fill(gfx::W - 3 - rw, y, rw, 9, false); ptxtR(gfx::W - 5, y + 1, r); }
}

// the heading tape: 2 px a degree, a tick each 5, a number each 30 (N E S W); her heading in the box; the course's bug
static void headingTape(const Ship& s, int y0, uint32_t now) {
  const int cx = PX0 + PXW / 2, h = (s.hdg % 360 + 360) % 360;
  pframe(PX0, y0, PXW, 30);
  for (int d = -36; d <= 36; d++) {
    int a = h + d, an = ((a % 360) + 360) % 360, x = cx + d * 2 - (0);
    if (an % 5) continue;
    int len = an % 10 ? 3 : 6;
    fill(x, y0 + 29 - len, 1, len, true);
    if (an % 10 == 0 && abs(d) > 9) {                  // (a number each 10: tens of degrees; N E S W)
      char t[4];
      const char* nm = an == 0 ? "N" : an == 90 ? "E" : an == 180 ? "S" : an == 270 ? "W" : nullptr;
      if (nm) snprintf(t, sizeof t, "%s", nm); else snprintf(t, sizeof t, "%d", an / 10);
      ptxtC(x + 1, y0 + 13, t);
    }
  }
  // the course's bug: a filled notch at its bearing (at the edge, half, when it is off the tape)
  if (s.crs) {
    int brg = ((int)lround(atan2(s.cx - s.x, s.cy - s.y) * 57.29578) + 360) % 360, d = ((brg - h + 540) % 360) - 180;
    int x = cx + (d < -32 ? -32 : d > 32 ? 32 : d) * 2;
    bool off = d < -32 || d > 32;
    if (!off || (now / 400) % 2) tri(x - 4, y0 + 29, x + 4, y0 + 29, x, y0 + 23, true);
  }
  // her heading: a box over the middle, a pointer down
  char b[8];
  snprintf(b, sizeof b, "%03d", h);
  fill(cx - 13, y0, 27, 12, true);
  ptxt(cx - 10, y0 + 2, b, false);
  tri(cx - 3, y0 + 12, cx + 4, y0 + 12, cx, y0 + 16, true);
}

// a vertical tape: value in the middle box, ticks each 'step', numbers each 'lab'; ppu pixels a unit
static void vtape(int x0, int y0, int w, int h, float val, float ppu, int step, int lab, bool right, const char* unit, float lo) {
  pframe(x0, y0, w, h);
  const int cy = y0 + h / 2;
  int first = (int)floorf((val - (h / 2) / ppu) / step) * step, last = (int)ceilf((val + (h / 2) / ppu) / step) * step;
  for (int v = first; v <= last; v += step) {
    if (v < lo) continue;
    int y = cy - (int)lroundf((v - val) * ppu);
    if (y <= y0 + 1 || y >= y0 + h - 2) continue;
    int len = v % lab ? 3 : 6;
    if (right) fill(x0 + w - 1 - len, y, len, 1, true); else fill(x0 + 1, y, len, 1, true);
    if (v % lab == 0 && abs(y - cy) > 9) { char t[8]; snprintf(t, sizeof t, "%d", v); if (right) ptxt(x0 + 3, y - 3, t); else ptxtR(x0 + w - 2, y - 3, t); }
  }
  char b[8];
  snprintf(b, sizeof b, "%d", (int)lroundf(val));
  fill(x0, cy - 6, w, 13, true);
  ptxtC(x0 + w / 2, cy - 3, b, false);
  if (right) tri(x0 - 4, cy, x0, cy - 4, x0, cy + 4, true); else tri(x0 + w + 3, cy, x0 + w - 1, cy - 4, x0 + w - 1, cy + 4, true);
  ptxtC(x0 + w / 2, y0 + h + 2, unit);
}

static void gauge(int cx, int y0, const char* labl, int pct, bool flag, bool warn, uint32_t now) {   // a column gauge
  const int w = 12, h = 28, x0 = cx - w / 2;
  char b[8];
  snprintf(b, sizeof b, "%d", pct < 0 ? 0 : pct > 999 ? 999 : pct);
  ptxtC(cx + 1, y0, b);
  pframe(x0, y0 + 10, w, h);
  int p = pct < 0 ? 0 : pct > 100 ? 100 : pct, f = (h - 4) * p / 100;
  bool low = p < 15;
  if (!low || (now / 500) % 2) fill(x0 + 2, y0 + 10 + h - 2 - f, w - 4, f, true);
  for (int k = 1; k < 4; k++) fill(x0 - 2, y0 + 10 + k * h / 4, 2, 1, true);           // (quarters)
  if (low) for (int y = y0 + 12; y < y0 + 10 + h - 2 - f; y += 3) fill(x0 + 2, y, w - 4, 1, true);
  if (flag) {                                                                              // charging: a bolt
    int bx = x0 + w + 2, by = y0 + 16;
    line(bx + 3, by, bx, by + 5, 1, true); line(bx, by + 5, bx + 3, by + 5, 1, true); line(bx + 3, by + 5, bx, by + 10, 1, true);
  }
  if (warn && (now / 400) % 2) { fill(x0 + w + 2, y0 + 14, 2, 8, true); fill(x0 + w + 2, y0 + 24, 2, 2, true); }
  ptxtC(cx + 1, y0 + 10 + h + 2, labl);
}

static void drawPanel(const View& v) {
  const Ship& s = *v.s;
  char b[64];
  fill(MAP_W, 0, gfx::W - MAP_W, gfx::H, false);
  fill(MAP_W, 0, 1, gfx::H, true);
  fill(MAP_W + 2, 0, 1, gfx::H, true);
  pclip(true);
  // the title: AP-7, the game's time, LIVE / AWAY
  fill(PX0, 0, PXW, 12, true);
  ptxt(PX0 + 3, 2, "AP-7", false);
  const char* tm = strchr(s.tm, ' ');
  bool on = v.link == LK_UP && (v.game || s.aw);
  snprintf(b, sizeof b, "%s%s", tm ? tm + 1 : s.tm, !on ? "" : v.game ? " LIVE" : " AWAY");
  ptxtR(gfx::W - 3, 2, b, false);
  if (on && (v.now / (v.game ? 500 : 1500)) % 2) fill(PX0 + 36, 4, 4, 4, false);
  // the heading tape
  headingTape(s, 14, v.now);
  // the speed tape (left), the height over the ground (right); between them the mode, the phase, the climb, the wind
  const int ty = 50, th = 86;
  vtape(PX0, ty, 32, th, (float)s.spd, 2.f, 5, 20, false, "KM/H", 0);
  vtape(gfx::W - 32, ty, 32, th, s.st ? 0.f : (float)s.agl, 0.8f, 10, 50, true, "M", 0);
  const int mx = PX0 + 36, mw = PXW - 72, mc = mx + mw / 2;
  ptag(mx + 2, ty, s.ap ? "AP" : "HAND", s.ap && s.pwr);
  if (s.crs && s.ap) ptag(mx + mw - 26, ty, "NAV", true);
  const char* ph = s.st == 2 ? "MOORED" : s.st == 1 ? "LANDED" : s.spd < 4 ? "HOVER" : s.vs > 0.5f ? "CLIMB" : s.vs < -0.5f ? "DESCENT" : "CRUISE";
  if (!s.pwr) ph = "NO POWER";
  ptxtC(mc + 1, ty + 15, ph);
  // the climb: a scale of 3 m/s up and down, a needle from the middle
  const int vy = ty + 50, vx = mc;
  fill(vx - 1, vy - 24, 1, 49, true);
  for (int k = -3; k <= 3; k++) fill(vx - (k ? 3 : 6), vy - k * 8, k ? 3 : 6, 1, true);
  float vs = s.vs < -3.2f ? -3.2f : s.vs > 3.2f ? 3.2f : s.vs;
  int ny = vy - (int)lroundf(vs * 8);
  line(vx + 1, vy, vx + 12, ny, 2, true);
  disc(vx + 12, ny, 2, true);
  snprintf(b, sizeof b, "%+.1f", s.vs);
  if (s.st) snprintf(b, sizeof b, "0.0");
  ptxt(vx + 4, vy + 17, b);
  // the wind: an arrow blowing in, turned to her heading (up: on her nose), its strength
  {
    int wx = mx + 9, wy = ty + 75, rel = ((s.wfrom - s.hdg) % 360 + 360) % 360;
    float a = rel * 0.0174533f;
    ring(wx, wy, 7, true);
    int x0 = wx + (int)lroundf(sinf(a) * 7), y0 = wy - (int)lroundf(cosf(a) * 7), x1 = wx - (int)lroundf(sinf(a) * 4), y1 = wy + (int)lroundf(cosf(a) * 4);
    line(x0, y0, x1, y1, 1, true);
    disc(x1, y1, 1, true);
    snprintf(b, sizeof b, "%dKN", s.wkn);
    ptxt(mx + 1, ty + 85, b);
  }
  // the systems: cells, gas, hull as gauges; main power
  const int sy = 152;
  sectionHead(sy, "SYSTEMS");
  gauge(PX0 + 18, sy + 12, "CELL", s.cells, s.chg && (v.now / 500) % 2, false, v.now);
  gauge(PX0 + 50, sy + 12, "GAS", s.gas, false, false, v.now);
  gauge(PX0 + 82, sy + 12, "HULL", s.hull, false, s.leaks > 0, v.now);
  ptag(PX0 + 101, sy + 22, "PWR", s.pwr);
  if (s.chg) ptag(PX0 + 101, sy + 36, "CHG", true);
  if (s.leaks) { snprintf(b, sizeof b, "%d LK", s.leaks); ptag(PX0 + 101, sy + 50, b, (v.now / 500) % 2); }
  // the run: its steps as lights (done, now, to come), the step in words, the way from where she set out to the course
  const int ry = 214;
  sectionHead(ry, s.rk[0] ? s.rk : "ROUTE");
  if (s.rstep >= 0) {
    for (int k = 0; k < 5; k++) {
      int x = gfx::W - 62 + k * 12, y = ry + 4;
      if (k) fill(x - 9, y, 6, 1, true);
      if (k < s.rstep) disc(x, y, 3, true, true);
      else if (k == s.rstep) { disc(x, y, 4, true, true); if ((v.now / 500) % 2) disc(x, y, 2, false, true); }
      else { disc(x, y, 3, false, true); ring(x, y, 3, true); }
    }
  }
  if (s.lp[0] && s.lp[2] > 0) {                                                             // loading: a crate for each
    snprintf(b, sizeof b, "%s %d/%d", s.lp[0] == 1 ? "LOAD" : "UNLOAD", s.lp[1], s.lp[2]);
    ptxt(PX0 + 3, ry + 13, b);
    for (int k = 0; k < s.lp[2] && k < 6; k++) { int bx = PX0 + 4 + tinyW(b) + 4 + k * 9; fill(bx, ry + 13, 7, 8, true); if (k >= s.lp[1]) fill(bx + 1, ry + 14, 5, 6, false); }
  } else {
    char r[40];
    fitWords(r, sizeof r, s.run[0] ? s.run : s.crs ? "ON COURSE" : "NO RUN ON", PXW - 6);
    ptxt(PX0 + 3, ry + 13, r);
  }
  {
    static char lastC[24] = "";
    static int dmax = 1;
    if (strcmp(lastC, s.cname)) { snprintf(lastC, sizeof lastC, "%s", s.cname); dmax = s.cdist > 1 ? s.cdist : 1; }
    if (s.cdist > dmax) dmax = s.cdist;
    const int lx0 = PX0 + 6, lx1 = gfx::W - 10, ly = ry + 30;
    if (s.crs) {
      float f = 1.f - (float)s.cdist / dmax;
      f = f < 0 ? 0 : f > 1 ? 1 : f;
      int sx = lx0 + (int)((lx1 - lx0) * f);
      fill(lx0, ly, sx - lx0, 2, true);                                                    // flown: solid
      for (int x = sx; x < lx1; x += 4) fill(x, ly, 2, 2, true);                            // to go: dashed
      disc(lx0, ly, 2, true, true);
      fill(lx1, ly - 9, 1, 11, true); fill(lx1, ly - 9, 6, 4, true);                        // the flag
      tri(sx + 5, ly + 1, sx - 3, ly - 4, sx - 3, ly + 6, true);                            // her
      char d[12], e[12] = "-";
      if (s.cdist >= 1000) snprintf(d, sizeof d, "%.1fKM", s.cdist / 1000.0); else snprintf(d, sizeof d, "%dM", s.cdist);
      if (s.eta >= 0) { if (s.eta >= 3600) snprintf(e, sizeof e, "%dH%02d", s.eta / 3600, s.eta / 60 % 60); else snprintf(e, sizeof e, "%dMIN", (s.eta + 59) / 60); }
      ptxt(PX0 + 3, ry + 37, d);
      snprintf(b, sizeof b, "ETA %s", e);
      ptxtR(gfx::W - 3, ry + 37, b);
    } else ptxtC(PX0 + PXW / 2, ry + 30, "NO COURSE SET");
  }
  // GLOVIA: what she is doing; yours to do first, blinking
  const int gy = 264;
  const Todo* td = nullptr;
  for (int i = 0; i < s.ntodo && !td; i++) if (s.todo[i].tag == 3) td = &s.todo[i];
  fill(PX0, gy, PXW, 11, true);
  snprintf(b, sizeof b, "GLOVIA %s", !s.gl ? "-" : !s.gon ? "OFF" : s.gheld ? "HOLD" : "ON");
  ptxt(PX0 + 3, gy + 2, b, false);
  if (s.gl && s.gon && !s.gheld && (v.now / 700) % 2) disc(gfx::W - 8, gy + 5, 2, false, true);
  if (td) {
    char t2[40]; snprintf(t2, sizeof t2, "YOU: %s", td->text);
    fitWords(b, sizeof b, t2, PXW - 6);
    if ((v.now / 600) % 2) { fill(PX0, gy + 13, PXW, 11, true); ptxt(PX0 + 3, gy + 15, b, false); } else ptxt(PX0 + 3, gy + 15, b);
    fitWords(b, sizeof b, s.doing, PXW - 6);
    ptxt(PX0 + 3, gy + 27, b);
  } else {
    const char* p = s.gl ? s.doing : "";
    for (int r = 0; r < 2 && *p; r++) {                                                     // two lines, at spaces
      while (*p == ' ') p++;
      int n = (int)strlen(p);
      if (n > 18) { n = 18; while (n > 0 && p[n] != ' ') n--; if (!n) n = 18; }
      char l[20]; memcpy(l, p, n); l[n] = 0;
      ptxt(PX0 + 3, gy + 15 + r * 12, l);
      p += n;
    }
  }
  pclip(false);
}

// ---------------------------------------------------------------- the link screen (no game yet), the info box

static void drawLink(const View& v) {
  clear(false);
  bar(0, true);
  text(1, 0, "VOYAGE.EXE", true);
  textRight(48, 0, "LEVIATHAN VOYAGE", true);
  battery::drawRight((48 - 16) * 8 - 6, TOP + 1, gfx::px, false, 2);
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
  char hb[52];
  snprintf(hb, sizeof hb, "%s: SCREENS (SYSTEM, RADIO)  HOLD %s: DARK", v.swap ? "BOOT" : "KEY", v.swap ? "KEY" : "BOOT");
  text(1, 17, hb);
}

// ---------------------------------------------------------------- the other screens (RIGHT: the next one)

static const char* rightName(const View& v) { return v.swap ? "BOOT" : "KEY"; }
static const char* leftName(const View& v) { return v.swap ? "KEY" : "BOOT"; }

// text wrapped at spaces into width columns, at most rows rows; > at the end if it goes on
static int wrapText(int col, int row, int width, int rows, const char* s, bool inv = false) {
  const char* p = s;
  int r = 0;
  for (; r < rows && *p; r++) {
    while (*p == ' ') p++;
    char b[52] = "";
    int n = (int)strlen(p);
    if (n > width) { n = width; while (n > 0 && p[n] != ' ') n--; if (n == 0) n = width; }
    memcpy(b, p, n); b[n] = 0;
    if (r == rows - 1 && (int)strlen(p) > n) { if (n >= width) n = width - 1; b[n] = '>'; b[n + 1] = 0; }
    text(col, row + r, b, inv);
    p += n;
  }
  return r;
}

// the top bar: the screens, this one marked; the game's state on the right
static void pageTop(const View& v) {
  clear(false);
  bar(0, true);
  static const char* N[SCR_N] = {"MAP", "SHIP", "VOYAGE", "NEAR", "RADIO", "SYSTEM"};
  int c = 1;
  for (int i = 0; i < SCR_N; i++) {
    char b[12];
    snprintf(b, sizeof b, " %s ", N[i]);
    text(c, 0, b, i != v.scr);
    c += (int)strlen(b);
  }
  const Ship* s = v.s;
  const char* st = v.link != LK_UP ? "OFFLINE" : v.game ? "LIVE" : s && s->have && s->aw ? "AWAY" : "GAME OFF";
  textRight(48, 0, st, true);
}
static void pageFoot(const View& v, const char* left) {
  char b[52];
  snprintf(b, sizeof b, "%s: NEXT SCREEN   %s: %s", rightName(v), leftName(v), left);
  bar(17, true);
  text(1, 17, b, true);
  battery::drawRight((COLS - 1) * 8 - 2, TOP + 17 * 16 + 1, gfx::px, false, 2);  // the battery, bottom right
}
static void hrule(int row, const char* title, const char* right = "") {
  for (int c = 0; c < COLS; c++) cell(c, row, 0xC4);
  if (title[0]) { char b[48]; snprintf(b, sizeof b, " %s ", title); text(2, row, b); }
  if (right[0]) { char b[48]; snprintf(b, sizeof b, " %s ", right); textRight(47, row, b); }
}
// a wide bar: label, frame, fill, the number; x in cells
static void wbar(int col, int row, int cols, const char* labl, int pct, bool flag) {
  char b[12];
  snprintf(b, sizeof b, "%-5s", labl);
  text(col, row, b);
  if (flag) cell(col + 5, row, '+');
  snprintf(b, sizeof b, "%3d%%", pct < 0 ? 0 : pct > 999 ? 999 : pct);
  text(col + cols - 4, row, b);
  int x0 = (col + 6) * 8, y0 = TOP + row * 16 + 3, w = (cols - 11) * 8, h = 10;
  fill(x0, y0, w, h, true);
  fill(x0 + 1, y0 + 1, w - 2, h - 2, false);
  int f = (w - 4) * (pct < 0 ? 0 : pct > 100 ? 100 : pct) / 100;
  fill(x0 + 2, y0 + 2, f, h - 4, true);
  if (pct < 15 && pct >= 0) for (int x = x0 + 2 + f; x < x0 + w - 2; x += 3) fill(x, y0 + 2, 1, h - 4, true);
}
static const char* compassPt(int deg) {
  static const char* P[16] = {"N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE", "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW"};
  return P[(((deg % 360) + 360) % 360 * 16 + 180) / 360 % 16];
}
static void fmtDist(char* d, size_t n, double m) {
  if (m >= 10000) snprintf(d, n, "%.0fKM", m / 1000); else if (m >= 1000) snprintf(d, n, "%.1fKM", m / 1000); else snprintf(d, n, "%dM", (int)m);
}
static void fmtEta(char* e, size_t n, int eta) {
  if (eta < 0) snprintf(e, n, "-");
  else if (eta >= 3600) snprintf(e, n, "%dH%02d", eta / 3600, eta / 60 % 60);
  else snprintf(e, n, "%d MIN", (eta + 59) / 60);
}
// a dart at (cx, cy), pointing deg (0 = up = north), r long
static void dart(float cx, float cy, int deg, float r, bool ink) {
  float a = deg * 0.0174533f, sx = sinf(a), cy_ = -cosf(a);
  float tx = cx + sx * r, ty = cy + cy_ * r;
  float bx = cx - sx * r * 0.55f, by = cy - cy_ * r * 0.55f;
  float lx = cx - sx * r * 0.85f - cy_ * r * 0.5f, ly = cy - cy_ * r * 0.85f + sx * r * 0.5f;
  float rx = cx - sx * r * 0.85f + cy_ * r * 0.5f, ry = cy - cy_ * r * 0.85f - sx * r * 0.5f;
  tri(tx, ty, lx, ly, bx, by, ink);
  tri(tx, ty, rx, ry, bx, by, ink);
}

static void drawShip(const View& v) {
  const Ship& s = *v.s;
  char b[64];
  pageTop(v);
  // the compass: north up, her heading as a dart, the wind blowing in from its side
  const int cx = 84, cy = TOP + 16 + 128, R = 74;
  ring(cx, cy, R, true); ring(cx, cy, R - 1, true);
  for (int d = 0; d < 360; d += 10) {
    float a = d * 0.0174533f; int len = d % 90 == 0 ? 10 : d % 30 == 0 ? 6 : 3;
    for (int k = 0; k < len; k++) mdot(cx + (int)lroundf(sinf(a) * (R - 2 - k)), cy - (int)lroundf(cosf(a) * (R - 2 - k)), true);
  }
  tiny(cx - 3, cy - R + 13, "N", true, false); tiny(cx + R - 20, cy - 4, "E", true, false);
  tiny(cx - 3, cy + R - 21, "S", true, false); tiny(cx - R + 14, cy - 4, "W", true, false);
  dart(cx, cy, s.hdg, 40, true);
  if (s.wkn > 0) {                                   // the wind: an arrow from where it comes
    float a = s.wfrom * 0.0174533f;
    int x0 = cx + (int)(sinf(a) * (R + 12)), y0 = cy - (int)(cosf(a) * (R + 12)), x1 = cx + (int)(sinf(a) * (R - 16)), y1 = cy - (int)(cosf(a) * (R - 16));
    line(x0, y0, x1, y1, 2, true, 3);
    dart((float)x1, (float)y1, (s.wfrom + 180) % 360, 7, true);
  }
  snprintf(b, sizeof b, "HDG %03d\xF8 %s", (s.hdg % 360 + 360) % 360, compassPt(s.hdg));
  text(3, 16, b);
  // the numbers
  const int C = 22;
  text(C, 1, "SPEED");
  snprintf(b, sizeof b, "%d", s.spd); big(C * 8, TOP + 2 * 16, b, 3, true);
  text(C + (int)strlen(b) * 3 + 1, 3, "KM/H");
  if (s.st == 2) { text(C, 5, "MOORED AT"); snprintf(b, sizeof b, "%.26s", s.base[0] ? s.base : "THE BASE"); text(C, 6, b); }
  else if (s.st == 1) { text(C, 5, "ON HER GEAR"); big(C * 8, TOP + 6 * 16, "LANDED", 2, true); }
  else {
    text(C, 5, "OVER THE GROUND");
    snprintf(b, sizeof b, "%d", s.agl); big(C * 8, TOP + 6 * 16, b, 3, true);
    int w = (int)strlen(b) * 3;
    text(C + w + 1, 7, "M");
    if (s.vs > 0.2f || s.vs < -0.2f) { snprintf(b, sizeof b, "%c%.1f M/S", s.vs > 0 ? 0x18 : 0x19, fabsf(s.vs)); text(C + w + 3, 7, b); }
  }
  wbar(C, 9, 27, "CELLS", s.cells, s.chg && (v.now / 500) % 2);
  wbar(C, 10, 27, "GAS", s.gas, false);
  wbar(C, 11, 27, s.leaks ? "HULL!" : "HULL", s.hull, false);
  snprintf(b, sizeof b, "%s  %s%s", !s.pwr ? "POWER OFF" : "POWER ON", s.ap ? "AUTOPILOT" : "BY HAND", s.chg ? "  CHARGING" : "");
  text(C, 12, b);
  snprintf(b, sizeof b, "WIND %03d\xF8 %d KN  %.12s", s.wfrom % 360, s.wkn, s.wx[0] ? s.wx : "");
  text(C, 13, b);
  if (s.leaks) { snprintf(b, sizeof b, "%d LEAK%s IN THE HULL", s.leaks, s.leaks > 1 ? "S" : ""); text(C, 14, b, (v.now / 600) % 2); }
  snprintf(b, sizeof b, "%.5f%c %.5f%c", fabs(s.lat), s.lat >= 0 ? 'N' : 'S', fabs(s.lon), s.lon >= 0 ? 'E' : 'W');
  text(C, 15, b);
  snprintf(b, sizeof b, "GAME TIME %s", s.tm);
  text(C, 16, b);
  pageFoot(v, "THE MAP");
}

static void drawVoyage(const View& v) {
  const Ship& s = *v.s;
  char b[64];
  pageTop(v);
  hrule(1, "COURSE");
  if (s.crs) {
    big(16, TOP + 2 * 16, s.cname, 2, true);
    char d[16], e[16];
    fmtDist(d, sizeof d, s.cdist); fmtEta(e, sizeof e, s.eta);
    int brg = (int)lround(atan2(s.cx - s.x, s.cy - s.y) * 57.29578);
    brg = (brg + 360) % 360;
    snprintf(b, sizeof b, "%s TO GO   ETA %s   BEARING %03d\xF8 %s", d, e, brg, compassPt(brg));
    text(2, 4, b);
  } else text(2, 2, "NO COURSE SET");
  hrule(5, s.rk[0] ? s.rk : "RUN");
  wrapText(2, 6, 46, 1, s.run[0] ? s.run : "NO RUN ON");
  // the crates aboard, with their codes (the game's log book)
  snprintf(b, sizeof b, "CRATES ABOARD %d", s.ncg);
  hrule(7, b);
  if (!s.ncg) text(2, 8, "NONE");
  for (int i = 0; i < s.ncg && i < 3; i++) {
    const Crate& k = s.cg[i];
    if (i == 2 && s.ncg > 3) snprintf(b, sizeof b, "%-9s %-16.16s +%d MORE", k.code, k.what, s.ncg - 2);
    else snprintf(b, sizeof b, "%-9s %-16.16s > %.18s", k.code, k.what, k.to[0] ? k.to : "?");
    text(2, 8 + i, b);
  }
  hrule(11, "GLOVIA", !s.gl ? "" : !s.gon ? "OFF" : s.gheld ? "HOLDING" : "ON");
  wrapText(2, 12, 46, 2, s.gl ? s.doing : "-");
  hrule(14, "TO DO");
  static const char* TAG[4] = {"", "DOING", "TO DO", "YOU"};
  if (!s.ntodo) text(2, 15, "NOTHING WAITING");
  for (int i = 0; i < s.ntodo && i < 2; i++) {
    const Todo& t = s.todo[i];
    snprintf(b, sizeof b, "%-5s %.23s", TAG[t.tag & 3], t.text);
    text(2, 15 + i, b, t.tag == 3 && (v.now / 600) % 2);
    if (t.prog >= 0) {
      int x0 = 33 * 8, y0 = TOP + (15 + i) * 16 + 4, w = 15 * 8, h = 8, f = (int)((w - 4) * (t.prog > 1 ? 1 : t.prog));
      fill(x0, y0, w, h, true); fill(x0 + 1, y0 + 1, w - 2, h - 2, false); fill(x0 + 2, y0 + 2, f, h - 4, true);
    }
  }
  pageFoot(v, "THE MAP");
}

static void drawNear(const View& v) {
  const Ship& s = *v.s;
  char b[64];
  pageTop(v);
  text(1, 1, "KIND       NAME                DISTANCE  WAY");
  for (int c = 1; c < 49; c++) cell(c, 2, 0xC4);
  static const char* K[6] = {"AIRPORT", "HER BASE", "HARBOR", "ANOMALY", "CATALOGUED", "LOOKED AT"};
  // nearest first, from where she is now
  int ord[NPOI], n = s.npoi < NPOI ? s.npoi : NPOI;
  double dist[NPOI];
  for (int i = 0; i < n; i++) { ord[i] = i; dist[i] = hypot(s.poi[i].x - s.x, s.poi[i].y - s.y); }
  for (int i = 1; i < n; i++) { int k = ord[i], j = i - 1; while (j >= 0 && dist[ord[j]] > dist[k]) { ord[j + 1] = ord[j]; j--; } ord[j + 1] = k; }
  if (!n) wrapText(1, 4, 48, 3, "NOTHING NEAR ENOUGH. THE GAME SENDS THE BASES AND ANOMALIES ROUND HER (MORE AT A WIDER ZOOM).");
  for (int r = 0; r < n && r < 14; r++) {
    const Poi& q = s.poi[ord[r]];
    char d[16];
    fmtDist(d, sizeof d, dist[ord[r]]);
    int brg = ((int)lround(atan2(q.x - s.x, q.y - s.y) * 57.29578) + 360) % 360;
    snprintf(b, sizeof b, "%-10.10s %-19.19s %8s  %03d %s", K[q.k < 6 ? q.k : 0], q.name, d, brg, compassPt(brg));
    text(1, 3 + r, b, q.k == 1);
  }
  pageFoot(v, "THE MAP");
}

static void drawRadio(const View& v) {
  char b[64];
  pageTop(v);
  if (!v.spk) { snprintf(b, sizeof b, "SPEAKER: %.38s", v.spkst); text(1, 1, b); }
  else {
    text(1, 1, "SPEAKER");
    int x0 = 10 * 8, y0 = TOP + 16 + 3, w = 20 * 8, h = 10;
    fill(x0, y0, w, h, true); fill(x0 + 1, y0 + 1, w - 2, h - 2, false); fill(x0 + 2, y0 + 2, (w - 4) * v.vol / 100, h - 4, true);
    snprintf(b, sizeof b, v.vol ? "VOLUME %d" : "OFF", v.vol);
    text(32, 1, b);
    if (v.talking && (v.now / 300) % 2) text(44, 1, "\x0E SAYS", true);
  }
  snprintf(b, sizeof b, "LINES HEARD %lu  WITH VOICE %lu", (unsigned long)v.words, (unsigned long)v.voices);
  text(1, 2, b);
  hrule(3, "HEARD ON THE RADIO");
  int row = 4;
  if (!v.nsaid) wrapText(1, 5, 48, 3, "NOTHING YET. ALL THE BASES' TOWERS TALK TO HER ON COMS; GLOVIA TOO. WHAT THEY SAY COMES HERE, AND ON THE SPEAKER.");
  for (int i = 0; i < v.nsaid && row < 16; i++) {
    const Said& q = v.said[i];
    snprintf(b, sizeof b, " %s %.30s ", q.tm[0] ? q.tm : "--:--", q.who[0] ? q.who : q.k ? "GROUND CONTROL" : "GLOVIA");
    text(1, row, b, true);
    row++;
    row += wrapText(2, row, 47, row + 2 <= 16 ? 2 : 1, q.text);
  }
  pageFoot(v, v.spk ? "LOUDER / OFF" : "THE MAP");
}

static void drawSystem(const View& v) {
  char b[64];
  pageTop(v);
  int r = 2;
  snprintf(b, sizeof b, "VOYAGE.EXE %s  (C) error.blue", v.ver); text(2, r++, b);
  r++;
  snprintf(b, sizeof b, "LINK CODE    %s", v.code); text(2, r, b);
  big(26 * 8, TOP + r * 16 - 4, v.code, 2, true);
  r += 2;
  snprintf(b, sizeof b, "WIFI         %.30s", v.wifi[0] ? v.wifi : "NONE"); text(2, r++, b);
  snprintf(b, sizeof b, "IP           %s  %d DBM", v.ip[0] ? v.ip : "-", v.rssi); text(2, r++, b);
  static const char* L[4] = {"NO WIFI", "JOINING WIFI", "CONNECTING", "CONNECTED"};
  snprintf(b, sizeof b, "error.blue   %s", L[v.link & 3]); text(2, r++, b);
  snprintf(b, sizeof b, "GAME         %s", v.game ? "STREAMING" : v.s && v.s->have && v.s->aw ? "CLOSED: error.blue FLIES HER ON" : "NOT THERE"); text(2, r++, b);
  if (v.m && v.m->have) snprintf(b, sizeof b, "MAP          #%u  %.1f KM  %lus AGO", v.m->seq, MAP_W * v.m->mpp / 1000, (unsigned long)((v.now - v.m->at) / 1000));
  else snprintf(b, sizeof b, "MAP          NONE YET");
  text(2, r++, b);
  snprintf(b, sizeof b, "RECEIVED     %lu STATES  %lu MAPS", (unsigned long)v.states, (unsigned long)v.maps); text(2, r++, b);
  snprintf(b, sizeof b, "SPEAKER      %s", !v.spk ? v.spkst : v.vol ? "ON" : "OFF"); text(2, r, b);
  if (v.spk && v.vol) { snprintf(b, sizeof b, "VOLUME %d", v.vol); text(26, r, b); }
  r++;
  snprintf(b, sizeof b, "MEMORY       %luK FREE", (unsigned long)v.heapK); text(2, r, b);
  if (battery::present())
    snprintf(b, sizeof b, "BATTERY %d%% %s", battery::percent(), battery::full() ? "FULL" : battery::charging() ? "CHARGING" : "");
  else
    snprintf(b, sizeof b, "BATTERY NONE");
  text(26, r++, b);
  r++;
  snprintf(b, sizeof b, "%s: ZOOM ON MAP, ELSE NEXT  HOLD: MAP/NEXT", rightName(v)); text(2, r++, b);
  snprintf(b, sizeof b, "%s: ZOOM/VOLUME  HOLD 1S: DARK, 3S: NEW CODE", leftName(v)); text(2, r++, b);
  text(2, r++, "BOTH HELD 2 S: SWAP THEM");
  pageFoot(v, "THE MAP");
}

void drawScreen(const View& v) {
  bool have = v.s && v.s->have;
  if (v.scr == SCR_SYSTEM) drawSystem(v);
  else if (v.scr == SCR_RADIO) drawRadio(v);
  else if (!have) drawLink(v);
  else if (v.scr == SCR_SHIP) drawShip(v);
  else if (v.scr == SCR_VOYAGE) drawVoyage(v);
  else if (v.scr == SCR_NEAR) drawNear(v);
  else {
    drawMap(v);
    drawPanel(v);
    if (!v.game || v.link != LK_UP) {                    // the last picture, and why it stands still (or who flies her)
      const Ship& s = *v.s;
      bool away = v.link == LK_UP && s.aw;
      const char* t = v.link != LK_UP ? " NO CONNECTION " : !away ? " GAME OFF: LAST SEEN " : s.st || s.spd < 2 ? " GAME CLOSED: SHE WAITS " : " GAME CLOSED: SHE FLIES ON ";
      char b[40];
      snprintf(b, sizeof b, "%s%s", t, v.link != LK_UP || away ? "" : v.s->tm);
      if (!away && v.link == LK_UP) strncat(b, " ", sizeof b - strlen(b) - 1);
      tiny(MAP_W / 2 - tinyW(b) / 2, 4, b, false, true);
      for (int i = 0; i < tinyW(b) + 3; i++) { mdot(MAP_W / 2 - tinyW(b) / 2 - 2 + i, 3, true); mdot(MAP_W / 2 - tinyW(b) / 2 - 2 + i, 13, true); }
    }
    // the battery: the map's top right corner (under the notice when there is one)
    battery::drawRight(MAP_W - 3, !v.game || v.link != LK_UP ? 17 : 2, gfx::px, false, 1);
    if (v.toast && v.toast[0]) tiny(MAP_W / 2 - tinyW(v.toast) / 2, MAP_H - 28, v.toast, false, true);
    return;
  }
  if (v.toast && v.toast[0]) tiny(W / 2 - tinyW(v.toast) / 2, H - 40, v.toast, false, true, false);
}
