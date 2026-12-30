// Fingers on the screen -> mouse reports. No Arduino in here: tools/mini/test.cpp runs it on a computer.
//   PAD    one finger moves the pointer; a tap = left click, two quick taps = double click, tap and then hold = drag;
//          two fingers scroll (up/down and sideways), a tap with two = right click
//   STRIP  (right side) one finger scrolls
//   LEFT / RIGHT (bottom)  real buttons: hold one and move on the pad with another finger
//   BAR    (top) a tap opens the settings
#pragma once
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#define BAR_H 26
#define BTN_Y 270
#define STRIP_X 138
struct TouchMouse {
  enum Zone { PAD, STRIP, LEFT, RIGHT, BAR };
  struct Slot { bool on; int x, y, sx, sy; uint32_t t0; Zone z; bool moved; } s[2] = {};
  void (*report)(uint8_t buttons, int dx, int dy, int wheel, int pan) = nullptr;
  int speed = 2;                 // 1..5
  bool natural = true;           // the page follows the finger
  bool barTap = false;           // the top bar was tapped (the program clears it)
  int scrolled = 0;              // all scrolling so far in pixels, for the picture
  uint8_t held = 0;              // LEFT / RIGHT under a finger
  uint8_t tapBtn = 0;            // the left button, held by a tap (and by tap-and-drag)
  bool drag = false;

  uint8_t buttons() const { return held | tapBtn; }
  void reset() { s[0].on = s[1].on = false; held = tapBtn = 0; drag = gMoved = false; padN = 0; vel = velX = 0; ax = ay = aw = ap = 0; }

  void step(uint32_t t, int n, const int* xs, const int* ys) {
    int to[2] = {-1, -1}; bool used[2] = {false, false};
    int act = s[0].on + s[1].on;
    // which finger is which: the nearest one, as the chip may swap them
    if (act == 2 && n == 2) {
      long a = d2(0, xs[0], ys[0]) + d2(1, xs[1], ys[1]), b = d2(0, xs[1], ys[1]) + d2(1, xs[0], ys[0]);
      to[0] = a <= b ? 0 : 1; to[1] = 1 - to[0]; used[0] = used[1] = true;
    } else for (int i = 0; i < 2; i++) if (s[i].on) {
      int best = -1; long bd = 0;
      for (int k = 0; k < n; k++) if (!used[k]) { long d = d2(i, xs[k], ys[k]); if (best < 0 || d < bd) { best = k; bd = d; } }
      if (best >= 0 && act == 2 && n == 1 && i == 0 && d2(1, xs[best], ys[best]) < bd) best = -1;      // it is the other one's
      if (best >= 0) { to[i] = best; used[best] = true; }
    }
    float dt = lastT ? (float)(t - lastT) : 10; if (dt < 1) dt = 1; if (dt > 50) dt = 50;
    lastT = t;
    for (int i = 0; i < 2; i++) if (s[i].on && to[i] < 0) up(i, t);
    float mx = 0, my = 0; int padMoving = 0;
    for (int i = 0; i < 2; i++) if (s[i].on) {
      int nx = xs[to[i]], ny = ys[to[i]], dx = nx - s[i].x, dy = ny - s[i].y;
      if (!s[i].moved) {
        if (abs(nx - s[i].sx) + abs(ny - s[i].sy) <= 5) continue;      // still a tap, not a move
        s[i].moved = true; s[i].x = nx; s[i].y = ny; if (s[i].z == PAD) gMoved = true;
        continue;
      }
      s[i].x = nx; s[i].y = ny;
      if (s[i].z == PAD) { mx += dx; my += dy; padMoving++; }
      if (s[i].z == STRIP) { wheel(dy, 14); vel = vel * .6f + .4f * dy / dt; }
    }
    if (padMoving && gMax == 1) {
      float v = sqrtf(mx * mx + my * my) / dt;                          // pixels a millisecond: a fast finger goes further
      static const float K[6] = {0, .7f, 1.1f, 1.6f, 2.2f, 3.f};
      float g = K[speed < 1 ? 1 : speed > 5 ? 5 : speed] * (0.6f + fminf(v * 2.2f, 2.6f));
      ax += mx * g; ay += my * g;
      int ox = (int)ax, oy = (int)ay; ax -= ox; ay -= oy;
      if (ox || oy) send(ox, oy, 0, 0);
    } else if (padMoving) {
      float dx = mx / padN, dy = my / padN;
      if (fabsf(dx) > fabsf(dy) * 1.5f) { pan(dx); } else { wheel(dy, 12); vel = vel * .6f + .4f * dy / dt; }
    }
    for (int k = 0; k < n; k++) if (!used[k]) for (int i = 0; i < 2; i++) if (!s[i].on) { down(i, t, xs[k], ys[k]); break; }
    if (tapBtn && !cand && (int32_t)(t - tapUntil) >= 0) { tapBtn = 0; send(0, 0, 0, 0); }
    if (cand && !drag && (gMoved || t - gT0 > 200)) drag = true;
    if (!s[0].on && !s[1].on && fabsf(vel) > .02f) { wheel(vel * dt, 14); vel *= powf(.994f, dt); if (fabsf(vel) < .06f) vel = 0; }   // a flick rolls on
  }

