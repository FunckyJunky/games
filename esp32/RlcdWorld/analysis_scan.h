// WORLD.EXE: a second, separate copy of the sound analysis (analysis.cpp) for the scanner, which reads songs ahead
// of the music on another task. analysis.cpp keeps its FFT work buffers in file-level variables, so two Analyzers in
// one copy could not run at the same time; this copy (class ScanAnalyzer) has buffers of its own.
#pragma once
#include "analysis.h"
// (the same members as Analyzer, in the same order: analysis_scan.cpp checks the size)
class ScanAnalyzer {
 public:
  void begin(float sampleRate);
  void reset();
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
  void notes();
  static const int LONG = 4096;
  float* long_ = nullptr;
  int lpos_ = 0, lfill_ = 0, noteQuarter_ = 0;
  int nlen_[AudioFrame::NOTES];
  float ncoef_[AudioFrame::NOTES], ncd_[AudioFrame::NOTES], nsd_[AudioFrame::NOTES], nraw_[AudioFrame::NOTES] = {};
  float noteRef_ = 0;
  float intervals_[8] = {};
  int nIntervals_ = 0;
};
