// AIR.EXE's pointing, button and glass on a computer, for every way the sensor can be soldered on:
// g++ -std=c++17 tools/mini/air.test.cpp -o /tmp/airtest && /tmp/airtest
#include <stdio.h>
#include <stdlib.h>
#include <random>
#include <string>
#include "../../esp32/MiniAir/aim.h"
static int fails = 0; static void ok(const char* n, bool v) { printf("%-58s%s\n", n, v ? "ok" : "FAILED"); fails += !v; }
struct M { V r[3]; V to(V a) const { return {vdot(r[0], a), vdot(r[1], a), vdot(r[2], a)}; } V from(V a) const { return vadd(vadd(vmul(r[0], a.x), vmul(r[1], a.y)), vmul(r[2], a.z)); } };
static M mul(const M& a, const M& b) { M o; V c[3] = {{b.r[0].x, b.r[1].x, b.r[2].x}, {b.r[0].y, b.r[1].y, b.r[2].y}, {b.r[0].z, b.r[1].z, b.r[2].z}}; for (int i = 0; i < 3; i++) o.r[i] = {vdot(a.r[i], c[0]), vdot(a.r[i], c[1]), vdot(a.r[i], c[2])}; return o; }
static M rot(V ax, float deg) { float a = deg / DEG, c = cosf(a), s = sinf(a), t = 1 - c; ax = vnorm(ax); return {{{t * ax.x * ax.x + c, t * ax.x * ax.y - s * ax.z, t * ax.x * ax.z + s * ax.y}, {t * ax.x * ax.y + s * ax.z, t * ax.y * ax.y + c, t * ax.y * ax.z - s * ax.x}, {t * ax.x * ax.z - s * ax.y, t * ax.y * ax.z + s * ax.x, t * ax.z * ax.z + c}}}; }
// world: x right, y front, z up. The hand: yaw (right +), pitch (up +), roll
static M hand(float yaw, float pitch, float roll) { return mul(mul(rot({0, 0, 1}, -yaw), rot({1, 0, 0}, pitch)), rot({0, 1, 0}, roll)); }
static std::mt19937 rn(3); static std::normal_distribution<float> N(0, 1);
struct Rig { M chip; Aim a; V bias{1.1f, -.7f, .5f}; float y = 0, p = 0, r = 0, t = 0; bool learn = false, noisy = true;
  void to(float y1, float p1, float r1, float sec) { float y0 = y, p0 = p, r0 = r; int n = (int)(sec / .0045f); for (int i = 1; i <= n; i++) { float k = (float)i / n; k = k * k * (3 - 2 * k); step(y0 + (y1 - y0) * k, p0 + (p1 - p0) * k, r0 + (r1 - r0) * k); } }
  void step(float y1, float p1, float r1) { const float dt = .0045f; M A = hand(y, p, r), B = hand(y1, p1, r1); M At = {{{A.r[0].x, A.r[1].x, A.r[2].x}, {A.r[0].y, A.r[1].y, A.r[2].y}, {A.r[0].z, A.r[1].z, A.r[2].z}}}; M d = mul(At, B);
    V w = vmul(V{d.r[2].y - d.r[1].z, d.r[0].z - d.r[2].x, d.r[1].x - d.r[0].y}, .5f * DEG / dt); V g = At.to({0, 0, 1}); y = y1; p = p1; r = r1; t += dt;
    V wc = vadd(chip.to(w), bias), ac = chip.to(g); if (noisy) { wc = vadd(wc, V{N(rn) * .08f, N(rn) * .08f, N(rn) * .08f}); ac = vadd(ac, V{N(rn) * .004f, N(rn) * .004f, N(rn) * .004f}); }
    if (learn && !a.known) a.learnStep(dt, wc); a.step(dt, wc, ac); } };
