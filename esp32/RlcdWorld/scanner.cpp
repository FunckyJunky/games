#include "scanner.h"
#include <Arduino.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "MP3DecoderHelix.h"
#include "player.h"

namespace scanner {

static score::Score A, B;
static score::Score* cur = &A;  // the song playing (the world reads it)
static score::Score* bg = &B;   // a song read ahead
static SemaphoreHandle_t lease = nullptr;
static volatile int want = -1;
static volatile float wantGuess = 0;
static volatile bool allMode = false;
static volatile int nScores = 0;
static volatile int what = 0;          // 0 idle, 1 this song, 2 the next song, 3 the card
static volatile int allDone = 0, allTotal = 0;
static volatile float progress = 0;    // of what it is doing, 0..1
static uint32_t doneAt = 0;
static score::Scan scan;
static score::Score* into = nullptr;
static bool scanBegun = false;

static void onPcm(MP3FrameInfo& info, short* pcm, size_t len, void*) {
  if (!into || info.nChans <= 0) return;
  if (!scanBegun) { scan.begin(into, info.samprate); scanBegun = true; }
  scan.pcm(pcm, (int)(len / info.nChans), info.nChans);
}
static libhelix::MP3DecoderHelix dec(onPcm);

static void fileOf(uint32_t key, char* out, int n) { snprintf(out, n, "/sdcard/WORLD/%08X.WSC", (unsigned)key); }
static bool keyFor(int idx, uint32_t& key, uint32_t& size, char* full, int n) {
  char p[256];
  if (!player::path(idx, p, sizeof p)) return false;
  size = player::fileSize(idx);
  if (!size) return false;
  key = score::keyOf(p, size);
  snprintf(full, n, "/sdcard%s", p);
  return true;
}
static bool hasFile(int idx) {
  uint32_t k, sz;
  char full[300], f[48];
  if (!keyFor(idx, k, sz, full, sizeof full)) return true;  // (nothing to scan)
  fileOf(k, f, sizeof f);
  struct stat st;
  return stat(f, &st) == 0;
}
static int countScores() {
  DIR* d = opendir("/sdcard/WORLD");
  if (!d) return 0;
  int n = 0;
  while (struct dirent* e = readdir(d)) if (strstr(e->d_name, ".WSC") || strstr(e->d_name, ".wsc")) n++;
  closedir(d);
  return n;
}
static bool loadInto(score::Score* s, int idx) {
  uint32_t k, sz;
  char full[300], f[48];
  if (!keyFor(idx, k, sz, full, sizeof full)) return false;
  fileOf(k, f, sizeof f);
  FILE* fh = fopen(f, "rb");
  if (!fh) return false;
  s->reset(idx, k, sz, 0);
  static char vb[4096];
  setvbuf(fh, vb, _IOFBF, sizeof vb);
  bool ok = s->load(fh, k, sz);
  fclose(fh);
  if (!ok) { s->reset(-1, 0, 0, 0); remove(f); }  // damaged or old: it is scanned again
  return ok;
}
static void save(const score::Score* s) {
  char f[48];
  fileOf(s->key, f, sizeof f);
  mkdir("/sdcard/WORLD", 0777);
  FILE* fh = fopen(f, "wb");
  if (!fh) return;
  static char vb[4096];
  setvbuf(fh, vb, _IOFBF, sizeof vb);
  bool ok = s->save(fh);
  ok = fclose(fh) == 0 && ok;
  if (!ok) remove(f);
  else nScores = countScores();
}

// should the scan of `s` stop? (the song changed: what plays comes first)
static bool interrupted(score::Score* s, bool current) {
  if (current) return want != s->song;
  return want >= 0 && cur->song != want;
}

// reads song idx into s from its start; current: s is the song playing (reset and finish under the lease)
static bool scanInto(score::Score* s, int idx, bool current) {
  uint32_t k, sz;
  char full[300];
  if (!keyFor(idx, k, sz, full, sizeof full)) return false;
  if (current) {
    xSemaphoreTake(lease, portMAX_DELAY);
    s->reset(idx, k, sz, wantGuess);
    xSemaphoreGive(lease);
  } else {
    s->reset(idx, k, sz, 0);
  }
  FILE* fh = fopen(full, "rb");
  if (!fh) { s->failed = true; return false; }
  // past the ID3 tag (its pictures could look like sound to the decoder)
  uint8_t h[10];
  long start = 0;
  if (fread(h, 1, 10, fh) == 10 && !memcmp(h, "ID3", 3)) {
    start = 10 + ((h[6] & 0x7F) << 21 | (h[7] & 0x7F) << 14 | (h[8] & 0x7F) << 7 | (h[9] & 0x7F)) + ((h[5] & 0x10) ? 10 : 0);
  }
  fseek(fh, start, SEEK_SET);
  into = s;
  scanBegun = false;
  dec.begin();
  static uint8_t buf[4096];
  bool stop = false;
  uint32_t lastYield = millis();
  while (!stop) {
    size_t n = fread(buf, 1, sizeof buf, fh);
    if (n == 0) break;
    dec.write(buf, n);
    progress = sz ? (float)ftell(fh) / sz : 0;
    if (scan.seconds() >= score::MAX_SEC) break;
    stop = interrupted(s, current);
    // a breath for the other tasks (and the watchdog) now and then
    if (millis() - lastYield > 25) { vTaskDelay(1); lastYield = millis(); }
  }
  if (!stop) dec.flush();
  dec.end();
  into = nullptr;
  fclose(fh);
  if (stop || !scanBegun) {
    if (!scanBegun) s->failed = true;
    return false;
  }
  if (current) xSemaphoreTake(lease, portMAX_DELAY);
  scan.finish();
  if (current) xSemaphoreGive(lease);
  save(s);
  Serial.printf("SCAN: %s: %.1f s, %d beats (%.0f BPM), %d notes\n", full, s->duration, s->nBeats, s->bpm, s->nNotes);
  return true;
}

static void swapIn() {
  xSemaphoreTake(lease, portMAX_DELAY);
  score::Score* t = cur;
  cur = bg;
  bg = t;
  xSemaphoreGive(lease);
}

static void task(void*) {
  nScores = countScores();
  int allPos = 0;
  for (;;) {
    int w = want;
    if (w >= 0 && cur->song != w) {  // a new song: its score from what was read ahead, from the card, or scan it now
      if (bg->song == w && bg->done) { swapIn(); doneAt = millis(); continue; }
      if (loadInto(bg, w)) { swapIn(); doneAt = millis(); continue; }
      what = 1;
      if (scanInto(cur, w, true)) doneAt = millis();
      what = 0;
      continue;
    }
    if (w >= 0 && cur->song == w && !cur->done && !cur->failed) {  // (its scan was cut short): again
      what = 1;
      if (scanInto(cur, w, true)) doneAt = millis();
      what = 0;
      continue;
    }
    int nx = player::peekNext();
    if (nx >= 0 && nx != w && !(bg->song == nx && (bg->done || bg->failed))) {
      if (!hasFile(nx)) {
        what = 2;
        if (!scanInto(bg, nx, false) && !interrupted(bg, false)) { bg->song = nx; bg->failed = true; }  // (not again)
        what = 0;
        continue;
      }
      if (bg->song != nx) {
        if (!loadInto(bg, nx)) { bg->reset(nx, 0, 0, 0); bg->failed = true; }
        continue;
      }
    }
    if (allMode) {
      int total = player::count();
      allTotal = total;
      while (allPos < total && hasFile(allPos)) allPos++;
      allDone = allPos;
      if (allPos >= total) { allMode = false; allPos = 0; Serial.println("SCAN ALL: done"); continue; }
      what = 3;
      int idx = allPos;
      if (scanInto(bg, idx, false) || !interrupted(bg, false)) allPos++;  // (a song that cannot be read is skipped)
      what = 0;
      continue;
    }
    vTaskDelay(pdMS_TO_TICKS(150));
  }
}

void begin() {
  A.alloc();
  B.alloc();
  lease = xSemaphoreCreateMutex();
  xTaskCreatePinnedToCore(task, "scanner", 12288, nullptr, 1, nullptr, 0);
}
void songChanged(int index, float guess) {
  wantGuess = guess;
  want = index;
}
const score::Score* lock() {
  if (!lease) return nullptr;
  xSemaphoreTake(lease, portMAX_DELAY);
  return cur->song >= 0 && cur->song == want ? cur : nullptr;
}
void unlock() {
  if (lease) xSemaphoreGive(lease);
}
void scanAll(bool on) { allMode = on; }
bool scanningAll() { return allMode; }
int scores() { return nScores; }
void status(char* out, int n) {
  int p = (int)(progress * 100);
  if (what == 1) snprintf(out, n, "SCANNING THIS SONG %d%%", p);
  else if (what == 2) snprintf(out, n, "PLANNING THE NEXT SONG %d%%", p);
  else if (what == 3) snprintf(out, n, "SCANNING THE CARD %d/%d", allDone + 1, allTotal);
  else if (doneAt && millis() - doneAt < 4000) snprintf(out, n, "WORLD PLANNED");
  else if (n) out[0] = 0;
}
void forget() {
  DIR* d = opendir("/sdcard/WORLD");
  if (!d) return;
  char p[300];
  while (struct dirent* e = readdir(d)) {
    if (!strstr(e->d_name, ".WSC") && !strstr(e->d_name, ".wsc")) continue;
    snprintf(p, sizeof p, "/sdcard/WORLD/%s", e->d_name);
    remove(p);
  }
  closedir(d);
  nScores = 0;
}

}  // namespace scanner
