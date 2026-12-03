// fire_link.cpp: LOG-CUBE talks to the LED matrix's fireplace (the matrix3d sketch, its fire.h). Two ways:
//  - HOME FRONT (SETTINGS > Fireplace via, the default): a WebSocket to error.blue, the way the FIREPLACE page in
//    Home Front (error.blue/thuisfront) reaches the matrix: wss://error.blue/api/hf/ws?id=HF-XXXXXX&home=CODE&lite=1
//    &who=LOG-CUBE (src/homefront.js: a "lite" controller gets no photos or states, only {t:"dev"} and the
//    answers). The matrix is the first LED MATRIX on Home Front with that home code (or the one picked in SETTINGS),
//    found with GET /api/hf/list?home=CODE. A matrix with a password: the cube waits until a phone in Home Front
//    taps LET LOG-CUBE IN (or the password is typed on the cube, SETTINGS); then Home Front's key for it is kept
//    (C:\log.cfg), not the password. Requests go as {t:"req", r, p:"/fx?blow=1..."}, the matrix
//    answers through Home Front ({t:"res", r, s, j}). Home Front's FIREPLACE page shows LOG-CUBE when one is linked.
//    While Home Front isn't there (no internet yet, no password yet), the WiFi at home does it (below).
//  - AT HOME: on the same WiFi, straight to the matrix (matrix3d.local by mDNS, or an IP typed in SETTINGS).
// What the matrix understands (its paths; through Home Front the same):
//   /fw?w=K     a piece of wood (K = 0..7) falls into the fire (lights it if it was out)
//   /fx?poke=1  POKE: sparks            /fx?blow=1&s=S&d=D  blowing on it (each one: 0.45 s of higher flames)
//   /fs         how it is: {app, fuel, heat, left, on, dying, wood, ...} (/fw and /fx answer the same)
//   /a?app=5    the fireplace on the LEDs (they showed MUSIC, a clock...): sent before a poke or the second breath
//               in a row when the matrix said it shows something else (unless its page's WAKES THE FIREPLACE is off)
//   /fx?light=1 a match struck on the cube (left button): lights the fire (it starts small and grows)
// At home: once the matrix answered, its address is kept: when mDNS can't find it for a while (that happens, e.g.
// on a phone's hotspot or after the matrix restarts), the cube keeps sending there and looks again every 10 s.
// Requests go through a queue to a task of their own, so the screen and the senses never wait for the network.
#include "log.h"
#include "../core/sys.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

FireNow fn;
static bool watching = false;
static uint32_t lookAt = 0, pollAt = 0;
void fireWatch(bool on) { watching = on; }
__attribute__((unused)) static uint32_t pollEvery() { return watching ? 2000 : 10000; }   // the screen off (crackling all the time): now and then
bool fireLinked() { return fn.link == FL_OK; }

#ifdef LOG_SIM
// the simulator: no network; the matrix is "found" and answers at once (sim: "fire lit|out")
#include <string>
#include <vector>
std::vector<std::string> simSent;
bool simFireLit = true;
void fireBegin() {
  fn.link = FL_OK; strcpy(fn.ip, "10.184.116.119");
  if (lc.via == 0) { fn.hf = HF_UP; fn.hfOnline = true; fn.viaHf = true; strcpy(fn.hfName, "LED MATRIX"); }
}
void fireRelookup() { fn.link = FL_OK; }
void fireHfRelink() { fn.hf = lc.via == 0 ? HF_UP : HF_OFF; fn.viaHf = lc.via == 0; }
void fireHfPassword(const char* pw) { if (pw && pw[0]) { snprintf(lc.hfKey, sizeof(lc.hfKey), "simkey"); fn.hf = HF_UP; } }
void fireSend(const char* path) {
  simSent.push_back(path); fn.sent++;
  if (!strncmp(path, "/fw", 3)) { simFireLit = true; fn.wood++; fn.fuel += 30; }
  if (!strncmp(path, "/fx?light", 9)) simFireLit = true;
}
void fireSimTick() {
  fn.app = simFireLit ? 5 : 6;
  fn.lit = simFireLit; fn.fuel = simFireLit ? (fn.fuel ? fn.fuel : 96) : 0; fn.heat = simFireLit ? 180 + fn.fuel * 4 : 0;
  fn.left = simFireLit ? 23 : -1; fn.on = 754; fn.at = msNow() | 1;
}
#else
#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <esp_heap_caps.h>
#include <mbedtls/base64.h>
#include "../net/certs.h"

