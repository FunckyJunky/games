// bios_hw.cpp: ERROR-BIOS on the Waveshare ESP32-S3-Touch-AMOLED-2.16: the hardware behind bios.h. The screen,
// touch, power chip and SD card are started exactly as ERROR-CUBE does it (esp32/ErrorCube/src/board/board.cpp).
// Build: Arduino-ESP32 3.3.x, board ESP32S3 Dev Module, PSRAM OPI, flash 16 MB QIO; partitions.csv here is used
// (factory 2 MB = ERROR-BIOS, app0 4 MB = the loaded firmware, ffat = drive C:). Libraries as ERROR-CUBE: GFX Library
// for Arduino 1.6.5, XPowersLib, SensorLib.
#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <SD_MMC.h>
#include <SD.h>
#include <SPI.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Update.h>
#include <MD5Builder.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <esp_heap_caps.h>
#include <sys/stat.h>
#include "Arduino_GFX_Library.h"
#define XPOWERS_CHIP_AXP2101
#include "XPowersLib.h"
#include "TouchDrvCSTXXX.hpp"
#include "bios.h"
#include "certs.h"

// the board's pins (esp32/ErrorCube/src/core/config.h)
#define PIN_LCD_CS 12
#define PIN_LCD_SCLK 38
#define PIN_LCD_D0 4
#define PIN_LCD_D1 5
#define PIN_LCD_D2 6
#define PIN_LCD_D3 7
#define PIN_LCD_RST 39
#define PIN_SDA 15
#define PIN_SCL 14
#define PIN_TP_INT 11
#define PIN_TP_RST 40
#define PIN_KEY_PLUS 18
#define PIN_KEY_MINUS 0
#define PIN_SD_MOSI 1
#define PIN_SD_SCK 2
#define PIN_SD_MISO 3
#define PIN_SD_CS 41

uint16_t* fb = nullptr;
static Arduino_DataBus* bus = nullptr;
static Arduino_CO5300* gfx = nullptr;
static XPowersPMU pmu;
static TouchDrvCST92xx touch;
static bool hasPmu = false, hasTouch = false, sdOk = false, sdSpi = false;
static char sdInfo[24] = "";

// ------------------------------------------------------------------ screen, SD, power
uint32_t hwMs() { return millis(); }
void hwShow() { if (gfx && fb) gfx->draw16bitRGBBitmap(0, 0, fb, SCR, SCR); }
static void bright(int pct) {
  if (!gfx) return;
  float f = pct / 100.0f;
  gfx->setBrightness((int)(255 * f * f * 0.85f + 255 * f * 0.15f));
}
static void sdMount() {
  pinMode(PIN_SD_CS, OUTPUT); digitalWrite(PIN_SD_CS, HIGH);         // D3 high = SD mode
  SD_MMC.setPins(PIN_SD_SCK, PIN_SD_MOSI, PIN_SD_MISO);
  sdOk = SD_MMC.begin("/sd", true, false, 20000);
  sdSpi = false;
  if (!sdOk) {
    SD_MMC.end();
    static SPIClass spi(HSPI);
    spi.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
    sdOk = SD.begin(PIN_SD_CS, spi, 20000000, "/sd");
    sdSpi = sdOk;
  }
  if (sdOk) {
    uint64_t t = sdSpi ? SD.cardSize() : SD_MMC.cardSize();
    snprintf(sdInfo, sizeof(sdInfo), "%.1f GB", t / 1073741824.0);
    mkdir(FW_DIR, 0777);
  }
}
bool hwSd() { return sdOk; }
const char* hwSdInfo() { return sdInfo; }
void hwPowerOff() {
  if (gfx) { gfx->setBrightness(0); gfx->displayOff(); }
  delay(100);
  if (hasPmu) pmu.shutdown();
  esp_deep_sleep_start();
}
void hwBattery(int* pct, bool* usb) {
  static uint32_t at = 0; static int p = -1; static bool u = true;
  if (hasPmu && (!at || millis() - at > 3000)) { at = millis() | 1; u = pmu.isVbusIn(); p = pmu.isBatteryConnect() ? pmu.getBatteryPercent() : -1; }
  *pct = p; *usb = u;
}

