// ErrorLink: WiFi from your phone + over-the-air updates from error.blue. See ErrorLink.h.
//
// How an update goes:
//   1. the link task (own FreeRTOS task, runs next to the app) reads error.blue/c3/ch/<channel>/firmware.json
//      every 20 s: {name, elf, path, size, md5, notes}. "elf" is the ELF SHA-256 that every ESP-IDF build carries
//      in its app description, so the board can tell "that's me" without version numbers.
//   2. a different build: the task notes it in RTC memory and restarts. begin() sees the note BEFORE the app
//      starts, so the download runs with all the memory free and the OLED to itself (progress bar).
//   3. the new build boots "pending" (bootloader rollback is on in the Arduino ESP32 core). The link task marks
//      it good once it has read firmware.json (so the update path works) and has run 10 s. A restart before
//      that = the bootloader goes back to the old build, which then stores the bad build's ELF and skips it.
#include "ErrorLink.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <Update.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <ArduinoJson.h>
#include "esp_ota_ops.h"
#include "esp_app_desc.h"
#include "esp_system.h"
#include "esp_mac.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/gpio_reg.h"
#include "driver/gpio.h"
#include "hal/usb_serial_jtag_ll.h"
#include "CloudBoard.h"
#include "link_certs.h"
#include "link_page.h"
#ifdef LINK_SIM                                    // the emulator keeps stale flash pages over a plain CPU restart
#include "esp_rom_sys.h"
#define restart() getEfuseMac(), esp_rom_software_reset_system()
#endif

#define LINK_HOST       "error.blue"
#define LINK_SLOT_MARK  "C3SLOT/1"        // tools/c3-launch.sh: this build can be an app of the LAUNCHER
#define LINK_UA         "ERRORLINK/1"     // tools/c3-fwpub.sh looks for this text to know a build carries ErrorLink
#define OLED_SDA        CB_SDA               // the built-in 0.42" OLED (72x40)
#define OLED_SCL        CB_SCL
#define BOOT_PIN        CB_BOOT               // BOOT button, pressed = LOW
#define LED_PIN         CB_LED               // blue LED, lit when LOW
#define POLL_MS         20000             // how often firmware.json is read
#define VALID_AFTER_MS  10000             // a new build must run this long (and reach error.blue) to be kept
#define TRUST_AFTER_MS  600000            // no WiFi at all: keep a new build anyway after 10 minutes
#define STABLE_MS       30000             // running this long clears the crash counter
#define SAFE_CRASHES    3                 // crashes in a row → SAFE MODE
#define HOLD_SETUP_MS   3000              // hold BOOT this long → PHONE SETUP
#define HOLD_HOME_MS    1000              // LAUNCHER board: hold BOOT this long → its menu
#define STATUS_MS       30000             // how often the board tells error.blue how it is (/api/c3/status)
#define KEEP_HEAP       100000            // keepConnection(false): less free memory than this, close the HTTPS
                                          // connection after each check (an open one holds ~50 KB; an app with its own
                                          // TLS, like CAMPFIRE's relay, left too little to open it again once error.blue
                                          // had closed it). By default the connection made before the app starts stays
                                          // open: an app that takes most of the memory (MUSIC STUDIO's Bluetooth) could
                                          // not make a new one, so it never reached error.blue (no updates, no trial).
// which board this is, for its first update channel: built with -DLINK_BOARD=2 (tools/c3-fwpub.sh --board 2) a
// board starts on channel "board2", else on "main". Kept in NVS from the first start: later apps keep the channel.
#ifndef LINK_BOARD
#define LINK_BOARD 1
#endif

// ------------------------------------------------------------------ state kept over a restart (not a power cut)
#define RTC_MAGIC 0xE77C3A04u
#define NOT_BEGUN 0xFFFFFFFFu            // LinkRtc.tUp: the launcher started an app, its begin() has not run yet
#define CRASH_MAGIC 0xC4A5C3D1u
enum { M_NONE = 0, M_UPDATE = 1, M_SETUP = 2,
       M_HOME = 3,                        // LAUNCHER: show the menu
       M_CHECK = 4 };                     // LAUNCHER: look for new code, then the app again
struct LinkRtc {
  uint32_t magic;
  uint8_t mode, crashes, failN, pad;
  char failElf[17];                       // the build that failed to download (skipped after 3 tries)
  char path[96];                          // M_UPDATE: what to install
  uint32_t size;
  char md5[33];
  char name[33];
  char elf[65];
  char err[64];                           // the last install that failed: "NAME: WHY" (shown on error.blue/c3)
  // how long the build before this start ran (the link task keeps noting it): a crash at once, or after a while
  char tBuild[9];
  uint32_t tUp;                           // ms
  // the last crash, written by the panic hook (onPanic) and read at the next start, maybe by another app: every C3
  // app has this record at the same place (0x50000000)
  uint32_t cMagic;
  char cBuild[9], cApp[17], cTask[12], cWhy[64];
  uint32_t cPc, cUp;
  uint32_t cStack[8];                     // code addresses found on the crashed task's stack (a rough backtrace)
};
static RTC_NOINIT_ATTR LinkRtc R;

// ------------------------------------------------------------------ settings (NVS "elink")
static Preferences P;
static char sSsid[33], sPass[65], sName[25], sChan[17], sBad[17];
static char sApp[33] = "", sElf[65] = "", sBuild[9] = "", sId[5] = "", sAp[20] = "", sHost[33] = "";
static char sIp[16] = "", sStatus[24] = "STARTING";
static volatile bool sOnline = false, sHold = false, sKeep = true;
static bool sPreOk = false;                       // reached error.blue before the app started (this build's update path works)
static WiFiClientSecure* gTls = nullptr;          // the link's HTTPS connection: made before the app, kept for the link task
static HTTPClient* gHttp = nullptr;
static char sDiag[2][200] = { "", "" };           // the app's line (two buffers: the task reads the one not being written)
static volatile uint8_t sDiagCur = 0;
static bool sValidated = true, sBootChk = false;
// a LAUNCHER board (esp32/C3Launcher, see "hosted" below): this program is the launcher / an app it started
static bool sLauncher = false, sHosted = false;
static char hApp[25] = "", hName[33] = "", hElf[65] = "", hSel[28] = "", hIcon[257] = "";   // the app in the slot, the last one sent
static void (*hPaint)(const char* what, const char* name, int pct) = nullptr;   // the launcher's panel
static const char* chanKey() { return sLauncher || sHosted ? "lchan" : "chan"; }

static char sCrash[232] = "";                     // the last crash (NVS "crash"), for /api/c3/status
static char sRst[12] = "";                        // why this start happened
static U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, OLED_SCL, OLED_SDA);
static bool oledOk = false;

static void loadCfg() {
  P.begin("elink", true);
  P.getString("ssid", sSsid, sizeof(sSsid));
  P.getString("pass", sPass, sizeof(sPass));
  if (!P.getString("name", sName, sizeof(sName))) sName[0] = 0;
  bool chanKept = P.getString(chanKey(), sChan, sizeof(sChan)) > 0;
  if (!chanKept) sChan[0] = 0;
  if (!P.getString("bad", sBad, sizeof(sBad))) sBad[0] = 0;
  sBootChk = P.getBool("bootchk", false);
  P.end();
  if (!sName[0]) snprintf(sName, sizeof(sName), "ERROR-LINK-%s", sId);
  if (!sChan[0]) {
    if (sLauncher || sHosted) strcpy(sChan, "launch");
    else if (LINK_BOARD > 1) snprintf(sChan, sizeof(sChan), "board%d", LINK_BOARD); else strcpy(sChan, "main");
  }
  if (!chanKept) { P.begin("elink", false); P.putString(chanKey(), sChan); P.end(); }
}
static void saveCfg() {
  P.begin("elink", false);
  P.putString("ssid", sSsid);
  P.putString("pass", sPass);
  P.putString("name", sName);
  P.putString(chanKey(), sChan);
  P.end();
}
static void putStr(const char* k, const char* v) { P.begin("elink", false); P.putString(k, v); P.end(); }
static void putBool(const char* k, bool v) { P.begin("elink", false); P.putBool(k, v); P.end(); }
static String getStr(const char* k) { P.begin("elink", true); String s = P.getString(k, ""); P.end(); return s; }

