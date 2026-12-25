// The microphone on the XIAO ESP32S3 Sense's top board (PDM: clock GPIO42, data GPIO41). It runs only while a signed-in page
// asks to hear ({t:"ear", on}), and the orange light is on then. 16 kHz mono, evened out in loudness, mu-law: 16 KB a second.
#include "app.h"
#include <ESP_I2S.h>
namespace mic {
static const int RATE = 16000, RING = 32768, BLOCK = 320;      // the ring holds two seconds
static I2SClass i2s;
static uint8_t* ring = nullptr;
static volatile uint32_t head = 0, tail = 0;       // written by the task here, read by the net task
static volatile int level = 0;
static volatile bool want = false, live = false, bad = false;
static uint16_t seq = 0;

static uint8_t ulaw(int v) {
  int s = v < 0 ? 0x80 : 0;
  v = min(v < 0 ? -v : v, 32635) + 132;
  int e = 7;
  for (int m = 0x4000; e > 0 && !(v & m); m >>= 1) e--;
  return ~(s | e << 4 | ((v >> (e + 3)) & 15));
}
static void task(void*) {
  static int16_t b[BLOCK];
  float dc = 0, gain = 8, peak = 0;
  for (;;) {
    if (!want) {
      if (live) { i2s.end(); live = false; led(); }
      delay(20);
      continue;
    }
    if (!live) {
      i2s.setPinsPdmRx(42, 41);
      if (!i2s.begin(I2S_MODE_PDM_RX, RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) { bad = true; want = false; Serial.println("MIC: not found"); continue; }
      live = true; bad = false; dc = 0; gain = 8; peak = 0; head = tail = 0;
      led();
      for (int i = 0; i < 10; i++) i2s.readBytes((char*)b, sizeof b);          // it clicks when it starts
    }
    int n = i2s.readBytes((char*)b, sizeof b) / 2;
    if (n <= 0) { delay(5); continue; }
    float top = 0, sum = 0;
    for (int i = 0; i < n; i++) {
      dc += (b[i] - dc) * 0.002f;
      float v = b[i] - dc, a = fabsf(v);
      if (a > top) top = a;
      sum += v * v;
      v *= gain;
      uint32_t h = head;
      if (h - tail < (uint32_t)RING) { ring[h % RING] = ulaw((int)constrain(v, -32000.0f, 32000.0f)); head = h + 1; }      // (a slow link loses sound, it doesn't pile up)
    }
    level = (int)min(65535.0f, level * 0.8f + sqrtf(sum / n) * 0.2f);
    peak = max(top, peak * 0.985f);                // louder when it's quiet, at once softer when somebody shouts
    float g = constrain(14000.0f / max(peak, 1.0f), 1.0f, 24.0f);
    gain += (g - gain) * (g < gain ? 0.5f : 0.03f);
  }
}
void on() {
  if (want) return;
  if (!ring) ring = (uint8_t*)heap_caps_malloc(RING, MALLOC_CAP_SPIRAM);
  if (!ring) return;
  static bool made = xTaskCreatePinnedToCore(task, "mic", 4096, nullptr, 5, nullptr, 1) == pdPASS;
  want = made;
}
void off() { want = false; }
bool isOn() { return want || live; }
bool works() { return !bad; }
// the next quarter of a second: "OCOA", number, loudness (before it was evened out), then the sound. 0 = not yet
size_t next(uint8_t* out) {
  if (!live || head - tail < (uint32_t)PART) return 0;
  uint32_t t = tail;
  memcpy(out, "OCOA", 4);
  out[4] = seq; out[5] = seq >> 8; out[6] = level; out[7] = level >> 8;
  seq++;
  for (int i = 0; i < PART; i++) out[8 + i] = ring[(t + i) % RING];
  tail = t + PART;
  return 8 + PART;
}
}
