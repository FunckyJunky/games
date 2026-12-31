// face.h: Claude's little face, over whatever runs. kind 1: starts working (eyes up, dots), 2: waits for the user (looks around, blue
// edge), 3: done (a smile, green edge). ago: ms since it came, len: how long it stays. Plain C++, so sim/face.cpp can draw it on a PC.
#pragma once
#include <math.h>
#include <stdint.h>
static const uint32_t FACE_MS[4] = { 0, 3000, 7000, 4000 };
static void faceDraw(float (*m)[16][3], int kind, uint32_t ago) {
  uint32_t len = FACE_MS[kind];
  if (ago >= len) return;
  float t = ago / 1000.f, in = fminf(1.f, fminf(ago, len - ago) / 400.f), keep = 1.f - 0.95f * in;
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) for (int k = 0; k < 3; k++) m[y][x][k] *= keep;
  auto dot = [&](int x, int y, float r, float g, float b) { if (x >= 0 && x < 16 && y >= 0 && y < 16) { m[y][x][0] = r * in; m[y][x][1] = g * in; m[y][x][2] = b * in; } };
  auto skin = [&](int x, int y) { dot(x, y, 1.f, 0.42f, 0.12f); };
  if (kind > 1) {                                  // the edge breathes
    float k = 0.45f + 0.35f * sinf(t * 4.f);
    for (int i = 0; i < 16; i++) for (int s = 0; s < 2; s++) { int e = s * 15; if (i > 0 && i < 15) { if (kind == 2) { dot(i, e, 0, 0.25f * k, k); dot(e, i, 0, 0.25f * k, k); } else { dot(i, e, 0, k * 0.8f, 0.1f * k); dot(e, i, 0, k * 0.8f, 0.1f * k); } } }
  }
  bool blink = fmodf(t, 2.3f) > 2.1f;
  int look = kind == 2 ? (fmodf(t, 3.6f) < 1.2f ? -1 : fmodf(t, 3.6f) < 2.4f ? 1 : 0) : 0, up = kind == 1 ? -1 : 0;
  for (int e = 0; e < 2; e++) {
    int x = (e ? 10 : 4) + look, y = 5 + up;
    if (kind == 3) { skin(x - 1, 6); skin(x, 5); skin(x + 1, 5); skin(x + 2, 6); }                 // ^ ^
    else if (blink) { skin(x, y + 2); skin(x + 1, y + 2); }
    else for (int j = 0; j < 3; j++) { skin(x, y + j); skin(x + 1, y + j); }
  }
  if (kind == 3) { skin(4, 9); skin(11, 9); skin(5, 10); skin(10, 10); for (int x = 6; x < 10; x++) skin(x, 11); }
  else if (kind == 2) { for (int x = 7; x < 9; x++) { skin(x, 10); skin(x, 12); } skin(6, 11); skin(9, 11); }   // a small o: a question
  else for (int i = 0; i < 3; i++) { float k = fmaxf(0.12f, sinf(t * 6.f - i * 1.1f)); dot(5 + i * 2 + (i > 0), 11, k, 0.42f * k, 0.12f * k); }
}