static void hex(const uint8_t* b, int n, char* out) {
  static const char H[] = "0123456789abcdef";
  for (int i = 0; i < n; i++) { out[i * 2] = H[b[i] >> 4]; out[i * 2 + 1] = H[b[i] & 15]; }
  out[n * 2] = 0;
}
static void setStatus(const char* s) { strncpy(sStatus, s, sizeof(sStatus) - 1); sStatus[sizeof(sStatus) - 1] = 0; }
// The WiFis this board knows (a LAUNCHER board: home, the office, ...), the last one used first: NVS "nets", a JSON list [[ssid, pass], ...].
// "ssid" and "pass" stay the one in use, so an app needs to know nothing of this: the launcher, which every start goes through, picks.
#define NETS_MAX 8
static void netsGet(JsonDocument& d) {
  P.begin("elink", true); String s = P.getString("nets", ""); P.end();
  if (deserializeJson(d, s) || !d.is<JsonArray>()) { d.clear(); d.to<JsonArray>(); }
}
static void netsPut(JsonDocument& d) { String s; serializeJson(d, s); P.begin("elink", false); P.putString("nets", s); P.end(); }
static void netsForget(const char* ssid) {
  JsonDocument d, n; netsGet(d); JsonArray a = n.to<JsonArray>();
  for (JsonArray e : d.as<JsonArray>()) if (strcmp(e[0] | "", ssid)) a.add(e);
  netsPut(n);
}
static void netsAdd(const char* ssid, const char* pass) {
  if (!ssid[0]) return;
  JsonDocument d, n; netsGet(d);
  JsonArray a = n.to<JsonArray>(), f = a.add<JsonArray>();
  f.add(ssid); f.add(pass);
  for (JsonArray e : d.as<JsonArray>()) if (strcmp(e[0] | "", ssid) && a.size() < NETS_MAX) a.add(e);
  String was, is; serializeJson(d, was); serializeJson(n, is);
  if (was != is) netsPut(n);
}
static void (*usbLook)() = nullptr;                // the launcher's: usbPoll
static bool usbTalks = false;                      // the page on the computer is there (error.blue/c3/flash)
static void hostFromName() {                       // WiFi host name: letters, digits and '-' only
  int j = 0;
  for (int i = 0; sName[i] && j < (int)sizeof(sHost) - 1; i++) {
    char c = tolower((uint8_t)sName[i]);
    if (isalnum((uint8_t)c)) sHost[j++] = c;
    else if (j && sHost[j - 1] != '-') sHost[j++] = '-';
  }
  while (j && sHost[j - 1] == '-') j--;
  sHost[j] = 0;
  if (!j) snprintf(sHost, sizeof(sHost), "error-link-%s", sId);
}

// ------------------------------------------------------------------ OLED (only before the app starts)
static void draw(const char* title, const char* l1, const char* l2 = "", const char* l3 = "", const char* l4 = "", int pct = -1) {
#ifdef LINK_SIM
  Serial.printf("[oled] %s | %s | %s | %s | %s | %d\n", title, l1, l2, l3, l4, pct); return;
#endif
  if (sLauncher) return;                           // the launcher draws its own, bigger screen (oled_ui.h)
  if (!oledOk) { cbOled(oled); oled.begin(); oled.setBusClock(400000); oledOk = true; }
  oled.clearBuffer();
  oled.setFont(u8g2_font_4x6_tf);
  oled.drawBox(0, 0, 72, 7);
  oled.setDrawColor(0);
  oled.drawStr(1, 6, title);
  oled.setDrawColor(1);
  const char* L[4] = {l1, l2, l3, l4};
  for (int i = 0; i < 4; i++) if (L[i] && L[i][0] && !(i == 3 && pct >= 0)) oled.drawStr(0, 14 + i * 7, L[i]);
  if (pct >= 0) {
    oled.drawFrame(0, 33, 72, 7);
    oled.drawBox(1, 34, (70 * (pct > 100 ? 100 : pct)) / 100, 5);
  }
  oled.sendBuffer();
}
static void led(bool on) { if (LED_PIN >= 0) digitalWrite(LED_PIN, on ? LOW : HIGH); }

// ------------------------------------------------------------------ WiFi
static void wifiJoin(const char* ssid, const char* pass) {
  WiFi.begin(ssid, pass);
#if CONFIG_IDF_TARGET_ESP32S3
  WiFi.setTxPower(WIFI_POWER_15dBm);
#else
  WiFi.setTxPower(WIFI_POWER_8_5dBm);              // the tiny C3 OLED boards often can't connect at full power
#endif
}
static void wifiStart() {
#ifdef LINK_SIM                                    // the emulator has no radio (esp32/C3Launcher/sim/qemu.sh)
  return;
#endif
  WiFi.persistent(false);
  if (WiFi.getMode() != WIFI_STA) WiFi.mode(WIFI_STA);
  WiFi.setHostname(sHost);
  WiFi.setAutoReconnect(true);
  if (sSsid[0] && WiFi.status() != WL_CONNECTED) wifiJoin(sSsid, sPass);
}
static bool wifiWait(uint32_t ms) {
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < ms) delay(100);
  return WiFi.status() == WL_CONNECTED;
}

// ------------------------------------------------------------------ firmware.json
static char sIconGot[257] = "";
struct Fw { char name[33]; char elf[65]; char path[96]; uint32_t size; char md5[33]; char app[25]; char sel[28]; };
// 1 = read it, 2 = nothing published on this channel (404), 0 = no answer, -1 = not enough memory for HTTPS
// An app on a LAUNCHER board looks over plain HTTP: with Bluetooth and WiFi both on, the ~45 KB for HTTPS is often not
// there (PET never got through). What it reads is only a hint to restart into the launcher, which reads it again over
// HTTPS, with the memory free, and installs only from there.
static WiFiClient gPlain;
static bool openUrl(WiFiClientSecure& tls, HTTPClient& http, const char* path) {
  if (sHosted) return http.begin(gPlain, String("http://" LINK_HOST) + path);
  return http.begin(tls, String("https://" LINK_HOST) + path);
}
static int fetchFw(WiFiClientSecure& tls, HTTPClient& http, Fw& fw) {
  if (ESP.getMaxAllocHeap() < (sHosted ? 5000 : 20000)) return -1;
  char url[160];
  snprintf(url, sizeof(url), "/c3/ch/%s/firmware.json?b=%s&t=%lu", sChan, sId, (unsigned long)millis());
  if (!openUrl(tls, http, url)) return 0;
  http.setUserAgent(LINK_UA);
  http.setConnectTimeout(8000);
  http.setTimeout(8000);
  int code = http.GET();
  if (code != 200) {
    char e[48] = "";
    if (code < 0 && !sHosted) tls.lastError(e, sizeof(e));
    http.end();
    if (code == 404) return 2;
    if (code < 0) { if (sHosted) gPlain.stop(); else tls.stop(); }
    Serial.printf("[link] firmware.json: %d %s\n", code, e);
    return (strstr(e, "alloc") || strstr(e, "ALLOC")) ? -1 : 0;
  }
  String body = http.getString();
  http.end();
  JsonDocument d;
  if (deserializeJson(d, body)) return 0;
  strlcpy(fw.name, d["name"] | "?", sizeof(fw.name));
  strlcpy(fw.elf, d["elf"] | "", sizeof(fw.elf));
  strlcpy(fw.path, d["path"] | "", sizeof(fw.path));
  strlcpy(fw.md5, d["md5"] | "", sizeof(fw.md5));
  strlcpy(fw.app, d["app"] | "", sizeof(fw.app));
  strlcpy(fw.sel, d["sel"] | "", sizeof(fw.sel));
  fw.size = d["size"] | 0;
  if (sLauncher) strlcpy(sIconGot, d["icon"] | "", sizeof(sIconGot));
  return 1;
}

// how the board is, to error.blue (POST /api/c3/status, src/c3.js): seen from afar, e.g. by Claude in a chat,
// and on error.blue/c3 (which app runs, an install's progress: inst + pct, why one failed: err / fail, a build that
// was rolled back: bad)
static void postStatus(WiFiClientSecure& tls, HTTPClient& http, const char* inst = nullptr, int pct = -1, const char* err = nullptr) {
  if (ESP.getMaxAllocHeap() < (sHosted ? 5000 : 20000)) return;
  JsonDocument d;
  d["id"] = sId; d["name"] = sName; d["app"] = sApp; d["build"] = sBuild; d["chan"] = sChan;
  if (!sHosted) { d["ssid"] = WiFi.SSID(); d["bssid"] = WiFi.BSSIDstr(); }   // (not over plain HTTP)
  d["wch"] = WiFi.channel(); d["rssi"] = WiFi.RSSI();
  d["ip"] = sIp; d["up"] = millis() / 1000; d["heap"] = ESP.getFreeHeap(); d["diag"] = sDiag[sDiagCur];
  if (inst) { d["inst"] = inst; d["pct"] = pct; }
  if (err && err[0]) d["err"] = err;
  if (R.err[0]) d["fail"] = R.err;
  if (sBad[0]) d["bad"] = sBad;
  if (sCrash[0]) d["crash"] = sCrash;
  d["rst"] = sRst;
  d["link"] = sStatus;
  String body;
  serializeJson(d, body);
  if (!openUrl(tls, http, "/api/c3/status")) return;
  http.setUserAgent(LINK_UA);
  http.setConnectTimeout(8000);
  http.setTimeout(8000);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(body);
  if (code > 0) http.getString(); else if (sHosted) gPlain.stop(); else tls.stop();
  http.end();
}

static void markValid() {
  if (sValidated) return;
  esp_ota_mark_app_valid_cancel_rollback();
  sValidated = true;
  Serial.println("[link] this build is good: kept");
}

