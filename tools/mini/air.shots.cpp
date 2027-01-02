// AIR.EXE's screens as pictures: g++ -std=c++17 -I esp32/libraries/MiniBoard/src tools/mini/air.shots.cpp -o /tmp/airshots && /tmp/airshots <folder>
#include <stdlib.h>
#include <string>
#include "../../esp32/MiniAir/screen.h"
static void ppm(const char* d, const char* n, const MiniCanvas& c) { FILE* o = fopen((std::string(d) + "/" + n + ".ppm").c_str(), "wb"); fprintf(o, "P6 %d %d 255\n", MW, MH); for (int i = 0; i < MW * MH; i++) fwrite(AIR_RGB[c.px[i]], 1, 3, o); fclose(o); }
int main(int, char** v) {
  static MiniCanvas c; Aim a; Glass g; AirView w = {false, false, false, true, false, 3, 20, 84, -1, nullptr};
  drawAir(c, a, g, 0, w); ppm(v[1], "air-pair", c); w.half = true; w.why = "lost 3x: code 520"; drawAir(c, a, g, 0, w); ppm(v[1], "air-half", c); w.half = false; w.linked = true; a.lt = .5f; drawAir(c, a, g, 0, w); ppm(v[1], "air-learn1", c); a.lstage = 1; a.lsum = {14, 0, 0}; drawAir(c, a, g, 0, w); ppm(v[1], "air-learn2", c);
  a.known = true; a.x = .68f; a.y = .33f; drawAir(c, a, g, 0, w); ppm(v[1], "air", c); drawAir(c, a, g, 2, w); ppm(v[1], "air-right", c); w.menu = true; drawAir(c, a, g, 0, w); ppm(v[1], "air-menu", c);
}
