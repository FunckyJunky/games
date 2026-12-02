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
#include "link_certs.h"
#include "link_page.h"

#define LINK_HOST       "error.blue"
#define LINK_UA         "ERRORLINK/1"     // tools/c3-fwpub.sh looks for this text to know a build carries ErrorLink
#define OLED_SDA        5                 // the built-in 0.42" OLED (72x40)
#define OLED_SCL        6
#define BOOT_PIN        9                 // BOOT button, pressed = LOW
#define LED_PIN         8                 // blue LED, lit when LOW
#define POLL_MS         20000             // how often firmware.json is read
#define VALID_AFTER_MS  10000             // a new build must run this long (and reach error.blue) to be kept
#define TRUST_AFTER_MS  600000            // no WiFi at all: keep a new build anyway after 10 minutes
#define STABLE_MS       30000             // running this long clears the crash counter
#define SAFE_CRASHES    3                 // crashes in a row → SAFE MODE
#define HOLD_SETUP_MS   3000              // hold BOOT this long → PHONE SETUP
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
#define RTC_MAGIC 0xE77C3A03u
#define CRASH_MAGIC 0xC4A5C3D1u
enum { M_NONE = 0, M_UPDATE = 1, M_SETUP = 2 };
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

static char sCrash[232] = "";                     // the last crash (NVS "crash"), for /api/c3/status
static char sRst[12] = "";                        // why this start happened
static U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, OLED_SCL, OLED_SDA);
static bool oledOk = false;