// ------------------------------------------------------------------ files
bool hwReadFile(const char* path, char* buf, int max, int* n) {
  FILE* f = fopen(path, "rb"); if (!f) return false;
  *n = fread(buf, 1, max, f); fclose(f); return true;
}
bool hwWriteFile(const char* path, const char* buf, int n) {
  char tmp[96]; snprintf(tmp, sizeof(tmp), "%s.part", path);
  FILE* f = fopen(tmp, "wb"); if (!f) return false;
  bool ok = (int)fwrite(buf, 1, n, f) == n; fclose(f);
  if (ok) { remove(path); ok = rename(tmp, path) == 0; } else remove(tmp);
  return ok;
}
long hwFileSize(const char* path) { struct stat st; return stat(path, &st) == 0 ? (long)st.st_size : -1; }

// ------------------------------------------------------------------ WiFi: the same saved networks as ERROR-CUBE and its firmwares (NVS "wifi": s0..s5, p0..p5)
static Preferences wp;
struct Saved { char ssid[33], pass[65]; };
static Saved saved[6]; static int nSaved = 0;
static void savedLoad() {
  wp.begin("wifi", false);
  nSaved = 0;
  for (int i = 0; i < 6; i++) {
    char k[4]; snprintf(k, sizeof(k), "s%d", i);
    String s = wp.getString(k, ""); if (!s.length()) continue;
    snprintf(k, sizeof(k), "p%d", i);
    snprintf(saved[nSaved].ssid, 33, "%s", s.c_str()); snprintf(saved[nSaved].pass, 65, "%s", wp.getString(k, "").c_str());
    nSaved++;
  }
}
static void savedPut(const char* ssid, const char* pass) {
  for (int i = 0; i < nSaved; i++) if (!strcmp(saved[i].ssid, ssid)) { snprintf(saved[i].pass, 65, "%s", pass); goto store; }
  if (nSaved == 6) { memmove(&saved[0], &saved[1], sizeof(Saved) * 5); nSaved = 5; }
  snprintf(saved[nSaved].ssid, 33, "%s", ssid); snprintf(saved[nSaved].pass, 65, "%s", pass); nSaved++;
store:
  for (int i = 0; i < 6; i++) {
    char k[4];
    snprintf(k, sizeof(k), "s%d", i); if (i < nSaved) wp.putString(k, saved[i].ssid); else wp.remove(k);
    snprintf(k, sizeof(k), "p%d", i); if (i < nSaved) wp.putString(k, saved[i].pass); else wp.remove(k);
  }
}
static const char* savedPass(const char* ssid) { for (int i = 0; i < nSaved; i++) if (!strcmp(saved[i].ssid, ssid)) return saved[i].pass; return nullptr; }
int hwSaved(char (*s)[33], int max) { int n = 0; for (int i = 0; i < nSaved && n < max; i++) snprintf(s[n++], 33, "%s", saved[i].ssid); return nSaved; }
bool hwOnline() { return WiFi.status() == WL_CONNECTED; }
const char* hwSsidNow() { static char s[33]; snprintf(s, sizeof(s), "%s", WiFi.SSID().c_str()); return s; }
static bool waitUp(const char* ssid, Progress p, uint32_t ms) {
  uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    if (WiFi.status() == WL_CONNECTED) return true;
    if (p) p((millis() - t0) * 100 / ms, ssid);
    delay(150);
  }
  return false;
}
bool hwConnect(const char* ssid, const char* pass, Progress p) {
  if (!pass) pass = savedPass(ssid);
  WiFi.disconnect(false, false); delay(50);
  WiFi.begin(ssid, pass && pass[0] ? pass : nullptr);
  bool ok = waitUp(ssid, p, 20000);
  if (ok) savedPut(ssid, pass ? pass : "");
  else WiFi.disconnect(false, false);
  return ok;
}
int hwScan(Net* out, int max) {
  int n = WiFi.scanNetworks(false, false), k = 0;
  for (int i = 0; i < n && k < max; i++) {
    String s = WiFi.SSID(i); if (!s.length()) continue;
    bool dup = false; for (int j = 0; j < k; j++) if (!strcmp(out[j].ssid, s.c_str())) dup = true;
    if (dup) continue;
    snprintf(out[k].ssid, 33, "%s", s.c_str()); out[k].rssi = WiFi.RSSI(i);
    out[k].open = WiFi.encryptionType(i) == WIFI_AUTH_OPEN; out[k].saved = savedPass(out[k].ssid) != nullptr;
    k++;
  }
  WiFi.scanDelete();
  return k;
}
bool hwConnectSaved(Progress p) {
  if (!nSaved) return false;
  if (p) p(-1, "LOOKING FOR WIFI");
  Net nets[16]; int n = hwScan(nets, 16), best = -1;
  for (int i = 0; i < n; i++) if (nets[i].saved && (best < 0 || nets[i].rssi > nets[best].rssi)) best = i;
  if (best >= 0) return hwConnect(nets[best].ssid, nullptr, p);
  for (int i = 0; i < nSaved; i++) if (hwConnect(saved[i].ssid, saved[i].pass, p)) return true;   // hidden networks
  return false;
}

