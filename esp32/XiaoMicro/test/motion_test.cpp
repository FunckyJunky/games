// g++ -O2 -o /tmp/mt motion_test.cpp && /tmp/mt > /tmp/walk.txt : the detector on simulated rooms (stderr says how it went).
// stdout: the cells of somebody walking, a line per look, for src/micro_guard.test.mjs
#include <cstdio>
#include <cstdlib>
#include <random>
#include "../motion.h"
static std::mt19937 rng(7);
static uint8_t px[80 * 60 * 2];
static Motion m;
static void draw(int base, float noise, bool lights, float ph, float cx, float foot, int contrast) {
  std::normal_distribution<float> n(0, noise);
  static bool on[12];
  if (lights) for (auto& o : on) if (rng() % 3 == 0) o = !o;
  for (int y = 0; y < 60; y++)
    for (int x = 0; x < 80; x++) {
      float v = base + 12 * sinf(x * .2f) + 8 * cosf(y * .3f) + n(rng);
      if (lights) for (int k = 0; k < 12; k++) if (abs(x - (50 + k * 7 % 28)) < 2 && abs(y - (4 + k * 11 % 40)) < 2 && on[k]) v += 110;
      if (ph > 0 && y < 60 * foot && y > 60 * (foot - ph) && fabsf(x - cx * 80) < 60 * ph * .16f + .7f) v += contrast;
      int c = v < 0 ? 0 : v > 255 ? 255 : (int)v, p = (c >> 3) << 11 | (c >> 2) << 5 | c >> 3;
      px[2 * (y * 80 + x)] = p; px[2 * (y * 80 + x) + 1] = p >> 8;
    }
}
static int cells(bool out = false) {
  int n = 0;
  for (int i = 0; i < Motion::N; i += 4) { int v = 0; for (int k = 0; k < 4; k++) { v = v << 1 | m.moved[i + k]; n += m.moved[i + k]; } if (out) printf("%x", v); }
  if (out) printf("\n");
  return n;
}
int main() {
  int bad = 0;
  auto want = [&](const char* t, bool ok, int n) { fprintf(stderr, "%s %s (%d)\n", ok ? "ok  " : "FAIL", t, n); bad += !ok; };
  for (int s = 0; s < 3; s++) {
    fprintf(stderr, "sensitivity %d\n", s);
    m.reset(); int n = 0;
    for (int i = 0; i < 2000; i++) { draw(60, 6, false, 0, 0, 0, 0); m.look(px, 80, 60, s, false); n += cells() >= 3; }
    want("a noisy empty room stays quiet", n < 3, n);
    m.reset(); n = 0;
    for (int i = 0; i < 2000; i++) { draw(40, 6, true, 0, 0, 0, 0); m.look(px, 80, 60, s, false); n += cells() >= 3; }
    want("blinking Christmas lights: looks with something in them", n < 60, n);
    m.reset(); n = 0;
    for (int i = 0; i < 100; i++) { draw(60 + (i > 40 ? (i < 60 ? i - 40 : 20) : 0), 4, false, 0, 0, 0, 0); m.look(px, 80, 60, s, false); n += cells() >= 3; }
    want("the camera adjusts its exposure", n == 0, n);
    n = 0;
    for (int i = 0; i < 60; i++) { draw(150, 4, false, 0, 0, 0, 0); m.look(px, 80, 60, s, false); n += cells() >= 3; }
    want("a lamp goes on", n < 2, n);
    for (int dir = 0; dir < 2; dir++) {            // from far (small, high up) to near (big, low), and back
      m.reset();
      for (int i = 0; i < 40; i++) { draw(45, 5, true, 0, 0, 0, 0); m.look(px, 80, 60, s, false); }
      n = 0;
      if (s == 1) printf(dir ? "away\n" : "closer\n");
      for (int i = 0; i < 16; i++) { float k = (dir ? 15 - i : i) / 15.f; draw(45, 5, true, .22f + .5f * k, .3f + .1f * k, .3f + .65f * k, s ? 32 : 50); m.look(px, 80, 60, s, false); n += cells(s == 1) >= 3; }
      want(dir ? "somebody walks away" : "somebody walks closer", n >= 10, n);
    }
  }
  return bad;
}
