#include "score.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "notes.h"
#ifdef ARDUINO
#include <esp_heap_caps.h>
#endif

namespace score {

static void* big(size_t n) {
#ifdef ARDUINO
  void* p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM);
  if (p) return p;
#endif
  return malloc(n);
}

bool Score::alloc() {
  if (!frame) frame = (Frame*)big(sizeof(Frame) * MAX_FRAMES);
  if (!beat) beat = (float*)big(sizeof(float) * MAX_BEATS);
  if (!note) note = (Note*)big(sizeof(Note) * MAX_NOTES);
  return frame && beat && note;
}

void Score::reset(int sg, uint32_t k, uint32_t sz, float guess) {
  nFrames = nBeats = nNotes = 0;
  scanned = 0;
  done = failed = false;
  song = sg;
  key = k;
  size = sz;
  duration = guess;
  bpm = 0;
  static uint32_t counter = 0;  // one count for all scores: a swap between two of them is a new song too
  gen = ++counter;
}

uint32_t keyOf(const char* path, uint32_t size) {
  uint32_t h = 2166136261u;
  for (const char* p = path; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
  for (int i = 0; i < 4; i++) h = (h ^ ((size >> (8 * i)) & 255)) * 16777619u;
  return h;
}

// ---------------------------------------------------------------- the file
struct Head {
  char magic[4];
  uint32_t ver, key, size;
  float duration, bpm;
  uint32_t fps, nFrames, nBeats, nNotes, frameBytes, noteBytes;
  uint32_t res[2];
};

bool Score::save(FILE* f) const {
  if (!f || !done) return false;
  Head h = {};
  memcpy(h.magic, "WSC2", 4);
  h.ver = 2;
  h.key = key;
  h.size = size;
  h.duration = duration;
  h.bpm = bpm;
  h.fps = FPS;
  h.nFrames = nFrames;
  h.nBeats = nBeats;
  h.nNotes = nNotes;
  h.frameBytes = sizeof(Frame);
  h.noteBytes = sizeof(Note);
  bool ok = fwrite(&h, sizeof h, 1, f) == 1;
  if (ok && nFrames) ok = fwrite(frame, sizeof(Frame), nFrames, f) == (size_t)nFrames;
  if (ok && nBeats) ok = fwrite(beat, sizeof(float), nBeats, f) == (size_t)nBeats;
  if (ok && nNotes) ok = fwrite(note, sizeof(Note), nNotes, f) == (size_t)nNotes;
  return ok;
}

bool Score::load(FILE* f, uint32_t k, uint32_t sz) {
  Head h;
  if (!f || fread(&h, sizeof h, 1, f) != 1) return false;
  if (memcmp(h.magic, "WSC2", 4) || h.ver != 2 || h.key != k || h.size != sz || h.fps != FPS) return false;
  if (h.frameBytes != sizeof(Frame) || h.noteBytes != sizeof(Note)) return false;
  if (h.nFrames > (uint32_t)MAX_FRAMES || h.nBeats > (uint32_t)MAX_BEATS || h.nNotes > (uint32_t)MAX_NOTES) return false;
  if (!(h.duration > 0 && h.duration < MAX_SEC + 1)) return false;
  if (h.nFrames && fread(frame, sizeof(Frame), h.nFrames, f) != h.nFrames) return false;
  if (h.nBeats && fread(beat, sizeof(float), h.nBeats, f) != h.nBeats) return false;
  if (h.nNotes && fread(note, sizeof(Note), h.nNotes, f) != h.nNotes) return false;
  nFrames = (int)h.nFrames;
  nBeats = (int)h.nBeats;
  nNotes = (int)h.nNotes;
  duration = h.duration;
  bpm = h.bpm;
  scanned = h.duration;
  done = true;
  failed = false;
  return true;
}

// ---------------------------------------------------------------- questions
int Score::beatsUpTo(float t) const {
  int lo = 0, hi = nBeats;  // first beat after t
  while (lo < hi) {
    int m = (lo + hi) / 2;
    if (beat[m] <= t) lo = m + 1;
    else hi = m;
  }
  return lo;
}
float Score::period() const { return bpm > 30 ? 60.0f / bpm : 0.5f; }
float Score::beatPos(float t) const {
  const int n = nBeats;
  const float P = period();
  if (n == 0) return t / P;
  int i = beatsUpTo(t);
  if (i == 0) return (t - beat[0]) / P;
  if (i >= n) return (n - 1) + (t - beat[n - 1]) / P;
  float a = beat[i - 1], b = beat[i];
  return (i - 1) + (b > a ? (t - a) / (b - a) : 0);
}
const Frame* Score::frameAt(float t) const {
  int i = (int)(t * FPS);
  if (i < 0 || i >= nFrames) return nullptr;
  return &frame[i];
}

// ---------------------------------------------------------------- the scanner
void Scan::begin(Score* s, int rate) {
  s_ = s;
  rate_ = rate > 0 ? rate : 44100;
  dec_ = rate_ >= 32000 ? 3 : 1;
  arate_ = (float)rate_ / dec_;
  an_.reset();
  an_.begin(arate_);
  decN_ = 0;
  accL_ = accR_ = 0;
  sq_ = 0;
  nsq_ = 0;
  nb_ = 0;
  decPushed_ = inFrames_ = 0;
  cur_ = Frame();
  curIdx_ = -1;
  lastBeats_ = 0;
  nPend_ = 0;
  // the note finder starts afresh: what it had still sounding ends, and earlier songs' notes are not ours
  static AudioFrame dead;
  dead.live = false;
  dead.noteFrames = 0xFFFFFFF0u + (uint32_t)(s->gen & 7);
  notes::update(dead, 0);
  seenId_ = notes::lastId();
}

void Scan::pcm(const int16_t* x, int frames, int ch) {
  for (int i = 0; i < frames; i++) {
    int l = x[i * ch], r = ch > 1 ? x[i * ch + 1] : l;
    accL_ += l;
    accR_ += r;
    inFrames_++;
    if (++decN_ < dec_) continue;
    buf_[2 * nb_] = (int16_t)(accL_ / dec_);
    buf_[2 * nb_ + 1] = (int16_t)(accR_ / dec_);
    sq_ += (double)buf_[2 * nb_] * buf_[2 * nb_] + (double)buf_[2 * nb_ + 1] * buf_[2 * nb_ + 1];
    nsq_ += 2;
    lp_ += ((buf_[2 * nb_] + buf_[2 * nb_ + 1]) * 0.5f - lp_) * lpk_;  // (two one-pole low-passes: under 120 Hz)
    lp2_ += (lp_ - lp2_) * lpk_;
    bsq_ += 2.0 * lp2_ * lp2_;
    accL_ = accR_ = 0;
    decN_ = 0;
    if (++nb_ < 256) continue;
    nb_ = 0;
    decPushed_ += 256;
    if (an_.push(buf_, 256)) analysis(an_.f, (float)decPushed_ / arate_);
  }
}

void Scan::flushFrame() {
  if (curIdx_ < 0) return;
  while (s_->nFrames <= curIdx_ && s_->nFrames < MAX_FRAMES) {
    s_->frame[s_->nFrames] = cur_;
    s_->nFrames = s_->nFrames + 1;
  }
}

static inline uint8_t q8(float v) { return (uint8_t)(v <= 0 ? 0 : v >= 1 ? 255 : (int)(v * 255 + 0.5f)); }

// the notes the finder has finished: into the score (sorted by start), the ones still sounding wait
void Scan::harvest(bool all) {
  for (uint32_t id = seenId_ + 1; id <= notes::lastId(); id++) if (nPend_ < 32) pend_[nPend_++] = id;
  seenId_ = notes::lastId();
  for (int q = 0; q < nPend_;) {
    notes::Event e;
    bool have = notes::byId(pend_[q], e);
    if (have && e.t1 < 0 && !all) { q++; continue; }
    if (have && s_->nNotes < MAX_NOTES) {
      Note n;
      n.k = (uint8_t)e.k;
      n.s = q8(e.strength);
      n.pad = 0;
      n.t0 = e.t0;
      n.t1 = e.t1 < 0 ? seconds() : e.t1;
      int i = s_->nNotes;
      while (i > 0 && s_->note[i - 1].t0 > n.t0) { s_->note[i] = s_->note[i - 1]; i--; }
      s_->note[i] = n;
      s_->nNotes = s_->nNotes + 1;
    }
    pend_[q] = pend_[--nPend_];
  }
}

void Scan::analysis(const AudioFrame& f, float t) {
  int fi = (int)(t * FPS);
  if (fi >= MAX_FRAMES) return;
  if (fi != curIdx_) {
    flushFrame();
    curIdx_ = fi;
    cur_ = Frame();
  }
  for (int g = 0; g < BANDS; g++) {
    float v = fmaxf(f.band[3 * g], fmaxf(f.band[3 * g + 1], f.band[3 * g + 2]));
    uint8_t b = q8(v);
    if (b > cur_.band[g]) cur_.band[g] = b;
  }
  // the loudness as it is (the analysis' own levels are gained to fill the scale: no good for loud and quiet parts)
  float rms = nsq_ ? (float)sqrt(sq_ / nsq_) / 32768.0f : 0;
  float brms = nsq_ ? (float)sqrt(bsq_ / nsq_) / 32768.0f : 0;
  sq_ = bsq_ = 0;
  nsq_ = 0;
  uint8_t lv = q8((20.0f * log10f(rms + 1e-9f) + 50.0f) / 44.0f);
  if (lv > cur_.level) cur_.level = lv;
  uint8_t bv = q8((20.0f * log10f(brms + 1e-9f) + 56.0f) / 44.0f);
  if (bv > cur_.bass) cur_.bass = bv;
  if (f.beats != lastBeats_) {
    lastBeats_ = f.beats;
    cur_.flags |= 1;
    if (s_->nBeats < MAX_BEATS) {
      s_->beat[s_->nBeats] = t;
      s_->nBeats = s_->nBeats + 1;
    }
  }
  notes::update(f, t);
  harvest(false);
  s_->scanned = t;  // last: what is before this is all written
}

void Scan::finish() {
  flushFrame();
  AudioFrame dead;
  dead.live = false;
  dead.noteFrames = an_.f.noteFrames + 1;
  notes::update(dead, seconds());  // the notes still sounding end here
  harvest(true);
  // the beats on a steady grid: the beat from the gaps between them (70..180 a minute), then the ones too close
  // together go and the gaps get the beats that were missed
  Score& s = *s_;
  static float iv[1024];
  int ni = 0;
  for (int i = 1; i < s.nBeats && ni < 1024; i++) {
    float d = s.beat[i] - s.beat[i - 1];
    if (d > 0.25f && d < 2.0f) iv[ni++] = d;
  }
  float P = 0.5f;
  if (ni >= 4) {
    for (int i = 0; i < ni; i++) {  // fold every gap into one beat (70..180 BPM) before taking the middle one
      while (iv[i] > 60.0f / 70) iv[i] *= 0.5f;
      while (iv[i] < 60.0f / 180) iv[i] *= 2;
    }
    for (int i = 1; i < ni; i++) for (int j = i; j > 0 && iv[j] < iv[j - 1]; j--) { float x = iv[j]; iv[j] = iv[j - 1]; iv[j - 1] = x; }
    P = iv[ni / 2];
  }
  const int nb = s.nBeats;
  float* old = (float*)big(sizeof(float) * (nb ? nb : 1));
  if (old) {
    memcpy(old, s.beat, sizeof(float) * nb);
    int n = 0;
    for (int i = 0; i < nb && n < MAX_BEATS; i++) {
      float b = old[i];
      if (n && b - s.beat[n - 1] < 0.6f * P) continue;
      if (n) {
        float gap = b - s.beat[n - 1];
        if (gap > 1.5f * P && gap < 8.5f * P) {
          int k = (int)(gap / P + 0.5f);
          float step = gap / k, from = s.beat[n - 1];
          for (int q = 1; q < k && n < MAX_BEATS - 1; q++) s.beat[n++] = from + q * step;
        }
      }
      s.beat[n++] = b;
    }
    s.nBeats = n;
    free(old);
  }
  s.bpm = 60.0f / P;
  float len = (float)inFrames_ / rate_;
  s.duration = len > MAX_SEC ? (float)MAX_SEC : len;
  s.scanned = s.duration;
  s.done = true;
}

}  // namespace score
