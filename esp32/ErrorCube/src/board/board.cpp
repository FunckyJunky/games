// board.cpp: see board.h. Pins in core/config.h.
#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <SD_MMC.h>
#include <SD.h>
#include <SPI.h>
#include <FFat.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <dirent.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <esp_mac.h>
#include <esp_core_dump.h>
#include <esp_vfs_fat.h>
#include <driver/sdmmc_host.h>
#include <sdmmc_cmd.h>
#include "Arduino_GFX_Library.h"
#define XPOWERS_CHIP_AXP2101
#include "XPowersLib.h"
#include "TouchDrvCSTXXX.hpp"
#include "SensorQMI8658.hpp"
#include "SensorPCF85063.hpp"
#include "../ui/ui.h"
#include "board.h"
#include "sound.h"
#include "esp32s3/rom/tjpgd.h"
#include "../net/net.h"

Cfg cfg;
SysState S;
uint32_t msNow() { return millis(); }

static Arduino_DataBus* bus = nullptr;
static Arduino_CO5300* gfx = nullptr;
static XPowersPMU pmu;
static TouchDrvCST92xx touch;
static SensorQMI8658 qmi;
static SensorPCF85063 rtc;
static uint16_t* shadow = nullptr;     // what the panel shows now (after turning)
static uint16_t* phys = nullptr;       // fb turned for cfg.rot
static bool forceFull = true;
static int rotNow = 0, autoRot = 0;
static bool sdSpi = false;
static SPIClass sdSpiBus(HSPI);                         // the SD card in SPI mode (when SD mode can't read it)

// ------------------------------------------------------------------ settings in flash
// Kept in NVS ("cube"/"cfg"), and as a file too: C:\cube.cfg and, with a TF card, A:\ERRORCUBE\cube.cfg (the
// settings and the saved WiFi networks). A reinstall that erases the flash, or an older firmware after an update
// went back, finds them there.
static Preferences prefs;
static uint32_t cfgDirtyAt = 0;
static bool cfgFromNvs = false;
// settings from this, an older or a newer firmware: fields are only ever added at the end, so the part both
// know keeps its value; newer settings start at their default
static bool cfgFromBytes(const uint8_t* b, size_t n) {
  if (n < 8) return false;
  Cfg c;
  memcpy(&c, b, n < sizeof(Cfg) ? n : sizeof(Cfg));
  if ((c.magic & 0xFFFF0000u) != 0xC0BE0000u) return false;
  cfg = c; cfg.magic = Cfg().magic;
  return true;
}
// Each firmware has its own settings (ERROR-BIOS loads them one after the other): ERROR-CUBE in NVS "cube"/"cfg"
// and cube.cfg, as always; NEWS-CUBE in "cfg_news" and news.cfg, PICO-CUBE "cfg_pico" + pico.cfg, and so on. The
// first time, a firmware starts from ERROR-CUBE's (brightness, volume, clock...). The WiFi is shared (NVS "wifi").
static bool cfgMain() { return !strcmp(FW_ID, "error"); }
static const char* cfgKey() { return cfgMain() ? "cfg" : "cfg_" FW_ID; }
static const char* cfgFileC() { return cfgMain() ? "/c/cube.cfg" : "/c/" FW_ID ".cfg"; }
static const char* cfgFileSd() { return cfgMain() ? "/sd/ERRORCUBE/cube.cfg" : "/sd/ERRORCUBE/" FW_ID ".cfg"; }
static bool cfgGet(const char* key) {
  size_t n = prefs.getBytesLength(key);
  bool ok = false;
  if (n >= 8 && n < 8192) {
    uint8_t* b = (uint8_t*)malloc(n);
    if (b && prefs.getBytes(key, b, n) == n) ok = cfgFromBytes(b, n);
    free(b);
  }
  return ok;
}
void cfgSave();
// NEWS-CUBE turns ERROR-DOS's look off (its newsDefaults()); settings it saved (before 1.3.3 they were shared)
// get this firmware's look back
static void cfgOwnLook() {
#ifndef NEWS_CUBE
  if (!cfg.newsSetup) return;
  Cfg d;
  cfg.tapWake = d.tapWake; memcpy(cfg.btnAct, d.btnAct, sizeof(cfg.btnAct)); cfg.btnDouble = d.btnDouble;
  cfg.glow = d.glow; cfg.scan = d.scan; cfg.glitch = d.glitch; cfg.boot = d.boot; cfg.crt = d.crt; cfg.aod = d.aod;
  cfg.intro = d.intro; cfg.holo = d.holo; cfg.lens = d.lens; cfg.fringe = d.fringe; cfg.anim = d.anim;
  cfg.parallax = d.parallax; memcpy(cfg.wallPic, d.wallPic, sizeof(cfg.wallPic)); cfg.clicks = d.clicks;
  cfg.chatBeep = d.chatBeep; cfg.online = d.online; cfg.link = d.link; cfg.updAsk = d.updAsk; cfg.autoUpd = d.autoUpd;
  cfg.newsSetup = 0;
  cfgSave();
#endif
}
static void cfgLoad() {
  prefs.begin("cube", false);
  cfgFromNvs = cfgGet(cfgKey());
  if (!cfgFromNvs && !cfgMain() && cfgGet("cfg")) { cfgFromNvs = true; cfgSave(); }   // ERROR-CUBE's, as a start
  if (cfgFromNvs) cfgOwnLook();
}
static uint32_t crc32(const uint8_t* p, size_t n) {
  uint32_t c = 0xFFFFFFFFu;
  while (n--) { c ^= *p++; for (int k = 0; k < 8; k++) c = c & 1 ? (c >> 1) ^ 0xEDB88320u : c >> 1; }
  return ~c;
}
size_t netSavedGet(uint8_t* out, size_t max);        // net.cpp: the saved WiFi networks, as bytes
void netSavedSet(const uint8_t* in, size_t n);
struct CfgFile { char magic[4]; uint32_t ver, cfgLen, wifiLen, crc; };
static void cfgWriteFile(const char* path, const uint8_t* b, size_t n) {
  char tmp[64]; snprintf(tmp, sizeof(tmp), "%s.new", path);
  FILE* f = fopen(tmp, "wb");
  if (!f) return;
  bool ok = fwrite(b, 1, n, f) == n;
  fclose(f);
  if (ok) { remove(path); rename(tmp, path); } else remove(tmp);
}
static void cfgBackup() {
  uint8_t wifi[1024];
  size_t wn = netSavedGet(wifi, sizeof(wifi));
  size_t n = sizeof(CfgFile) + sizeof(Cfg) + wn;
  uint8_t* b = (uint8_t*)malloc(n);
  if (!b) return;
  CfgFile h = {{'E', 'C', 'F', 'G'}, 1, sizeof(Cfg), (uint32_t)wn, 0};
  memcpy(b + sizeof(h), &cfg, sizeof(Cfg));
  memcpy(b + sizeof(h) + sizeof(Cfg), wifi, wn);
  h.crc = crc32(b + sizeof(h), sizeof(Cfg) + wn);
  memcpy(b, &h, sizeof(h));
  cfgWriteFile(cfgFileC(), b, n);
  if (S.sd) { mkdir("/sd/ERRORCUBE", 0777); cfgWriteFile(cfgFileSd(), b, n); }
  free(b);
}
static bool cfgRestore(const char* path) {
  FILE* f = fopen(path, "rb");
  if (!f) return false;
  fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
  uint8_t* b = n > (long)sizeof(CfgFile) && n < 16384 ? (uint8_t*)malloc(n) : nullptr;
  bool ok = b && fread(b, 1, n, f) == (size_t)n;
  fclose(f);
  CfgFile h;
  if (ok) { memcpy(&h, b, sizeof(h)); ok = !memcmp(h.magic, "ECFG", 4) && sizeof(h) + h.cfgLen + h.wifiLen == (size_t)n && crc32(b + sizeof(h), h.cfgLen + h.wifiLen) == h.crc; }
  if (ok) ok = cfgFromBytes(b + sizeof(h), h.cfgLen);
  if (ok) { netSavedSet(b + sizeof(h) + h.cfgLen, h.wifiLen); cfgOwnLook(); prefs.putBytes(cfgKey(), &cfg, sizeof(cfg)); }
  free(b);
  return ok;
}
void cfgSave() { cfgDirtyAt = millis() | 1; }
static void cfgFlush(bool now = false) {
  if (cfgDirtyAt && (now || millis() - cfgDirtyAt > 600)) {
    prefs.putBytes(cfgKey(), &cfg, sizeof(cfg));
    cfgDirtyAt = 0;
    cfgBackup();
  }
}
void cfgFlushNow() { cfgFlush(true); }
void netForgetAll();
void cfgReset() { prefs.remove(cfgKey()); remove(cfgFileC()); remove(cfgFileSd()); netForgetAll(); cfg = Cfg(); cfgSave(); }

