// MP3.EXE: WiFi and the link to error.blue. See net.h.
#include "net.h"
#include <ArduinoJson.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "certs.h"
#include "mbedtls/platform.h"
#include "player.h"

#define LK_HOST "error.blue"
#define LK_PORT 443
#define LK_PATH "/api/rlcd/link/ws"

namespace net {

static const char* ABC = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";   // (no 0/O, 1/I)
static const size_t RX_MAX = 300000;                           // the biggest message in: an upload piece (160 KB)

struct Cred { String ssid, pass; };
static Cred creds[5];
static int nCred = 0, credAt = 0;
struct Cmd { int r; char line[400]; };
struct Out { int r; String* text; };                            // r -1: an event for every page; -2: JSON as it is
struct Fetch { uint32_t id, size; char name[100]; };            // a song waiting on error.blue (1.8)

static SemaphoreHandle_t lock = nullptr;
static QueueHandle_t cmdQ = nullptr, outQ = nullptr, fetchQ = nullptr;
static uint32_t seenIds[16];                                    // songs already fetched / being fetched (not twice)
static int seenAt = 0;
static volatile int st = NOWIFI, nPages = 0, rssiNow = 0;
static volatile bool newWifi = false, newCodeF = false, scanning = false;
static char ipS[20] = "", ssidS[40] = "", codeS[8] = "", verS[12] = "", newsS[48] = "";
static volatile bool hasNews = false;

static WiFiClientSecure tls;
static bool insecure = false;
static uint8_t* rx = nullptr;
static uint32_t lastRx = 0, lastPing = 0;

// TLS takes its big buffers from PSRAM: the internal memory is for WiFi, the card and the speaker
static void* tlsCalloc(size_t n, size_t sz) {
  void* p = n * sz >= 1024 ? heap_caps_calloc(n, sz, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) : nullptr;
  if (!p) p = heap_caps_calloc(n, sz, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!p) p = heap_caps_calloc(n, sz, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return p;
}
static void tlsFree(void* p) { heap_caps_free(p); }

static void setNews(const char* s) {
  xSemaphoreTake(lock, portMAX_DELAY);
  snprintf(newsS, sizeof newsS, "%s", s);
  hasNews = true;
  xSemaphoreGive(lock);
}

// ---------------------------------------------------------------- WiFi and the code, kept on the board
static void addCred(const String& s, const String& p) {
  if (!s.length() || nCred >= 5) return;
  for (int i = 0; i < nCred; i++)
    if (creds[i].ssid == s && creds[i].pass == p) return;
  creds[nCred++] = {s, p};
}
static void loadCreds() {
  nCred = 0;
  credAt = 0;
  static const char* const NS[] = {"mp3net", "radio", "voyage", "clock", "music"};
  for (const char* ns : NS) {
    Preferences p;
    if (!p.begin(ns, true)) continue;
    String s = p.getString("ssid", ""), w = p.getString("pass", "");
    p.end();
    addCred(s, w);
  }
}
static void makeCode() {
  for (int i = 0; i < 6; i++) codeS[i] = ABC[esp_random() % 32];
  codeS[6] = 0;
  Preferences p;
  if (p.begin("rlcdlink", false)) { p.putString("code", codeS); p.end(); }
}
static void loadCode() {
  Preferences p;
  String c;
  if (p.begin("rlcdlink", true)) { c = p.getString("code", ""); p.end(); }
  bool ok = c.length() == 6;
  for (int i = 0; ok && i < 6; i++) ok = strchr(ABC, c[i]) != nullptr;
  if (ok) snprintf(codeS, sizeof codeS, "%s", c.c_str());
  else makeCode();
}

// ---------------------------------------------------------------- JSON text (valid UTF-8, the rest '?')
static void jsonEsc(const char* s, size_t n, String& o) {
  const uint8_t* p = (const uint8_t*)s;
  const uint8_t* e = p + n;
  char u[8];
  while (p < e) {
    uint8_t c = *p;
    if (c < 0x80) {
      if (c == '"') o += "\\\"";
      else if (c == '\\') o += "\\\\";
      else if (c == '\n') o += "\\n";
      else if (c == '\r') {}
      else if (c == '\t') o += "\\t";
      else if (c < 0x20) { snprintf(u, sizeof u, "\\u%04x", c); o += u; }
      else o += (char)c;
      p++;
      continue;
    }
    int len = (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 0;
    bool ok = len > 0 && p + len <= e;
    for (int i = 1; ok && i < len; i++) ok = (p[i] & 0xC0) == 0x80;
    if (!ok) { o += '?'; p++; continue; }
    o.concat((const char*)p, len);
    p += len;
  }
}

// ---------------------------------------------------------------- the WebSocket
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
    vTaskDelay(1);
  }
  return true;
}
static bool wsSend(uint8_t op, const uint8_t* d, size_t n) {
  uint8_t h[14];
  size_t hl = 2;
  h[0] = 0x80 | op;
  if (n < 126) h[1] = 0x80 | n;
  else if (n < 65536) { h[1] = 0x80 | 126; h[2] = n >> 8; h[3] = n & 255; hl = 4; }
  else { h[1] = 0x80 | 127; for (int i = 0; i < 8; i++) h[2 + i] = (uint8_t)((uint64_t)n >> (56 - 8 * i)); hl = 10; }
  uint32_t m = esp_random();
  memcpy(h + hl, &m, 4);
  const uint8_t* mk = h + hl;
  hl += 4;
  if (tls.write(h, hl) != hl) return false;
  static uint8_t buf[1024];
  for (size_t o = 0; o < n; o += sizeof(buf)) {
    size_t k = min(sizeof(buf), n - o);
    for (size_t i = 0; i < k; i++) buf[i] = d[o + i] ^ mk[(o + i) & 3];
    if (tls.write(buf, k) != k) return false;
  }
  return true;
}
static bool wsText(const String& s) { return wsSend(1, (const uint8_t*)s.c_str(), s.length()); }

static bool sayHi() {
  String m = "{\"t\":\"hi\",\"prog\":\"mp3\",\"hw\":\"s3-rlcd-4.2\",\"ver\":\"";
  m += verS;
  m += "\",\"ip\":\"";
  m += ipS;
  m += "\",\"rssi\":";
  m += String((int)rssiNow);
  m += ",\"wifi\":\"";
  jsonEsc(ssidS, strlen(ssidS), m);
  m += "\",\"card\":\"";
  const char* c = player::card();
  jsonEsc(c, strlen(c), m);
  m += "\"}";
  return wsText(m);
}

static bool wsOpen() {
  if (!insecure) tls.setCACert(ROOT_CAS);
  else tls.setInsecure();
  tls.setHandshakeTimeout(12);
  if (!tls.connect(LK_HOST, LK_PORT)) {
    char e[96] = "";
    int code = tls.lastError(e, sizeof(e));
    Serial.printf("LINK: TLS failed (%d) %s (internal free %u, biggest %u)\n", code, e,
                  (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
    String es = e;
    es.toUpperCase();
    if (!insecure && (es.indexOf("X509") >= 0 || es.indexOf("VERIFY") >= 0 || es.indexOf("CERT") >= 0)) {
      insecure = true;
      Serial.println("LINK: certificate check failed, going on without it");
    }
    return false;
  }
  uint8_t key[16];
  for (int i = 0; i < 16; i += 4) { uint32_t r = esp_random(); memcpy(key + i, &r, 4); }
  static const char* B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  char k64[25];
  int o = 0;
  for (int i = 0; i < 16; i += 3) {
    uint32_t v = key[i] << 16 | (i + 1 < 16 ? key[i + 1] << 8 : 0) | (i + 2 < 16 ? key[i + 2] : 0);
    k64[o++] = B64[v >> 18 & 63]; k64[o++] = B64[v >> 12 & 63];
    k64[o++] = i + 1 < 16 ? B64[v >> 6 & 63] : '='; k64[o++] = i + 2 < 16 ? B64[v & 63] : '=';
  }
  k64[o] = 0;
  char req[400];
  snprintf(req, sizeof req, "GET %s?role=dev&code=%s HTTP/1.1\r\nHost: %s\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
           "Sec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\nUser-Agent: MP3.EXE/%s\r\n\r\n", LK_PATH, codeS, LK_HOST, k64, verS);
  tls.print(req);
  String line;
  bool first = true, ok = false;
  uint32_t t0 = millis();
  while (millis() - t0 < 10000) {
    if (!tls.available()) { if (!tls.connected()) break; vTaskDelay(2); continue; }
    char c = tls.read();
    if (c == '\r') continue;
    if (c != '\n') { if (line.length() < 200) line += c; continue; }
    if (first) { ok = line.indexOf(" 101") > 0; first = false; if (!ok) Serial.printf("LINK: server said %s\n", line.c_str()); }
    else if (!line.length()) break;
    line = "";
  }
  if (!ok) { tls.stop(); return false; }
  Serial.printf("LINK: online, code %s\n", codeS);
  lastRx = lastPing = millis();
  return sayHi();
}

static bool sendOut(const Out& o) {
  if (o.r == -2) return wsText(*o.text);
  String m;
  m.reserve(o.text->length() + o.text->length() / 8 + 48);
  if (o.r >= 0) { m = "{\"t\":\"out\",\"r\":"; m += String(o.r); m += ",\"text\":\""; }
  else m = "{\"t\":\"ev\",\"text\":\"";
  jsonEsc(o.text->c_str(), o.text->length(), m);
  m += "\"}";
  return wsText(m);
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
  if (!readExact(rx, n, 20000)) return false;
  if (masked) for (size_t i = 0; i < n; i++) rx[i] ^= mk[i & 3];
  if (op == 1) {
    if (n == 4 && !memcmp(rx, "pong", 4)) return true;
    JsonDocument d;
    if (deserializeJson(d, (const char*)rx, n)) return true;
    const char* t = d["t"] | "";
    if (!strcmp(t, "cmd")) {
      Cmd c;
      c.r = d["r"] | 0;
      snprintf(c.line, sizeof c.line, "%s", (const char*)(d["line"] | ""));
      for (char* q = c.line; *q; q++) if (*q == '\n' || *q == '\r') *q = ' ';
      if (xQueueSend(cmdQ, &c, 0) != pdTRUE) {
        char b[64];
        snprintf(b, sizeof b, "{\"t\":\"out\",\"r\":%d,\"e\":\"busy\"}", c.r);
        return wsText(b);
      }
    } else if (!strcmp(t, "fetch")) {             // a song waits on error.blue: the fetch task gets it
      Fetch f;
      f.id = d["id"] | 0u;
      f.size = d["size"] | 0u;
      snprintf(f.name, sizeof f.name, "%s", (const char*)(d["name"] | ""));
      bool seen = false;
      for (uint32_t x : seenIds) seen |= x == f.id;
      if (f.id && f.size && f.name[0] && !seen && xQueueSend(fetchQ, &f, 0) == pdTRUE) { seenIds[seenAt] = f.id; seenAt = (seenAt + 1) % 16; }
    } else if (!strcmp(t, "pages")) {
      int k = d["n"] | 0;
      if (k > nPages) setNews("ERROR.BLUE/RLCD CONNECTED");
      nPages = k;
    }
  } else if (op == 2) {
    char rep[160];
    if (player::upload(rx, n, rep, sizeof rep)) {
      if (strstr(rep, "\"d\":1")) setNews("NEW SONG ON THE CARD");
      return wsText(rep);
    }
  }
  return true;
}

static void dropOuts() {
  Out o;
  while (xQueueReceive(outQ, &o, 0) == pdTRUE) delete o.text;
}

static void task(void*) {
  uint32_t joinAt = 0, nextTry = 0, backoff = 2000;
  bool begun = false;
  for (;;) {
    if (newWifi) {                                // new WiFi from USB: start again
      newWifi = false;
      if (tls.connected()) tls.stop();
      WiFi.disconnect(true);
      begun = false;
      loadCreds();
      st = nCred ? JOINING : NOWIFI;
    }
    if (newCodeF) { newCodeF = false; if (tls.connected()) tls.stop(); if (st == LINKED) st = LINKING; nextTry = 0; }
    if (scanning) { vTaskDelay(pdMS_TO_TICKS(100)); continue; }
    if (!nCred) {
      if (begun) { WiFi.disconnect(true); WiFi.mode(WIFI_OFF); begun = false; }
      st = NOWIFI;
      dropOuts();
      vTaskDelay(pdMS_TO_TICKS(300));
      continue;
    }
    if (WiFi.status() != WL_CONNECTED) {
      if (st >= LINKING) {                        // lost it: WiFi tries again by itself for a while
        tls.stop();
        st = JOINING; nPages = 0;
        joinAt = millis();
        dropOuts();
      }
      if (!begun || millis() - joinAt > 20000) {
        if (begun && nCred > 1) credAt = (credAt + 1) % nCred;   // that one didn't work: the next one
        WiFi.mode(WIFI_STA);
        WiFi.setSleep(false);
        WiFi.begin(creds[credAt].ssid.c_str(), creds[credAt].pass.c_str());
        snprintf(ssidS, sizeof ssidS, "%s", creds[credAt].ssid.c_str());
        begun = true;
        joinAt = millis();
        st = JOINING;
        Serial.printf("WIFI: joining %s\n", ssidS);
      }
      vTaskDelay(pdMS_TO_TICKS(250));
      continue;
    }
    if (st < LINKING) {
      snprintf(ipS, sizeof ipS, "%s", WiFi.localIP().toString().c_str());
      st = LINKING;
      Serial.printf("WIFI: on %s, %s\n", ssidS, ipS);
    }
    rssiNow = WiFi.RSSI();
    if (st != LINKED) {
      if (millis() < nextTry) { vTaskDelay(pdMS_TO_TICKS(100)); continue; }
      if (wsOpen()) {
        st = LINKED;
        backoff = 2000;
        char b[48];
        snprintf(b, sizeof b, "ONLINE  CODE %s", codeS);
        setNews(b);
      } else {
        tls.stop();
        nextTry = millis() + backoff;
        backoff = min<uint32_t>(backoff * 2, 30000);
      }
      continue;
    }
    // linked: what comes in, what the loop has for the pages, a ping now and then
    bool ok = true;
    int guard = 0;
    while (ok && tls.available() > 0 && guard++ < 4) ok = readFrame();
    Out o;
    while (ok && xQueueReceive(outQ, &o, 0) == pdTRUE) { ok = sendOut(o); delete o.text; }
    if (ok && millis() - lastPing > 30000) { lastPing = millis(); ok = wsText("ping"); }
    if (ok && millis() - lastRx > 80000) { Serial.println("LINK: nothing for 80 s"); ok = false; }
    if (!ok || !tls.connected()) {
      tls.stop();
      st = LINKING; nPages = 0;
      dropOuts();
      nextTry = millis() + 1500;
      continue;
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

// ---------------------------------------------------------------- songs from error.blue (1.8)
// The page uploads a song to error.blue at full speed; the board then downloads it in one go over its own HTTPS (no
// round trip per piece) and writes it to the card through player::upload, telling the pages how far it is.
static void sendRaw(const String& json) {
  Out o = {-2, new String(json)};
  if (xQueueSend(outQ, &o, pdMS_TO_TICKS(500)) != pdTRUE) delete o.text;
}
static uint8_t* fbuf = nullptr;
static const size_t FCH = 32768;
static bool download(const Fetch& f, char* err, size_t ecap) {
  WiFiClientSecure c;
  if (insecure) c.setInsecure(); else c.setCACert(ROOT_CAS);
  c.setHandshakeTimeout(15);
  HTTPClient http;
  char url[200];
  snprintf(url, sizeof url, "https://%s/api/rlcd/link/file?code=%s&id=%u", LK_HOST, codeS, (unsigned)f.id);
  if (!http.begin(c, url)) { snprintf(err, ecap, "CAN'T REACH ERROR.BLUE"); return false; }
  http.setTimeout(20000);
  int code = http.GET();
  if (code != 200) { snprintf(err, ecap, code == 404 ? "GONE FROM ERROR.BLUE" : "ERROR.BLUE SAID %d", code); http.end(); return false; }
  WiFiClient* st = http.getStreamPtr();
  const int nl = (int)strlen(f.name);
  uint8_t* data = fbuf + 17 + nl;
  uint32_t off = 0, lastSent = 0, t0 = millis();
  while (off < f.size) {
    size_t want = min((size_t)FCH, (size_t)(f.size - off)), got = 0;
    uint32_t lastData = millis();
    while (got < want) {
      int a = st->available();
      if (a > 0) {
        int r = st->read(data + got, min((size_t)a, want - got));
        if (r > 0) { got += r; lastData = millis(); continue; }
      }
      if (!st->connected() && st->available() <= 0) break;
      if (millis() - lastData > 20000) break;
      vTaskDelay(1);
    }
    if (got < want) { snprintf(err, ecap, "THE DOWNLOAD BROKE OFF"); http.end(); return false; }
    // as an upload piece: "MP3U" id, offset, total, name length, name, data
    uint8_t* h = fbuf;
    memcpy(h, "MP3U", 4);
    for (int i = 0; i < 4; i++) { h[4 + i] = f.id >> (8 * i); h[8 + i] = off >> (8 * i); h[12 + i] = f.size >> (8 * i); }
    h[16] = (uint8_t)nl;
    memcpy(h + 17, f.name, nl);
    char rep[160];
    player::upload(fbuf, 17 + nl + got, rep, sizeof rep);
    if (!strstr(rep, "\"e\":\"\"")) {                 // the card said no (full, can't write ...)
      const char* e = strstr(rep, "\"e\":\"");
      snprintf(err, ecap, "%.30s", e ? e + 5 : "CARD");
      char* q = strchr(err, '"');
      if (q) *q = 0;
      http.end();
      return false;
    }
    off += got;
    if (off >= f.size || off - lastSent >= 256 * 1024) { lastSent = off; sendRaw(rep); }
  }
  http.end();
  Serial.printf("FETCH: %s, %u KB in %u ms\n", f.name, (unsigned)(f.size >> 10), (unsigned)(millis() - t0));
  return true;
}
static void fetchTask(void*) {
  Fetch f;
  for (;;) {
    if (xQueueReceive(fetchQ, &f, portMAX_DELAY) != pdTRUE) continue;
    while (st != LINKED) vTaskDelay(pdMS_TO_TICKS(500));
    char err[48] = "";
    bool ok = false;
    for (int k = 0; k < 3 && !ok; k++) {
      err[0] = 0;
      ok = download(f, err, sizeof err);
      if (!ok && !strcmp(err, "GONE FROM ERROR.BLUE")) break;
      if (!ok) { Serial.printf("FETCH: %s (%s), again\n", f.name, err); vTaskDelay(pdMS_TO_TICKS(3000)); }
    }
    while (st != LINKED) vTaskDelay(pdMS_TO_TICKS(500));
    char b[96];
    if (ok) { snprintf(b, sizeof b, "{\"t\":\"got\",\"id\":%u}", (unsigned)f.id); setNews("NEW SONG ON THE CARD"); }
    else snprintf(b, sizeof b, "{\"t\":\"got\",\"id\":%u,\"e\":\"%s\"}", (unsigned)f.id, err);
    sendRaw(b);
  }
}

// ---------------------------------------------------------------- for the loop / USB
void begin(const char* ver) {
  snprintf(verS, sizeof verS, "%s", ver);
  mbedtls_platform_set_calloc_free(tlsCalloc, tlsFree);
  lock = xSemaphoreCreateMutex();
  cmdQ = xQueueCreate(4, sizeof(Cmd));
  outQ = xQueueCreate(16, sizeof(Out));
  rx = (uint8_t*)ps_malloc(RX_MAX + 1);
  fetchQ = xQueueCreate(8, sizeof(Fetch));
  fbuf = (uint8_t*)ps_malloc(17 + 128 + FCH);
  loadCode();
  loadCreds();
  st = nCred ? JOINING : NOWIFI;
  if (nCred) snprintf(ssidS, sizeof ssidS, "%s", creds[0].ssid.c_str());
  if (rx) xTaskCreatePinnedToCore(task, "net", 8192, nullptr, 2, nullptr, 0);
  if (fbuf && fetchQ) xTaskCreatePinnedToCore(fetchTask, "fetch", 10240, nullptr, 1, nullptr, 0);
}

void setWifi(const String& ssid, const String& pass) {
  Preferences p;
  if (p.begin("mp3net", false)) { p.putString("ssid", ssid); p.putString("pass", pass); p.end(); }
  newWifi = true;
}

int scan(Print& o) {
  scanning = true;
  vTaskDelay(pdMS_TO_TICKS(150));                 // (the task steps aside)
  if (WiFi.getMode() == WIFI_OFF) WiFi.mode(WIFI_STA);
  int n = WiFi.scanNetworks(false, false);
  if (n < 0) {                                    // busy joining: stop for a moment, scan, then join again
    WiFi.disconnect(false);
    delay(100);
    n = WiFi.scanNetworks(false, false);
    newWifi = true;
  }
  if (n < 0) { scanning = false; o.println("END SCAN 0 FAILED"); return 0; }
  int order[64], m = 0;
  for (int i = 0; i < n && m < 64; i++) {
    String name = WiFi.SSID(i);
    if (!name.length()) continue;                 // hidden
    bool dup = false;
    for (int k = 0; k < m; k++)
      if (WiFi.SSID(order[k]) == name) { if (WiFi.RSSI(i) > WiFi.RSSI(order[k])) order[k] = i; dup = true; break; }
    if (!dup) order[m++] = i;
  }
  for (int a = 0; a < m; a++)
    for (int b = a + 1; b < m; b++)
      if (WiFi.RSSI(order[b]) > WiFi.RSSI(order[a])) { int t = order[a]; order[a] = order[b]; order[b] = t; }
  for (int k = 0; k < m; k++) {
    int i = order[k];
    o.printf("NET %d|%d|%d|%s\n", (int)WiFi.RSSI(i), (int)WiFi.channel(i), WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? 1 : 0,
             WiFi.SSID(i).c_str());
  }
  WiFi.scanDelete();
  scanning = false;
  o.printf("END SCAN %d\n", m);
  return m;
}

const char* stateName() {
  static const char* const N[] = {"NO WIFI", "JOINING", "LINKING", "ONLINE"};
  return N[st & 3];
}
void status(Print& o) {
  o.printf("NET %s|%s|%s|%d|%s|%d\n", stateName(), st == NOWIFI ? "" : ssidS, st >= LINKING ? ipS : "", st >= LINKING ? (int)rssiNow : 0,
           codeS, (int)nPages);
}
const char* code() { return codeS; }
void newCode() { makeCode(); newCodeF = true; }
int state() { return st; }
int pages() { return nPages; }
const char* wifiName() { return ssidS; }

bool nextCmd(int& r, char* line, size_t cap) {
  Cmd c;
  if (!cmdQ || xQueueReceive(cmdQ, &c, 0) != pdTRUE) return false;
  r = c.r;
  snprintf(line, cap, "%s", c.line);
  return true;
}
void reply(int r, const String& text) {
  if (st != LINKED) return;
  Out o = {r, new String(text)};
  if (xQueueSend(outQ, &o, pdMS_TO_TICKS(200)) != pdTRUE) delete o.text;
}
void event(const String& text) {
  if (st != LINKED || nPages <= 0) return;
  Out o = {-1, new String(text)};
  if (xQueueSend(outQ, &o, 0) != pdTRUE) delete o.text;
}
bool news(char* out, size_t cap) {
  if (!hasNews || !lock) return false;
  xSemaphoreTake(lock, portMAX_DELAY);
  snprintf(out, cap, "%s", newsS);
  hasNews = false;
  xSemaphoreGive(lock);
  return true;
}

}  // namespace net