// ------------------------------------------------------------------ install (runs in begin(), before the app)
static uint8_t dlBuf[1024];
static WiFiClientSecure* gStls = nullptr;          // a second HTTPS connection, for the progress (the app isn't
static HTTPClient* gShttp = nullptr;               // running yet: the memory is there)
static void progress(int pct, const char* err = nullptr) {
  if (gStls && gShttp && WiFi.status() == WL_CONNECTED) postStatus(*gStls, *gShttp, R.name, pct, err);
}
static bool install(const char* path, uint32_t size, const char* md5, const char* name, char* err, size_t en) {
  WiFiClientSecure tls;
  tls.setCACert(LINK_ROOT_CAS);
  HTTPClient http;
  String url = String("https://") + LINK_HOST + path;
  if (!http.begin(tls, url)) { snprintf(err, en, "BAD PATH"); return false; }
  http.setUserAgent(LINK_UA);
  http.setConnectTimeout(10000);
  http.setTimeout(15000);
  int code = http.GET();
  if (code != 200) { snprintf(err, en, "HTTP %d", code); http.end(); return false; }
  int len = http.getSize();
  if (len > 0 && (uint32_t)len != size) { snprintf(err, en, "SIZE %d<>%u", len, (unsigned)size); http.end(); return false; }
  if (!Update.begin(size, U_FLASH)) { snprintf(err, en, "%s", Update.errorString()); http.end(); return false; }
  if (md5[0]) Update.setMD5(md5);
  NetworkClient* s = http.getStreamPtr();
  uint32_t got = 0, lastData = millis();
  int lastPct = -1, posted = 0;
  char l2[20];
  while (got < size) {
    size_t avail = s->available();
    if (avail) {
      size_t want = avail;
      if (want > sizeof(dlBuf)) want = sizeof(dlBuf);
      if (want > size - got) want = size - got;
      int n = s->read(dlBuf, want);
      if (n <= 0) continue;
      if (Update.write(dlBuf, n) != (size_t)n) { snprintf(err, en, "%s", Update.errorString()); Update.abort(); http.end(); return false; }
      got += n;
      lastData = millis();
      int pct = (int)((uint64_t)got * 100 / size);
      if (pct != lastPct && (pct % 2 == 0 || pct == 100)) {
        lastPct = pct;
        snprintf(l2, sizeof(l2), "%u / %u KB", (unsigned)(got / 1024), (unsigned)(size / 1024));
        draw("UPDATING", name, l2, "", "", pct);
        if (hPaint) hPaint("INSTALL", name, pct);
        led(pct & 2);
      }
      if (pct >= posted + 20 && pct < 100) { posted = pct - pct % 20; progress(posted); }
    } else {
      if (!s->connected() && !s->available()) { snprintf(err, en, "CUT OFF AT %u%%", (unsigned)(got * 100 / size)); Update.abort(); http.end(); return false; }
      if (millis() - lastData > 15000) { snprintf(err, en, "TIMEOUT"); Update.abort(); http.end(); return false; }
      delay(2);
    }
  }
  http.end();
  if (!Update.end()) { snprintf(err, en, "%s", Update.errorString()); return false; }   // checks the MD5 too
  return true;
}

// ------------------------------------------------------------------ PHONE SETUP (runs in begin(), before the app)
static WebServer* gWeb = nullptr;
static char jSsid[33], jPass[65], gMsg[80] = "";
static bool joining = false, joinedOk = false;
static uint32_t joinAt = 0;
struct Net { char ssid[33]; int8_t rssi; bool open; };
static Net nets[16];
static int netN = 0;
static bool scanning = false;
static uint32_t scanAt = 0;

static void scanStart() { if (!scanning && WiFi.scanNetworks(true, false) == WIFI_SCAN_RUNNING) { scanning = true; scanAt = millis(); } }
static void scanCheck() {
  if (!scanning) return;
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return;
  scanning = false;
  if (n < 0) return;
  netN = 0;
  for (int i = 0; i < n; i++) {
    String s = WiFi.SSID(i);
    if (!s.length()) continue;
    int k = 0;
    for (; k < netN; k++) if (s == nets[k].ssid) break;
    if (k < netN) { if (WiFi.RSSI(i) > nets[k].rssi) nets[k].rssi = WiFi.RSSI(i); continue; }
    if (netN == 16) continue;
    strlcpy(nets[netN].ssid, s.c_str(), sizeof(nets[netN].ssid));
    nets[netN].rssi = WiFi.RSSI(i);
    nets[netN].open = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
    netN++;
  }
  for (int a = 0; a < netN; a++)
    for (int b = a + 1; b < netN; b++)
      if (nets[b].rssi > nets[a].rssi) { Net t = nets[a]; nets[a] = nets[b]; nets[b] = t; }
  WiFi.scanDelete();
}

static void pageInfo() {
  JsonDocument d;
  d["state"] = joining ? "JOINING" : (WiFi.status() == WL_CONNECTED ? "ON" : "NOT SET");
  d["msg"] = gMsg;
  d["ssid"] = sSsid;
  d["name"] = sName;
  d["chan"] = sChan;
  d["id"] = sId;
  d["app"] = sApp;
  d["build"] = sBuild;
  JsonArray a = d["nets"].to<JsonArray>();
  for (int i = 0; i < netN; i++) { JsonObject o = a.add<JsonObject>(); o["ssid"] = nets[i].ssid; o["rssi"] = nets[i].rssi; o["open"] = nets[i].open; }
  String out;
  serializeJson(d, out);
  gWeb->sendHeader("Cache-Control", "no-store");
  gWeb->send(200, "application/json", out);
}
static void reply(const char* msg) {
  JsonDocument d; d["ok"] = true; d["msg"] = msg;
  String out; serializeJson(d, out);
  gWeb->send(200, "application/json", out);
}
static void pageSave() {
  String ssid = gWeb->arg("ssid"), pass = gWeb->arg("pass"), name = gWeb->arg("name"), chan = gWeb->arg("chan");
  name.trim();
  if (name.length()) strlcpy(sName, name.c_str(), sizeof(sName));
  chan.trim();
  chan.toLowerCase();
  bool ok = chan.length() > 0;
  for (size_t i = 0; i < chan.length(); i++) if (!isalnum((uint8_t)chan[i]) && chan[i] != '-' && chan[i] != '_') ok = false;
  if (ok) strlcpy(sChan, chan.c_str(), sizeof(sChan));
  hostFromName();
  saveCfg();
  ssid.trim();
  if (!ssid.length()) { reply("SAVED. PICK A WIFI NETWORK TOO."); return; }
  if (!pass.length() && ssid == sSsid) pass = sPass;
  strlcpy(jSsid, ssid.c_str(), sizeof(jSsid));
  strlcpy(jPass, pass.c_str(), sizeof(jPass));
  snprintf(gMsg, sizeof(gMsg), "JOINING %s ... WATCH THE LITTLE SCREEN", jSsid);
  reply(gMsg);
  joining = true;
  joinAt = millis();
  WiFi.disconnect(false);
  wifiJoin(jSsid, jPass);
}

// true = WiFi works now; false = skipped with the BOOT button
static bool phoneSetup() {
#ifdef LINK_SIM
  Serial.println("[sim] PHONE SETUP"); return false;
#endif
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP_STA);
  WiFi.setHostname(sHost);
  WiFi.softAP(sAp);
  delay(200);
  DNSServer dns;
  dns.start(53, "*", WiFi.softAPIP());
  WebServer web(80);
  gWeb = &web;
  web.on("/", HTTP_GET, [] { gWeb->sendHeader("Cache-Control", "no-store"); gWeb->send_P(200, "text/html; charset=utf-8", LINK_PAGE); });
  web.on("/info.json", HTTP_GET, pageInfo);
  web.on("/save", HTTP_POST, pageSave);
  web.on("/scan", HTTP_POST, [] { scanStart(); reply("SCANNING"); });
  web.onNotFound([] { gWeb->sendHeader("Location", "http://192.168.4.1/", true); gWeb->send(302, "text/plain", ""); });   // every address leads to the page
  web.begin();
  scanStart();
  Serial.printf("[link] PHONE SETUP: join WiFi %s, open 192.168.4.1\n", sAp);
  bool done = false, skipped = false;
  uint32_t lastDraw = 0, okAt = 0, btnAt = 0;
  bool btnWas = true;                              // BOOT may still be held from choosing this: letting go is not a click
  btnAt = millis() - 60000;
  uint32_t badAt = 0, seenAt = millis();
  joining = false; joinedOk = false; gMsg[0] = 0;
  while (!done) {
    dns.processNextRequest();
    web.handleClient();
    if (usbLook) usbLook();
    scanCheck();
    uint32_t now = millis();
    if (!joining && !joinedOk && !scanning && now - scanAt > 30000) scanStart();
    if (joining) {
      if (WiFi.status() == WL_CONNECTED) {
        joining = false; joinedOk = true; okAt = now;
        strlcpy(sSsid, jSsid, sizeof(sSsid));
        strlcpy(sPass, jPass, sizeof(sPass));
        saveCfg();
        if (sLauncher) netsAdd(sSsid, sPass);
        snprintf(gMsg, sizeof(gMsg), "CONNECTED TO %s (%s). THE BOARD STARTS ITS APP NOW.", sSsid, WiFi.localIP().toString().c_str());
        Serial.printf("[link] WiFi OK: %s\n", WiFi.localIP().toString().c_str());
      } else if (now - joinAt > 20000) {
        joining = false;
        snprintf(gMsg, sizeof(gMsg), "COULD NOT JOIN %s. WRONG PASSWORD, OR TOO FAR AWAY?", jSsid);
        WiFi.disconnect(false);
        badAt = now | 1;
      }
    }
    if (WiFi.softAPgetStationNum() || joining) seenAt = now;
    if (sLauncher && sSsid[0] && now - seenAt > 300000) { done = true; skipped = true; }   // nobody came: on with the saved WiFi
    if (joinedOk && now - okAt > 4000) done = true;          // give the phone a moment to see "CONNECTED"
    bool btn = digitalRead(BOOT_PIN) == LOW;                 // click BOOT = carry on without WiFi
    if (btn && !btnWas) btnAt = now;
    if (!btn && btnWas && now - btnAt > 40 && now - btnAt < (sLauncher ? 30000 : 1500) && !joining) { done = true; skipped = true; }
    btnWas = btn;
    if (now - lastDraw > 400) {
      lastDraw = now;
      if (hPaint) hPaint(joinedOk ? "WIFIOK" : joining ? "JOIN" : badAt && now - badAt < 9000 ? "BADPASS" : WiFi.softAPgetStationNum() ? "PHONE" : "SETUP", joining ? jSsid : sAp, -1);
      if (joinedOk) draw("WIFI OK", sSsid, WiFi.localIP().toString().c_str(), "", "STARTING APP...");
      else if (joining) { char l[20]; snprintf(l, sizeof(l), "%us", (unsigned)((now - joinAt) / 1000)); draw("JOINING WIFI", jSsid, l, "", ""); }
      else draw("PHONE SETUP", "JOIN WIFI:", sAp, "OPEN 192.168.4.1", gMsg[0] ? "TRY AGAIN" : "BOOT = SKIP");
    }
    delay(5);
  }
  web.stop();
  dns.stop();
  gWeb = nullptr;
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  if (skipped) Serial.println("[link] PHONE SETUP skipped");
  return !skipped;
}

