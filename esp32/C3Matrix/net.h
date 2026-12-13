// net.h: MATRIX on WiFi (set on the web app over USB: scan, pick, password) and on error.blue, so the web app works from
// anywhere (https://error.blue/c3/matrix/): the board keeps one connection to error.blue's Home Front relay
// (src/homefront.js, as an LED MATRIX: mx:1) and answers the web app's requests through it, the same requests as over
// USB.   phone -> wss://error.blue/api/hf/ws?id=HF-3DXXXXXX&home=CODE  {t:"req", r, p:"/s"}
//              -> error.blue -> this board (wss://error.blue/thuisfront/dev/ws?id=...) -> {t:"res", r, s, j} back.
// The relay has its own task (the TLS connection never holds up the picture); the requests go to loop() through
// relayIn, the answers come back through relayOut. Also the clock from the internet (NTP).
//   /ws                    {on, st, ssid, rssi, ip, saved, net, up, id, home, link}
//   /wscan?go=1            start a scan;  /wscan  {busy} or {nets:[{s, r, e}]}   (USB only)
//   /wset?s=ssid&p=pass    save and connect (USB only)       /wdel  forget the WiFi (USB only)
//   /rset?on=0|1&new=1     the relay on / off, a new home code (the old link stops working) (USB only)
#pragma once
#include "certs.h"

#define RELAY_HOST "error.blue"
struct RelayReq { uint32_t r; char p[232]; };
struct RelayRes { uint32_t r; uint16_t s; char *j; };   // j: malloc'd JSON (or nullptr), freed by the relay task
QueueHandle_t relayIn = nullptr, relayOut = nullptr;
char relayId[16] = "", homeCode[13] = "";
volatile bool relayUp = false, relayKick = false;
volatile uint32_t relayReqs = 0, netReqAt = 0;
char wifiSsid[33] = "", wifiPass[65] = "";
bool wifiStarted = false, ntpStarted = false, relayStarted = false;
uint32_t wifiBegunAt = 0, scanAt = 0;
uint8_t scanTries = 0;
const char *scanErr = "";                           // why the last scan did not run (shown on the web app)
uint32_t minHeap = 0xFFFFFFFF;
extern float fps;
// portal.h (further down): the setup network for the phone
bool portalOn();
void wifiEvents();
const char *reasonText(uint8_t r);
extern volatile uint8_t staReason;
extern char apName[20], apPass[10];

