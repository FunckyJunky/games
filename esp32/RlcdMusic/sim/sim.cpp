// Plays a made-up song (kick, snare, hats, bass, chords, arpeggio) through the analysis and draws every MUSIC.EXE scene
// on a PC with a made-up track whose progress runs fast: out/sNN_FFF.pbm frames -> GIFs and a contact sheet (build.sh).
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../analysis.h"
#include "../scenes.h"
#include "../font.h"
#include "../gfx.h"
#include "../battery.h"

static const float SR = 16000;
static double tAudio = 0;
static uint32_t noiseState = 12345;
static float noise() { noiseState = noiseState * 1664525u + 1013904223u; return ((noiseState >> 9) & 0xFFFF) / 32768.0f - 1.0f; }

static float song(double t) {
  const double bpm = 124, beat = 60.0 / bpm;
  double b = fmod(t, beat), bar = fmod(t, beat * 4), e8 = fmod(t, beat / 2), s16 = fmod(t, beat / 4);
  int beatNo = (int)(t / beat) % 4, step16 = (int)(t / (beat / 4)) % 16;
  float v = 0;
  // kick: falling sine
  float kf = 45 + 90 * expf((float)-b * 30);
  static double kph = 0;
  kph += 2 * M_PI * kf / SR;
  v += 9000 * sinf((float)kph) * expf((float)-b * 7);
  // snare on 2 and 4
  if (beatNo == 1 || beatNo == 3) v += (3000 * noise() + 1500 * sinf((float)(2 * M_PI * 190 * b))) * expf((float)-b * 18);
  // hats on the off-beats
  static float hp = 0;
  float n = noise(), hat = n - hp;
  hp = n;
  if (b >= beat / 2) v += 1800 * hat * expf((float)-e8 * 60);
  // bass line
  const float bassNotes[4] = {55, 55, 65.4f, 49};
  float bf = bassNotes[(int)(t / (beat * 4)) % 4];
  float bph = (float)fmod(t * bf, 1.0);
  v += 2600 * (2 * bph - 1) * (0.6f + 0.4f * expf((float)-e8 * 8));
  // chords
  float trem = 0.7f + 0.3f * sinf((float)(t * 2 * M_PI * 0.5));
  v += 700 * trem * (sinf((float)(2 * M_PI * 220 * t)) + sinf((float)(2 * M_PI * 261.6 * t)) + sinf((float)(2 * M_PI * 329.6 * t)));
  // arpeggio
  const float arp[4] = {880, 1046.5f, 1318.5f, 1760};
  float af = arp[step16 % 4] * ((step16 / 8) ? 1.0f : 0.75f);
  v += 1100 * (sinf((float)(2 * M_PI * af * t)) > 0 ? 1 : -1) * expf((float)-s16 * 25);
  (void)bar;
  return v;
}

static void feed(Analyzer& an, double seconds) {
  int n = (int)(seconds * SR);
  static int16_t buf[512];
  while (n > 0) {
    int k = n < 256 ? n : 256;
    for (int i = 0; i < k; i++) {
      float v = song(tAudio) + 60 * noise();
      tAudio += 1.0 / SR;
      float a = fmaxf(-32767, fminf(32767, v)), b = fmaxf(-32767, fminf(32767, v * 0.72f + 80 * noise()));
      buf[2 * i] = (int16_t)a;
      buf[2 * i + 1] = (int16_t)b;
    }
    an.push(buf, k);
    n -= k;
  }
}

static void savePbm(const char* path) {
  FILE* f = fopen(path, "wb");
  fprintf(f, "P4\n%d %d\n", gfx::W, gfx::H);
  fwrite(gfx::fb, 1, sizeof gfx::fb, f);  // P4: 1 = black; we invert when converting
  fclose(f);
}


int main(int argc, char** argv) {
  Analyzer an;
  an.begin(SR);
  feed(an, 2.0);
  const float fps = 20, dt = 1 / fps;
  float t = 0;
  char path[64];
  Track tr;
  strcpy(tr.title, argc > 1 ? argv[1] : "Neon Rivers Run Backwards");
  strcpy(tr.artist, "Static Orchard");
  strcpy(tr.album, "Paper Satellites (Deluxe)");
  strcpy(tr.app, "Music");
  tr.duration = 214; tr.playing = true; tr.link = 2; tr.changes = 1;
  const int WARM = 40, FR = 60;
  battery::simSet(3.86f, false);
  battery::begin(4);
  for (int s = 0; s < SC_COUNT; s++) {
    if (s == 12) battery::simSet(4.03f, true), battery::update();
    for (int i = 0; i < WARM + FR; i++) {
      // the song runs from 5 % to 95 % while we film it, so the progress effects show
      float p = i < WARM ? 0.05f : 0.05f + 0.9f * (i - WARM) / (FR - 1);
      tr.elapsed = p * tr.duration;
      feed(an, dt); t += dt;
      sceneDraw(s, an.f, tr, t, dt);
      if (i >= WARM && i < WARM + 10) {
        HudInfo h; h.scene = s; h.autoOn = true; h.level = an.f.level; h.link = 2;
        hudDraw(h);
      } else {
        batteryDraw(s);
      }
      if (i >= WARM) {
        snprintf(path, sizeof path, "out/s%02d_%03d.pbm", s, i - WARM);
        savePbm(path);
      }
    }
    printf("%-12s ok\n", sceneName(s));
  }
  // extras: a long title, a Cyrillic one, the toast, no phone yet
  const char* titles[] = {"Everything I Wanted To Tell You About The Summer Of Ninety-Nine (Extended Mix)", "Тримай мене міцно", "Café Señorita"};
  for (int k = 0; k < 3; k++) {
    strcpy(tr.title, titles[k]);
    for (int i = 0; i < 30; i++) { feed(an, dt); t += dt; sceneDraw(k == 1 ? SC_WORDART : SC_NOW, an.f, tr, t, dt); }
    toastDraw(tr, 1.0f);
    batteryDraw(k == 1 ? SC_WORDART : SC_NOW);
    snprintf(path, sizeof path, "out/x%02d_000.pbm", k);
    savePbm(path);
  }
  // the leaves over a whole minute, to see them pile up
  strcpy(tr.title, "Neon Rivers Run Backwards");
  for (int i = 0; i < 1200; i++) { tr.elapsed = 0.6f * tr.duration * i / 1200; feed(an, dt); t += dt; sceneDraw(SC_LEAVES, an.f, tr, t, dt); }
  savePbm("out/x04_000.pbm");
  for (int i = 0; i < 400; i++) { tr.elapsed = tr.duration * (0.6f + 0.4f * i / 400); feed(an, dt); t += dt; sceneDraw(SC_LEAVES, an.f, tr, t, dt); }
  savePbm("out/x05_000.pbm");
  Track none;
  for (int i = 0; i < 30; i++) { feed(an, dt); t += dt; sceneDraw(SC_NOW, an.f, none, t, dt); }
  savePbm("out/x03_000.pbm");
  return 0;
}