// ------------------------------------------------------------------ the link task (runs next to the app)
static bool bootOutput() { return (REG_READ(GPIO_ENABLE_REG) >> BOOT_PIN) & 1; }   // app drives GPIO9 itself: no button

static void requestUpdate(const Fw& fw) {
  R.mode = M_UPDATE;
  strlcpy(R.path, fw.path, sizeof(R.path));
  R.size = fw.size;
  strlcpy(R.md5, fw.md5, sizeof(R.md5));
  strlcpy(R.name, fw.name, sizeof(R.name));
  strlcpy(R.elf, fw.elf, sizeof(R.elf));
  Serial.printf("[link] new build on '%s': %s %.8s (%u bytes) -> restarting to install\n", sChan, fw.name, fw.elf, (unsigned)fw.size);
  Serial.flush();
  delay(100);
  ESP.restart();
}

// LAUNCHER board: a new send (another "sel" time), or a new build of the app that is in the slot. An app picked on the
// board itself (the launcher's menu) stays until something new is sent.
static bool hostWants(const Fw& fw) {
  if (!strcmp(fw.elf, hElf)) return false;
  return strcmp(fw.sel, hSel) != 0 || !strcmp(fw.app, hApp);
}
static bool wanted(const Fw& fw) {
  if (fw.size == 0 || !fw.path[0] || strlen(fw.elf) < 16) return false;
  if (sLauncher || sHosted) return !(R.failN >= 4 && !strncmp(fw.elf, R.failElf, 16)) && hostWants(fw);
  if (!strncmp(fw.elf, sElf, 64)) return false;                         // that's this build
  if (sBad[0] && !strncmp(fw.elf, sBad, 16)) return false;              // rolled back before: don't again
  if (R.failN >= 3 && !strncmp(fw.elf, R.failElf, 16)) return false;   // download failed 3 times
  return true;
}