int main() {
  bool learnt = true, right = true, up = true, rolled = true, back = true; float worst = 0;
  for (int ax = 0; ax < 24; ax++) {
    static const float tx[6][2] = {{0, 0}, {90, 0}, {180, 0}, {270, 0}, {0, 90}, {0, 270}};
    Rig q; q.chip = mul(rot({0, 0, 1}, (ax % 4) * 90), mul(rot({1, 0, 0}, tx[ax / 4][0]), rot({0, 1, 0}, tx[ax / 4][1])));
    q.p = 15; q.to(0, 15, 0, 2.5f); q.learn = true; q.a.learnStart(); q.to(0, 15, 0, 1.6f); q.to(0, 45, 3, .8f); learnt &= q.a.known; q.to(0, 15, 0, .8f); q.to(0, 15, 0, .8f); q.a.center();
    q.to(8, 15, 0, .4f); q.to(8, 15, 0, .5f); float x = q.a.x, y = q.a.y; right &= fabsf(x - .75f) < .03f && fabsf(y - .5f) < .03f; worst = fmaxf(worst, fabsf(x - .75f));
    q.to(8, 20, 0, .4f); q.to(8, 20, 0, .5f); up &= fabsf(q.a.y - (.5f - 5 / 19.2f)) < .04f && fabsf(q.a.x - .75f) < .03f;
    q.to(0, 15, 0, .5f); q.to(0, 15, 40, .6f); q.to(8, 15, 40, .4f); q.to(8, 15, 40, .5f); rolled &= fabsf(q.a.x - .75f) < .05f;
    q.to(0, 15, 0, .6f); q.to(60, 15, 0, .6f); bool edge = q.a.x > .98f; q.to(52, 15, 0, .4f); q.to(52, 15, 0, .5f); back &= edge && fabsf(q.a.x - .75f) < .04f;
  }
  ok("learns the front, all 24 ways to solder the sensor", learnt); ok("8 degrees to the right = a quarter of the picture", right); printf("   worst %.3f\n", worst);
  ok("5 degrees up = the pointer goes up, not sideways", up); ok("with a wrist turned 40 degrees right is still right", rolled); ok("past the edge: comes back at once", back);
  { int good = 0; float longest = 0; for (int k = 0; k < 40; k++) {                // a real hand: it sways 3 degrees, the turning sensor is off by up to 9 degrees a second, the tilt isn't straight
      Rig q; q.chip = rot({0, 0, 1}, (k % 4) * 90); q.bias = {N(rn) * 4, N(rn) * 4, N(rn) * 4}; q.p = 12; q.to(0, 12, 0, 2); q.learn = true; q.a.learnStart(); float t0 = q.t;
      while (q.a.lstage == 0 && q.t - t0 < 15) q.to(N(rn) * 4, 12 + N(rn) * 3, N(rn) * 3, .3f);
      for (int i = 0; i < 4; i++) q.to(N(rn) * 4, 12 + N(rn) * 3, N(rn) * 3, .3f);
      bool early = q.a.known; longest = fmaxf(longest, q.t - t0); q.to(N(rn) * 5, 42, N(rn) * 4, 1.5f); q.to(0, 42, 0, .5f);
      good += !early && q.a.known && vdot(q.a.front, q.chip.to({0, 1, 0})) > .99f; }
    ok("learns the front in a swaying hand", good == 40); printf("   %d of 40, longest wait %.1f s\n", good, longest); }
  { Rig q; q.chip = rot({0, 0, 1}, 90); q.a.front = q.chip.to({0, 1, 0}); q.a.known = true; q.to(0, 0, 0, 3); q.a.center(); float x = q.a.x; q.to(0, 0, 0, 60); ok("a minute on the table: it stays put", fabsf(q.a.x - x) < .01f); printf("   %.4f of the picture\n", q.a.x - x); }
  { Rig q; q.chip = rot({0, 0, 1}, 0); q.a.known = true; q.to(0, 0, 0, 3); q.a.center(); float lo = 1, hi = 0; for (int i = 0; i < 900; i++) { float s = i * .0045f; q.step(.12f * sinf(s * 55), .12f * sinf(s * 49 + 1), 0); if (i > 200) { lo = fminf(lo, q.a.x); hi = fmaxf(hi, q.a.x); } } ok("a trembling hand hardly shows", hi - lo < .004f); printf("   %.4f of the picture, %d of 1920 pixels\n", hi - lo, (int)((hi - lo) * 1920)); }
  { Rig q; q.chip = rot({0, 0, 1}, 0); q.a.known = true; q.to(0, 0, 0, 3); q.a.center(); Key k; uint32_t T = 0; std::string s; uint8_t was = 0; auto run = [&](float yaw, int ms, bool dn) { float y0 = q.y; int n = ms * 1000 / 4500; for (int i = 1; i <= n; i++) { q.step(y0 + (yaw - y0) * i / n, 0, 0); T = (uint32_t)(q.t * 1000); uint8_t o = k.step(T, dn, q.a); if (o != was) { was = o; s += char('0' + o); } } };
    float x = q.a.x; run(.8f, 120, true); run(.8f, 300, false); ok("button: short = left click", s == "10"); ok("   and the pointer didn't slip", fabsf(q.a.x - x) < .012f); s = ""; run(.8f, 700, true); ok("button: long = right click, while still pressed", s == "20"); run(.8f, 200, false); ok("   nothing more when you let go", s == "20");
    s = ""; run(6, 350, true); float mid = q.a.x; ok("button: press and point elsewhere = drag", s == "1" && mid > .55f); run(6, 200, false); ok("   let go = dropped", s == "10"); s = ""; run(6, 80, true); run(6, 90, false); run(6, 80, true); run(6, 200, false); ok("button: twice = double click", s == "1010"); }
  { Rig q; q.chip = rot({0, 0, 1}, 0); q.a.known = true; q.to(0, 0, 0, 3); q.a.center(); Glass g; uint32_t T = 5000; int w = 0, p = 0; std::string s; uint8_t was = 0; auto f = [&](int n, int x = 0, int y = 0, int x2 = 0, int y2 = 0) { int xs[2] = {x, x2}, ys[2] = {y, y2}; g.step(T, n, xs, ys, q.a); T += 10; w += g.wheel; p += g.pan; if (g.out != was) { was = g.out; s += char('0' + was); } };
    for (int i = 0; i < 9; i++) f(1, 80, 100); for (int i = 0; i < 20; i++) f(0); ok("glass: tap = click", s == "10" && w == 0);
    s = ""; for (int i = 0; i < 20; i++) f(1, 80, 250 - i * 8); int w1 = w; for (int i = 0; i < 200; i++) f(0); ok("glass: slide up = the page goes down, and rolls on", w1 < -4 && w < w1 && s == "" && p == 0); printf("   %d notches, then %d more\n", w1, w - w1);
    w = 0; for (int i = 0; i < 20; i++) f(1, 80, 250 - i * 8); for (int i = 0; i < 12; i++) f(1, 80, 98); int w2 = w; for (int i = 0; i < 100; i++) f(0); ok("glass: stop before you let go = no rolling on", abs(w - w2) <= 1);
    w = p = 0; for (int i = 0; i < 16; i++) f(1, 20 + i * 8, 150); for (int i = 0; i < 9; i++) f(1, 140, 150); f(0); ok("glass: sideways", abs(p) > 3 && w == 0);
    s = ""; f(1, 60, 100); for (int i = 0; i < 8; i++) f(2, 60, 100, 110, 120); f(1, 60, 100); for (int i = 0; i < 20; i++) f(0); ok("glass: two-finger tap = picture on / off, no click", g.toggle && s == "");
    g.toggle = false; for (int i = 0; i < 100; i++) f(1, 60, 100); for (int i = 0; i < 20; i++) f(0); ok("glass: hold = the middle, no click", g.middle && s == ""); for (int i = 0; i < 110; i++) f(2, 60, 100, 110, 120); f(0); ok("glass: two fingers held = settings", g.menu && !g.toggle); }
  printf("%d failed\n", fails); return fails;
}