static QueueHandle_t q = nullptr;
struct Req { char path[40]; };

// ------------------------------------------------------------------ what the matrix said
static uint32_t appAt = 0;                                   // when fn.app came in
static void readAnswer(JsonVariantConst d) {
  if (!d.is<JsonObjectConst>()) return;
  if (!d["app"].isNull()) { fn.app = d["app"] | -1; fn.unlit = d["unlit"] | false; fn.lit = fn.app == 5 && !fn.unlit; appAt = millis() | 1; }
  if (d["fuel"].isNull()) return;                            // /a answers with its apps: only what it shows
  if (!d["bwake"].isNull()) fn.bwake = d["bwake"] | true;    // the page's settings (a matrix from 1.x on)
  if (!d["mneed"].isNull()) fn.mneed = d["mneed"] | false;
  if (!d["mstrikes"].isNull()) { int v = d["mstrikes"] | 3; fn.mstrikes = v < 1 ? 1 : v > 6 ? 6 : v; fn.matches = true; }
  if (!d["mluck"].isNull()) { int v = d["mluck"] | 7; fn.mluck = v < 1 ? 1 : v > 10 ? 10 : v; }
  fn.fuel = d["fuel"] | 0;
  fn.heat = d["heat"] | 0;
  fn.left = d["left"] | -1;
  fn.on = d["on"] | 0;
  fn.dying = d["dying"] | false;
  fn.wood = d["wood"] | 0;
  fn.at = millis() | 1;
}
static void readAnswer(const String& b) {
  JsonDocument d;
  if (!deserializeJson(d, b)) readAnswer(d.as<JsonVariantConst>());
}

// ------------------------------------------------------------------ at home: straight to the matrix
static IPAddress ip;
static volatile bool relook = true, known = false;          // known: fn.ip answered before (or was typed in)
void fireRelookup() { relook = true; known = false; if (!fn.viaHf) fn.link = FL_LOOKING; }

static bool lookup() {
  const char* h = lc.host;
  IPAddress a;
  if (a.fromString(h)) { ip = a; }
  else {
    char name[40];
    snprintf(name, sizeof(name), "%s", h);
    char* dot = strstr(name, ".local");
    if (dot) *dot = 0;
    a = MDNS.queryHost(name, 2500);
    if (a == IPAddress((uint32_t)0)) {                       // not by mDNS: maybe a normal name
      if (!WiFi.hostByName(h, a) || a == IPAddress((uint32_t)0)) {
        snprintf(fn.err, sizeof(fn.err), "can't find %s", h);
        return false;
      }
    }
    ip = a;
  }
  snprintf(fn.ip, sizeof(fn.ip), "%s", ip.toString().c_str());
  fn.err[0] = 0;
  return true;
}
// one GET; its answer (JSON) read
static int get(const char* path) {
  WiFiClient c;
  HTTPClient h;
  h.setConnectTimeout(1500);
  h.setTimeout(2000);
  char url[64];
  snprintf(url, sizeof(url), "http://%s%s", fn.ip, path);
  if (!h.begin(c, url)) return -1;
  int code = h.GET();
  if (code == 200) readAnswer(h.getString());
  h.end();
  return code;
}
static bool lanReady(uint32_t now, bool have) {
  // find it: at the start, when asked, and every 10 s while it doesn't answer. Not found (mDNS can miss it):
  // the address that answered before is kept
  if (relook || (!known && now - lookAt > (have ? 3000u : 10000u))) {   // (mDNS takes up to 2.5 s: not for every breath)
    relook = false; lookAt = now;
    IPAddress before = ip;
    if (lookup()) known = true;
    else if (known) { ip = before; snprintf(fn.ip, sizeof(fn.ip), "%s", ip.toString().c_str()); }
  }
  return known;
}
static bool lanSend(const char* path) {
  int code = get(path);
  if (code != 200 && code != 204) { vTaskDelay(pdMS_TO_TICKS(200)); code = get(path); }   // once more
  bool ok = code == 200 || code == 204;
  if (ok) { known = true; fn.err[0] = 0; }
  else { snprintf(fn.err, sizeof(fn.err), "the matrix didn't answer (%d)", code); known = false; lookAt = millis(); }
  return ok;
}