// ------------------------------------------------------------------ time
static void applyTz() {
  static int last = -1;
  if (last == cfg.tzIdx) return;
  last = cfg.tzIdx;
  setenv("TZ", TIMEZONES[cfg.tzIdx % N_TZ].posix, 1);
  tzset();
}
bool sysLocalTime(struct tm& t) {
  applyTz();
  time_t now = time(nullptr);
  if (now < 1704067200) return false;          // before 2024: never set
  localtime_r(&now, &t);
  return true;
}
void boardSetRtcFromSystem() {
  if (!S.rtc) return;
  time_t now = time(nullptr);
  struct tm u; gmtime_r(&now, &u);
  rtc.setDateTime(RTC_DateTime(u));
}
void sysSetTime(int y, int mo, int d, int h, int mi, int s) {
  applyTz();
  struct tm t = {}; t.tm_year = y - 1900; t.tm_mon = mo - 1; t.tm_mday = d; t.tm_hour = h; t.tm_min = mi; t.tm_sec = s; t.tm_isdst = -1;
  time_t e = mktime(&t);
  struct timeval tv = {e, 0};
  settimeofday(&tv, nullptr);
  boardSetRtcFromSystem();
}
static void rtcToSystem() {
  RTC_DateTime d = rtc.getDateTime();
  if (d.getYear() < 2024 || d.getYear() > 2099) return;
  struct tm u = {}; u.tm_year = d.getYear() - 1900; u.tm_mon = d.getMonth() - 1; u.tm_mday = d.getDay();
  u.tm_hour = d.getHour(); u.tm_min = d.getMinute(); u.tm_sec = d.getSecond();
  // the RTC keeps UTC: turn it into seconds without the time zone
  setenv("TZ", "UTC0", 1); tzset();
  time_t e = mktime(&u);
  struct timeval tv = {e, 0};
  settimeofday(&tv, nullptr);
  setenv("TZ", TIMEZONES[cfg.tzIdx % N_TZ].posix, 1); tzset();
}

