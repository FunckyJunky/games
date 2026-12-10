#include "stream.h"
#include <Arduino.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <WiFi.h>
#include <math.h>
#include "player_html.h"
#include "battery.h"

namespace stream {

static const int RATE = 16000;
static const uint32_t RN = RATE * 8;      // 8 s of room
static const uint32_t PRE = RATE * 3 / 10; // 0.3 s in hand before it starts

static esp_codec_dev_handle_t out = nullptr;
static void (*feedFn)(const int16_t*, int) = nullptr;
static int16_t* ring = nullptr;
static volatile uint32_t wr = 0, rd = 0;
static volatile bool playing = false, prebuf = true, pausedF = false, flush = false;
static volatile uint32_t lastSound = 0;
static volatile int v = 70;
static volatile int32_t gainQ = 32768;
static volatile int wantScene = -1, wantAuto = -1;
static volatile int clients = 0;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static Track tr;
static bool haveTrack = false;
static uint32_t trackAt = 0;
static int bScene = 0;
static bool bAuto = true;
static char bName[24] = "";

static WebServer* http = nullptr;
static WebSocketsServer* ws = nullptr;

static int32_t gainOf(int vol) { return vol <= 0 ? 0 : (int32_t)(32768.f * powf(10.f, (-30.f + 0.3f * (vol > 100 ? 100 : vol)) / 20.f)); }

// ---------------------------------------------------------------- the speaker

static void speakerTask(void*) {
  static int16_t mono[256], lr[512];
  uint32_t dryAt = 0;
  for (;;) {
    if (flush) { rd = wr; flush = false; prebuf = true; }
    uint32_t have = wr - rd;
    bool play = false;
    if (!pausedF) {
      if (prebuf) { if (have >= PRE) { prebuf = false; play = true; } }
      else if (have >= 256) { play = true; dryAt = 0; }
      else {
        if (!dryAt) dryAt = millis();
        if (millis() - dryAt > 600) { prebuf = true; dryAt = 0; }
      }
    }
    if (play) {
      uint32_t r = rd;
      for (int i = 0; i < 256; i++) mono[i] = ring[(r + i) % RN];
      rd = r + 256;
      lastSound = millis();
    }
    playing = play || millis() - lastSound < 400;
    const int32_t g = gainQ;
    for (int i = 0; i < 256; i++) {
      int32_t s = play ? mono[i] : 0;
      lr[2 * i] = lr[2 * i + 1] = (int16_t)s;
    }
    if (play && feedFn) feedFn(lr, 256);  // the visuals get the sound before the volume
    if (play)
      for (int i = 0; i < 512; i++) {
        int32_t x = ((int32_t)lr[i] * g) >> 15;
        lr[i] = (int16_t)(x > 32767 ? 32767 : x < -32768 ? -32768 : x);
      }
    if (out) esp_codec_dev_write(out, lr, sizeof lr);  // (blocks for the 16 ms it plays)
    else vTaskDelay(pdMS_TO_TICKS(16));
  }
}

// ---------------------------------------------------------------- the page and its socket

static void onWs(uint8_t num, WStype_t type, uint8_t* data, size_t len) {
  switch (type) {
    case WStype_CONNECTED: clients++; Serial.printf("PLAYER: a page connected (%d)\n", clients); break;
    case WStype_DISCONNECTED:
      if (clients > 0) clients--;
      Serial.printf("PLAYER: a page left (%d)\n", clients);
      if (!clients) { flush = true; pausedF = false; portENTER_CRITICAL(&mux); haveTrack = false; portEXIT_CRITICAL(&mux); }
      break;
    case WStype_BIN: {  // 16 kHz mono, 16-bit little-endian
      const int16_t* s = (const int16_t*)data;
      uint32_t n = len / 2, room = RN - (wr - rd);
      if (n > room) n = room;
      uint32_t w = wr;
      for (uint32_t i = 0; i < n; i++) ring[(w + i) % RN] = s[i];
      wr = w + n;
      break;
    }
    case WStype_TEXT: {
      String m((const char*)data, len);
      char c = len ? (char)data[0] : 0;
      if (c == 'T') {  // T<TAB>title<TAB>artist<TAB>seconds<TAB>elapsed
        int a = m.indexOf('\t'), b = m.indexOf('\t', a + 1), d = m.indexOf('\t', b + 1), e = m.indexOf('\t', d + 1);
        if (a < 0 || b < 0 || d < 0) break;
        Track t;
        strlcpy(t.title, m.substring(a + 1, b).c_str(), sizeof t.title);
        strlcpy(t.artist, m.substring(b + 1, d).c_str(), sizeof t.artist);
        t.duration = m.substring(d + 1, e < 0 ? m.length() : e).toFloat();
        t.elapsed = e < 0 ? 0 : m.substring(e + 1).toFloat();
        strlcpy(t.app, "PHONE > SPEAKER", sizeof t.app);
        t.link = 2;
        portENTER_CRITICAL(&mux);
        bool newSong = strcmp(t.title, tr.title) != 0;
        tr = t;
        if (newSong) tr.changes++;
        haveTrack = true;
        trackAt = millis();
        portEXIT_CRITICAL(&mux);
      } else if (c == 'V') { setVol(m.substring(2).toInt()); }
      else if (c == 'S') { wantScene = m.substring(2).toInt(); }
      else if (c == 'A') { wantAuto = m.substring(2).toInt(); }
      else if (c == 'P') { pausedF = m.substring(2).toInt() != 0; }
      else if (c == 'F') { flush = true; }  // a new song or a jump: drop what is waiting
      else if (c == 'E') { flush = true; portENTER_CRITICAL(&mux); haveTrack = false; portEXIT_CRITICAL(&mux); }
      break;
    }
    default: break;
  }
}

static void netTask(void*) {
  uint32_t lastTell = 0;
  for (;;) {
    if (http) http->handleClient();
    if (ws) {
      ws->loop();
      if (clients > 0 && millis() - lastTell > 120) {  // how much is waiting (ms), so the page sends just ahead
        lastTell = millis();
        uint32_t have = wr - rd;
        char b[112];
        snprintf(b, sizeof b, "B\t%lu\t%d\t%d\t%d\t%d\t%s\t%d\t%d", (unsigned long)(have * 1000 / RATE), (int)v, bScene,
                 bAuto ? 1 : 0, pausedF ? 1 : 0, bName, battery::present() ? battery::percent() : -1, battery::power() ? 1 : 0);
        ws->broadcastTXT(b);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

void begin(esp_codec_dev_handle_t play, void (*feed)(const int16_t* lr, int frames)) {
  out = play;
  feedFn = feed;
  ring = (int16_t*)ps_malloc(RN * sizeof(int16_t));
  if (!ring) { Serial.println("PLAYER: no memory for the sound"); return; }
  setVol(v);
  xTaskCreatePinnedToCore(speakerTask, "speaker", 4096, nullptr, 4, nullptr, 1);
}

void serve() {
  if (http || !ring || WiFi.status() != WL_CONNECTED) return;
  http = new WebServer(80);
  http->on("/", []() {
    http->sendHeader("Content-Encoding", "gzip");
    http->sendHeader("Cache-Control", "no-cache");
    http->send_P(200, "text/html; charset=utf-8", (const char*)PLAYER_HTML_GZ, PLAYER_HTML_GZ_LEN);
  });
  http->onNotFound([]() { http->sendHeader("Location", "/"); http->send(302, "text/plain", "/"); });
  http->begin();
  ws = new WebSocketsServer(81);
  ws->onEvent(onWs);
  ws->begin();
  xTaskCreatePinnedToCore(netTask, "player", 8192, nullptr, 2, nullptr, 0);
  Serial.printf("PLAYER: http://%s/ (http://rlcd-music.local/)\n", WiFi.localIP().toString().c_str());
}

bool active() { return playing; }
bool connected() { return clients > 0; }

bool track(Track& t) {
  portENTER_CRITICAL(&mux);
  bool h = haveTrack;
  if (h) {
    t = tr;
    if (!pausedF) t.elapsed += (millis() - trackAt) / 1000.0f;
    t.playing = !pausedF;
  }
  portEXIT_CRITICAL(&mux);
  if (h && t.duration > 0 && t.elapsed > t.duration) t.elapsed = t.duration;
  return h;
}

void setVol(int vol) {
  v = vol < 0 ? 0 : vol > 100 ? 100 : vol;
  gainQ = gainOf(v);
}
int vol() { return v; }
void togglePause() { pausedF = !pausedF; }
bool paused() { return pausedF; }
int takeScene() { int s = wantScene; wantScene = -1; return s; }
int takeAuto() { int s = wantAuto; wantAuto = -1; return s; }
void tell(int scene, bool autoOn, const char* name) {
  bScene = scene;
  bAuto = autoOn;
  snprintf(bName, sizeof bName, "%s", name);
}

}  // namespace stream
