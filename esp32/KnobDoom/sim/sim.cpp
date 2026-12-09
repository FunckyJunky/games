// PC simulator for DOOMSDAY.EXE: plays the game with game::robot() and the same globe.cpp the knob runs.
//   g++ -O2 -std=c++17 -I ../../libraries/KnobGlobe/src -I .. -o doomsim sim.cpp ../game.cpp ../../libraries/KnobGlobe/src/globe.cpp
//   ./doomsim tex.bin outdir [seconds] [frame every s] [seed]   -> stats on stdout, frames as outdir/fNNNNN.ppm
#include "game.h"
namespace game { extern float botSlow; }
#include "globe.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static void save(const std::vector<uint16_t> &fb, const std::string &p) {
  FILE *o = fopen(p.c_str(), "wb");
  fprintf(o, "P6 %d %d 255\n", globe::W, globe::H);
  for (uint16_t px : fb) {
    uint8_t rgb[3] = {(uint8_t)((px & 31) * 255 / 31), (uint8_t)(((px >> 5) & 63) * 255 / 63), (uint8_t)((px >> 11) * 255 / 31)};
    fwrite(rgb, 1, 3, o);
  }
  fclose(o);
}

int main(int argc, char **argv) {
  if (argc < 3) { fprintf(stderr, "doomsim tex.bin outdir [seconds] [frame every s] [pause at s]\n"); return 1; }
  FILE *f = fopen(argv[1], "rb");
  if (!f) { perror(argv[1]); return 1; }
  std::vector<uint8_t> tex;
  { fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); tex.resize(n); if (fread(tex.data(), 1, n, f) != (size_t)n) return 1; fclose(f); }
  if (!globe::setTextures(tex.data())) { fprintf(stderr, "not a tex.bin\n"); return 1; }
  if (!game::begin(tex.data(), malloc)) { fprintf(stderr, "begin failed\n"); return 1; }
  if (getenv("SLOW")) game::botSlow = atof(getenv("SLOW"));
  const float total = argc > 3 ? atof(argv[3]) : 600, every = argc > 4 ? atof(argv[4]) : 0, pauseAt = argc > 5 ? atof(argv[5]) : -1;
  std::vector<uint16_t> fb(globe::W * globe::H);
  const float dt = 1 / 30.0f;
  float t = 0, nextFrame = 0, nextLog = 0;
  int frame = 0, lastState = -1;
  bool paused = false;
  float endAt = -1;
  while (t < total) {
    game::Input in;
    game::robot(in, dt);
    if (pauseAt >= 0 && !paused && t >= pauseAt) { in = game::Input(); in.hold = true; paused = true; }
    else if (paused && t >= pauseAt && t < pauseAt + 2) in = game::Input();
    else if (paused && t >= pauseAt + 2 && t < pauseAt + 2 + dt) { in = game::Input(); in.press = true; }
    game::update(dt, in);
    const game::Stats &s = game::stats();
    if (s.state != lastState) {
      printf("%7.1f  state %d\n", t, s.state);
      lastState = s.state;
      if (s.state == 3 || s.state == 4) endAt = t;
    }
    if (t >= nextLog && s.state == 1) {
      printf("%7.1f  t=%5.0f  pop %7.0fM (%5.1f%%)  ark %5.1f  energy %3.0f  doom %4d\n", t, s.elapsed, s.pop, 100 * s.pop / s.pop0, s.ark, s.energy, s.doom);
      nextLog = t + 10;
    }
    const bool endShot = endAt >= 0 && t - endAt < 9 && fmodf(t - endAt, 0.5f) < dt;
    if ((every > 0 && t >= nextFrame) || endShot) {
      globe::View v = game::view();
      globe::prepare(v);
      if (game::drawGlobe()) { globe::renderRows(fb.data(), 0, globe::H); globe::post(fb.data()); }
      game::overlay(fb.data());
      char name[64];
      snprintf(name, sizeof name, "/f%05d_%s%.1f.ppm", frame++, endShot ? "end" : "", t);
      save(fb, argv[2] + std::string(name));
      if (every > 0 && t >= nextFrame) nextFrame = t + every;
    }
    if (endAt >= 0 && t - endAt > 9.5f) break;
    t += dt;
  }
  return 0;
}
