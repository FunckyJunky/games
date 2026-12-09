// VOYAGE.EXE: the speaker. A ring of 16 kHz samples in PSRAM, filled by the network task (feed), played by a task of
// its own into the codec (two channels, the same sample in both).
#include <Arduino.h>
#include "audio.h"
#include "src/ExternLib/codec_board/codec_board.h"
#include "src/ExternLib/codec_board/codec_init.h"

namespace audio {

static const int RATE = 16000;
static const uint32_t RN = RATE * 40;          // 40 s of room
static esp_codec_dev_handle_t out = nullptr, in = nullptr;
static const char* st = "NOT STARTED";         // how the speaker stands (SYSTEM, RADIO, INFO)
static volatile int32_t gainQ = 32768;         // the volume, in software (Q15): the codec stays at full
static int16_t* ring = nullptr;
static volatile uint32_t wr = 0, rd = 0;       // samples written / played (they only grow)
static volatile int v = 60;
static volatile bool on = false, busy = false;
static volatile uint32_t lastAt = 0;
static int pred = 0, idx = 0;                  // (the line being decoded)
static volatile uint32_t lines = 0;            // lines whose voice came

static const int16_t STEP[89] = {
  7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130,
  143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282,
  1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630,
  9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
static const int8_t IDX[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};

static inline int16_t nib(int n) {
  int st = STEP[idx], d = st >> 3;
  if (n & 1) d += st >> 2;
  if (n & 2) d += st >> 1;
  if (n & 4) d += st;
  pred += (n & 8) ? -d : d;
  if (pred > 32767) pred = 32767; else if (pred < -32768) pred = -32768;
  idx += IDX[n];
  if (idx < 0) idx = 0; else if (idx > 88) idx = 88;
  return (int16_t)pred;
}

static void task(void*) {
  static int16_t buf[256 * 2];
  uint32_t idleAt = 0;
  bool idle = true;
  for (;;) {
    uint32_t have = wr - rd;
    if (!have) {
      if (busy && millis() - lastAt > 400) { busy = false; idleAt = millis(); }
      if (!busy && !idle && millis() - idleAt > 1500) idle = true;
      vTaskDelay(pdMS_TO_TICKS(10));                 // (the I2S sends silence by itself meanwhile: auto clear)
      continue;
    }
    if (idle) {                                      // (a little silence first: the DMA's old tail out, the line whole)
      idle = false;
      memset(buf, 0, sizeof buf);
      for (int i = 0; i < 4; i++) esp_codec_dev_write(out, buf, sizeof buf);
    }
    busy = true;
    uint32_t n = have < 256 ? have : 256;
    int32_t g = gainQ;
    for (uint32_t i = 0; i < n; i++) {
      int32_t s = ((int32_t)ring[(rd + i) % RN] * g) >> 15;
      buf[2 * i] = buf[2 * i + 1] = (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
    }
    rd += n;
    lastAt = millis();
    esp_codec_dev_write(out, buf, n * 4);
  }
}

// the volume: 0 off, 100 full (0 dB), each 20 down 6 dB (20: -24 dB)
static int32_t gainOf(int vol) { return vol <= 0 ? 0 : (int32_t)(32768.f * powf(10.f, (-30.f + 0.3f * (vol > 100 ? 100 : vol)) / 20.f)); }

bool begin(int vol) {
  v = vol < 0 ? 0 : vol > 100 ? 100 : vol;
  gainQ = gainOf(v);
  // as Waveshare's 07_Audio_Test for this board: the codec board's I2S in TDM, then playback (ES8311) and recording
  // (ES7210) both opened at 16 kHz, 2 channels, 16 bits; the codec at full volume, the amplifier (GPIO 46) on
  set_codec_board_type("S3_RLCD_4_2");
  codec_init_cfg_t cfg = {};
  cfg.in_mode = CODEC_I2S_MODE_TDM;
  cfg.out_mode = CODEC_I2S_MODE_TDM;
  cfg.in_use_tdm = false;
  cfg.reuse_dev = false;
  if (init_codec(&cfg) != 0) { st = "NO CODEC (I2C)"; Serial.println("AUDIO: no codec"); return false; }
  out = get_playback_handle();
  in = get_record_handle();
  if (!out) { st = "NO PLAYBACK"; Serial.println("AUDIO: no playback"); return false; }
  esp_codec_dev_sample_info_t fs = {};
  fs.sample_rate = RATE;
  fs.channel = 2;
  fs.bits_per_sample = 16;
  int e = esp_codec_dev_open(out, &fs);
  if (in) esp_codec_dev_open(in, &fs);               // (as the example: the shared I2S's both sides set up alike)
  if (e != ESP_CODEC_DEV_OK) { st = "OPEN FAILED"; Serial.printf("AUDIO: open failed %d\n", e); return false; }
  esp_codec_dev_set_out_vol(out, 100);
  esp_codec_dev_set_out_mute(out, false);
  ring = (int16_t*)ps_malloc(RN * sizeof(int16_t));
  if (!ring) { st = "NO MEMORY"; Serial.println("AUDIO: no memory"); return false; }
  on = true;
  st = "READY";
  xTaskCreatePinnedToCore(task, "audio", 4096, nullptr, 3, nullptr, 1);
  Serial.printf("AUDIO: speaker ready, volume %d\n", (int)v);
  return true;
}

const char* status() { return st; }
void chime() { beep(660, 110); silence(60); beep(990, 160); }   // (switched on: it can be heard)
void silence(int ms) {
  if (!on) return;
  uint32_t n = (uint32_t)RATE * ms / 1000, w = wr;
  if (wr - rd + n > RN) return;
  for (uint32_t i = 0; i < n; i++) ring[(w + i) % RN] = 0;
  wr = w + n;
}

bool ok() { return on; }
int vol() { return v; }
bool playing() { return busy; }

void setVol(int vol) {
  v = vol < 0 ? 0 : vol > 100 ? 100 : vol;
  gainQ = gainOf(v);
  if (!on) return;
  if (!v) rd = wr;                                   // (off: what is still to come goes)
}

static uint16_t u16(const uint8_t* p) { return (uint16_t)(p[0] | p[1] << 8); }

void feed(const uint8_t* d, size_t n) {
  if (!on || n < 24 || memcmp(d, "LVA1", 4)) return;
  uint16_t rate = u16(d + 10), cnt = u16(d + 20);
  if (rate != RATE || n < 24 + (size_t)(cnt + 1) / 2 || !v) return;
  if (wr - rd + cnt > RN) return;                      // (far behind: this goes)
  pred = (int16_t)u16(d + 16); idx = d[18] > 88 ? 88 : d[18];
  const uint8_t* p = d + 24;
  uint32_t w = wr;
  for (uint32_t i = 0; i < cnt; i++) {
    int b = p[i >> 1];
    ring[(w + i) % RN] = nib((i & 1) ? b >> 4 : b & 15);
  }
  lastAt = millis();
  wr = w + cnt;
  if (u16(d + 6) == 0) lines++;
}
uint32_t heard() { return lines; }

void beep(int hz, int ms) {
  if (!on || !v) return;
  uint32_t n = (uint32_t)RATE * ms / 1000, w = wr;
  if (wr - rd + n > RN) return;
  for (uint32_t i = 0; i < n; i++) {
    float env = i < 160 ? i / 160.f : (n - i < 400 ? (n - i) / 400.f : 1.f);
    ring[(w + i) % RN] = (int16_t)(sinf(6.2831853f * hz * i / RATE) * 22000 * env);
  }
  wr = w + n;
}

}  // namespace audio