static void linkMake() {
  if (gTls) return;
  gTls = new WiFiClientSecure;
  gTls->setCACert(LINK_ROOT_CAS);
  gHttp = new HTTPClient;
  gHttp->setReuse(true);                  // keep the HTTPS connection: no new handshake every 20 s
}
// An app of the launcher: when its WiFi is gone, weak or leads nowhere, look round and go to the strongest one the board
// knows (NVS `nets`), and keep that as the first for the next start. (1 January: board 1 stayed on a far-off WiFi all night
// while the one next to it was fine.) Runs in the link task: the app goes on. minGain: only for one that is so much stronger (dB).
static bool roam(bool leave, int minGain) {
  JsonDocument d; netsGet(d);
  JsonArray a = d.as<JsonArray>();
  bool was = WiFi.status() == WL_CONNECTED;
  if (a.size() < 1 || (was && a.size() < 2)) return false;
  int now = was ? WiFi.RSSI() : -999;
  String cur = was ? WiFi.SSID() : String();
  if (!was) { WiFi.disconnect(false); vTaskDelay(pdMS_TO_TICKS(100)); }      // (a join that is still trying keeps the radio from looking round)
  int n = WiFi.scanNetworks();
  if (n <= 0) { WiFi.scanDelete(); if (!was && sSsid[0]) wifiJoin(sSsid, sPass); return false; }
  bool tried[NETS_MAX] = {};
  bool ok = false, left = false;
  for (int t = 0; t < 3 && !ok; t++) {
    int best = -1, rssi = -999, k = 0;
    for (JsonArray e : a) {
      if (k >= NETS_MAX) break;
      const char* name = e[0] | "";
      if (!tried[k] && !(was && cur == name)) for (int i = 0; i < n; i++) if (WiFi.SSID(i) == name && WiFi.RSSI(i) > rssi) { best = k; rssi = WiFi.RSSI(i); }
      k++;
    }
    if (best < 0 || (was && !leave && rssi < now + minGain)) break;
    tried[best] = true;
    char ssid[33], pass[65];
    strlcpy(ssid, a[best][0] | "", sizeof(ssid)); strlcpy(pass, a[best][1] | "", sizeof(pass));
    Serial.printf("[link] WiFi: %d dBm here, trying another of %d dBm\n", now, rssi);
    WiFi.disconnect(false); vTaskDelay(pdMS_TO_TICKS(100));
    left = true;
    wifiJoin(ssid, pass);
    if (wifiWait(10000)) {
      bool other = strcmp(sSsid, ssid);
      strlcpy(sSsid, ssid, sizeof(sSsid)); strlcpy(sPass, pass, sizeof(sPass));
      if (other) saveCfg();
      ok = true;
    }
  }
  WiFi.scanDelete();
  if (!ok && (left || !was) && sSsid[0]) { WiFi.disconnect(false); vTaskDelay(pdMS_TO_TICKS(100)); wifiJoin(sSsid, sPass); }   // back to the one it had
  return ok;
}
static void linkTask(void*) {
  linkMake();
  WiFiClientSecure& tls = *gTls;
  HTTPClient& http = *gHttp;
  uint32_t nextPoll = 0, heldAt = 0, joinTry = millis(), statusAt = 8000;
  int memFails = 0;
  uint32_t goodAt = millis(), badAt = 0;
  bool retried = false;
  for (;;) {
    uint32_t now = millis();
    bool up = WiFi.status() == WL_CONNECTED;
    if (up && !sOnline) {
      sOnline = true;
      strlcpy(sIp, WiFi.localIP().toString().c_str(), sizeof(sIp));
      Serial.printf("[link] online: %s  (channel %s)\n", sIp, sChan);
      if (!sPreOk || now > 20000) nextPoll = now + 1500;    // checked just before the app: the next one in 20 s
      else nextPoll = now + POLL_MS;
    } else if (!up && sOnline) { sOnline = false; sIp[0] = 0; }
    static uint32_t downAt = 0, weakAt = 0, lookAt = 0;   // (badAt: since when error.blue can't be reached)
    static int weakN = 0;
    if (up) downAt = 0; else if (!downAt) downAt = now | 1;
    if (sHosted) {
      if (!up && now - downAt > 12000 && now - joinTry > 20000) { roam(false, 0); joinTry = millis(); continue; }
      if (up) {
        bool dead = badAt && now - badAt > 90000;          // WiFi, but nothing comes of it
        if (!dead && WiFi.RSSI() > -76) weakAt = 0; else if (!weakAt) weakAt = now | 1;
        if (weakAt && !sHold && now - weakAt > 30000 && (!lookAt || now - lookAt > (weakN < 5 ? 60000u : 600000u))) {   // looked in vain five times: less often
          weakN = roam(dead, 8) ? 0 : weakN + 1;
          lookAt = millis() | 1; weakAt = 0;
          badAt = 0;
          continue;
        }
      }
    } else
    if (!up && sSsid[0] && now - joinTry > 30000) { joinTry = now; WiFi.disconnect(false); wifiJoin(sSsid, sPass); }
    if (!sSsid[0]) setStatus("NO WIFI SET");
    else if (!up) setStatus("WIFI JOINING");
    if (R.crashes && now > STABLE_MS) R.crashes = 0;
    R.tUp = now;
    if (!sValidated && now > TRUST_AFTER_MS) markValid();
    if (!sValidated && sPreOk && now > VALID_AFTER_MS) markValid();   // reached error.blue before the app, ran 10 s

#ifndef LINK_SIM
    if (!bootOutput()) {                  // hold BOOT 3 s → PHONE SETUP
      if (gpio_get_level((gpio_num_t)BOOT_PIN) == 0) {
        if (!heldAt) heldAt = now ? now : 1;
        else if (now - heldAt > (sHosted ? HOLD_HOME_MS : HOLD_SETUP_MS)) {
          Serial.println(sHosted ? "[link] BOOT held: LAUNCHER" : "[link] BOOT held: PHONE SETUP");
          if (sHosted) {                               // the blue LED: let go now (BOOT held at a start is flash mode)
            led(true);
            while (gpio_get_level((gpio_num_t)BOOT_PIN) == 0) vTaskDelay(pdMS_TO_TICKS(20));
          }
          R.mode = sHosted ? M_HOME : M_SETUP;
          delay(50);
          ESP.restart();
        }
      } else heldAt = 0;
    } else heldAt = 0;
#endif

    if (up && (int32_t)(now - nextPoll) >= 0) {
      nextPoll = now + POLL_MS;
      Fw fw;
      int r = fetchFw(tls, http, fw);
      if (r == 1 || r == 2) {
        memFails = 0;
        if (sBootChk) { sBootChk = false; putBool("bootchk", false); }
        if (now > VALID_AFTER_MS) markValid();
        else nextPoll = now + (VALID_AFTER_MS - now) + 500;   // come back right after 10 s to mark it good
        setStatus(r == 2 ? "ONLINE (NO FW)" : "ONLINE");
      } else if (r == -1) {
        setStatus("ONLINE (LOW MEM)");
        ++memFails;
        if (!sHosted && memFails == 3 && !sBootChk) { sBootChk = true; putBool("bootchk", true); }   // check at next start then
      } else {
        setStatus("ERROR.BLUE?");
        if (!retried) { retried = true; nextPoll = now + 1500; }   // a kept-alive connection the server had closed: try again now
      }
      if (r > 0) goodAt = now;
      if (r != 0) badAt = 0; else if (!badAt) badAt = now | 1;
      // on WiFi, but error.blue out of an app's reach for half an hour: the launcher looks instead
      if (sHosted && now - goodAt > 1800000 && !sHold) { R.mode = M_CHECK; delay(50); ESP.restart(); }
      if (r != 0) retried = false;
      if (r == 1 && wanted(fw)) {
        if (sHold) { setStatus("UPDATE WAITING"); nextPoll = now + 2000; }
        else { markValid(); requestUpdate(fw); }
      }
    }
    if (up && (int32_t)(now - statusAt) >= 0 && (int32_t)(nextPoll - now) > 3000) { statusAt = now + STATUS_MS; postStatus(tls, http); }
    static bool wasOpen = false;
    bool open = tls.connected();
    if (open && !sKeep && ESP.getFreeHeap() < KEEP_HEAP && (int32_t)(nextPoll - now) > 1000 && (int32_t)(statusAt - now) > 1000) {
      http.end();
      tls.stop();                         // short of memory: give the ~35 KB back until the next check
      open = false;
    }
    if (open != wasOpen) wasOpen = open;
#ifdef LINK_SIM                                    // an app that crashes at once, three starts long; then it goes home
    static bool said = false;
    if (sHosted && !said) { said = true; Serial.printf("[sim] hosted app runs, crashes %d\n", R.crashes); }
    if (sHosted && now > 2500) { if (R.crashes < 2) abort(); Serial.println("[sim] app: home()"); ErrorLink::home(); }
#endif
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

// ------------------------------------------------------------------ crashes: what, where, which app
// The Arduino core's panic hook (a crash, abort(), a stack overflow, a watchdog) runs this first: a few words for
// the next start, in RTC memory. No flash writes, no locks.
static void rtcCopy(char *dst, const char *src, int n) {
  int i = 0;
  uint32_t a = (uint32_t)src;                      // flash text constants or RAM, nothing else
  bool ok = (a >= 0x3C000000u && a < 0x3C800000u) || (a >= 0x3FC80000u && a < 0x3FCE0000u);
  if (ok) for (; i < n - 1 && src[i]; i++) dst[i] = src[i];
  dst[i] = 0;
}
static void onPanic(arduino_panic_info_t *info, void *) {
  if (R.cMagic == CRASH_MAGIC || !info) return;
  rtcCopy(R.cBuild, sBuild, sizeof(R.cBuild));
  rtcCopy(R.cApp, sApp, sizeof(R.cApp));
  rtcCopy(R.cWhy, info->reason, sizeof(R.cWhy));
  TaskHandle_t t = xTaskGetCurrentTaskHandle();
  rtcCopy(R.cTask, t ? pcTaskGetName(t) : "?", sizeof(R.cTask));
  R.cPc = (uint32_t)info->pc;
  R.cUp = (uint32_t)(esp_timer_get_time() / 1000);
  memset(R.cStack, 0, sizeof(R.cStack));
  int n = 0;
  for (int i = 1; i < (int)info->backtrace_len && n < 8; i++) R.cStack[n++] = info->backtrace[i];   // [0] is the stack pointer
  R.cMagic = CRASH_MAGIC;
}
static const char *rstName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON: return "POWER ON";
    case ESP_RST_EXT: return "RST PIN";
    case ESP_RST_SW: return "RESTART";
    case ESP_RST_PANIC: return "CRASH";
    case ESP_RST_INT_WDT: return "INT WDT";
    case ESP_RST_TASK_WDT: return "TASK WDT";
    case ESP_RST_WDT: return "WDT";
    case ESP_RST_DEEPSLEEP: return "DEEP SLEEP";
    case ESP_RST_BROWNOUT: return "BROWNOUT";
    case ESP_RST_USB: return "USB";
    case ESP_RST_JTAG: return "JTAG";
    default: return "OTHER";
  }
}
// at a start: what the crash record (or the reset reason) says about the start before, kept in NVS "crash"
static void noteCrash(esp_reset_reason_t rr, bool rolledBack, const char *badBuild, bool rtcOk) {
  char c[sizeof(sCrash)];
  c[0] = 0;
  bool rec = rtcOk && R.cMagic == CRASH_MAGIC && R.cBuild[8] == 0 && R.cWhy[sizeof(R.cWhy) - 1] == 0;
  if (rec) {
    int n = snprintf(c, sizeof(c), "%s %s: %s pc %08lx in %s after %.1f s; stack",
                     R.cApp[0] ? R.cApp : "?", R.cBuild, R.cWhy[0] ? R.cWhy : "?", (unsigned long)R.cPc,
                     R.cTask, R.cUp / 1000.f);
    for (int i = 0; i < 8 && R.cStack[i] && n < (int)sizeof(c) - 10; i++) n += snprintf(c + n, sizeof(c) - n, " %08lx", (unsigned long)R.cStack[i]);
  } else if (rolledBack || rr == ESP_RST_BROWNOUT || rr == ESP_RST_INT_WDT || rr == ESP_RST_TASK_WDT || rr == ESP_RST_WDT) {
    int n = snprintf(c, sizeof(c), "%s %s: %s", rolledBack ? "TRIAL BUILD" : "BUILD",
                     rolledBack ? badBuild : (rtcOk && R.tBuild[0] && !R.tBuild[8] ? R.tBuild : "?"), rstName(rr));
    if (rtcOk && rr != ESP_RST_POWERON) snprintf(c + n, sizeof(c) - n, " after %.1f s", R.tUp / 1000.f);
    else if (rr == ESP_RST_POWERON) snprintf(c + n, sizeof(c) - n, " (unplugged, RST, or the power dipped)");
  }
  if (rolledBack) { size_t l = strlen(c); snprintf(c + l, sizeof(c) - l, " (rolled back)"); }
  if (!c[0]) return;
  strlcpy(sCrash, c, sizeof(sCrash));
  putStr("crash", sCrash);
  Serial.printf("[link] last crash: %s\n", sCrash);
}

// The Arduino core asks this when a new build boots "pending": true = we decide later (markValid above).
extern "C" bool verifyRollbackLater() { static const char* volatile mark = LINK_SLOT_MARK; return mark != nullptr; }

// ------------------------------------------------------------------ LAUNCHER boards (esp32/C3Launcher)
// The launcher sits in the first app slot and stays there; the app it runs is in the second. The launcher starts the app
// "on trial" and nobody ever ends the trial: so after ANY restart (power, RST, a crash, ESP.restart()) the bootloader
// goes back to the launcher by itself. No app can lock the launcher out, not even one that crashes at once.
// The launcher then starts the app again, or installs a new one first. New launchers come over USB only.
static void elfOf(const esp_partition_t* p, char out[65]) {
  esp_app_desc_t d;
  out[0] = 0;
  if (p && esp_ota_get_partition_description(p, &d) == ESP_OK) hex(d.app_elf_sha256, 32, out);
}
static const esp_partition_t* slot(int n) {
  return esp_partition_find_first(ESP_PARTITION_TYPE_APP, n ? ESP_PARTITION_SUBTYPE_APP_OTA_1 : ESP_PARTITION_SUBTYPE_APP_OTA_0, nullptr);
}
static void hostLoad() {                           // what the launcher noted: the app in the slot, the last one sent
  strlcpy(hApp, getStr("lapp").c_str(), sizeof(hApp));
  strlcpy(hName, getStr("lname").c_str(), sizeof(hName));
  strlcpy(hSel, getStr("lsel").c_str(), sizeof(hSel));
  if (sLauncher) strlcpy(hIcon, getStr("licon").c_str(), sizeof(hIcon));
  char e[65];
  elfOf(slot(1), e);
  strlcpy(hElf, getStr("lelf").c_str(), sizeof(hElf));
  if (!hElf[0] || strcmp(e, hElf)) hApp[0] = hName[0] = hElf[0] = hIcon[0] = 0;   // nothing, or half an install
}
static bool hostedNow() {                          // did the launcher start this program?
  const esp_partition_t* run = esp_ota_get_running_partition();
  if (!run || run->subtype != ESP_PARTITION_SUBTYPE_APP_OTA_1) return false;
  String h = getStr("host");
  char e[65];
  elfOf(slot(0), e);
  return h.length() == 64 && h == e;
}