// ------------------------------------------------------------------ error.blue over HTTPS (HTTP/1.0: no chunks; our own read loop that sleeps)
static WiFiClientSecure tls;
static HTTPClient http;
static int httpOpen(const char* path) {
  tls.setCACert(ROOT_CAS);
  http.end();
  http.useHTTP10(true);
  if (!http.begin(tls, String("https://") + BIOS_HOST + path)) return -1;
  http.setConnectTimeout(9000); http.setTimeout(20000);
  return http.GET();
}
int hwFetch(const char* path, char* buf, int max) {
  if (!hwOnline()) return -1;
  int code = httpOpen(path);
  if (code != 200) { http.end(); return code > 0 ? -code : code; }
  WiFiClient* st = http.getStreamPtr();
  int n = 0; uint32_t last = millis();
  while (st && n < max) {
    int a = st->available();
    if (a > 0) { n += st->read((uint8_t*)buf + n, a > max - n ? max - n : a); last = millis(); continue; }
    if (!st->connected()) break;
    if (millis() - last > 15000) break;
    delay(5);
  }
  http.end();
  return n;
}
// read a stream (error.blue) into a sink, with md5 and progress
template <typename Sink> static bool pump(Stream* st, uint32_t size, MD5Builder& md, Progress p, const char* what, Sink sink) {
  static uint8_t* buf = nullptr; if (!buf) buf = (uint8_t*)malloc(8192);
  if (!buf) return false;
  uint32_t done = 0, last = millis(); int shown = -1;
  while (done < size) {
    int a = st->available();
    if (a > 0) {
      int k = st->readBytes(buf, a > 8192 ? 8192 : a);
      if (k <= 0) continue;
      if (done + k > size) k = size - done;
      md.add(buf, k);
      if (!sink(buf, k)) return false;
      done += k; last = millis();
      int pct = (int)((uint64_t)done * 100 / size); if (pct != shown && p) { shown = pct; p(pct, what); }
      continue;
    }
    if (millis() - last > 20000) return false;
    delay(2);
  }
  return true;
}
bool hwDownload(const char* path, const char* file, uint32_t size, const char* md5, Progress p) {
  if (!sdOk || !hwOnline() || !size) return false;
  if (httpOpen(path) != 200 || (uint32_t)http.getSize() != size) { http.end(); return false; }
  char tmp[96]; snprintf(tmp, sizeof(tmp), "%s.part", file);
  FILE* f = fopen(tmp, "wb"); if (!f) { http.end(); return false; }
  MD5Builder md; md.begin();
  bool ok = pump(http.getStreamPtr(), size, md, p, "TO THE SD CARD", [f](uint8_t* b, int k) { return (int)fwrite(b, 1, k, f) == k; });
  fclose(f); http.end();
  if (ok) { md.calculate(); ok = !strcasecmp(md.toString().c_str(), md5); }
  if (ok) { remove(file); ok = rename(tmp, file) == 0; } else remove(tmp);
  return ok;
}
bool hwFlash(const char* file, const char* path, uint32_t size, const char* md5, Progress p) {
  if (!size) return false;
  if (!Update.begin(size, U_FLASH)) return false;               // from here (factory) the slot is app0
  if (md5 && md5[0]) Update.setMD5(md5);
  MD5Builder md; md.begin();
  bool ok;
  if (file) {
    FILE* f = fopen(file, "rb"); if (!f) { Update.abort(); return false; }
    static uint8_t* buf = nullptr; if (!buf) buf = (uint8_t*)malloc(8192);
    uint32_t done = 0; int shown = -1; ok = buf != nullptr;
    while (ok && done < size) {
      int k = fread(buf, 1, size - done > 8192 ? 8192 : size - done, f);
      if (k <= 0) { ok = false; break; }
      ok = Update.write(buf, k) == (size_t)k;
      done += k;
      int pct = (int)((uint64_t)done * 100 / size); if (pct != shown && p) { shown = pct; p(pct, "FROM THE SD CARD"); }
      delay(1);
    }
    fclose(f);
  } else {
    if (!hwOnline() || httpOpen(path) != 200) { http.end(); Update.abort(); return false; }
    ok = pump(http.getStreamPtr(), size, md, p, "FROM ERROR.BLUE", [](uint8_t* b, int k) { return Update.write(b, k) == (size_t)k; });
    http.end();
  }
  if (!ok) { Update.abort(); return false; }
  return Update.end(true);                                       // checks the md5, makes app0 the one that starts
}

