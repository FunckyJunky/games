// WORLD.EXE on a PC (see build.sh): a made-up song with a shape (intro, verse, build, drop, breakdown, outro), scanned
// into a score as on the board, saved and read back, then the world drawn from it while the song plays.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <chrono>
#include "../analysis.h"
#include "../battery.h"
#include "../gfx.h"
#include "../score.h"
#include "../world.h"

static const int SR = 44100;
static const double BPM = 122, BEAT = 60.0 / BPM;
static const double LEN = 32 * 4 * BEAT;  // 32 bars, about 63 s
static uint32_t ns = 12345;
static float noise() { ns = ns * 1664525u + 1013904223u; return ((ns >> 9) & 0xFFFF) / 32768.0f - 1.0f; }
static float mtof(int m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }

// sections by bar: 0-3 intro, 4-11 verse, 12-15 build, 16-23 drop, 24-27 breakdown, 28-31 outro
static int sectionOf(int bar) { return bar < 4 ? 0 : bar < 12 ? 1 : bar < 16 ? 2 : bar < 24 ? 3 : bar < 28 ? 4 : 5; }
// the melody: (bar-relative 8th note, MIDI note, length in 8ths), a two-bar phrase
struct MN { int at, m, len; };
static const MN MEL[] = {{0, 76, 2}, {2, 79, 2}, {4, 81, 3}, {7, 79, 1}, {8, 76, 4}, {12, 74, 2}, {14, 72, 2}};
static const int BASS[4] = {45, 45, 48, 43};

static void makeSong(int16_t* out, int frames) {
  double kph = 0, bph = 0, lph = 0;
  float hp = 0;
  for (int i = 0; i < frames; i++) {
    double t = (double)i / SR;
    int bar = (int)(t / (4 * BEAT)), sec = sectionOf(bar % 32);
    double b = fmod(t, BEAT), e8 = fmod(t, BEAT / 2);
    int beatNo = (int)(t / BEAT) % 4;
    double inBar = fmod(t, 4 * BEAT);
    float v = 0;
    bool kick = sec == 1 || sec == 3 || (sec == 2) || (sec == 5 && bar < 30);
    if (kick) {
      float kf = 45 + 90 * expf((float)-b * 30);
      kph += 2 * M_PI * kf / SR;
      v += (sec == 3 ? 10000 : 7000) * sinf((float)kph) * expf((float)-b * 7);
    }
    if (sec == 2) {  // the build: a snare roll getting faster and louder
      double prog = (t - 12 * 4 * BEAT) / (4 * 4 * BEAT);
      double step = BEAT / (prog < 0.5 ? 2 : prog < 0.75 ? 4 : 8);
      v += (float)(1500 + 5000 * prog) * noise() * expf((float)-fmod(t, step) * 30);
    }
    if ((sec == 3 || sec == 1) && (beatNo == 1 || beatNo == 3)) v += 3200 * noise() * expf((float)-b * 16);
    if (sec == 3 || sec == 1) {
      float n = noise(), hat = n - hp;
      hp = n;
      if (b >= BEAT / 2) v += (sec == 3 ? 2200 : 1200) * hat * expf((float)-e8 * 60);
    }
    if (sec != 0 && sec != 4) {  // bass
      float bf = mtof(BASS[bar % 4]);
      bph += bf / SR;
      float saw = 2 * (float)fmod(bph, 1.0) - 1;
      v += (sec == 3 ? 3600 : 2400) * saw * (0.6f + 0.4f * expf((float)-e8 * 8));
    }
    // pads (an A minor chord), louder in the intro and the breakdown
    float pad = (sec == 0 || sec == 4) ? 900 : 450;
    v += pad * (sinf((float)(2 * M_PI * 220 * t)) + sinf((float)(2 * M_PI * 261.63 * t)) + sinf((float)(2 * M_PI * 329.63 * t)));
    // the melody, a clear lead (not in the build)
    if (sec != 2) {
      int e = (int)(inBar / (BEAT / 2)) + (bar % 2) * 8;
      for (const MN& m : MEL) {
        double st = (m.at) * BEAT / 2, en = (m.at + m.len) * BEAT / 2, u = fmod(t, 8 * BEAT);
        if (u >= st && u < en) {
          lph += mtof(m.m + (sec == 3 ? 0 : -12)) / SR;
          float sq = fmod(lph, 1.0) < 0.5 ? 1.0f : -1.0f;
          float env = expf((float)-(u - st) * 1.5f) * (u > en - 0.03 ? 0.3f : 1.0f);
          v += (sec == 3 ? 2600 : 2000) * sq * env;
        }
      }
      (void)e;
    }
    // the end fades
    if (t > LEN - 6) v *= (float)((LEN - t) / 6);
    float l = fmaxf(-32767, fminf(32767, v + 40 * noise())), r = fmaxf(-32767, fminf(32767, v * 0.85f + 40 * noise()));
    out[2 * i] = (int16_t)l;
    out[2 * i + 1] = (int16_t)r;
  }
}