// ------------------------------------------------------------------ begin()
namespace ErrorLink {

static void ids(const char* appName) {
  strlcpy(sApp, appName ? appName : "?", sizeof(sApp));
  strlcpy(sRst, rstName(esp_reset_reason()), sizeof(sRst));
  uint8_t mac[6];
  esp_efuse_mac_get_default(mac);
  snprintf(sId, sizeof(sId), "%02X%02X", mac[4], mac[5]);
  snprintf(sAp, sizeof(sAp), "ERROR-LINK-%s", sId);
  hex(esp_app_get_description()->app_elf_sha256, 32, sElf);
  memcpy(sBuild, sElf, 8); sBuild[8] = 0;
}
static void rtcStart() {
  if (R.magic != RTC_MAGIC) { memset(&R, 0, sizeof(R)); R.magic = RTC_MAGIC; }
}
// an app the launcher started: no waiting, no checks of its own: WiFi and the link task, and the app goes on
static void beginHosted() {
  loadCfg();
  strlcpy(sCrash, getStr("crash").c_str(), sizeof(sCrash));
  hostLoad();
  hostFromName();
  pinMode(BOOT_PIN, INPUT_PULLUP);
  if (LED_PIN >= 0) pinMode(LED_PIN, OUTPUT);
  led(false);
  rtcStart();
  R.mode = M_NONE;
  R.cMagic = 0;
  set_arduino_panic_handler(onPanic, nullptr);
  memcpy(R.tBuild, sBuild, sizeof(R.tBuild));
  R.tUp = 0;
  sKeep = false;                                   // the HTTPS connection only while it is used: apps need the memory
  Serial.printf("\n[link] %s  build %s  board %s  channel %s  (started by the launcher)\n", sApp, sBuild, sId, sChan);
  wifiStart();
  xTaskCreate(linkTask, "elink", 9216, nullptr, 1, nullptr);
}
void home() {
  rtcStart();
  R.mode = sHosted ? M_HOME : M_NONE;
  delay(50);
  ESP.restart();
}
bool hosted() { return sHosted; }

// ---- the launcher's own side
// the saved WiFi isn't there: look which of the known ones are, and take the strongest that lets us in
static bool netsPick(uint32_t ms) {
  JsonDocument d; netsGet(d);
  JsonArray a = d.as<JsonArray>();
  WiFi.disconnect(false); delay(100);
  int n = WiFi.scanNetworks();
  bool tried[NETS_MAX + 1] = {};
  for (int t = 0; t < 3; t++) {
    int best = -1, rssi = -999, k = 0;
    for (JsonArray e : a) {
      if (k > NETS_MAX) break;
      for (int i = 0; i < n; i++) if (!tried[k] && WiFi.SSID(i) == (const char*)(e[0] | "") && WiFi.RSSI(i) > rssi) { best = k; rssi = WiFi.RSSI(i); }
      k++;
    }
    if (best < 0) break;
    tried[best] = true;
    char ssid[33], pass[65];
    strlcpy(ssid, a[best][0] | "", sizeof(ssid)); strlcpy(pass, a[best][1] | "", sizeof(pass));
    Serial.printf("[launcher] WiFi: trying %s (%d dBm)\n", ssid, rssi);
    wifiJoin(ssid, pass);
    if (wifiWait(ms)) {
      strlcpy(sSsid, ssid, sizeof(sSsid)); strlcpy(sPass, pass, sizeof(sPass));
      saveCfg(); netsAdd(sSsid, sPass);
      WiFi.scanDelete();
      return true;
    }
    WiFi.disconnect(false); delay(100);
  }
  WiFi.scanDelete();
  if (sSsid[0]) wifiJoin(sSsid, sPass);            // none: keep trying the last one
  return false;
}
static bool netUp(uint32_t ms) {
#ifdef LINK_SIM
  delay(300); return false;
#endif
  if (!sSsid[0]) return false;
  if (WiFi.status() != WL_CONNECTED) {
    static uint32_t pickAt = 0;
    bool pick = sLauncher && ms >= 1500 && (!pickAt || millis() - pickAt > 60000);   // (looking takes some seconds: not at every check of the menu)
    static bool first = true;
    if (first && sLauncher && ms >= 1500) {        // at the start: more than one known: the strongest, not the last one used
      first = false;
      JsonDocument l; netsGet(l);
      if (l.as<JsonArray>().size() > 1) { WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.setHostname(sHost); WiFi.setAutoReconnect(true); pickAt = millis() | 1; netsPick(9000); pick = false; }
    }
    if (WiFi.status() != WL_CONNECTED) wifiStart();
    if (!wifiWait(pick && ms > 6000 ? 6000 : ms)) {
      if (!pick) return false;
      pickAt = millis() | 1;
      if (!netsPick(9000)) return false;
    }
  }
  strlcpy(sIp, WiFi.localIP().toString().c_str(), sizeof(sIp));
  sOnline = true;
  linkMake();
  return true;
}
static bool hostInstall(const char* app, const char* name, const char* path, uint32_t size, const char* md5, const char* elf, const char* sel) {
  char err[48] = "NO WIFI";
  strlcpy(R.name, name, sizeof(R.name));
  draw("NEW APP", name, "WIFI...");
  if (hPaint) hPaint("INSTALL", name, 0);
  bool ok = netUp(20000);
  if (ok) {
    gStls = gTls; gShttp = gHttp;
    progress(0);
    putStr("lelf", "");                            // half an install is no app
    ok = install(path, size, md5, name, err, sizeof(err));
    // Update.end() made the app the one to boot: the launcher stays the one until it says START
    esp_ota_set_boot_partition(slot(0));
  }
  if (ok) {
    char e[65];
    elfOf(slot(1), e);
    if (strcmp(e, elf)) { ok = false; strcpy(err, "NOT THE BUILD IT SAID"); }
  }
  if (ok) {
    putStr("lapp", app); putStr("lname", name); putStr("lelf", elf);
    if (sel && sel[0]) putStr("lsel", sel);
    R.err[0] = 0; R.failN = 0; R.crashes = 0;
    progress(100);
    Serial.printf("[launcher] installed %s %.8s\n", name, elf);
  } else {
    if (strncmp(R.failElf, elf, 16)) { strlcpy(R.failElf, elf, sizeof(R.failElf)); R.failN = 0; }
    if (R.failN < 200) R.failN++;
    snprintf(R.err, sizeof(R.err), "%s: %s (%dx)", name, err, R.failN);
    progress(-1, err);
    Serial.printf("[launcher] install failed: %s\n", R.err);
    draw("INSTALL FAILED", name, err);
    if (hPaint) hPaint("FAILED", name, -1);
    delay(2500);
  }
  gStls = nullptr; gShttp = nullptr;
  led(false);
  hostLoad();
  return ok;
}

// ---- the page on the computer (error.blue/c3/flash) sets the WiFis over the USB cable, a line at a time. Passwords only go in, never out.
//   @CM?  ->  @CM {"chan", "name", "build", "nets": [names]}      @WIFI {"ssid", "pass"}  ->  @CM ...      @FORGET {"ssid"}  ->  @CM ...
//   @GO   ->  @JOINING, then @ONLINE {"ssid", "ip"} and on with the app, or @OFFLINE and it waits for another try
static void usbSay() {
  JsonDocument d, n; netsGet(n);
  d["chan"] = sChan; d["name"] = sName; d["build"] = sBuild;
  JsonArray a = d["nets"].to<JsonArray>();
  for (JsonArray e : n.as<JsonArray>()) a.add(e[0]);
  String s; serializeJson(d, s); Serial.println("@CM " + s);
}
static void usbLine(char* l) {
  char* arg = strchr(l, ' '); if (arg) *arg++ = 0;
  JsonDocument d; if (arg && deserializeJson(d, arg)) d.clear();
  const char* ssid = d["ssid"] | ""; const char* pass = d["pass"] | "";
  if (!strcmp(l, "@CM?")) { usbTalks = true; usbSay(); }
  else if (!strcmp(l, "@WIFI")) {
    if (!ssid[0] || strlen(ssid) > 32 || strlen(pass) > 64) { Serial.println("@BAD"); return; }
    netsAdd(ssid, pass);
    strlcpy(sSsid, ssid, sizeof(sSsid)); strlcpy(sPass, pass, sizeof(sPass));
    saveCfg(); usbSay();
  } else if (!strcmp(l, "@FORGET")) {
    netsForget(ssid);
    if (!strcmp(sSsid, ssid)) {                    // the one in use: the next on the list takes its place
      JsonDocument n; netsGet(n);
      strlcpy(sSsid, n[0][0] | "", sizeof(sSsid)); strlcpy(sPass, n[0][1] | "", sizeof(sPass));
      saveCfg();
    }
    usbSay();
  } else if (!strcmp(l, "@GO")) {
    Serial.println("@JOINING");
    WiFi.disconnect(false); delay(100);
    if (gWeb) WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA); wifiStart();
    bool ok = wifiWait(12000) || netsPick(9000);
    if (ok) {
      JsonDocument o; o["ssid"] = sSsid; o["ip"] = WiFi.localIP().toString();
      String s; serializeJson(o, s); Serial.println("@ONLINE " + s);
    } else Serial.println("@OFFLINE");
    Serial.flush(); delay(300);
    if (ok) { R.mode = M_CHECK; ESP.restart(); }
    if (gWeb) { R.mode = M_SETUP; ESP.restart(); }
  }
}
static void usbPoll() {
  static char b[240]; static int n = 0;
#if ARDUINO_USB_CDC_ON_BOOT                         // What the computer sent before Serial.begin() stays in the chip's buffer: begin() throws its signal away, and as long as
  static uint32_t stuck = 0;                       // it lies there nothing more comes in (31 December, the first board on the flash page). Empty it by hand.
  if (Serial.available() || !usb_serial_jtag_ll_rxfifo_data_available()) stuck = 0;
  else if (!stuck) stuck = millis() | 1;
  else if (millis() - stuck > 20) { uint8_t t[64]; usb_serial_jtag_ll_read_rxfifo(t, sizeof(t)); stuck = 0; }
#endif
  while (Serial.available()) {
    int c = Serial.read();
    if (c == '\n' || c == '\r') { b[n < 239 ? n : 239] = 0; if (n && n < 239 && b[0] == '@') usbLine(b); n = 0; }
    else if (n < 239) b[n++] = c;
  }
}
void launcherUsb() { usbPoll(); }

