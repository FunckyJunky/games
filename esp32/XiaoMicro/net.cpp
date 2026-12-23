// WiFi, the link to error.blue (a WebSocket, src/micro.js says what goes over it) and the pictures. Everything that touches
// WiFi, the link or the camera runs in the one task here.
#include "app.h"
#include <ArduinoJson.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <base64.h>
#include "certs.h"
#include "esp_camera.h"
#include "mbedtls/platform.h"

#define HOST "error.blue"
#define PATH_WS "/api/micro/ws?role=dev"

namespace net {
struct Cred { String s, p; };
static Cred creds[4];
static int nCred = 0;
static WiFiClientSecure tls;
static const size_t RX_MAX = 1024;
static uint8_t rx[RX_MAX + 1];
enum { NOWIFI, JOINING, NOCODE, LINKING, ONLINE, REFUSED };
static const char* const NAMES[] = {"NO WIFI", "JOINING", "NO CODE", "LINKING", "ONLINE", "REFUSED"};
static volatile int st = NOWIFI, views = 0, ahead = 0;
static volatile bool wantScan = false, wantWifi = false, wantCode = false, wantShot = false, wantBye = false, saidBye = false;
static char msg[64] = "", ssid[34] = "", ip[20] = "";
static volatile int why = 0;
static uint32_t lastRx = 0, lastPing = 0, lastSt = 0, lastPic = 0, lastAck = 0, calmAt = 0;
static bool hello = false;
static float sendMs = 0, sendKb = 0;               // how the pictures get out, for the app
static String code, key;
static bool fresh = false;

static void* tlsCalloc(size_t n, size_t sz) {      // TLS takes its big buffers from PSRAM
  void* p = n * sz >= 1024 ? heap_caps_calloc(n, sz, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) : nullptr;
  if (!p) p = heap_caps_calloc(n, sz, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!p) p = heap_caps_calloc(n, sz, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return p;
}
static void tlsFree(void* p) { heap_caps_free(p); }

static void load() {
  Preferences p;
  p.begin("micro", false);
  nCred = 0;
  for (int i = 0; i < 4; i++) {
    String s = p.getString(("s" + String(i)).c_str(), "");
    if (s.length()) creds[nCred++] = {s, p.getString(("p" + String(i)).c_str(), "")};
  }
  code = p.getString("code", "");
  key = p.getString("key", "");
  if (key.length() != 48) {                        // its own secret key, made once
    char k[49];
    for (int i = 0; i < 24; i++) snprintf(k + 2 * i, 3, "%02x", (unsigned)(esp_random() & 255));
    key = k;
    p.putString("key", key);
  }
  p.end();
}
static void state(int s, const char* m = "") {
  if (s == st && !strcmp(m, msg)) return;
  st = s;
  snprintf(msg, sizeof msg, "%s", m);
  printState();
}
void printState() {
  Serial.printf("LINK %s|%s|%s|%d|%d|%s\n", NAMES[st], ssid, ip, WiFi.status() == WL_CONNECTED ? (int)WiFi.RSSI() : 0, (int)views, msg);
}
static void cpu(int mhz) { if ((int)getCpuFrequencyMhz() != mhz) setCpuFrequencyMhz(mhz); }

// ---------------------------------------------------------------- WiFi
static int found() {                               // a scan, blocking (the result stays until scanDelete)
  WiFi.mode(WIFI_STA);
  return WiFi.scanNetworks(false, false, false, 160);
}
static void doScan() {
  if (WiFi.status() != WL_CONNECTED) WiFi.disconnect();
  int n = found(), m = 0;
  if (n < 0) { delay(400); n = found(); }
  if (n < 0) { Serial.println("END SCAN 0 FAILED"); return; }
  for (int i = 0; i < n && m < 24; i++) {          // strongest first; every name once
    String s = WiFi.SSID(i);
    if (!s.length()) continue;
    bool dup = false;
    for (int j = 0; j < i; j++) dup |= WiFi.SSID(j) == s;
    if (dup) continue;
    Serial.printf("NET %d|%d|%d|%s\n", (int)WiFi.RSSI(i), (int)WiFi.channel(i), WiFi.encryptionType(i) == WIFI_AUTH_OPEN, s.c_str());
    m++;
  }
  WiFi.scanDelete();
  Serial.printf("END SCAN %d\n", m);
}
static bool join() {                               // the strongest network it knows
  cpu(240);
  ssid[0] = ip[0] = 0;
  state(JOINING, "looking for your WiFi");
  int n = found(), best = -1, bestC = -1;
  for (int i = 0; i < n; i++)
    for (int c = 0; c < nCred; c++)
      if (WiFi.SSID(i) == creds[c].s && (best < 0 || WiFi.RSSI(i) > WiFi.RSSI(best))) { best = i; bestC = c; }
  WiFi.scanDelete();
  if (bestC < 0) { state(JOINING, "your WiFi is not in reach"); return false; }
  Cred& c = creds[bestC];
  snprintf(ssid, sizeof ssid, "%s", c.s.c_str());
  state(JOINING, "joining");
  why = 0;
  WiFi.begin(c.s.c_str(), c.p.length() ? c.p.c_str() : nullptr);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000 && !wantWifi && !wantScan) delay(50);
  if (WiFi.status() == WL_CONNECTED) { snprintf(ip, sizeof ip, "%s", WiFi.localIP().toString().c_str()); return true; }
  WiFi.disconnect();
  bool pw = why == WIFI_REASON_AUTH_FAIL || why == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT || why == WIFI_REASON_HANDSHAKE_TIMEOUT;
  state(JOINING, pw ? "wrong password?" : "could not join");
  return false;
}

// ---------------------------------------------------------------- the WebSocket
static bool readExact(uint8_t* p, size_t n) {
  uint32_t t0 = millis();
  while (n) {
    int r = tls.available() > 0 ? tls.read(p, n) : 0;
    if (r > 0) { p += r; n -= r; t0 = millis(); continue; }
    if (!tls.connected() || millis() - t0 > 8000) return false;
    delay(1);
  }
  return true;
}
static bool wsSend(uint8_t op, const uint8_t* d, size_t n) {
  static uint8_t b[4096];
  size_t h = 2;
  b[0] = 0x80 | op;
  if (n < 126) b[1] = 0x80 | n;
  else if (n < 65536) { b[1] = 0x80 | 126; b[2] = n >> 8; b[3] = n; h = 4; }
  else { b[1] = 0x80 | 127; for (int i = 0; i < 8; i++) b[2 + i] = (uint8_t)((uint64_t)n >> (56 - 8 * i)); h = 10; }
  uint8_t mk[4];
  uint32_t r = esp_random();
  memcpy(mk, &r, 4);
  memcpy(b + h, mk, 4);
  h += 4;
  size_t o = 0;
  do {
    size_t k = min(sizeof b - h, n - o);
    for (size_t i = 0; i < k; i++) b[h + i] = d[o + i] ^ mk[(o + i) & 3];
    size_t len = h + k, at = 0;
    while (at < len) { size_t w = tls.write(b + at, len - at); if (!w || w > len) return false; at += w; }
    o += k;
    h = 0;
  } while (o < n);
  return true;
}
static bool sendJson(JsonDocument& d) { String s; serializeJson(d, s); return wsSend(1, (const uint8_t*)s.c_str(), s.length()); }
static void status(JsonDocument& d) {
  d["bat"] = battery::percent(); d["mv"] = battery::milli(); d["bm"] = S.bat; d["usb"] = battery::usb() ? 1 : 0; d["rssi"] = (int)WiFi.RSSI(); d["wifi"] = ssid;
  d["cam"] = cam::name(); d["res"] = S.res; d["q"] = S.q; d["flip"] = S.flip ? 1 : 0; d["mirror"] = S.mirror ? 1 : 0; d["night"] = S.night; d["ev"] = S.ev;
  d["tx"] = (int)sendMs; d["kb"] = (int)(sendKb + 0.5f);
  d["low"] = battery::percent() >= 0 && battery::percent() <= S.low + 7 ? 1 : 0; d["ver"] = MO_VERSION;
}
static bool sendStatus() { JsonDocument d; d["t"] = "st"; status(d); lastSt = millis(); return sendJson(d); }

static bool wsOpen() {
  cpu(240);
  hello = false; views = 0; ahead = 0;
  tls.setCACert(ROOT_CAS);
  tls.setHandshakeTimeout(12);
  if (!tls.connect(HOST, 443)) {
    char e[90] = "";
    int c = tls.lastError(e, sizeof e);
    Serial.printf("TLS %d %s\n", c, e);
    state(LINKING, "can't reach error.blue");
    return false;
  }
  uint8_t k[16];
  for (int i = 0; i < 16; i++) k[i] = esp_random();
  String req = "GET " PATH_WS " HTTP/1.1\r\nHost: " HOST "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: " +
               base64::encode(k, 16) + "\r\nSec-WebSocket-Version: 13\r\nUser-Agent: MICRO.OCO/" MO_VERSION "\r\n\r\n";
  tls.print(req);
  String line;
  bool first = true, ok = false, end = false;
  uint32_t t0 = millis();
  while (!end && millis() - t0 < 10000) {
    if (!tls.available()) { if (!tls.connected()) break; delay(2); continue; }
    char c = tls.read();
    if (c == '\r') continue;
    if (c != '\n') { if (line.length() < 200) line += c; continue; }
    if (first) { ok = line.indexOf(" 101") > 0; first = false; if (!ok) Serial.println("SERVER " + line); }
    else if (!line.length()) end = true;
    line = "";
  }
  if (!ok || !end) { tls.stop(); state(LINKING, "error.blue said no"); return false; }
  lastRx = lastPing = millis();
  JsonDocument d;
  d["t"] = "hi"; d["key"] = key; d["code"] = code; d["fresh"] = fresh ? 1 : 0;
  status(d);
  return sendJson(d);
}
static void changed() {                            // settings that came from the app
  saveSettings();
  cam::look();
}
static bool frame() {                              // one frame in; false = the link broke
  uint8_t h[2];
  if (!readExact(h, 2)) return false;
  uint8_t op = h[0] & 15;
  uint64_t n = h[1] & 127;
  if (h[1] & 0x80) return false;
  if (n == 126) { uint8_t e[2]; if (!readExact(e, 2)) return false; n = e[0] << 8 | e[1]; }
  if (n > RX_MAX) return false;                    // (nothing that long is ever sent to it)
  if (!readExact(rx, n)) return false;
  rx[n] = 0;
  lastRx = millis();
  if (op == 8) return false;
  if (op == 9) return wsSend(10, rx, n);
  if (op != 1 || !strcmp((char*)rx, "pong")) return true;
  JsonDocument d;
  if (deserializeJson(d, (const char*)rx, n)) return true;
  const char* t = d["t"] | "";
  if (!strcmp(t, "a")) { if (ahead > 0) ahead = ahead - 1; lastAck = millis(); }
  else if (!strcmp(t, "view")) { views = d["n"] | 0; ahead = 0; calmAt = millis(); printState(); }
  else if (!strcmp(t, "ok")) { hello = true; fresh = false; state(ONLINE); }
  else if (!strcmp(t, "no")) {
    const char* e = d["e"] | "";
    state(REFUSED, !strcmp(e, "other") ? "another board is linked, and the login code is a different one" : !strcmp(e, "wait") ? "too many wrong codes, try later" : "login code: 4 to 12 digits");
    return false;
  } else if (!strcmp(t, "full")) { battery::full(); return sendStatus(); }
  else if (!strcmp(t, "set")) {
    int r = d["res"] | S.res, q = d["q"] | S.q;
    bool again = r != S.res || q != S.q;
    S.res = constrain(r, 0, 3); S.q = constrain(q, 0, 2);
    if (!d["flip"].isNull()) S.flip = (d["flip"] | 0) != 0;
    if (!d["mirror"].isNull()) S.mirror = (d["mirror"] | 0) != 0;
    S.night = constrain(d["night"] | S.night, 0, 2);
    S.ev = constrain(d["ev"] | S.ev, -2, 2);
    if (again) { cam::off(); ahead = 0; }
    changed();
    return sendStatus();
  }
  return true;
}
static bool picture() {                            // one picture out, when it's time; false = the link broke
  uint32_t now = millis();
  if (ahead >= 3) { if (now - lastAck > 6000) { ahead = 0; lastAck = now; } return true; }
  int cap = S.bat && !battery::usb() && S.fps ? S.fps : 20;
  if (now - lastPic < 1000u / cap) return true;
  static uint32_t failAt = 0;
  if (!cam::isOn()) {
    if (failAt && now - failAt < 5000) return true;
    cpu(240);
    WiFi.setSleep(false);
    if (!cam::on()) { failAt = millis(); return sendStatus(); }
    failAt = 0;
    return sendStatus();
  }
  camera_fb_t* f = esp_camera_fb_get();
  if (!f) { cam::off(); return true; }
  lastPic = now;
  if (!ahead) lastAck = now;
  ahead = ahead + 1;
  uint32_t t0 = millis();
  bool ok = f->len < 100 || wsSend(2, f->buf, f->len);
  sendMs = sendMs * 0.8f + (millis() - t0) * 0.2f;
  sendKb = sendKb * 0.8f + f->len / 1024.0f * 0.2f;
  if (f->len < 100) ahead = ahead - 1;
  esp_camera_fb_return(f);
  return ok;
}
static void doShot() {
  bool was = cam::isOn();
  cpu(240);
  if (!cam::on(true)) { Serial.println("ERR SHOT no camera"); return; }
  camera_fb_t* f = nullptr;
  for (int i = 0; i < (was ? 1 : 12); i++) { if (f) esp_camera_fb_return(f); f = esp_camera_fb_get(); if (!f) break; }   // let the light settle
  if (!f) Serial.println("ERR SHOT no picture");
  else {
    Serial.setTxTimeoutMs(300);
    Serial.printf("SHOT %s ", cam::name());
    for (size_t o = 0; o < f->len; o += 768) Serial.print(base64::encode(f->buf + o, min((size_t)768, f->len - o)));
    Serial.println();
    Serial.setTxTimeoutMs(20);
    esp_camera_fb_return(f);
  }
  if (!was) cam::off();
}
static void drop() { tls.stop(); hello = false; views = 0; ahead = 0; }

static void task(void*) {
  uint32_t next = 0, back = 2000;
  cam::on(true);                                   // is it there? Then to standby
  cam::off();
  for (;;) {
    delay(1);
    if (wantBye) { drop(); cam::off(); WiFi.disconnect(true); WiFi.mode(WIFI_OFF); saidBye = true; vTaskDelay(portMAX_DELAY); }
    if (wantShot) { wantShot = false; doShot(); }
    if (wantScan) { wantScan = false; doScan(); next = 0; }
    if (wantWifi) { wantWifi = false; drop(); WiFi.disconnect(); delay(100); load(); next = 0; back = 2000; ssid[0] = ip[0] = 0; msg[0] = 1; }
    if (wantCode) { wantCode = false; drop(); load(); fresh = true; next = 0; back = 2000; if (st == REFUSED || st == NOCODE) st = LINKING; }
    if (!nCred) { cam::off(); cpu(80); state(NOWIFI); delay(50); continue; }
    if (WiFi.status() != WL_CONNECTED) {
      if (hello || tls.connected()) drop();
      cam::off();
      if ((int32_t)(millis() - next) < 0) { cpu(80); delay(20); continue; }
      if (!join()) { next = millis() + back; back = min<uint32_t>(back * 2, 60000); continue; }
      back = 2000; next = 0;
    }
    if (!code.length()) { state(NOCODE); cpu(80); delay(50); continue; }
    if (st == REFUSED) { drop(); cpu(80); delay(50); continue; }
    if (!tls.connected()) {
      cam::off();
      if (hello) { drop(); state(LINKING, "the link broke"); next = millis() + 1000; }
      if ((int32_t)(millis() - next) < 0) { delay(20); continue; }
      state(LINKING, "calling error.blue");
      if (!wsOpen()) { drop(); next = millis() + back; back = min<uint32_t>(back * 2, 60000); }
      continue;
    }
    bool ok = true;
    while (ok && tls.available() > 0) ok = frame();
    uint32_t now = millis();
    if (ok && now - lastPing > 25000) { lastPing = now; ok = wsSend(1, (const uint8_t*)"ping", 4); }
    if (ok && now - lastRx > 65000) ok = false;
    if (ok && !hello && now - lastRx > 15000) ok = false;
    if (ok && hello) {
      back = 2000;
      if (views > 0) ok = picture();
      else if (cam::isOn() && now - calmAt > 4000) cam::off();
      if (ok && now - lastSt > (views > 0 ? 5000u : 60000u)) ok = sendStatus();
      if (!cam::isOn() && !views) { cpu(80); if (!WiFi.getSleep()) WiFi.setSleep(true); delay(20); }
    }
    if (!ok) { drop(); if (st != REFUSED) { state(LINKING, "the link broke"); next = millis() + back; back = min<uint32_t>(back * 2, 60000); } }
  }
}

void begin() {
  mbedtls_platform_set_calloc_free(tlsCalloc, tlsFree);
  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  WiFi.setHostname("micro-oco");
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t i) { why = i.wifi_sta_disconnected.reason; }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.mode(WIFI_STA);
  load();
  xTaskCreatePinnedToCore(task, "net", 16384, nullptr, 3, nullptr, 0);
}
void scan() { wantScan = true; }
void newWifi() { wantWifi = true; }
void newCode() { wantCode = true; }
void shot() { wantShot = true; }
bool resting() { return views == 0; }
void bye() { wantBye = true; for (int i = 0; i < 300 && !saidBye; i++) delay(20); }
}
