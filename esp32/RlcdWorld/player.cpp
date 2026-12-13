// MP3.EXE's player. See player.h.
//  card task (core 0): reads the song from the card, Helix decodes it, a linear resampler makes it 44.1 kHz stereo,
//                      into a 2 s ring in PSRAM (it waits while the ring is full)
//  speaker task (core 1): 256 frames at a time to the ES8311 (mono mix, software volume), the analysis gets the stereo
//                      sound at a third of the rate (14.7 kHz, what the shared analysis is made for)
#include "player.h"
#include <Arduino.h>
#include <SD_MMC.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "MP3DecoderHelix.h"
#include "src/ExternLib/codec_board/codec_board.h"
#include "src/ExternLib/codec_board/codec_init.h"

namespace player {

static const int PIN_SD_CLK = 38, PIN_SD_CMD = 21, PIN_SD_D0 = 39;
static const int MAX_SONGS = 10000, POOL = 1024 * 1024;   // (PSRAM: every MP3 on a big card)

static int outRate = 44100, dec = 3;  // speaker rate, analysis = outRate / dec
static esp_codec_dev_handle_t out = nullptr;
static const char* spk = "NOT STARTED";
static char cardMsg[32] = "READING CARD...";
static volatile uint32_t listCh = 1;          // the song list changed (an upload, a delete, a rescan)
static bool cardOk = false;

// ---------------------------------------------------------------- the songs on the card
static char* pool = nullptr;
static uint32_t* offs = nullptr;
static int nSongs = 0, poolUsed = 0;

static bool isMp3(const char* n) {
  size_t l = strlen(n);
  return l > 4 && !strcasecmp(n + l - 4, ".mp3") && n[0] != '.';
}
static void addSong(const char* p) {
  int l = (int)strlen(p) + 1;
  if (nSongs >= MAX_SONGS || poolUsed + l > POOL) return;
  memcpy(pool + poolUsed, p, l);
  offs[nSongs++] = poolUsed;
  poolUsed += l;
}
static void scanDir(const char* dir, int depth) {
  DIR* d = opendir(dir);
  if (!d) return;
  struct dirent* e;
  char p[300];
  while ((e = readdir(d)) != nullptr) {
    if (e->d_name[0] == '.') continue;
    if (!strcasecmp(e->d_name, "System Volume Information")) continue;
    snprintf(p, sizeof p, "%s/%s", dir, e->d_name);
    if (e->d_type == DT_DIR) {
      if (depth < 10) scanDir(p, depth + 1);
    } else if (isMp3(e->d_name)) {
      addSong(p + 7);  // without "/sdcard"
    }
    if ((nSongs & 31) == 0) vTaskDelay(1);
  }
  closedir(d);
}
static int cmpSong(const void* a, const void* b) {
  return strcasecmp(pool + *(const uint32_t*)a, pool + *(const uint32_t*)b);
}

// ---------------------------------------------------------------- the ring: stereo frames
static int16_t* ring = nullptr;
static uint32_t RN = 0;
static volatile uint32_t wr = 0, rd = 0;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static volatile bool abortDecode = false;

// state shared between the tasks and the API (under mux)
static volatile int reqIndex = -1;
static volatile float reqAt = 0;
static volatile bool reqSeek = false;
static volatile float reqSeekAt = 0;
static volatile bool pausedF = false, stoppedF = true, reqClose = false;
static volatile bool tasksUp = false;
static Now cur;                       // what plays (title etc.); elapsed worked out in now()
static volatile uint32_t played = 0;  // frames played since the song (or seek) started
static float baseSec = 0;
static int volume = 70;
static volatile int32_t gainQ = 0;    // volume as a Q15 gain
static bool shuf = false;
static Repeat rep = REP_ALL;
static int hist[32], nHist = 0;       // songs played before (for BACK in shuffle)

static int32_t gainOf(int v) {        // -40 dB .. 0 dB (1.7; was -30): the low numbers are really quiet, 0 = off
  if (v <= 0) return 0;
  return (int32_t)(32768.0f * powf(10.0f, (-40.0f + 0.4f * v) / 20.0f));
}

// ---------------------------------------------------------------- the analysis
static Analyzer analyzer;
static AudioFrame shared;
static SemaphoreHandle_t aLock = nullptr;

// ---------------------------------------------------------------- MP3 -> 44.1 kHz stereo
struct Resampler {
  double pos = 0;
  int16_t lastL = 0, lastR = 0;
  bool have = false;
  void reset() { pos = 0; have = false; }
  // in: n frames (ch 1 or 2) at inRate; out: stereo at outRate; returns frames written
  int run(const int16_t* in, int n, int ch, int inRate, int16_t* o, int cap) {
    if (inRate == outRate) {
      int k = n < cap ? n : cap;
      for (int i = 0; i < k; i++) {
        o[2 * i] = in[i * ch];
        o[2 * i + 1] = in[i * ch + (ch > 1)];
      }
      return k;
    }
    double step = (double)inRate / outRate;
    int w = 0;
    // pos runs over [-1, n): -1 is the last frame of the previous block
    while (w < cap) {
      int i = (int)floor(pos);
      if (i + 1 >= n) break;
      float f = (float)(pos - i);
      int16_t aL = i < 0 ? lastL : in[i * ch], aR = i < 0 ? lastR : in[i * ch + (ch > 1)];
      int16_t bL = in[(i + 1) * ch], bR = in[(i + 1) * ch + (ch > 1)];
      o[2 * w] = (int16_t)(aL + (bL - aL) * f);
      o[2 * w + 1] = (int16_t)(aR + (bR - aR) * f);
      w++;
      pos += step;
    }
    lastL = in[(n - 1) * ch];
    lastR = in[(n - 1) * ch + (ch > 1)];
    pos -= n;
    return w;
  }
};
static Resampler rs;
static volatile int curRate = 0, curChans = 0, curKbps = 0;

static void onPcm(MP3FrameInfo& info, short* pcm, size_t len, void*) {
  static int16_t* o = (int16_t*)ps_malloc(2 * 3400 * sizeof(int16_t));  // (8 kHz MPEG 2.5 -> 44.1 kHz: 576 -> 3175 frames)
  if (!o) return;
  if (info.nChans <= 0 || abortDecode) return;
  curRate = info.samprate;
  curChans = info.nChans;
  if (info.bitrate > 0) curKbps = info.bitrate / 1000;
  int n = rs.run(pcm, (int)(len / info.nChans), info.nChans, info.samprate, o, 3400);
  while (!abortDecode && RN - (wr - rd) < (uint32_t)n) vTaskDelay(pdMS_TO_TICKS(4));
  if (abortDecode) return;
  uint32_t w = wr;
  for (int i = 0; i < n; i++) {
    uint32_t j = ((w + i) % RN) * 2;
    ring[j] = o[2 * i];
    ring[j + 1] = o[2 * i + 1];
  }
  wr = w + n;
}
static libhelix::MP3DecoderHelix mp3(onPcm);

// ---------------------------------------------------------------- tags and length
static uint32_t syncsafe(const uint8_t* b) { return (b[0] << 21) | (b[1] << 14) | (b[2] << 7) | b[3]; }

// an ID3 text frame -> UTF-8 (Latin-1, UTF-16 with BOM, UTF-16BE, UTF-8)
static void id3Text(const uint8_t* d, int n, char* outS, int cap) {
  if (n < 1 || cap < 2) return;
  int enc = d[0], o = 0;
  const uint8_t* p = d + 1;
  int m = n - 1;
  auto put = [&](uint32_t c) {
    if (c == 0) return;
    if (c < 0x80) { if (o < cap - 1) outS[o++] = (char)c; }
    else if (c < 0x800) { if (o < cap - 2) { outS[o++] = (char)(0xC0 | (c >> 6)); outS[o++] = (char)(0x80 | (c & 63)); } }
    else if (o < cap - 3) { outS[o++] = (char)(0xE0 | (c >> 12)); outS[o++] = (char)(0x80 | ((c >> 6) & 63)); outS[o++] = (char)(0x80 | (c & 63)); }
  };
  if (enc == 0) {
    for (int i = 0; i < m && p[i]; i++) put(p[i]);
  } else if (enc == 3) {
    for (int i = 0; i < m && p[i] && o < cap - 1; i++) outS[o++] = (char)p[i];
  } else {
    bool be = enc == 2;
    int i = 0;
    if (m >= 2 && p[0] == 0xFF && p[1] == 0xFE) { be = false; i = 2; }
    else if (m >= 2 && p[0] == 0xFE && p[1] == 0xFF) { be = true; i = 2; }
    for (; i + 1 < m; i += 2) {
      uint32_t c = be ? (p[i] << 8) | p[i + 1] : p[i] | (p[i + 1] << 8);
      if (!c) break;
      if (c >= 0xD800 && c < 0xE000) c = '?';
      put(c);
    }
  }
  outS[o] = 0;
  while (o > 0 && outS[o - 1] == ' ') outS[--o] = 0;
}

static const int MPEG_BR[2][16] = {{0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 0},   // MPEG1 layer 3
                              {0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0}};      // MPEG2/2.5
static const int MPEG_SR[3][3] = {{44100, 48000, 32000}, {22050, 24000, 16000}, {11025, 12000, 8000}};

struct Info { uint32_t start = 0, size = 0; float dur = 0; };

static Info readInfo(FILE* f, Now& n) {
  Info in;
  fseek(f, 0, SEEK_END);
  in.size = (uint32_t)ftell(f);
  fseek(f, 0, SEEK_SET);
  static uint8_t b[4096];
  size_t got = fread(b, 1, 10, f);
  if (got == 10 && !memcmp(b, "ID3", 3)) {
    int ver = b[3];
    const bool unsync = b[5] & 0x80;             // (the whole tag unsynchronised: no cover from it)
    bool front = false;
    uint32_t tsize = syncsafe(b + 6);
    in.start = 10 + tsize + ((b[5] & 0x10) ? 10 : 0);
    uint32_t pos = 10, end = 10 + tsize;
    int idLen = ver == 2 ? 3 : 4, hdr = ver == 2 ? 6 : 10;
    while (pos + hdr < end) {
      fseek(f, pos, SEEK_SET);
      uint8_t h[10];
      if (fread(h, 1, hdr, f) != (size_t)hdr || h[0] == 0) break;
      uint32_t fs = ver == 2 ? (h[3] << 16) | (h[4] << 8) | h[5]
                  : ver == 4 ? syncsafe(h + 4) : (uint32_t)((h[4] << 24) | (h[5] << 16) | (h[6] << 8) | h[7]);
      if (fs == 0 || pos + hdr + fs > end) break;
      char* dst = nullptr;
      int cap = 0;
      if (!memcmp(h, ver == 2 ? "TT2" : "TIT2", idLen)) { dst = n.title; cap = sizeof n.title; }
      else if (!memcmp(h, ver == 2 ? "TP1" : "TPE1", idLen)) { dst = n.artist; cap = sizeof n.artist; }
      else if (!memcmp(h, ver == 2 ? "TAL" : "TALB", idLen)) { dst = n.album; cap = sizeof n.album; }
      if (dst && fs < sizeof b) {
        if (fread(b, 1, fs, f) == fs) id3Text(b, (int)fs, dst, cap);
      }
      // the cover: APIC (PIC in v2.2): encoding, MIME (v2.2: 3 letters), picture type, description, then the picture
      else if (!unsync && fs > 64 && !memcmp(h, ver == 2 ? "PIC" : "APIC", idLen) && !front) {
        uint32_t extra = 0;
        bool ok = true;
        if (ver == 3 && (h[9] & 0xC0)) ok = false;                 // compressed / encrypted
        if (ver == 4) { if (h[9] & 0x0E) ok = false; if (h[9] & 0x01) extra = 4; }
        size_t want = fs < 600 ? fs : 600;
        if (ok && fread(b, 1, want, f) == want) {
          const uint8_t* q = b + extra;
          int m = (int)want - (int)extra, i = 0;
          int enc = q[i++];
          if (ver == 2) i += 3;
          else { while (i < m && q[i]) i++; i++; }
          int ptype = i < m ? q[i++] : 0;
          if (enc == 1 || enc == 2) { while (i + 1 < m && (q[i] || q[i + 1])) i += 2; i += 2; }
          else { while (i < m && q[i]) i++; i++; }
          if (i + 4 < m) {
            uint8_t t = q[i] == 0xFF && q[i + 1] == 0xD8 ? 1 : q[i] == 0x89 && q[i + 1] == 'P' ? 2 : 0;
            if (t && (!n.artType || ptype == 3)) {          // the front cover wins
              n.artOff = pos + hdr + extra + i;
              n.artLen = fs - extra - i;
              n.artType = t;
              front = ptype == 3;
            }
          }
        }
      }
      pos += hdr + fs;
    }
  }
  if (in.start >= in.size) in.start = 0;
  // ID3v1 at the end, for what v2 didn't give
  if (in.size > 128 && (!n.title[0] || !n.artist[0])) {
    fseek(f, in.size - 128, SEEK_SET);
    if (fread(b, 1, 128, f) == 128 && !memcmp(b, "TAG", 3)) {
      auto v1 = [&](int o, int l, char* d, int cap) {
        if (d[0]) return;
        char t[32];
        memcpy(t, b + o, l);
        t[l] = 0;
        for (int i = l - 1; i >= 0 && (t[i] == ' ' || t[i] == 0); i--) t[i] = 0;
        uint8_t lat[34];
        lat[0] = 0;
        memcpy(lat + 1, t, strlen(t) + 1);
        id3Text(lat, (int)strlen(t) + 1, d, cap);
      };
      v1(3, 30, n.title, sizeof n.title);
      v1(33, 30, n.artist, sizeof n.artist);
      v1(63, 30, n.album, sizeof n.album);
    }
  }
  // the first frame: rate, bitrate, and a Xing / Info / VBRI header with the number of frames
  fseek(f, in.start, SEEK_SET);
  size_t k = fread(b, 1, sizeof b, f);
  for (size_t i = 0; i + 4 < k; i++) {
    if (b[i] != 0xFF || (b[i + 1] & 0xE0) != 0xE0) continue;
    int verBits = (b[i + 1] >> 3) & 3, layer = (b[i + 1] >> 1) & 3, bri = b[i + 2] >> 4, sri = (b[i + 2] >> 2) & 3;
    if (verBits == 1 || layer != 1 || bri == 0 || bri == 15 || sri == 3) continue;
    bool v1 = verBits == 3;
    int rate = MPEG_SR[verBits == 3 ? 0 : verBits == 2 ? 1 : 2][sri];
    int kbps = MPEG_BR[v1 ? 0 : 1][bri];
    bool mono = (b[i + 3] >> 6) == 3;
    int spf = v1 ? 1152 : 576;
    int side = v1 ? (mono ? 17 : 32) : (mono ? 9 : 17);
    in.start += (uint32_t)i;
    size_t x = i + 4 + side;
    uint32_t frames = 0;
    if (x + 12 < k && (!memcmp(b + x, "Xing", 4) || !memcmp(b + x, "Info", 4)) && (b[x + 7] & 1))
      frames = (b[x + 8] << 24) | (b[x + 9] << 16) | (b[x + 10] << 8) | b[x + 11];
    else if (i + 36 + 18 < k && !memcmp(b + i + 36, "VBRI", 4))
      frames = (b[i + 36 + 14] << 24) | (b[i + 36 + 15] << 16) | (b[i + 36 + 16] << 8) | b[i + 36 + 17];
    if (frames) in.dur = (float)frames * spf / rate;
    else if (kbps) in.dur = (float)(in.size - in.start) * 8.0f / (kbps * 1000.0f);
    n.rate = rate;
    n.kbps = kbps;
    break;
  }
  return in;
}

static void titleFromName(const char* path, Now& n) {
  const char* base = strrchr(path, '/');
  base = base ? base + 1 : path;
  snprintf(n.file, sizeof n.file, "%s", base);
  if (n.title[0]) return;
  char t[96];
  snprintf(t, sizeof t, "%s", base);
  char* dot = strrchr(t, '.');
  if (dot) *dot = 0;
  for (char* p = t; *p; p++) if (*p == '_') *p = ' ';
  char* dash = strstr(t, " - ");
  if (dash && !n.artist[0]) {
    *dash = 0;
    // "01 - Artist - Title" or "Artist - Title"
    char* second = strstr(dash + 3, " - ");
    bool num = t[0] >= '0' && t[0] <= '9' && strlen(t) <= 3;
    if (num && second) {
      *second = 0;
      snprintf(n.artist, sizeof n.artist, "%s", dash + 3);
      snprintf(n.title, sizeof n.title, "%s", second + 3);
    } else if (num) {
      snprintf(n.title, sizeof n.title, "%s", dash + 3);
    } else {
      snprintf(n.artist, sizeof n.artist, "%s", t);
      snprintf(n.title, sizeof n.title, "%s", dash + 3);
    }
  } else {
    snprintf(n.title, sizeof n.title, "%s", t);
  }
}

// ---------------------------------------------------------------- the card task
static FILE* fh = nullptr;
static Info info;
static bool eof = false;

static void flushRing() {
  portENTER_CRITICAL(&mux);
  rd = wr;
  played = 0;
  portEXIT_CRITICAL(&mux);
}

static void openSong(int i, float at) {
  if (fh) { fclose(fh); fh = nullptr; }
  eof = false;
  abortDecode = true;  // what end() still decodes is dropped
  mp3.end();
  abortDecode = false;
  rs.reset();
  flushRing();
  Now n;
  n.index = i;
  n.total = nSongs;
  n.changes = cur.changes + 1;
  if (i < 0 || i >= nSongs) {
    stoppedF = true;
    portENTER_CRITICAL(&mux);
    cur = n;
    portEXIT_CRITICAL(&mux);
    return;
  }
  char p[300];
  snprintf(p, sizeof p, "/sdcard%s", pool + offs[i]);
  fh = fopen(p, "rb");
  if (fh) {
    static char* vbuf = (char*)ps_malloc(16384);
    if (vbuf) setvbuf(fh, vbuf, _IOFBF, 16384);
    info = readInfo(fh, n);
  }
  titleFromName(p, n);
  n.duration = info.dur;
  if (at < 0) at = 0;
  if (at > 0.999f) at = 0.999f;
  if (fh) fseek(fh, info.start + (uint32_t)(at * (info.size - info.start)), SEEK_SET);
  baseSec = at * info.dur;
  mp3.begin();
  curKbps = n.kbps;
  portENTER_CRITICAL(&mux);
  cur = n;
  stoppedF = fh == nullptr;
  portEXIT_CRITICAL(&mux);
  Serial.printf("PLAY %d %s | %s | %s | %.0f s\n", i + 1, n.title, n.artist, n.album, n.duration);
  if (!fh) Serial.printf("ERR can't open %s\n", p);
}

// WORLD.EXE: the next song is chosen ahead (also when shuffling), so the scanner can read it before it plays
static volatile int plannedNext = -1, plannedFrom = -1;
static int chooseNext(int from) {
  if (shuf && nSongs > 1) {
    int r;
    do r = (int)(esp_random() % nSongs); while (r == from);
    return r;
  }
  int n = from + 1;
  return n >= nSongs ? 0 : n;
}
int peekNext() {
  if (nSongs <= 0) return -1;
  int from = cur.index;
  if (rep == REP_ONE) return from;
  if (plannedFrom != from || plannedNext < 0 || plannedNext >= nSongs) {
    plannedNext = chooseNext(from);
    plannedFrom = from;
  }
  if (!shuf && rep == REP_OFF && from + 1 >= nSongs) return -1;
  return plannedNext;
}
static int pickNext(int from, bool byUser) {
  if (nSongs <= 0) return -1;
  if (rep == REP_ONE && !byUser) return from;
  if (plannedFrom == from && plannedNext >= 0 && plannedNext < nSongs && plannedNext != from &&
      !(rep == REP_OFF && !byUser && !shuf && from + 1 >= nSongs)) {
    int r = plannedNext;
    plannedNext = -1;
    return r;
  }
  if (shuf && nSongs > 1) {
    int r;
    do r = (int)(esp_random() % nSongs); while (r == from);
    return r;
  }
  int n = from + 1;
  if (n >= nSongs) return rep == REP_OFF && !byUser ? -1 : 0;
  return n;
}

static void cardTask(void*) {
  static uint8_t buf[2048];
  for (;;) {
    if (reqClose) {  // the card is about to be read again: let go of the file
      if (fh) { fclose(fh); fh = nullptr; }
      abortDecode = true;
      mp3.end();
      abortDecode = false;
      flushRing();
      stoppedF = true;
      reqClose = false;
      continue;
    }
    if (reqIndex >= 0 || reqSeek) {
      portENTER_CRITICAL(&mux);
      int i = reqIndex;
      float at = reqAt;
      bool sk = reqSeek;
      float sat = reqSeekAt;
      reqIndex = -1;
      reqSeek = false;
      portEXIT_CRITICAL(&mux);
      abortDecode = false;
      if (i >= 0) openSong(i, at);
      else if (sk && fh) {
        eof = false;
        abortDecode = true;
        mp3.end();
        abortDecode = false;
        rs.reset();
        flushRing();
        fseek(fh, info.start + (uint32_t)(sat * (info.size - info.start)), SEEK_SET);
        baseSec = sat * info.dur;
        mp3.begin();
      }
      continue;
    }
    if (!fh) { vTaskDelay(pdMS_TO_TICKS(20)); continue; }
    if (!eof) {
      size_t n = fread(buf, 1, sizeof buf, fh);
      if (n > 0) mp3.write(buf, n);
      else eof = true;
      if (eof) mp3.flush();
      continue;
    }
    // the file is done: when the ring has played out, the next song
    if (wr - rd == 0 && !pausedF) {
      int nx = pickNext(cur.index, false);
      if (nx >= 0) {
        if (nHist < 32) hist[nHist++] = cur.index;
        else { memmove(hist, hist + 1, sizeof(int) * 31); hist[31] = cur.index; }
        openSong(nx, 0);
      } else {
        fclose(fh);
        fh = nullptr;
        stoppedF = true;
        Serial.println("END OF LIST");
      }
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// ---------------------------------------------------------------- the speaker task
static void speakerTask(void*) {
  static int16_t lr[2 * 256], an[2 * 96];
  for (;;) {
    int k = 0;
    if (!pausedF && !stoppedF) {
      portENTER_CRITICAL(&mux);
      uint32_t have = wr - rd;
      k = have < 256 ? (int)have : 256;
      for (int i = 0; i < k; i++) {
        uint32_t j = ((rd + i) % RN) * 2;
        lr[2 * i] = ring[j];
        lr[2 * i + 1] = ring[j + 1];
      }
      rd += k;
      played += k;
      portEXIT_CRITICAL(&mux);
    }
    for (int i = k; i < 256; i++) lr[2 * i] = lr[2 * i + 1] = 0;
    // the analysis: stereo, every dec-th frame averaged
    int m = 0;
    for (int i = 0; i + dec <= 256; i += dec) {
      int32_t sl = 0, sr = 0;
      for (int q = 0; q < dec; q++) { sl += lr[2 * (i + q)]; sr += lr[2 * (i + q) + 1]; }
      an[2 * m] = (int16_t)(sl / dec);
      an[2 * m + 1] = (int16_t)(sr / dec);
      m++;
    }
    if (analyzer.push(an, m)) {
      xSemaphoreTake(aLock, portMAX_DELAY);
      shared = analyzer.f;
      shared.live = k > 0;
      xSemaphoreGive(aLock);
    }
    // the speaker: one channel, both slots the same
    int32_t g = gainQ;
    for (int i = 0; i < 256; i++) {
      int32_t v = ((int32_t)lr[2 * i] + lr[2 * i + 1]) >> 1;
      v = (v * g) >> 15;
      if (v > 32767) v = 32767;
      if (v < -32768) v = -32768;
      lr[2 * i] = lr[2 * i + 1] = (int16_t)v;
    }
    if (out) esp_codec_dev_write(out, lr, sizeof lr);  // blocks for the 5.8 ms it takes to play
    else vTaskDelay(pdMS_TO_TICKS(6));
  }
}

// ---------------------------------------------------------------- start

void rescan() {
  if (tasksUp) {
    reqClose = true;
    abortDecode = true;
    for (int i = 0; i < 100 && reqClose; i++) vTaskDelay(pdMS_TO_TICKS(10));
    portENTER_CRITICAL(&mux);
    cur.index = -1;
    portEXIT_CRITICAL(&mux);
  }
  nSongs = 0;
  poolUsed = 0;
  cardOk = false;
  SD_MMC.end();
  SD_MMC.setPins(PIN_SD_CLK, PIN_SD_CMD, PIN_SD_D0);
  if (!SD_MMC.begin("/sdcard", true, false, 20000, 8)) {   // (5 files: the song, its next, an upload)
    snprintf(cardMsg, sizeof cardMsg, "NO CARD");
    Serial.println("CARD: none (or it can't be read: FAT32 / exFAT)");
    return;
  }
  cardOk = true;
  scanDir("/sdcard", 0);
  qsort(offs, nSongs, sizeof(uint32_t), cmpSong);
  listCh++;
  if (nSongs) snprintf(cardMsg, sizeof cardMsg, "%d SONG%s", nSongs, nSongs == 1 ? "" : "S");
  else snprintf(cardMsg, sizeof cardMsg, "NO MP3 FILES");
  Serial.printf("CARD: %s, %llu MB, %d songs\n", SD_MMC.cardType() == CARD_SDHC ? "SDHC" : "SD",
                (unsigned long long)(SD_MMC.cardSize() >> 20), nSongs);
}

bool begin(int v) {
  setVol(v);
  aLock = xSemaphoreCreateMutex();
  pool = (char*)ps_malloc(POOL);
  offs = (uint32_t*)ps_malloc(MAX_SONGS * sizeof(uint32_t));
  bool good = pool && offs;
  set_codec_board_type("S3_RLCD_4_2");
  codec_init_cfg_t cfg = {};
  cfg.in_mode = CODEC_I2S_MODE_TDM;
  cfg.out_mode = CODEC_I2S_MODE_TDM;
  cfg.in_use_tdm = false;
  cfg.reuse_dev = false;
  if (init_codec(&cfg) != 0) {
    spk = "NO CODEC (I2C)";
  } else {
    out = get_playback_handle();
    // only the speaker is opened (the microphones would pin the I2S to their 16 kHz): 44.1 kHz, else 16 kHz
    esp_codec_dev_sample_info_t fs = {};
    fs.channel = 2;
    fs.bits_per_sample = 16;
    fs.sample_rate = 44100;
    int e = out ? esp_codec_dev_open(out, &fs) : -1;
    if (e != ESP_CODEC_DEV_OK && out) {
      fs.sample_rate = 16000;
      e = esp_codec_dev_open(out, &fs);
    }
    if (e != ESP_CODEC_DEV_OK) {
      spk = "OPEN FAILED";
      out = nullptr;
    } else {
      outRate = fs.sample_rate;
      dec = outRate >= 32000 ? 3 : 1;
      esp_codec_dev_set_out_vol(out, 100);
      esp_codec_dev_set_out_mute(out, false);
      spk = "READY";
    }
  }
  RN = (uint32_t)outRate * 2;
  ring = (int16_t*)ps_malloc(RN * 2 * sizeof(int16_t));
  if (!ring) good = false;
  analyzer.begin((float)outRate / dec);
  Serial.printf("SPEAKER: %s, %d Hz\n", spk, outRate);
  if (!good) {
    snprintf(cardMsg, sizeof cardMsg, "NO MEMORY");
    return false;
  }
  rescan();
  xTaskCreatePinnedToCore(speakerTask, "speaker", 6144, nullptr, 4, nullptr, 1);
  xTaskCreatePinnedToCore(cardTask, "card", 12288, nullptr, 3, nullptr, 0);
  tasksUp = true;
  return out != nullptr;
}

const char* card() { return cardMsg; }
const char* speaker() { return spk; }
int count() { return nSongs; }
static bool path_(int i, char* o, int n);
bool path(int i, char* o, int n) { return path_(i, o, n); }
static bool path_(int i, char* o, int n) {
  if (i < 0 || i >= nSongs) return false;
  snprintf(o, n, "%s", pool + offs[i]);
  return true;
}
bool name(int i, char* o, int n) {
  if (i < 0 || i >= nSongs) return false;
  const char* p = pool + offs[i];
  const char* s = strrchr(p, '/');
  snprintf(o, n, "%s", s ? s + 1 : p);
  return true;
}
int find(const char* p) {
  for (int i = 0; i < nSongs; i++)
    if (!strcmp(pool + offs[i], p)) return i;
  return -1;
}

void play(int i, float at) {
  if (nSongs <= 0) return;
  if (i < 0) i = 0;
  if (i >= nSongs) i = nSongs - 1;
  if (cur.index >= 0 && cur.index != i) {
    if (nHist < 32) hist[nHist++] = cur.index;
    else { memmove(hist, hist + 1, sizeof(int) * 31); hist[31] = cur.index; }
  }
  portENTER_CRITICAL(&mux);
  reqIndex = i;
  reqAt = at;
  reqSeek = false;
  pausedF = false;
  portEXIT_CRITICAL(&mux);
  abortDecode = true;
}
void toggle() {
  if (stoppedF) { play(cur.index >= 0 ? cur.index : 0); return; }
  pausedF = !pausedF;
}
void pause(bool p) {
  if (!p && stoppedF) { play(cur.index >= 0 ? cur.index : 0); return; }
  pausedF = p;
}
bool paused() { return pausedF; }
void next() {
  int n = pickNext(cur.index, true);
  if (n >= 0) play(n);
}
void prev() {
  Now n;
  now(n);
  if (n.elapsed > 4 || nSongs <= 0) { seek(0); return; }
  int p;
  if (shuf && nHist > 0) p = hist[--nHist];
  else p = cur.index > 0 ? cur.index - 1 : nSongs - 1;
  portENTER_CRITICAL(&mux);
  reqIndex = p;
  reqAt = 0;
  pausedF = false;
  portEXIT_CRITICAL(&mux);
  abortDecode = true;
}
void seek(float f) {
  if (f < 0) f = 0;
  if (f > 0.999f) f = 0.999f;
  portENTER_CRITICAL(&mux);
  reqSeek = true;
  reqSeekAt = f;
  portEXIT_CRITICAL(&mux);
  abortDecode = true;
}
void setVol(int v) {
  volume = v < 0 ? 0 : v > 100 ? 100 : v;
  gainQ = gainOf(volume);
}
int vol() { return volume; }
void setShuffle(bool on) { shuf = on; }
bool shuffle() { return shuf; }
void setRepeat(Repeat r) { rep = r; }
Repeat repeat() { return rep; }

void now(Now& o) {
  portENTER_CRITICAL(&mux);
  o = cur;
  uint32_t p = played;
  portEXIT_CRITICAL(&mux);
  o.elapsed = baseSec + (float)p / outRate;
  if (o.duration > 0 && o.elapsed > o.duration) o.elapsed = o.duration;
  o.playing = !stoppedF && !pausedF;
  o.paused = pausedF && !stoppedF;
  o.total = nSongs;
  o.kbps = curKbps;
  o.rate = curRate ? curRate : o.rate;
  o.chans = curChans;
}

void sound(AudioFrame& a) {
  if (!aLock) return;
  xSemaphoreTake(aLock, portMAX_DELAY);
  a = shared;
  xSemaphoreGive(aLock);
}

bool silent() { return stoppedF || pausedF; }

// ---------------------------------------------------------------- the card over WiFi (error.blue/rlcd, 1.2)
uint64_t cardTotal() { return cardOk ? SD_MMC.totalBytes() : 0; }
uint64_t cardFree() { return cardOk ? SD_MMC.totalBytes() - SD_MMC.usedBytes() : 0; }
uint32_t listChanges() { return listCh; }
uint32_t fileSize(int i) {
  if (i < 0 || i >= nSongs) return 0;
  char p[300];
  snprintf(p, sizeof p, "/sdcard%s", pool + offs[i]);
  struct stat stt;
  return stat(p, &stt) == 0 ? (uint32_t)stt.st_size : 0;
}
// the list without song i (the playing one's number moves with it)
static void dropSong(int i) {
  for (int j = i; j < nSongs - 1; j++) offs[j] = offs[j + 1];
  nSongs--;
  portENTER_CRITICAL(&mux);
  if (cur.index > i) cur.index--;
  else if (cur.index == i) cur.index = -1;
  cur.total = nSongs;
  portEXIT_CRITICAL(&mux);
  listCh++;
  snprintf(cardMsg, sizeof cardMsg, nSongs ? "%d SONG%s" : "NO MP3 FILES", nSongs, nSongs == 1 ? "" : "S");
}
bool remove(const char* path) {
  int i = find(path);
  if (i < 0) return false;
  bool was = i == cur.index, wasPaused = pausedF;
  if (was) {                                  // it plays: let go of it first
    reqClose = true;
    abortDecode = true;
    for (int k = 0; k < 100 && reqClose; k++) vTaskDelay(pdMS_TO_TICKS(10));
  }
  char p[300];
  snprintf(p, sizeof p, "/sdcard%s", path);
  bool ok = ::remove(p) == 0;
  if (ok) dropSong(i);
  if (ok && was && nSongs) {                  // and on with the one after it (paused if it was)
    play(i < nSongs ? i : 0);
    if (wasPaused) pause(true);
  }
  return ok;
}
// a new song on the card: into the list, in its place (the playing one keeps playing)
static void addNew(const char* path) {
  char curp[300] = "";
  bool had = cur.index >= 0 && path_(cur.index, curp, sizeof curp);
  addSong(path);
  qsort(offs, nSongs, sizeof(uint32_t), cmpSong);
  int ni = had ? find(curp) : -1;
  portENTER_CRITICAL(&mux);
  if (had) cur.index = ni;
  cur.total = nSongs;
  portEXIT_CRITICAL(&mux);
  listCh++;
  snprintf(cardMsg, sizeof cardMsg, "%d SONG%s", nSongs, nSongs == 1 ? "" : "S");
}
// a new name for song `path` (in its own folder); out = its new path. If it plays, it goes on where it was.
bool rename(const char* path, const char* newName, char* out, int cap) {
  int i = find(path);
  if (i < 0) return false;
  char nm[160];
  int o = 0;
  for (const char* q = newName; *q && o < 150; q++) {
    unsigned char c = (unsigned char)*q;
    if (c < 32 || strchr("/\\:*?\"<>|", c)) continue;
    nm[o++] = (char)c;
  }
  while (o && nm[o - 1] == ' ') o--;
  nm[o] = 0;
  if (!o) return false;
  if (o < 4 || strcasecmp(nm + o - 4, ".mp3")) snprintf(nm + o, sizeof nm - o, ".mp3");
  const char* sl = strrchr(path, '/');
  int dl = sl ? (int)(sl - path) : 0;
  char np[300];
  snprintf(np, sizeof np, "%.*s/%s", dl, path, nm);
  if (!strcmp(np, path)) { snprintf(out, cap, "%s", np); return true; }
  int j = find(np);
  if (j >= 0 && j != i) return false;           // there is one with that name
  bool was = i == cur.index, wasPaused = pausedF;
  float frac = 0;
  if (was) {
    Now n;
    now(n);
    frac = n.duration > 0 ? n.elapsed / n.duration : 0;
    reqClose = true;
    abortDecode = true;
    for (int k = 0; k < 100 && reqClose; k++) vTaskDelay(pdMS_TO_TICKS(10));
  }
  char a[310], b[310];
  snprintf(a, sizeof a, "/sdcard%s", path);
  snprintf(b, sizeof b, "/sdcard%s", np);
  bool ok = ::rename(a, b) == 0;
  if (ok) { dropSong(i); addNew(np); }
  if (was) {
    int k = find(ok ? np : path);
    if (k >= 0) { play(k, frac); if (wasPaused) pause(true); }
  }
  if (ok) snprintf(out, cap, "%s", np);
  return ok;
}
static FILE* upF = nullptr;
static uint32_t upId = 0, upAt = 0, upTotal = 0;
static char upName[160] = "";
void uploadCancel() {
  if (upF) {
    fclose(upF);
    upF = nullptr;
    char pp[200];
    snprintf(pp, sizeof pp, "/sdcard%s.part", upName);
    ::remove(pp);
  }
  upAt = 0;
}

bool upload(const uint8_t* d, size_t n, char* reply, size_t cap) {
  if (n < 17 || memcmp(d, "MP3U", 4)) return false;
  uint32_t id = d[4] | d[5] << 8 | d[6] << 16 | (uint32_t)d[7] << 24;
  uint32_t off = d[8] | d[9] << 8 | d[10] << 16 | (uint32_t)d[11] << 24;
  uint32_t total = d[12] | d[13] << 8 | d[14] << 16 | (uint32_t)d[15] << 24;
  int nl = d[16];
  if (17 + nl > (int)n) return false;
  const uint8_t* data = d + 17 + nl;
  size_t len = n - 17 - nl;
  auto answer = [&](const char* err, bool done) {
    snprintf(reply, cap, "{\"t\":\"up\",\"u\":%u,\"o\":%u,\"d\":%d,\"e\":\"%s\"}", (unsigned)id, (unsigned)upAt, done ? 1 : 0, err);
    return true;
  };
  if (!cardOk) { upAt = 0; return answer("NO CARD", false); }
  if (off == 0) {
    if (upF) { fclose(upF); upF = nullptr; char pp[200]; snprintf(pp, sizeof pp, "/sdcard%s.part", upName); ::remove(pp); }
    // the name: plain letters (the page sends them so), into /MUSIC
    char nm[100];
    int o = 0;
    for (int i = 0; i < nl && o < 90; i++) {
      char c = (char)d[17 + i];
      if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || strchr(" -_.()&',!", c)) nm[o++] = c;
    }
    nm[o] = 0;
    if (o < 5 || strcasecmp(nm + o - 4, ".mp3")) { upAt = 0; return answer("NOT AN MP3 NAME", false); }
    if ((uint64_t)total + 65536 > cardFree()) { upAt = 0; return answer("CARD FULL", false); }
    mkdir("/sdcard/MUSIC", 0777);
    snprintf(upName, sizeof upName, "/MUSIC/%s", nm);
    char pp[200];
    snprintf(pp, sizeof pp, "/sdcard%s.part", upName);
    upF = fopen(pp, "wb");
    if (!upF) { upAt = 0; return answer("CAN'T WRITE", false); }
    upId = id; upAt = 0; upTotal = total;
  }
  if (!upF || id != upId || off != upAt) return answer("OUT OF STEP", false);
  if (len && fwrite(data, 1, len, upF) != len) { fclose(upF); upF = nullptr; return answer("WRITE FAILED", false); }
  upAt += len;
  if (upAt < upTotal) return answer("", false);
  fclose(upF);
  upF = nullptr;
  char pp[200], fp[200];
  snprintf(pp, sizeof pp, "/sdcard%s.part", upName);
  snprintf(fp, sizeof fp, "/sdcard%s", upName);
  int old = find(upName);
  if (old >= 0) remove(upName);              // the same name: the new one replaces it
  else ::remove(fp);
  if (::rename(pp, fp) != 0) return answer("RENAME FAILED", false);
  addNew(upName);
  Serial.printf("MP3: got %s (%u KB)\n", upName, (unsigned)(upTotal >> 10));
  return answer("", true);
}

}  // namespace player