// ------------------------------------------------------------------ the slot (app0) and the firmwares' notes (NVS "bios")
static const esp_partition_t* slotPart() { return esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0, nullptr); }
bool hwSlot(char* id, char* ver) {
  const esp_partition_t* s = slotPart();
  esp_app_desc_t d;
  if (!s || esp_ota_get_partition_description(s, &d) != ESP_OK) { id[0] = ver[0] = 0; return false; }
  Preferences b; b.begin("bios", true);
  snprintf(id, 16, "%s", b.getString("cur", "").c_str()); snprintf(ver, 16, "%s", b.getString("ver", "").c_str());
  b.end();
  if (!id[0]) snprintf(id, 16, "firmware");
  return true;
}
void hwSetSlot(const char* id, const char* ver) { Preferences b; b.begin("bios", false); b.putString("cur", id); b.putString("ver", ver); b.end(); }
void hwBoot() {
  const esp_partition_t* s = slotPart();
  if (s) esp_ota_set_boot_partition(s);
  delay(150);
  ESP.restart();
}
bool hwTodo(char* what, int n) {
  Preferences b; b.begin("bios", false);
  String t = b.getString("do", "");
  if (t.length()) b.remove("do");
  b.end();
  snprintf(what, n, "%s", t.c_str());
  return t.length() > 0;
}

