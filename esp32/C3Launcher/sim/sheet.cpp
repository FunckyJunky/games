// the LAUNCHER's panel pictures on the PC: g++ -O2 -o sheet sheet.cpp && ./sheet out.ppm
#include <stdio.h>
#include <vector>
#include <string>
#include "../launch_fx.h"
int main(int c, char** v) {
  const int COL = 10, S = 14, G = 10, ROWS = 7; int WW = COL * (16 * S + G) + G, HH = ROWS * (16 * S + G) + G;
  std::vector<unsigned char> o(WW * HH * 3, 40);
  std::string ic(lf::ICON_NONE); if (c > 2) { FILE* f = fopen(v[2], "r"); ic = ""; int ch; while ((ch = fgetc(f)) != EOF) if (ch > ' ') ic += (char)ch; fclose(f); }
  int W[ROWS] = { lf::S_CHECK, lf::S_INSTALL, lf::S_SETUP, lf::S_JOIN, lf::S_FAIL, lf::S_MENU, lf::S_START };
  for (int r = 0; r < ROWS; r++) for (int k = 0; k < COL; k++) {
    lf::State s = {}; s.what = W[r]; s.pct = k * 11; strcpy(s.icon, ic.c_str()); strcpy(s.prev, lf::ICON_WIFI);
    s.slide = k < 6 ? 1 - k / 5.f : 0; s.dir = 1; s.n = 6; s.sel = 2; s.onBoard = k > 7;
    lf::Img m; lf::draw(m, s, k * (W[r] == lf::S_START ? 0.05f : 0.2f));
    for (int y = 0; y < 16 * S; y++) for (int x = 0; x < 16 * S; x++) for (int q = 0; q < 3; q++) {
      float d = (x % S) && (y % S) ? 1 : 0; float f = m[y / S][x / S][q]; f = f < 0 ? 0 : f > 1 ? 1 : f;
      o[((r * (16 * S + G) + G + y) * WW + k * (16 * S + G) + G + x) * 3 + q] = d * (12 + 243 * f); }
  }
  FILE* f = fopen(v[1], "wb"); fprintf(f, "P6 %d %d 255\n", WW, HH); fwrite(o.data(), 1, o.size(), f); fclose(f);
}
