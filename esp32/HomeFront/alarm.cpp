// ALARM: see alarm.h. The same next-alarm rules as alarmView() in public/thuisfront/dev/render.js.
#include "alarm.h"
#include "config.h"
#include "mem.h"

#if HF_RLCD
#include "src/mp3/player.h"                 // the speaker is the MP3 player's: it asks alarmFill() first
#endif

static portMUX_TYPE amux = portMUX_INITIALIZER_UNLOCKED;

// ---------------------------------------------------------------- state
enum { A_IDLE, A_RING, A_SNOOZE };
static volatile int st = A_IDLE;
static int ringIdx = -1, snoozes = 0;
static bool testing = false;
static uint32_t ringAt = 0, snoozeUntil = 0;
static uint32_t firedKey[MAX_ALARMS] = {};   // the day and minute each one last rang (not twice in that minute)
static uint32_t onceDone[MAX_ALARMS] = {};   // a "once" alarm that rang: its k (until the phone changes it)
static AlarmSet ringSet;                     // the alarm that rings (a copy: the state may change meanwhile)
static uint8_t stopMin = 10, zMax = 3;
static char evBuf[160] = "";                 // the next thing to tell error.blue
static volatile bool evNew = false;
static volatile int remoteReq = 0, remoteIdx = -1;   // 1 stop, 2 snooze, 3 test

static void event(const char* stName, int i, const char* lb, int extra) {
  portENTER_CRITICAL(&amux);
  snprintf(evBuf, sizeof(evBuf), "{\"t\":\"alarm\",\"st\":\"%s\",\"i\":%d,\"n\":%d}", stName, i, extra);
  evNew = true;
  portEXIT_CRITICAL(&amux);
  Serial.printf("ALARM: %s %d %s\n", stName, i, lb ? lb : "");
}
bool alarmEvent(char* json, size_t n) {
  if (!evNew) return false;
  portENTER_CRITICAL(&amux);
  strlcpy(json, evBuf, n);
  evNew = false;
  portEXIT_CRITICAL(&amux);
  return true;
}

// ---------------------------------------------------------------- sound (RLCD: the ES8311 speaker, 16 kHz)
static uint8_t* snd = nullptr;               // HFS1
static size_t sndLen = 0;
static char sndTag[20] = "";
const char* alarmSoundTag() { return sndTag; }

#if HF_RLCD
static volatile int playSnd = -1;            // -1 = quiet
static volatile uint8_t playVol = 70, playFade = 30;
static SemaphoreHandle_t sndLock = nullptr;

static const int16_t STEP[89] = { 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
  107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060,
  1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845,
  8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 };
static const int8_t IDX[16] = { -1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8 };

// HFS1: "HFS1" u16 rate, u8 codec (1 = IMA ADPCM), u8 name length, u32 samples, i16 first predictor, u8 first index,
// u8 0, the name, then the nibbles (low one first)
struct Adpcm { int32_t pred = 0; int idx = 0; uint32_t pos = 0; };
static bool sndOk() { return snd && sndLen > 16 && !memcmp(snd, "HFS1", 4) && snd[6] == 1; }
static uint32_t sndSamples() { return snd[8] | snd[9] << 8 | snd[10] << 16 | (uint32_t)snd[11] << 24; }
static void adpcmStart(Adpcm& a) { a.pred = (int16_t)(snd[12] | snd[13] << 8); a.idx = min(88, (int)snd[14]); a.pos = 0; }
static int16_t adpcmNext(Adpcm& a) {
  const uint32_t data = 16 + snd[7], n = sndSamples();
  if (a.pos >= n || data + a.pos / 2 >= sndLen) adpcmStart(a);   // the end: from the start again
  uint8_t b = snd[data + a.pos / 2];
  int nib = (a.pos & 1) ? b >> 4 : b & 15;
  a.pos++;
  int step = STEP[a.idx], diff = step >> 3;
  if (nib & 4) diff += step;
  if (nib & 2) diff += step >> 1;
  if (nib & 1) diff += step >> 2;
  a.pred += (nib & 8) ? -diff : diff;
  a.pred = constrain(a.pred, -32768, 32767);
  a.idx = constrain(a.idx + IDX[nib], 0, 88);
  return (int16_t)a.pred;
}

