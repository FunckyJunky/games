// (HOME FRONT: the MP3 app is only on the RLCD board; the other boards build nothing from here)
#if defined(HF_RLCD) && HF_RLCD
#include "analysis.h"
#include <math.h>
#include <string.h>

static const int N = AudioFrame::WAVE;  // FFT size (1024: 15.6 Hz per bin at 16 kHz)
static const int HOP = 256;             // a new analysis every 256 samples (16 ms)
static float re_[N], im_[N], win_[N], cos_[N / 2], sin_[N / 2];
static uint16_t rev_[N];
static bool tablesReady = false;

static void makeTables() {
  int bits = 0;
  while ((1 << bits) < N) bits++;
  for (int i = 0; i < N; i++) {
    int r = 0;
    for (int b = 0; b < bits; b++) if (i & (1 << b)) r |= 1 << (bits - 1 - b);
    rev_[i] = (uint16_t)r;
    win_[i] = 0.5f - 0.5f * cosf(2.0f * (float)M_PI * i / (N - 1));  // Hann
  }
  for (int i = 0; i < N / 2; i++) {
    cos_[i] = cosf(2.0f * (float)M_PI * i / N);
    sin_[i] = -sinf(2.0f * (float)M_PI * i / N);
  }
  tablesReady = true;
}

static void fft() {
  for (int i = 0; i < N; i++) {
    int j = rev_[i];
    if (j > i) { float t = re_[i]; re_[i] = re_[j]; re_[j] = t; t = im_[i]; im_[i] = im_[j]; im_[j] = t; }
  }
  for (int len = 2; len <= N; len <<= 1) {
    int half = len >> 1, step = N / len;
    for (int i = 0; i < N; i += len)
      for (int k = 0; k < half; k++) {
        float wr = cos_[k * step], wi = sin_[k * step];
        int a = i + k, b = a + half;
        float xr = re_[b] * wr - im_[b] * wi, xi = re_[b] * wi + im_[b] * wr;
        re_[b] = re_[a] - xr; im_[b] = im_[a] - xi;
        re_[a] += xr; im_[a] += xi;
      }
  }
}

static inline float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

void Analyzer::begin(float sampleRate) {
  rate_ = sampleRate;
  if (!tablesReady) makeTables();
  const float f0 = 40.0f, f1 = 7600.0f, binHz = rate_ / N;
  for (int b = 0; b < AudioFrame::BANDS; b++) {
    float lo = f0 * powf(f1 / f0, (float)b / AudioFrame::BANDS);
    float hi = f0 * powf(f1 / f0, (float)(b + 1) / AudioFrame::BANDS);
    bandLo_[b] = lo / binHz;
    bandHi_[b] = hi / binHz;
    tilt_[b] = 3.0f * log2f(sqrtf(lo * hi) / 500.0f);  // +3 dB per octave: music looks even across the bands
  }
  f = AudioFrame();
}

bool Analyzer::push(const int16_t* lr, int frames) {
  bool ready = false;
  for (int i = 0; i < frames; i++) {
    float a = lr[2 * i], b = lr[2 * i + 1];
    sumA_ += a * a; sumB_ += b * b; nAB_++;
    ring_[pos_] = 0.5f * (a + b);
    pos_ = (pos_ + 1) % N;
    if (fill_ < N) fill_++;
    if (++sinceHop_ >= HOP && fill_ == N) {
      sinceHop_ = 0;
      analyze();
      ready = true;
    }
  }
  return ready;
}