// ------------------------------------------------------------------ small things
uint32_t freeHeap() { return heap_caps_get_free_size(MALLOC_CAP_INTERNAL); }
uint32_t freePsram() { return heap_caps_get_free_size(MALLOC_CAP_SPIRAM); }
uint32_t uptimeSecs() { return (uint32_t)(esp_timer_get_time() / 1000000ULL); }
const char* resetReason() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "POWER ON";
    case ESP_RST_SW: return "RESTART";
    case ESP_RST_PANIC: return "CRASH";
    case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return "WATCHDOG";
    case ESP_RST_BROWNOUT: return "LOW POWER";
    case ESP_RST_DEEPSLEEP: return "DEEP SLEEP";
    case ESP_RST_USB: return "USB";
    default: return "OTHER";
  }
}
void sysChargeCurrent(int ma) {
  if (!S.pmu) return;
  uint8_t v = ma <= 100 ? XPOWERS_AXP2101_CHG_CUR_100MA : ma <= 200 ? XPOWERS_AXP2101_CHG_CUR_200MA : ma <= 300 ? XPOWERS_AXP2101_CHG_CUR_300MA
            : ma <= 400 ? XPOWERS_AXP2101_CHG_CUR_400MA : ma <= 500 ? XPOWERS_AXP2101_CHG_CUR_500MA : ma <= 700 ? XPOWERS_AXP2101_CHG_CUR_700MA
            : XPOWERS_AXP2101_CHG_CUR_1000MA;
  pmu.setChargerConstantCurr(v);
}
void sysApplyRotation() { forceFull = true; }
void sysRestart() { cfgFlush(true); sndStop(); delay(200); ESP.restart(); }
void sysPowerOff() {
  cfgFlush(true);
  boardCrt(-1);
  boardPanel(false);
  delay(100);
  if (S.pmu) pmu.shutdown();
  esp_deep_sleep_start();                     // no power chip: sleep for ever (the reset button wakes it)
}
void boardSlow(bool slow) { setCpuFrequencyMhz(slow ? 80 : 240); }
void sysLowPower(bool on) {
  // the screen is off (or the low power clock shows): a slower CPU; WiFi as set (cfg.aodWifi)
  boardSlow(on || cfg.saver);
  netSleepMode(on ? cfg.aodWifi : 0);
}
void sysApplyButtons() {
  if (!S.pmu) return;
  static const xpowers_irq_time_t HT[4] = {XPOWERS_AXP2101_IRQ_TIME_1S, XPOWERS_AXP2101_IRQ_TIME_1S5, XPOWERS_AXP2101_IRQ_TIME_2S, (xpowers_irq_time_t)3};
  pmu.setIrqLevelTime(HT[cfg.pwrHold & 3]);
  pmu.setPowerKeyPressOffTime(cfg.pwrOff & 3);      // 4, 6, 8, 10 s
}

// ------------------------------------------------------------------ the panel
static int lastBright = -1;
void sysBrightness(int pct) {
  if (!gfx) return;
  if (pct <= 0) { boardPanel(false); lastBright = 0; return; }
  if (lastBright <= 0) boardPanel(true);
  // brightness is not linear to the eye
  float f = pct / 100.0f;
  int v = (int)(255 * f * f * 0.85f + 255 * f * 0.15f);
  if (v < 3) v = 3;
  gfx->setBrightness(v);
  lastBright = pct;
}
void boardPanel(bool on) {
  if (!gfx) return;
  if (on) { gfx->displayOn(); } else { gfx->setBrightness(0); gfx->displayOff(); }
}

static void turn(const uint16_t* src, uint16_t* dst, int r) {
  // logical (x, y) -> physical: r1 (479-y, x), r2 (479-x, 479-y), r3 (y, 479-x)
  if (r == 2) { for (int i = 0, n = SCR_W * SCR_H; i < n; i++) dst[n - 1 - i] = src[i]; return; }
  for (int y = 0; y < SCR_H; y++) {
    const uint16_t* s = src + y * SCR_W;
    if (r == 1) for (int x = 0; x < SCR_W; x++) dst[x * SCR_W + (SCR_W - 1 - y)] = s[x];
    else for (int x = 0; x < SCR_W; x++) dst[(SCR_H - 1 - x) * SCR_W + y] = s[x];
  }
}
static const uint16_t* physical() {
  int r = cfg.rot < 4 ? cfg.rot : autoRot;
  if (r != rotNow) { rotNow = r; forceFull = true; }
  if (!r || !phys) return fb;
  turn(fb, phys, r);
  return phys;
}
static void pushRows(const uint16_t* img, int y0, int y1) {
  // the CO5300 wants windows that start on an even row and end on an odd one
  y0 &= ~1; y1 |= 1; if (y1 >= SCR_H) y1 = SCR_H - 1;
  gfx->draw16bitRGBBitmap(0, y0, (uint16_t*)img + y0 * SCR_W, SCR_W, y1 - y0 + 1);
}
void boardShow() {
  if (!gfx) return;
  const uint16_t* img = physical();
  if (!shadow || forceFull) {
    pushRows(img, 0, SCR_H - 1);
    if (shadow) memcpy(shadow, img, SCR_W * SCR_H * 2);
    forceFull = false;
    return;
  }
  // only the rows that changed, in bands
  int y = 0;
  while (y < SCR_H) {
    if (!memcmp(img + y * SCR_W, shadow + y * SCR_W, SCR_W * 2)) { y++; continue; }
    int y0 = y, gap = 0;
    while (y < SCR_H && gap < 8) {
      if (memcmp(img + y * SCR_W, shadow + y * SCR_W, SCR_W * 2)) gap = 0; else gap++;
      y++;
    }
    int y1 = y - 1 - gap;
    if (y1 < y0) y1 = y0;
    pushRows(img, y0, y1);
    int a = y0 & ~1, b = (y1 | 1) < SCR_H ? (y1 | 1) : SCR_H - 1;
    memcpy(shadow + a * SCR_W, img + a * SCR_W, (b - a + 1) * SCR_W * 2);
  }
}

