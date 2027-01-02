// From the motion sensor to the pointer: where the board points, there the pointer goes. No Arduino in here (tools/mini/air.test.cpp).
//
// Nothing depends on how the sensor is soldered on. "Up" comes from gravity; turning around it is left and right, whatever way
// you hold the board. What the front is, the board learns once: point, then tilt the front up (learnStep).
#pragma once
#include <math.h>
#include <stdint.h>
struct V { float x, y, z; };
static inline V vadd(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline V vmul(V a, float s) { return {a.x * s, a.y * s, a.z * s}; }
static inline float vdot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V vcross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static inline float vlen(V a) { return sqrtf(vdot(a, a)); }
static inline V vnorm(V a) { float l = vlen(a); return l > 1e-6f ? vmul(a, 1 / l) : V{0, 0, 1}; }
#define DEG 57.29578f

// a hand trembles slowly moving and lags fast moving: heavy smoothing when slow, none when fast ("1 euro" filter)
struct Smooth {
  float v = 0, d = 0; bool on = false;
  float step(float x, float dt, float hz, float beta) {
    if (!on) { on = true; v = x; d = 0; return v; }
    float a = 1 - expf(-dt * 6.283f * 1.5f); d += ((x - v) / dt - d) * a * 0.5f;
    a = 1 - expf(-dt * 6.283f * (hz + beta * fabsf(d))); v += (x - v) * a; return v;
  }
  void shift(float by) { v += by; }
};

struct Aim {
  V up = {0, 0, 1}, front = {0, 1, 0}, bias = {0, 0, 0};
  bool known = false;                  // the front has been learnt
  float yaw = 0, elev = 0;             // degrees, smoothed; yaw grows to the right
  float span = 32;                     // degrees from the left to the right edge of the picture
  float cx = 0, cy = 0;                // what we call the middle
  bool frozen = false; float fx = 0, fy = 0;
  float x = .5f, y = .5f;              // 0..1, where the pointer belongs
  float rawYaw = 0; Smooth sy, se;
  float speed = 0;                     // degrees a second, for "is it at rest"
  uint32_t n = 0;
  // the gyroscope's own error: whenever it lies still for a second
  V sum = {0, 0, 0}, lo = {0, 0, 0}, hi = {0, 0, 0}; float quiet = 0; int cnt = 0; bool biasNew = false;
  void still(V g, float dt) {
    if (!cnt) { lo = hi = g; sum = {0, 0, 0}; quiet = 0; }
    lo = {fminf(lo.x, g.x), fminf(lo.y, g.y), fminf(lo.z, g.z)}; hi = {fmaxf(hi.x, g.x), fmaxf(hi.y, g.y), fmaxf(hi.z, g.z)};
    sum = vadd(sum, g); cnt++; quiet += dt;
    if (hi.x - lo.x > 1.3f || hi.y - lo.y > 1.3f || hi.z - lo.z > 1.3f || vlen(g) > 12) { cnt = 0; return; }
    if (quiet > 1.0f) { V m = vmul(sum, 1.0f / cnt); bool first = vlen(bias) == 0; bias = first ? m : vadd(vmul(bias, .5f), vmul(m, .5f)); biasNew = true; cnt = 0; }
  }
  // g: degrees a second, a: in g, both in the sensor's own directions
  void step(float dt, V g, V a) {
    still(g, dt);
    V w = vadd(g, vmul(bias, -1)); speed = vlen(w);
    float an = vlen(a);
    if (!n++) up = vnorm(a);
    up = vadd(up, vmul(vcross(w, up), -dt / DEG));                                   // the world turns the other way round
    if (an > .85f && an < 1.15f) up = vadd(up, vmul(vadd(vnorm(a), vmul(up, -1)), fminf(1, dt * (n < 200 ? 5.0f : 0.6f))));
    up = vnorm(up);
    float s = fmaxf(-1, fminf(1, vdot(front, up)));
    rawYaw -= (vdot(w, up) - (known ? vdot(w, front) * s : 0)) / (known ? fmaxf(.25f, 1 - s * s) : 1) * dt;   // where the front goes: turning your wrist is no turn
    float e = asinf(s) * DEG;
    yaw = sy.step(rawYaw, dt, 1.6f, 0.35f); elev = se.step(e, dt, 1.6f, 0.35f);
    place();
  }
  float spanY() const { return span * 0.6f; }
  void place() {
    if (frozen) { cx = yaw - fx; cy = elev - fy; return; }
    float h = span / 2, v = spanY() / 2, dx = yaw - cx, dy = elev - cy;
    if (dx > h) cx = yaw - h; if (dx < -h) cx = yaw + h;                            // past the edge: the edge comes along, so coming back works at once
    if (dy > v) cy = elev - v; if (dy < -v) cy = elev + v;
    x = fmaxf(0, fminf(1, .5f + (yaw - cx) / span)); y = fmaxf(0, fminf(1, .5f - (elev - cy) / spanY()));
  }
  void center() { frozen = false; cx = yaw; cy = elev; place(); }
  // hold the pointer while a button is pressed, and go on from there without a jump
  void freeze() { if (!frozen) { frozen = true; fx = yaw - cx; fy = elev - cy; my = yaw; me = elev; } }
  void thaw() { if (frozen) { frozen = false; place(); } }
  float my = 0, me = 0; float moved() const { return hypotf(yaw - my, elev - me); }

  // ---- learning what the front is: 0 = hold still and point, 1 = tilt the front up, 2 = done
  // Both are read from gravity, not from the turning sensor: that one still has its own error the first time, and a hand is never really still.
  int lstage = 0; float lt = 0; V lsum = {0, 0, 0}, lup = {0, 0, 1};                 // lsum: how far "up" has moved over the chip, in degrees
  void learnStart() { lstage = 0; lt = 0; lsum = {0, 0, 0}; lup = up; known = false; }
  float learnPart() const { return lstage == 0 ? fminf(1, lt / .8f) : fminf(1, vlen(lsum) / 17); }
  // you hold it a bit tipped, so the way it points isn't level: chips sit straight on a board, so take the nearest of its own directions
  static V snap(V f) { V b = f; float m = .78f; for (int i = 0; i < 6; i++) { V c = {i / 2 == 0 ? 1.f : 0, i / 2 == 1 ? 1.f : 0, i / 2 == 2 ? 1.f : 0}; if (i & 1) c = vmul(c, -1); if (vdot(c, f) > m) { m = vdot(c, f); b = c; } } return b; }
  static V flat(V a, V u) { return vadd(a, vmul(u, -vdot(a, u))); }
  void learnStep(float dt, V) {
    V d = flat(up, lup); lsum = vmul(d, DEG); float big = vlen(lsum);
    if (lstage == 0) {                                                               // roughly still: within 7 degrees of where it was a moment ago
      lup = vnorm(vadd(lup, vmul(vadd(up, vmul(lup, -1)), fminf(1, dt * 2)))); lt = big < 7 ? lt + dt : fmaxf(0, lt - dt);
      if (lt > .8f) { lstage = 1; lt = 0; lup = up; lsum = {0, 0, 0}; } return;
    }
    lt += dt; V f = vnorm(d), c = snap(f);                                           // the front goes up: "up" moves over the chip towards the front
    if (big > 17 && vdot(c, f) > .82f) { front = c; known = true; lstage = 2; se.on = false; center(); }
    else if (big > 38 || lt > 20) { lstage = 0; lt = 0; lup = up; }
  }
};

// The real button: short = left click, held still = right click, held while you point elsewhere = drag
struct Key {
  enum { UP, WAIT, DRAG, DONE } st = UP; uint32_t at = 0, tail = 0; uint8_t out = 0; bool tick = false; uint32_t longMs = 450;
  // gives the mouse buttons to report now (1 left, 2 right)
  uint8_t step(uint32_t t, bool down, Aim& a) {
    if (out && st != DRAG && (int32_t)(t - tail) >= 0) out = 0;
    switch (st) {
      case UP: if (down) { st = WAIT; at = t; a.freeze(); } break;
      case WAIT:
        if (!down) { out = 1; tail = t + 40; st = UP; a.thaw(); }
        else if (a.moved() > 1.6f) { out = 1; st = DRAG; a.thaw(); }
        else if (t - at >= longMs) { out = 2; tail = t + 40; st = DONE; tick = true; }
        break;
      case DRAG: if (!down) { out = 0; st = UP; } break;
      case DONE: if (!down) { st = UP; a.thaw(); } break;
    }
    return out;
  }
  void reset(Aim& a) { st = UP; out = 0; a.thaw(); }
};

// The whole glass: slide = scroll (it rolls on), tap = click, two-finger tap = picture on or off, hold = this is the middle
struct Glass {
  bool natural = true; int speed = 3;
  bool on = false, slid = false, two = false, held = false; int x0 = 0, y0 = 0, lx = 0, ly = 0, axis = 0; uint32_t t0 = 0, lt = 0, tail = 0; float vel = 0, acc = 0, accP = 0;
  uint8_t out = 0; int wheel = 0, pan = 0; bool toggle = false, middle = false, menu = false;
  void step(uint32_t t, int n, const int* xs, const int* ys, Aim& a) {
    wheel = pan = 0; if (out && (int32_t)(t - tail) >= 0) out = 0;
    float gain = (0.45f + 0.25f * speed) / 14.0f;                                    // notches a pixel
    if (n) {
      int x = xs[0], y = ys[0];
      if (!on) { on = true; slid = two = held = false; axis = 0; x0 = lx = x; y0 = ly = y; t0 = lt = t; vel = acc = accP = 0; a.freeze(); return; }
      if (n > 1) two = true;
      if (two) { if (n > 1 && !held && t - t0 > 900) { held = true; menu = true; } lx = x; ly = y; return; }
      int dx = x - x0, dy = y - y0;
      if (!slid && (abs(dx) > 9 || abs(dy) > 9)) { slid = true; axis = abs(dx) > abs(dy) * 2 ? 2 : 1; lx = x; ly = y; lt = t; return; }
      if (!slid) { if (!held && t - t0 > 800) { held = true; middle = true; } return; }
      if (t == lt) return;
      float d = axis == 1 ? y - ly : x - lx, dt = (t - lt) / 1000.0f; vel += (d / dt - vel) * .35f; lx = x; ly = y; lt = t; roll(d * gain);
    } else if (on) {
      on = false; a.thaw();
      if (two) { if (!held && t - t0 < 500) toggle = true; vel = 0; }
      else if (!slid && !held && t - t0 < 350) { out = 1; tail = t + 40; vel = 0; }
      else if (!slid || t - lt > 60) vel = 0;
      lt = t;
    } else if (fabsf(vel) > 25) { float dt = (t - lt) / 1000.0f; if (dt > .1f) dt = .1f; lt = t; vel *= expf(-dt * 4.5f); roll(vel * dt * gain); }   // rolls on
    else vel = 0;
  }
  void roll(float d) {
    if (axis == 2) { accP -= natural ? d : -d; pan = (int)accP; accP -= pan; }
    else { acc += natural ? d : -d; wheel = (int)acc; acc -= wheel; }
  }
  void reset(Aim& a) { on = false; vel = 0; out = 0; a.thaw(); }
};
