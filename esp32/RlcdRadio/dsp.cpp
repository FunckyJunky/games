#include "dsp.h"
#include <math.h>

int Resample16k::run(const int16_t* in, int frames, int ch, int rate, int16_t* out, int cap) {
  if (frames <= 0 || rate <= 0 || ch <= 0) return 0;
  const double step = rate / 16000.0;
  int n = 0;
  auto at = [&](int i) -> float {
    if (i < 0) return last_;
    if (ch == 1) return in[i];
    int32_t s = 0;
    for (int c = 0; c < ch; c++) s += in[i * ch + c];
    return (float)s / ch;
  };
  while (t_ < frames - 1 && n < cap) {
    int i = (int)floor(t_);
    float f = (float)(t_ - i), a = at(i), b = at(i + 1);
    float v = a + (b - a) * f;
    out[n++] = (int16_t)(v > 32767 ? 32767 : (v < -32768 ? -32768 : v));
    t_ += step;
  }
  t_ -= frames;
  last_ = at(frames - 1);
  return n;
}

void Leveler::run(int16_t* x, int n) {
  for (int i = 0; i < n; i++) {
    float a = fabsf((float)x[i]);
    // peak envelope: fast up, slow down (about 2 s), never under the hiss
    env_ = a > env_ ? env_ + (a - env_) * 0.01f : env_ * 0.99997f;
    if (env_ < 1500) env_ = 1500;
    float want = 14000.0f / env_;
    if (want > 8) want = 8;   // +18 dB at most
    if (want < 1) want = 1;
    g_ += (want - g_) * 0.0005f;
    float v = x[i] * g_;
    // soft limit above 24000
    if (v > 24000) v = 24000 + (v - 24000) * 0.25f;
    if (v < -24000) v = -24000 + (v + 24000) * 0.25f;
    x[i] = (int16_t)(v > 32767 ? 32767 : (v < -32768 ? -32768 : v));
  }
}

bool Squelch::run(const int16_t* x, int n, double now) {
  if (n <= 0) return open_;
  double sum = 0;
  for (int i = 0; i < n; i++) sum += (double)x[i] * x[i];
  float rms = (float)sqrt(sum / n);
  level_ = rms / 6000.0f > 1 ? 1 : rms / 6000.0f;
  // the hiss floor follows the quiet parts quickly and the loud parts very slowly
  if (rms < floor_) floor_ += (rms - floor_) * 0.05f;
  else floor_ += (rms - floor_) * 0.0005f;
  if (floor_ < 30) floor_ = 30;
  float thr = floor_ * 2.8f > 350 ? floor_ * 2.8f : 350;
  bool loud = rms > thr;
  if (loud) lastLoud_ = now;
  if (!open_ && loud) { open_ = true; openAt_ = now; }
  if (open_ && now - lastLoud_ > 0.45) {
    open_ = false;
    float len = (float)(lastLoud_ - openAt_);
    if (len >= 0.4f) { endedFlag_ = true; endStart_ = openAt_; endLen_ = len; }
  }
  return open_;
}

bool Squelch::ended(double& start, float& len) {
  if (!endedFlag_) return false;
  endedFlag_ = false;
  start = endStart_;
  len = endLen_;
  return true;
}
