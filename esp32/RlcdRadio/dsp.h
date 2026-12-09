// RADIO.EXE sound handling that needs no Arduino: the decoded stream -> 16 kHz mono (what the board's codec runs at),
// a gentle automatic gain for the small speaker, and the squelch (somebody is talking / it is quiet).
#pragma once
#include <stdint.h>

class Resample16k {
 public:
  void reset() { t_ = 0; last_ = 0; }
  // in: `frames` frames of `ch` interleaved channels at `rate`; out: 16 kHz mono; returns how many were written
  int run(const int16_t* in, int frames, int ch, int rate, int16_t* out, int cap);

 private:
  double t_ = 0;      // where the next output sample is, in input frames (-1..0 = between last_ and in[0])
  float last_ = 0;    // the previous block's last frame
};

// speech from a far-away stream is quiet and uneven: bring it up to a steady loudness (up to +18 dB), never clipping
class Leveler {
 public:
  void run(int16_t* x, int n);
  float gain() const { return g_; }

 private:
  float env_ = 2000, g_ = 1;
};

// who is talking: the level against the hiss floor, with a short hang so words don't split a transmission in two
class Squelch {
 public:
  // n samples at 16 kHz; now = seconds (any clock); true while open
  bool run(const int16_t* x, int n, double now);
  bool open() const { return open_; }
  float level() const { return level_; }  // 0..1 (the last block)
  // a transmission that just ended: start (the clock given to run) and length in seconds
  bool ended(double& start, float& len);

 private:
  float floor_ = 300, level_ = 0;
  bool open_ = false, endedFlag_ = false;
  double openAt_ = 0, lastLoud_ = 0;
  float endLen_ = 0;
  double endStart_ = 0;
};
