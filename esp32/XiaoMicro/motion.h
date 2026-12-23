// Does something move? Compares a small grid of brightnesses with a slowly learned background. Plain C++, no Arduino:
// test/motion_test.cpp runs it on a computer.
//  - brightness of the whole picture may change (the camera adjusts itself): the average change is taken out
//  - every cell learns how restless it is by itself, so blinking lights and noise raise their own limit
//  - a light switched on or off changes nearly everything: that starts it learning again
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
class Motion {
 public:
  static const int W = 40, H = 30, N = W * H;   // (src/micro_guard.js uses the same grid)
  void reset() { seen = 0; memset(moved, 0, sizeof moved); }
  // px: RGB565, w x h (at least W x H), be: high byte first. sens 0 low, 1 normal, 2 high. Fills moved[]
  void look(const uint8_t* px, int w, int h, int sens, bool be) {
    static float sum[N];
    static uint16_t cnt[N];
    memset(sum, 0, sizeof sum);
    memset(cnt, 0, sizeof cnt);
    for (int y = 0; y < h; y++)
      for (int x = 0; x < w; x++) {
        const uint8_t* p = px + 2 * (y * w + x);
        int v = be ? p[0] << 8 | p[1] : p[1] << 8 | p[0], c = (y * H / h) * W + x * W / w;
        sum[c] += (v >> 11) * 8 * 0.3f + ((v >> 5) & 63) * 4 * 0.59f + (v & 31) * 8 * 0.11f;
        cnt[c]++;
      }
    for (int i = 0; i < N; i++) sum[i] /= cnt[i] ? cnt[i] : 1;
    if (!seen) {
      for (int i = 0; i < N; i++) { bg[i] = sum[i]; mad[i] = 2; }
      seen = 1; memset(moved, 0, sizeof moved);
      return;
    }
    // the typical change of the whole picture: the median, so a person in it doesn't count
    int hist[256] = {0}, half = 0, med = 0;
    for (int i = 0; i < N; i++) { int d = (int)lroundf(sum[i] - bg[i]) + 128; hist[d < 0 ? 0 : d > 255 ? 255 : d]++; }
    for (; med < 255 && (half += hist[med]) < N / 2; med++) {}
    float shift = med - 128;
    static const float BASE[] = {16, 10, 6.5f};
    bool warm = seen >= WARM;
    int n = 0;
    for (int i = 0; i < N; i++) {
      float d = fabsf(sum[i] - bg[i] - shift);
      bool m = warm && d > BASE[sens] + 3 * mad[i];
      moved[i] = m;
      n += m;
      float lim = d > 40 ? 40 : d;
      mad[i] += (lim - mad[i]) * (warm ? m ? 0.02f : 0.04f : 0.2f);
      bg[i] += (sum[i] - bg[i]) * (warm ? m ? 0.03f : 0.1f : 0.35f);
    }
    if (seen < WARM) seen++;
    if (n > N * 7 / 10) reset();
  }
  bool moved[N] = {false};

 private:
  static const int WARM = 12;
  float bg[N], mad[N];
  int seen = 0;
};
