// HOME FRONT's MP3 web app. See hfmp3.h.
#if defined(HF_RLCD) && HF_RLCD
#include "hfmp3.h"
#include <ArduinoJson.h>
#include <sys/time.h>
#include <time.h>
#include "../../alarm.h"
#include "../../hf.h"
#include "analysis.h"
#include "art.h"
#include "gfx.h"
#include "player.h"
#include "views.h"

void mp3Begin() {
  player::begin(prefGet("mp3vol", "60").toInt());
  art::begin();                                  // the songs' covers, for the cassette
  // the last song, paused where it was (it starts with PLAY)
  String p = prefGet("mp3p");
  int i = p.length() ? player::find(p.c_str()) : -1;
  if (i >= 0) {
    player::play(i, prefGet("mp3f", "0").toFloat());
    player::pause(true);
  }
}

static Mp3Set last;
static bool applied = false;
void mp3Apply(const Mp3Set& m) {
  if (applied && m.vol == last.vol && m.shuf == last.shuf && m.rep == last.rep) return;
  player::setVol(m.vol);
  player::setShuffle(m.shuf);
  player::setRepeat((player::Repeat)m.rep);
  last = m;
  applied = true;
}

void mp3Button(bool key) {
  if (key) player::next();
  else player::toggle();
}

// where it is, for after a restart (when the song changes, on pause, and now and then)
static void saveWhere(const player::Now& n) {
  char p[300];
  if (!player::path(n.index, p, sizeof p)) return;
  prefSet("mp3p", p);
  prefSet("mp3f", String(n.duration > 0 ? n.elapsed / n.duration : 0, 3));
}

void mp3Draw(const Mp3Set& m, const ClockSet& k, float t, float dt) {
  static AudioFrame a;
  player::Now n;
  player::now(n);
  player::sound(a);
  static uint32_t lastCh = 0, lastSave = 0;
  static bool wasPlaying = false;
  if (!alarmPlaysSong() && (n.changes != lastCh || (wasPlaying && !n.playing) || (n.playing && millis() - lastSave > 30000))) {
    lastCh = n.changes; lastSave = millis();
    saveWhere(n);
  }
  wasPlaying = n.playing;
  Song s;
  s.title = n.title; s.artist = n.artist; s.album = n.album; s.file = n.file;
  s.elapsed = n.elapsed; s.duration = n.duration; s.playing = n.playing; s.paused = n.paused;
  s.index = n.index; s.total = n.total; s.kbps = n.kbps; s.rate = n.rate; s.vol = player::vol();
  s.shuffle = player::shuffle(); s.repeat = (int)player::repeat(); s.changes = n.changes; s.card = player::card();
  if (m.view % V_COUNT == V_CASSETTE && n.index >= 0) {   // the cover on the cassette's label
    art::want(n.changes, n.index, n.artOff, n.artLen, n.artType);
    const uint8_t* ap = nullptr;
    if (art::get(n.changes, ap)) { s.art = ap; s.artN = art::ART_N; }
  }
  Clock c;
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  c.valid = tv.tv_sec > 1600000000;
  if (c.valid) {
    struct tm lt;
    localtime_r(&tv.tv_sec, &lt);
    c.hour = lt.tm_hour; c.min = lt.tm_min; c.sec = lt.tm_sec; c.ms = tv.tv_usec / 1000;
    c.year = lt.tm_year + 1900; c.mon = lt.tm_mon + 1; c.mday = lt.tm_mday; c.wday = lt.tm_wday;
  }
  c.h12 = !k.h24;
  viewDraw(m.view % V_COUNT, s, c, a, t, dt);
  // the 1-bit picture into Home Front's colour numbers (the RLCD sends white / black as they are)
  const uint8_t on = m.paper ? IX_BLACK : IX_WHITE, off = m.paper ? IX_WHITE : IX_BLACK;
  for (int y = 0; y < gfx::H; y++) {
    const uint8_t* row = &gfx::fb[y * gfx::STRIDE];
    uint8_t* o = FB + y * LCD_W;
    for (int x = 0; x < gfx::W; x++) o[x] = (row[x >> 3] & (0x80 >> (x & 7))) ? on : off;
  }
}

