#include <stdio.h>
#include <stdlib.h>
#include <chrono>
#include "../flight.h"   // build: g++ -O2 -std=c++17 -o sim sim.cpp; ./sim TOD VIEW TAG [SEED] (frames in out/)
int main(int argc, char **argv) {
  int tod = atoi(argv[1]), view = atoi(argv[2]); const char *tag = argv[3];
  fs.tod = tod; fs.view = view; fs.seed = argc > 4 ? atoi(argv[4]) : 1;
  flightInit();
  const float dt = 1.f / 30.f;
  double worst = 0, tot = 0; int n = 0;
  for (int f = 0; f < 30 * 20; f++) {
    uint32_t now = (uint32_t)(f * dt * 1000.f);
    if (f < 90) { fst.inputAt = now; fst.rin = f < 45 ? 0.6f : -0.6f; fst.pin = 0.2f; fst.thrIn = 0.7f; }   // a hand-flown start
    else { fst.rin = fst.pin = 0.f; }                                                                     // then the autopilot
    flightStep(dt, now);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) outBuf[y][x] = col(0, 0, 0);
    auto t0 = std::chrono::high_resolution_clock::now();
    flightDraw();
    double us = std::chrono::duration<double, std::micro>(std::chrono::high_resolution_clock::now() - t0).count();
    tot += us; n++; if (us > worst) { worst = us; if (us > 500) fprintf(stderr, "slow frame %d: %.0f us\n", f, us); }
    char fn[64]; snprintf(fn, sizeof fn, "out/%s_%03d.ppm", tag, f);
    FILE *o = fopen(fn, "wb"); fprintf(o, "P6 16 16 255\n");
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { Col c = outBuf[y][x]; unsigned char p[3] = { (unsigned char)(clamp01(c.r) * 255), (unsigned char)(clamp01(c.g) * 255), (unsigned char)(clamp01(c.b) * 255) }; fwrite(p, 1, 3, o); }
    fclose(o);
    if (f % 60 == 0) fprintf(stderr, "t=%.0f x=%.1f y=%.1f alt=%.1f gnd=%.1f spd=%.1f pitch=%.2f roll=%.2f auto=%d score=%d crash=%d\n", f*dt, pl.x, pl.y, pl.alt, hAt(pl.x,pl.y), pl.speed, pl.pitch, pl.roll, fst.autoOn, fst.score, fst.crashes);
  }
  fprintf(stderr, "%s: host %.0f us/frame avg, %.0f worst; score %d, crashes %d\n", tag, tot / n, worst, fst.score, fst.crashes);
}
