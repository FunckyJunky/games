// ALARM MATRIX on a PC: draws the looks and the sunrise from alarm_fx.h into frames (16x16 RGB, 30 a second, the
// level applied) for ../../C3NotifyMatrix/sim/sheet.py.   sim <out.bin> sunrise|look <n>|night|clock <seconds>
#include "../alarm_fx.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace am;
int main(int argc, char **argv) {
  FILE *f = fopen(argv[1], "wb");
  const char *what = argv[2];
  int n = atoi(argv[3]);
  float secs = (float)atof(argv[4]);
  for (int i = 0; i < (int)(secs * 30); i++) {
    float t = i / 30.f, lv = 1.f;
    if (!strcmp(what, "sunrise")) lv = sunriseFrame(t / secs, t);
    else if (!strcmp(what, "look")) { cfg.look = (uint8_t)n; lv = alarmFrame(t, false); }
    else if (!strcmp(what, "night")) { nightFrame(); lv = cfg.nBright / 255.f * 3.f; }
    else clockFrame(6, 42, t);
    uint8_t px[768];
    for (int y = 0; y < 16; y++)
      for (int x = 0; x < 16; x++) {
        Col c = img[y][x];
        float v[3] = { c.r * lv, c.g * lv, c.b * lv };
        for (int k = 0; k < 3; k++) px[(y * 16 + x) * 3 + k] = (uint8_t)(clamp01(v[k]) * 255.f);
      }
    fwrite(px, 1, 768, f);
  }
  fclose(f);
}