// the CRT animation: the picture folds into a bright line, then a dot (off), or the other way round (on)
void boardCrt(int dir) {
  if (!gfx || !shadow || !phys) return;
  const uint16_t* src = dir > 0 ? physical() : shadow;
  // phys gets drawn into below: the picture goes to shadow first (shadow is sent whole again afterwards anyway)
  if (src == phys) { memcpy(shadow, phys, SCR_W * SCR_H * 2); src = shadow; }
  uint16_t* out = phys;
  const int N = 9;
  for (int k = 0; k <= N; k++) {
    float t = dir < 0 ? (float)k / N : 1.0f - (float)k / N;    // 0 = full picture, 1 = gone
    float sy = t < 0.55f ? 1.0f - t / 0.55f * 0.996f : 0.004f;
    float sx = t < 0.55f ? 1.0f : t < 0.85f ? 1.0f - (t - 0.55f) / 0.3f * 0.88f : 0.12f * (1.0f - (t - 0.85f) / 0.15f);
    int bright = (int)(t * 1.6f * 32); if (bright > 26) bright = 26;
    memset(out, 0, SCR_W * SCR_H * 2);
    int h = (int)(SCR_H * sy); if (h < 2) h = 2;
    int w = (int)(SCR_W * sx); if (w < 2 && t < 1) w = 2;
    int top = (SCR_H - h) / 2, left = (SCR_W - w) / 2;
    if (t < 1)
      for (int yy = 0; yy < h; yy++) {
        const uint16_t* s = src + (yy * SCR_H / h) * SCR_W;
        uint16_t* o = out + (top + yy) * SCR_W + left;
        for (int xx = 0; xx < w; xx++) {
          uint16_t c = s[xx * SCR_W / w];
          o[xx] = bright ? blend(c, 0xFFFF, bright) : c;
        }
      }
    gfx->draw16bitRGBBitmap(0, 0, out, SCR_W, SCR_H);
    delay(dir < 0 ? 18 : 12);
  }
  forceFull = true;
}