// ------------------------------------------------------------------ Home Front: through error.blue
static WiFiClientSecure hc;
static bool hfOpen = false;                                 // the WebSocket is there (fn.hf says if it may talk)
static volatile bool hfRelinkNow = true;
static uint32_t hfNext = 0, hfBackoff = 3000, hfPingAt = 0;
static uint32_t hfWaitFrom = 0, hfAnsAt = 0;                 // the first request sent after the last answer; that answer
static uint32_t hfReqN = 0;
static char hfPw[68] = "";                                   // a password just typed (until Home Front took it)
static char curId[16] = "";                                  // the matrix used now (lc.hfId, or the first one found)
static char* rx = nullptr;
static const size_t RX_CAP = 12288;
void fireHfRelink() { hfRelinkNow = true; }
void fireHfPassword(const char* pw) {
  snprintf(hfPw, sizeof(hfPw), "%s", pw ? pw : "");
  lc.hfKey[0] = 0; lcSave();
  hfRelinkNow = true;
}
static void hfDrop() {
  if (hfOpen || hc.connected()) hc.stop();
  hfOpen = false; hfWaitFrom = hfAnsAt = 0;
  if (fn.hf == HF_UP || fn.hf == HF_LOOKING) fn.hf = HF_FAIL;
  fn.hfOnline = false;
}
static void hfFail(const char* why, uint32_t wait) {
  snprintf(fn.hfErr, sizeof(fn.hfErr), "%s", why);
  hfDrop();
  fn.hf = HF_FAIL;
  hfNext = millis() + wait;
}
static bool readN(uint8_t* p, size_t n, uint32_t ms = 4000) {
  uint32_t t0 = millis();
  while (n) {
    int a = hc.available();
    if (a > 0) { int r = hc.read(p, a < (int)n ? a : n); if (r > 0) { p += r; n -= r; t0 = millis(); continue; } }
    if (!hc.connected() || millis() - t0 > ms) return false;
    vTaskDelay(1);
  }
  return true;
}
static bool wsSend(uint8_t op, const char* d, size_t n) {
  if (!hfOpen || n > 2000) return false;
  uint8_t h[8 + 2048]; size_t hl = 2;
  h[0] = 0x80 | op;
  if (n < 126) h[1] = 0x80 | n;
  else { h[1] = 0x80 | 126; h[2] = n >> 8; h[3] = n & 255; hl = 4; }
  uint32_t m = esp_random(); memcpy(h + hl, &m, 4);
  const uint8_t* mk = h + hl; hl += 4;
  for (size_t i = 0; i < n; i++) h[hl + i] = (uint8_t)d[i] ^ mk[i & 3];
  if (hc.write(h, hl + n) != hl + n) { hfDrop(); return false; }
  return true;
}
static bool wsJson(const JsonDocument& d) {
  char b[512];
  size_t n = serializeJson(d, b, sizeof(b));
  return n < sizeof(b) && wsSend(1, b, n);
}
static String urlPart(const char* s) {
  String o;
  for (; *s; s++) { char c = *s; if (isalnum((unsigned char)c) || c == '-' || c == '_') o += c; }
  return o;
}
// the LED MATRIX on Home Front: the one picked, or the first one (online ones first) with that home code
static bool hfFind() {
  if (lc.hfId[0]) { snprintf(curId, sizeof(curId), "%s", lc.hfId); return true; }
  if (cfg.tls) hc.setCACert(ROOT_CAS); else hc.setInsecure();
  HTTPClient h;
  String url = String("https://" CUBE_HOST "/api/hf/list?home=") + urlPart(lc.hfHome);
  if (!h.begin(hc, url)) { hfFail("Home Front: can't reach error.blue", 15000); return false; }
  h.setConnectTimeout(8000); h.setTimeout(8000);
  h.setUserAgent(FW_NAME "/" CUBE_VERSION);
  int code = h.GET();
  String b = code == 200 ? h.getString() : String();
  h.end(); hc.stop();
  if (code <= 0) {
    char e[64] = ""; hc.lastError(e, sizeof(e)); String es = e; es.toUpperCase();
    if (cfg.tls && (es.indexOf("X509") >= 0 || es.indexOf("VERIFY") >= 0 || es.indexOf("CERT") >= 0)) { cfg.tls = 0; cfgSave(); }
  }
  if (code != 200) { char w[48]; snprintf(w, sizeof(w), "Home Front: error.blue said %d", code); hfFail(w, 20000); return false; }
  JsonDocument d;
  if (deserializeJson(d, b)) { hfFail("Home Front: a strange answer", 20000); return false; }
  const char* best = nullptr; bool bestOn = false;
  for (JsonObjectConst x : d["devices"].as<JsonArrayConst>()) {
    if (!(x["mx"] | false)) continue;                       // LED MATRIXes only
    bool on = x["online"] | false;
    if (!best || (on && !bestOn)) { best = x["id"] | ""; bestOn = on; snprintf(fn.hfName, sizeof(fn.hfName), "%s", (const char*)(x["name"] | "LED MATRIX")); }
  }
  if (!best || !best[0]) {
    char w[48]; snprintf(w, sizeof(w), lc.hfHome[0] ? "Home Front: no LED MATRIX with code %s" : "Home Front: no LED MATRIX there", lc.hfHome);
    hfFail(w, 30000); return false;
  }
  snprintf(curId, sizeof(curId), "%s", best);
  return true;
}
static bool hfConnect() {
  if (!curId[0] && !hfFind()) return false;
  if (cfg.tls) hc.setCACert(ROOT_CAS); else hc.setInsecure();
  hc.setHandshakeTimeout(12);
  if (!hc.connect(CUBE_HOST, CUBE_PORT)) { hc.stop(); hfFail("Home Front: can't reach error.blue", hfBackoff); return false; }
  uint8_t key[16]; for (int i = 0; i < 16; i += 4) { uint32_t r = esp_random(); memcpy(key + i, &r, 4); }
  char k64[32]; size_t o = 0; mbedtls_base64_encode((uint8_t*)k64, sizeof(k64), &o, key, 16); k64[o] = 0;
  String req = String("GET /api/hf/ws?id=") + urlPart(curId) + "&home=" + urlPart(lc.hfHome) + "&lite=1&who=LOG-CUBE HTTP/1.1\r\n" +
               "Host: " CUBE_HOST "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: " + k64 +
               "\r\nSec-WebSocket-Version: 13\r\nUser-Agent: " FW_NAME "/" CUBE_VERSION "\r\n\r\n";
  hc.print(req);
  String line; bool first = true; int status = 0; uint32_t t0 = millis();
  while (millis() - t0 < 10000) {
    if (!hc.available()) { if (!hc.connected()) break; vTaskDelay(2); continue; }
    char c = hc.read();
    if (c == '\r') continue;
    if (c != '\n') { if (line.length() < 120) line += c; continue; }
    if (first) { int sp = line.indexOf(' '); status = sp > 0 ? line.substring(sp + 1).toInt() : 0; first = false; }
    else if (!line.length()) break;
    line = "";
  }
  if (status != 101) {
    hc.stop();
    if (status == 404) { curId[0] = 0; if (lc.hfId[0]) { lc.hfId[0] = 0; lcSave(); } hfFail("Home Front: that matrix isn't there", 5000); }
    else if (status == 403) hfFail("Home Front: wrong home code", 60000);
    else { char w[48]; snprintf(w, sizeof(w), status ? "Home Front: error.blue said %d" : "Home Front: no answer", status); hfFail(w, hfBackoff); }
    return false;
  }
  hfOpen = true; fn.hf = HF_LOOKING; hfPingAt = millis(); hfWaitFrom = hfAnsAt = 0;
  // in: the password just typed, else the key kept for it; nothing = Home Front says if it needs one
  JsonDocument a; a["t"] = "auth";
  if (hfPw[0]) a["pw"] = hfPw; else if (lc.hfKey[0]) a["key"] = lc.hfKey;
  wsJson(a);
  return true;
}
static void hfMessage(const char* m, size_t n) {
  JsonDocument d;
  if (deserializeJson(d, m, n)) return;
  const char* t = d["t"] | "";
  if (!strcmp(t, "dev")) {                                  // in (no password, or it took ours): how the matrix is
    fn.hf = HF_UP; fn.hfErr[0] = 0; hfBackoff = 3000; hfPw[0] = 0;
    fn.hfOnline = d["dev"]["online"] | false;
    snprintf(fn.hfName, sizeof(fn.hfName), "%s", (const char*)(d["dev"]["name"] | "LED MATRIX"));
    if (!fn.hfOnline) snprintf(fn.hfErr, sizeof(fn.hfErr), "%s is offline (Home Front)", fn.hfName);
  } else if (!strcmp(t, "authok")) {
    const char* k = d["key"] | "";
    if (k[0]) { snprintf(lc.hfKey, sizeof(lc.hfKey), "%s", k); lcSave(); }
    hfPw[0] = 0;
  } else if (!strcmp(t, "locked")) {                        // it has a password, and we have no key (or an old one):
    if (lc.hfKey[0]) { lc.hfKey[0] = 0; lcSave(); }          // we wait here; a phone in Home Front lets us in
    fn.hf = HF_LOCKED;                                       // (LET LOG-CUBE IN), or the password is typed
    snprintf(fn.hfErr, sizeof(fn.hfErr), "Home Front: tap LET LOG-CUBE IN there");
  } else if (!strcmp(t, "authfail")) {
    int w = d["wait"] | 0;
    hfPw[0] = 0;
    fn.hf = HF_LOCKED;
    if (w > 0) snprintf(fn.hfErr, sizeof(fn.hfErr), "Home Front: wrong password (wait %d s)", w);
    else snprintf(fn.hfErr, sizeof(fn.hfErr), "Home Front: wrong password");
    JsonDocument a; a["t"] = "auth"; wsJson(a);              // and wait to be let in
  } else if (!strcmp(t, "res")) {
    hfAnsAt = millis() | 1;
    int st = d["s"] | 0;
    if (st >= 200 && st < 300) { readAnswer(d["j"].as<JsonVariantConst>()); fn.link = FL_OK; fn.err[0] = 0; fn.viaHf = true; }
    else {
      fn.failed++;
      if (st == 503) { fn.hfOnline = false; snprintf(fn.hfErr, sizeof(fn.hfErr), "%s is offline (Home Front)", fn.hfName); }
      else snprintf(fn.err, sizeof(fn.err), "the matrix said %d (Home Front)", st);
    }
  }
}
// whole frames only (Home Front's are small); a too-big one is read past
static void hfRead() {
  for (int guard = 0; guard < 8 && hfOpen && hc.available() >= 2; guard++) {
    uint8_t h[2];
    if (!readN(h, 2)) { hfDrop(); return; }
    uint8_t op = h[0] & 15; uint64_t len = h[1] & 127;
    if (len == 126) { uint8_t e[2]; if (!readN(e, 2)) { hfDrop(); return; } len = e[0] << 8 | e[1]; }
    else if (len == 127) { uint8_t e[8]; if (!readN(e, 8)) { hfDrop(); return; } len = 0; for (int i = 0; i < 8; i++) len = len << 8 | e[i]; }
    if (len >= RX_CAP) {                                    // not for us (a photo?): past it
      uint8_t junk[256];
      while (len) { size_t k = len < sizeof(junk) ? len : sizeof(junk); if (!readN(junk, k)) { hfDrop(); return; } len -= k; }
      continue;
    }
    if (len && !readN((uint8_t*)rx, len)) { hfDrop(); return; }
    rx[len] = 0;
    if (op == 1) hfMessage(rx, len);
    else if (op == 8) { hfFail("Home Front closed the link", 3000); return; }
    else if (op == 9) wsSend(10, rx, len);
  }
}
static bool hfSend(const char* path) {
  JsonDocument d;
  d["t"] = "req"; d["r"] = ++hfReqN; d["p"] = path;
  if (!wsJson(d)) return false;
  if (!hfWaitFrom || (int32_t)(hfAnsAt - hfWaitFrom) >= 0) hfWaitFrom = millis() | 1;   // everything before was answered
  return true;
}
// Home Front may carry this request now
static bool hfReady() { return lc.via == 0 && hfOpen && fn.hf == HF_UP && fn.hfOnline; }
static void hfStep(uint32_t now) {
  if (lc.via != 0 || WiFi.status() != WL_CONNECTED) {
    if (hfOpen) hfDrop();
    fn.hf = lc.via == 0 ? HF_LOOKING : HF_OFF;
    return;
  }
  if (hfRelinkNow) {
    hfRelinkNow = false;
    if (hfOpen) hfDrop();
    curId[0] = 0; fn.hfErr[0] = 0; hfNext = 0; hfBackoff = 3000;
    fn.hf = HF_LOOKING;
  }
  if (!hfOpen) {
    if ((int32_t)(now - hfNext) < 0) return;
    fn.hf = HF_LOOKING;
    if (!hfConnect()) hfBackoff = hfBackoff * 2 > 60000 ? 60000 : hfBackoff * 2;
    return;
  }
  if (!hc.connected()) { hfFail("Home Front: the link broke", 2000); return; }
  hfRead();
  if (!hfOpen) return;
  if (now - hfPingAt > 30000) { hfPingAt = now; wsSend(9, "", 0); }   // keeps it open (the server answers itself)
  // asked, and nothing came back for 6 s: the matrix (or the way to it) is stuck: at home for now, link again
  if (hfWaitFrom && (int32_t)(hfAnsAt - hfWaitFrom) < 0 && now - hfWaitFrom > 6000) {
    snprintf(fn.err, sizeof(fn.err), "no answer through Home Front");
    hfFail("Home Front: the matrix doesn't answer", 2000);
  }
}

