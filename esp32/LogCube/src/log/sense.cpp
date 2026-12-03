// sense.cpp: LOG-CUBE's senses.
//  - SHAKE: the motion sensor (QMI8658). A jolt = how far the acceleration is from gravity (m/s^2); two jolts
//    within 0.7 s = a shake (then a pause, so one shake is one poke). SHAKE 1..5 sets how hard a jolt must be.
//  - BLOW: the two microphones (ES7210, 44.1 kHz stereo). Every 20 ms: how loud, how much of it is deep
//    (under ~250 Hz), and how alike the two microphones' deep sound is. Blowing on a microphone is loud wind
//    rumble, and wind is turbulence at each microphone's own hole: the two don't hear the same thing. Talking,
//    music and the cube's speaker are one sound wave reaching both: alike, and mostly not that deep. Loud and deep
//    (less deep will do when the two differ like wind) for half of the last 160 ms = blowing. BLOW 1..5 sets how
//    loud (over the background it learns; not while blowing, so a long breath keeps counting).
// The microphones run in their own task; the cube's own sounds are ignored for a moment (senseQuiet).
#include "log.h"
#include <math.h>
#include <string.h>
#ifndef LOG_SIM
#include <Arduino.h>
#include "../board/sound.h"
#include "es7210.h"
#endif

// ------------------------------------------------------------------ shake
static const float JOLT[6] = {99, 15, 11.5f, 8.5f, 6.5f, 5};   // m/s^2 from gravity, per SHAKE setting
static uint32_t shakes = 0, imuAt = 0, peakAt = 0, firstPeakAt = 0, shakeAt = 0;
static int peaks = 0;
static float jolt = 0;
uint32_t senseShakes() { return shakes; }
float senseJolt() { return jolt; }
float senseShakeGate() { return JOLT[lc.shake > 5 ? 5 : lc.shake]; }
void senseTick(uint32_t now) {
  if (now - imuAt < 20) return;                  // 50 times a second
  imuAt = now;
  float a[3], g[3];
  if (!S.imu || !imuRead(a, g)) return;
  float m = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
  float j = fabsf(m - 9.81f);
  jolt = j > jolt ? j : jolt * 0.9f;
  if (!lc.shake || now - shakeAt < 900) { peaks = 0; return; }
  if (j > JOLT[lc.shake > 5 ? 5 : lc.shake] && now - peakAt > 110) {
    peakAt = now;
    if (!peaks || now - firstPeakAt > 700) { peaks = 1; firstPeakAt = now; }
    else if (++peaks >= 2) { shakes++; shakeAt = now; peaks = 0; }
  }
}

// ------------------------------------------------------------------ blow
static volatile bool blowing = false;
static volatile int level = 0, gateLvl = 0, strength = 0, dir = 0;
static volatile uint32_t quietUntil = 0, blowFrames = 0;
static volatile float lastDb = -90, lastDeep = 0, lastCoh = 2, lastNeed = 0;
void senseQuiet(uint32_t ms) { uint32_t u = msNow() + ms; if ((int32_t)(u - quietUntil) > 0) quietUntil = u; }
bool senseBlowing() { return blowing; }
int senseBlowStrength() { return strength < 1 ? 1 : strength; }
// the matrix bends its flames away from d (+ = blown at from the right), so by default send the other side
int senseBlowDir() { return lc.leanAway ? dir : -dir; }
int senseMicLevel() { return level; }
int senseMicGate() { return gateLvl; }
static int pct(float db) { int p = (int)((db + 70) * 100 / 70); return p < 0 ? 0 : p > 100 ? 100 : p; }
static const float BLOW_DB[6] = {0, -20, -26, -32, -38, -44};   // dBFS at least, per BLOW setting (a soft breath)
static const float BLOW_OVER[6] = {0, 24, 20, 16, 13, 10};      // and this far over the background