// ------------------------------------------------------------------ files: /sd = TF card, /c = the cube's own drive
int fsList(const char* dir, FileEnt* out, int max) {
  DIR* d = opendir(dir);
  if (!d) return -1;
  int n = 0; struct dirent* e;
  while ((e = readdir(d)) && n < max) {
    if (e->d_name[0] == '.') continue;
    snprintf(out[n].name, sizeof(out[n].name), "%s", e->d_name);
    char p[200]; snprintf(p, sizeof(p), "%s/%s", dir, e->d_name);
    struct stat st;
    if (stat(p, &st) == 0) { out[n].dir = S_ISDIR(st.st_mode); out[n].size = st.st_size; }
    else { out[n].dir = e->d_type == DT_DIR; out[n].size = 0; }
    n++;
  }
  closedir(d);
  return n;
}
bool fsRead(const char* path, uint8_t* buf, size_t max, size_t& n) {
  FILE* f = fopen(path, "rb"); if (!f) return false;
  n = fread(buf, 1, max, f); fclose(f); return true;
}
static void mkdirs(const char* path) {
  char p[200]; snprintf(p, sizeof(p), "%s", path);
  for (char* s = p + 1; *s; s++) if (*s == '/') { *s = 0; mkdir(p, 0777); *s = '/'; }
}
bool fsWrite(const char* path, const uint8_t* buf, size_t n) {
  mkdirs(path);
  FILE* f = fopen(path, "wb"); if (!f) return false;
  size_t w = fwrite(buf, 1, n, f); fclose(f); return w == n;
}
bool fsRemove(const char* path) { return remove(path) == 0; }
bool fsAppend(const char* path, const uint8_t* buf, size_t n, size_t at) {
  if (!at) mkdirs(path);
  FILE* f = fopen(path, at ? "r+b" : "wb");
  if (!f) return false;
  if (at && fseek(f, at, SEEK_SET) != 0) { fclose(f); return false; }
  size_t w = fwrite(buf, 1, n, f); fclose(f); return w == n;
}
bool fsMkdir(const char* path) { char p[200]; snprintf(p, sizeof(p), "%s/x", path); mkdirs(p); struct stat st; return stat(path, &st) == 0; }
bool fsRename(const char* a, const char* b) { return rename(a, b) == 0; }
bool fsRmdir(const char* path) { return rmdir(path) == 0; }
long fsSize(const char* path) { struct stat st; if (stat(path, &st) != 0) return -1; return S_ISDIR(st.st_mode) ? 0 : (long)st.st_size; }
bool fsCopy(const char* from, const char* to, int* pct) {
  FILE* a = fopen(from, "rb"); if (!a) return false;
  mkdirs(to);
  FILE* b = fopen(to, "wb"); if (!b) { fclose(a); return false; }
  fseek(a, 0, SEEK_END); long total = ftell(a); fseek(a, 0, SEEK_SET);
  uint8_t* buf = (uint8_t*)heap_caps_malloc(16384, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  bool ok = buf != nullptr; long done = 0;
  while (ok) {
    size_t n = fread(buf, 1, 16384, a);
    if (!n) break;
    if (fwrite(buf, 1, n, b) != n) ok = false;
    done += n; if (pct && total) *pct = (int)(done * 100 / total);
  }
  free(buf); fclose(a); fclose(b);
  if (!ok) remove(to);
  return ok;
}

void* fsOpen(const char* path, const char* mode) { return fopen(path, mode); }
size_t fsReadF(void* f, void* buf, size_t n) { return f ? fread(buf, 1, n, (FILE*)f) : 0; }
bool fsSeekF(void* f, long pos) { return f && (pos < 0 ? fseek((FILE*)f, 0, SEEK_END) : fseek((FILE*)f, pos, SEEK_SET)) == 0; }
long fsTellF(void* f) { return f ? ftell((FILE*)f) : -1; }
void fsClose(void* f) { if (f) fclose((FILE*)f); }

// the media task (core 0): music and video decoding, a bit at a time
static void mediaTask(void*) {
  for (;;) { if (!mediaPumpWork()) vTaskDelay(pdMS_TO_TICKS(4)); else vTaskDelay(1); }
}
// started the first time music or video plays: until then its stack stays free for WiFi and TLS.
// 12 KB is enough: the MP3 decoder's big scratch is in PSRAM (media.cpp)
void mediaStart() {
  static bool on = false;
  if (on) return;
  on = xTaskCreatePinnedToCore(mediaTask, "media", 12288, nullptr, 2, nullptr, 0) == pdPASS;
}

// ------------------------------------------------------------------ the SD card: in at the start, or put in later
static volatile bool sdFmtBusy = false;                // sdFormat() has the card: nobody else mounts it
bool sdMount() {
  if (sdFmtBusy) return false;
  if (S.sd) {                                         // still there?
    DIR* d = opendir("/sd");
    if (d) { closedir(d); return true; }
    sdEject();
  }
  pinMode(PIN_SD_CS, OUTPUT); digitalWrite(PIN_SD_CS, HIGH);       // D3 high = SD mode
  SD_MMC.setPins(PIN_SD_SCK, PIN_SD_MOSI, PIN_SD_MISO);
  S.sd = SD_MMC.begin("/sd", true, false, 20000);
  sdSpi = false;
  if (!S.sd) {
    // SPI mode. The bus starts afresh each time and lets go of the pins again when the card can't be read: the
    // next SD_MMC.begin() takes the pins and stops a bus left on them, and SD.begin() on a stopped bus waits for
    // ever (NEWS-CUBE 1.3.1 froze opening SETTINGS with an exFAT card in: its second try)
    SD_MMC.end();
    sdSpiBus.end();
    sdSpiBus.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
    S.sd = SD.begin(PIN_SD_CS, sdSpiBus, 20000000, "/sd");
    sdSpi = S.sd;
    if (!S.sd) { SD.end(); sdSpiBus.end(); }
  }
  S.sdInfo[0] = 0;
  if (S.sd) {
    uint64_t t = sdSpi ? SD.cardSize() : SD_MMC.cardSize();
    uint8_t ty = sdSpi ? SD.cardType() : SD_MMC.cardType();
    snprintf(S.sdInfo, sizeof(S.sdInfo), "%.1f GB %s", t / 1073741824.0, ty == CARD_SDHC ? "SDHC" : ty == CARD_SD ? "SD" : ty == CARD_MMC ? "MMC" : "");
  }
  return S.sd;
}
void sdEject() {
  if (sdSpi) { SD.end(); sdSpiBus.end(); } else SD_MMC.end();
  S.sd = false; sdSpi = false; S.sdInfo[0] = 0;
}
// Erases the card and makes it FAT32 (one partition, 32 KB clusters): what the cube reads. exFAT cards (most cards
// of 64 GB and more come like that) can't be read until then. Arduino's SD_MMC can format too, but with 512-byte
// clusters: far too slow on a big card. Takes about half a minute on 128 GB. Then mounts it as A:.
// 0 = done, -1 = no card / it failed. Runs in a task of its own (it blocks): S.sd is false until it's done.
static int sdFormat() {
  if (sdFmtBusy) return -1;
  bool was = sdMount();                                  // a card it can read: mount() keeps it, so format it after
  sdEject();
  sdFmtBusy = true;
  pinMode(PIN_SD_CS, OUTPUT); digitalWrite(PIN_SD_CS, HIGH);       // D3 high = SD mode
  sdmmc_host_t host = SDMMC_HOST_DEFAULT();
  host.flags = SDMMC_HOST_FLAG_1BIT; host.max_freq_khz = SDMMC_FREQ_DEFAULT;
  sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
  slot.width = 1; slot.clk = (gpio_num_t)PIN_SD_SCK; slot.cmd = (gpio_num_t)PIN_SD_MOSI; slot.d0 = (gpio_num_t)PIN_SD_MISO;
  slot.d1 = slot.d2 = slot.d3 = GPIO_NUM_NC; slot.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;
  esp_vfs_fat_mount_config_t mc = {};
  mc.format_if_mount_failed = true; mc.max_files = 4; mc.allocation_unit_size = 32 * 1024;
  sdmmc_card_t* card = nullptr;
  esp_err_t e = esp_vfs_fat_sdmmc_mount("/sd", &host, &slot, &mc, &card);   // can't read it: formats it here
  printf("[sd] format: mount %s\n", esp_err_to_name(e));
  if (e == ESP_OK && was) { e = esp_vfs_fat_sdcard_format_cfg("/sd", card, &mc); printf("[sd] format: %s\n", esp_err_to_name(e)); }
  if (card) esp_vfs_fat_sdcard_unmount("/sd", card);
  sdFmtBusy = false;
  bool ok = sdMount();
  if (ok) cfgSave();                                     // the settings' copy on the card again
  return e == ESP_OK && ok ? 0 : -1;
}
static volatile int sdFmtState = 0;                    // 0 idle, 1 formatting, 2 done, 3 failed
static void sdFmtTask(void*) { sdFmtState = sdFormat() == 0 ? 2 : 3; vTaskDelete(nullptr); }
bool sdFormatStart() {
  if (sdFmtState == 1) return false;
  sdFmtState = 1;
  if (xTaskCreatePinnedToCore(sdFmtTask, "sdfmt", 8192, nullptr, 1, nullptr, 0) == pdPASS) return true;
  sdFmtState = 3; return false;
}
int sdFormatState() { return sdFmtState; }

// ------------------------------------------------------------------ JPEG (the ROM's TJpgDec)
struct JpgOut { const uint8_t* d; size_t n, pos; uint16_t* out; int ow, oh, ox, oy, dw, dh, sw, sh; };
static UINT jRead(JDEC* jd, BYTE* buf, UINT len) {
  JpgOut* j = (JpgOut*)jd->device;
  if (j->pos + len > j->n) len = j->n - j->pos;
  if (buf) memcpy(buf, j->d + j->pos, len);
  j->pos += len;
  return len;
}
static UINT jWrite(JDEC* jd, void* bitmap, JRECT* r) {
  JpgOut* j = (JpgOut*)jd->device;
  const uint8_t* px = (const uint8_t*)bitmap;
  for (int y = r->top; y <= r->bottom; y++) {
    int y0 = j->oy + y * j->dh / j->sh, y1 = j->oy + (y + 1) * j->dh / j->sh;
    for (int x = r->left; x <= r->right; x++, px += 3) {
      uint16_t c = rgb3(px[0], px[1], px[2]);
      int x0 = j->ox + x * j->dw / j->sw, x1 = j->ox + (x + 1) * j->dw / j->sw;
      for (int yy = y0; yy < y1; yy++) {
        if ((unsigned)yy >= (unsigned)j->oh) continue;
        uint16_t* row = j->out + yy * j->ow;
        for (int xx = x0; xx < x1; xx++) if ((unsigned)xx < (unsigned)j->ow) row[xx] = c;
      }
    }
  }
  return 1;
}
bool jpegDecode(const uint8_t* d, size_t n, uint16_t* out, int ow, int oh, int mode, int* iw, int* ih) {
  static uint8_t* work = nullptr;
  if (!work) work = (uint8_t*)heap_caps_malloc(4096, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!work || !d || n < 4) return false;
  JpgOut j = {d, n, 0, out, ow, oh, 0, 0, ow, oh, 0, 0};
  JDEC jd;
  if (jd_prepare(&jd, jRead, work, 4096, &j) != JDR_OK) return false;
  if (iw) *iw = jd.width;
  if (ih) *ih = jd.height;
  int sc = 0;                                          // big photos: decode at 1/2, 1/4, 1/8 (much faster)
  if (mode == IMG_FIT) while (sc < 3 && (jd.width >> (sc + 1)) >= ow && (jd.height >> (sc + 1)) >= oh) sc++;
  else while (sc < 3 && ((jd.width >> (sc + 1)) >= ow || (jd.height >> (sc + 1)) >= oh) && (jd.width >> (sc + 1)) >= ow / 2 && (jd.height >> (sc + 1)) >= oh / 2) sc++;
  j.sw = jd.width >> sc; j.sh = jd.height >> sc;
  if (!j.sw || !j.sh) return false;
  if (mode != IMG_STRETCH) {
    float k = mode == IMG_FIT ? fminf((float)ow / j.sw, (float)oh / j.sh) : fmaxf((float)ow / j.sw, (float)oh / j.sh);
    j.dw = (int)(j.sw * k); j.dh = (int)(j.sh * k);
    if (j.dw < 1) j.dw = 1; if (j.dh < 1) j.dh = 1;
    j.ox = (ow - j.dw) / 2; j.oy = (oh - j.dh) / 2;
  }
  return jd_decomp(&jd, jWrite, sc) == JDR_OK;
}
bool fsInfo(const char* drive, uint64_t& total, uint64_t& used) {
  if (!strncmp(drive, "/sd", 3)) {
    if (!S.sd) return false;
    if (sdSpi) { total = SD.totalBytes(); used = SD.usedBytes(); } else { total = SD_MMC.totalBytes(); used = SD_MMC.usedBytes(); }
    return true;
  }
  total = FFat.totalBytes(); used = FFat.usedBytes();
  return true;
}

// ------------------------------------------------------------------ motion
static float rawA[3] = {0, 0, 1}, rawG[3] = {0, 0, 0};
static uint32_t imuAt = 0;
static void imuSample() {
  if (!S.imu || millis() - imuAt < 8) return;
  imuAt = millis();
  float x, y, z;
  if (qmi.getAccelerometer(x, y, z)) { rawA[0] = x; rawA[1] = y; rawA[2] = z; }
  if (qmi.getGyroscope(x, y, z)) { rawG[0] = x; rawG[1] = y; rawG[2] = z; }
}
bool imuRead(float a[3], float g[3]) {
  if (!S.imu) return false;
  imuSample();
  for (int i = 0; i < 3; i++) {
    int m = cfg.axes[i], k = (m < 0 ? -m : m) - 1; float s = m < 0 ? -1.0f : 1.0f;
    if (k < 0 || k > 2) k = i;
    a[i] = rawA[k] * s * 9.81f;
    g[i] = rawG[k] * s;
  }
  return true;
}

// ------------------------------------------------------------------ start-up
void boardBegin() {
  cfgLoad();
  if (!cfg.code[0]) {        // the link code: 6 letters/digits, no look-alikes
    static const char A[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    for (int i = 0; i < 6; i++) cfg.code[i] = A[esp_random() % 32];
    cfg.code[6] = 0;
    cfgSave();
  }
  uint8_t mac[6]; esp_read_mac(mac, ESP_MAC_WIFI_STA);
  snprintf(S.mac, sizeof(S.mac), "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  snprintf(S.host, sizeof(S.host), "CUBE-%02X%02X", mac[4], mac[5]);
  if (!cfg.name[0]) { snprintf(cfg.name, sizeof(cfg.name), "%s", S.host); cfgSave(); }

  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  // power chip first: it feeds everything else
  S.pmu = pmu.begin(Wire, AXP2101_SLAVE_ADDRESS, PIN_SDA, PIN_SCL);
  if (S.pmu) {
    pmu.disableIRQ(XPOWERS_AXP2101_ALL_IRQ);
    pmu.clearIrqStatus();
    pmu.enableIRQ(XPOWERS_AXP2101_PKEY_SHORT_IRQ | XPOWERS_AXP2101_PKEY_LONG_IRQ);
    sysApplyButtons();
    pmu.enableTemperatureMeasure(); pmu.enableBattDetection(); pmu.enableVbusVoltageMeasure();
    pmu.enableBattVoltageMeasure(); pmu.enableSystemVoltageMeasure();
    sysChargeCurrent(CHARGE_MA[cfg.chgIdx % N_CHARGE]);
  }
  // the screen, black, then the light
  bus = new Arduino_ESP32QSPI(PIN_LCD_CS, PIN_LCD_SCLK, PIN_LCD_D0, PIN_LCD_D1, PIN_LCD_D2, PIN_LCD_D3);
  gfx = new Arduino_CO5300(bus, PIN_LCD_RST, 0, SCR_W, SCR_H, 0, 0, 0, 0);
  gfx->begin();
  bus->writeC8D8(0x36, 0xA0);             // as in Waveshare's examples: the right way up in the case
  gfx->setBrightness(0);
  gfx->fillScreen(0);
  shadow = (uint16_t*)heap_caps_malloc(SCR_W * SCR_H * 2, MALLOC_CAP_SPIRAM);
  phys = (uint16_t*)heap_caps_malloc(SCR_W * SCR_H * 2, MALLOC_CAP_SPIRAM);
  if (shadow) memset(shadow, 0, SCR_W * SCR_H * 2);
  // touch
  touch.setPins(PIN_TP_RST, PIN_TP_INT);
  S.touch = touch.begin(Wire, CST92XX_SLAVE_ADDRESS, PIN_SDA, PIN_SCL);
  if (S.touch) { touch.setMaxCoordinates(SCR_W, SCR_H); touch.setSwapXY(true); touch.setMirrorXY(true, false); }
  pinMode(PIN_TP_INT, INPUT_PULLUP);
  // motion, clock
  S.imu = qmi.begin(Wire, QMI8658_L_SLAVE_ADDRESS, PIN_SDA, PIN_SCL);
  if (S.imu) {
    qmi.configAccelerometer(SensorQMI8658::ACC_RANGE_4G, SensorQMI8658::ACC_ODR_125Hz, SensorQMI8658::LPF_MODE_0);
    qmi.configGyroscope(SensorQMI8658::GYR_RANGE_512DPS, SensorQMI8658::GYR_ODR_112_1Hz, SensorQMI8658::LPF_MODE_3);
    qmi.enableAccelerometer(); qmi.enableGyroscope();
  }
  S.rtc = rtc.begin(Wire, PIN_SDA, PIN_SCL);
  if (S.rtc) rtcToSystem();
  applyTz();
  // buttons
  pinMode(PIN_KEY_PLUS, INPUT_PULLUP);
  pinMode(PIN_KEY_MINUS, INPUT_PULLUP);
  S.chipTemp = temperatureRead();
}

// the drives and the speaker: after the first picture is on the screen (the first start formats drive C:)
// the last start: was it a crash? (what, where: from the core dump the crash left in flash)
static void crashCheck() {
  esp_reset_reason_t r = esp_reset_reason();
  const char* why = r == ESP_RST_PANIC ? "CRASH" : r == ESP_RST_TASK_WDT ? "FROZE (TASK WDT)" : r == ESP_RST_INT_WDT ? "FROZE (INT WDT)" :
                    r == ESP_RST_WDT ? "WATCHDOG" : r == ESP_RST_BROWNOUT ? "POWER DIP" : nullptr;
  // a core dump in flash from any earlier crash (even one before an update) is reported too, once
  esp_core_dump_summary_t* s = (esp_core_dump_summary_t*)malloc(sizeof(esp_core_dump_summary_t));
  bool have = s && esp_core_dump_image_check() == ESP_OK && esp_core_dump_get_summary(s) == ESP_OK;
  if (!why && !have) { free(s); return; }
  int k = snprintf(S.crash, sizeof(S.crash), "%s", why ? why : "AN EARLIER CRASH");
  if (have) {
    char fw[9]; memcpy(fw, s->app_elf_sha256, 8); fw[8] = 0;
    k += snprintf(S.crash + k, sizeof(S.crash) - k, " IN %s FW %s PC %08lx C%lx A%08lx BT", s->exc_task, fw, (unsigned long)s->exc_pc,
                  (unsigned long)s->ex_info.exc_cause, (unsigned long)s->ex_info.exc_vaddr);
    for (int i = 0; i < (int)s->exc_bt_info.depth && i < 10 && k < (int)sizeof(S.crash) - 10; i++)
      k += snprintf(S.crash + k, sizeof(S.crash) - k, " %08lx", (unsigned long)s->exc_bt_info.bt[i]);
    esp_core_dump_image_erase();
  }
  free(s);
  S.crashAt = 1;
}
void boardDrives() {
  // drives: the cube's own flash (C:), the TF card (A:)
  if (!FFat.begin(true, "/c", 10, "ffat")) Serial.println("C: drive failed");
  mkdir("/c/apps", 0777); mkdir("/c/appdata", 0777);
  sdMount();
  // no settings in NVS (a reinstall that erased the flash...): the file on the TF card, or on C:
  if (!cfgFromNvs && (cfgRestore(cfgFileSd()) || cfgRestore(cfgFileC()) ||
                      (!cfgMain() && (cfgRestore("/sd/ERRORCUBE/cube.cfg") || cfgRestore("/c/cube.cfg"))))) { S.cfgRestored = 1; cfgDirtyAt = 0; }
  else if (fsSize(cfgFileC()) <= 0 || (S.sd && fsSize(cfgFileSd()) <= 0)) cfgBackup();
  crashCheck();
  // sound, and the task that plays music and video
  S.codec = sndBegin();
}

// ------------------------------------------------------------------ the loop: touch, buttons, power key, battery
struct Btn { int pin; bool down; uint32_t at; bool longDone; int shortKey, longKey; };
static Btn btns[2] = {{PIN_KEY_PLUS, false, 0, false, K_NEXT, K_OK}, {PIN_KEY_MINUS, false, 0, false, K_PREV, K_BACK}};
static bool touchDown = false;
static uint32_t pmuAt = 0, battAt = 0, rotAt = 0;
static float moveRef[3] = {0, 0, 0};

static void touchPoll() {
  if (!S.touch) return;
  // the chip pulls INT low while there's something to read; while a finger is down, read every time
  bool irq = digitalRead(PIN_TP_INT) == LOW;
  if (!irq && !touchDown) return;
  int16_t x[2], y[2];
  uint8_t n = touch.getPoint(x, y, 1);
  if (n) {
    int px = x[0], py = y[0], lx = px, ly = py;
    if (px < 0) px = 0; if (py < 0) py = 0; if (px > 479) px = 479; if (py > 479) py = 479;
    switch (rotNow) {                     // physical -> logical, the inverse of turn()
      case 1: lx = py; ly = 479 - px; break;
      case 2: lx = 479 - px; ly = 479 - py; break;
      case 3: lx = 479 - py; ly = px; break;
      default: lx = px; ly = py;
    }
    touchDown = true;
    uiTouch(true, lx, ly);
  } else if (touchDown) {
    touchDown = false;
    uiTouch(false, 0, 0);
  }
}

void boardPoll() {
  uint32_t now = millis();
  touchPoll();
  // - and +: debounced, then the gesture engine (buttons.cpp): press, double, hold, repeat, together
  for (int i = 0; i < 2; i++) {
    Btn& b = btns[i];
    bool d = digitalRead(b.pin) == LOW;
    if (d != b.down) {
      if (!b.at) b.at = now;
      if (now - b.at >= 20) { b.down = d; b.at = 0; btnRaw(i == 0 ? 1 : 0, d); }   // btns[0] is +, btns[1] is -
    } else b.at = 0;
  }
  if (S.pmu && now - pmuAt > 40) {
    pmuAt = now;
    pmu.getIrqStatus();
    if (pmu.isPekeyShortPressIrq()) btnPwr(false);
    if (pmu.isPekeyLongPressIrq()) btnPwr(true);
    pmu.clearIrqStatus();
  }
  btnPoll();
  if (now - battAt > 2000) {
    battAt = now;
    if (S.pmu) {
      S.battery = pmu.isBatteryConnect();
      S.usb = pmu.isVbusIn();
      S.charging = pmu.isCharging();
      S.batMv = pmu.getBattVoltage();
      S.vbusMv = S.usb ? pmu.getVbusVoltage() : 0;
      S.batPct = S.battery ? pmu.getBatteryPercent() : -1;
      S.pmuTemp = pmu.getTemperature();
    }
    S.chipTemp = temperatureRead();
    cfgFlush();
  }
  // motion: lift to wake, turn the picture with the cube
  if (S.imu && now - rotAt > 100) {
    rotAt = now;
    float a[3], g[3];
    imuRead(a, g);
    if (!uiAwake() && cfg.moveWake) {
      float d = fabsf(a[0] - moveRef[0]) + fabsf(a[1] - moveRef[1]) + fabsf(a[2] - moveRef[2]);
      if (d > 3.0f) uiWake();
    }
    for (int i = 0; i < 3; i++) moveRef[i] = moveRef[i] * 0.9f + a[i] * 0.1f;
    if (cfg.rot == 4) {
      static int cand = 0; static uint32_t candAt = 0;
      int r = autoRot;
      if (a[1] > 7) r = 0; else if (a[1] < -7) r = 2; else if (a[0] > 7) r = 3; else if (a[0] < -7) r = 1;
      if (r != cand) { cand = r; candAt = now; }
      if (cand != autoRot && now - candAt > 600) { autoRot = cand; uiDirty(); }
    }
  }
  applyTz();
}
