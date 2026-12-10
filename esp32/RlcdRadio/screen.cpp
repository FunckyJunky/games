#include "screen.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gfx.h"
#include "battery.h"

using namespace gfx;

static uint32_t rng = 0x9E3779B9u;
static uint32_t rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static float rndf() { return (rnd() & 0xFFFF) / 65536.0f; }

// ---------------------------------------------------------------- seven segments

//  aaa
// f   b
//  ggg
// e   c
//  ddd
static uint8_t segsOf(char c) {
  static const uint8_t D[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
  if (c >= '0' && c <= '9') return D[c - '0'];
  if (c == '-') return 0x40;
  return 0;
}

static void segBar(int x, int y, int w, int h, bool lit, bool ghost) {
  if (lit) {
    fill(x, y, w, h, true);
    return;
  }
  if (ghost)
    for (int yy = y; yy < y + h; yy++)
      for (int xx = x; xx < x + w; xx++)
        if (((xx + yy) & 3) == 0 && (yy & 1) == 0) px(xx, yy, true);
}

// one digit: w x h, segments t thick; unlit segments show faintly, like a real LCD
static void digit7(int x, int y, int w, int h, int t, char c) {
  uint8_t s = segsOf(c);
  int mid = y + h / 2 - t / 2;
  segBar(x + t, y, w - 2 * t, t, s & 0x01, true);                   // a
  segBar(x + w - t, y + t, t, h / 2 - t - t / 2, s & 0x02, true);   // b
  segBar(x + w - t, mid + t, t, h / 2 - t - t / 2, s & 0x04, true); // c
  segBar(x + t, y + h - t, w - 2 * t, t, s & 0x08, true);           // d
  segBar(x, mid + t, t, h / 2 - t - t / 2, s & 0x10, true);         // e
  segBar(x, y + t, t, h / 2 - t - t / 2, s & 0x20, true);           // f
  segBar(x + t, mid, w - 2 * t, t, s & 0x40, true);                 // g
}

// "118.300" -> 6 digits and a dot
static int freq7(int x, int y, const char* s) {
  const int w = 26, h = 46, t = 5, gap = 6;
  for (; *s; s++) {
    if (*s == '.') {
      fill(x, y + h - t, t + 1, t, true);
      x += t + gap;
      continue;
    }
    digit7(x, y, w, h, t, *s);
    x += w + gap;
  }
  return x;
}

// ---------------------------------------------------------------- pieces

static void frame(int x, int y, int w, int h) {
  rect(x, y, w, h, true);
  rect(x + 2, y + 2, w - 4, h - 4, true);
}

static void msgBox(const char* big, const char* small, const char* small2) {
  const int x = 30, y = 130, w = 340, h = 76;
  fill(x, y, w, h, false);
  frame(x, y, w, h);
  textPx(x + (w - 8 * (int)strlen(big)) / 2, y + 12, big);
  if (small && *small) textSmall(x + (w - 8 * (int)strlen(small)) / 2, y + 40, small, true);
  if (small2 && *small2) textSmall(x + (w - 8 * (int)strlen(small2)) / 2, y + 54, small2, true);
}

static float dialX(float mhz) { return 14 + (mhz - 117.5f) / 20.0f * 372.0f; }

// ---------------------------------------------------------------- the whole screen

void radioDraw(const RadioView& v, float t, float dt) {
  static float peak[32], peakV[32], bars[32];
  static float needle = 117.5f, needleV = 0;
  static int lastIndex = -1;
  if (dt > 0.2f) dt = 0.2f;
  clear(false);
  const Station* st = v.st;
  const bool tuning = v.state == RS_TUNING || v.state == RS_JOINING || v.state == RS_LOOKUP;

  // top bar
  bar(0, true);
  char s[64];
  snprintf(s, sizeof s, "\xF0 RADIO.EXE  %s %02d/%02d", v.scan ? "SCANNER" : "AIRBAND", v.count ? v.index + 1 : 0, v.count);
  text(1, 0, s, true);
  snprintf(s, sizeof s, "VOL %3d", v.vol);
  text(COLS - 1 - (int)strlen(s), 0, s, true);
  {  // WiFi bars, dark on the light bar
    int bx = 8 * (COLS - 13), by = TOP + 13, n = v.rssi == 0 ? 0 : (v.rssi > -60 ? 4 : v.rssi > -70 ? 3 : v.rssi > -80 ? 2 : 1);
    for (int i = 0; i < 4; i++) {
      int hh = 3 + i * 3;
      if (i < n) fill(bx + i * 5, by - hh, 3, hh, false);
      else px(bx + i * 5 + 1, by - 1, false);
    }
    battery::drawRight(bx - 7, TOP + 1, px, false, 2);  // the battery, left of the WiFi bars
  }

  // ---- the LCD panel
  frame(4, 26, 392, 86);
  if (st) {
    snprintf(s, sizeof s, " %s ", st->icao);
    textPx(12, 33, s, true);
    char nm[64];
    snprintf(nm, sizeof nm, "%s %s", st->city, st->name);
    nm[24] = 0;
    textPx(12 + 8 * (int)strlen(s) + 6, 33, nm);
  } else {
    textPx(12, 33, "NO STATIONS");
  }
  if (v.utc[0]) textPx(392 - 10 - 8 * (int)strlen(v.utc), 33, v.utc);
  // frequency
  char fq[12] = "---.---";
  if (st && st->freq[0]) snprintf(fq, sizeof fq, "%s", st->freq);
  if (tuning && v.tuneAge < 1.2f) {  // the last digits roll while it tunes in
    for (int i = 4; i < 7 && fq[i]; i++) fq[i] = (char)('0' + rnd() % 10);
  }
  int fx = freq7(14, 56, fq);
  textSmall(fx + 2, 94, "MHz", true);
  // RX lamp and S-meter
  {
    const int lx = 262, ly = 56;
    bool lamp = v.rx || (v.state == RS_OFFLINE && fmodf(t, 1.0f) < 0.5f);
    if (lamp) fill(lx, ly, 44, 22, true);
    rect(lx, ly, 44, 22, true);
    textPx(lx + 6, ly + 3, v.state == RS_OFFLINE ? "OFF" : (tuning ? "TUN" : " RX"), lamp);
    textSmall(lx, ly + 28, "S", true);
    int n = (int)(v.level * 9 + 0.5f);
    if (tuning) n = (int)(rndf() * 4);
    for (int i = 0; i < 9; i++) {
      int bx = lx + 10 + i * 4, bh = 4 + i;
      if (i < n) fill(bx, ly + 36 - bh, 3, bh, true);
      else px(bx + 1, ly + 35, true);
    }
  }
  // log of who spoke when (UTC), with a bar as long as they spoke
  {
    const int lx = 320, ly = 56;
    textSmall(lx, ly - 1, "HEARD", true);
    for (int i = 0; i < 3; i++) {
      int y = ly + 10 + i * 15;
      if (i < v.nlog) {
        textSmall(lx, y, v.log[i].when[0] ? v.log[i].when : "--:--:--", true);
        int w = (int)(v.log[i].len * 4);
        if (w > 64) w = 64;
        if (w < 2) w = 2;
        fill(lx, y + 9, w, 2, true);
      } else {
        for (int x = lx; x < lx + 64; x += 4) px(x, y + 4, true);
      }
    }
  }

  // ---- spectrum: 32 LED columns with falling peaks
  const int sx = 8, sy = 118, sh = 92;
  {
    const AudioFrame* a = v.a;
    float gate = v.state == RS_PLAYING ? (v.rx ? 1.0f : 0.15f) : 0;
    for (int i = 0; i < 32; i++) {
      float val = 0;
      if (v.state == RS_PLAYING && a) {
        // radio voices sit between about 300 Hz and 3.4 kHz: spread bands 14..42 (200 Hz .. 4.5 kHz) over the 32 columns
        float bf = 14 + i * (28.0f / 31.0f);
        int b = (int)bf;
        float fr = bf - b;
        val = a->band[b] + (a->band[b + 1 < AudioFrame::BANDS ? b + 1 : b] - a->band[b]) * fr;
        val *= gate;
      } else if (tuning || v.state == RS_OFFLINE) {
        val = rndf() * rndf() * (v.state == RS_OFFLINE ? 0.35f : 0.8f);  // static
      }
      bars[i] += (val - bars[i]) * fminf(1, dt * (val > bars[i] ? 25 : 7));
      if (bars[i] > peak[i]) { peak[i] = bars[i]; peakV[i] = 0; }
      else { peakV[i] += dt * 0.9f; peak[i] -= peakV[i] * dt; if (peak[i] < 0) peak[i] = 0; }
    }
    const int segH = 3, segG = 1, nSeg = sh / (segH + segG);
    for (int i = 0; i < 32; i++) {
      int x = sx + i * 12, lit = (int)(bars[i] * nSeg + 0.5f), pk = (int)(peak[i] * nSeg + 0.5f);
      for (int k = 0; k < nSeg; k++) {
        int y = sy + sh - (k + 1) * (segH + segG);
        bool top = k >= nSeg * 3 / 4, midz = k >= nSeg / 2;
        if (k < lit) {
          if (top) rect(x, y, 10, segH, true);                         // the "red" ones: hollow
          else if (midz) { fill(x, y, 10, segH, true); px(x + 4, y + 1, false); px(x + 5, y + 1, false); }  // "yellow"
          else fill(x, y, 10, segH, true);                            // "green": solid
        } else if (k == pk && pk > 0) {
          fill(x, y, 10, segH, true);
        } else if ((k & 1) == 0) {
          px(x + 5, y + 1, true);  // unlit LEDs as dots
        }
      }
    }
  }
  // ---- scope
  {
    const int oy = 232, oh = 15;
    for (int x = 8; x < 392; x += 3) px(x, oy, true);
    rect(6, 214, 388, 36, true);
    int py = oy;
    for (int x = 8; x < 392; x++) {
      float sv = 0;
      if (v.state == RS_PLAYING && v.a) sv = v.a->wave[AudioFrame::WAVE - 1 - (392 - x) * 2] * (v.rx ? 1.0f : 0.3f);
      else if (tuning || v.state == RS_OFFLINE) sv = (rndf() - 0.5f) * 0.5f;
      int y = oy - (int)(fmaxf(-1, fminf(1, sv * 1.6f)) * oh);
      if (x > 8) line(x - 1, py, x, y, true);
      py = y;
    }
  }
  // ---- tuning dial
  {
    frame(4, 254, 392, 45);
    const int base = 282;
    line(12, base, 388, base, true);
    for (int k = 0; k <= 40; k++) {
      float f = 117.5f + k * 0.5f;
      int x = (int)dialX(f);
      bool major = k % 4 == 1;  // 118, 120 ...
      line(x, base - (major ? 7 : 3), x, base, true);
      if (major) {
        char l[6];
        snprintf(l, sizeof l, "%d", (int)f);
        textSmall(x - 12, base + 4, l, true);
      }
    }
    float target = st && st->freq[0] ? (float)atof(st->freq) : 117.5f;
    if (target < 117.5f || target > 137.5f) target = 117.5f;
    if (v.index != lastIndex) { lastIndex = v.index; needleV += (rndf() - 0.5f) * 2; }
    // a spring with a little overshoot, and a shiver while it tunes
    needleV += ((target - needle) * 18 - needleV * 5.5f) * dt;
    needle += needleV * dt;
    float shown = needle + (tuning ? sinf(t * 23) * 0.06f : 0);
    int nx = (int)dialX(shown);
    fill(nx - 1, 258, 3, 36, true);
    fill(nx - 3, 258, 7, 3, true);
    // where the station sits, below the needle's tip
    const char* tl = v.state == RS_PLAYING ? "TUNED" : (tuning ? "TUNING" : "");
    textSmall(388 - 8 * (int)strlen(tl), 259, tl, true);
  }

  // ---- messages over it all
  if (v.state == RS_NOWIFI) msgBox("NO WIFI", "SET IT ON error.blue/rlcd", "(USB, RADIO.EXE, SEND WIFI)");
  else if (v.state == RS_JOINING) msgBox("JOINING WIFI", v.line, v.line2);
  else if (v.state == RS_LOOKUP) msgBox("LOOKING UP FEEDS", v.lookup, "liveatc.net");
  else if (v.state == RS_OFFLINE) msgBox("NO SIGNAL", v.line[0] ? v.line : "THE FEED IS OFFLINE", "HOLD > FOR THE NEXT ONE");
  else if (v.state == RS_NOSPEAKER) msgBox("NO SPEAKER", v.line, "");
  else if (v.state == RS_TUNING && v.tuneAge > 1.5f) {
    char b[32];
    snprintf(b, sizeof b, "BUFFERING %3d%%", (int)(v.buffer * 100));
    const int x = 70, y = 146, w = 260, h = 40;
    fill(x, y, w, h, false);
    rect(x, y, w, h, true);
    textPx(x + (w - 8 * (int)strlen(b)) / 2, y + 5, b);
    if (v.diag && v.diag[0]) textSmall(x + (w - 8 * (int)strlen(v.diag)) / 2, y + 26, v.diag, true);
  }
  if (v.volAge < 1.6f) {
    const int x = 90, y = 128, w = 220, h = 70;
    fill(x, y, w, h, false);
    frame(x, y, w, h);
    snprintf(s, sizeof s, "VOLUME %d", v.vol);
    textPx(x + (w - 8 * (int)strlen(s)) / 2, y + 10, s);
    for (int i = 0; i < 10; i++) {
      int bx = x + 15 + i * 19, bh = 8 + i * 2, by = y + 58 - bh;
      if (i < (v.vol + 5) / 10) fill(bx, by, 15, bh, true);
      else rect(bx, by, 15, bh, true);
    }
  }
}
