// draws the three faces side by side: g++ -o face sim/face.cpp && ./face > face.ppm
#include <stdio.h>
#include "../face.h"
int main() {
  const int S = 12; static float m[4][16][16][3];
  uint32_t at[4] = { 1500, 600, 3000, 2000 }; int kind[4] = { 1, 2, 2, 3 };
  for (int i = 0; i < 4; i++) { for (auto& r : m[i]) for (auto& p : r) { p[1] = 0.1f; p[2] = 0.4f; } faceDraw(m[i], kind[i], at[i]); }
  printf("P6 %d %d 255\n", 64 * S, 16 * S);
  for (int y = 0; y < 16 * S; y++) for (int x = 0; x < 64 * S; x++) for (int k = 0; k < 3; k++) { float v = (x % S == 0 || y % S == 0) ? 0 : m[x / S / 16][y / S][x / S % 16][k]; putchar((int)(255 * powf(v, 0.6f))); }
}
