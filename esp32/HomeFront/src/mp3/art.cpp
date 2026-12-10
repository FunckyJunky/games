// (HOME FRONT: the MP3 app is only on the RLCD board; the other boards build nothing from here)
#if defined(HF_RLCD) && HF_RLCD
// MP3.EXE: the song's cover picture. See art.h.
#include "art.h"
#include <Arduino.h>
#include <stdio.h>
#include <string.h>
#include "esp32s3/rom/tjpgd.h"   // the JPEG decoder in the chip's ROM
#include "player.h"

namespace art {

struct Req { uint32_t changes; int index; uint32_t off, len; uint8_t type; };
static QueueHandle_t q = nullptr;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static uint8_t* bufs[2] = {nullptr, nullptr};    // the shown one and the one being made
static int shown = -1;                           // which of bufs holds the cover of song `shownKey`
static uint32_t shownKey = 0, lastAsked = 0;

// ---- tjpgd: the JPEG straight from the file, into a grey picture (scaled while decoding)
struct Job {
  FILE* f;
  uint32_t left;                                 // bytes of the JPEG still to read
  uint8_t* g;                                    // grey, gw x gh
  int gw, gh;
};
static UINT jRead(JDEC* jd, BYTE* buf, UINT len) {
  Job* j = (Job*)jd->device;
  if (len > j->left) len = j->left;
  if (buf) len = fread(buf, 1, len, j->f);
  else fseek(j->f, len, SEEK_CUR);
  j->left -= len;
  return len;
}
static UINT jWrite(JDEC* jd, void* bitmap, JRECT* r) {
  Job* j = (Job*)jd->device;
  const uint8_t* p = (const uint8_t*)bitmap;     // RGB888
  for (int y = r->top; y <= r->bottom; y++)
    for (int x = r->left; x <= r->right; x++, p += 3)
      if (x < j->gw && y < j->gh) j->g[y * j->gw + x] = (uint8_t)((p[0] * 77 + p[1] * 150 + p[2] * 29) >> 8);
  return 1;
}

// the cover of r -> out (ART_N x ART_N); false = none
static bool make(const Req& r, uint8_t* out) {
  if (r.type != 1 || r.len < 64 || r.len > 4 * 1024 * 1024) return false;
  char path[300], full[310];
  if (!player::path(r.index, path, sizeof path)) return false;
  snprintf(full, sizeof full, "/sdcard%s", path);
  FILE* f = fopen(full, "rb");
  if (!f) return false;
  bool ok = false;
  static uint8_t* work = nullptr;                // tjpgd's work area (3100 bytes for the ROM's)
  if (!work) work = (uint8_t*)heap_caps_malloc(4096, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);   // (once a song: PSRAM is fine)
  if (!work) work = (uint8_t*)heap_caps_malloc(4096, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  Job j = {f, r.len, nullptr, 0, 0};
  JDEC jd;
  if (work && fseek(f, r.off, SEEK_SET) == 0 && jd_prepare(&jd, jRead, work, 4096, &j) == JDR_OK && jd.width && jd.height) {
    int sc = 0;                                  // decode at 1/2, 1/4 or 1/8 while that is still >= ART_N
    while (sc < 3 && (int)((jd.width < jd.height ? jd.width : jd.height) >> (sc + 1)) >= ART_N) sc++;
    j.gw = (jd.width + (1 << sc) - 1) >> sc;
    j.gh = (jd.height + (1 << sc) - 1) >> sc;
    j.g = (uint8_t*)ps_malloc((size_t)j.gw * j.gh);
    if (j.g) {
      memset(j.g, 128, (size_t)j.gw * j.gh);
      uint32_t t0 = millis();
      JRESULT jr = jd_decomp(&jd, jWrite, sc);
      if (jr == JDR_OK) {
        // the middle square, shrunk to ART_N x ART_N (each pixel the mean of its area)
        int side = j.gw < j.gh ? j.gw : j.gh, ox = (j.gw - side) / 2, oy = (j.gh - side) / 2;
        int hist[256] = {0};
        for (int y = 0; y < ART_N; y++)
          for (int x = 0; x < ART_N; x++) {
            int x0 = ox + x * side / ART_N, x1 = ox + (x + 1) * side / ART_N, y0 = oy + y * side / ART_N, y1 = oy + (y + 1) * side / ART_N;
            if (x1 <= x0) x1 = x0 + 1;
            if (y1 <= y0) y1 = y0 + 1;
            uint32_t sum = 0, cnt = 0;
            for (int yy = y0; yy < y1; yy++) for (int xx = x0; xx < x1; xx++) { sum += j.g[yy * j.gw + xx]; cnt++; }
            uint8_t v = (uint8_t)(sum / cnt);
            out[y * ART_N + x] = v;
            hist[v]++;
          }
        // its levels stretched (2 % .. 98 %): a dull cover still reads in black and white
        int lo = 0, hi = 255, acc = 0, n = ART_N * ART_N;
        while (lo < 255 && (acc += hist[lo]) < n / 50) lo++;
        acc = 0;
        while (hi > 0 && (acc += hist[hi]) < n / 50) hi--;
        if (hi - lo > 16)
          for (int i = 0; i < n; i++) { int v = (out[i] - lo) * 255 / (hi - lo); out[i] = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); }
        ok = true;
        Serial.printf("ART: %dx%d JPEG at 1/%d in %u ms\n", jd.width, jd.height, 1 << sc, (unsigned)(millis() - t0));
      } else Serial.printf("ART: JPEG not readable (%d)\n", (int)jr);
      free(j.g);
    }
  } else Serial.println("ART: not a JPEG this decoder reads (progressive?)");
  fclose(f);
  return ok;
}

static void task(void*) {
  Req r;
  for (;;) {
    if (xQueueReceive(q, &r, portMAX_DELAY) != pdTRUE) continue;
    Req nx;                                      // only the newest request counts
    while (xQueueReceive(q, &nx, 0) == pdTRUE) r = nx;
    int slot = shown == 0 ? 1 : 0;
    bool ok = make(r, bufs[slot]);
    portENTER_CRITICAL(&mux);
    shownKey = r.changes;
    shown = ok ? slot : -1;
    portEXIT_CRITICAL(&mux);
  }
}

void begin() {
  bufs[0] = (uint8_t*)ps_malloc(ART_N * ART_N);
  bufs[1] = (uint8_t*)ps_malloc(ART_N * ART_N);
  q = xQueueCreate(4, sizeof(Req));
  if (bufs[0] && bufs[1] && q) xTaskCreatePinnedToCore(task, "art", 6144, nullptr, 1, nullptr, 0);
}

void want(uint32_t changes, int index, uint32_t off, uint32_t len, uint8_t type) {
  if (!q || changes == lastAsked) return;
  lastAsked = changes;
  Req r = {changes, index, off, len, type};
  xQueueSend(q, &r, 0);
}

bool get(uint32_t changes, const uint8_t*& px) {
  portENTER_CRITICAL(&mux);
  bool ok = shown >= 0 && shownKey == changes;
  px = ok ? bufs[shown] : nullptr;
  portEXIT_CRITICAL(&mux);
  return ok;
}

}  // namespace art

#endif  // HF_RLCD
