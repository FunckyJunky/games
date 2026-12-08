// VOYAGE.EXE: WiFi and the WebSocket to error.blue (wss://error.blue/api/voyage/link/ws?code=XXXXXX&role=dev), on its
// own task (core 0) so the screen and the buttons never wait for the network. What comes in goes into L.ship / L.map
// under L.lock; the screen side copies it out.
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "link.h"
#include "parse.h"
#include "certs.h"
#include "audio.h"

LinkShared L;

static WiFiClientSecure tls;
static bool insecure = false;
static uint32_t lastRx = 0, lastPing = 0;
static char* rx = nullptr;                       // one message (PSRAM)
static const size_t RX_MAX = 40000;
static MapFrame* mapIn = nullptr;                // a map as it comes in, then swapped in under the lock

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
  else { h[1] = 0x80 | 126; h[2] = n >> 8; h[3] = n & 255; hl = 4; }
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
static bool wsText(const char* s) { return wsSend(1, (const uint8_t*)s, strlen(s)); }

static void setLink(int s) {
  if (L.link == s) return;
  xSemaphoreTake(L.lock, portMAX_DELAY);
  L.link = s;
  if (s != LK_UP) L.game = false;
  L.dirty = true;
  xSemaphoreGive(L.lock);
}

static void sayHi() {
  char b[160];
  snprintf(b, sizeof b, "{\"t\":\"hi\",\"hw\":\"s3-rlcd-4.2\",\"ver\":\"%s\",\"w\":%d,\"h\":%d,\"zoom\":%d,\"spk\":%d,\"vol\":%d}",
           L.ver, MAP_W, MAP_H, L.zoom, audio::ok() ? 1 : 0, audio::vol());
  wsText(b);
}

