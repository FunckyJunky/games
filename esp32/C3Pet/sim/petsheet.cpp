// the pet on the PC: g++ -O2 -o petsheet petsheet.cpp && ./petsheet out.ppm
#include <stdio.h>
#include <vector>
#include "../pet.h"
using namespace pet;
int main(int c, char** v) {
  const int COL = 12, S = 12, G = 8, ROWS = 12; int WW = COL * (16 * S + G) + G, HH = ROWS * (16 * S + G) + G;
  std::vector<unsigned char> o(WW * HH * 3, 40);
  for (int r = 0; r < ROWS; r++) {
    Pet p; p.s.fed = r == 0 ? 0 : r == 1 ? 12 : 50; p.hour = 13; p.day = 1; p.s.wokeDay = 1; float step = 0.4f;
    switch (r) { case 3: p.feed(APPLE); step = 0.42f; break; case 4: p.s.fed = 3; p.feed(FISH); step = 0.42f; break; case 5: p.play(); step = 0.2f; break;
      case 6: p.music = true; step = 0.17f; break; case 7: p.hour = 2; step = 0.5f; break; case 8: p.now = SLEEP; p.alarm(); step = 0.55f; break;
      case 9: p.s.food = 10; break; case 10: p.stroke(); step = 0.2f; break; case 11: p.notice(); step = 0.12f; break; }
    for (int k = 0; k < COL; k++) {
      for (float a = 0; a < step; a += 0.01f) { p.beat += 0.01f * 2; p.tick(0.01f); }
      Img m; p.draw(m);
      for (int y = 0; y < 16 * S; y++) for (int x = 0; x < 16 * S; x++) for (int q = 0; q < 3; q++) {
        float d = (x % S) && (y % S) ? 1 : 0, f = m[y / S][x / S][q]; f = f < 0 ? 0 : f > 1 ? 1 : f;
        o[((r * (16 * S + G) + G + y) * WW + k * (16 * S + G) + G + x) * 3 + q] = d * (8 + 247 * f); }
    }
  }
  FILE* f = fopen(v[1], "wb"); fprintf(f, "P6 %d %d 255\n", WW, HH); fwrite(o.data(), 1, o.size(), f); fclose(f);
}