void Analyzer::analyze() {
  // window, DC off
  float mean = 0;
  for (int i = 0; i < N; i++) mean += ring_[i];
  mean /= N;
  float pk = 0;
  for (int i = 0; i < N; i++) {
    float v = ring_[(pos_ + i) % N] - mean;  // oldest first
    re_[i] = v * win_[i];
    im_[i] = 0;
    float av = fabsf(v);
    if (av > pk) pk = av;
    f.wave[i] = v;
  }
  // waveform: scaled so it fills the screen whatever the volume
  wavePk_ = fmaxf(fmaxf(pk, wavePk_ * 0.97f), 300.0f);
  const float wg = 1.0f / wavePk_;
  for (int i = 0; i < N; i++) {
    float v = f.wave[i] * wg;
    f.wave[i] = v < -1 ? -1 : (v > 1 ? 1 : v);
  }

  fft();

  // bands, in dB, with automatic gain: the loudest band of the last seconds is the top of the scale
  const float RANGE = 50.0f, MIN_REF = 100.0f;
  float db[AudioFrame::BANDS], frameMax = 0;
  for (int b = 0; b < AudioFrame::BANDS; b++) {
    float lo = bandLo_[b], hi = bandHi_[b], m = 0;
    if (hi - lo < 1.0f) {  // narrower than one bin: read it at its centre
      float c = 0.5f * (lo + hi);
      int k = (int)c;
      float t = c - k;
      float m0 = sqrtf(re_[k] * re_[k] + im_[k] * im_[k]), m1 = sqrtf(re_[k + 1] * re_[k + 1] + im_[k + 1] * im_[k + 1]);
      m = m0 + (m1 - m0) * t;
    } else {
      for (int k = (int)lo; k <= (int)hi && k < N / 2; k++) {
        float v = sqrtf(re_[k] * re_[k] + im_[k] * im_[k]);
        if (v > m) m = v;
      }
    }
    db[b] = 20.0f * log10f(m + 1.0f) + tilt_[b];
    if (db[b] > frameMax) frameMax = db[b];
  }
  ref_ = fmaxf(fmaxf(frameMax, ref_ - 0.03f), MIN_REF);
  for (int b = 0; b < AudioFrame::BANDS; b++) {
    float v = clamp01((db[b] - (ref_ - RANGE)) / RANGE);
    v = v * v * (3 - 2 * v);  // a little more contrast
    float& o = f.band[b];
    o = v > o ? o + (v - o) * 0.75f : fmaxf(v, o - 0.045f);
  }

  // levels per mic
  float rmsA = sqrtf((float)(sumA_ / (nAB_ ? nAB_ : 1))), rmsB = sqrtf((float)(sumB_ / (nAB_ ? nAB_ : 1)));
  sumA_ = sumB_ = 0; nAB_ = 0;
  float dA = 20.0f * log10f(rmsA + 1.0f), dB = 20.0f * log10f(rmsB + 1.0f);
  refRms_ = fmaxf(fmaxf(fmaxf(dA, dB), refRms_ - 0.03f), 46.0f);
  const float RR = 36.0f;
  f.levelA = clamp01((dA - (refRms_ - RR)) / RR);
  f.levelB = clamp01((dB - (refRms_ - RR)) / RR);
  f.level = fmaxf(f.levelA, f.levelB);

  auto avg = [&](float lo, float hi) {
    float s = 0; int n = 0;
    for (int b = 0; b < AudioFrame::BANDS; b++) {
      float c = sqrtf(bandLo_[b] * bandHi_[b]) * rate_ / N;
      if (c >= lo && c < hi) { s += f.band[b]; n++; }
    }
    return n ? s / n : 0.0f;
  };
  f.bass = avg(40, 160);
  f.mid = avg(300, 2000);
  f.treble = avg(3000, 7600);

  // beats: bass energy well above its average of the last 0.75 s
  float e = 0;
  for (int k = (int)(40 * N / rate_); k <= (int)(150 * N / rate_); k++) e += re_[k] * re_[k] + im_[k] * im_[k];
  float histAvg = 0;
  for (float h : bassHist_) histAvg += h;
  histAvg /= 48;
  bassHist_[histPos_] = e;
  histPos_ = (histPos_ + 1) % 48;
  f.frames++;
  sinceBeat_++;
  float minE = powf(10.0f, (ref_ - 30.0f) / 10.0f);  // quieter than 30 dB under the loudest: no beat
  if (e > 1.5f * histAvg && e > minE && sinceBeat_ > 14) {
    f.beat = 1.0f;
    f.beats++;
    if (lastBeatFrame_) {
      float iv = (float)(f.frames - lastBeatFrame_) * HOP / rate_;
      if (iv > 0.25f && iv < 2.0f) intervals_[nIntervals_++ % 8] = iv;
      int n = nIntervals_ < 8 ? nIntervals_ : 8;
      if (n >= 3) {
        float s[8];
        memcpy(s, intervals_, sizeof s);
        for (int i = 1; i < n; i++) for (int j = i; j > 0 && s[j] < s[j - 1]; j--) { float t = s[j]; s[j] = s[j - 1]; s[j - 1] = t; }
        float med = s[n / 2], bpm = 60.0f / med;
        while (bpm < 70) bpm *= 2;
        while (bpm > 180) bpm /= 2;
        f.bpm = bpm;
      }
    }
    lastBeatFrame_ = f.frames;
    sinceBeat_ = 0;
  } else {
    f.beat *= 0.86f;
  }
  f.live = true;
}

#endif  // HF_RLCD
