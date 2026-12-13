// Tests the note finder (analysis.cpp notes + notes.cpp) with made-up music: tones with overtones, chords, a bass.
//   g++ -O2 -std=c++17 -o /tmp/test_notes test_notes.cpp ../analysis.cpp ../notes.cpp && /tmp/test_notes
#include <math.h>
#include <stdio.h>
#include <vector>
#include "../analysis.h"
#include "../notes.h"
struct Tone { int midi; float t0, t1, amp; };
int main() {
  const float SR = 14700;
  std::vector<Tone> song = {
    {69, 0.2f, 0.6f, 1}, {72, 0.6f, 1.0f, 1}, {76, 1.0f, 1.6f, 1}, {74, 1.6f, 1.8f, 1}, {72, 1.8f, 2.6f, 1},  // A4 C5 E5 D5 C5
    {60, 3.0f, 4.5f, 0.8f}, {64, 3.0f, 4.5f, 0.8f}, {67, 3.0f, 4.5f, 0.8f},                                 // C major chord
    {45, 5.0f, 6.5f, 1.0f}, {57, 5.0f, 6.5f, 0.6f}, {60, 5.0f, 6.5f, 0.6f}, {64, 5.0f, 6.5f, 0.6f},           // A minor with bass
    {79, 5.2f, 5.5f, 0.9f}, {81, 5.6f, 6.0f, 0.9f},                                                          // melody over it
  };
  Analyzer an;
  an.begin(SR);
  int16_t buf[2 * 256];
  double ph[128] = {};
  float t = 0, nextFrame = 0;
  for (int blk = 0; blk < (int)(7.0f * SR / 256); blk++) {
    for (int i = 0; i < 256; i++, t += 1 / SR) {
      float v = 0;
      for (auto& n : song) {
        if (t < n.t0 || t > n.t1) continue;
        float f = 440.0f * powf(2.0f, (n.midi - 69) / 12.0f);
        float env = fminf(1.0f, (t - n.t0) / 0.01f) * fminf(1.0f, (n.t1 - t) / 0.02f) * expf(-(t - n.t0) * 0.7f);
        for (int h = 1; h <= 6; h++) v += n.amp * env * sinf(2 * M_PI * f * h * t) / (h * 1.3f);
      }
      v += 0.01f * ((rand() % 2000) / 1000.0f - 1);
      int s = (int)(v * 4000);
      buf[2 * i] = buf[2 * i + 1] = (int16_t)(s > 32767 ? 32767 : s < -32767 ? -32767 : s);
    }
    an.push(buf, 256);
    if (t >= nextFrame) { notes::update(an.f, t); nextFrame += 1 / 30.0f;
      static float lastPrint = 0; if (t - lastPrint > 0.5f) { lastPrint = t; printf("t=%.1f chord=%s\n", t, notes::chord()); } }
  }
  notes::Event e[64];
  int n = notes::recent(e, 64, t, 100);
  for (int i = 0; i < n; i++) { char b[8]; notes::name(e[i].k, b); printf("%-4s %.2f - %.2f  (%.2f)\n", b, e[i].t0, e[i].t1, e[i].strength); }
}
