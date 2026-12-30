// a script on the PC, before it goes to the board: run script.lua out.ppm   (12 frames, 0.4 s apart; errors as on the board)
#define CORE_IMPL
#include "../core.h"
#include <time.h>
#include <string>
static uint32_t T = 0;
int main(int c, char** v) {
  using namespace core;
  ms = [] { return T + (uint32_t)(clock() * 1000 / CLOCKS_PER_SEC); };
  now = [](int* o) { time_t t = time(0); struct tm* m = localtime(&t); o[0] = m->tm_hour; o[1] = m->tm_min; o[2] = m->tm_sec; o[3] = m->tm_mday; o[4] = m->tm_mon + 1; o[5] = m->tm_year + 1900; o[6] = m->tm_wday + 1; return true; };
  key = []() -> const char* { return nullptr; }; save = [](const char*, float) {}; load = [](const char*, float*) { return false; };
  std::string s; FILE* f = fopen(v[1], "rb"); int ch; while ((ch = fgetc(f)) != EOF) s += (char)ch; fclose(f);
  if (!start(s.data(), s.size(), "script")) { printf("ERROR %s\n", err); return 1; }
  const int S = 10, N = 12; static unsigned char o[164][N * 164][3];
  for (int k = 0; k < N; k++) {
    for (int i = 0; i < 12; i++, T += 33) if (!frame(T / 1000.f)) { printf("ERROR %s\n", err); return 1; }
    for (int y = 0; y < 160; y++) for (int x = 0; x < 160; x++) for (int q = 0; q < 3; q++) { float p = img[y / S][x / S][q]; p = p < 0 ? 0 : p > 1 ? 1 : p; o[y][k * 164 + x][q] = x % S && y % S ? 12 + 243 * p : 0; }
  }
  if (c > 2) { f = fopen(v[2], "wb"); fprintf(f, "P6 %d 164 255\n", N * 164); fwrite(o, 1, sizeof o, f); fclose(f); }
  printf("OK, %u bytes of memory\n", (unsigned)memory());
}