// one 20 ms frame: its loudness, how deep it is (0..1), left against right (-1..1), and how alike the two
// microphones' deep sound is (|correlation| 0..1; 2 = can't tell: one microphone silent, or both the same signal)
static float floorDb = -60, sStr = 0, sDir = 0;
static uint16_t recent = 0;
static void frame(float db, float deep, float lr, float coh) {
  int s = lc.blow > 5 ? 5 : lc.blow;
  float gate = BLOW_DB[s];
  if (floorDb + BLOW_OVER[s] > gate) gate = floorDb + BLOW_OVER[s];
  bool quiet = (int32_t)(msNow() - quietUntil) < 0;
  // a soft breath is deep wind noise just over the gate; harder = louder, and louder needs less of it deep
  float over = db - gate;
  float need = over < 6 ? 0.55f : over < 12 ? 0.45f : 0.38f;
  if (coh <= 1) {
    if (coh < 0.5f) need -= 0.12f;                              // the two hear different things: wind
    else if (coh > 0.85f) need += 0.15f;                        // one sound wave at both: music, a voice, the speaker
  }
  bool b = s && !quiet && over > 0 && deep > need;
  // the background: down fast, up slowly; not while blowing (a long breath would raise its own gate)
  if (db < floorDb) floorDb += (db - floorDb) * 0.2f; else if (!b && !blowing) floorDb += (db - floorDb) * 0.002f;
  if (floorDb < -80) floorDb = -80;
  if (floorDb > -25) floorDb = -25;
  level = pct(db);
  gateLvl = pct(gate);
  lastDb = db; lastDeep = deep; lastCoh = coh; lastNeed = need;
  if (b) {
    blowFrames++;
    float k = over / 24.0f; if (k > 1) k = 1;                 // 24 dB over the gate: as hard as it gets
    sStr += (k - sStr) * 0.3f;
    sDir += (lr - sDir) * 0.25f;
  } else sStr *= 0.85f;
  strength = (int)(sStr * 100);
  dir = (int)(sDir * 100);
  recent = (uint16_t)(((recent << 1) | b) & 0xFF);               // the last 8 frames (160 ms)
  int n = __builtin_popcount(recent);
  if (!blowing && n >= 4) blowing = true;                       // half of them: a breath
  else if (blowing && n <= 1) blowing = false;
  if (quiet || !s) blowing = false;
}
// what the microphones hear now (LOG-CUBE's /mic page on the cube: to see why a breath counts or not)
int senseMicJson(char* b, int n) {
  int s = lc.blow > 5 ? 5 : lc.blow;
  float gate = BLOW_DB[s];
  if (floorDb + BLOW_OVER[s] > gate) gate = floorDb + BLOW_OVER[s];
  return snprintf(b, n, "{\"db\":%.1f,\"floor\":%.1f,\"gate\":%.1f,\"deep\":%.2f,\"need\":%.2f,\"coh\":%.2f,"
                  "\"blowing\":%s,\"str\":%d,\"dir\":%d,\"frames\":%lu,\"quiet\":%s,\"blow\":%d}",
                  (double)lastDb, (double)floorDb, (double)gate, (double)lastDeep, (double)lastNeed, (double)lastCoh,
                  blowing ? "true" : "false", strength, dir, (unsigned long)blowFrames,
                  (int32_t)(msNow() - quietUntil) < 0 ? "true" : "false", s);
}

