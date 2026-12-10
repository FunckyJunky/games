// The connection to error.blue: a WebSocket to wss://error.blue/thuisfront/dev/ws?id=HF-XXXXXX
// It brings the web app's state, the text picture (HFT1) and video frames (HFV1). See src/homefront.js.
// C6 board (no PSRAM): photos, GIFs and text pictures go straight from the connection into the flash (media.h), and
// the photo / GIF frame / colour video are decoded into its one big buffer (G.big, 8-bit colour) when shown.
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <time.h>
#include <HTTPClient.h>
#include <Update.h>
#include "config.h"
#include "certs.h"
#include "hf.h"
#include "alarm.h"
#if HF_RLCD
#include "src/mp3/hfmp3.h"
#endif
extern "C" {
#if HF_C6
#include "esp32c6/rom/tjpgd.h"     // the JPEG decoder in the chip's ROM
#else
#include "esp32s3/rom/tjpgd.h"
#endif
}
#if HF_C6
#include "media.h"
#endif

Shared G;

static WiFiClientSecure tls;
static bool insecure = false;                  // the certificate check failed once: go on without it
static uint32_t nextTry = 0, backoff = 1000, lastPing = 0, lastRx = 0, saveAt = 0;
static uint8_t* msg = nullptr;                 // the message being read
static size_t msgCap = 0, msgLen = 0;
static uint8_t msgOp = 0;
static uint8_t* rawState = nullptr;            // the last state message, saved to flash a bit later
static size_t rawStateLen = 0;
#if !HF_C6
static uint8_t* pendingText = nullptr;         // an HFT1 waiting for the state that names it
static size_t pendingLen = 0;
static uint8_t* pendingPhoto = nullptr;        // an HFP1 waiting for the state that names it
static uint8_t* pendingSound = nullptr;        // an HFS1 (the alarm's sound) waiting for the state that names it
static size_t pendingSoundLen = 0;
static size_t pendingPhotoLen = 0;
static uint8_t* photoJpg = nullptr;            // the photo as it came (to put a new filter on it)
static size_t photoJpgLen = 0;
static int photoPal = -1;                      // the filter the shown photo has
static uint16_t* photoBack = nullptr;          // decode here, then swap with G.photo
static uint16_t* colorBack = nullptr;          // the same for colour video
static bool photoFull = false;                 // the photo (or the whole animation) that st.pb names is here
static uint16_t* owned[64];                    // the frames of the animation (G.anim shows them)
static int ownedN = 0;
#else
// C6: pictures in the flash. photoSlot = the region with the shown photo / GIF; one coming in goes to the other.
static RegWriter sw;                           // a picture being written as it comes in
static bool streaming = false, streamText = false;
static int photoSlot = -1, pendSlot = -1;      // R_PHOTO0 / R_PHOTO1, -1 = none
static size_t photoLen = 0, pendLen = 0;
static bool textPend = false;                  // an HFT1 in R_TEXTIN waiting for the state that names it
static size_t textPendLen = 0;
static bool photoFull = false;                 // the photo st.pb names is here
#endif
// new firmware over WiFi (error.blue says {t:"ota", ver, url, size, md5})
static char otaVer[16] = "", otaUrl[96] = "", otaMd5[40] = "", otaFailedVer[16] = "";
static size_t otaSize = 0;
static bool otaWant = false;
static uint32_t otaFailedAt = 0;

// ---------------- flash ----------------
static bool saveFile(const char* path, const uint8_t* d, size_t n) {
  File f = LittleFS.open(path, "w");
  if (!f) { Serial.printf("FS: can't write %s\n", path); return false; }
  size_t w = f.write(d, n); f.close();
  if (w != n) { Serial.printf("FS: %s didn't fit\n", path); LittleFS.remove(path); return false; }
  return true;
}
static uint8_t* loadFile(const char* path, size_t& n) {
  n = 0;
  File f = LittleFS.open(path, "r");
  if (!f) return nullptr;
  n = f.size();
  uint8_t* d = (uint8_t*)hfMalloc(n + 1);
  if (d) { f.read(d, n); d[n] = 0; }
  f.close();
  return d;
}

static const char* const APPS[] = { "", "comm", "clock", "eta", "fox", "mp3" };
static const char* const MODES[] = { "text", "video", "both", "photo", "chat" };
static const char* const ANIMS[] = { "static", "scroll", "rise", "type", "blink", "wave", "glitch", "pulse" };
static uint8_t pickIdx(const char* v, const char* const* list, int n) { for (int i = 0; i < n; i++) if (v && !strcmp(v, list[i])) return i; return 0; }

static bool parseState(const uint8_t* d, size_t n, HfState& o) {
  JsonDocument doc;
  if (deserializeJson(doc, (const char*)d, n)) return false;
  if (strcmp(doc["t"] | "", "state")) return false;
  JsonObjectConst s = doc["state"];
  if (s.isNull()) return false;
  o.rev = s["rev"] | 0;
  o.app = pickIdx(s["app"] | "", APPS, 6);
  o.screen = (s["screen"] | 1) != 0;
  o.bright = constrain((int)(s["bright"] | 80), 5, 100);
  o.scan = (s["scan"] | 0) != 0;
  o.fx = (s["fx"] | 1) != 0;
  strlcpy(o.name, s["name"] | "", sizeof(o.name));
  JsonObjectConst c = s["comm"];
  o.comm.mode = pickIdx(c["mode"] | "text", MODES, 5);
  o.comm.csize = constrain((int)(c["csize"] | 1), 1, 2);
  o.comm.cskin = constrain((int)(c["cskin"] | 1), 0, 1);
  o.comm.anim = pickIdx(c["anim"] | "static", ANIMS, 8);
  o.comm.speed = constrain((int)(c["speed"] | 5), 1, 10);
  o.comm.tpal = constrain((int)(c["tpal"] | 0), 0, 3);
  o.comm.vpal = constrain((int)(c["vpal"] | 0), 0, 4);
  o.comm.ppal = constrain((int)(c["ppal"] | NOFILTER), 0, 4);
  o.comm.motion = (c["motion"] | 0) != 0;
  o.comm.msens = constrain((int)(c["msens"] | 5), 1, 10);
  o.comm.mtime = constrain((int)(c["mtime"] | 60), 5, 3600);
  strlcpy(o.pb, c["pb"] | "", sizeof(o.pb));
  o.comm.bg = constrain((int)(c["bg"] | 0), 0, 2);
  strlcpy(o.tb, c["tb"] | "", sizeof(o.tb));
  JsonObjectConst k = s["clock"];
  o.clock.pal = constrain((int)(k["pal"] | 0), 0, 3);
  o.clock.bg = constrain((int)(k["bg"] | 0), 0, 1);
  o.clock.h24 = (k["h24"] | 1) != 0;
  o.clock.sec = constrain((int)(k["sec"] | 1), 0, 2);
  o.clock.date = (k["date"] | 1) != 0;
  strlcpy(o.ptz, k["ptz"] | "", sizeof(o.ptz));
  JsonObjectConst x = s["fox"];
  o.fox.pal = constrain((int)(x["pal"] | 0), 0, 3);
  const char* ax = x["axes"] | "";                // "+x-z+y": the sensor axis (and sign) for the screen's right, up, out
  if (strlen(ax) == 6) {
    int8_t a[3], g[3]; bool ok = true;
    for (int i = 0; i < 3; i++) {
      g[i] = ax[2 * i] == '-' ? -1 : 1; a[i] = ax[2 * i + 1] - 'x';
      if ((ax[2 * i] != '+' && ax[2 * i] != '-') || a[i] < 0 || a[i] > 2) ok = false;
    }
    if (ok && a[0] != a[1] && a[1] != a[2] && a[0] != a[2]) for (int i = 0; i < 3; i++) { o.fox.ax[i] = a[i]; o.fox.sg[i] = g[i]; }
  }
  JsonArrayConst z = x["zero"];
  if (z.size() == 6) { for (int i = 0; i < 6; i++) o.fox.zero[i] = z[i] | 0.0f; o.fox.hasZero = true; }
  o.clock.motion = (k["motion"] | 0) != 0;
  o.clock.msens = constrain((int)(k["msens"] | 5), 1, 10);
  o.clock.mtime = constrain((int)(k["mtime"] | 60), 5, 3600);
  // ALARM: clock.alarms [{on, t, d, lb, s, v, f, z, skip, k}], alstop, alzmax, alsleep, algoal, snd, amp (src/homefront.js)
  JsonArrayConst al = k["alarms"];
  o.clock.alN = 0;
  for (JsonObjectConst a : al) {
    if (o.clock.alN >= MAX_ALARMS) break;
    AlarmSet& x = o.clock.al[o.clock.alN++];
    x.on = (a["on"] | 0) != 0;
    x.t = constrain((int)(a["t"] | 420), 0, 1439);
    x.days = (uint8_t)((a["d"] | 0) & 127);
    x.snd = constrain((int)(a["s"] | 0), 0, 9);
    x.vol = constrain((int)(a["v"] | 70), 10, 100);
    x.fade = constrain((int)(a["f"] | 30), 0, 120);
    x.snooze = constrain((int)(a["z"] | 9), 1, 30);
    x.skip = a["skip"] | 0;
    x.k = a["k"] | 0;
    strlcpy(x.lb, a["lb"] | "", sizeof(x.lb));
  }
  o.clock.alStop = constrain((int)(k["alstop"] | 10), 1, 60);
  o.clock.alZmax = constrain((int)(k["alzmax"] | 3), 0, 10);
  o.clock.alSleep = (k["alsleep"] | 1) != 0;
  o.clock.alGoal = constrain((int)(k["algoal"] | 16), 8, 24);
  strlcpy(o.clock.snd, k["snd"] | "", sizeof(o.clock.snd));
  strlcpy(o.clock.amp, k["amp"] | "", sizeof(o.clock.amp));     // the song from the SD card (RLCD)
  JsonObjectConst m3 = s["mp3"];                  // MP3 (RLCD): view, volume, shuffle, repeat, paper
  o.mp3.view = constrain((int)(m3["view"] | 0), 0, 4);
  o.mp3.vol = constrain((int)(m3["vol"] | 60), 0, 100);
  o.mp3.shuf = (m3["shuf"] | 0) != 0;
  o.mp3.rep = constrain((int)(m3["rep"] | 0), 0, 2);
  o.mp3.paper = (m3["paper"] | 0) != 0;
  JsonObjectConst e = s["eta"];
  o.eta.from = e["from"] | 0;
  o.eta.to = e["to"] | 0;
  o.eta.pal = constrain((int)(e["pal"] | 0), 0, 3);
  o.eta.done = (e["done"] | 0) != 0;
  o.eta.lang = constrain((int)(e["lang"] | 0), 0, 1);
  strlcpy(o.eta.text, e["text"] | "", sizeof(o.eta.text));
  return true;
}

