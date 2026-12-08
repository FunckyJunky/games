// VISUAL.EXE sound analysis: stereo 16-bit samples in, a picture of the sound out (bands, waveform, levels, beats).
// No Arduino code here, so sim/ can feed it a test song on a PC.
#pragma once
#include <stdint.h>

struct AudioFrame {
  static const int BANDS = 48;   // 40 Hz .. 7.6 kHz, log-spaced, 0..1 after automatic gain
  static const int WAVE = 1024;  // the last 64 ms, -1..1, oldest first
  float band[BANDS];
  float wave[WAVE];
  float level = 0, levelA = 0, levelB = 0;  // loudness 0..1 (both mics, mic A, mic B)
  float bass = 0, mid = 0, treble = 0;      // 0..1
  float beat = 0;                           // 1 on a beat, then fades
  uint32_t beats = 0;                       // beats so far
  float bpm = 0;
  uint32_t frames = 0;                      // analyses so far (about 62 a second)
  bool live = false;                        // sound is coming in
};

class Analyzer {
 public:
  void begin(float sampleRate);
  // interleaved stereo; returns true when a new analysis is ready in f
  bool push(const int16_t* lr, int frames);
  AudioFrame f;

 private:
  void analyze();
  float rate_ = 16000;
  float ring_[AudioFrame::WAVE] = {};
  int pos_ = 0, fill_ = 0, sinceHop_ = 0;
  double sumA_ = 0, sumB_ = 0;
  int nAB_ = 0;
  float bandLo_[AudioFrame::BANDS], bandHi_[AudioFrame::BANDS], tilt_[AudioFrame::BANDS];
  float ref_ = 0, refRms_ = 0, wavePk_ = 300;
  float bassHist_[48] = {};
  int histPos_ = 0, sinceBeat_ = 0;
  uint32_t lastBeatFrame_ = 0;
  float intervals_[8] = {};
  int nIntervals_ = 0;
};