static void loadCfg() {
  P.begin("elink", true);
  P.getString("ssid", sSsid, sizeof(sSsid));
  P.getString("pass", sPass, sizeof(sPass));
  if (!P.getString("name", sName, sizeof(sName))) sName[0] = 0;
  bool chanKept = P.getString("chan", sChan, sizeof(sChan)) > 0;
  if (!chanKept) sChan[0] = 0;
  if (!P.getString("bad", sBad, sizeof(sBad))) sBad[0] = 0;
  sBootChk = P.getBool("bootchk", false);
  P.end();
  if (!sName[0]) snprintf(sName, sizeof(sName), "ERROR-LINK-%s", sId);
  if (!sChan[0]) {
    if (LINK_BOARD > 1) snprintf(sChan, sizeof(sChan), "board%d", LINK_BOARD); else strcpy(sChan, "main");
  }
  if (!chanKept) { P.begin("elink", false); P.putString("chan", sChan); P.end(); }
}
static void saveCfg() {
  P.begin("elink", false);
  P.putString("ssid", sSsid);
  P.putString("pass", sPass);
  P.putString("name", sName);
  P.putString("chan", sChan);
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
  if (!oledOk) { oled.begin(); oled.setBusClock(400000); oledOk = true; }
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
static void led(bool on) { digitalWrite(LED_PIN, on ? LOW : HIGH); }

// ------------------------------------------------------------------ WiFi
static void wifiJoin(const char* ssid, const char* pass) {
  WiFi.begin(ssid, pass);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);              // the tiny C3 OLED boards often can't connect at full power
}
static void wifiStart() {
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
struct Fw { char name[33]; char elf[65]; char path[96]; uint32_t size; char md5[33]; };
// 1 = read it, 2 = nothing published on this channel (404), 0 = no answer, -1 = not enough memory for HTTPS
static int fetchFw(WiFiClientSecure& tls, HTTPClient& http, Fw& fw) {
  if (ESP.getMaxAllocHeap() < 20000) return -1;
  char url[160];
  snprintf(url, sizeof(url), "https://" LINK_HOST "/c3/ch/%s/firmware.json?b=%s&t=%lu", sChan, sId, (unsigned long)millis());
  if (!http.begin(tls, url)) return 0;
  http.setUserAgent(LINK_UA);
  http.setConnectTimeout(8000);
  http.setTimeout(8000);
  int code = http.GET();
  if (code != 200) {
    char e[48] = "";
    if (code < 0) tls.lastError(e, sizeof(e));
    http.end();
    if (code == 404) return 2;
    if (code < 0) tls.stop();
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
  fw.size = d["size"] | 0;
  return 1;
}

// how the board is, to error.blue (POST /api/c3/status, src/c3.js): seen from afar, e.g. by Claude in a chat,
// and on error.blue/c3 (which app runs, an install's progress: inst + pct, why one failed: err / fail, a build that
// was rolled back: bad)
static void postStatus(WiFiClientSecure& tls, HTTPClient& http, const char* inst = nullptr, int pct = -1, const char* err = nullptr) {
  if (ESP.getMaxAllocHeap() < 20000) return;
  JsonDocument d;
  d["id"] = sId; d["name"] = sName; d["app"] = sApp; d["build"] = sBuild; d["chan"] = sChan;
  d["ssid"] = WiFi.SSID(); d["bssid"] = WiFi.BSSIDstr(); d["wch"] = WiFi.channel(); d["rssi"] = WiFi.RSSI();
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
  if (!http.begin(tls, "https://" LINK_HOST "/api/c3/status")) return;
  http.setUserAgent(LINK_UA);
  http.setConnectTimeout(8000);
  http.setTimeout(8000);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(body);
  if (code > 0) http.getString(); else tls.stop();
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
  bool btnWas = false;
  joining = false; joinedOk = false; gMsg[0] = 0;
  while (!done) {
    dns.processNextRequest();
    web.handleClient();
    scanCheck();
    uint32_t now = millis();
    if (!joining && !joinedOk && !scanning && now - scanAt > 30000) scanStart();
    if (joining) {
      if (WiFi.status() == WL_CONNECTED) {
        joining = false; joinedOk = true; okAt = now;
        strlcpy(sSsid, jSsid, sizeof(sSsid));
        strlcpy(sPass, jPass, sizeof(sPass));
        saveCfg();
        snprintf(gMsg, sizeof(gMsg), "CONNECTED TO %s (%s). THE BOARD STARTS ITS APP NOW.", sSsid, WiFi.localIP().toString().c_str());
        Serial.printf("[link] WiFi OK: %s\n", WiFi.localIP().toString().c_str());
      } else if (now - joinAt > 20000) {
        joining = false;
        snprintf(gMsg, sizeof(gMsg), "COULD NOT JOIN %s. WRONG PASSWORD, OR TOO FAR AWAY?", jSsid);
        WiFi.disconnect(false);
      }
    }
    if (joinedOk && now - okAt > 4000) done = true;          // give the phone a moment to see "CONNECTED"
    bool btn = digitalRead(BOOT_PIN) == LOW;                 // click BOOT = carry on without WiFi
    if (btn && !btnWas) btnAt = now;
    if (!btn && btnWas && now - btnAt > 40 && now - btnAt < 1500 && !joining) { done = true; skipped = true; }
    btnWas = btn;
    if (now - lastDraw > 400) {
      lastDraw = now;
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

static bool wanted(const Fw& fw) {
  if (fw.size == 0 || !fw.path[0] || strlen(fw.elf) < 16) return false;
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
static void linkTask(void*) {
  linkMake();
  WiFiClientSecure& tls = *gTls;
  HTTPClient& http = *gHttp;
  uint32_t nextPoll = 0, heldAt = 0, joinTry = millis(), statusAt = 8000;
  int memFails = 0;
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
    if (!up && sSsid[0] && now - joinTry > 30000) { joinTry = now; WiFi.disconnect(false); wifiJoin(sSsid, sPass); }
    if (!sSsid[0]) setStatus("NO WIFI SET");
    else if (!up) setStatus("WIFI JOINING");
    if (R.crashes && now > STABLE_MS) R.crashes = 0;
    R.tUp = now;
    if (!sValidated && now > TRUST_AFTER_MS) markValid();
    if (!sValidated && sPreOk && now > VALID_AFTER_MS) markValid();   // reached error.blue before the app, ran 10 s

    if (!bootOutput()) {                  // hold BOOT 3 s → PHONE SETUP
      if (gpio_get_level((gpio_num_t)BOOT_PIN) == 0) {
        if (!heldAt) heldAt = now ? now : 1;
        else if (now - heldAt > HOLD_SETUP_MS) {
          Serial.println("[link] BOOT held: PHONE SETUP");
          R.mode = M_SETUP;
          delay(50);
          ESP.restart();
        }
      } else heldAt = 0;
    } else heldAt = 0;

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
        if (++memFails == 3 && !sBootChk) { sBootChk = true; putBool("bootchk", true); }   // check at next start then
      } else {
        setStatus("ERROR.BLUE?");
        if (!retried) { retried = true; nextPoll = now + 1500; }   // a kept-alive connection the server had closed: try again now
      }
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
extern "C" bool verifyRollbackLater() { return true; }

// ------------------------------------------------------------------ begin()
namespace ErrorLink {

void begin(const char* appName) {
  Serial.begin(115200);
  strlcpy(sApp, appName ? appName : "?", sizeof(sApp));

  esp_reset_reason_t rr = esp_reset_reason();
  strlcpy(sRst, rstName(rr), sizeof(sRst));
  bool rtcOk = R.magic == RTC_MAGIC;

  uint8_t mac[6];
  esp_efuse_mac_get_default(mac);
  snprintf(sId, sizeof(sId), "%02X%02X", mac[4], mac[5]);
  snprintf(sAp, sizeof(sAp), "ERROR-LINK-%s", sId);
  hex(esp_app_get_description()->app_elf_sha256, 32, sElf);
  memcpy(sBuild, sElf, 8); sBuild[8] = 0;
  loadCfg();
  { String c = getStr("crash"); strlcpy(sCrash, c.c_str(), sizeof(sCrash)); }
  hostFromName();
  pinMode(BOOT_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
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