int launcherBegin(void (*paint)(const char*, const char*, int)) {
  Serial.begin(115200);
  sLauncher = true;
  usbLook = usbPoll;
  hPaint = paint;
  ids("LAUNCHER");
  loadCfg();
  strlcpy(sCrash, getStr("crash").c_str(), sizeof(sCrash));
  bool fresh = getStr("host") != sElf;             // the first start after an install over USB
#ifdef LAUNCH_BOARD                                // this installer is of one panel, CLOUD MATRIX 1, 2, ...: from now on the board is that one
  if (fresh) {
    if (LAUNCH_BOARD > 1) snprintf(sChan, sizeof(sChan), "launch%d", LAUNCH_BOARD); else strcpy(sChan, "launch");
    snprintf(sName, sizeof(sName), "CLOUD MATRIX %d", LAUNCH_BOARD);
    saveCfg();
  }
#endif
  { JsonDocument d; netsGet(d); if (!d.size()) netsAdd(sSsid, sPass); }   // the one it had before there was a list
  hostFromName();
  pinMode(BOOT_PIN, INPUT_PULLUP);
  if (LED_PIN >= 0) pinMode(LED_PIN, OUTPUT);
  led(false);
  esp_ota_mark_app_valid_cancel_rollback();
  if (getStr("host") != sElf) putStr("host", sElf);
#ifdef LINK_SIM                                    // what is in the slot counts as installed
  { char e[65]; elfOf(slot(1), e); putStr("lapp", "sim"); putStr("lname", "SIM APP"); putStr("lelf", e); }
#endif
  hostLoad();
  esp_reset_reason_t rr = esp_reset_reason();
  bool rtcOk = R.magic == RTC_MAGIC;
  if (rtcOk) noteCrash(rr, false, "", true);
  if (rr == ESP_RST_POWERON || rr == ESP_RST_EXT || rr == ESP_RST_USB || !rtcOk) { memset(&R, 0, sizeof(R)); R.magic = RTC_MAGIC; }
  bool crashed = rr == ESP_RST_PANIC || rr == ESP_RST_INT_WDT || rr == ESP_RST_TASK_WDT || rr == ESP_RST_WDT;
  // back by a plain restart, but the app never got as far as begin(): a crash too early for the crash handler
  if (rr == ESP_RST_SW && rtcOk && R.tUp == NOT_BEGUN && R.mode == M_NONE) crashed = true;
  R.tUp = 0;
  if (crashed && R.crashes < 200) R.crashes++;
  R.cMagic = 0;
  set_arduino_panic_handler(onPanic, nullptr);
  uint8_t mode = R.mode;
  R.mode = M_NONE;
  // an app without ErrorLink (no WiFi in it) leaves its wish in the flash instead (LinkSlot.h)
  P.begin("elink", false);
  uint8_t go = P.getUChar("go", 0);
  if (go) { P.putUChar("go", 0); if (mode == M_NONE) mode = go; }
  P.end();
  Serial.printf("\n[launcher] build %s  board %s  channel %s  %s  mode %d  crashes %d  app: %s %.8s\n",
                sBuild, sId, sChan, sRst, mode, R.crashes, hApp[0] ? hName : "none", hElf);
#if !defined(LINK_SIM) || defined(LINK_SIM_USB)
  if (fresh || rr == ESP_RST_USB) {                // restarted from the computer: its page may have WiFis for us
    uint32_t t0 = millis(), n = 0;
    while (millis() - t0 < (usbTalks ? 600000u : fresh ? 12000u : 5000u)) {
      if (Serial.available()) t0 = millis();
      usbPoll();
      if (digitalRead(BOOT_PIN) == LOW) break;     // BOOT: on without
      if (!usbTalks && ++n % 100 == 0) Serial.println("@HELLO");
      delay(5);
    }
  }
#endif
  if (mode == M_SETUP || (!sSsid[0] && mode == M_NONE && !crashed && !(rr == ESP_RST_SW && hApp[0]))) phoneSetup();
  if (mode == M_UPDATE) {                          // the app saw something new: launcherCheck() gets it
    if (strncmp(R.failElf, R.elf, 16)) { strlcpy(R.failElf, R.elf, sizeof(R.failElf)); R.failN = 0; }
    R.failN++;                                     // a try (hostInstall clears it): no restarting over and over
    return L_UPDATE;
  }
  if (mode == M_HOME || mode == M_SETUP) return L_MENU;
  if (R.crashes >= SAFE_CRASHES) return L_CRASHED;
  if (mode == M_CHECK || rr != ESP_RST_SW) return crashed ? L_START : L_CHECK;
  return hApp[0] ? L_START : L_CHECK;              // the app restarted itself
}
int launcherCheck(uint32_t waitMs) {
  if (!netUp(waitMs)) return -1;
  Fw fw;
  int r = fetchFw(*gTls, *gHttp, fw);
  if (r == 0) r = fetchFw(*gTls, *gHttp, fw);      // a connection the server had closed: once more
  setStatus(r == 1 ? "ONLINE" : r == 2 ? "ONLINE (NO FW)" : "ERROR.BLUE?");
  static uint32_t saidAt = 0;
  if (!saidAt || millis() - saidAt > STATUS_MS) { saidAt = millis(); postStatus(*gTls, *gHttp); }
  if (r != 1) return r == 2 ? 0 : -1;
  if (!strcmp(fw.elf, hElf) && strcmp(fw.sel, hSel)) { putStr("lsel", fw.sel); strlcpy(hSel, fw.sel, sizeof(hSel)); }
  static char icon[257];                           // the picture of the app sent here, for the panel
  bool want = wanted(fw);
  if (want || !strcmp(fw.app, hApp)) {
    strlcpy(icon, sIconGot, sizeof(icon));
    if (icon[0] && strcmp(icon, hIcon)) { putStr("licon", icon); strlcpy(hIcon, icon, sizeof(hIcon)); }
  }
  if (!want) return 0;
  return hostInstall(fw.app, fw.name, fw.path, fw.size, fw.md5, fw.elf, fw.sel) ? 1 : -1;
}
int launcherApps(LaunchApp* out, int max) {
  if (!netUp(100)) return -1;
  char url[96];
  snprintf(url, sizeof(url), "https://" LINK_HOST CB_LIST "/apps.json?t=%lu", (unsigned long)millis());
  if (!gHttp->begin(*gTls, url)) return -1;
  gHttp->setUserAgent(LINK_UA);
  gHttp->setTimeout(8000);
  int code = gHttp->GET();
  String body = code == 200 ? gHttp->getString() : String();
  gHttp->end();
  if (code != 200) { if (code < 0) gTls->stop(); return -1; }
  JsonDocument d;
  if (deserializeJson(d, body)) return -1;
  int n = 0;
  for (JsonObject a : d["apps"].as<JsonArray>()) {
    if (n >= max) break;
    strlcpy(out[n].id, a["id"] | "", sizeof(out[n].id));
    strlcpy(out[n].name, a["name"] | "", sizeof(out[n].name));
    strlcpy(out[n].build, a["build"] | "", sizeof(out[n].build));
    strlcpy(out[n].icon, a["icon"] | "", sizeof(out[n].icon));
    if (out[n].id[0]) n++;
  }
  return n;
}
bool launcherInstall(const LaunchApp& a) {
  if (!netUp(15000)) return false;
  char url[128];
  snprintf(url, sizeof(url), "https://" LINK_HOST CB_LIST "/apps/%s/firmware.json?t=%lu", a.id, (unsigned long)millis());
  if (!gHttp->begin(*gTls, url)) return false;
  gHttp->setUserAgent(LINK_UA);
  int code = gHttp->GET();
  String body = code == 200 ? gHttp->getString() : String();
  gHttp->end();
  JsonDocument d;
  if (code != 200 || deserializeJson(d, body)) { if (code < 0) gTls->stop(); return false; }
  putStr("licon", a.icon);
  return hostInstall(a.id, d["name"] | (const char*)a.name, d["path"] | "", d["size"] | 0u, d["md5"] | "", d["elf"] | "", "");
}
void launcherStart() {                             // the app: on trial, so the next restart is the launcher again
  R.mode = M_NONE;
  R.tUp = NOT_BEGUN;
  esp_err_t e = hElf[0] ? esp_ota_set_boot_partition(slot(1)) : ESP_ERR_NOT_FOUND;
  Serial.printf("[launcher] start %s: %s\n", hName, esp_err_to_name(e));
  Serial.flush();
  if (e != ESP_OK) return;
#ifndef LINK_SIM
  WiFi.disconnect(true);
#endif
  delay(60);
  ESP.restart();
}
void launcherSetup() { phoneSetup(); }
void launcherForgive() { R.crashes = 0; }
const char* launcherAppId() { return hApp; }
const char* launcherAppName() { return hName; }
const char* launcherAppBuild() { static char b[9]; memcpy(b, hElf, 8); b[8] = 0; return b; }
const char* launcherAppIcon() { return hIcon; }
const char* lastFail() { return R.err; }
void screen(const char* title, const char* l1, const char* l2, const char* l3, const char* l4, int pct) { draw(title, l1, l2, l3, l4, pct); }