#ifdef LOG_SIM
float simMicDb = -60, simMicDeep = 0.2f, simMicLR = 0, simMicCoh = 2;   // sim: "mic DB DEEP [LR [COH]]" sets what it hears
bool senseBegin() { return true; }
void simMicTick() { frame(simMicDb, simMicDeep, simMicLR, simMicCoh); }
#else
static void micTask(void*) {
  static int16_t raw[256 * 2];
  const float A = 0.035f;                                      // one pole: about 250 Hz at 44.1 kHz
  float lp = 0, hp = 0, hpPrev = 0, hl = 0, hlPrev = 0, hr = 0, hrPrev = 0, ll = 0, lr2 = 0;
  double sum = 0, sumDeep = 0, sumL = 0, sumR = 0, dLL = 0, dRR = 0, dLR = 0;
  int n = 0;
  const int FR = 882;                                          // 20 ms
  for (;;) {
    size_t got = sndMicRead(raw, sizeof(raw), 50);
    int frames = got / 4;
    if (frames <= 0) { vTaskDelay(pdMS_TO_TICKS(10)); continue; }
    for (int i = 0; i < frames; i++) {
      float l = raw[i * 2], r = raw[i * 2 + 1], x = (l + r) * 0.5f;
      hp = 0.995f * (hp + x - hpPrev); hpPrev = x;            // no DC
      hl = 0.995f * (hl + l - hlPrev); hlPrev = l;            // each side on its own: where the breath comes from
      hr = 0.995f * (hr + r - hrPrev); hrPrev = r;
      sumL += (double)hl * hl; sumR += (double)hr * hr;
      ll += A * (hl - ll); lr2 += A * (hr - lr2);             // each side's deep sound: alike (a sound) or not (wind)
      dLL += (double)ll * ll; dRR += (double)lr2 * lr2; dLR += (double)ll * lr2;
      lp += A * (hp - lp);
      sum += (double)hp * hp;
      sumDeep += (double)lp * lp;
      if (++n >= FR) {
        float ms = (float)(sum / n);
        float db = ms > 0 ? 10 * log10f(ms / (32768.0f * 32768.0f)) : -90;
        float lr = sumL + sumR > 0 ? (float)((sumR - sumL) / (sumL + sumR)) : 0;   // -1 all left .. 1 all right
        // how alike: |correlation| of the two deep signals. Can't tell (2) when one side is 30 dB under the other
        // (a microphone missing, or blown into one only) or both are the very same signal
        float coh = 2;
        double lo = dLL < dRR ? dLL : dRR, hi = dLL < dRR ? dRR : dLL;
        if (hi > 0 && lo > hi * 0.001) { coh = (float)(fabs(dLR) / sqrt(dLL * dRR)); if (coh > 0.995f) coh = 2; }
        frame(db < -90 ? -90 : db, sum > 0 ? (float)(sumDeep / sum) : 0, lr, coh);
        sum = sumDeep = sumL = sumR = dLL = dRR = dLR = 0; n = 0;
      }
    }
  }
}
// the cube's own web server (net.cpp): http://<cube>/mic = what the microphones hear, and the fireplace link
#include <WebServer.h>
void netWebExtra(WebServer& w) {
  WebServer* ws = &w;
  w.on("/mic", [ws] {
    char b[480];
    int k = senseMicJson(b, sizeof(b) - 200);
    if (k <= 0 || k >= (int)sizeof(b) - 200) k = snprintf(b, sizeof(b), "{\"mic\":null");
    else if (b[k - 1] == '}') k--;
    snprintf(b + k, sizeof(b) - k, ",\"link\":%d,\"via\":\"%s\",\"hf\":%d,\"matrix\":\"%s\",\"sent\":%lu,\"failed\":%lu,\"err\":\"%s\"}",
             fn.link, fn.viaHf ? "home front" : "wifi", fn.hf, fn.viaHf ? fn.hfName : fn.ip, (unsigned long)fn.sent,
             (unsigned long)fn.failed, fn.viaHf && fn.hfErr[0] ? fn.hfErr : fn.err);
    ws->sendHeader("Access-Control-Allow-Origin", "*");
    ws->sendHeader("Cache-Control", "no-store");
    ws->send(200, "application/json", b);
  });
}
bool senseBegin() {
  if (!S.codec) return false;
  if (!es7210Begin(sndRate(), sndRate() * 256, 6)) return false;   // 18 dB: blowing is loud
  xTaskCreatePinnedToCore(micTask, "mic", 4096, nullptr, 4, nullptr, 1);
  return true;
}
#endif