// the built-in sounds, sample n at 16 kHz (as SOUNDS in public/thuisfront/index.html)
static uint32_t lcg = 1;
static float rnd01() { lcg = lcg * 1664525u + 1013904223u; return (lcg >> 8) / 16777216.0f; }
static float bell(float f, float t) {            // a struck bell: a few partials, dying away
  if (t < 0) return 0;
  return (sinf(6.2832f * f * t) + 0.5f * sinf(6.2832f * f * 2.76f * t) * expf(-t * 3) + 0.25f * sinf(6.2832f * f * 5.4f * t) * expf(-t * 6)) * expf(-t * 2.2f);
}
static float synth(int s, uint32_t n) {
  const float t = n / 16000.0f;
  switch (s) {
    case 0: {                                    // BEEP: four quick beeps a second
      float p = fmodf(t, 1.0f);
      if (p > 0.49f || fmodf(p, 0.14f) > 0.07f) return 0;
      float ph = 6.2832f * 2000 * t;
      return 0.8f * (sinf(ph) + 0.33f * sinf(3 * ph));
    }
    case 1: {                                    // CHIME: four bells up, every 2.4 s
      static const float F[4] = { 1046.5f, 1318.5f, 1568.0f, 2093.0f };
      float p = fmodf(t, 2.4f), v = 0;
      for (int i = 0; i < 4; i++) v += bell(F[i], p - i * 0.3f);
      return 0.45f * v;
    }
    case 2: {                                    // RISING: a soft sweep up, 1.5 s, then a breath
      float p = fmodf(t, 2.0f);
      if (p > 1.5f) return 0;
      float f0 = 300, f1 = 1500, k = logf(f1 / f0) / 1.5f;
      float ph = 6.2832f * f0 * (expf(k * p) - 1) / k;
      float env = fminf(1, p * 8) * fminf(1, (1.5f - p) * 8);
      return 0.9f * env * sinf(ph);
    }
    case 3: {                                    // DIGITAL: a watch's two tones, fast, in groups of eight
      float p = fmodf(t, 1.2f);
      if (p > 0.64f) return 0;
      float q = fmodf(p, 0.08f);
      if (q > 0.05f) return 0;
      float f = ((int)(p / 0.08f)) & 1 ? 2048 : 4096;
      return sinf(6.2832f * f * t) > 0 ? 0.5f : -0.5f;
    }
    case 4: {                                    // BIRDS: chirps falling from high, in little bursts
      static uint32_t burstAt = 0, nChirp = 0;
      static float f0 = 4000;
      if (n == 0) { burstAt = 0; nChirp = 0; lcg = 7; }
      uint32_t since = n - burstAt;
      const uint32_t chirp = 1100, gap = 600;
      if (since >= nChirp * (chirp + gap) + (nChirp >= 4 ? 16000 * (0.6f + rnd01()) : 0)) {
        if (nChirp >= 4) { nChirp = 0; burstAt = n; f0 = 3200 + 1600 * rnd01(); }
        else nChirp++;
      }
      uint32_t inC = (n - burstAt) % (chirp + gap);
      if (nChirp >= 4 || inC >= chirp) return 0;
      float ct = inC / 16000.0f, f = f0 * (1.0f - 0.45f * ct / 0.07f);
      return 0.7f * sinf(6.2832f * f * ct) * sinf(3.1416f * inC / chirp);
    }
    default: {                                   // MARIMBA: a little tune, again and again
      static const float N[8] = { 784, 988, 1175, 988, 1319, 1175, 988, 784 };
      float p = fmodf(t, 2.2f), v = 0;
      for (int i = 0; i < 8; i++) {
        float u = p - i * 0.18f;
        if (u < 0 || u > 1) continue;
        v += (sinf(6.2832f * N[i] * u) + 0.3f * sinf(6.2832f * N[i] * 4 * u) * expf(-u * 30)) * expf(-u * 7);
      }
      return 0.5f * v;
    }
  }
}
static int32_t gainOf(int v) { return v <= 0 ? 0 : (int32_t)(32768.0f * powf(10.0f, (-30.0f + 0.3f * v) / 20.0f)); }

