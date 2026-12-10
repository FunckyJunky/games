// RADIO.EXE on a PC: a made-up ATC recording (mkatc.py, encoded as LiveATC does: MP3, 22 kHz mono, 16 kbit/s) goes
// through the same MP3 decoder, resampler, leveler, squelch, analysis and screen as on the board.
// out/rNNN.pbm frames -> out/radio.gif, out/preview.gif and out/sheet.png (build.sh). Also tests the LiveATC page parser.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
// (the decoder only logs on the board)
#define LOGD_HELIX(...)
#define LOGI_HELIX(...)
#define LOGW_HELIX(...)
#include "MP3DecoderHelix.h"
#include "../analysis.h"
#include "../dsp.h"
#include "../gfx.h"
#include "../screen.h"
#include "../stations.h"
#include "../battery.h"

static std::vector<int16_t> pcm16;  // what the decoder gave, at 16 kHz mono
static Resample16k rs;
static int srcRate = 0, srcCh = 0;

static void onPcm(MP3FrameInfo& info, short* buf, size_t len, void*) {
  srcRate = info.samprate; srcCh = info.nChans;
  static int16_t out[4096];
  int n = rs.run(buf, (int)(len / info.nChans), info.nChans, info.samprate, out, 4096);
  pcm16.insert(pcm16.end(), out, out + n);
}

static void savePbm(const char* path) {
  FILE* f = fopen(path, "wb");
  fprintf(f, "P4\n400 300\n");
  fwrite(gfx::fb, 1, sizeof gfx::fb, f);
  fclose(f);
}

static int checkParser() {
  // shaped like LiveATC's airport page (as far as it shows from outside)
  const char* html =
      "<html><body><td>ICAO: <strong>EPWA</strong> IATA: WAW</td><td>City:</td><td><strong>Warsaw</strong></td>"
      "<table><tr><td><strong>EPWA Approach #1</strong></td></tr><tr><td>Feed Status: <font color=\"green\"><strong>UP</strong>"
      "</font> Listeners: 9</td></tr><tr><td><a href=\"/play/epwa_app.pls\">pls</a> <a href=\"/hlisten.php?mount=epwa_app&icao=epwa\">"
      "Listen</a></td></tr></table><table class=\"freqTable\"><tr><th>Facility</th><th>Frequency</th></tr><tr><td>Warsaw Approach</td>"
      "<td>128.805</td></tr></table>"
      "<table><tr><td><strong>EPWA Ground</strong></td></tr><tr><td>Feed Status: <font color=\"red\"><strong>DOWN</strong></font>"
      "</td></tr><tr><td><a href=\"/play/epwa_gnd.pls\">pls</a></td></tr></table><table><tr><td>Warsaw Ground</td><td>121.9</td></tr>"
      "<tr><td>Warsaw Ground</td><td>121.900</td></tr></table>"
      "<table><tr><td><strong>EPWA Tower</strong></td></tr><tr><td>Feed Status: <strong>UP</strong></td></tr><tr><td>"
      "<a href=\"/play/epwa_twr2.pls\">pls</a></td></tr></table><table><tr><td>Warsaw Tower</td><td>118.300</td></tr></table></body></html>";
  Station s[8];
  int n = parseLiveAtc(html, "epwa", s, 8);
  for (int i = 0; i < n; i++) printf("  %s|%s|%s|%s|%s|%d\n", s[i].icao, s[i].city, s[i].name, s[i].freq, s[i].mount, s[i].down);
  char text[2048];
  stationsToText(s, n, text, sizeof text);
  Station b[8];
  int m = stationsFromText(text, b, 8);
  bool ok = n == 3 && m == 3 && !strcmp(s[0].mount, "epwa_app") && !strcmp(s[0].freq, "128.805") && !strcmp(s[1].name, "TOWER") &&
            s[2].down && !strcmp(s[0].city, "WARSAW") && !strcmp(b[1].mount, "epwa_twr2");
  printf("parser: %s\n", ok ? "ok" : "WRONG");
  return ok ? 0 : 1;
}