// ------------------------------------------------------------------ start, and the loop: touch (a tap), - / + (press, hold), PWR (held: off)
void setup() {
  Serial.begin(115200);
  heap_caps_malloc_extmem_enable(512);
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  hasPmu = pmu.begin(Wire, AXP2101_SLAVE_ADDRESS, PIN_SDA, PIN_SCL);
  if (hasPmu) {
    pmu.disableIRQ(XPOWERS_AXP2101_ALL_IRQ); pmu.clearIrqStatus();
    pmu.enableIRQ(XPOWERS_AXP2101_PKEY_SHORT_IRQ | XPOWERS_AXP2101_PKEY_LONG_IRQ);
    pmu.setIrqLevelTime(XPOWERS_AXP2101_IRQ_TIME_1S5);
    pmu.enableBattDetection(); pmu.enableVbusVoltageMeasure(); pmu.enableBattVoltageMeasure();
  }
  bus = new Arduino_ESP32QSPI(PIN_LCD_CS, PIN_LCD_SCLK, PIN_LCD_D0, PIN_LCD_D1, PIN_LCD_D2, PIN_LCD_D3);
  gfx = new Arduino_CO5300(bus, PIN_LCD_RST, 0, SCR, SCR, 0, 0, 0, 0);
  gfx->begin();
  bus->writeC8D8(0x36, 0xA0);                                    // the right way up in the case
  gfx->setBrightness(0);
  gfx->fillScreen(0);
  fb = (uint16_t*)heap_caps_malloc(SCR * SCR * 2, MALLOC_CAP_SPIRAM);
  if (!fb) fb = (uint16_t*)malloc(SCR * SCR * 2);
  touch.setPins(PIN_TP_RST, PIN_TP_INT);
  hasTouch = touch.begin(Wire, CST92XX_SLAVE_ADDRESS, PIN_SDA, PIN_SCL);
  if (hasTouch) { touch.setMaxCoordinates(SCR, SCR); touch.setSwapXY(true); touch.setMirrorXY(true, false); }
  pinMode(PIN_TP_INT, INPUT_PULLUP);
  pinMode(PIN_KEY_PLUS, INPUT_PULLUP);
  pinMode(PIN_KEY_MINUS, INPUT_PULLUP);
  sdMount();
  savedLoad();
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("error-bios");
  memset(fb, 0, SCR * SCR * 2); hwShow();
  // a firmware asked for its update (often at night, with its screen off): ERROR-BIOS stays dim while it works
  { Preferences b; b.begin("bios", true); bool asked = b.getString("do", "").length() > 0; b.end(); bright(asked ? 8 : 70); }
  // its own version, for the firmwares: they install a newer ERROR-BIOS (it can't write the part it runs from)
  { Preferences b; b.begin("bios", false); if (b.getString("bver", "") != BIOS_VERSION) b.putString("bver", BIOS_VERSION); b.end(); }
  uiBegin();
  bright(70);
}

static bool tDown = false; static int tx0, ty0, tx, ty; static uint32_t tAt;
static void touchPoll() {
  if (!hasTouch) return;
  bool irq = digitalRead(PIN_TP_INT) == LOW;
  if (!irq && !tDown) return;
  int16_t x[2], y[2];
  uint8_t n = touch.getPoint(x, y, 1);
  if (n) {
    int px = x[0] < 0 ? 0 : x[0] > 479 ? 479 : x[0], py = y[0] < 0 ? 0 : y[0] > 479 ? 479 : y[0];
    if (!tDown) { tDown = true; tx0 = px; ty0 = py; tAt = millis(); }
    tx = px; ty = py;
  } else if (tDown) {
    tDown = false;
    if (abs(tx - tx0) < 30 && abs(ty - ty0) < 30 && millis() - tAt < 1500) uiTap(tx0, ty0);
  }
}
struct Key { int pin; bool down; uint32_t at; bool held; int press, hold; };
static Key keys[2] = {{PIN_KEY_PLUS, false, 0, false, K_NEXT, K_OK}, {PIN_KEY_MINUS, false, 0, false, K_PREV, K_BACK}};
static void keysPoll() {
  uint32_t now = millis();
  for (auto& k : keys) {
    bool d = digitalRead(k.pin) == LOW;
    if (d && !k.down) { k.down = true; k.at = now; k.held = false; }
    else if (d && k.down && !k.held && now - k.at > 600) { k.held = true; uiKey(k.hold); }
    else if (!d && k.down) { k.down = false; if (!k.held && now - k.at > 30) uiKey(k.press); }
  }
  static uint32_t pmuAt = 0;
  if (hasPmu && now - pmuAt > 50) {
    pmuAt = now;
    pmu.getIrqStatus();
    if (pmu.isPekeyLongPressIrq()) uiKey(K_PWR);
    pmu.clearIrqStatus();
  }
}
void loop() {
  touchPoll();
  keysPoll();
  uiLoop();
  delay(10);
}