// ------------------------------------------------------------------ one request: Home Front, or at home
static bool sendOne(const char* path, uint32_t now) {
  if (hfReady()) { fn.viaHf = true; return hfSend(path); }  // its answer comes later (hfMessage)
  fn.viaHf = false;
  if (!lanReady(now, true)) return false;
  bool ok = lanSend(path);
  fn.link = ok ? FL_OK : FL_FAIL;
  return ok;
}
static void task(void*) {
  uint32_t blowLast = 0, startAt = 0; int blowRun = 0;
  for (;;) {
    Req r;
    bool have = xQueueReceive(q, &r, pdMS_TO_TICKS(hfOpen ? 20 : 100)) == pdTRUE;
    uint32_t now = millis();
    if (WiFi.status() != WL_CONNECTED) { if (hfOpen) hfDrop(); if (fn.link == FL_OK) fn.link = FL_LOOKING; continue; }
    hfStep(now);
    // the link's light: Home Front up and its matrix online, or the matrix at home answering
    if (hfReady()) { if (fn.link != FL_OK && !fn.at) fn.link = FL_LOOKING; }
    else if (!have && !known && lc.via == 1 && now - lookAt > 10000) { lanReady(now, false); fn.link = known ? FL_OK : FL_FAIL; }
    if (have) {
      // a poke, or the second breath in a row, while the matrix shows something else: the fireplace first
      bool blow = !strncmp(r.path, "/fx?blow", 8), poke = !strncmp(r.path, "/fx?poke", 8);
      if (blow) { blowRun = now - blowLast < 700 ? blowRun + 1 : 1; blowLast = now; }
      if (fn.bwake && (poke || (blow && blowRun >= 2)) && fn.app >= 0 && fn.app != 5 && appAt && now - appAt < 15000 && now - startAt > 4000) {
        startAt = now;
        if (sendOne("/a?app=5", now)) { fn.app = 5; fn.lit = true; }
      }
      fn.sent++;
      if (!sendOne(r.path, now)) fn.failed++;
      pollAt = now - pollEvery() + 600;                      // ask how it is now (in a moment)
    } else if ((watching || lc.fireSnd == 3) && now - pollAt > pollEvery()) {
      pollAt = now;
      if (hfReady()) hfSend("/fs");
      else if (lanReady(now, false)) { fn.viaHf = false; bool ok = get("/fs") == 200; fn.link = ok ? FL_OK : FL_FAIL; if (!ok) known = false; }
      else if (lc.via == 1 || fn.hf != HF_LOOKING) fn.link = FL_FAIL;
    }
  }
}
void fireBegin() {
  q = xQueueCreate(12, sizeof(Req));
  rx = (char*)heap_caps_malloc(RX_CAP, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!rx) rx = (char*)malloc(RX_CAP);
  fn.link = FL_LOOKING;
  xTaskCreatePinnedToCore(task, "fire", 10240, nullptr, 1, nullptr, 0);
}
void fireSend(const char* path) {
  if (!q) return;
  // a breath is only worth sending now: when the matrix is slow and requests wait, skip it (the next one comes in 0.25 s)
  if (!strncmp(path, "/fx?blow", 8) && uxQueueMessagesWaiting(q) >= 2) return;
  Req r;
  snprintf(r.path, sizeof(r.path), "%s", path);
  xQueueSend(q, &r, 0);
}
#endif
