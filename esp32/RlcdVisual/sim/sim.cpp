// Plays a made-up song (kick, snare, hats, bass, chords, arpeggio) through VISUAL.EXE's analysis and draws every mode
// on a PC: out/mNN_FFF.pbm frames, turned into GIFs and a contact sheet by build.sh. Also checks gfx::pack().
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../analysis.h"
#include "../fx.h"
#include "../battery.h"
#include "../gfx.h"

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

static void packRef(uint8_t* out, bool paper) {  // the straightforward version from RLCD-CLOCK
  memset(out, 0, gfx::PACKED);
  for (int y = 0; y < gfx::H; y++) {
    const int iy = gfx::H - 1 - y, by = iy >> 2, ly = iy & 3;
    for (int x = 0; x < gfx::W; x++)
      if (gfx::get(x, y) != paper) out[(x >> 1) * (gfx::H / 4) + by] |= 1 << (7 - ((ly << 1) | (x & 1)));
  }
}

int main() {
  // pack check
  static uint8_t p1[gfx::PACKED], p2[gfx::PACKED];
  for (int i = 0; i < (int)sizeof gfx::fb; i++) gfx::fb[i] = (uint8_t)(rand() & 0xFF);
  for (int paper = 0; paper < 2; paper++) {
    gfx::pack(p1, paper); packRef(p2, paper);
    if (memcmp(p1, p2, gfx::PACKED)) { printf("PACK MISMATCH paper=%d\n", paper); return 1; }
  }
  printf("pack ok\n");

  Analyzer an;
  an.begin(SR);
  feed(an, 2.0);
  const float fps = 20, dt = 1 / fps;
  float t = 0;
  char path[64];
  battery::simSet(3.86f, false);
  battery::begin(4);
  for (int m = 0; m < FX_COUNT; m++) {
    if (m == 6) battery::simSet(4.05f, true), battery::update();
    for (int i = 0; i < (m == FX_WATERFALL ? 170 : 30); i++) { feed(an, dt); t += dt; fxDraw(m, an.f, t, dt); }  // warm up
    for (int i = 0; i < 40; i++) {
      feed(an, dt); t += dt;
      fxDraw(m, an.f, t, dt);
      if (i < 12) {
        HudInfo h; h.mode = m; h.autoOn = true; h.level = an.f.level;
        hudDraw(h);
      } else {
        batteryDraw(m);
      }
      snprintf(path, sizeof path, "out/m%02d_%03d.pbm", m, i);
      savePbm(path);
    }
    printf("%-10s beats=%u bpm=%.0f level=%.2f bass=%.2f mid=%.2f hi=%.2f\n", fxName(m), an.f.beats, an.f.bpm, an.f.level,
           an.f.bass, an.f.mid, an.f.treble);
  }
  return 0;
}
