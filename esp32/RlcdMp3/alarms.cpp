// MP3.EXE: the alarm clock. See alarms.h.
#include "alarms.h"
#include <Preferences.h>
#include <time.h>
#include "player.h"

namespace alm {

static Alarm al[MAX];
static int n = 0;
enum { IDLE, RING, SNOOZE };
static int st = IDLE, ringIdx = -1, snoozes = 0;
static bool testing = false;
static uint32_t ringAt = 0, snoozeUntil = 0;
static uint32_t firedKey[MAX] = {};
static char newsS[48] = "";
static bool hasNews = false;
static const int STOP_MIN = 10, MAX_SNOOZES = 3;

// what the player had before it rang
static struct { bool have; char path[300]; float frac; int vol, rep; } saved;
static uint8_t target = 70, fadeS = 30;
static int volNow = -1;

static void say(const char* s) { snprintf(newsS, sizeof newsS, "%s", s); hasNews = true; }

static void save() {
  Preferences p;
  if (!p.begin("mp3al", false)) return;
  p.putUChar("n", (uint8_t)n);
  p.putBytes("a", al, sizeof al);
  p.end();
}
void begin() {
  Preferences p;
  if (p.begin("mp3al", true)) {
    n = p.getUChar("n", 0);
    if (n > MAX) n = 0;
    if (p.getBytesLength("a") == sizeof al) p.getBytes("a", al, sizeof al);
    else n = 0;
    p.end();
  }
  for (int i = 0; i < n; i++) al[i].path[sizeof al[i].path - 1] = 0;
}

// ---- the song
static void startSong(const Alarm& a) {
  player::Now now;
  player::now(now);
  if (st == IDLE) {                              // (a snooze that ends: it had already kept what was there)
    saved.have = now.index >= 0 && player::path(now.index, saved.path, sizeof saved.path);
    saved.frac = now.duration > 0 ? now.elapsed / now.duration : 0;
    saved.vol = player::vol();
    saved.rep = (int)player::repeat();
  }
  target = a.vol; fadeS = a.fade;
  volNow = fadeS ? max(3, (int)target / 10) : target;
  player::setVol(volNow);
  player::setRepeat(player::REP_ONE);
  int i = a.path[0] ? player::find(a.path) : -1;
  if (i < 0) i = now.index >= 0 ? now.index : 0;  // not on the card (any more): the song it has, else the first
  if (player::count() > 0) player::play(i, 0);
}
static void endSong() {
  player::setVol(saved.vol);
  player::setRepeat((player::Repeat)saved.rep);
  int i = saved.have ? player::find(saved.path) : -1;
  if (i >= 0) player::play(i, saved.frac);
  player::pause(true);                           // (no music after an alarm by itself)
}

static void ring(int i, bool test) {
  if (i < 0 || i >= n) return;
  startSong(al[i]);
  if (!test && st == IDLE) snoozes = 0;
  ringIdx = i; testing = test; ringAt = millis();
  st = RING;
  char b[32];
  snprintf(b, sizeof b, "ALARM %s %d", test ? "TEST" : "RING", i + 1);
  say(b);
}
bool ringing() { return st == RING; }
bool snoozing() { return st == SNOOZE; }
int which() { return st == IDLE ? -1 : ringIdx; }
int snoozeLeft() { return st == SNOOZE ? max(0, (int)(snoozeUntil - millis()) / 1000) : 0; }
void stop() {
  if (st == IDLE) return;
  if (st == RING) endSong();
  st = IDLE;
  char b[32];
  snprintf(b, sizeof b, "ALARM STOP %d", ringIdx + 1);
  say(b);
  ringIdx = -1;
}
void snooze() {
  if (st != RING) return;
  if (testing || snoozes >= MAX_SNOOZES) { stop(); return; }
  endSong();
  snoozes++;
  st = SNOOZE;
  snoozeUntil = millis() + (uint32_t)max(1, (int)al[ringIdx].snooze) * 60000u;
  char b[32];
  snprintf(b, sizeof b, "ALARM SNOOZE %d", ringIdx + 1);
  say(b);
}

void tick(bool timeValid) {
  const uint32_t now = millis();
  if (st == RING && fadeS) {                     // louder over the fade-in
    float f = fminf(1.0f, (now - ringAt) / (fadeS * 1000.0f));
    int v = max(3, (int)(target * (0.1f + 0.9f * f * f)));
    if (v != volNow) { volNow = v; player::setVol(v); }
  }
  if (st == SNOOZE && (int32_t)(now - snoozeUntil) >= 0) ring(ringIdx, false);
  if (st == RING && now - ringAt > (testing ? 30000u : STOP_MIN * 60000u)) stop();   // nobody there
  if (!timeValid || st == RING) return;
  time_t t = time(nullptr);
  struct tm lt;
  localtime_r(&t, &lt);
  const int m = lt.tm_hour * 60 + lt.tm_min;
  const uint32_t day = (uint32_t)(lt.tm_year * 400 + lt.tm_yday);
  for (int i = 0; i < n; i++) {
    Alarm& a = al[i];
    if (!a.on || a.t != m) continue;
    if (a.days && !(a.days & (1 << lt.tm_wday))) continue;
    uint32_t key = day * 1440 + m;
    if (firedKey[i] == key) continue;
    firedKey[i] = key;
    if (st == SNOOZE) stop();
    if (!a.days) { a.on = 0; save(); }           // a "once" alarm: off after it rang
    ring(i, false);
    break;
  }
}

int count() { return n; }
const Alarm& get(int i) { return al[i < 0 ? 0 : i >= MAX ? MAX - 1 : i]; }

int next(int& minutesAway) {
  time_t t = time(nullptr);
  struct tm lt;
  localtime_r(&t, &lt);
  const int nowM = lt.tm_hour * 60 + lt.tm_min;
  int best = -1, bestAway = 1 << 30;
  for (int i = 0; i < n; i++) {
    const Alarm& a = al[i];
    if (!a.on) continue;
    for (int off = 0; off <= 7; off++) {
      int wd = (lt.tm_wday + off) % 7;
      if (a.days && !(a.days & (1 << wd))) continue;
      int away = off * 1440 + a.t - nowM;
      if (away <= 0) continue;
      if (away < bestAway) { bestAway = away; best = i; }
      break;
    }
  }
  minutesAway = best >= 0 ? bestAway : 0;
  return best;
}

void list(Print& o) {
  for (int i = 0; i < n; i++) {
    const Alarm& a = al[i];
    o.printf("ALARM %d|%d|%d|%d|%d|%d|%d|%s\n", i + 1, a.on, a.t, a.days, a.vol, a.fade, a.snooze, a.path);
  }
  if (st == RING) o.printf("END ALARMS %d RING %d\n", n, ringIdx + 1);
  else if (st == SNOOZE) o.printf("END ALARMS %d SNOOZE %d %d\n", n, ringIdx + 1, snoozeLeft());
  else o.printf("END ALARMS %d IDLE\n", n);
}

bool command(const String& arg, Print& o) {
  String a = arg;
  String up = a;
  up.toUpperCase();
  if (up == "STOP") { stop(); o.println("OK ALARM STOP"); return true; }
  if (up == "SNOOZE") { snooze(); o.println("OK ALARM SNOOZE"); return true; }
  if (up.startsWith("DEL ")) {
    int i = up.substring(4).toInt() - 1;
    if (i < 0 || i >= n) { o.println("ERR ALARM DEL"); return true; }
    if (st != IDLE && ringIdx == i) stop();
    for (int j = i; j < n - 1; j++) { al[j] = al[j + 1]; firedKey[j] = firedKey[j + 1]; }
    n--;
    if (st != IDLE && ringIdx > i) ringIdx--;
    save();
    o.println("OK ALARM DEL");
    return true;
  }
  if (up.startsWith("TEST ")) {
    int i = up.substring(5).toInt() - 1;
    if (i < 0 || i >= n) { o.println("ERR ALARM TEST"); return true; }
    if (st == RING) stop();
    ring(i, true);
    o.println("OK ALARM TEST");
    return true;
  }
  // n<TAB>on<TAB>minutes<TAB>days<TAB>vol<TAB>fade<TAB>snooze<TAB>path
  String f[8];
  int k = 0, from = 0;
  for (; k < 8; k++) {
    int tab = k < 7 ? a.indexOf('\t', from) : -1;
    if (tab < 0) { f[k] = a.substring(from); k++; break; }
    f[k] = a.substring(from, tab);
    from = tab + 1;
  }
  if (k < 7) { o.println("ERR ALARM n<TAB>on<TAB>minutes<TAB>days<TAB>vol<TAB>fade<TAB>snooze<TAB>path"); return true; }
  int i = f[0].toInt() - 1;
  if (i < 0 || i >= MAX || i > n) { o.println("ERR ALARM number"); return true; }
  Alarm x;
  x.on = f[1].toInt() ? 1 : 0;
  x.t = (uint16_t)constrain(f[2].toInt(), 0, 1439);
  x.days = (uint8_t)constrain(f[3].toInt(), 0, 127);
  x.vol = (uint8_t)constrain(f[4].toInt(), 5, 100);
  x.fade = (uint8_t)constrain(f[5].toInt(), 0, 120);
  x.snooze = (uint8_t)constrain(f[6].toInt(), 1, 30);
  snprintf(x.path, sizeof x.path, "%s", k > 7 ? f[7].c_str() : "");
  al[i] = x;
  firedKey[i] = 0;
  if (i == n) n++;
  save();
  o.printf("OK ALARM %d\n", i + 1);
  return true;
}

bool news(char* out, size_t cap) {
  if (!hasNews) return false;
  hasNews = false;
  snprintf(out, cap, "%s", newsS);
  return true;
}

}  // namespace alm
