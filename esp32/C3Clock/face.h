// the clock's face: hours above, minutes below, amber. h < 0: the time is not known yet (three dots walk).
#pragma once
#include <string.h>
#include <stdint.h>
static const uint8_t DIG[10][7] = {                // 5 x 7
  {14,17,17,17,17,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31}, {31,2,4,2,1,17,14}, {2,6,10,18,31,2,2},
  {31,16,30,1,1,17,14}, {6,8,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14}, {14,17,17,15,1,2,12} };
inline void amber(float (*m)[16][3], int x, int y, float k) { m[y][x][0] = k; m[y][x][1] = 0.68f * k; m[y][x][2] = 0.f; }
inline void face(float (*m)[16][3], int h, int mi, uint32_t ms) {
  memset(m, 0, 16 * 16 * 3 * sizeof(float));
  if (h < 0) { int s = ms / 300 % 3; for (int i = 0; i < 3; i++) amber(m, 4 + i * 4 - (i == 2), 8, i == s ? 1.f : 0.25f); return; }
  int d[4] = { h / 10, h % 10, mi / 10, mi % 10 };
  for (int i = 0; i < 4; i++) for (int y = 0; y < 7; y++) for (int x = 0; x < 5; x++)
    if (DIG[d[i]][y] >> (4 - x) & 1) amber(m, (i & 1 ? 9 : 2) + x, (i > 1 ? 9 : 0) + y, 1.f);
}
