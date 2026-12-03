// C6 board: the flash regions of media.h, and text pictures that keep big pixels in the flash (screen.h).
#include "config.h"
#if HF_C6
#include <Arduino.h>
#include "esp_flash.h"
#include "esp_partition.h"
#include "spi_flash_mmap.h"
#include "esp_cache.h"
#include "media.h"
#include "hf.h"

static const uint32_t BASE[R_N] = { 0x400000, 0x500000, 0x600000, 0x700000, 0x8A0000 };
static const uint32_t SIZE[R_N] = { 0x100000, 0x100000, 0x100000, 0x1A0000, 0x1A0000 };
static const uint8_t* ptr[R_N] = {};
static spi_flash_mmap_handle_t hnd[R_N] = {};
static bool ok = false;

bool mediaOk() { return ok; }
const uint8_t* regPtr(int r) { return ok && r >= 0 && r < R_N ? ptr[r] : nullptr; }
size_t regSize(int r) { return r >= 0 && r < R_N ? SIZE[r] : 0; }

bool mediaBegin() {
  uint32_t chip = 0, end = 0;
  esp_flash_get_size(nullptr, &chip);            // what the firmware was built for (16 MB)
  esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_ANY, ESP_PARTITION_SUBTYPE_ANY, nullptr);
  for (; it; it = esp_partition_next(it)) {      // (next() lets go of the list at its end)
    const esp_partition_t* p = esp_partition_get(it);
    if (p->address + p->size > end) end = p->address + p->size;
  }
  if (chip < BASE[R_PX1] + SIZE[R_PX1] || end > BASE[0]) {
    Serial.printf("MEDIA: no room in the flash (%u KB, partitions up to %u KB): photos and big texts are off\n", (unsigned)(chip >> 10), (unsigned)(end >> 10));
    return false;
  }
  for (int r = 0; r < R_N; r++) {
    const void* p = nullptr;
    if (spi_flash_mmap(BASE[r], SIZE[r], SPI_FLASH_MMAP_DATA, &p, &hnd[r]) != ESP_OK) {
      Serial.printf("MEDIA: can't map region %d\n", r);
      for (int k = 0; k < r; k++) spi_flash_munmap(hnd[k]);
      return false;
    }
    ptr[r] = (const uint8_t*)p;
  }
  ok = true;
  Serial.printf("MEDIA: %u KB of flash for photos and texts\n", (unsigned)((BASE[R_PX1] + SIZE[R_PX1] - BASE[0]) >> 10));
  return true;
}

bool regOpen(RegWriter& w, int r) { w.r = r; w.pos = 0; w.erased = 0; w.ok = ok && r >= 0 && r < R_N; return w.ok; }
bool regWrite(RegWriter& w, const void* d, size_t n) {
  if (!w.ok) return false;
  if (w.pos + n > SIZE[w.r]) { w.ok = false; Serial.println("MEDIA: too big for its region"); return false; }
  while (w.erased < w.pos + n) {
    if (esp_flash_erase_region(nullptr, BASE[w.r] + w.erased, 0x10000) != ESP_OK) { w.ok = false; return false; }
    w.erased += 0x10000;
  }
  if (esp_flash_write(nullptr, d, BASE[w.r] + w.pos, n) != ESP_OK) { w.ok = false; return false; }
  w.pos += n;
  return true;
}
void regClose(RegWriter& w) {
  if (w.r < 0 || !ok || !w.pos) return;
  // the flash driver already drops what the cache held of a region it writes; this makes sure (read it fresh)
  size_t n = (w.pos + 63) & ~(size_t)63;
  esp_cache_msync((void*)ptr[w.r], n < SIZE[w.r] ? n : SIZE[w.r], ESP_CACHE_MSYNC_FLAG_DIR_M2C | ESP_CACHE_MSYNC_FLAG_TYPE_DATA);
}

// ---------------- text pictures ----------------
// Small ones (up to TEXT_RAM bytes of pixels) in memory; bigger ones unpacked into PX0 / PX1 (the one the shown
// text doesn't use). Only the network task decodes, so one staging buffer is enough.
#define TEXT_RAM 8000
TextPic* textDecode(const uint8_t* d, size_t len) {
  if (len < 16 || memcmp(d, "HFT1", 4)) return nullptr;
  auto u16 = [&](size_t o) { return (uint16_t)(d[o] | (d[o + 1] << 8)); };
  TextPic* t = new TextPic();
  t->w = u16(4); t->h = u16(6); t->x = (int16_t)u16(8); t->y = (int16_t)u16(10); t->n = u16(12);
  if (!t->w || !t->h || (uint32_t)t->w * t->h > 1600000) { delete t; return nullptr; }
  size_t o = 16;
  if (t->n) {
    if (o + (size_t)t->n * 8 > len) t->n = (len - o) / 8;
    const size_t skip = (size_t)t->n * 8;
    t->boxes = (uint16_t*)malloc(skip);
    if (!t->boxes) t->n = 0;
    for (int i = 0; i < t->n * 4; i++) t->boxes[i] = u16(o + i * 2);
    o += skip;
  }
  const size_t total = (size_t)t->w * t->h;
  if (total <= TEXT_RAM && (t->px = (uint8_t*)malloc(total))) {
    size_t p = 0;
    while (o < len && p < total) {
      uint8_t b = d[o++], v = b & 15;
      size_t run = (b >> 4) + 1;
      if (run == 16) run = 16 + (o < len ? d[o++] : 0);
      if (p + run > total) run = total - p;
      memset(t->px + p, v, run);
      p += run;
    }
    if (p < total) memset(t->px + p, 0, total - p);
    t->where = 0;
    return t;
  }
  const int r = G.text && G.text->where == 1 ? R_PX1 : R_PX0;   // not the one on the screen
  RegWriter w;
  if (!regOpen(w, r) || total > regSize(r)) { textFree(t); return nullptr; }
  static uint8_t buf[4096];
  size_t bn = 0, p = 0;
  uint32_t t0 = millis();
  auto put = [&](uint8_t v, size_t run) {
    while (run) {
      size_t k = min(run, sizeof(buf) - bn);
      memset(buf + bn, v, k); bn += k; run -= k;
      if (bn == sizeof(buf)) { regWrite(w, buf, bn); bn = 0; }
    }
  };
  while (o < len && p < total) {
    uint8_t b = d[o++], v = b & 15;
    size_t run = (b >> 4) + 1;
    if (run == 16) run = 16 + (o < len ? d[o++] : 0);
    if (p + run > total) run = total - p;
    put(v, run); p += run;
  }
  if (p < total) put(0, total - p);
  if (bn) regWrite(w, buf, bn);
  regClose(w);
  if (!w.ok) { textFree(t); return nullptr; }
  t->px = (uint8_t*)regPtr(r);
  t->where = r == R_PX0 ? 1 : 2;
  Serial.printf("TEXT: %ux%u to flash in %u ms\n", t->w, t->h, (unsigned)(millis() - t0));
  return t;
}
void textFree(TextPic* t) {
  if (!t) return;
  free(t->boxes);
  if (t->where == 0) free(t->px);
  delete t;
}
#endif