// JSON wants UTF-8: anything else (an odd file name) becomes '?'
static String clean(const char* s) {
  String o;
  const uint8_t* p = (const uint8_t*)s;
  while (*p) {
    uint8_t c = *p;
    int len = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 0;
    bool ok = len > 0;
    for (int i = 1; ok && i < len; i++) ok = (p[i] & 0xC0) == 0x80;
    if (!ok) { o += '?'; p++; continue; }
    for (int i = 0; i < len; i++) o += (char)p[i];
    p += len;
  }
  return o;
}

static void nowInto(JsonObject j) {
  player::Now n;
  player::now(n);
  j["i"] = n.index + 1; j["n"] = n.total;
  j["ti"] = clean(n.title); j["ar"] = clean(n.artist); j["al"] = clean(n.album);
  j["el"] = (int)n.elapsed; j["du"] = (int)n.duration;
  j["pl"] = n.playing ? 1 : 0; j["pa"] = n.paused ? 1 : 0;
  j["v"] = player::vol(); j["c"] = player::card(); j["lc"] = player::listChanges();
  j["tt"] = (uint32_t)(player::cardTotal() >> 20); j["fr"] = (uint32_t)(player::cardFree() >> 20);
  j["kb"] = n.kbps;
  char p[300];
  if (n.index >= 0 && player::path(n.index, p, sizeof p)) j["p"] = clean(p);   // which file (the phone's list marks it)
}

bool mp3Command(const uint8_t* msg, size_t n, String& reply) {
  JsonDocument in;
  if (deserializeJson(in, (const char*)msg, n)) return false;
  const char* a = in["a"] | "";
  JsonDocument out;
  out["t"] = "mp3r"; out["r"] = in["r"] | 0;
  JsonObject j = out["j"].to<JsonObject>();
  bool ok = true;
  if (!strcmp(a, "list")) {                      // a page of the song list: [path, KB]
    int o = max(0, (int)(in["o"] | 0)), cnt = constrain((int)(in["n"] | 40), 1, 60), total = player::count();
    j["o"] = o; j["total"] = total; j["c"] = player::card(); j["lc"] = player::listChanges();
    j["tt"] = (uint32_t)(player::cardTotal() >> 20); j["fr"] = (uint32_t)(player::cardFree() >> 20);
    JsonArray l = j["songs"].to<JsonArray>();
    char p[300];
    for (int i = o; i < total && i < o + cnt; i++) {
      if (!player::path(i, p, sizeof p)) break;
      JsonArray e = l.add<JsonArray>();
      e.add(clean(p)); e.add(player::fileSize(i) >> 10);
    }
  } else if (!strcmp(a, "play")) {
    int i = in["i"] | 0;                         // 1.. = that song (the list's place), 0 = go on with this one
    const char* p = in["p"] | "";
    int f = p[0] ? player::find(p) : -1;         // the path wins (the list may have changed since)
    if (f >= 0) i = f + 1;
    if (i >= 1 && i <= player::count()) player::play(i - 1); else player::pause(false);
  } else if (!strcmp(a, "toggle")) player::toggle();
  else if (!strcmp(a, "pause")) player::pause(true);
  else if (!strcmp(a, "resume")) player::pause(false);
  else if (!strcmp(a, "next")) player::next();
  else if (!strcmp(a, "prev")) player::prev();
  else if (!strcmp(a, "seek")) player::seek(in["f"] | 0.0f);
  else if (!strcmp(a, "del")) ok = player::remove(in["p"] | "");
  else if (!strcmp(a, "rescan")) { player::rescan(); }
  else if (strcmp(a, "now")) ok = false;
  j["ok"] = ok ? 1 : 0;
  nowInto(j["now"].to<JsonObject>());
  serializeJson(out, reply);
  return true;
}

bool mp3Upload(const uint8_t* msg, size_t n, char* reply, size_t cap) { return player::upload(msg, n, reply, cap); }

bool mp3NowMsg(String& out) {
  static uint32_t lastCh = 0, lastLc = 0, lastAt = 0;
  static int lastState = -1, lastVol = -1;
  player::Now n;
  player::now(n);
  int state = n.playing ? 1 : n.paused ? 2 : 0;
  uint32_t lc = player::listChanges();
  bool news = n.changes != lastCh || state != lastState || lc != lastLc || player::vol() != lastVol || (n.playing && millis() - lastAt > 5000);
  if (!news) return false;
  lastCh = n.changes; lastState = state; lastLc = lc; lastVol = player::vol(); lastAt = millis();
  JsonDocument d;
  d["t"] = "mp3now";
  nowInto(d["j"].to<JsonObject>());
  serializeJson(d, out);
  return true;
}
#endif  // HF_RLCD