// the speaker task (src/mp3/player.cpp) asks for each block: true = the alarm sounds, lr filled (stereo, `rate` Hz)
bool alarmFill(int16_t* lr, int frames, int rate) {
  static bool was = false;
  static uint32_t n = 0;                         // samples (at 16 kHz) since it started
  static double pos = 0;                         // where in the 16 kHz sound we are
  static int16_t a0 = 0, a1 = 0;
  static Adpcm ad;
  int s = playSnd;
  if (s < 0) { was = false; return false; }
  xSemaphoreTake(sndLock, portMAX_DELAY);
  const bool custom = s == 9 && sndOk();
  if (!was) { n = 0; pos = 0; if (custom) { adpcmStart(ad); a0 = a1 = adpcmNext(ad); } was = true; }
  const int32_t g0 = gainOf(playVol);
  const double step = 16000.0 / rate;
  for (int i = 0; i < frames; i++) {
    // 16 kHz samples, played at the speaker's rate (straight lines between them)
    pos += step;
    while (pos >= 1.0) { pos -= 1.0; a0 = a1; a1 = custom ? adpcmNext(ad) : (int16_t)(synth(s == 9 ? 0 : s, n) * 26000); n++; }
    int32_t v = a0 + (int32_t)((a1 - a0) * pos);
    const float fade = playFade ? fminf(1.0f, n / (playFade * 16000.0f)) : 1.0f;
    const int32_t g = (int32_t)(g0 * (0.03f + 0.97f * fade * fade));
    v = (v * g) >> 15;
    v = constrain(v, -32768, 32767);
    lr[2 * i] = lr[2 * i + 1] = (int16_t)v;
  }
  xSemaphoreGive(sndLock);
  return true;
}
#endif

bool alarmHasSpeaker() {
#if HF_RLCD
  return player::speakerOk();
#else
  return false;
#endif
}

void alarmSetSound(uint8_t* d, size_t n, const char* tag) {
#if HF_RLCD
  if (sndLock) xSemaphoreTake(sndLock, portMAX_DELAY);
  free(snd);
  snd = d; sndLen = n;
  strlcpy(sndTag, tag, sizeof(sndTag));
  if (sndLock) xSemaphoreGive(sndLock);
  Serial.printf("ALARM: sound %s, %u KB\n", tag, (unsigned)(n >> 10));
#else
  free(d); (void)n; (void)tag;
#endif
}

void alarmBegin() {
#if HF_RLCD
  sndLock = xSemaphoreCreateMutex();             // (the speaker itself is opened by the MP3 player: player::begin)
#endif
}