// ---------------- firmware over WiFi ----------------
static bool parseOta(const uint8_t* d, size_t n) {
  JsonDocument doc;
  if (deserializeJson(doc, (const char*)d, n)) return false;
  if (strcmp(doc["t"] | "", "ota")) return false;
  strlcpy(otaVer, doc["ver"] | "", sizeof(otaVer));
  strlcpy(otaUrl, doc["url"] | "", sizeof(otaUrl));
  strlcpy(otaMd5, doc["md5"] | "", sizeof(otaMd5));
  otaSize = doc["size"] | 0;
  if (!otaVer[0] || otaUrl[0] != '/' || otaSize < 100000 || !strcmp(otaVer, HF_VERSION)) return true;
  if (!strcmp(otaFailedVer, otaVer) && millis() - otaFailedAt < 3600000) return true;   // it failed: not again for an hour
  otaWant = true;
  return true;
}
class OtaSink : public Stream {                  // the download goes straight into the other app slot
 public:
  size_t total, done = 0, calls = 0;
  explicit OtaSink(size_t t) : total(t) {}
  size_t write(const uint8_t* b, size_t n) override {
    size_t w = Update.write((uint8_t*)b, n);
    done += w;
    G.otaPct = (int)(done * 100 / total);
    if ((++calls & 15) == 0) vTaskDelay(1);
    return w;
  }
  size_t write(uint8_t c) override { return write(&c, 1); }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() override {}
};
static void doOta() {
  Serial.printf("OTA: %s -> %s, %u bytes\n", HF_VERSION, otaVer, (unsigned)otaSize);
  snprintf(G.otaMsg, sizeof(G.otaMsg), "%s > %s", HF_VERSION, otaVer);
  G.otaPct = 0; G.otaAt = millis();
  linkDrop();                                    // free the memory of the other connection first
  bool ok = false;
  const char* err = "";
  {
    WiFiClientSecure c;
    if (insecure) c.setInsecure(); else c.setCACert(ROOT_CAS);
    HTTPClient http;
    http.setTimeout(20000);
    String url = String("https://") + HF_HOST + otaUrl;
    if (!http.begin(c, url)) err = "NO CONNECTION";
    else {
      int code = http.GET();
      int len = http.getSize();
      if (code != 200) { err = "THE SERVER SAID NO"; Serial.printf("OTA: HTTP %d\n", code); }
      else if (len > 0 && (size_t)len != otaSize) err = "WRONG SIZE";
      else if (!Update.begin(otaSize)) err = "NO ROOM (USB UPDATE NEEDED)";
      else {
        if (strlen(otaMd5) == 32) Update.setMD5(otaMd5);
        OtaSink sink(otaSize);
        int n = http.writeToStream(&sink);
        if (n < 0 || sink.done != otaSize) { err = "DOWNLOAD BROKE OFF"; Update.abort(); Serial.printf("OTA: got %u of %u (%d)\n", (unsigned)sink.done, (unsigned)otaSize, n); }
        else if (!Update.end()) err = "CHECK FAILED";
        else ok = true;
      }
      http.end();
    }
  }
  if (ok) {
    Serial.println("OTA: done, restarting");
    G.otaPct = 100; strlcpy(G.otaMsg, "DONE. RESTARTING...", sizeof(G.otaMsg));
    delay(1200);
    ESP.restart();
  }
  Serial.printf("OTA: failed: %s (%s)\n", err, Update.errorString());
  strlcpy(otaFailedVer, otaVer, sizeof(otaFailedVer)); otaFailedAt = millis();
  snprintf(G.otaMsg, sizeof(G.otaMsg), "FAILED: %s", err);
  G.otaPct = -2; G.otaAt = millis();
  nextTry = millis() + 1000;
}

