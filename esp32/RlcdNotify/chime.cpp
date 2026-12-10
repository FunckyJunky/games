#include "chime.h"
#include <Arduino.h>
#include <math.h>
#include "src/ExternLib/codec_board/codec_board.h"
#include "src/ExternLib/codec_board/codec_init.h"

namespace chime {

static const int SR = 16000;
static esp_codec_dev_handle_t out = nullptr;
static const char* st = "OFF";
static volatile int vol = 60, sty = BELL;
static volatile int req = -1;        // a sound asked for (Kind), -1 none
static volatile bool ring = false;   // a call is ringing
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

enum Wave { W_BELL, W_SQUARE, W_MARIMBA, W_TICK };
struct Note { float at, f, len, amp; uint8_t wave; };
static Note notes[16];
static int nNotes = 0;
static float total = 0;  // seconds the sound lasts

static void add(float at, float f, float len, float amp, uint8_t w) {
  if (nNotes < 16) notes[nNotes++] = {at, f, len, amp, w};
  if (at + len > total) total = at + len;
}

// the notes of one sound, in the chosen style
static void compose(int kind, int style) {
  nNotes = 0;
  total = 0;
  const float C5 = 523.25f, E5 = 659.26f, G5 = 783.99f, A5 = 880.0f, C6 = 1046.5f, D6 = 1174.7f, E6 = 1318.5f,
              G6 = 1568.0f, A6 = 1760.0f, B6 = 1975.5f, C7 = 2093.0f, Cs6 = 1108.7f;
  if (kind == CLICK) { add(0, 2400, 0.02f, 0.25f, W_TICK); return; }
  if (kind == RING) {  // one round of the ring: two bursts and a pause (repeated while the call rings)
    for (int b = 0; b < 2; b++)
      for (int i = 0; i < 10; i++) {
        float at = b * 1.0f + i * 0.07f;
        if (style == RETRO) add(at, i & 1 ? G6 : E6, 0.06f, 0.30f, W_SQUARE);
        else if (style == SOFT) add(at, i & 1 ? E6 : C6, 0.12f, 0.55f, W_MARIMBA);
        else add(at, i & 1 ? B6 : E6, 0.25f, 0.45f, W_BELL);
      }
    total = 3.0f;
    return;
  }
  if (style == RETRO) {
    if (kind == MAIL) { add(0, G5, 0.07f, 0.3f, W_SQUARE); add(0.08f, C6, 0.12f, 0.3f, W_SQUARE); }
    else if (kind == CALENDAR) { for (int i = 0; i < 4; i++) add(i * 0.09f, i & 1 ? G6 : C6, 0.08f, 0.3f, W_SQUARE); }
    else { add(0, C6, 0.06f, 0.3f, W_SQUARE); add(0.06f, E6, 0.06f, 0.3f, W_SQUARE); add(0.12f, G6, 0.06f, 0.3f, W_SQUARE); add(0.18f, C7, 0.14f, 0.3f, W_SQUARE); }
  } else if (style == SOFT) {
    if (kind == MAIL) add(0, A5, 0.6f, 0.7f, W_MARIMBA);
    else if (kind == CALENDAR) { add(0, A5, 0.5f, 0.6f, W_MARIMBA); add(0.14f, Cs6, 0.5f, 0.6f, W_MARIMBA); add(0.28f, E6, 0.7f, 0.6f, W_MARIMBA); }
    else { add(0, A5, 0.5f, 0.7f, W_MARIMBA); add(0.16f, E6, 0.7f, 0.6f, W_MARIMBA); }
  } else {  // BELL
    if (kind == MAIL) { add(0, G5, 1.0f, 0.5f, W_BELL); add(0.1f, D6, 1.2f, 0.45f, W_BELL); }
    else if (kind == CALENDAR) { add(0, C6, 0.9f, 0.45f, W_BELL); add(0.13f, E6, 0.9f, 0.45f, W_BELL); add(0.26f, G6, 1.3f, 0.45f, W_BELL); }
    else { add(0, E6, 0.9f, 0.5f, W_BELL); add(0.11f, B6, 1.3f, 0.45f, W_BELL); }
  }
  (void)C5; (void)E5; (void)A6;
}

static float voice(const Note& n, float t) {
  if (t < 0 || t >= n.len) return 0;
  const float TAU = 6.2831853f;
  float att = t < 0.004f ? t / 0.004f : 1.0f, rel = n.len - t < 0.012f ? (n.len - t) / 0.012f : 1.0f;
  float e = att * rel, ph = n.f * t;
  switch (n.wave) {
    case W_BELL:
      return n.amp * e * (sinf(TAU * (ph - floorf(ph))) * expf(-t * 3.5f) +
                          0.45f * sinf(TAU * fmodf(ph * 2.76f, 1.0f)) * expf(-t * 8.0f) +
                          0.22f * sinf(TAU * fmodf(ph * 5.40f, 1.0f)) * expf(-t * 15.0f));
    case W_SQUARE: return n.amp * e * ((ph - floorf(ph)) < 0.5f ? 1.0f : -1.0f) * expf(-t * 6.0f);
    case W_MARIMBA:
      return n.amp * e * (sinf(TAU * (ph - floorf(ph))) * expf(-t * 7.0f) + 0.3f * sinf(TAU * fmodf(ph * 4.0f, 1.0f)) * expf(-t * 30.0f));
    default: return n.amp * e * ((ph - floorf(ph)) < 0.5f ? 1.0f : -1.0f) * expf(-t * 150.0f);
  }
}

static float gainOf(int v) { return v <= 0 ? 0.0f : powf(10.0f, (-40.0f + 0.4f * v) / 20.0f); }

static void speakerTask(void*) {
  static int16_t buf[256 * 2];
  for (;;) {
    int k;
    portENTER_CRITICAL(&mux);
    k = req;
    req = -1;
    portEXIT_CRITICAL(&mux);
    if (k < 0 && ring) k = RING;
    if (k < 0 || !out) { vTaskDelay(pdMS_TO_TICKS(20)); continue; }
    compose(k, sty == OFF ? BELL : sty);
    const int frames = (int)(total * SR);
    for (int i = 0; i < frames; i += 256) {
      if (k == RING && !ring) break;  // answered / declined
      if (k != RING && req >= 0) break;  // a newer sound
      const float g = gainOf(vol) * 32000.0f;
      for (int j = 0; j < 256; j++) {
        float t = (i + j) / (float)SR, v = 0;
        for (int q = 0; q < nNotes; q++) v += voice(notes[q], t - notes[q].at);
        v *= g;
        int s = v > 32767 ? 32767 : (v < -32767 ? -32767 : (int)v);
        buf[2 * j] = buf[2 * j + 1] = (int16_t)s;
      }
      esp_codec_dev_write(out, buf, sizeof buf);
    }
    memset(buf, 0, sizeof buf);
    for (int z = 0; z < 6; z++) esp_codec_dev_write(out, buf, sizeof buf);  // a little silence after it
  }
}

bool begin() {
  set_codec_board_type("S3_RLCD_4_2");
  codec_init_cfg_t cfg = {};
  cfg.in_mode = CODEC_I2S_MODE_TDM;
  cfg.out_mode = CODEC_I2S_MODE_TDM;
  cfg.in_use_tdm = false;
  cfg.reuse_dev = false;
  if (init_codec(&cfg) != 0) { st = "NO CODEC (I2C)"; return false; }
  out = get_playback_handle();
  esp_codec_dev_sample_info_t fs = {};
  fs.channel = 2;
  fs.bits_per_sample = 16;
  fs.sample_rate = SR;
  if (!out || esp_codec_dev_open(out, &fs) != ESP_CODEC_DEV_OK) { st = "OPEN FAILED"; out = nullptr; return false; }
  esp_codec_dev_set_out_vol(out, 100);
  esp_codec_dev_set_out_mute(out, false);
  st = "READY";
  xTaskCreatePinnedToCore(speakerTask, "chime", 4096, nullptr, 4, nullptr, 1);
  return true;
}

void setVolume(int v) { vol = v < 0 ? 0 : (v > 100 ? 100 : v); }
int volume() { return vol; }
void setStyle(int s) { sty = s < 0 || s >= STYLES ? BELL : s; }
int style() { return sty; }
const char* styleName(int s) {
  static const char* const N[] = {"OFF", "BELL", "RETRO", "SOFT"};
  return s >= 0 && s < STYLES ? N[s] : "?";
}

void play(Kind k) {
  if (k == RING) { ring = true; return; }
  if (sty == OFF && k != TEST) return;
  portENTER_CRITICAL(&mux);
  req = k;
  portEXIT_CRITICAL(&mux);
}

void stopRing() { ring = false; }
bool ringing() { return ring; }
const char* state() { return st; }

}  // namespace chime