// ---------------------------------------------------------------- the card's song (RLCD, snd 10)
// It plays through the MP3 player itself (over and over, getting louder over the fade); when the alarm stops or snoozes
// the player goes back to the song it had, where it was, paused.
#if HF_RLCD
static char ampPath[200] = "";                   // clock.amp
static volatile bool mp3On = false;
static uint8_t mp3Target = 70, mp3FadeS = 30;
static uint32_t mp3At = 0;
static int mp3VolNow = -1;
static struct { bool have; char path[300]; float frac; int vol, rep; } saved;
static bool mp3Start(int vol, int fade) {
  int i = ampPath[0] ? player::find(ampPath) : -1;
  if (i < 0) return false;
  if (!mp3On) {                                  // what it had before
    player::Now n;
    player::now(n);
    saved.have = n.index >= 0 && player::path(n.index, saved.path, sizeof saved.path);
    saved.frac = n.duration > 0 ? n.elapsed / n.duration : 0;
    saved.vol = player::vol();
    saved.rep = (int)player::repeat();
  }
  mp3On = true;
  mp3Target = vol; mp3FadeS = fade; mp3At = millis();
  player::setRepeat(player::REP_ONE);
  mp3VolNow = fade ? max(3, vol / 10) : vol;
  player::setVol(mp3VolNow);
  player::play(i, 0);
  Serial.printf("ALARM: the card's song %s\n", ampPath);
  return true;
}
static void mp3End() {
  if (!mp3On) return;
  mp3On = false;
  player::setVol(saved.vol);
  player::setRepeat((player::Repeat)saved.rep);
  int i = saved.have ? player::find(saved.path) : -1;
  if (i >= 0) player::play(i, saved.frac);
  player::pause(true);                           // (no music after an alarm by itself)
}
static void mp3FadeTick() {
  if (!mp3On) return;
  float f = mp3FadeS ? fminf(1.0f, (millis() - mp3At) / (mp3FadeS * 1000.0f)) : 1.0f;
  int v = max(3, (int)(mp3Target * (0.1f + 0.9f * f * f)));
  if (v != mp3VolNow) { mp3VolNow = v; player::setVol(v); }
}
#endif
bool alarmPlaysSong() {
#if HF_RLCD
  return mp3On;
#else
  return false;
#endif
}

static void sound(int s, int vol, int fade) {
#if HF_RLCD
  if (s == 10 && mp3Start(vol, fade)) { playSnd = -1; return; }   // the card's song
  if (s == 10) s = 0;                            // (not on the card: BEEP)
  mp3End();
  playVol = vol; playFade = fade;
  playSnd = s;
#else
  (void)s; (void)vol; (void)fade;
#endif
}

// ---------------------------------------------------------------- ringing
static void startRing(const AlarmSet& a, int i, bool test) {
  ringSet = a; ringIdx = i; testing = test; ringAt = millis();
  if (!test) snoozes = 0;
  st = A_RING;
  sound(a.snd, a.vol, test ? 0 : a.fade);
  event(test ? "test" : "ring", i, a.lb, snoozes);
}
bool alarmRinging() { return st == A_RING; }
bool alarmSnoozing() { return st == A_SNOOZE; }
bool alarmSnoozesLeft() { return !testing && (zMax >= 10 || snoozes < zMax); }
void alarmStop() {
  if (st == A_IDLE) return;
  sound(-1, 0, 0);
  int i = ringIdx;
  st = A_IDLE; ringIdx = -1;
  event("stop", i, "", 0);
}
void alarmSnooze() {
  if (st != A_RING) return;
  if (testing || (zMax < 10 && snoozes >= zMax)) { alarmStop(); return; }
  sound(-1, 0, 0);
  snoozes++;
  snoozeUntil = millis() + (uint32_t)max(1, (int)ringSet.snooze) * 60000u;
  st = A_SNOOZE;
  event("snooze", ringIdx, ringSet.lb, snoozes);
}
void alarmRemote(const char* a, int i) {
  remoteIdx = i;
  remoteReq = !strcmp(a, "stop") ? 1 : !strcmp(a, "snooze") ? 2 : !strcmp(a, "test") ? 3 : 0;
}