// ---------------- JPEG -> LCD_W x LCD_H RGB565 (stretched to fit), through a filter ----------------
#if !HF_C6
struct JpgJob { const uint8_t* d; size_t n, pos; uint16_t* out; int w, h; const uint16_t* ramp; };
static UINT jpgRead(JDEC* jd, BYTE* buf, UINT len) {
  JpgJob* j = (JpgJob*)jd->device;
  if (j->pos + len > j->n) len = j->n - j->pos;
  if (buf) memcpy(buf, j->d + j->pos, len);
  j->pos += len;
  return len;
}
static UINT jpgWrite(JDEC* jd, void* bitmap, JRECT* r) {
  JpgJob* j = (JpgJob*)jd->device;
  const uint8_t* px = (const uint8_t*)bitmap;            // RGB888
  for (int y = r->top; y <= r->bottom; y++) {
    int y0 = y * LCD_H / j->h, y1 = (y + 1) * LCD_H / j->h;
    for (int x = r->left; x <= r->right; x++, px += 3) {
      uint16_t c = j->ramp ? j->ramp[(px[0] * 77 + px[1] * 150 + px[2] * 29) >> 8] : lcdColor(px[0], px[1], px[2]);
      int x0 = x * LCD_W / j->w, x1 = (x + 1) * LCD_W / j->w;
      for (int yy = y0; yy < y1 && yy < LCD_H; yy++) for (int xx = x0; xx < x1 && xx < LCD_W; xx++) j->out[yy * LCD_W + xx] = c;
    }
  }
  return 1;
}
bool jpegToPlane(const uint8_t* d, size_t n, uint16_t* out, int pal) {
  for (int i = 0; i < 50 && G.pushing == out; i++) vTaskDelay(1);   // the screen is still reading this one
  static uint8_t* work = nullptr;
  static uint16_t ramp[256];
  if (!work) work = (uint8_t*)heap_caps_malloc(4096, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!work || !out) return false;
  JpgJob j = { d, n, 0, out, 0, 0, nullptr };
  if (pal >= 0 && pal < NOFILTER) { scrPhotoRamp(pal, ramp); j.ramp = ramp; }
  JDEC jd;
  JRESULT r = jd_prepare(&jd, jpgRead, work, 4096, &j);
  if (r != JDR_OK) { Serial.printf("JPEG: can't read it (%d)\n", (int)r); return false; }
  j.w = jd.width; j.h = jd.height;
  if (!j.w || !j.h) return false;
  r = jd_decomp(&jd, jpgWrite, 0);
  if (r != JDR_OK) { Serial.printf("JPEG: broken (%d)\n", (int)r); return false; }
  return true;
}
#else
// C6: JPEG -> G.big, 8-bit (stretched to fit). A filter: the brightness (0-255), colours = the filter's 256 steps.
// No filter: a 6x7x6 colour cube (252 colours) with 4x4 ordered dithering, which at 1.4x on the AMOLED looks smooth.
// The JPEG comes from memory (the flash: photos, GIFs) or straight from the connection (colour video: src = nullptr).
static const uint8_t BAYER[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
struct BigJob { const uint8_t* d; size_t n, pos; bool stream; size_t left; int w, h; bool filt; };
static bool readExact(uint8_t* p, size_t n, uint32_t ms);
static UINT bigRead(JDEC* jd, BYTE* buf, UINT len) {
  BigJob* j = (BigJob*)jd->device;
  if (j->stream) {                               // from the connection (its frame has j->left bytes still to come)
    if (len > j->left) len = j->left;
    if (!len) return 0;
    if (buf) { if (!readExact(buf, len, 8000)) { j->left = 0; return 0; } }
    else { uint8_t tmp[64]; UINT k = len; while (k) { UINT c = k > sizeof(tmp) ? sizeof(tmp) : k; if (!readExact(tmp, c, 8000)) { j->left = 0; return 0; } k -= c; } }
    j->left -= len;
    return len;
  }
  if (j->pos + len > j->n) len = j->n - j->pos;
  if (buf) memcpy(buf, j->d + j->pos, len);
  j->pos += len;
  return len;
}
static UINT bigWrite(JDEC* jd, void* bitmap, JRECT* r) {
  BigJob* j = (BigJob*)jd->device;
  const uint8_t* px = (const uint8_t*)bitmap;            // RGB888
  uint8_t* out = G.big;
  for (int y = r->top; y <= r->bottom; y++) {
    int y0 = y * LCD_H / j->h, y1 = (y + 1) * LCD_H / j->h;
    for (int x = r->left; x <= r->right; x++, px += 3) {
      int x0 = x * LCD_W / j->w, x1 = (x + 1) * LCD_W / j->w;
      if (j->filt) {
        uint8_t v = (px[0] * 77 + px[1] * 150 + px[2] * 29) >> 8;
        for (int yy = y0; yy < y1 && yy < LCD_H; yy++) for (int xx = x0; xx < x1 && xx < LCD_W; xx++) out[yy * LCD_W + xx] = v;
      } else {
        for (int yy = y0; yy < y1 && yy < LCD_H; yy++) for (int xx = x0; xx < x1 && xx < LCD_W; xx++) {
          int d = BAYER[yy & 3][xx & 3] * 16 + 8;
          out[yy * LCD_W + xx] = (uint8_t)((px[0] * 5 + d) / 255 * 42 + (px[1] * 6 + d) / 255 * 6 + (px[2] * 5 + d) / 255);
        }
      }
    }
  }
  return 1;
}
static bool bigDecode(BigJob& j, int pal) {
  static uint8_t* work = nullptr;
  if (!work) work = (uint8_t*)heap_caps_malloc(4096, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!work || !G.big) return false;
  j.filt = pal >= 0 && pal < NOFILTER;
  JDEC jd;
  JRESULT r = jd_prepare(&jd, bigRead, work, 4096, &j);
  if (r != JDR_OK) { Serial.printf("JPEG: can't read it (%d)\n", (int)r); return false; }
  j.w = jd.width; j.h = jd.height;
  if (!j.w || !j.h) return false;
  r = jd_decomp(&jd, bigWrite, 0);
  if (r != JDR_OK) { Serial.printf("JPEG: broken (%d)\n", (int)r); return false; }
  if (j.filt) scrPhotoRamp(pal, G.planePal);
  else for (int i = 0; i < 256; i++) { int k = i < 252 ? i : 251; G.planePal[i] = lcdColor(k / 42 * 51, (k / 6 % 7) * 255 / 6, k % 6 * 51); }
  return true;
}
bool jpegToBig(const uint8_t* d, size_t n, int pal) { BigJob j = { d, n, 0, false, 0, 0, 0, false }; return bigDecode(j, pal); }
#endif

// the clock's time zone (POSIX TZ); "" = UTC. Under the lock: the screen side reads the time with it.
// Compared with the TZ that is really set, not with the last one asked for: configTime() (the internet time)
// sets TZ to UTC behind our back, and then the clock showed UTC (an hour early in Amsterdam) until the next change.
static void applyTz(const char* ptz) {
  const char* want = ptz[0] ? ptz : "UTC0";
  xSemaphoreTake(G.lock, portMAX_DELAY);
  const char* cur = getenv("TZ");
  bool same = cur && !strcmp(cur, want);
  if (!same) { setenv("TZ", want, 1); tzset(); }
  xSemaphoreGive(G.lock);
  if (same) return;
  Serial.printf("CLOCK: time zone %s\n", ptz[0] ? ptz : "UTC");
}
#if !HF_C6
// show the photo (a JPEG) with this filter; keeps the JPEG to change the filter later
static void showPhoto(const uint8_t* jpg, size_t n, int pal) {
  if (!photoBack) photoBack = (uint16_t*)ps_malloc(LCD_W * LCD_H * 2);
  if (!jpegToPlane(jpg, n, photoBack, pal)) return;
  xSemaphoreTake(G.lock, portMAX_DELAY);
  uint16_t* t = G.photo; G.photo = photoBack; photoBack = t;
  xSemaphoreGive(G.lock);
  photoPal = pal;
}
// HFA1, an animated photo: "HFA1" u16 n, u16 0, n x (u16 delay ms, u32 bytes), then the n JPEGs. -> n (0 = not one)
struct AnimFrame { const uint8_t* jpg; uint32_t len; uint16_t delay; };
static int animParse(const uint8_t* d, size_t n, AnimFrame* out) {
  if (n < 8 || memcmp(d, "HFA1", 4)) return 0;
  int cnt = d[4] | d[5] << 8;
  if (cnt < 1 || cnt > 64) return 0;
  size_t o = 8 + 6 * (size_t)cnt;
  if (o > n) return 0;
  for (int i = 0; i < cnt; i++) {
    const uint8_t* t = d + 8 + 6 * i;
    uint32_t len = t[2] | t[3] << 8 | t[4] << 16 | (uint32_t)t[5] << 24;
    if (len > n - o) return 0;
    out[i] = { d + o, len, (uint16_t)constrain((int)(t[0] | t[1] << 8), 20, 10000) };
    o += len;
  }
  return cnt;
}
// stop the animation and free its frames (the screen side may be sending one right now: wait for it)
static void animStop() {
  xSemaphoreTake(G.lock, portMAX_DELAY);
  G.animN = 0; G.animTotal = 0;
  xSemaphoreGive(G.lock);
  for (int w = 0; w < 100; w++) {
    bool busy = false;
    for (int k = 0; k < ownedN; k++) if (G.pushing == owned[k]) busy = true;
    if (!busy) break;
    vTaskDelay(1);
  }
  for (int k = 0; k < ownedN; k++) free(owned[k]);
  ownedN = 0;
}
// show photoJpg with this filter: a JPEG, or an animation (its first frame at once, then every frame decoded
// into its own picture so playing it is only choosing one; as many as fit in memory)
static void showPicture(int pal) {
  static AnimFrame fr[64];
  int n = animParse(photoJpg, photoJpgLen, fr);
  animStop();
  if (!n) { showPhoto(photoJpg, photoJpgLen, pal); return; }
  showPhoto(fr[0].jpg, fr[0].len, pal);
  photoPal = pal;
  if (n < 2) return;
  // how many frames fit (keeping 700 KB for the rest); fewer than n: every step-th frame, shown as long
  const size_t one = LCD_W * LCD_H * 2, freeNow = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
  int fit = freeNow > 700000 + one ? (int)((freeNow - 700000) / one) : 0;
  if (fit < 2) { Serial.println("PHOTO: no room for the animation, showing its first frame"); return; }
  int step = (n + fit - 1) / fit;
  static uint16_t delays[64];
  uint32_t total = 0, t0 = millis();
  for (int k = 0; k < n; k += step) {
    uint16_t* p = (uint16_t*)ps_malloc(one);
    if (!p) break;
    if (!jpegToPlane(fr[k].jpg, fr[k].len, p, pal)) { free(p); break; }
    uint32_t d = 0;
    for (int j = k; j < n && j < k + step; j++) d += fr[j].delay;
    delays[ownedN] = (uint16_t)min(d, (uint32_t)60000);
    owned[ownedN++] = p; total += delays[ownedN - 1];
    vTaskDelay(1);                               // let the rest of the network side breathe
  }
  Serial.printf("PHOTO: animation, %d of %d frames ready in %u ms, %u ms long, %u KB memory left\n", ownedN, n,
                (unsigned)(millis() - t0), (unsigned)total, (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) >> 10));
  if (ownedN < 2) return;
  xSemaphoreTake(G.lock, portMAX_DELAY);
  for (int k = 0; k < ownedN; k++) { G.anim[k] = owned[k]; G.animDelay[k] = delays[k]; }
  G.animN = ownedN; G.animTotal = total; G.animT0 = millis();
  xSemaphoreGive(G.lock);
}
#else
// C6: the photo / GIF in region "slot" becomes the shown one: its frames go to G.pf (the screen side decodes them).
// HFP1 = "HFP1" + one JPEG; HFA1 = "HFA1" u16 n, u16 0, n x (u16 delay ms, u32 bytes), then the n JPEGs.
static bool setPhoto(int slot, size_t len) {
  const uint8_t* d = regPtr(slot);
  if (!d || len < 8) return false;
  Shared::PicFrame fr[64];
  int n = 0;
  uint32_t total = 0;
  if (!memcmp(d, "HFP1", 4)) { fr[0] = { d + 4, (uint32_t)(len - 4), 0 }; n = 1; }
  else if (!memcmp(d, "HFA1", 4)) {
    int cnt = d[4] | d[5] << 8;
    size_t o = 8 + 6 * (size_t)cnt;
    if (cnt < 1 || cnt > 64 || o > len) return false;
    for (int i = 0; i < cnt; i++) {
      const uint8_t* t = d + 8 + 6 * i;
      uint32_t l = t[2] | t[3] << 8 | t[4] << 16 | (uint32_t)t[5] << 24;
      if (l > len - o) return false;
      fr[i] = { d + o, l, (uint16_t)constrain((int)(t[0] | t[1] << 8), 20, 10000) };
      total += fr[i].delay; o += l;
    }
    n = cnt;
  } else return false;
  xSemaphoreTake(G.lock, portMAX_DELAY);
  memcpy(G.pf, fr, sizeof(fr[0]) * n);
  G.pfN = n; G.pfTotal = n > 1 ? total : 0; G.pfT0 = millis(); G.pfVer++;
  G.animN = n > 1 ? n : 0;
  xSemaphoreGive(G.lock);
  photoSlot = slot; photoLen = len;
  Serial.printf("PHOTO: %s, %d frame%s, %u KB\n", n > 1 ? "animation" : "photo", n, n == 1 ? "" : "s", (unsigned)(len >> 10));
  return true;
}
// "slot len name" in a small file, so the picture is there again after a restart
static void saveSlot(const char* path, int slot, size_t len, const char* name) {
  char b[64]; int n = snprintf(b, sizeof(b), "%d %u %s", slot, (unsigned)len, name);
  saveFile(path, (const uint8_t*)b, n + 1);
}
static bool loadSlot(const char* path, int& slot, size_t& len, char* name, size_t nameMax) {
  size_t n = 0;
  uint8_t* d = loadFile(path, n);
  bool ok = false;
  if (d) {
    unsigned l = 0; int sl = -1, off = 0;
    if (sscanf((char*)d, "%d %u %n", &sl, &l, &off) >= 2 && off > 0) { slot = sl; len = l; strlcpy(name, (char*)d + off, nameMax); ok = true; }
  }
  free(d);
  return ok;
}
#endif

