#include "radio.h"
#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>
#include "MP3DecoderHelix.h"
#include "dsp.h"
#include "src/ExternLib/codec_board/codec_board.h"
#include "src/ExternLib/codec_board/codec_init.h"

namespace radio {

static const int RATE = 16000;
static const uint32_t RN = RATE * 10;     // 10 s of room
static const uint32_t PRE = RATE * 6 / 5;  // 1.2 s in hand before it starts playing
static const char* UA = "VLC/3.0.21 LibVLC/3.0.21";  // (stream servers know a media player; RLCD-RADIO is one)
static const char* UA_WEB = "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0 Safari/537.36";

static esp_codec_dev_handle_t out = nullptr, in = nullptr;
static const char* spk = "NOT STARTED";
static int16_t* ring = nullptr;
static volatile uint32_t wr = 0, rd = 0;
static volatile bool prebuf = true;
static volatile int st = RS_NOWIFI;
static volatile int v = 70;
static volatile int32_t gainQ = 32768;
static volatile uint32_t bytes = 0, tuneBytes = 0, frames = 0;
static char ctype[40] = "", host[48] = "";
static volatile int srate = 0;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static char prob[40] = "";
static char want[192] = "";
static volatile uint32_t wantGen = 0;

static SemaphoreHandle_t aLock;
static Analyzer analyzer;
static AudioFrame shared;
static volatile bool rxOpen = false;
static volatile float rxLevel = 0;
struct Heard { uint32_t start; float len; };
static Heard heardQ[8];
static volatile int heardN = 0;

static char lookFor[96] = "";
static volatile bool lookReq = false, lookBusyF = false, lookDoneF = false;
static Station* found = nullptr;
static int foundN = 0;
static char lookWhy[64] = "";

// ---------------------------------------------------------------- decoding

static Resample16k rs;
static void onPcm(MP3FrameInfo& info, short* pcm, size_t len, void*) {
  static int16_t o[2600];
  if (info.nChans <= 0) return;
  srate = info.samprate;
  frames++;
  int n = rs.run(pcm, (int)(len / info.nChans), info.nChans, info.samprate, o, 2600);
  uint32_t room = RN - (wr - rd);
  if ((uint32_t)n > room) n = (int)room;  // (full: the newest goes)
  uint32_t w = wr;
  for (int i = 0; i < n; i++) ring[(w + i) % RN] = o[i];
  wr = w + n;
}
static libhelix::MP3DecoderHelix mp3(onPcm);

static void setProblem(const char* p) {
  portENTER_CRITICAL(&mux);
  snprintf(prob, sizeof prob, "%s", p);
  portEXIT_CRITICAL(&mux);
}

// open url with GET, following redirects by hand: LiveATC sends http:// on to https://, which HTTPClient won't follow by
// itself (it keeps the first protocol). Returns the HTTP code (or < 0); http is then open on the last address.
static int openUrl(HTTPClient& http, WiFiClient& plain, WiFiClientSecure& sec, const char* first, uint32_t timeoutMs, bool stream) {
  static const char* keys[] = {"Location", "Content-Type"};
  char url[320];
  bool triedPlain = false;
  snprintf(url, sizeof url, "%s", first);
  for (int hop = 0; hop < 8; hop++) {
    const bool https = !strncmp(url, "https://", 8);
    http.end();
    http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
    http.setUserAgent(stream ? UA : UA_WEB);
    http.setConnectTimeout(timeoutMs);
    http.setTimeout(timeoutMs);
    http.setReuse(false);
    if (!(https ? http.begin(sec, url) : http.begin(plain, url))) return -100;
    http.collectHeaders(keys, 2);
    if (stream) { http.addHeader("Icy-MetaData", "0"); http.addHeader("Accept", "*/*"); }
    int code = http.GET();
    if (stream) {
      const char* h = strstr(url, "://");
      h = h ? h + 3 : url;
      int n = 0;
      while (h[n] && h[n] != '/' && h[n] != ':' && n < (int)sizeof host - 1) n++;
      portENTER_CRITICAL(&mux);
      memcpy(host, h, n);
      host[n] = 0;
      snprintf(ctype, sizeof ctype, "%s", http.header("Content-Type").c_str());
      portEXIT_CRITICAL(&mux);
      Serial.printf("  %s -> %d %s\n", url, code, ctype);
    }
    if (code != 301 && code != 302 && code != 303 && code != 307 && code != 308) return code;
    String loc = http.header("Location");
    if (!loc.length()) return code;
    if (loc[0] == '/') {  // only a path: same scheme and host
      const char* hs = strstr(url, "://");
      const char* path = hs ? strchr(hs + 3, '/') : nullptr;
      int keep = path ? (int)(path - url) : (int)strlen(url);
      snprintf(url + keep, sizeof url - keep, "%s", loc.c_str());
    } else if (stream && !triedPlain && !https && loc.startsWith("https://")) {
      // sent on to https: the stream server may well give the same over plain http (lighter for the board); else https
      triedPlain = true;
      snprintf(url, sizeof url, "http://%s", loc.c_str() + 8);
    } else {
      snprintf(url, sizeof url, "%s", loc.c_str());
    }
  }
  return -101;  // too many redirects
}

// ---------------------------------------------------------------- looking feeds up on LiveATC

static void doLookup() {
  lookReq = false;
  lookBusyF = true;
  foundN = 0;
  lookWhy[0] = 0;
  char list[96];
  portENTER_CRITICAL(&mux);
  snprintf(list, sizeof list, "%s", lookFor);
  portEXIT_CRITICAL(&mux);
  const int prevSt = st;
  st = RS_LOOKUP;
  char* save = nullptr;
  for (char* code = strtok_r(list, ", ;", &save); code && foundN < MAX_STATIONS; code = strtok_r(nullptr, ", ;", &save)) {
    if (WiFi.status() != WL_CONNECTED) { snprintf(lookWhy, sizeof lookWhy, "NO WIFI"); break; }
    char url[96];
    snprintf(url, sizeof url, "https://www.liveatc.net/search/?icao=%s", code);
    WiFiClient plain;
    WiFiClientSecure sec;
    sec.setInsecure();  // (only reads a public page)
    HTTPClient http;
    int code2 = openUrl(http, plain, sec, url, 15000, false);  // (as a browser: it is a web page)
    if (code2 != 200) {
      snprintf(lookWhy, sizeof lookWhy, "%s: HTTP %d", code, code2);
      Serial.printf("LOOKUP: %s answered %d\n", code, code2);
      http.end();
      continue;
    }
    String page = http.getString();
    http.end();
    int n = parseLiveAtc(page.c_str(), code, found + foundN, MAX_STATIONS - foundN);
    Serial.printf("LOOKUP: %s: %d feeds (%u bytes)\n", code, n, (unsigned)page.length());
    if (!n && !lookWhy[0]) snprintf(lookWhy, sizeof lookWhy, "%s: NO FEEDS", code);
    foundN += n;
  }
  lookBusyF = false;
  lookDoneF = true;
  st = prevSt == RS_LOOKUP ? RS_TUNING : prevSt;
}

// ---------------------------------------------------------------- the network task

static void netTask(void*) {
  static uint8_t buf[1024];
  for (;;) {
    if (lookReq) { doLookup(); continue; }
    char url[192];
    uint32_t gen;
    portENTER_CRITICAL(&mux);
    snprintf(url, sizeof url, "%s", want);
    gen = wantGen;
    portEXIT_CRITICAL(&mux);
    if (!url[0] || WiFi.status() != WL_CONNECTED) {
      if (!url[0]) st = RS_NOWIFI;
      vTaskDelay(pdMS_TO_TICKS(150));
      continue;
    }
    st = RS_TUNING;
    prebuf = true;
    rd = wr;
    rs.reset();
    mp3.end();
    tuneBytes = 0;
    frames = 0;
    if (!mp3.begin()) { setProblem("DECODER: NO MEMORY"); st = RS_OFFLINE; Serial.println("STREAM: the MP3 decoder didn't start"); vTaskDelay(pdMS_TO_TICKS(3000)); continue; }
    setProblem("");
    WiFiClient plain;
    WiFiClientSecure sec;
    sec.setInsecure();  // (a public audio stream)
    HTTPClient http;
    int code = openUrl(http, plain, sec, url, 8000, true);
    if (code != 200) {
      char p[40];
      if (code == -100) snprintf(p, sizeof p, "BAD ADDRESS");
      else if (code == -101) snprintf(p, sizeof p, "TOO MANY REDIRECTS");
      else if (code < 0) snprintf(p, sizeof p, "NO ANSWER (%d)", code);
      else snprintf(p, sizeof p, "HTTP %d", code);
      setProblem(p);
      Serial.printf("STREAM: %s -> %s\n", url, p);
      http.end();
      st = RS_OFFLINE;
      for (int i = 0; i < 60 && gen == wantGen && !lookReq; i++) vTaskDelay(pdMS_TO_TICKS(100));  // try again in 6 s
      continue;
    }
    Serial.printf("STREAM: %s open (%s)\n", url, ctype);
    WiFiClient* s = http.getStreamPtr();
    if (strstr(ctype, "text/") || strstr(ctype, "html")) {  // a web page, not sound: show its start in the log
      char head[161];
      int n = s->readBytes(head, 160);
      head[n > 0 ? n : 0] = 0;
      Serial.printf("STREAM: not sound, a %s page: %s\n", ctype, head);
      setProblem("NOT SOUND (A WEB PAGE)");
      http.end();
      st = RS_OFFLINE;
      for (int i = 0; i < 80 && gen == wantGen && !lookReq; i++) vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }
    uint32_t lastData = millis();
    while (gen == wantGen && !lookReq) {
      int av = s->available();
      if (av > 0) {
        int n = s->read(buf, av < (int)sizeof buf ? av : (int)sizeof buf);
        if (n > 0) {
          bytes += n;
          tuneBytes += n;
          size_t used = mp3.write(buf, n);
          if (!used && n) { setProblem("DECODER STOPPED"); break; }
          lastData = millis();
        }
      } else {
        if (!s->connected()) { setProblem("STREAM ENDED"); break; }
        if (millis() - lastData > 10000) { setProblem("NO DATA"); break; }
        vTaskDelay(pdMS_TO_TICKS(4));
      }
      if (tuneBytes > 24000 && frames == 0) {  // plenty came, nothing decoded: not MP3
        setProblem("NOT MP3 SOUND");
        Serial.printf("STREAM: %lu bytes, no MP3 frame in them (%s)\n", (unsigned long)tuneBytes, ctype);
        break;
      }
    }
    http.end();
    if (gen == wantGen && !lookReq) {  // dropped: say so for a moment, then back in
      st = RS_OFFLINE;
      for (int i = 0; i < 20 && gen == wantGen && !lookReq; i++) vTaskDelay(pdMS_TO_TICKS(100));
    }
  }
}

// ---------------------------------------------------------------- the speaker task

static int32_t gainOf(int vol) { return vol <= 0 ? 0 : (int32_t)(32768.f * powf(10.f, (-30.f + 0.3f * (vol > 100 ? 100 : vol)) / 20.f)); }

static void playTask(void*) {
  static int16_t mono[256], lr[512], an[512];
  static Leveler lev;
  static Squelch sq;
  uint32_t dryAt = 0;
  for (;;) {
    uint32_t have = wr - rd;
    bool play = false;
    if (prebuf) {
      if (have >= PRE) { prebuf = false; if (st == RS_TUNING) st = RS_PLAYING; play = true; }
    } else if (have >= 256) {
      play = true;
      dryAt = 0;
      if (have > RATE * 6) rd = wr - RATE * 2;  // far behind the live stream: catch up
    } else {
      if (!dryAt) dryAt = millis();
      if (millis() - dryAt > 1500) { prebuf = true; if (st == RS_PLAYING) st = RS_TUNING; dryAt = 0; }  // buffering again
    }
    if (play) {
      uint32_t r = rd;
      for (int i = 0; i < 256; i++) mono[i] = ring[(r + i) % RN];
      rd = r + 256;
    } else {
      memset(mono, 0, sizeof mono);
    }
    if (play) lev.run(mono, 256);
    bool open = sq.run(mono, 256, millis() / 1000.0);
    rxOpen = play && open;
    rxLevel = play ? sq.level() : 0;
    double s0;
    float len;
    if (sq.ended(s0, len)) {
      time_t now = time(nullptr);
      uint32_t start = now > 1700000000 ? (uint32_t)(now - (millis() / 1000.0 - s0)) : 0;
      portENTER_CRITICAL(&mux);
      if (heardN < 8) heardQ[heardN++] = {start, len};
      portEXIT_CRITICAL(&mux);
    }
    int32_t g = gainQ;
    for (int i = 0; i < 256; i++) {
      an[2 * i] = an[2 * i + 1] = mono[i];
      int32_t x = ((int32_t)mono[i] * g) >> 15;
      lr[2 * i] = lr[2 * i + 1] = (int16_t)(x > 32767 ? 32767 : x < -32768 ? -32768 : x);
    }
    if (analyzer.push(an, 256)) {
      xSemaphoreTake(aLock, portMAX_DELAY);
      shared = analyzer.f;
      xSemaphoreGive(aLock);
    }
    if (out) esp_codec_dev_write(out, lr, sizeof lr);  // (blocks for the 16 ms it takes to play)
    else vTaskDelay(pdMS_TO_TICKS(16));
  }
}

// ---------------------------------------------------------------- start

bool begin(int vol) {
  setVol(vol);
  aLock = xSemaphoreCreateMutex();
  analyzer.begin(RATE);
  ring = (int16_t*)ps_malloc(RN * sizeof(int16_t));
  found = (Station*)ps_malloc(MAX_STATIONS * sizeof(Station));
  bool good = ring && found;
  if (!good) spk = "NO MEMORY";
  if (good) {
    // as Waveshare's 07_Audio_Test for this board (and VOYAGE.EXE): the I2S in TDM, playback (ES8311) and recording
    // (ES7210) both opened at 16 kHz, 2 channels, 16 bits; the codec at full volume, the amplifier (GPIO 46) on
    set_codec_board_type("S3_RLCD_4_2");
    codec_init_cfg_t cfg = {};
    cfg.in_mode = CODEC_I2S_MODE_TDM;
    cfg.out_mode = CODEC_I2S_MODE_TDM;
    cfg.in_use_tdm = false;
    cfg.reuse_dev = false;
    if (init_codec(&cfg) != 0) { spk = "NO CODEC (I2C)"; good = false; }
    else {
      out = get_playback_handle();
      in = get_record_handle();
      esp_codec_dev_sample_info_t fs = {};
      fs.sample_rate = RATE;
      fs.channel = 2;
      fs.bits_per_sample = 16;
      int e = out ? esp_codec_dev_open(out, &fs) : -1;
      if (in) esp_codec_dev_open(in, &fs);
      if (e != ESP_CODEC_DEV_OK) { spk = "OPEN FAILED"; out = nullptr; good = false; }
      else {
        esp_codec_dev_set_out_vol(out, 100);
        esp_codec_dev_set_out_mute(out, false);
        spk = "READY";
      }
    }
  }
  Serial.printf("SPEAKER: %s\n", spk);
  if (!ring) return false;
  xTaskCreatePinnedToCore(playTask, "speaker", 6144, nullptr, 3, nullptr, 1);
  xTaskCreatePinnedToCore(netTask, "stream", 12288, nullptr, 2, nullptr, 0);
  return good;
}

const char* speaker() { return spk; }

void tune(const char* url) {
  portENTER_CRITICAL(&mux);
  snprintf(want, sizeof want, "%s", url ? url : "");
  wantGen++;
  portEXIT_CRITICAL(&mux);
  prebuf = true;
  rd = wr;
  if (url && url[0]) st = RS_TUNING;
}

int state() { return st; }
const char* problem() { return prob; }
float buffer() { uint32_t h = wr - rd; return prebuf ? (h >= PRE ? 1.0f : (float)h / PRE) : 1.0f; }
uint32_t bytesIn() { return bytes; }
void diag(char* out, int cap) {
  portENTER_CRITICAL(&mux);
  if (!tuneBytes) snprintf(out, cap, "%s", host[0] ? host : "CONNECTING");
  else if (!frames) snprintf(out, cap, "%luKB IN, NO SOUND YET", (unsigned long)(tuneBytes / 1024));
  else snprintf(out, cap, "%luKB IN, MP3 %dHZ", (unsigned long)(tuneBytes / 1024), srate);
  portEXIT_CRITICAL(&mux);
}
const char* contentType() { return ctype; }
uint32_t framesIn() { return frames; }
int sampleRate() { return srate; }

void setVol(int vol) {
  v = vol < 0 ? 0 : vol > 100 ? 100 : vol;
  gainQ = gainOf(v);
}
int vol() { return v; }

void snapshot(AudioFrame& a, bool& rx, float& level) {
  if (aLock) {
    xSemaphoreTake(aLock, portMAX_DELAY);
    a = shared;
    xSemaphoreGive(aLock);
  }
  rx = rxOpen;
  level = rxLevel;
}

bool heard(uint32_t& start, float& len) {
  bool got = false;
  portENTER_CRITICAL(&mux);
  if (heardN > 0) {
    start = heardQ[0].start;
    len = heardQ[0].len;
    for (int i = 1; i < heardN; i++) heardQ[i - 1] = heardQ[i];
    heardN--;
    got = true;
  }
  portEXIT_CRITICAL(&mux);
  return got;
}

void lookup(const char* icaos) {
  portENTER_CRITICAL(&mux);
  snprintf(lookFor, sizeof lookFor, "%s", icaos);
  portEXIT_CRITICAL(&mux);
  lookDoneF = false;
  lookReq = true;
}
bool lookupBusy() { return lookReq || lookBusyF; }
bool lookupDone(Station* o, int max, int& n, char* why, int whyCap) {
  if (!lookDoneF) return false;
  lookDoneF = false;
  n = foundN < max ? foundN : max;
  for (int i = 0; i < n; i++) o[i] = found[i];
  snprintf(why, whyCap, "%s", lookWhy);
  return true;
}

}  // namespace radio