// the date of today + off days, as YYYYMMDD (local time)
static uint32_t ymd(const struct tm* lt, int off) {
  struct tm d = *lt;
  d.tm_mday += off; d.tm_hour = 12; d.tm_min = 0; d.tm_sec = 0; d.tm_isdst = -1;
  mktime(&d);
  return (uint32_t)((d.tm_year + 1900) * 10000 + (d.tm_mon + 1) * 100 + d.tm_mday);
}
// seconds until alarm a rings next (-1 = never), and on which day offset
static int32_t secsTo(const AlarmSet& a, int i, const struct tm* lt, int* offOut) {
  if (!a.on || (a.days == 0 && onceDone[i] && onceDone[i] == a.k)) return -1;
  const int32_t nowS = lt->tm_hour * 3600 + lt->tm_min * 60 + lt->tm_sec;
  for (int off = 0; off <= 7; off++) {
    int wd = (lt->tm_wday + off) % 7;
    if (a.days && !(a.days & (1 << wd))) continue;
    int32_t s = off * 86400 + a.t * 60 - nowS;
    if (s < 0) continue;
    if (a.skip && ymd(lt, off) == a.skip) continue;
    if (offOut) *offOut = off;
    return s;
  }
  return -1;
}

void alarmTick(const ClockSet& k, const struct tm* lt, AlarmView& av) {
  const uint32_t now = millis();
  stopMin = k.alStop; zMax = k.alZmax;
#if HF_RLCD
  if (strcmp(ampPath, k.amp)) strlcpy(ampPath, k.amp, sizeof ampPath);
  mp3FadeTick();
#endif
  // from a phone
  int rq = remoteReq;
  if (rq) {
    remoteReq = 0;
    if (rq == 1) alarmStop();
    else if (rq == 2) alarmSnooze();
    else if (rq == 3 && remoteIdx >= 0 && remoteIdx < k.alN) { AlarmSet a = k.al[remoteIdx]; startRing(a, remoteIdx, true); }
  }
  // the minute of an alarm: ring (once in that minute)
  if (lt && st != A_RING) {
    for (int i = 0; i < k.alN; i++) {
      const AlarmSet& a = k.al[i];
      if (!a.on || lt->tm_hour * 60 + lt->tm_min != a.t) continue;
      if (a.days ? !(a.days & (1 << lt->tm_wday)) : (onceDone[i] && onceDone[i] == a.k)) continue;
      if (a.skip && ymd(lt, 0) == a.skip) continue;
      uint32_t key = ymd(lt, 0) % 100000 * 1440 + a.t;
      if (firedKey[i] == key) continue;
      firedKey[i] = key;
      if (a.days == 0) { onceDone[i] = a.k; event("done", i, a.lb, 0); }   // error.blue turns a "once" alarm off
      startRing(a, i, false);
      break;
    }
  }
  if (st == A_SNOOZE && (int32_t)(now - snoozeUntil) >= 0) { st = A_RING; ringAt = now; sound(ringSet.snd, ringSet.vol, ringSet.fade); event("ring", ringIdx, ringSet.lb, snoozes); }
  if (st == A_RING && now - ringAt > (testing ? 20000u : (uint32_t)max(1, (int)stopMin) * 60000u)) alarmStop();   // nobody there
  // what the clock shows
  av = AlarmView();
  av.goal = k.alGoal;
  av.ringing = st == A_RING; av.snoozing = st == A_SNOOZE; av.ring = ringIdx;
  if (st != A_IDLE) { strlcpy(av.lb, ringSet.lb, sizeof(av.lb)); av.at = ringSet.t; av.snoozeSecs = st == A_SNOOZE ? (int32_t)(snoozeUntil - now) / 1000 : 0; }
  if (!lt) return;
  int bestOff = 0;
  for (int i = 0; i < k.alN; i++) {
    int off = 0;
    int32_t s = secsTo(k.al[i], i, lt, &off);
    if (s < 0 || (av.next >= 0 && s >= av.secs)) continue;
    av.next = i; av.secs = s; bestOff = off;
    if (st == A_IDLE) { av.at = k.al[i].t; strlcpy(av.lb, k.al[i].lb, sizeof(av.lb)); }
  }
  if (av.next >= 0 && st == A_IDLE) {
    av.tomorrow = bestOff == 1;
    av.wday = bestOff >= 2 ? (lt->tm_wday + bestOff) % 7 : -1;
    av.sleep = k.alSleep && av.secs <= (int32_t)(k.alGoal + 6) * 1800;
  }
}