void linkLoadSaved() {
  size_t n;
  uint8_t* d = loadFile("/state.json", n);
  HfState st;
  if (d && parseState(d, n, st)) {
    G.st = st; G.haveState = true;
    Serial.printf("FS: last web app: %s, rev %u\n", st.app == APP_COMM ? "COMM" : st.app == APP_CLOCK ? "CLOCK" : st.app == APP_ETA ? "ETA" : "none", (unsigned)st.rev);
    applyTz(st.ptz);
#if HF_C6
    int slot = -1; size_t len = 0; char nm[24];
    if (loadSlot("/text.slot", slot, len, nm, sizeof(nm)) && slot == R_TEXTIN && !strcmp(nm, st.tb) && regPtr(R_TEXTIN))
      G.text = textDecode(regPtr(R_TEXTIN), len);
    if (st.pb[0] && loadSlot("/photo.slot", slot, len, nm, sizeof(nm)) && (slot == R_PHOTO0 || slot == R_PHOTO1) && !strcmp(nm, st.pb))
      photoFull = setPhoto(slot, len);
#else
    size_t bn = 0, tn = 0;
    uint8_t* tbn = loadFile("/text.tb", bn);
    uint8_t* tx = loadFile("/text.bin", tn);
    if (tbn && tx && !strcmp((char*)tbn, st.tb)) G.text = textDecode(tx, tn);
    free(tbn); free(tx);
    size_t pn = 0, jn = 0;
    uint8_t* pbn = loadFile("/photo.pb", pn);
    uint8_t* jpg = loadFile("/photo.jpg", jn);
    char part[24]; snprintf(part, sizeof(part), "%s*", st.pb);   // "name*" = only the first frame of an animation was saved
    if (pbn && jpg && st.pb[0] && (!strcmp((char*)pbn, st.pb) || !strcmp((char*)pbn, part))) {
      photoJpg = jpg; photoJpgLen = jn; jpg = nullptr;
      showPicture(st.comm.ppal);
      photoFull = !strcmp((char*)pbn, st.pb);    // not whole: error.blue sends it again when the board says hi
    }
    free(pbn); free(jpg);
#endif
  }
  free(d);
}