void begin(const char* appName) {
  Serial.begin(115200);
  ids(appName);
  sHosted = hostedNow();
  if (sHosted) { beginHosted(); return; }

  esp_reset_reason_t rr = esp_reset_reason();
  bool rtcOk = R.magic == RTC_MAGIC;
  loadCfg();
  { String c = getStr("crash"); strlcpy(sCrash, c.c_str(), sizeof(sCrash)); }
  hostFromName();
  pinMode(BOOT_PIN, INPUT_PULLUP);
  if (LED_PIN >= 0) pinMode(LED_PIN, OUTPUT);
  led(false);

  const esp_partition_t* run = esp_ota_get_running_partition();
  esp_ota_img_states_t st;
  sValidated = !(esp_ota_get_state_partition(run, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY);

  // rolled back? remember the bad build so it isn't installed again
  bool rolledBack = false;
  const esp_partition_t* inv = esp_ota_get_last_invalid_partition();
  esp_app_desc_t bd;
  if (inv && esp_ota_get_partition_description(inv, &bd) == ESP_OK) {
    char b[17];
    hex(bd.app_elf_sha256, 8, b);
    if (strcmp(b, sBad)) { strcpy(sBad, b); putStr("bad", sBad); rolledBack = true; }
  }
  // what happened to the start before (a crash, a rollback): read before a power-on or RST start clears the record
  if (rtcOk || rolledBack) { char bb[9]; memcpy(bb, sBad, 8); bb[8] = 0; noteCrash(rr, rolledBack, bb, rtcOk); }

  if (rr == ESP_RST_POWERON || rr == ESP_RST_EXT || !rtcOk) { memset(&R, 0, sizeof(R)); R.magic = RTC_MAGIC; }
  bool crashed = rr == ESP_RST_PANIC || rr == ESP_RST_INT_WDT || rr == ESP_RST_TASK_WDT || rr == ESP_RST_WDT;
  if (crashed) R.crashes++;
  else if (rr != ESP_RST_SW) R.crashes = 0;
  if (rolledBack) R.crashes = 0;
  R.cMagic = 0;
  set_arduino_panic_handler(onPanic, nullptr);
  memcpy(R.tBuild, sBuild, sizeof(R.tBuild));
  R.tUp = 0;
  Serial.printf("\n[link] %s  build %s  board %s  channel %s  reset %d%s%s\n", sApp, sBuild, sId, sChan, (int)rr,
                sValidated ? "" : "  (new build, on trial)", rolledBack ? "  (ROLLED BACK)" : "");

  // 1. an update asked for by the link task
  if (R.mode == M_UPDATE) {
    R.mode = M_NONE;
    char err[48] = "NO WIFI";
    draw("UPDATE", "NEW CODE:", R.name, "WIFI...");
    wifiStart();
    bool ok = wifiWait(20000);
    if (ok) {
      strlcpy(sIp, WiFi.localIP().toString().c_str(), sizeof(sIp));
      gStls = new WiFiClientSecure;
      gStls->setCACert(LINK_ROOT_CAS);
      gShttp = new HTTPClient;
      gShttp->setReuse(true);
      draw("UPDATING", R.name, "CONNECTING...", "", "", 0);
      progress(0);
      ok = install(R.path, R.size, R.md5, R.name, err, sizeof(err));
    }
    if (ok) {
      R.err[0] = 0;
      progress(100);
      putStr("inst", R.name);
      R.failN = 0;
      draw("UPDATE", "INSTALLED:", R.name, "", "STARTING...");
      Serial.printf("[link] installed %s, restarting\n", R.name);
      led(false);
      delay(700);
      ESP.restart();
    }
    if (strncmp(R.failElf, R.elf, 16)) { strlcpy(R.failElf, R.elf, sizeof(R.failElf)); R.failN = 0; }
    R.failN++;
    snprintf(R.err, sizeof(R.err), "%s: %s (%dx)", R.name, err, R.failN);
    progress(-1, err);
    if (gShttp) { gShttp->end(); delete gShttp; gShttp = nullptr; }
    if (gStls) { gStls->stop(); delete gStls; gStls = nullptr; }
    Serial.printf("[link] update failed (%d): %s\n", R.failN, err);
    draw("UPDATE FAILED", R.name, err, "", "STARTING OLD APP");
    led(false);
    delay(2500);
  }

  // 2. WiFi the usual way: PHONE SETUP when there's none yet, or after holding BOOT
  if (R.mode == M_SETUP || !sSsid[0]) {
    R.mode = M_NONE;
    phoneSetup();
  }

  // 3. SAFE MODE after 3 crashes in a row: only WiFi + updates, until a fix arrives or the power is cut
  if (R.crashes >= SAFE_CRASHES) {
    Serial.printf("[link] SAFE MODE: %s crashed %d times in a row\n", sApp, R.crashes);
    wifiStart();
    xTaskCreate(linkTask, "elink", 9216, nullptr, 1, nullptr);
    char l[24];
    for (;;) {
      snprintf(l, sizeof(l), "CH %s", sChan);
      draw("SAFE MODE", "APP CRASHED 3X", sOnline ? sIp : "WIFI...", l, "WAITING FOR FIX");
      delay(1000);
    }
  }

  // 4. what's running, when it's new
  String last = getStr("elf");
  if (rolledBack) {
    String bad = getStr("inst");
    draw("ROLLED BACK", bad.length() ? bad.c_str() : "NEW BUILD", "FAILED. BACK TO", sApp);
    delay(2500);
  } else if (last != sElf) {
    char b[20];
    snprintf(b, sizeof(b), "BUILD %s", sBuild);
    draw("INSTALLED", sApp, b, sValidated ? "" : "ON TRIAL 10s");
    delay(1500);
  }
  if (last != sElf) putStr("elf", sElf);

  // 5. reach error.blue once before the app: with all the memory still free the HTTPS connection always fits, and
  // it stays open for the link task. A new build that got this far keeps its update path, so it is kept after 10 s.
  wifiStart();
  if (sSsid[0]) {
    if (WiFi.status() != WL_CONNECTED) draw("STARTING", sApp, "WIFI...");
    if (wifiWait(sBootChk ? 12000 : 8000)) {
      strlcpy(sIp, WiFi.localIP().toString().c_str(), sizeof(sIp));
      linkMake();
      Fw fw;
      int r = fetchFw(*gTls, *gHttp, fw);
      if (r == 1 || r == 2) {
        sPreOk = true;
        if (sBootChk) { sBootChk = false; putBool("bootchk", false); }
        setStatus(r == 2 ? "ONLINE (NO FW)" : "ONLINE");
      }
      if (r == 1 && wanted(fw)) { markValid(); requestUpdate(fw); }
      Serial.printf("[link] before the app: error.blue %s, %u bytes free\n", sPreOk ? "OK" : "not reached", (unsigned)ESP.getFreeHeap());
    }
  }

  xTaskCreate(linkTask, "elink", 9216, nullptr, 1, nullptr);
}

bool online() { return sOnline; }
const char* ip() { return sIp; }
const char* boardName() { return sName; }
const char* channel() { return sChan; }
const char* appName() { return sApp; }
const char* buildId() { return sBuild; }
const char* status() { return sStatus; }
void holdUpdates(bool hold) { sHold = hold; }
void keepConnection(bool keep) { sKeep = keep; }
void diag(const char *line) {
  uint8_t n = sDiagCur ^ 1;
  strlcpy(sDiag[n], line ? line : "", sizeof(sDiag[n]));
  sDiagCur = n;
}

}  // namespace ErrorLink
