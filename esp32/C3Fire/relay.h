// relay.h: the campfire on error.blue's Home Front relay (src/homefront.js), so its page also works from
// https://error.blue/c3/fire/ (https: the only way an iPhone lets a page use the microphone), from anywhere:
//   phone -> wss://error.blue/api/hf/ws?id=HF-C3XXXX&home=CODE  {t:"req", r, p:"/fx?blow=1&s=60"}
//         -> error.blue -> this board (wss://error.blue/thuisfront/dev/ws?id=HF-C3XXXX, as an LED MATRIX: mx:1)
//         -> {t:"res", r, s, j} back the same way.
// Its own task: the TLS connection never holds up the fire. The requests go to loop() through relayIn (the fire
// isn't shared between tasks); the answers come back through relayOut.
#pragma once
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <link_certs.h>

#define RELAY_HOST "error.blue"
struct RelayReq { uint32_t r; char p[232]; };
struct RelayRes { uint32_t r; uint16_t s; char *j; };   // j: malloc'd JSON (or nullptr), freed by the relay task
QueueHandle_t relayIn = nullptr, relayOut = nullptr;
char relayId[16] = "", relayHome[13] = "";
volatile bool relayUp = false;
extern float fps;

static WiFiClientSecure rtls;
static char rbuf[2048];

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
  if (!rtls.connect(RELAY_HOST, 443)) { Serial.println("[relay] TLS failed"); return false; }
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
               "Connection: Upgrade\r\nSec-WebSocket-Key: " + k64 + "\r\nSec-WebSocket-Version: 13\r\nUser-Agent: CAMPFIRE/1\r\n\r\n";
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
  JsonDocument d;
  d["t"] = "hi"; d["id"] = relayId; d["name"] = "CAMPFIRE"; d["kind"] = "esp"; d["ver"] = "c3fire"; d["mx"] = 1;
  d["home"] = relayHome; d["wifi"] = WiFi.SSID(); d["ip"] = WiFi.localIP().toString(); d["rssi"] = WiFi.RSSI();
  String s;
  serializeJson(d, s);
  rText(s);
  Serial.printf("[relay] on error.blue as %s (home %s)\n", relayId, relayHome);
  return true;
}

// one frame: a short text message (a request) is handled, anything else is read and dropped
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
  if (!keep) {                                        // a picture, a long state, a continuation: drop it
    uint8_t junk[128];
    while (n) { size_t k = n < sizeof(junk) ? n : sizeof(junk); if (!rReadExact(junk, k, 15000)) return false; n -= k; }
    return op != 8;
  }
  if (!rReadExact((uint8_t *)rbuf, n)) return false;
  if (masked) for (uint64_t i = 0; i < n; i++) rbuf[i] ^= mk[i & 3];
  rbuf[n] = 0;
  if (op == 9) return rSend(10, (const uint8_t *)rbuf, n);
  if (!strstr(rbuf, "\"req\"")) return true;          // the state etc.: not for a campfire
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
  uint32_t nextTry = 0, backoff = 2000, lastPing = 0;
  for (;;) {
    uint32_t now = millis();
    if (!ErrorLink::online()) {
      if (relayUp) { rtls.stop(); relayUp = false; }
      vTaskDelay(pdMS_TO_TICKS(500));
      continue;
    }
    if (!relayUp) {
      if ((int32_t)(now - nextTry) < 0) { vTaskDelay(pdMS_TO_TICKS(200)); continue; }
      relayUp = rOpen();
      if (!relayUp) { nextTry = millis() + backoff; backoff = backoff < 60000 ? backoff * 2 : 60000; continue; }
      backoff = 2000;
      lastPing = millis();
    }
    RelayRes rr;
    bool ok = true;
    while (ok && xQueueReceive(relayOut, &rr, 0) == pdTRUE) {
      String s = String("{\"t\":\"res\",\"r\":") + rr.r + ",\"s\":" + rr.s + ",\"j\":" + (rr.j ? rr.j : "null") + "}";
      free(rr.j);
      ok = rText(s);
    }
    uint32_t t0 = millis();
    while (ok && rtls.available() >= 2 && millis() - t0 < 50) ok = rFrame();
    if (ok && millis() - lastPing > 15000) {
      lastPing = millis();
      char b[96];
      snprintf(b, sizeof(b), "{\"t\":\"ping\",\"rssi\":%d,\"fps\":%d,\"heap\":%u}", WiFi.RSSI(), (int)fps, (unsigned)ESP.getFreeHeap());
      ok = rText(b);
    }
    if (!ok || !rtls.connected()) {
      Serial.println("[relay] connection lost");
      rtls.stop();
      relayUp = false;
      nextTry = millis() + 1000;
    }
    vTaskDelay(pdMS_TO_TICKS(8));
  }
}
void relayBegin(const char *id, const char *home) {
  strlcpy(relayId, id, sizeof(relayId));
  strlcpy(relayHome, home, sizeof(relayHome));
  relayIn = xQueueCreate(8, sizeof(RelayReq));
  relayOut = xQueueCreate(8, sizeof(RelayRes));
  xTaskCreate(relayTask, "relay", 10240, nullptr, 1, nullptr);
}