// ---------------- WebSocket ----------------
static bool readExact(uint8_t* p, size_t n, uint32_t ms = 8000) {
  uint32_t t0 = millis();
  while (n) {
    int a = tls.available();
    if (a > 0) {
      int r = tls.read(p, min((size_t)a, n));
      if (r > 0) { p += r; n -= r; t0 = millis(); continue; }
    }
    if (!tls.connected()) return false;
    if (millis() - t0 > ms) return false;
    delay(1);
  }
  return true;
}
static bool wsSend(uint8_t op, const uint8_t* d, size_t n) {
  uint8_t h[14];
  size_t hl = 2;
  h[0] = 0x80 | op;
  if (n < 126) h[1] = 0x80 | n;
  else if (n < 65536) { h[1] = 0x80 | 126; h[2] = n >> 8; h[3] = n & 255; hl = 4; }
  else { h[1] = 0x80 | 127; for (int i = 0; i < 8; i++) h[2 + i] = (uint64_t)n >> (56 - 8 * i); hl = 10; }
  uint32_t m = esp_random();
  memcpy(h + hl, &m, 4); hl += 4;
  const uint8_t* mk = h + hl - 4;
  if (tls.write(h, hl) != hl) return false;
  uint8_t buf[256];
  for (size_t o = 0; o < n; o += sizeof(buf)) {
    size_t k = min(sizeof(buf), n - o);
    for (size_t i = 0; i < k; i++) buf[i] = d[o + i] ^ mk[(o + i) & 3];
    if (tls.write(buf, k) != k) return false;
  }
  return true;
}
static bool wsText(const String& s) { return wsSend(1, (const uint8_t*)s.c_str(), s.length()); }

static void sendHi() {
  JsonDocument d;
  d["t"] = "hi"; d["id"] = G.id; d["kind"] = "esp"; d["ver"] = HF_VERSION; d["ota"] = 1; d["imu"] = G.imu ? 1 : 0;
  d["hw"] = HF_HW;                               // which board: error.blue offers only its own firmware
  d["w"] = LCD_W; d["h"] = LCD_H;                // the picture it draws: the phone makes text, photos, video this size
#if HF_C6
  d["touch"] = 1;
#endif
  d["flash"] = (int)(ESP.getFlashChipSize() >> 20);
  if (otaFailedVer[0]) d["otafail"] = otaFailedVer;
  d["name"] = prefGet("name", G.id); d["rename"] = prefGet("renamed", "0") == "1" ? 1 : 0;
  d["home"] = prefGet("home"); d["wifi"] = G.wifi; d["ip"] = G.ip; d["rssi"] = WiFi.RSSI();
  xSemaphoreTake(G.lock, portMAX_DELAY);
  d["tb"] = G.text ? G.st.tb : ""; d["rev"] = G.st.rev;
  d["spk"] = alarmHasSpeaker() ? 1 : 0;          // a speaker: error.blue sends the alarm's sound (HFS1)
  d["sb"] = alarmSoundTag();
#if HF_RLCD
  d["mp3"] = 1;                                  // the MP3 app: songs on its SD card, uploaded and managed from a phone
#endif
#if HF_C6
  d["pb"] = G.pfN && photoFull ? G.st.pb : "";
#else
  d["pb"] = G.photo && photoFull ? G.st.pb : "";
#endif
  xSemaphoreGive(G.lock);
  String s; serializeJson(d, s);
  wsText(s);
}