static void savePbm(const char* path) {
  FILE* f = fopen(path, "wb");
  fprintf(f, "P4\n%d %d\n", gfx::W, gfx::H);
  fwrite(gfx::fb, 1, sizeof gfx::fb, f);
  fclose(f);
}

using Clk = std::chrono::steady_clock;
static double secs(Clk::time_point a) { return std::chrono::duration<double>(Clk::now() - a).count(); }

int main() {
  const int frames = (int)(LEN * SR);
  int16_t* pcm = (int16_t*)malloc(sizeof(int16_t) * 2 * frames);
  makeSong(pcm, frames);

  // ---- the scan, in MP3-sized pieces (1152 frames)
  static score::Score full;
  full.alloc();
  full.reset(0, score::keyOf("/MUSIC/Test - World.mp3", 1234567), 1234567, (float)LEN * 1.03f);
  static score::Scan scan;
  auto t0 = Clk::now();
  scan.begin(&full, SR);
  for (int i = 0; i < frames; i += 1152) scan.pcm(pcm + 2 * i, i + 1152 <= frames ? 1152 : frames - i, 2);
  scan.finish();
  double st = secs(t0);
  printf("SCAN: %.1f s of song in %.3f s (%.0fx); %d frames, %d beats (%.1f BPM, true %.1f), %d notes, length %.2f s (true %.2f)\n",
         LEN, st, LEN / st, full.nFrames, full.nBeats, full.bpm, BPM, full.nNotes, full.duration, LEN);
  int show = full.nNotes < 14 ? full.nNotes : 14;
  for (int q = 0; q < show; q++) printf("  note %2d k=%2d (midi %d) %.2f-%.2f s=%d\n", q, full.note[q].k, full.note[q].k + 36, full.note[q].t0, full.note[q].t1, full.note[q].s);
  // beats against the true grid
  int good = 0;
  for (int q = 0; q < full.nBeats; q++) {
    double ph = fmod(full.beat[q], BEAT);
    if (ph < 0.09 || ph > BEAT - 0.03) good++;
  }
  printf("  beats on the true grid (within 90 ms): %d / %d\n", good, full.nBeats);

  // ---- saved and read back
  FILE* f = fopen("out/test.wsc", "wb");
  bool ok = full.save(f);
  long sz = ftell(f);
  fclose(f);
  static score::Score back;
  back.alloc();
  f = fopen("out/test.wsc", "rb");
  ok = ok && back.load(f, full.key, full.size);
  fclose(f);
  ok = ok && back.nFrames == full.nFrames && back.nBeats == full.nBeats && back.nNotes == full.nNotes &&
       !memcmp(back.frame, full.frame, sizeof(score::Frame) * full.nFrames) && !memcmp(back.note, full.note, sizeof(score::Note) * full.nNotes) &&
       !memcmp(back.beat, full.beat, sizeof(float) * full.nBeats);
  FILE* f2 = fopen("out/test.wsc", "rb");
  static score::Score wrong;
  wrong.alloc();
  bool rejects = !wrong.load(f2, full.key ^ 1, full.size);
  fclose(f2);
  printf("FILE: %ld bytes, read back %s, another song's key %s\n", sz, ok ? "IDENTICAL" : "DIFFERENT!", rejects ? "refused" : "ACCEPTED!");
  if (!ok || !rejects) return 1;

  // ---- the world, drawn from the score as the song plays; the live analysis beside it (as the player's)
  worldBegin();
  battery::simSet(3.95f, false);
  battery::update();
  static Analyzer live;
  live.begin(SR / 3.0f);
  int liveAt = 0;
  auto liveTo = [&](double T) {
    int upto = (int)(T * SR);
    static int16_t buf[512];
    while (liveAt + 768 <= upto) {
      for (int i = 0; i < 256; i++) {
        int s = liveAt + 3 * i;
        buf[2 * i] = (int16_t)((pcm[2 * s] + pcm[2 * s + 2] + pcm[2 * s + 4]) / 3);
        buf[2 * i + 1] = (int16_t)((pcm[2 * s + 1] + pcm[2 * s + 3] + pcm[2 * s + 5]) / 3);
      }
      live.push(buf, 256);
      liveAt += 768;
    }
  };
  WorldInfo w;
  w.labels = false;
  w.title = "World Test (Club Mix)";
  w.artist = "Error Blue";
  w.duration = (float)LEN * 1.03f;
  w.playing = true;
  w.clockValid = true;
  w.hour = 13;
  w.min = 42;
  // plan it once, then the scenes are the planned moments
  worldSetScore(&back);
  { AudioFrame a0; worldDraw(w, a0, 0, 0, 0.05f); }
  float mt[16];
  int mk[16];
  int nm = worldMoments(mt, mk, 16);
  static const char* const MK[] = {"DROP", "BREAK", "CLIMAX"};
  for (int q = 0; q < nm; q++) printf("MOMENT %s at %.2f s (bar %.1f)\n", MK[mk[q]], mt[q], mt[q] / (4 * BEAT));
  for (float x = 0; x < LEN; x += 2) printf("%s%s", x == 0 ? "SHOTS: " : " ", worldShotName(x));
  printf("\n");
  struct Scene { char name[24]; double from; int n; bool partial; };
  Scene scenes[16];
  int ns = 0;
  scenes[ns++] = {"w01_intro", 0.3, 40, false};
  int drops = 0;
  for (int q = 0; q < nm; q++) {
    if (mk[q] == 1) { snprintf(scenes[ns].name, 24, "w%02d_break", ns + 1); scenes[ns].from = mt[q] + 1.5; scenes[ns].n = 40; scenes[ns].partial = false; ns++; continue; }
    snprintf(scenes[ns].name, 24, "w%02d_dive%d", ns + 1, drops);
    scenes[ns].from = mt[q] - 2.6; scenes[ns].n = 64; scenes[ns].partial = false; ns++;
    snprintf(scenes[ns].name, 24, "w%02d_%s%d", ns + 1, mk[q] == 2 ? "run" : "fly", drops);
    scenes[ns].from = mt[q] + 1.2; scenes[ns].n = 70; scenes[ns].partial = false; ns++;
    drops++;
  }
  scenes[ns++] = {"w90_outro", LEN - 5.5, 40, false};
  scenes[ns++] = {"w95_scanning", 9.0, 40, true};
  static score::Score part;  // a score still filling: what the scanner (5x as fast) has by then
  part.alloc();
  double worst = 0, total = 0;
  int drawn = 0;
  float t = 0;
  for (int si = 0; si < ns; si++) {
    const Scene& s = scenes[si];
    const score::Score* use = &back;
    if (s.partial) { part.reset(0, back.key, back.size, (float)LEN * 1.03f); use = &part; }
    worldSetScore(use);
    live.reset();
    live.begin(SR / 3.0f);
    liveAt = (int)(fmax(0, s.from - 3) * SR);
    liveAt -= liveAt % 3;
    for (int k = -20; k < s.n; k++) {
      double T = s.from + k / 20.0;
      if (s.partial) {
        float scanned = (float)fmin(LEN, 5 * T + 4);
        int nf = (int)(scanned * score::FPS);
        memcpy(part.frame, back.frame, sizeof(score::Frame) * nf);
        part.nFrames = nf;
        int nb = back.beatsUpTo(scanned);
        memcpy(part.beat, back.beat, sizeof(float) * nb);
        part.nBeats = nb;
        int nn = 0;
        for (int q = 0; q < back.nNotes; q++) if (back.note[q].t1 <= scanned) part.note[nn++] = back.note[q];
        part.nNotes = nn;
        part.bpm = back.bpm;
        part.scanned = scanned;
      }
      liveTo(fmax(0, T));
      AudioFrame a = live.f;
      a.live = true;
      w.elapsed = (float)T;
      t += 0.05f;
      auto r0 = Clk::now();
      worldDraw(w, a, (float)T, t, 0.05f);
      double rt = secs(r0);
      if (k < 0) continue;
      worst = fmax(worst, rt);
      total += rt;
      drawn++;
      char p[64];
      snprintf(p, sizeof p, "out/%s_%03d.pbm", s.name, k);
      savePbm(p);
      if (k == s.n / 2) printf("%s T=%.1f %s: %d buildings, %d machines, %d satellites, %.2f ms\n", s.name, T, worldShotName((float)T),
                               worldBuildings(), worldMachines(), worldSatellites(), rt * 1000);
    }
  }
  printf("DRAW: %d frames, %.0f us average, %.0f us worst (PC)\n", drawn, total / drawn * 1e6, worst * 1e6);
  free(pcm);
  return 0;
}