 private:
  uint32_t lastT = 0, gT0 = 0, tapUntil = 0; int padN = 0, gMax = 0; bool gMoved = false, cand = false;
  float ax = 0, ay = 0, aw = 0, ap = 0, vel = 0, velX = 0;
  long d2(int i, int x, int y) { long a = x - s[i].x, b = y - s[i].y; return a * a + b * b; }
  void send(int x, int y, int w, int p) { if (report) report(buttons(), x, y, w, p); }
  void wheel(float d, float per) { scrolled += (int)lroundf(d); aw += (natural ? d : -d) / per; int w = (int)aw; if (w) { aw -= w; send(0, 0, w, 0); } }
  void pan(float d) { ap += (natural ? -d : d) / 12; int w = (int)ap; if (w) { ap -= w; send(0, 0, 0, w); } }
  void down(int i, uint32_t t, int x, int y) {
    s[i] = {true, x, y, x, y, t, y < BAR_H ? BAR : y >= BTN_Y ? (x < 86 ? LEFT : RIGHT) : x >= STRIP_X ? STRIP : PAD, false};
    vel = 0;
    if (s[i].z == LEFT) { held |= 1; send(0, 0, 0, 0); }
    if (s[i].z == RIGHT) { held |= 2; send(0, 0, 0, 0); }
    if (s[i].z == STRIP) aw = 0;
    if (s[i].z == PAD) {
      if (++padN == 1) { gT0 = t; gMax = 1; gMoved = false; ax = ay = 0; cand = tapBtn != 0; drag = false; }
      else { gMax = 2; aw = ap = 0; if (cand) { cand = drag = false; tapBtn = 0; send(0, 0, 0, 0); } }
    }
  }
  void up(int i, uint32_t t) {
    Slot& f = s[i]; f.on = false;
    if (f.z == LEFT) { held &= ~1; send(0, 0, 0, 0); }
    if (f.z == RIGHT) { held &= ~2; send(0, 0, 0, 0); }
    if (f.z == BAR && !f.moved) barTap = true;
    if (f.z != PAD || --padN > 0) return;
    bool tap = !gMoved && t - gT0 < 250;
    if (cand) {                       // the second touch after a tap
      cand = drag = false; tapBtn = 0; send(0, 0, 0, 0);
      if (tap) click(t);              // a second click; otherwise the drag ends here
    } else if (tap && gMax == 1) click(t);
    else if (tap) { held |= 2; send(0, 0, 0, 0); held &= ~2; send(0, 0, 0, 0); }
  }
  void click(uint32_t t) { tapBtn = 1; tapUntil = t + 170; send(0, 0, 0, 0); }
};