int main() {
  if (checkParser()) return 1;
  battery::simSet(3.86f, false);
  battery::begin(4);
  // decode the whole file in LiveATC-sized pieces
  FILE* f = fopen("out/atc.mp3", "rb");
  if (!f) { printf("no out/atc.mp3\n"); return 1; }
  libhelix::MP3DecoderHelix mp3(onPcm);
  mp3.begin();
  uint8_t chunk[512];
  size_t k;
  while ((k = fread(chunk, 1, sizeof chunk, f)) > 0) mp3.write(chunk, k);
  fclose(f);
  printf("decoded: %d Hz, %d ch -> %zu samples at 16 kHz (%.1f s)\n", srcRate, srcCh, pcm16.size(), pcm16.size() / 16000.0);

  Analyzer an;
  an.begin(16000);
  Leveler lev;
  Squelch sq;
  Station st[MAX_STATIONS];
  int ns = stationDefaults(st, MAX_STATIONS);
  RadioView v;
  v.st = &st[2]; v.index = 2; v.count = ns; v.vol = 70; v.rssi = -63;
  const float fps = 20, dt = 1 / fps;
  size_t pos = 0;
  int frame = 0;
  float t = 0;
  char path[64], utc[16];
  std::vector<TxEntry> log;
  for (int i = 0; pos + 800 <= pcm16.size(); i++, t += dt) {
    // the first 1.6 s it tunes in (and buffers), then it plays
    bool playing = t > 1.6f;
    v.state = playing ? RS_PLAYING : RS_TUNING;
    v.tuneAge = t;
    v.buffer = fminf(1, t / 1.6f);
    int sec = 14 * 3600 + 51 * 60 + 40 + (int)t;
    snprintf(utc, sizeof utc, "%02d:%02d:%02dZ", sec / 3600, sec / 60 % 60, sec % 60);
    v.utc = utc;
    if (playing) {
      int16_t* blk = &pcm16[pos];
      lev.run(blk, 800);
      for (int b = 0; b < 800; b += 256) {
        int n = 800 - b < 256 ? 800 - b : 256;
        sq.run(blk + b, n, t + b / 16000.0);
        static int16_t lr[512];
        for (int j = 0; j < n; j++) lr[2 * j] = lr[2 * j + 1] = blk[b + j];
        an.push(lr, n);
      }
      pos += 800;
      double st0; float len;
      if (sq.ended(st0, len)) {
        TxEntry e;
        int s2 = 14 * 3600 + 51 * 60 + 40 + (int)st0;
        snprintf(e.when, sizeof e.when, "%02d:%02d:%02d", s2 / 3600, s2 / 60 % 60, s2 % 60);
        e.len = len;
        log.insert(log.begin(), e);
      }
    }
    v.rx = sq.open();
    v.level = sq.level();
    v.a = &an.f;
    v.nlog = (int)fmin(3, log.size());
    for (int j = 0; j < v.nlog; j++) v.log[j] = log[j];
    v.volAge = (t > 9 && t < 10.2f) ? t - 9 : 99;
    if (t > 9 && t < 9.6f) v.vol = 70 + (int)((t - 9) * 50);
    radioDraw(v, t, dt);
    snprintf(path, sizeof path, "out/r%03d.pbm", frame++);
    savePbm(path);
  }
  printf("frames: %d, transmissions heard: %zu, leveler gain now %.1f\n", frame, log.size(), lev.gain());
  // extra screens
  const int states[] = {RS_NOWIFI, RS_OFFLINE, RS_LOOKUP, RS_JOINING};
  for (int k2 = 0; k2 < 4; k2++) {
    v.state = states[k2]; v.line = k2 == 1 ? "HTTP 404" : "COM 1"; v.lookup = "LKPR EKCH EPWA EHAM"; v.volAge = 99;
    for (int i = 0; i < 10; i++) radioDraw(v, t += dt, dt);
    snprintf(path, sizeof path, "out/x%02d.pbm", k2);
    savePbm(path);
  }
  return 0;
}