static bool wsOpen() {
  if (!insecure) tls.setCACert(ROOT_CAS); else tls.setInsecure();
  tls.setHandshakeTimeout(12);
  if (!tls.connect(VL_HOST, VL_PORT)) {
    char e[96] = "";
    int code = tls.lastError(e, sizeof(e));
    Serial.printf("LINK: TLS failed (%d) %s\n", code, e);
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
  char req[400];
  snprintf(req, sizeof req, "GET %s?role=dev&code=%s HTTP/1.1\r\nHost: %s\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
           "Sec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\nUser-Agent: VOYAGE.EXE/%s\r\n\r\n", VL_PATH, L.code, VL_HOST, k64, L.ver);
  tls.print(req);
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
  Serial.printf("LINK: connected, code %s\n", L.code);
  lastRx = lastPing = millis();
  sayHi();
  return true;
}

// one frame; false = the connection broke
static bool readFrame() {
  uint8_t h[2];
  if (!readExact(h, 2)) return false;
  uint8_t op = h[0] & 15;
  bool masked = h[1] & 0x80;
  uint64_t n = h[1] & 127;
  if (n == 126) { uint8_t e[2]; if (!readExact(e, 2)) return false; n = e[0] << 8 | e[1]; }
  else if (n == 127) { uint8_t e[8]; if (!readExact(e, 8)) return false; n = 0; for (int i = 0; i < 8; i++) n = n << 8 | e[i]; }
  uint8_t mk[4] = {0, 0, 0, 0};
  if (masked && !readExact(mk, 4)) return false;
  lastRx = millis();
  if (op >= 8) {                                  // close, ping, pong
    uint8_t c[126];
    if (n > sizeof(c) || !readExact(c, n)) return false;
    if (op == 8) return false;
    if (op == 9) wsSend(10, c, n);
    return true;
  }
  if (n > RX_MAX) {                               // too big for us: read it away
    uint8_t b[256];
    while (n) { size_t k = min((size_t)n, sizeof b); if (!readExact(b, k)) return false; n -= k; }
    return true;
  }
  if (!readExact((uint8_t*)rx, n, 15000)) return false;
  if (masked) for (size_t i = 0; i < n; i++) rx[i] ^= mk[i & 3];
  if (op == 1) {
    if (n == 4 && !memcmp(rx, "pong", 4)) return true;
    rx[n] = 0;
    int k = parseKind(rx, n);
    if (k == MSG_STATE) {
      static Ship tmp;
      if (parseState(rx, n, tmp)) {
        xSemaphoreTake(L.lock, portMAX_DELAY);
        tmp.at = millis();
        L.ship = tmp;
        trailAdd(L.trail, tmp.x, tmp.y);
        L.game = !tmp.aw;                                  // (aw: the game is closed, error.blue flies her on)
        L.states++;
        L.dirty = true;
        xSemaphoreGive(L.lock);
      }
    } else if (k == MSG_SAY) {
      static Said tmp;
      if (parseSay(rx, n, tmp)) {
        xSemaphoreTake(L.lock, portMAX_DELAY);
        for (int i = NSAID - 1; i > 0; i--) L.said[i] = L.said[i - 1];
        L.said[0] = tmp;
        if (L.nsaid < NSAID) L.nsaid++;
        L.words++;
        L.dirty = true;
        xSemaphoreGive(L.lock);
      }
    } else if (k == MSG_GAME) {
      int on = parseGameOn(rx, n);
      if (on >= 0) { xSemaphoreTake(L.lock, portMAX_DELAY); L.game = on; L.dirty = true; xSemaphoreGive(L.lock); }
    }
  } else if (op == 2 && n >= 4 && !memcmp(rx, "LVA1", 4)) {
    audio::feed((const uint8_t*)rx, n);          // what is said, for the speaker
    L.sounds++;
  } else if (op == 2) {
    if (parseMapHead((const uint8_t*)rx, n, *mapIn)) {
      memcpy(mapIn->bits, rx + 32, mapIn->w * mapIn->h / 8);
      mapIn->have = true;
      mapIn->at = millis();
      xSemaphoreTake(L.lock, portMAX_DELAY);
      MapFrame* t = L.map; L.map = mapIn; mapIn = t;   // (the screen side reads L.map under the lock)
      L.maps++;
      L.dirty = true;
      xSemaphoreGive(L.lock);
    }
  }
  return true;
}

static void netTask(void*) {
  uint32_t wifiT0 = 0, nextTry = 0, backoff = 2000;
  bool wifiBegun = false;
  char ssidNow[40] = "";
  for (;;) {
    if (L.newWifi) {                              // new WiFi (USB), or a new code: start again
      L.newWifi = false;
      if (tls.connected()) tls.stop();
      WiFi.disconnect(true);
      wifiBegun = false;
      setLink(L.ssid[0] ? LK_WIFI : LK_NOWIFI);
    }
    if (L.newCode) { L.newCode = false; if (tls.connected()) tls.stop(); if (L.link == LK_UP) setLink(LK_SERVER); }
    if (!L.ssid[0]) { setLink(LK_NOWIFI); vTaskDelay(pdMS_TO_TICKS(300)); continue; }
    if (WiFi.status() != WL_CONNECTED) {
      if (L.link == LK_UP || L.link == LK_SERVER) { tls.stop(); setLink(LK_WIFI); }
      if (!wifiBegun || strcmp(ssidNow, L.ssid) || millis() - wifiT0 > 20000) {
        WiFi.mode(WIFI_STA);
        WiFi.setSleep(false);
        WiFi.begin(L.ssid, L.pass);
        snprintf(ssidNow, sizeof ssidNow, "%s", L.ssid);
        wifiBegun = true; wifiT0 = millis();
        setLink(LK_WIFI);
        Serial.printf("WIFI: joining %s\n", L.ssid);
      }
      vTaskDelay(pdMS_TO_TICKS(250));
      continue;
    }
    if (L.link < LK_SERVER) { snprintf(L.ip, sizeof L.ip, "%s", WiFi.localIP().toString().c_str()); setLink(LK_SERVER); Serial.printf("WIFI: on, %s\n", L.ip); }
    L.rssi = WiFi.RSSI();
    if (L.link != LK_UP) {
      if (millis() < nextTry) { vTaskDelay(pdMS_TO_TICKS(100)); continue; }
      if (wsOpen()) { setLink(LK_UP); backoff = 2000; }
      else { nextTry = millis() + backoff; backoff = min<uint32_t>(backoff * 2, 30000); }
      continue;
    }
    // connected: what comes, the zoom when KEY changed it, a ping now and then
    bool ok = true;
    int guard = 0;
    while (ok && tls.available() > 0 && guard++ < 8) ok = readFrame();
    if (ok && L.sendZoom) {
      L.sendZoom = false;
      char b[40];
      snprintf(b, sizeof b, "{\"t\":\"zoom\",\"z\":%d}", L.zoom);
      ok = wsText(b);
    }
    if (ok && L.sendSpk) {
      L.sendSpk = false;
      char b[48];
      snprintf(b, sizeof b, "{\"t\":\"spk\",\"spk\":%d,\"vol\":%d}", audio::ok() ? 1 : 0, audio::vol());
      ok = wsText(b);
    }
    if (ok && millis() - lastPing > 30000) { lastPing = millis(); ok = wsText("ping"); }
    if (ok && millis() - lastRx > 80000) { Serial.println("LINK: nothing for 80 s"); ok = false; }
    if (!ok || !tls.connected()) { tls.stop(); setLink(LK_SERVER); nextTry = millis() + 1500; continue; }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void linkBegin() {
  L.lock = xSemaphoreCreateMutex();
  rx = (char*)ps_malloc(RX_MAX + 1);
  if (!rx) rx = (char*)malloc(RX_MAX + 1);
  L.map = (MapFrame*)ps_calloc(1, sizeof(MapFrame));
  mapIn = (MapFrame*)ps_calloc(1, sizeof(MapFrame));
  if (!L.map) L.map = new MapFrame();
  if (!mapIn) mapIn = new MapFrame();
  xTaskCreatePinnedToCore(netTask, "net", 16384, nullptr, 1, nullptr, 0);
}
