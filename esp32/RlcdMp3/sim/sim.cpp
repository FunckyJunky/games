// Plays a made-up song through the analysis and draws every MP3.EXE view on a PC, with a made-up song and clock:
// out/sNN_FFF.pbm frames -> GIFs, out/preview.gif (for error.blue/rlcd), out/sheet.png (build.sh).
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../analysis.h"
#include "../views.h"
#include "../gfx.h"
#include "../battery.h"
#include "../menu.h"

static const float SR = 14700;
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
  fwrite(gfx::fb, 1, sizeof gfx::fb, f);
  fclose(f);
}

int main() {
  Analyzer an;
  an.begin(SR);
  feed(an, 2.0);
  const float fps = 20, dt = 1 / fps;
  float t = 0;
  char path[64];
  Song s;
  s.title = "Neon Rivers Run Backwards";
  s.artist = "Static Orchard";
  s.album = "Paper Satellites";
  s.file = "Static Orchard - Neon Rivers Run Backwards.mp3";
  s.duration = 214; s.playing = true; s.index = 2; s.total = 40; s.kbps = 320; s.rate = 44100; s.vol = 70;
  s.changes = 1; s.card = "40 SONGS";
  Clock c;
  c.valid = true; c.hour = 23; c.min = 58; c.sec = 40; c.year = 2026; c.mon = 12; c.mday = 10; c.wday = 4;
  battery::simSet(3.86f, false);
  battery::begin(4);
  const int WARM = 20, FR = 60;
  for (int v = 0; v < V_COUNT; v++) {
    for (int i = 0; i < WARM + FR; i++) {
      float p = i < WARM ? 0.05f : 0.05f + 0.9f * (i - WARM) / (FR - 1);
      s.elapsed = p * s.duration;
      float ct = 40 + (i - WARM) * dt * 6;    // the clock runs 6x so the minute changes while we film
      if (ct < 40) ct = 40;
      c.sec = (int)ct % 60; c.min = 58 + (int)ct / 60; c.ms = (int)(fmodf(ct, 1.0f) * 1000);
      c.hour = 23; if (c.min >= 60) { c.min -= 60; c.hour = 0; }
      feed(an, dt); t += dt;
      viewDraw(v, s, c, an.f, t, dt);
      if (i >= WARM) {
        snprintf(path, sizeof path, "out/s%02d_%03d.pbm", v, i - WARM);
        savePbm(path);
      }
    }
    printf("%-12s ok\n", viewName(v));
  }
  // extras: paused, no card, a toast
  s.playing = false; s.paused = true; s.changes = 2; s.title = "Café Señorita"; s.artist = "Los Ñandús";
  for (int v = 0; v < V_COUNT; v++) {
    for (int i = 0; i < 10; i++) { feed(an, dt); t += dt; viewDraw(v, s, c, an.f, t, dt); }
    if (v == 0) toastDraw("VOLUME 80", 0.5f);
    snprintf(path, sizeof path, "out/x%02d_000.pbm", v);
    savePbm(path);
  }
  Song none; none.card = "NO CARD"; none.changes = 3;
  battery::simSet(4.05f, true); battery::update();
  for (int v = 0; v < V_COUNT; v++) {
    for (int i = 0; i < 10; i++) { feed(an, dt); t += dt; viewDraw(v, none, c, an.f, t, dt); }
    snprintf(path, sizeof path, "out/x%02d_000.pbm", 20 + v);
    savePbm(path);
  }
  // 1.9: the menu
  {
    MenuTile top[] = {{"VISUALIZER", "VU METERS", IC_VIS}, {"SETTINGS", "", IC_SET}, {"INFO", "", IC_INFO}};
    menuDraw("MENU", top, 3, 0, 0, 0);
    savePbm("out/x30_000.pbm");
    MenuTile set[] = {{"SHUFFLE", "OFF", IC_SHUFFLE}, {"REPEAT", "ALL", IC_REPEAT}, {"COLOURS", "LIGHT ON DARK", IC_PAPER},
                      {"SCREEN", "UPSIDE DOWN", IC_ROTATE}, {"BUTTONS", "BOOT = LEFT", IC_BUTTONS}, {"CLOCK", "24 H", IC_CLOCK},
                      {"SLEEP", "30 MIN", IC_SLEEP}};
    menuDraw("MENU > SETTINGS", set, 7, 3, 0.35f, 0);
    savePbm("out/x31_000.pbm");
    for (int i = 0; i < 10; i++) { feed(an, dt); t += dt; viewDraw(V_REEL, s, c, an.f, t, dt); }
    pickerDraw("REEL TO REEL", V_REEL, V_COUNT, 0, 0.2f);
    savePbm("out/x32_000.pbm");
    const char* lines[] = {"MP3.EXE 1.9", "", "SONGS ......... 40 ON THE CARD", "BATTERY ....... 3.86 V  58 %",
                           "WIFI .......... COM 1 (LINKED)", "LINK CODE ..... K7Q2XM", "NEXT ALARM .... 07:30 (IN 8 H)",
                           "", "BUTTONS: LEFT = BOOT, RIGHT = KEY", "  CLICK L/R ...... VOLUME - / +",
                           "  DOUBLE L/R ..... BACK / NEXT SONG", "  HOLD R ......... PLAY / PAUSE", "  HOLD L ......... MENU"};
    pageDraw("MENU > INFO", lines, 13);
    savePbm("out/x33_000.pbm");
  }
  return 0;
}
