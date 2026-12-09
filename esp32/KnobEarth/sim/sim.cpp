// PC simulator for EARTH.EXE: draws frames with the same globe.cpp the knob runs and writes them as .ppm.
//   g++ -O2 -std=c++17 -I ../../libraries/KnobGlobe/src -o earthsim sim.cpp ../../libraries/KnobGlobe/src/globe.cpp
//   ./earthsim tex.bin outdir < script
// script lines: <name> <lon deg> <tilt deg> <sun deg> <earth|moon> <morph 0..1> [label]   (name ending in _fast: fast mode)
#include "globe.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

int main(int argc, char **argv) {
  if (argc < 3) { fprintf(stderr, "earthsim tex.bin outdir < script\n"); return 1; }
  FILE *f = fopen(argv[1], "rb");
  if (!f) { perror(argv[1]); return 1; }
  std::vector<uint8_t> tex;
  { fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); tex.resize(n); if (fread(tex.data(), 1, n, f) != (size_t)n) return 1; fclose(f); }
  if (!globe::setTextures(tex.data())) { fprintf(stderr, "not a tex.bin\n"); return 1; }
  std::vector<uint16_t> fb(globe::W * globe::H);
  char line[512];
  while (fgets(line, sizeof line, stdin)) {
    char name[128], body[16], label[128] = "";
    float lon, tilt, sun, morph;
    if (sscanf(line, "%127s %f %f %f %15s %f %127[^\n]", name, &lon, &tilt, &sun, body, &morph, label) < 6) continue;
    globe::View v;
    const float D = 3.14159265f / 180;
    v.lon = lon * D; v.tilt = tilt * D; v.sun = sun * D; v.body = strcmp(body, "moon") ? globe::EARTH : globe::MOON; v.morph = morph;
    v.fast = strstr(name, "_fast") != nullptr;
    globe::prepare(v);
    globe::renderRows(fb.data(), 0, globe::H);
    globe::post(fb.data());
    if (label[0]) globe::text(fb.data(), label, 240, 392, 4, 0xFFFFFF, 1.0f);
    std::string p = std::string(argv[2]) + "/" + name + ".ppm";
    FILE *o = fopen(p.c_str(), "wb");
    fprintf(o, "P6 %d %d 255\n", globe::W, globe::H);
    for (uint16_t px : fb) {   // panel order back to RGB
      uint8_t rgb[3] = {(uint8_t)((px & 31) * 255 / 31), (uint8_t)(((px >> 5) & 63) * 255 / 63), (uint8_t)((px >> 11) * 255 / 31)};
      fwrite(rgb, 1, 3, o);
    }
    fclose(o);
  }
  return 0;
}
