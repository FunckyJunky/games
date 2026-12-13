// WORLD.EXE: a song's SCORE. The scanner reads a song from the card ahead of the music, much faster than it plays,
// and writes down everything the world needs to be planned before it is heard: the exact length, the loudness of 16
// bands 20 times a second, every beat (put on a steady grid at the end), every note with its start and its end.
// It is kept on the card (/WORLD/xxxxxxxx.WSC, 100-300 KB a song), so a song is only ever scanned once.
// No Arduino code here: sim/ scans a made-up song with it.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include "analysis_scan.h"

namespace score {

constexpr int FPS = 20;              // score frames a second
constexpr int BANDS = 16;            // AudioFrame's 48 bands, the loudest of each three
constexpr int MAX_SEC = 1500;        // 25 minutes; a longer song is scanned that far
constexpr int MAX_FRAMES = MAX_SEC * FPS;
constexpr int MAX_BEATS = 6000, MAX_NOTES = 8000;

struct Frame {
  uint8_t band[BANDS];  // 0..255
  uint8_t level;        // loudness 0..255, absolute (RMS: -50 dBFS = 0 .. -6 dBFS = 255; WSC2)
  uint8_t flags;        // bit 0: a beat in this frame
  uint8_t bass;         // the bass under 120 Hz, absolute like level (the kick and the bass line: drops)
};
struct Note {
  uint8_t k;            // 0 = C2 .. 59 = B6
  uint8_t s;            // strength 0..255
  uint16_t pad;
  float t0, t1;         // seconds
};

struct Score {
  int song = -1;                 // the player's song number
  uint32_t key = 0, size = 0;    // which file: hash of its path, its size
  volatile float scanned = 0;    // seconds of it read so far (everything before is in here)
  volatile bool done = false, failed = false;
  float duration = 0;            // exact once done; until then the player's estimate
  float bpm = 0;
  volatile int nFrames = 0, nBeats = 0, nNotes = 0;
  Frame* frame = nullptr;
  float* beat = nullptr;
  Note* note = nullptr;          // sorted by t0
  uint32_t gen = 0;              // goes up at every reset: the world plans again

  bool alloc();
  void reset(int song, uint32_t key, uint32_t size, float durationGuess);
  bool save(FILE* f) const;
  bool load(FILE* f, uint32_t key, uint32_t size);  // false: not this song's, or damaged

  int beatsUpTo(float t) const;  // how many beats at or before t
  float beatPos(float t) const;  // the beat number at t, with its fraction (0 = the first beat)
  float period() const;          // seconds a beat
  const Frame* frameAt(float t) const;  // nullptr if not scanned
};

uint32_t keyOf(const char* path, uint32_t size);  // FNV-1a of the path and the size

// the scanner itself: sound in (16-bit, interleaved, any rate), a Score out
class Scan {
 public:
  void begin(Score* s, int rate);
  void pcm(const int16_t* x, int frames, int channels);
  void finish();                 // exact length, the beats on a grid; done
  float seconds() const { return arate_ > 0 ? (float)decPushed_ / arate_ : 0; }

 private:
  void analysis(const AudioFrame& f, float t);
  void flushFrame();
  void harvest(bool all);
  Score* s_ = nullptr;
  ScanAnalyzer an_;
  int rate_ = 44100, dec_ = 3, decN_ = 0;
  float arate_ = 14700;
  int32_t accL_ = 0, accR_ = 0;
  double sq_ = 0, bsq_ = 0;
  float lp_ = 0, lp2_ = 0, lpk_ = 0.05f;
  int nsq_ = 0;
  int16_t buf_[512];
  int nb_ = 0;
  uint64_t decPushed_ = 0, inFrames_ = 0;
  Frame cur_;
  int curIdx_ = -1;
  uint32_t lastBeats_ = 0, seenId_ = 0;
  uint32_t pend_[32];
  int nPend_ = 0;
};

}  // namespace score
