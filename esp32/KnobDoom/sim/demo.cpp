// Scripted scenes for DOOMSDAY.EXE (screenshots and the preview animation):
//   g++ -O2 -std=c++17 -I ../../libraries/KnobGlobe/src -I .. -o doomdemo demo.cpp ../game.cpp ../../libraries/KnobGlobe/src/globe.cpp
//   ./doomdemo tex.bin outdir < script
// script lines (times in seconds, run in order):
//   at <t>                       run the game up to time t (rendering frames on the way if `film` is on)
//   film <every s>               save a frame every s seconds from now (0: off)
//   shot <name>                  save the current frame as name.ppm
//   state <0..4> <ark> <energy> <doom>
//   view <lat> <lon> <sun>
//   fire <weapon 0..5> <lat> <lon>
//   turn <n> | press | hold      one knob step / click / long press on the next frame
//   drag <dx> <dy>               a finger drag on the next frame
//   aim <lat> <lon>              turn there smoothly
//   tap <x> <y>                  a tap on the screen (turns that spot to the crosshair)
#include "game.h"
#include "globe.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static std::vector<uint16_t> fb(globe::W *globe::H);
static void render() {
  globe::View v = game::view();
  globe::prepare(v);
  if (game::drawGlobe()) { globe::renderRows(fb.data(), 0, globe::H); globe::post(fb.data()); }
  game::overlay(fb.data());
}
static void save(const std::string &p) {
  int dx, dy;
  game::shake(dx, dy);
  FILE *o = fopen(p.c_str(), "wb");
  fprintf(o, "P6 %d %d 255\n", globe::W, globe::H);
  for (int y = 0; y < globe::H; y++)
    for (int x = 0; x < globe::W; x++) {
      const int sx = x - dx, sy = y - dy;
      const uint16_t px = (sx >= 0 && sx < 480 && sy >= 0 && sy < 480) ? fb[sy * 480 + sx] : 0;
      uint8_t rgb[3] = {(uint8_t)((px & 31) * 255 / 31), (uint8_t)(((px >> 5) & 63) * 255 / 63), (uint8_t)((px >> 11) * 255 / 31)};
      fwrite(rgb, 1, 3, o);
    }
  fclose(o);
}

int main(int argc, char **argv) {
  if (argc < 3) { fprintf(stderr, "doomdemo tex.bin outdir < script\n"); return 1; }
  FILE *f = fopen(argv[1], "rb");
  if (!f) { perror(argv[1]); return 1; }
  std::vector<uint8_t> tex;
  { fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); tex.resize(n); if (fread(tex.data(), 1, n, f) != (size_t)n) return 1; fclose(f); }
  if (!globe::setTextures(tex.data()) || !game::begin(tex.data(), malloc)) return 1;
  const std::string out = argv[2];
  const float dt = 1 / 30.0f;
  float t = 0, film = 0, nextFilm = 0;
  int frames = 0;
  game::Input next;
  char line[256];
  while (fgets(line, sizeof line, stdin)) {
    char cmd[32] = "", a1[128] = "";
    float p[4] = {0};
    sscanf(line, "%31s", cmd);
    if (!strcmp(cmd, "at")) {
      sscanf(line, "%*s %f", &p[0]);
      bool any = false;
      while (t < p[0] || !any) {
        game::update(dt, next);
        next = game::Input();
        any = true;
        t += dt;
        if (film > 0 && t >= nextFilm) {
          render();
          char n[32];
          snprintf(n, sizeof n, "/film%05d.ppm", frames++);
          save(out + n);
          nextFilm += film;
        }
      }
    } else if (!strcmp(cmd, "film")) { sscanf(line, "%*s %f", &film); nextFilm = t; }
    else if (!strcmp(cmd, "shot")) { sscanf(line, "%*s %127s", a1); render(); save(out + "/" + a1 + ".ppm"); }
    else if (!strcmp(cmd, "state")) { sscanf(line, "%*s %f %f %f %f", &p[0], &p[1], &p[2], &p[3]); game::debugState((int)p[0], p[1], p[2], (int)p[3]); }
    else if (!strcmp(cmd, "view")) { sscanf(line, "%*s %f %f %f", &p[0], &p[1], &p[2]); game::debugView(p[0], p[1], p[2]); }
    else if (!strcmp(cmd, "fire")) { sscanf(line, "%*s %f %f %f", &p[0], &p[1], &p[2]); game::debugFire((int)p[0], p[1], p[2]); }
    else if (!strcmp(cmd, "turn")) { sscanf(line, "%*s %f", &p[0]); next.turn = (int)p[0]; }
    else if (!strcmp(cmd, "press")) next.press = true;
    else if (!strcmp(cmd, "hold")) next.hold = true;
    else if (!strcmp(cmd, "aim")) { sscanf(line, "%*s %f %f", &p[0], &p[1]); game::debugAim(p[0], p[1]); }
    else if (!strcmp(cmd, "tap")) { sscanf(line, "%*s %f %f", &p[0], &p[1]); next.tap = true; next.tapX = (int)p[0]; next.tapY = (int)p[1]; }
    else if (!strcmp(cmd, "drag")) { sscanf(line, "%*s %f %f", &p[0], &p[1]); next.touching = true; next.dx = p[0]; next.dy = p[1]; }
  }
  fprintf(stderr, "%d film frames, t=%.1f\n", frames, t);
  return 0;
}