static bool wsOpen() {
  if (!insecure) tls.setCACert(ROOT_CAS); else tls.setInsecure();
  tls.setHandshakeTimeout(12);
  if (!tls.connect(HF_HOST, HF_PORT)) {
    char e[96] = "";
    int code = tls.lastError(e, sizeof(e));
    Serial.printf("LINK: TLS failed (%d) %s (memory free %u, biggest %u)\n", code, e, (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                  (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
    String es = e; es.toUpperCase();
    if (!insecure && (es.indexOf("X509") >= 0 || es.indexOf("VERIFY") >= 0 || es.indexOf("CERT") >= 0)) {
      insecure = true;
      Serial.println("LINK: certificate check failed, going on without it");
    }
    return false;
  }
  uint8_t key[16];
  for (int i = 0; i < 16; i += 4) { uint32_t r = esp_random(); memcpy(key + i, &r, 4); }
  static const char* B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  char k64[25]; int o = 0;
  for (int i = 0; i < 16; i += 3) {
    uint32_t v = key[i] << 16 | (i + 1 < 16 ? key[i + 1] << 8 : 0) | (i + 2 < 16 ? key[i + 2] : 0);
    k64[o++] = B64[v >> 18 & 63]; k64[o++] = B64[v >> 12 & 63];
    k64[o++] = i + 1 < 16 ? B64[v >> 6 & 63] : '='; k64[o++] = i + 2 < 16 ? B64[v & 63] : '=';
  }
  k64[o] = 0;
  String req = String("GET ") + HF_WS_PATH + "?id=" + G.id + " HTTP/1.1\r\nHost: " HF_HOST "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n" +
               "Sec-WebSocket-Key: " + k64 + "\r\nSec-WebSocket-Version: 13\r\nUser-Agent: HomeFront/" HF_VERSION "\r\n\r\n";
  tls.print(req);
  // the answer: "HTTP/1.1 101 ..." and headers up to an empty line
  String line; bool first = true, ok = false;
  uint32_t t0 = millis();
  while (millis() - t0 < 10000) {
    if (!tls.available()) { if (!tls.connected()) break; delay(2); continue; }
    char c = tls.read();
    if (c == '\r') continue;
    if (c != '\n') { if (line.length() < 200) line += c; continue; }
    if (first) { ok = line.indexOf(" 101") > 0; first = false; if (!ok) Serial.printf("LINK: server said %s\n", line.c_str()); }
    else if (!line.length()) break;
    line = "";
  }
  if (!ok) { tls.stop(); return false; }
  Serial.println("LINK: connected to error.blue");
  lastRx = lastPing = millis();
  sendHi();
  return true;
}

void linkDrop() {
  if (G.wsUp || tls.connected()) { tls.stop(); }
  G.wsUp = false;
#if HF_C6
  if (streaming) { regClose(sw); streaming = false; }
#endif
  G.foxWatch = 0;                                // error.blue tells again who watches when it says hi
}

static void handleState(const uint8_t* d, size_t n) {
  HfState st;
  if (!parseState(d, n, st)) return;
  TextPic* nt = nullptr;
#if HF_C6
  if (textPend) {
    if (st.tb[0]) {
      nt = textDecode(regPtr(R_TEXTIN), textPendLen);
      if (nt) saveSlot("/text.slot", R_TEXTIN, textPendLen, st.tb);
    }
    textPend = false;
  }
  if (pendSlot >= 0) {                           // a new photo / GIF
    if (st.pb[0] && setPhoto(pendSlot, pendLen)) { photoFull = true; saveSlot("/photo.slot", photoSlot, photoLen, st.pb); }
    pendSlot = -1;
  }                                              // (another filter: the screen side decodes again by itself)
#else
  if (pendingText) {
    if (st.tb[0]) {
      nt = textDecode(pendingText, pendingLen);
      LittleFS.remove("/text.tb");               // the name only once the picture is saved whole
      if (nt && pendingLen < 90000 && saveFile("/text.bin", pendingText, pendingLen)) saveFile("/text.tb", (const uint8_t*)st.tb, strlen(st.tb) + 1);
    }
    free(pendingText); pendingText = nullptr;
  }
  if (pendingPhoto) {                            // a new photo
    if (st.pb[0]) {
      free(photoJpg); photoJpg = pendingPhoto; photoJpgLen = pendingPhotoLen; pendingPhoto = nullptr;
      showPicture(st.comm.ppal);
      photoFull = true;
      LittleFS.remove("/photo.pb");               // the flash is small (128 KB): a big animation keeps only its first frame
      AnimFrame f0;
      if (photoJpgLen < 100000 && saveFile("/photo.jpg", photoJpg, photoJpgLen)) saveFile("/photo.pb", (const uint8_t*)st.pb, strlen(st.pb) + 1);
      else if (animParse(photoJpg, photoJpgLen, &f0) && f0.len < 100000 && saveFile("/photo.jpg", f0.jpg, f0.len)) {
        char part[24]; snprintf(part, sizeof(part), "%s*", st.pb);
        saveFile("/photo.pb", (const uint8_t*)part, strlen(part) + 1);
      }
    }
    free(pendingPhoto); pendingPhoto = nullptr;
  } else if (photoJpg && st.comm.ppal != photoPal) showPicture(st.comm.ppal);   // another filter
#endif
  if (pendingSound) {                            // the alarm's sound
    if (st.clock.snd[0]) { alarmSetSound(pendingSound, pendingSoundLen, st.clock.snd); pendingSound = nullptr; }
    free(pendingSound); pendingSound = nullptr;
  }
  applyTz(st.ptz);
  xSemaphoreTake(G.lock, portMAX_DELAY);
  G.st = st; G.haveState = true;
  TextPic* old = nullptr;
  if (nt) { old = G.text; G.text = nt; G.textAt = millis(); }
  xSemaphoreGive(G.lock);
  textFree(old);
  if (st.name[0] && prefGet("name") != st.name) prefSet("name", st.name);
  if (prefGet("renamed", "0") != "0") prefSet("renamed", "0");
  free(rawState);
  rawState = (uint8_t*)hfMalloc(n);
  if (rawState) { memcpy(rawState, d, n); rawStateLen = n; }
  saveAt = millis() + 2000;                    // to flash when it stops changing
}

// CHAT: {"t":"chat","m":{...}} one new message, {"t":"chatlog","list":[...]} the newest ones (see src/homefront.js)
static void chatPut(JsonObjectConst m, uint32_t at) {   // under the lock
  if (m.isNull()) return;
  if (G.chatN == CHAT_DEV_KEEP) { memmove(G.chat, G.chat + 1, sizeof(ChatMsg) * (CHAT_DEV_KEEP - 1)); G.chatN--; }
  ChatMsg& c = G.chat[G.chatN++];
  strlcpy(c.f, m["f"] | "", sizeof(c.f)); strlcpy(c.x, m["x"] | "", sizeof(c.x));
  c.s = (m["s"] | 0) ? 1 : 0; c.at = at;
}
static void handleChat(const uint8_t* d, size_t n) {
  JsonDocument doc;
  if (deserializeJson(doc, (const char*)d, n)) return;
  const char* t = doc["t"] | "";
  xSemaphoreTake(G.lock, portMAX_DELAY);
  if (!strcmp(t, "chat")) {
    chatPut(doc["m"], millis()); G.chatAt = millis(); G.chatScroll = 0;
    if (!(doc["m"]["s"] | 0) && !G.chatShown) G.chatUnread++;   // from a phone, while the chat isn't on: the envelope
  }
  else if (!strcmp(t, "chatlog")) {
    G.chatN = 0; G.chatScroll = 0; G.chatUnread = 0;
    JsonArrayConst a = doc["list"];
    for (JsonObjectConst m : a) chatPut(m, 0);
  }
  xSemaphoreGive(G.lock);
}
// a message typed on this screen goes to error.blue (it comes back as {"t":"chat"} like any other)
static void chatSend() {
  char text[CHAT_LEN * 2 + 4];
  xSemaphoreTake(G.lock, portMAX_DELAY);
  bool have = G.chatOutN > 0;
  if (have) { strlcpy(text, G.chatOut[0], sizeof(text)); G.chatOutN--; memmove(G.chatOut[0], G.chatOut[1], sizeof(G.chatOut[0]) * G.chatOutN); }
  xSemaphoreGive(G.lock);
  if (!have) return;
  JsonDocument d;
  d["t"] = "chat"; d["text"] = text;
  String s; serializeJson(d, s);
  wsText(s);
}

static void handleMessage() {
  if (msgOp == 1) {
    if (msgLen > 12 && !memcmp(msg, "{\"t\":\"chat", 10)) { handleChat(msg, msgLen); return; }
    if (msgLen < 64 && memmem(msg, msgLen, "\"foxgo\"", 7)) {   // {"t":"foxgo","x":..,"z":..}: a tap on a phone's FOX preview
      JsonDocument doc;
      if (!deserializeJson(doc, (const char*)msg, msgLen)) {
        xSemaphoreTake(G.lock, portMAX_DELAY);
        G.foxGoX = doc["x"] | 0.0f; G.foxGoZ = doc["z"] | 0.0f; G.foxGoNew = true;
        xSemaphoreGive(G.lock);
      }
      return;
    }
#if HF_RLCD
    if (msgLen < 1400 && !memcmp(msg, "{\"t\":\"mp3\"", 11)) {   // MP3: a phone plays / lists / deletes songs
      String r;
      if (mp3Command(msg, msgLen, r)) wsText(r);
      return;
    }
#endif
    if (msgLen < 64 && memmem(msg, msgLen, "\"alarm\"", 7)) {   // {"t":"alarm","a":"stop"|"snooze"|"test","i":n}: from a phone
      JsonDocument doc;
      if (!deserializeJson(doc, (const char*)msg, msgLen)) alarmRemote(doc["a"] | "", doc["i"] | -1);
      return;
    }
    if (msgLen < 48 && memmem(msg, msgLen, "\"watch\"", 7)) {   // {"t":"watch","fox":n}: phones watching the FOX
      JsonDocument doc;
      if (!deserializeJson(doc, (const char*)msg, msgLen)) G.foxWatch = doc["fox"] | 0;
      return;
    }
    if (!parseOta(msg, msgLen)) handleState(msg, msgLen);
    return;
  }
  if (msgOp != 2 || msgLen < 12) return;
#if HF_RLCD
  if (!memcmp(msg, "HFM1", 4)) {                 // MP3: a piece of a song from a phone, onto the SD card
    char r[160];
    if (mp3Upload(msg, msgLen, r, sizeof(r))) wsText(r);
    return;
  }
#endif
  if (!memcmp(msg, "HFS1", 4)) {                 // the alarm's sound: kept until the state names it
    free(pendingSound); pendingSound = nullptr;
    if (alarmHasSpeaker()) {
      pendingSound = (uint8_t*)ps_malloc(msgLen);
      if (pendingSound) { memcpy(pendingSound, msg, msgLen); pendingSoundLen = msgLen; }
    }
    return;
  }
#if !HF_C6                                       // (the C6 board reads video frames straight into G.big: readFrame)
  if (!memcmp(msg, "HFV1", 4)) {
    int w = msg[4] | msg[5] << 8, h = msg[6] | msg[7] << 8;
    uint32_t seq = msg[8] | msg[9] << 8 | msg[10] << 16 | (uint32_t)msg[11] << 24;
    size_t bytes = ((size_t)w * h + 1) / 2;
    if (w > 0 && h > 0 && w <= LCD_W && h <= LCD_H && 12 + bytes <= msgLen) {
      xSemaphoreTake(G.lock, portMAX_DELAY);
      if (!G.frame) G.frame = (uint8_t*)hfMalloc(LCD_W * LCD_H / 2 + 2);
      if (G.frame) { memcpy(G.frame, msg + 12, bytes); G.fw = w; G.fh = h; G.frameAt = millis(); }
      xSemaphoreGive(G.lock);
      char b[40]; snprintf(b, sizeof(b), "{\"t\":\"got\",\"s\":%u}", (unsigned)seq);
      wsText(b);
    }
  } else if (!memcmp(msg, "HFV2", 4)) {         // colour video: a JPEG
    uint32_t seq = msg[8] | msg[9] << 8 | msg[10] << 16 | (uint32_t)msg[11] << 24;
    if (!colorBack) colorBack = (uint16_t*)ps_malloc(LCD_W * LCD_H * 2);
    if (jpegToPlane(msg + 12, msgLen - 12, colorBack, NOFILTER)) {
      xSemaphoreTake(G.lock, portMAX_DELAY);
      uint16_t* t = G.color; G.color = colorBack; colorBack = t; G.colorAt = millis();
      xSemaphoreGive(G.lock);
    }
    char b[40]; snprintf(b, sizeof(b), "{\"t\":\"got\",\"s\":%u}", (unsigned)seq);
    wsText(b);
  } else if (!memcmp(msg, "HFP1", 4)) {          // a photo: a JPEG after the 4 letters
    free(pendingPhoto);
    pendingPhoto = (uint8_t*)ps_malloc(msgLen - 4);
    if (pendingPhoto) { memcpy(pendingPhoto, msg + 4, msgLen - 4); pendingPhotoLen = msgLen - 4; }
  } else if (!memcmp(msg, "HFA1", 4)) {          // an animated photo: kept whole ("HFA1" tells it apart from a JPEG);
    free(pendingPhoto);                          // it takes the read buffer itself (up to 1 MB: no copy)
    pendingPhoto = msg; pendingPhotoLen = msgLen;
    msg = nullptr; msgCap = 0; msgLen = 0;
  } else if (!memcmp(msg, "HFT1", 4)) {
    free(pendingText);
    pendingText = (uint8_t*)ps_malloc(msgLen);
    if (pendingText) { memcpy(pendingText, msg, msgLen); pendingLen = msgLen; }
  }
#endif
}

#if HF_C6
// C6: a picture message goes into the flash as it comes in (sw); other messages into memory, up to RAM_MSG
#define RAM_MSG 16384                            // (state messages are a few KB)
static void sendGot(uint32_t seq) { char b[40]; snprintf(b, sizeof(b), "{\"t\":\"got\",\"s\":%u}", (unsigned)seq); wsText(b); }
static bool streamIn(size_t n, const uint8_t* mk, size_t off, bool masked) {
  static uint8_t buf[2048];
  while (n) {
    size_t k = min(n, sizeof(buf));
    if (!readExact(buf, k, 15000)) { regClose(sw); streaming = false; return false; }
    if (masked) for (size_t i = 0; i < k; i++) buf[i] ^= mk[(off + i) & 3];
    regWrite(sw, buf, k);                        // (too big: it stays !ok, the rest is only read)
    off += k; n -= k;
  }
  return true;
}
static void streamDone() {
  regClose(sw); streaming = false;
  if (!sw.ok || sw.pos < 16) { Serial.println("LINK: a picture didn't fit in the flash"); return; }
  if (streamText) { textPend = true; textPendLen = sw.pos; }
  else { pendSlot = sw.r; pendLen = sw.pos; }
}
static bool skipIn(size_t n) {
  uint8_t b[256];
  while (n) { size_t k = min(n, sizeof(b)); if (!readExact(b, k, 15000)) return false; n -= k; }
  return true;
}
// a video frame goes into G.big: only while COMM is open (else G.big may be the FOX's), and not while it is being sent
static bool bigClaim() {
  xSemaphoreTake(G.lock, portMAX_DELAY);
  bool ok = G.big && G.haveState && G.st.app == APP_COMM && !G.bigBusy;
  if (ok) G.bigBusy = true;                      // the screen side doesn't redraw COMM meanwhile
  xSemaphoreGive(G.lock);
  if (ok) for (int i = 0; i < 200 && G.pushing == (const uint16_t*)G.big; i++) vTaskDelay(1);
  return ok;
}
static void bigDone(uint8_t use, int w, int h) {
  xSemaphoreTake(G.lock, portMAX_DELAY);
  G.bigUse = use;
  if (use == BIG_GREY) { G.frame = G.big; G.fw = w; G.fh = h; G.frameAt = millis(); }
  if (use == BIG_VIDEO) G.colorAt = millis();
  G.bigBusy = false;
  xSemaphoreGive(G.lock);
}
#endif

// read one WebSocket frame (and its continuation frames); false = connection broken
static bool readFrame() {
  uint8_t h[2];
  if (!readExact(h, 2)) return false;
  uint8_t op = h[0] & 15;
  bool fin = h[0] & 0x80, masked = h[1] & 0x80;
  uint64_t n = h[1] & 127;
  if (n == 126) { uint8_t e[2]; if (!readExact(e, 2)) return false; n = e[0] << 8 | e[1]; }
  else if (n == 127) { uint8_t e[8]; if (!readExact(e, 8)) return false; n = 0; for (int i = 0; i < 8; i++) n = n << 8 | e[i]; }
  uint8_t mk[4] = { 0, 0, 0, 0 };
  if (masked && !readExact(mk, 4)) return false;
  if (n > 2500000) return false;
  if (op >= 8) {                                 // control: close, ping, pong
    uint8_t c[126];
    if (n > sizeof(c) || !readExact(c, n)) return false;
    if (op == 8) return false;
    if (op == 9) wsSend(10, c, n);
    return true;
  }
#if HF_C6
  static bool tooBig = false;                    // the message in memory didn't fit: the rest is skipped
  if (op == 0 && streaming) {                    // more of a picture
    if (!streamIn(n, mk, 0, masked)) return false;
    if (fin) streamDone();
    return true;
  }
  if (op == 2 && n >= 4) {
    uint8_t m4[4];
    if (!readExact(m4, 4)) return false;
    for (int i = 0; i < 4; i++) m4[i] ^= mk[i];
    bool photo = !memcmp(m4, "HFP1", 4) || !memcmp(m4, "HFA1", 4), text = !memcmp(m4, "HFT1", 4);
    if (photo || text) {
      if (streaming) regClose(sw);
      int r = text ? R_TEXTIN : photoSlot == R_PHOTO0 ? R_PHOTO1 : R_PHOTO0;   // never the photo on the screen
      if (text) { textPend = false; LittleFS.remove("/text.slot"); }          // the saved text is written over now
      else pendSlot = -1;
      regOpen(sw, r);
      regWrite(sw, m4, 4);
      streaming = true; streamText = text;
      if (!streamIn(n - 4, mk, 4, masked)) return false;
      if (fin) streamDone();
      return true;
    }
    if ((!memcmp(m4, "HFV1", 4) || !memcmp(m4, "HFV2", 4)) && n >= 12) {   // a video frame: straight into G.big
      const bool grey = m4[3] == '1';
      uint8_t h8[8];
      if (!readExact(h8, 8)) return false;
      for (int i = 0; i < 8; i++) h8[i] ^= mk[i & 3];
      const int w = h8[0] | h8[1] << 8, h = h8[2] | h8[3] << 8;
      const uint32_t seq = h8[4] | h8[5] << 8 | h8[6] << 16 | (uint32_t)h8[7] << 24;
      size_t left = n - 12;
      if (fin && !masked && bigClaim()) {
        bool ok = false;
        if (grey) {                              // 4-bit grey, two pixels a byte
          size_t bytes = ((size_t)w * h + 1) / 2;
          if (w > 0 && h > 0 && w <= LCD_W && h <= LCD_H && bytes <= left) {
            if (!readExact(G.big, bytes, 15000)) { bigDone(BIG_NONE, 0, 0); return false; }
            left -= bytes; ok = true;
          }
        } else {                                 // a JPEG, decoded as it comes in
          BigJob j = { nullptr, 0, 0, true, left, 0, 0, false };
          ok = bigDecode(j, NOFILTER);
          left = j.left;                         // (the decoder may stop before the end)
        }
        bigDone(ok ? (grey ? BIG_GREY : BIG_VIDEO) : BIG_NONE, w, h);
      }
      if (left && !skipIn(left)) return false;
      sendGot(seq);                              // shown (or not wanted now): the phone may send the next one
      return true;
    }
    msgOp = op; msgLen = 0; tooBig = false;
    if (n > RAM_MSG) {                           // too big for memory
      if (!skipIn(n - 4)) return false;
      tooBig = !fin;
      Serial.printf("LINK: a %u byte message is too big, skipped\n", (unsigned)n);
      return true;
    }
    if (msgCap < n) {
      size_t cap = (n + 4095) & ~(size_t)4095;
      uint8_t* nb = (uint8_t*)realloc(msg, cap);
      if (!nb) return false;
      msg = nb; msgCap = cap;
    }
    memcpy(msg, m4, 4); msgLen = 4;
    if (!readExact(msg + 4, n - 4, 15000)) return false;
    if (masked) for (uint64_t i = 4; i < n; i++) msg[i] ^= mk[i & 3];
    msgLen = n;
    if (fin) { handleMessage(); if (msgCap > RAM_MSG) { free(msg); msg = nullptr; msgCap = 0; } }
    return true;
  }
  if (op) { msgOp = op; msgLen = 0; tooBig = false; }
  if (tooBig || msgLen + n > RAM_MSG) {
    tooBig = !fin;
    return skipIn(n);
  }
  if (msgLen + n > msgCap) {
    size_t cap = (msgLen + n + 4095) & ~(size_t)4095;
    uint8_t* nb = (uint8_t*)realloc(msg, cap);
    if (!nb) return false;
    msg = nb; msgCap = cap;
  }
#else
  if (op) { msgOp = op; msgLen = 0; }            // a new message (op 0 = more of the last one)
  if (msgLen + n > msgCap) {
    size_t cap = max((size_t)(msgLen + n), (size_t)32768);
    uint8_t* nb = (uint8_t*)ps_realloc(msg, cap);
    if (!nb) return false;
    msg = nb; msgCap = cap;
  }
#endif
  if (!readExact(msg + msgLen, n, 15000)) return false;
  if (masked) for (uint64_t i = 0; i < n; i++) msg[msgLen + i] ^= mk[i & 3];
  msgLen += n;
  if (fin) {
    handleMessage();
    if (msgCap > 262144) { free(msg); msg = nullptr; msgCap = 0; }   // don't keep a big read buffer: the memory is for pictures
  }
  return true;
}

void linkStep() {
  uint32_t now = millis();
  if (saveAt && (int32_t)(now - saveAt) > 0) {
    saveAt = 0;
    if (rawState) saveFile("/state.json", rawState, rawStateLen);
  }
  if (G.wantRelink) { G.wantRelink = false; linkDrop(); nextTry = 0; }
  if (otaWant) { otaWant = false; doOta(); return; }
  if (!G.wsUp) {
    if ((int32_t)(now - nextTry) < 0) return;
    if (time(nullptr) < 1600000000) {             // the certificate check needs the date
      xSemaphoreTake(G.lock, portMAX_DELAY);     // (it also sets TZ: the screen side must not read the time meanwhile)
      configTime(0, 0, "pool.ntp.org", "time.google.com");
      xSemaphoreGive(G.lock);
      char ptz[64];
      xSemaphoreTake(G.lock, portMAX_DELAY); strlcpy(ptz, G.st.ptz, sizeof(ptz)); xSemaphoreGive(G.lock);
      applyTz(ptz);                              // configTime() just set TZ to UTC: put the clock's time zone back
      uint32_t t0 = millis();
      while (time(nullptr) < 1600000000 && millis() - t0 < 4000) delay(50);
    }
    G.wsUp = wsOpen();
    if (!G.wsUp) { nextTry = millis() + backoff; backoff = min(backoff * 2, (uint32_t)30000); return; }
    backoff = 1000;
  }
  // read what's there
  uint32_t t0 = millis();
  while (tls.available() >= 2 && millis() - t0 < 50) {
    if (!readFrame()) { Serial.println("LINK: connection lost"); linkDrop(); nextTry = millis() + 1000; return; }
    lastRx = millis();
  }
  if (!tls.connected()) { Serial.println("LINK: closed"); linkDrop(); nextTry = millis() + 1000; return; }
  if (G.chatOutN) chatSend();
  { char ab[160]; if (alarmEvent(ab, sizeof(ab))) wsText(ab); }   // the alarm rang / snoozed / stopped
#if HF_RLCD
  { String m; if (mp3NowMsg(m)) wsText(m); }     // MP3: what plays (the phones show it)
#endif
  if (G.modeReq[0]) {                            // a side button: CHAT, or back to the photo / text ({"t":"mode"})
    char b[40];
    xSemaphoreTake(G.lock, portMAX_DELAY);
    snprintf(b, sizeof(b), "{\"t\":\"mode\",\"m\":\"%s\"}", G.modeReq); G.modeReq[0] = 0;
    xSemaphoreGive(G.lock);
    wsText(b);
  }
  if (millis() - lastPing > 15000) {
    lastPing = millis();
    char b[240], lt[8] = "", tz[64] = "";
    xSemaphoreTake(G.lock, portMAX_DELAY);       // the time as the screen shows it (and the TZ it uses), to check from afar
    time_t tt = time(nullptr); struct tm tmv;
    if (tt > 1600000000) { localtime_r(&tt, &tmv); strftime(lt, sizeof(lt), "%H:%M", &tmv); }
    const char* e = getenv("TZ"); if (e) strlcpy(tz, e, sizeof(tz));
    xSemaphoreGive(G.lock);
    snprintf(b, sizeof(b), "{\"t\":\"ping\",\"rssi\":%d,\"fps\":%d,\"heap\":%u,\"minheap\":%u,\"psram\":%u,\"anim\":%d,\"lt\":\"%s\",\"tz\":\"%s\"}", WiFi.RSSI(), G.renderFps,
             (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMinFreeHeap(), (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) >> 10), G.animN, lt, tz);
    if (!wsText(b)) { Serial.println("LINK: ping failed"); linkDrop(); nextTry = millis() + 1000; }
  }
  // FOX: while a phone watches, its pose 12 times a second (and the raw sensor, for SET UP MOTION)
  static uint32_t foxSentAt = 0;
  if (G.foxWatch > 0 && G.wsUp && millis() - foxSentAt >= 83) {
    foxSentAt = millis();
    char p[256], b[440];
    bool go = false, raw = false;
    float r[3], u[6];
    xSemaphoreTake(G.lock, portMAX_DELAY);
    if (G.haveState && G.st.app == APP_FOX && G.foxHave) { foxJson(G.foxPose, p, sizeof(p)); memcpy(r, G.foxRaw, sizeof(r)); memcpy(u, G.foxU, sizeof(u)); raw = G.foxRawOk; go = true; }
    xSemaphoreGive(G.lock);
    if (go) {
      if (raw) snprintf(b, sizeof(b), "{\"t\":\"fox\",\"p\":%s,\"r\":[%.3f,%.3f,%.3f],\"u\":[%.3f,%.3f,%.3f,%.3f,%.3f,%.3f]}", p, r[0], r[1], r[2],
                        u[0], u[1], u[2], u[3], u[4], u[5]);
      else snprintf(b, sizeof(b), "{\"t\":\"fox\",\"p\":%s}", p);
      if (!wsText(b)) { Serial.println("LINK: fox send failed"); linkDrop(); nextTry = millis() + 1000; }
    }
  }
}