void netLoad() {
  Preferences p;
  if (p.begin("c3matrix", true)) {
    p.getString("ssid", wifiSsid, sizeof wifiSsid);
    p.getString("pass", wifiPass, sizeof wifiPass);
    p.getString("home", homeCode, sizeof homeCode);
    p.end();
  }
  if (strlen(homeCode) < 6) {                       // the first start: a home code of its own (who knows it, reaches this)
    static const char A[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    for (int i = 0; i < 8; i++) homeCode[i] = A[esp_random() % (sizeof(A) - 1)];
    homeCode[8] = 0;
    if (p.begin("c3matrix", false)) { p.putString("home", homeCode); p.end(); }
  }
  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  snprintf(relayId, sizeof relayId, "HF-3D%02X%02X%02X", mac[3], mac[4], mac[5]);
}
bool wifiOn() { return wifiStarted && WiFi.status() == WL_CONNECTED; }
// the WiFi radio on (station): false if it could not start (no memory for it)
bool wifiInit() {
  if (wifiStarted) return true;
  WiFi.persistent(false);
  WiFi.setHostname("matrix");
  if (!WiFi.mode(WIFI_STA)) {
    Serial.printf("[wifi] could not start (%u bytes free, %u in one piece)\n", (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
    return false;
  }
  WiFi.setAutoReconnect(true);
  WiFi.setTxPower(WIFI_POWER_11dBm);                 // the small C3 boards dip (and restart) on full-power bursts
  for (int i = 0; i < 50 && !WiFi.STA.started(); i++) delay(10);
  wifiStarted = true;
  return true;
}
void wifiStart() {
  if (!wifiSsid[0] || !wifiInit()) return;
  wifiEvents();
  WiFi.disconnect(false, false);
  WiFi.begin(wifiSsid, wifiPass);
  wifiBegunAt = millis();
  Serial.printf("[wifi] connecting to %s\n", wifiSsid);
}
void relayStart();
void netStep(uint32_t now) {                       // loop(): the clock from the internet once on WiFi, the relay
  if (wifiOn() && !ntpStarted) { configTime(0, 0, "pool.ntp.org", "time.cloudflare.com"); ntpStarted = true; }
  if (wifiOn() && !relayStarted && !portalOn()) relayStart();   // its task (and stack) once on WiFi (setup closed)
  uint32_t h = ESP.getFreeHeap();
  if (h < minHeap) minHeap = h;
  static uint32_t retryAt = 0;                     // not connected for a long time: start again now and then
  bool scanning = scanAt && now - scanAt < 20000;
  if (!scanning && wifiStarted && wifiSsid[0] && WiFi.status() != WL_CONNECTED && now - wifiBegunAt > 60000 && (int32_t)(now - retryAt) >= 0) {
    retryAt = now + 60000;
    wifiStart();
  }
}

// ---------------------------------------------------------------- the relay (a WebSocket over TLS, by hand: little memory)
static WiFiClientSecure rtls;
static char rbuf[1024];

static bool rReadExact(uint8_t *p, size_t n, uint32_t ms = 8000) {
  uint32_t t0 = millis();
  while (n) {
    int a = rtls.available();
    if (a > 0) {
      int r = rtls.read(p, a < (int)n ? a : n);
      if (r > 0) { p += r; n -= r; t0 = millis(); continue; }
    }
    if (!rtls.connected() || millis() - t0 > ms) return false;
    vTaskDelay(1);
  }
  return true;
}
static bool rSend(uint8_t op, const uint8_t *d, size_t n) {
  uint8_t h[14];
  size_t hl = 2;
  h[0] = 0x80 | op;
  if (n < 126) h[1] = 0x80 | n;
  else { h[1] = 0x80 | 126; h[2] = n >> 8; h[3] = n & 255; hl = 4; }
  uint32_t m = esp_random();
  memcpy(h + hl, &m, 4);
  const uint8_t *mk = h + hl;
  hl += 4;
  if (rtls.write(h, hl) != hl) return false;
  uint8_t buf[256];
  for (size_t o = 0; o < n; o += sizeof(buf)) {
    size_t k = n - o < sizeof(buf) ? n - o : sizeof(buf);
    for (size_t i = 0; i < k; i++) buf[i] = d[o + i] ^ mk[(o + i) & 3];
    if (rtls.write(buf, k) != k) return false;
  }
  return true;
}
static bool rText(const String &s) { return rSend(1, (const uint8_t *)s.c_str(), s.length()); }

static bool rOpen() {
  rtls.setCACert(LINK_ROOT_CAS);
  rtls.setHandshakeTimeout(12);
  if (!rtls.connect(RELAY_HOST, 443)) { Serial.printf("[relay] TLS failed (%u bytes free)\n", (unsigned)ESP.getFreeHeap()); return false; }
  uint8_t key[16];
  for (int i = 0; i < 16; i += 4) { uint32_t r = esp_random(); memcpy(key + i, &r, 4); }
  static const char *B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  char k64[25];
  int o = 0;
  for (int i = 0; i < 16; i += 3) {
    uint32_t v = key[i] << 16 | (i + 1 < 16 ? key[i + 1] << 8 : 0) | (i + 2 < 16 ? key[i + 2] : 0);
    k64[o++] = B64[v >> 18 & 63]; k64[o++] = B64[v >> 12 & 63];
    k64[o++] = i + 1 < 16 ? B64[v >> 6 & 63] : '='; k64[o++] = i + 2 < 16 ? B64[v & 63] : '=';
  }
  k64[o] = 0;
  String req = String("GET /thuisfront/dev/ws?id=") + relayId + " HTTP/1.1\r\nHost: " RELAY_HOST "\r\nUpgrade: websocket\r\n"
               "Connection: Upgrade\r\nSec-WebSocket-Key: " + k64 + "\r\nSec-WebSocket-Version: 13\r\nUser-Agent: MATRIX/" FW_VERSION "\r\n\r\n";
  rtls.print(req);
  String line;
  bool first = true, ok = false;
  uint32_t t0 = millis();
  while (millis() - t0 < 10000) {
    if (!rtls.available()) { if (!rtls.connected()) break; vTaskDelay(2); continue; }
    char c = rtls.read();
    if (c == '\r') continue;
    if (c != '\n') { if (line.length() < 200) line += c; continue; }
    if (first) { ok = line.indexOf(" 101") > 0; first = false; if (!ok) Serial.printf("[relay] error.blue said %s\n", line.c_str()); }
    else if (!line.length()) break;
    line = "";
  }
  if (!ok) { rtls.stop(); return false; }
  String s = String("{\"t\":\"hi\",\"id\":\"") + relayId + "\",\"name\":";
  jstr(s, btName);
  s += ",\"kind\":\"esp\",\"ver\":\"matrix " FW_VERSION "\",\"mx\":1,\"hw\":\"\",\"home\":\""; s += homeCode;
  s += "\",\"wifi\":"; jstr(s, WiFi.SSID().c_str());
  s += ",\"ip\":\""; s += WiFi.localIP().toString(); s += "\",\"rssi\":"; s += WiFi.RSSI(); s += '}';
  rText(s);
  Serial.printf("[relay] on error.blue as %s\n", relayId);
  return true;
}

// one frame: a short text message (a request) is handled, anything else (the relay's state, pictures) is read and dropped
static bool rFrame() {
  uint8_t h[2];
  if (!rReadExact(h, 2)) return false;
  uint8_t op = h[0] & 15;
  bool masked = h[1] & 0x80;
  uint64_t n = h[1] & 127;
  if (n == 126) { uint8_t e[2]; if (!rReadExact(e, 2)) return false; n = e[0] << 8 | e[1]; }
  else if (n == 127) { uint8_t e[8]; if (!rReadExact(e, 8)) return false; n = 0; for (int i = 0; i < 8; i++) n = n << 8 | e[i]; }
  uint8_t mk[4] = { 0, 0, 0, 0 };
  if (masked && !rReadExact(mk, 4)) return false;
  bool keep = (op == 1 || op == 9) && (h[0] & 0x80) && n < sizeof(rbuf);
  if (!keep) {
    uint8_t junk[128];
    while (n) { size_t k = n < sizeof(junk) ? n : sizeof(junk); if (!rReadExact(junk, k, 15000)) return false; n -= k; }
    return op != 8;
  }
  if (!rReadExact((uint8_t *)rbuf, n)) return false;
  if (masked) for (uint64_t i = 0; i < n; i++) rbuf[i] ^= mk[i & 3];
  rbuf[n] = 0;
  if (op == 9) return rSend(10, (const uint8_t *)rbuf, n);
  if (!strstr(rbuf, "\"req\"")) return true;
  JsonDocument d;
  if (deserializeJson(d, rbuf, n)) return true;
  if (strcmp(d["t"] | "", "req")) return true;
  RelayReq q;
  q.r = d["r"] | 0;
  strlcpy(q.p, d["p"] | "", sizeof(q.p));
  if (xQueueSend(relayIn, &q, 0) != pdTRUE) {         // too many at once: busy
    char b[64];
    snprintf(b, sizeof(b), "{\"t\":\"res\",\"r\":%lu,\"s\":503,\"j\":null}", (unsigned long)q.r);
    rText(b);
  }
  return true;
}

static void relayTask(void *) {
  uint32_t nextTry = 0, backoff = 3000, lastPing = 0, lookAt = 0;
  for (;;) {
    uint32_t now = millis();
    // music.h's tempo look-up for a new song (blocking HTTP, a second or two): here, when the web app is quiet
    if (now - lookAt > 500 && now - netReqAt > 3000) { lookAt = now; amsStep(); }
    if (!wifiOn() || !dev.net) {
      if (relayUp) { rtls.stop(); relayUp = false; }
      vTaskDelay(pdMS_TO_TICKS(500));
      continue;
    }
    if (!relayUp) {
      if ((int32_t)(now - nextTry) < 0) { vTaskDelay(pdMS_TO_TICKS(200)); continue; }
      if (ESP.getMaxAllocHeap() < 30000 || ESP.getFreeHeap() < 60000) {   // TLS needs about 45 KB: wait for it
        nextTry = millis() + 5000;
        continue;
      }
      relayUp = rOpen();
      if (!relayUp) { nextTry = millis() + backoff; backoff = backoff < 60000 ? backoff * 2 : 60000; continue; }
      backoff = 3000;
      lastPing = millis();
    }
    RelayRes rr;
    bool ok = true;
    while (ok && xQueueReceive(relayOut, &rr, 0) == pdTRUE) {
      String s = String("{\"t\":\"res\",\"r\":") + rr.r + ",\"s\":" + rr.s + ",\"j\":" + (rr.j ? rr.j : "null") + "}";
      free(rr.j);
      ok = rText(s);
    }
    if (relayKick) { relayKick = false; ok = false; }
    uint32_t t0 = millis();
    while (ok && rtls.available() >= 2 && millis() - t0 < 50) ok = rFrame();
    if (ok && millis() - lastPing > 15000) {
      lastPing = millis();
      char b[112];
      snprintf(b, sizeof(b), "{\"t\":\"ping\",\"rssi\":%d,\"fps\":%d,\"heap\":%u,\"minheap\":%u}", WiFi.RSSI(), (int)fps,
               (unsigned)ESP.getFreeHeap(), (unsigned)minHeap);
      ok = rText(b);
    }
    if (!ok || !rtls.connected()) {
      Serial.println("[relay] connection lost");
      rtls.stop();
      relayUp = false;
      nextTry = millis() + 2000;
    }
    vTaskDelay(pdMS_TO_TICKS(8));
  }
}
void relayBegin() {
  relayIn = xQueueCreate(6, sizeof(RelayReq));
  relayOut = xQueueCreate(6, sizeof(RelayRes));
}
void relayStart() {
  if (relayStarted) return;
  relayStarted = xTaskCreatePinnedToCore(relayTask, "relay", 10240, nullptr, 1, nullptr, 0) == pdPASS;
}

// ---------------------------------------------------------------- routes
bool viaUsb = true;                                // the request in hand came over the cable (not through error.blue)
String heapNote() { return String(",\"heap\":") + ESP.getFreeHeap() + ",\"max\":" + ESP.getMaxAllocHeap(); }
String wsJson() {
  String o = "{\"on\":"; o += wifiOn() ? 1 : 0;
  o += ",\"st\":"; o += wifiStarted ? (int)WiFi.status() : -1;
  o += ",\"ssid\":"; jstr(o, wifiSsid);
  o += ",\"rssi\":"; o += wifiOn() ? WiFi.RSSI() : 0;
  o += ",\"ip\":\""; o += wifiOn() ? WiFi.localIP().toString() : String(""); o += '"';
  o += ",\"saved\":"; o += wifiSsid[0] ? 1 : 0;
  o += ",\"why\":\""; o += wifiOn() ? "" : reasonText(staReason); o += '"';
  o += ",\"ap\":"; if (portalOn()) jstr(o, apName); else o += "null";
  o += ",\"net\":"; o += dev.net;
  o += ",\"up\":"; o += relayUp ? 1 : 0;
  o += ",\"id\":\""; o += relayId; o += '"';
  o += heapNote();
  if (viaUsb) { o += ",\"home\":\""; o += homeCode; o += '"'; }   // the link's secret: only over the cable
  o += ",\"link\":\"https://error.blue/c3/matrix/#"; o += relayId; o += ':'; if (viaUsb) o += homeCode; o += '"';
  o += '}';
  return o;
}
void webWifi() { webJson(wsJson()); }
// a scan: the radio on, no connecting going on (the chip refuses to scan while it tries to join), 400 ms a channel
// (Bluetooth shares the radio), tried twice
bool scanStart() {
  scanErr = "";
  if (!wifiInit()) { scanErr = "the WiFi could not start: too little memory free"; return false; }
  if (WiFi.status() != WL_CONNECTED) WiFi.disconnect(false, false);
  WiFi.scanDelete();
  int16_t r = WiFi.scanNetworks(true, false, false, 400);
  if (r == WIFI_SCAN_FAILED) { delay(400); WiFi.disconnect(false, false); r = WiFi.scanNetworks(true, false, false, 400); }
  if (r == WIFI_SCAN_FAILED) { scanErr = "the WiFi chip did not start the scan"; scanAt = 0; return false; }
  scanAt = millis();
  return true;
}
static int namedNets(int n) { int k = 0; for (int i = 0; i < n; i++) if (WiFi.SSID(i).length()) k++; return k; }
void webWifiScan() {
  if (!viaUsb) { webJson("{\"err\":\"usb only\"}"); return; }
  if (reqHas("go")) {
    scanTries = 0;
    if (!scanStart()) { String o = "{\"err\":"; jstr(o, scanErr); webJson(o + heapNote() + "}"); return; }
    webJson("{\"busy\":1}");
    return;
  }
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) { webJson("{\"busy\":1}"); return; }
  if (n >= 0 && namedNets(n) == 0 && scanTries < 2 && scanAt) {   // nothing heard (Bluetooth had the radio?): again
    scanTries++;
    Serial.println("[wifi] the scan heard nothing: once more");
    if (scanStart()) { webJson("{\"busy\":1}"); return; }
  }
  if (n < 0) {
    String o = "{\"nets\":[],\"err\":";
    jstr(o, scanErr[0] ? scanErr : scanAt ? "the scan did not finish" : "no scan started");
    webJson(o + heapNote() + "}");
    scanAt = 0;
    return;
  }
  scanAt = 0;
  Serial.printf("[wifi] the scan found %d networks\n", n);
  String o = "{\"nets\":[";
  int k = 0;
  for (int i = 0; i < n && k < 20; i++) {
    String s = WiFi.SSID(i);
    if (!s.length()) continue;
    bool dup = false;
    for (int j = 0; j < i; j++) if (WiFi.SSID(j) == s) dup = true;
    if (dup) continue;
    if (k++) o += ',';
    o += "{\"s\":"; jstr(o, s.c_str()); o += ",\"r\":"; o += WiFi.RSSI(i); o += ",\"e\":"; o += WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? 0 : 1; o += '}';
  }
  o += "]}";
  webJson(o);
}
void webWifiSet() {
  if (!viaUsb) { webJson("{\"err\":\"usb only\"}"); return; }
  String s = reqArg("s"), pw = reqArg("p");
  if (s.length() && s.length() < sizeof wifiSsid && pw.length() < sizeof wifiPass) {
    strlcpy(wifiSsid, s.c_str(), sizeof wifiSsid);
    strlcpy(wifiPass, pw.c_str(), sizeof wifiPass);
    Preferences p;
    if (p.begin("c3matrix", false)) { p.putString("ssid", wifiSsid); p.putString("pass", wifiPass); p.end(); }
    wifiStart();
  }
  webWifi();
}
void webWifiDel() {
  if (!viaUsb) { webJson("{\"err\":\"usb only\"}"); return; }
  wifiSsid[0] = wifiPass[0] = 0;
  Preferences p;
  if (p.begin("c3matrix", false)) { p.remove("ssid"); p.remove("pass"); p.end(); }
  if (wifiStarted) WiFi.disconnect(true, true);
  webWifi();
}
void webRelaySet() {
  if (!viaUsb) { webJson("{\"err\":\"usb only\"}"); return; }
  if (reqHas("on")) { dev.net = argInt("on", 0, 1, 1); devSaveSoon(); }
  if (reqHas("new")) {
    static const char A[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    for (int i = 0; i < 8; i++) homeCode[i] = A[esp_random() % (sizeof(A) - 1)];
    homeCode[8] = 0;
    Preferences p;
    if (p.begin("c3matrix", false)) { p.putString("home", homeCode); p.end(); }
    relayKick = true;                              // the relay task closes it and comes back with the new code
  }
  webWifi();
}
