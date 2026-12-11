// ============================================================================
//  MUSIC: what plays on your iPhone, on the LEDs: an effect extravaganza.
//  Pair the matrix once in the iPhone's Bluetooth settings (LED MATRIX). From then on the iPhone tells it
//  the song, artist and album, where in the song it is, whether it plays and how loud (Apple Media Service:
//  Apple Music, Spotify, YouTube, podcasts...). The tempo is looked up on Deezer, or tapped on the phone.
//  25 scenes, all on the beat; the iPhone's volume makes them wilder, the song's progress builds them up
//  to a finale, and the words of the song decide the letters, colours, shapes and patterns:
//    SWARM      particles fly together into the letters of the title, artist and album
//    SPIN       those letters as 3D blocks, turning to face you on the beat
//    SHAPES     dot-matrix cube, octahedron, tetrahedron, icosahedron (each word picks its own)
//    TUNNEL     the letters fly at you out of a tunnel of squares
//    MARQUEE    the whole name scrolls by, every letter bouncing on the beat
//    FIREWORKS  a rocket every beat; every bar one bursts into the next letter
//    EQUALIZER  bass, snare and hi-hat bars on the beat, shaped by the letters of the word
//    KALEIDO    a kaleidoscope of the letter; the length of the word sets its mirrors
//    GALAXY     a spiral galaxy with as many arms as the word has letters
//    WAVES      Lissajous figures and waves; the letters set their frequencies
//    SLOT       the word rolls in like a slot machine, two letters a beat
//    FIRE TEXT  the letter burns
//    LIFE       the Game of Life, seeded with the letters on the beat
//    RADAR      a sweep a bar; the letters are blips on the screen
//    SYNTHWAVE  neon hills fly at you; the letters raise the hills, the sun swells on the beat   (scenes3d.h)
//    HYPERCUBE  a 4D cube that folds inside out on every beat
//    HELIX      a DNA twist, one rung for every letter, a pulse climbs it on the beat
//    GLOBE      the word wraps round a spinning planet
//    ATOM       the letter is the nucleus, an electron for every letter, a quantum leap every bar
//    CASSETTE   the tape runs from the left reel to the right one as the song plays
//    VINYL      a record on a deck; the arm moves in from the edge as the song plays
//    SPIRO      a spirograph whose wheels change by rule: the shapes never repeat
//    QUASI      waves from many directions add up to a quasicrystal that never repeats
//    WHIRL      polygons inside polygons, each turned a little: spirals that keep changing
//    RULES      a cellular automaton; the rule changes every bar, the letters seed it
//    GENERATOR  new 3D shapes grown from the song's name, a new one every bar, morphing and pulsing on the beat
//  3D ONLY (on by default): AUTO, the RANDOMIZER and the BOOT button only go through the 3D scenes (SPIN SHAPES
//  TUNNEL SYNTHWAVE HYPERCUBE HELIX GLOBE ATOM GENERATOR), and AUTO comes back to the GENERATOR every other turn.
//  FILTERS over every scene, stacked, on the music (fx.h): HUE DRIFT NEON DUOTONE THERMAL INVERT, MIRROR QUAD
//  PIXELS GLITCH SCANLINES, TRAILS ZOOM SPIN WOBBLE FEEDBACK; ROULETTE picks other ones every few bars
//  The RANDOMIZER: a new look for every song (and every few bars if wanted): what it may change, how wild, the
//  scenes and filters it picks from, following the song's tempo and loudness, the same look for the same song, BACK
//  Settings and a live picture of the LEDs: the MUSIC STUDIO page, http://matrix3d.local/music
//
//  Included by matrix3d.ino after apps.h. Bluetooth calls come in on the NimBLE task, the setting up of the
//  link and the tempo look-up run in amsTask, the web side in the network task, the picture in loop();
//  what they share is in mus and msets, under musLock.
// ============================================================================
#pragma once
#include "scenes3d.h"
#include "scenes2_state.h"
#include "fx.h"

enum { SC_AUTO, SC_SWARM, SC_SPIN, SC_SHAPES, SC_TUNNEL, SC_MARQUEE, SC_FIREWORKS, SC_EQ, SC_KALEIDO, SC_GALAXY,
       SC_WAVES, SC_SLOT, SC_FIRE, SC_LIFE, SC_RADAR,
       SC_SYNTH, SC_HYPER, SC_HELIX, SC_GLOBE, SC_ATOM, SC_CASSETTE, SC_VINYL, SC_SPIRO, SC_QUASI, SC_WHIRL, SC_RULES,   // scenes3d.h
       SC_GEN,
       SC_RIPPLE, SC_RAIN, SC_FLOW, SC_KNOT, SC_LAVA,                                                         // scenes2.h
       SC_N };
const char *const SCENE_NAMES[SC_N] = { "AUTO", "SWARM", "SPIN", "SHAPES", "TUNNEL", "MARQUEE", "FIREWORKS", "EQUALIZER",
                                        "KALEIDO", "GALAXY", "WAVES", "SLOT", "FIRE TEXT", "LIFE", "RADAR",
                                        "SYNTHWAVE", "HYPERCUBE", "HELIX", "GLOBE", "ATOM", "CASSETTE", "VINYL", "SPIRO",
                                        "QUASI", "WHIRL", "RULES", "GENERATOR", "RIPPLE", "RAIN", "FLOW", "KNOT", "LAVA" };
static_assert(SC_RULES - SC_SYNTH + 1 == S3D_COUNT, "scenes3d.h: one scene each");
static_assert(SC_N == 32, "the scene masks are 32 bits: scenes up to 31 (argInt, appsSave)");
#define MUS_ALLMASK 0xFFFFFFFEu                                         // every scene (not AUTO)
#define MUS_NEWMASK (MUS_ALLMASK & ~((1u << SC_SYNTH) - 1u))            // the scenes that came with version 4
#define MUS_3DMASK ((1u << SC_SPIN) | (1u << SC_SHAPES) | (1u << SC_TUNNEL) | (1u << SC_SYNTH) | (1u << SC_HYPER) | \
                    (1u << SC_HELIX) | (1u << SC_GLOBE) | (1u << SC_ATOM) | (1u << SC_GEN) | (1u << SC_KNOT) | (1u << SC_LAVA))   // 3D ONLY
#define MUS_V7MASK ((1u << SC_RIPPLE) | (1u << SC_RAIN) | (1u << SC_FLOW) | (1u << SC_KNOT) | (1u << SC_LAVA))   // came with 1.2

struct MusicShared {
  uint8_t link;                         // 0 no Bluetooth in this build, 1 waiting for the iPhone, 2 connected (pairing), 3 ready
  uint8_t state;                        // 0 paused, 1 playing, 2 rewinding, 3 fast forward
  float rate, elapsed, duration;        // playback rate; seconds into the song at 'at'; the song's length
  uint32_t at;                          // millis() of elapsed
  float volume;                         // the iPhone's volume 0-1 (-1 not known)
  char title[100], artist[64], album[64], player[32];
  uint32_t trackRev, trackAt;           // +1 for every new title / artist / album; millis() of the last one
  float bpm;                            // the tempo of song bpmRev (0: not known, a guess is used)
  uint8_t bpmSrc;                       // 0 guessed, 1 looked up, 2 set on the phone
  uint32_t bpmRev;
  float beatOfs;                        // a beat falls this many seconds into the song
  int8_t cmd;                           // a remote command for the iPhone, -1 none
  bool redo;                            // look the tempo up again
  uint32_t taps[8];
  uint8_t nTaps;
};
// the MUSIC STUDIO settings (saved on the matrix); scene, colours and coming on by itself are in apps (/p)
struct MusicSettings {
  uint8_t ver;
  uint8_t bars;                         // AUTO: bars per scene (1-32)
  uint8_t shuffle;                      // AUTO: 0 in order, 1 shuffled (each song its own order)
  uint8_t bright, energy, punch, speed; // 1-10, 5 = normal
  uint8_t ring;                         // 0 off, 1 progress, 2 progress + beat, 3 a comet on the beat
  uint8_t banner;                       // the song's name scrolls by: 0 never, 1 once a song, 2 every minute
  uint8_t words;                        // where the words come from: 1 title, 2 artist, 4 album
  uint8_t pace;                         // letters: 0 by the tempo, 1 every beat, 2 every 2 beats, 4 every bar
  uint8_t react;                        // 1 the volume, 2 the song's progress, 4 a flash on every bar
  uint8_t back;                         // seconds without music before it goes back (came on by itself)
  uint32_t mask;                        // the scenes AUTO goes through (bit = scene)
  // (version 3)
  uint8_t pulse;                        // on the beat: 1 the brightness pulses, 2 the speed surges, 4 accents (beat 1 hardest)
  uint8_t depth;                        // how much (1-10)
  uint8_t rnd;                          // 1: every new song gets random settings (scene, colours, energy...)
  // (version 4)
  uint8_t famt;                         // FILTERS: how strong (1-10)
  uint8_t freact;                       // how much they go with the music (0 steady - 10 only on the music)
  uint8_t froul;                        // ROULETTE: other filters every 4, 8 or 16 bars (0 off)
  uint16_t fx;                          // the filters that are on (bit = FX_NAMES, fx.h)
  // (version 5) the RANDOMIZER (RANDOM LOOK FOR EVERY SONG, RANDOM NOW, and during a song)
  uint32_t rsc;                         // the scenes it picks from (bit = scene); ROULETTE too
  uint16_t rwhat;                       // what it may change (RW_...)
  uint16_t rfx;                         // the filters it picks from (bit = FX_NAMES); ROULETTE too
  uint8_t revery;                       // during a song too: every 8, 16, 32 or 64 bars (0 not)
  uint8_t rwild;                        // how far from your own settings (1 a nudge - 10 anything goes)
  uint8_t rmood;                        // 1 follow the song (its tempo and loudness), 2 the same song gets the same look
  uint8_t rfxch;                        // how many songs get filters (0 none - 10 all)
  uint8_t rfxmax;                       // filters at once, at most (1-4)
  // (version 6)
  uint8_t only3d;                       // 3D ONLY: AUTO, the RANDOMIZER and BOOT only pick the 3D scenes
};
// what the RANDOMIZER may change (rwhat)
enum { RW_SCENE = 1, RW_AUTO = 2, RW_COLOURS = 4, RW_ENERGY = 8, RW_PUNCH = 16, RW_SPEED = 32, RW_PULSE = 64, RW_RING = 128,
       RW_WORDS = 256, RW_PACE = 512, RW_FILTERS = 1024, RW_BRIGHT = 2048, RW_REACT = 4096, RW_ALL = 8191 };
#define MSET_VER 7
#define MSET_V2_SIZE 20                 // version 2 had everything up to mask
#define MSET_V3_SIZE 24                 // version 3 up to rnd (and a spare byte)
#define MSET_V4_SIZE 28                 // version 4 up to fx
const MusicSettings MSET_DEFAULT = { MSET_VER, 8, 0, 5, 6, 6, 5, 2, 1, 7, 0, 7, 30, MUS_ALLMASK, 0, 5, 0, 7, 6, 0, 0,
                                     MUS_ALLMASK, RW_ALL & ~RW_BRIGHT, 0x7FFF, 0, 6, 1, 5, 2, 1 };
static_assert(sizeof(MusicSettings) == 44, "version 5 was 44 bytes: only3d fits in its padding (musLoadSets)");
static_assert(offsetof(MusicSettings, pulse) == MSET_V2_SIZE, "version 2 settings must stay the first part");
static_assert(offsetof(MusicSettings, famt) == MSET_V3_SIZE - 1 && offsetof(MusicSettings, freact) == MSET_V3_SIZE,
              "version 3 settings must stay the first part");
static_assert(offsetof(MusicSettings, rsc) == MSET_V4_SIZE, "version 4 settings must stay the first part");
MusicShared mus;                        // guarded by musLock
MusicSettings msets;                    // guarded by musLock
SemaphoreHandle_t musLock;
void musLockTake() { xSemaphoreTake(musLock, portMAX_DELAY); }
void musLockGive() { xSemaphoreGive(musLock); }

// where the song is now (seconds)
float musPosAt(const MusicShared &m, uint32_t now) {
  float p = m.elapsed;
  if (m.state != 0) p += m.rate * (float)(int32_t)(now - m.at) / 1000.f;
  if (m.duration > 0.f && p > m.duration) p = m.duration;
  return p < 0.f ? 0.f : p;
}
// the song's tempo as known (0 = not known)
float musBpmKnown(const MusicShared &m) { return m.bpmRev == m.trackRev && m.bpm > 0.f ? m.bpm : 0.f; }

// ---------- UTF-8 and words ----------
uint32_t utf8Next(const uint8_t *&p) {
  uint32_t c = *p++;
  int more = 0;
  if (c >= 0xF0) { c &= 0x07; more = 3; }
  else if (c >= 0xE0) { c &= 0x0F; more = 2; }
  else if (c >= 0xC0) { c &= 0x1F; more = 1; }
  else if (c >= 0x80) return 0xFFFD;
  while (more-- > 0 && (*p & 0xC0) == 0x80) c = (c << 6) | (*p++ & 0x3F);
  return c;
}
// a value cut off in the middle of a letter: drop the broken end
void utf8Trim(char *s) {
  size_t n = strlen(s), i = n;
  while (i > 0 && ((uint8_t)s[i - 1] & 0xC0) == 0x80) i--;
  if (i > 0) {
    uint8_t c = (uint8_t)s[i - 1];
    size_t need = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
    if (n - (i - 1) < need) s[i - 1] = 0;
  }
}
bool setStr(char *dst, size_t cap, const char *v) {
  if (!strncmp(dst, v, cap - 1) && strlen(v) < cap) return false;
  strncpy(dst, v, cap - 1);
  dst[cap - 1] = 0;
  utf8Trim(dst);
  return true;
}
uint32_t upperCp(uint32_t c) {
  if (c >= 'a' && c <= 'z') return c - 32;
  if (c >= 0xE0 && c <= 0xFE && c != 0xF7) return c - 32;     // à-þ
  if (c >= 0x430 && c <= 0x44F) return c - 32;                 // а-я
  if (c >= 0x450 && c <= 0x45F) return c - 80;                 // ѐ-џ (і ї є too)
  if (c == 0x491) return 0x490;                                // ґ
  return c;
}
bool wordChar(uint32_t c) {
  if (c <= ' ' || c == 0xA0 || c == 0xFFFD || (c >= 0x2000 && c <= 0x206F)) return false;   // spaces, dashes, quotes
  return c >= 128 || !strchr("-/()[]{},&:;+\"!?.*|_~=<>#@%^$`\\", (int)c);
}
// the title without "(Remastered 2011)", "[Live]", " - Radio Edit", "feat. X"
void cleanTitle(const char *in, char *out, size_t cap) {
  size_t k = 0;
  int depth = 0;
  for (const char *p = in; *p && k + 1 < cap; p++) {
    if (*p == '(' || *p == '[') { depth++; continue; }
    if ((*p == ')' || *p == ']') && depth) { depth--; continue; }
    if (depth) continue;
    if (p[0] == ' ' && p[1] == '-' && p[2] == ' ' && k) break;
    if (!strncasecmp(p, " feat", 5) || !strncasecmp(p, " ft.", 4)) break;
    out[k++] = *p;
  }
  while (k && out[k - 1] == ' ') k--;
  out[k] = 0;
}
// the first artist of "A, B & C feat. D"
void firstArtist(const char *in, char *out, size_t cap) {
  size_t k = 0;
  for (const char *p = in; *p && k + 1 < cap; p++) {
    if (!strncmp(p, ", ", 2) || !strncmp(p, " & ", 3) || !strncasecmp(p, " feat", 5) || !strncasecmp(p, " ft.", 4) ||
        !strncmp(p, " x ", 3) || !strncmp(p, " X ", 3))
      break;
    out[k++] = *p;
  }
  out[k] = 0;
}
// "Unknown Artist", "Unknown Album"...: the player has no name for it; not shown, not looked up
bool musPlaceholder(const char *v) {
  char s[24];
  while (*v == ' ') v++;
  size_t n = strlen(v);
  while (n && v[n - 1] == ' ') n--;
  if (!n) return true;
  if (n >= sizeof(s)) return false;
  memcpy(s, v, n);
  s[n] = 0;
  static const char *const P[] = { "unknown", "unknown artist", "unknown album", "unknown title", "unknown track",
                                   "various artists", "various", "not playing", "no title", "no artist", "<unknown>",
                                   "untitled", "track", "va" };
  for (unsigned i = 0; i < sizeof(P) / sizeof(P[0]); i++)
    if (!strcasecmp(s, P[i])) return true;
  return false;
}

// ============================================================================
//  Bluetooth: the iPhone's Apple Media Service (AMS)
// ============================================================================
// one Entity Update from the iPhone: EntityID, AttributeID, flags, the value (text)
void amsOnUpdate(const uint8_t *d, size_t n, uint32_t now) {
  if (n < 3) return;
  char v[132];
  size_t k = n - 3;
  if (k > sizeof(v) - 1) k = sizeof(v) - 1;
  memcpy(v, d + 3, k);
  v[k] = 0;
  utf8Trim(v);
  musLockTake();
  if (d[0] == 2) {                                    // the track: 0 artist, 1 album, 2 title, 3 duration
    bool ch = false;
    if (d[1] <= 2 && musPlaceholder(v)) v[0] = 0;     // "Unknown Artist": as good as no name
    if (d[1] == 0) ch = setStr(mus.artist, sizeof(mus.artist), v);
    else if (d[1] == 1) ch = setStr(mus.album, sizeof(mus.album), v);
    else if (d[1] == 2) ch = setStr(mus.title, sizeof(mus.title), v);
    else if (d[1] == 3) mus.duration = v[0] ? strtof(v, nullptr) : 0.f;
    if (ch) { mus.trackRev++; mus.trackAt = now; mus.nTaps = 0; }
  } else if (d[0] == 0) {                             // the player: 0 its name, 1 "state,rate,elapsed", 2 the volume
    if (d[1] == 0) setStr(mus.player, sizeof(mus.player), v);
    else if (d[1] == 1) {
      char *e = nullptr;
      long st = strtol(v, &e, 10);
      float rate = 0.f, el = 0.f;
      if (e && *e == ',') { rate = strtof(e + 1, &e); if (e && *e == ',') el = strtof(e + 1, nullptr); }
      mus.state = v[0] ? (uint8_t)(st < 0 || st > 3 ? 0 : st) : 0;
      mus.rate = rate;
      mus.elapsed = el;
      mus.at = now;
    } else if (d[1] == 2) mus.volume = v[0] ? clamp01(strtof(v, nullptr)) : -1.f;
  }
  musLockGive();
}
void musicCommand(int c) { musLockTake(); mus.cmd = (int8_t)c; musLockGive(); }

#if HAVE_BLE
static NimBLEUUID AMS_SVC("89D3502B-0F36-433A-8EF4-C502AD55F8DC");
static NimBLEUUID AMS_RC("9B3C81D8-57B1-4A8A-B8DF-0E56F7CA51C2");     // remote command
static NimBLEUUID AMS_EU("2F7CABCE-808D-411F-9A0C-BB92BA96C102");     // entity update
NimBLEClient *amsCli = nullptr;
NimBLERemoteCharacteristic *amsRC = nullptr;
volatile bool amsConnected = false, amsNeedSetup = false;
volatile uint32_t amsSetupAt = 0;
void musSetLink(uint8_t l) { musLockTake(); mus.link = l; if (l < 3) { mus.state = 0; mus.volume = -1.f; } musLockGive(); }

class MusServerCallbacks : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer *s, NimBLEConnInfo &ci) override {
    amsRC = nullptr;
    amsCli = s->getClient(ci);
    amsConnected = true;
    amsNeedSetup = true;
    amsSetupAt = millis() + 800;
    musSetLink(2);
    NimBLEDevice::startSecurity(ci.getConnHandle());  // the iPhone asks "Pair?" the first time
    // a slower beat for the link (45-75 ms, not the iPhone's 15-30): the song's words need little, and on the C3 one
    // radio does both Bluetooth and WiFi: a busy Bluetooth link left the WiFi (updates, this page) without air
    s->updateConnParams(ci.getConnHandle(), 36, 60, 0, 500);
    Serial.printf("Music: the iPhone connected (%s)\n", ci.getAddress().toString().c_str());
  }
  void onDisconnect(NimBLEServer *s, NimBLEConnInfo &ci, int reason) override {
    amsConnected = false;
    amsNeedSetup = false;
    amsRC = nullptr;
    musSetLink(1);
    Serial.printf("Music: the iPhone left (reason %d)\n", reason);
  }
  void onAuthenticationComplete(NimBLEConnInfo &ci) override {
    Serial.printf("Music: pairing %s\n", ci.isEncrypted() ? "done" : "failed: forget the board on the iPhone and pair again");
  }
};
MusServerCallbacks musServerCallbacks;

// subscribe to the song and the player (blocking: amsTask only)
bool amsSubscribe() {
  NimBLEClient *c = amsCli;
  if (!c || !amsConnected) return false;
  NimBLERemoteService *s = c->getService(AMS_SVC);
  if (!s) { Serial.println("Music: no media service on this phone (yet)"); return false; }
  NimBLERemoteCharacteristic *eu = s->getCharacteristic(AMS_EU), *rc = s->getCharacteristic(AMS_RC);
  if (!eu) return false;
  if (!eu->subscribe(true, [](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { amsOnUpdate(d, n, millis()); }, true))
    return false;
  if (rc) rc->subscribe(true, [](NimBLERemoteCharacteristic *, uint8_t *, size_t, bool) {}, true);
  const uint8_t trk[5] = { 2, 0, 1, 2, 3 }, ply[4] = { 0, 0, 1, 2 };   // the song; the player's name, state, volume
  if (!eu->writeValue(trk, 5, true) || !eu->writeValue(ply, 4, true)) return false;
  amsRC = rc;
  musSetLink(3);
  Serial.println("Music: linked to the iPhone's player");
  return true;
}

#if HAVE_WIFI
// ---------- the tempo, from Deezer ----------
String urlEnc(const char *s) {
  String o;
  for (; *s; s++) {
    uint8_t c = (uint8_t)*s;
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') o += (char)c;
    else { char b[4]; snprintf(b, sizeof(b), "%%%02X", c); o += b; }
  }
  return o;
}
bool musHttpGet(const String &where, String &body) {   // where = "api.deezer.com/..."; http first, https if needed
  {
    WiFiClient c;
    HTTPClient h;
    h.setConnectTimeout(4000);
    h.setTimeout(5000);
    if (h.begin(c, String("http://") + where)) {
      int code = h.GET();
      if (code == 200) { body = h.getString(); h.end(); return body.length() > 0; }
      h.end();
    }
  }
  if (ESP.getFreeHeap() < 60000 || ESP.getMaxAllocHeap() < 24000) {
    Serial.printf("Music: too little memory for https (%u free)\n", (unsigned)ESP.getFreeHeap());
    return false;
  }
  WiFiClientSecure s;
  s.setInsecure();                                    // a public song database: nothing secret goes there
  HTTPClient h;
  h.setConnectTimeout(5000);
  h.setTimeout(6000);
  if (!h.begin(s, String("https://") + where)) return false;
  int code = h.GET();
  if (code == 200) body = h.getString();
  h.end();
  return code == 200 && body.length() > 0;
}
// the first song Deezer finds: its id, 0 none, -1 no answer
double deezerId(const String &q) {
  String body;
  if (!musHttpGet(String("api.deezer.com/search?limit=1&q=") + urlEnc(q.c_str()), body)) return -1.0;
  DynamicJsonDocument filter(96);
  filter["data"][0]["id"] = true;
  DynamicJsonDocument doc(512);
  if (deserializeJson(doc, body, DeserializationOption::Filter(filter))) return -1.0;
  double id = doc["data"][0]["id"] | 0.0;
  return id > 0.0 ? id : 0.0;
}
// > 0 the tempo, 0 not known there, < 0 no answer
float deezerBpm(const char *title, const char *artist) {
  char t[100], a[64];
  cleanTitle(title, t, sizeof(t));
  firstArtist(artist, a, sizeof(a));
  if (!t[0]) return 0.f;
  String q = String("track:\"") + t + "\"", qa = q;
  if (a[0]) qa = String("artist:\"") + a + "\" " + q;
  double id = deezerId(qa);
  if (id == 0.0 && a[0]) id = deezerId(q);         // not there by this artist (a cover?): the song by anyone
  if (id < 0.0) return -1.f;
  if (id == 0.0) return 0.f;
  String body;
  char path[48];
  snprintf(path, sizeof(path), "api.deezer.com/track/%.0f", id);
  if (!musHttpGet(String(path), body)) return -1.f;
  DynamicJsonDocument filter(64);
  filter["bpm"] = true;
  DynamicJsonDocument doc(256);
  if (deserializeJson(doc, body, DeserializationOption::Filter(filter))) return -1.f;
  float bpm = doc["bpm"] | 0.f;
  return bpm > 30.f && bpm < 300.f ? bpm : 0.f;
}
#endif  // HAVE_WIFI
#endif

// the tempo look-up for a new song, when its words have settled (amsTask)
uint32_t musLooked = 0;
void musLookupStep(uint32_t now) {
  char title[100], artist[64];
  uint32_t rev;
  bool redo;
  musLockTake();
  redo = mus.redo;
  mus.redo = false;
  rev = mus.trackRev;
  bool want = mus.title[0] && (redo || (rev != musLooked && now - mus.trackAt > 1500));
  if (want) { memcpy(title, mus.title, sizeof(title)); memcpy(artist, mus.artist, sizeof(artist)); }
  musLockGive();
#if !HAVE_WIFI
  (void)want; (void)title; (void)artist;            // no WiFi: the tempo is tapped, or the DEFAULT TEMPO
  return;
#else
  if (!want || WiFi.status() != WL_CONNECTED) return;
#endif
  musLooked = rev;
#if HAVE_BLE && HAVE_WIFI
  float bpm = deezerBpm(title, artist);
#else
  float bpm = -1.f;
#endif
  Serial.printf("Music: \"%s\" by %s: tempo %s %.1f\n", title, artist, bpm > 0 ? "found" : "not found", bpm);
  musLockTake();
  if (mus.trackRev == rev && bpm > 0.f && (redo || !(mus.bpmRev == rev && mus.bpmSrc == 2))) {
    mus.bpm = bpm;
    mus.bpmSrc = 1;
    mus.bpmRev = rev;
    mus.beatOfs = 0.f;
  }
  musLockGive();
}

#if HAVE_BLE
int amsTries = 0;
void amsStep() {
  uint32_t now = millis();
  if (amsNeedSetup && (int32_t)(now - amsSetupAt) >= 0) {   // linking up: once the iPhone is connected
    amsNeedSetup = false;
    if (amsSubscribe()) amsTries = 0;
    else if (amsConnected && ++amsTries < 6) { amsNeedSetup = true; amsSetupAt = millis() + 2500; }
  }
  int8_t c;                                           // a button on the phone page: to the iPhone's player
  musLockTake();
  c = mus.cmd;
  mus.cmd = -1;
  musLockGive();
  if (c >= 0 && amsRC && amsConnected) { uint8_t b = (uint8_t)c; amsRC->writeValue(&b, 1, true); }
  musLookupStep(millis());
}
void amsTask(void *) {
  for (;;) {
    amsStep();
    vTaskDelay(pdMS_TO_TICKS(30));
  }
}
#endif

// taps from the phone: the tempo, and where the beat falls
void musTap(uint32_t now) {
  musLockTake();
  if (mus.nTaps && now - mus.taps[mus.nTaps - 1] > 2000) mus.nTaps = 0;
  if (mus.nTaps == 8) { memmove(mus.taps, mus.taps + 1, 7 * sizeof(uint32_t)); mus.nTaps = 7; }
  mus.taps[mus.nTaps++] = now;
  if (mus.nTaps >= 4) {
    float iv = (float)(mus.taps[mus.nTaps - 1] - mus.taps[0]) / (mus.nTaps - 1);
    if (iv > 250.f && iv < 1500.f) {
      float len = iv / 1000.f, sx = 0.f, cx = 0.f;
      for (int i = 0; i < mus.nTaps; i++) {          // where the taps fall in the beat (a tap travels ~40 ms)
        float a = fmodf(musPosAt(mus, mus.taps[i] - 40), len) / len * 6.2831853f;
        sx += sinf(a);
        cx += cosf(a);
      }
      float a = atan2f(sx, cx);
      if (a < 0.f) a += 6.2831853f;
      mus.bpm = 60.f / len;
      mus.bpmSrc = 2;
      mus.bpmRev = mus.trackRev;
      mus.beatOfs = a / 6.2831853f * len;
    }
  }
  musLockGive();
}

// the beat a little earlier (-1) or later (+1): 1/32 of a beat
void musNudge(int dir) {
  musLockTake();
  float b = musBpmKnown(mus);
  if (b <= 0.f) { b = 120.f; mus.bpm = b; mus.bpmRev = mus.trackRev; mus.bpmSrc = 2; mus.beatOfs = 0.f; }
  float len = 60.f / b;
  mus.beatOfs = fmodf(mus.beatOfs + dir * len / 32.f + len, len);
  musLockGive();
}

// ============================================================================
//  The picture (loop)
// ============================================================================
#define MUS_NP 56                                     // SWARM's particles
#define MUS_PP 64                                     // sparks, embers, the letters of the fireworks
#define MUS_WMAX 12                                   // words at most
#define GEN_U 12                                      // GENERATOR: a grid of 12 round x 6 along, or a curve of 72
#define GEN_V 6
#define GEN_N (GEN_U * GEN_V)
struct MPt { float x, y, vx, vy, life, max; uint8_t kind, hue; };   // kind 0 a spark, 1 an ember (falls), 2 part of a letter (hangs)
struct MusicView {
  MusicShared m;                                      // this frame's copies
  MusicSettings s;
  // the words: their letters in order (glyphs, -1 between words) and which word each is
  uint32_t wordsRev;
  int16_t seq[160];
  int8_t seqW[160];
  int nSeq, nW;
  uint32_t wHash[MUS_WMAX];
  uint8_t wLen[MUS_WMAX];
  uint8_t wordsFor, pal, palFor;
  float mqW;                                          // MARQUEE: all the words, in pixels
  uint32_t songHash;
  float hue, hueW;                                    // the song's colour; the word's shift on it
  // this frame
  float bpm, tempo, phase, kick, mt, mb, speedF, energy, prog, vol, flash;
  double beatF;
  int beatIdx, lastBeat, step, wi, letter;           // the beat; the letter (step), its glyph (-1 between words), its word
  float lp;                                           // how far into this letter (0-1)
  bool playing, beatNow, fresh;
  uint8_t scene;
  float fade, lastBr;                                 // lastBr: the brightness used for this frame
  uint32_t noteDue, idleNoteAt, bannerAt;
  MPt pp[MUS_PP];
  float sx[20], sy[20], sz[20];                       // stars (GALAXY: radius, angle, speed)
  union {                                             // what each scene keeps (one at a time)
    struct { float px[MUS_NP], py[MUS_NP], pz[MUS_NP], vx[MUS_NP], vy[MUS_NP], vz[MUS_NP]; int8_t tx[MUS_NP], ty[MUS_NP]; int nT, st; } sw;
    struct { float zb[H][W]; int beat; } spin;
    struct { float ang; } shp;
    struct { float x; } mq;
    struct { float x, y, vy; int16_t g; bool on, started; } fw;
    struct { float h[8], pk[8], pv[8]; } eq;
    struct { float a, b; } wav;
    struct { int stepWas; bool won; } slot;
    struct { float heat[H + 2][W]; float acc; } fire;
    struct { uint8_t c[H][W], age[H][W], fade[H][W]; float acc; int seedStep; } life;
    struct { uint8_t blip[H][W]; float ang; } radar;
    S3DState s3;                                      // SYNTHWAVE ... RULES (scenes3d.h)
    S2Rip rip; S2Rain rain; S2Flow flow; S2Knot knot; S2Lava lava;   // RIPPLE ... LAVA (scenes2.h)
    struct { float a[GEN_N][3], b[GEN_N][3]; float morph, ax, axT, ay; int32_t gen; uint8_t topoA, topoB, fam, styleA, styleB; } gen;
  } u;
};
MusicView &mv = *(MusicView *)appMem;                 // takes turns with ART and FIREPLACE (apps.h)
static_assert(sizeof(MusicView) <= APP_MEM, "MusicView too big for appMem");
// coming on by itself: kept while other apps run
struct MusicAutoState { bool prevPlay, autoOn; uint8_t prevApp; uint32_t quietAt, rndRev; int32_t rndSeg; } musA;
// the last picture, for the MUSIC STUDIO page
uint8_t *musPrev;                                     // 16 x 16 x RGB, guarded by musLock
uint32_t musPrevAt;
uint8_t musPrevScene;
int musPrevBeat;

float sfac(uint8_t v) { return 0.2f + 0.16f * (v < 1 ? 1 : v > 10 ? 10 : v); }   // a 1-10 setting: 0.36 .. 1.8, 5 = 1
int musPace() { return mv.s.pace ? mv.s.pace : (mv.bpm > 132.f ? 2 : 1); }

// ---------- colours: this song's ----------
void musColours() {
  uint32_t h = 2166136261u;
  for (const char *p = mv.m.title; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
  for (const char *p = mv.m.artist; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
  mv.songHash = hash32(h);
  if (cfg.mpal) { mv.pal = (cfg.mpal - 1) & 7; mv.hue = 0.f; return; }
  static const uint8_t PICK[8] = { 3, 1, 2, 5, 7, 0, 4, 0 };   // NEON FIRE OCEAN SUNSET ICE RAINBOW FOREST RAINBOW
  mv.pal = PICK[(h >> 3) & 7];
  mv.hue = ((h >> 11) & 255) / 255.f;
}
// u: where on the song's colours (wraps), v: how bright
Col mtone(float u, float v) {
  if (v < 0.f) v = 0.f;
  if (mv.pal == 0) return cmul(hsvc(u + mv.hue + mv.hueW, 0.85f, 1.f), v);
  float w = 0.5f + 0.5f * sinf((u + mv.hueW) * 6.2831853f);
  return cmul(palRamp(mv.pal, 0.55f + 0.45f * w), v);
}

// ---------- words ----------
uint32_t wordHash(const char *s) {                    // the same sum as in musWords, for a word in capitals
  uint32_t h = 2166136261u;
  for (; *s; s++) h = (h ^ (uint8_t)*s) * 16777619u;
  return h;
}
// not worth showing: "feat.", "Remastered", "Single", "Official Video"...
bool musStopWord(uint32_t h) {
  static const char *const S[] = { "FEAT", "FT", "FEATURING", "REMASTERED", "REMASTER", "VERSION", "EDIT", "RADIO", "MONO",
                                   "STEREO", "SINGLE", "EP", "DELUXE", "EDITION", "EXPANDED", "OFFICIAL", "VIDEO", "AUDIO",
                                   "LYRICS", "LYRIC", "HD", "HQ", "4K", "TOPIC", "VEVO", "PROD", "MV", "UNKNOWN" };
  for (unsigned i = 0; i < sizeof(S) / sizeof(S[0]); i++) if (h == wordHash(S[i])) return true;
  return false;
}
// without what's in brackets: "(Remastered 2011)", "[Live]"
void dropBrackets(const char *in, char *out, size_t cap) {
  size_t k = 0;
  int depth = 0;
  for (const char *p = in; *p && k + 1 < cap; p++) {
    if (*p == '(' || *p == '[') { depth++; continue; }
    if ((*p == ')' || *p == ']') && depth) { depth--; continue; }
    if (!depth) out[k++] = *p;
  }
  out[k] = 0;
}
void musWords() {
  mv.nSeq = 0;
  mv.nW = 0;
  mv.mqW = 0.f;
  char t[100], ar[64], al[64];
  dropBrackets(mv.m.title, t, sizeof(t));
  dropBrackets(mv.m.artist, ar, sizeof(ar));
  dropBrackets(mv.m.album, al, sizeof(al));
  if (!strcmp(al, t)) al[0] = 0;                      // a single: the album is the song
  const char *src[3] = { t, ar, al };
  for (int s = 0; s < 3; s++) {
    if (!(mv.s.words & (1 << s)) || musPlaceholder(src[s])) continue;
    const uint8_t *p = (const uint8_t *)src[s];
    bool first = true;
    while (*p) {
      int16_t g[12];
      int n = 0, digits = 0, chars = 0;
      uint32_t h = 2166136261u;
      while (*p) {
        uint32_t c = utf8Next(p);
        if (!wordChar(c)) { if (chars) break; continue; }
        uint32_t u = upperCp(c);
        h = (h ^ u) * 16777619u;
        chars++;
        if (c >= '0' && c <= '9') digits++;
        int gi = findGlyph(u);
        if (gi < 0) gi = findGlyph(c);
        if (gi >= 0 && n < 12) g[n++] = (int16_t)gi;
      }
      if (!n) continue;
      bool year = digits == 4 && chars == 4 && !first;   // "2011" (of a remaster); a song called "1999" stays
      first = false;
      bool skip = year || musStopWord(h);
      for (int i = 0; i < mv.nW; i++) if (mv.wHash[i] == h) skip = true;
      if (skip) continue;
      if (mv.nSeq + n + 1 > 160) return;
      int w = mv.nW++;
      mv.wHash[w] = h;
      mv.wLen[w] = (uint8_t)n;
      for (int i = 0; i < n; i++) { mv.seqW[mv.nSeq] = (int8_t)w; mv.seq[mv.nSeq++] = g[i]; mv.mqW += FONT[g[i]].w + 1.f; }
      mv.seqW[mv.nSeq] = (int8_t)w;
      mv.seq[mv.nSeq++] = -1;
      mv.mqW += 6.f;
      if (mv.nW >= MUS_WMAX) return;
    }
  }
}
int seqIdx(int step) {
  int i = step % mv.nSeq;
  return i < 0 ? i + mv.nSeq : i;
}
int seqAt(int step) { return mv.nSeq > 0 ? mv.seq[seqIdx(step)] : -1; }

// ---------- drawing kit ----------
void addPx(int x, int y, Col c) { if (x >= 0 && x < W && y >= 0 && y < H) outBuf[y][x] = cadd(outBuf[y][x], c); }
void splat(float x, float y, Col c) {                 // a dot between pixels, shared out
  float fx = floorf(x), fy = floorf(y), ax = x - fx, ay = y - fy;
  int ix = (int)fx, iy = (int)fy;
  addPx(ix, iy, cmul(c, (1.f - ax) * (1.f - ay)));
  addPx(ix + 1, iy, cmul(c, ax * (1.f - ay)));
  addPx(ix, iy + 1, cmul(c, (1.f - ax) * ay));
  addPx(ix + 1, iy + 1, cmul(c, ax * ay));
}
bool glyphBit(int g, int c, int r) { return c >= 0 && c < 16 && r >= 0 && r < 16 && (FONT[g].rows[r] & (1u << (15 - c))); }
void glyphRows(int g, int &r0, int &r1) {
  r0 = 16; r1 = -1;
  for (int r = 0; r < 16; r++) if (FONT[g].rows[r]) { if (r < r0) r0 = r; r1 = r; }
  if (r1 < 0) r0 = r1 = 7;
}
// a letter in the middle: where glyphDraw puts it
void glyphMid(int g, float &px, int &yo) {
  int r0, r1;
  glyphRows(g, r0, r1);
  px = (float)(8 - (FONT[g].w + 1) / 2);
  yo = 8 - (r0 + r1 + 1) / 2;
}
// the letters for scenes3d.h: small (5x7); A-Z and 0-9 its own, any other letter its glyph made small
static void s3dGlyph5(int16_t g, uint8_t *cols) {
  memset(cols, 0, 5);
  if (g < 0) return;
  const uint8_t *a = s3dAscii5(FONT[g].cp);
  if (a) { memcpy(cols, a, 5); return; }
  int r0, r1;
  glyphRows(g, r0, r1);
  int x0 = FONT[g].x0, w = FONT[g].w, h = r1 - r0 + 1;
  if (w < 1 || h < 1) return;
  for (int c = 0; c < 5; c++)                         // a cell is on if enough of its part of the glyph is
    for (int r = 0; r < 7; r++) {
      float xa = c * w / 5.f, xb = (c + 1) * w / 5.f, ya = r * h / 7.f, yb = (r + 1) * h / 7.f, cov = 0.f;
      for (int y = (int)ya; y < h && y < yb; y++)
        for (int x = (int)xa; x < w && x < xb; x++)
          if (glyphBit(g, x0 + x, r0 + y)) cov += (fminf(xb, x + 1.f) - fmaxf(xa, (float)x)) * (fminf(yb, y + 1.f) - fmaxf(ya, (float)y));
      if (cov >= 0.3f * (xb - xa) * (yb - ya)) cols[c] |= (uint8_t)(1 << r);
    }
}
static uint16_t s3dCode(int16_t g) { return g >= 0 ? FONT[g].cp : 'A'; }
// a letter's pixels, in the middle of the matrix, sorted round the middle
int letterPixels(int g, int8_t *xs, int8_t *ys, int max) {
  int r0, r1;
  glyphRows(g, r0, r1);
  int ox = 8 - (FONT[g].x0 + FONT[g].w / 2), oy = 8 - (r0 + (r1 - r0 + 1) / 2), n = 0;
  for (int r = r0; r <= r1; r++)
    for (int c = FONT[g].x0; c < FONT[g].x0 + FONT[g].w; c++)
      if (glyphBit(g, c, r) && n < max) { xs[n] = (int8_t)(c + ox); ys[n] = (int8_t)(r + oy); n++; }
  for (int i = 1; i < n; i++)                         // by angle: the swarm doesn't cross itself as much
    for (int j = i; j > 0 && atan2f(ys[j] - 7.5f, xs[j] - 7.5f) < atan2f(ys[j - 1] - 7.5f, xs[j - 1] - 7.5f); j--) {
      int8_t a = xs[j]; xs[j] = xs[j - 1]; xs[j - 1] = a;
      a = ys[j]; ys[j] = ys[j - 1]; ys[j - 1] = a;
    }
  return n;
}
// 60 dots round the edge, clockwise from the top middle
void ringXY(int i, int &x, int &y) {
  if (i < 8) { x = 8 + i; y = 0; }
  else if (i < 23) { x = 15; y = i - 7; }
  else if (i < 38) { x = 37 - i; y = 15; }
  else if (i < 53) { x = 0; y = 52 - i; }
  else { x = i - 52; y = 0; }
}
void drawStars(float dt, float speed, float bright) {
  for (int i = 0; i < 20; i++) {
    mv.sz[i] -= dt * speed;
    if (mv.sz[i] <= 0.08f || mv.sz[i] > 1.f) { mv.sz[i] = 1.f; mv.sx[i] = frand() * 2.f - 1.f; mv.sy[i] = frand() * 2.f - 1.f; }
    float x = 7.5f + mv.sx[i] / mv.sz[i] * 3.f, y = 7.5f + mv.sy[i] / mv.sz[i] * 3.f;
    if (x < -1.f || y < -1.f || x > 16.f || y > 16.f) { mv.sz[i] = 0.f; continue; }
    splat(x, y, mtone(i * 0.05f, clamp01(1.1f - mv.sz[i]) * bright));
  }
}
// the sparks, embers and fireworks letters: every scene
void musSpark(float x, float y, float vx, float vy, float life, uint8_t kind, uint8_t hue) {
  int best = 0;
  float bl = 1e9f;
  for (int i = 0; i < MUS_PP; i++) {
    if (mv.pp[i].life <= 0.f) { best = i; break; }
    if (mv.pp[i].life < bl) { bl = mv.pp[i].life; best = i; }
  }
  MPt &p = mv.pp[best];
  p.x = x; p.y = y; p.vx = vx; p.vy = vy; p.life = p.max = life; p.kind = kind; p.hue = hue;
}
void musBurst(float x, float y, int n, float v0, float life, uint8_t kind) {
  uint8_t h0 = (uint8_t)(frand() * 255.f);
  for (int i = 0; i < n; i++) {
    float a = frand() * 6.2831853f, v = v0 * (0.4f + 0.6f * frand());
    musSpark(x, y, cosf(a) * v, sinf(a) * v, life * (0.6f + 0.5f * frand()), kind, (uint8_t)(h0 + frand() * 60.f));
  }
}
void musParticles(float dt) {
  for (int i = 0; i < MUS_PP; i++) {
    MPt &p = mv.pp[i];
    if (p.life <= 0.f) continue;
    p.life -= dt;
    float drag = p.kind == 2 ? 1.2f : 2.2f, g = p.kind == 1 ? 9.f : p.kind == 2 ? 0.8f : 0.f;
    p.vx -= p.vx * drag * dt;
    p.vy += (g - p.vy * drag) * dt;
    p.x += p.vx * dt;
    p.y += p.vy * dt;
    float k = clamp01(p.life / p.max), b = p.kind == 2 ? fminf(1.f, k * 2.2f) : k * k * 1.3f;   // a letter stays readable, then fades
    Col c = mtone(p.hue / 255.f, b);
    if (p.kind == 0 && k > 0.7f) c = cmix(c, col(b, b, b), 0.5f);   // white hot
    if (p.kind == 2) addPx((int)lroundf(p.x), (int)lroundf(p.y), c);
    else splat(p.x, p.y, c);
  }
}

#include "scenes2.h"

// ---------- SWARM: particles fly together into the letters ----------
void swarmBurst(float pw) {
  for (int i = 0; i < MUS_NP; i++) {
    float dx = mv.u.sw.px[i] - 7.5f, dy = mv.u.sw.py[i] - 7.5f, d = sqrtf(dx * dx + dy * dy) + 0.6f;
    mv.u.sw.vx[i] += dx / d * pw * (0.5f + frand()) + (frand() - 0.5f) * pw * 0.6f;
    mv.u.sw.vy[i] += dy / d * pw * (0.5f + frand()) + (frand() - 0.5f) * pw * 0.6f;
    mv.u.sw.vz[i] += (frand() - 0.3f) * pw;
  }
}
void drawSwarm(float dt) {
  auto &w = mv.u.sw;
  if (mv.step != w.st) {                              // the next letter, with a burst
    w.st = mv.step;
    w.nT = mv.letter >= 0 ? letterPixels(mv.letter, w.tx, w.ty, MUS_NP) : 0;
    swarmBurst((mv.letter >= 0 ? 6.f : 15.f) * (0.45f + 0.55f * mv.energy));
  }
  float spin = mv.mb * 0.3f;
  for (int i = 0; i < MUS_NP; i++) {
    float tx, ty, k = 130.f, d = 17.f;
    bool on = i < w.nT;
    if (on) { tx = w.tx[i]; ty = w.ty[i]; }
    else {                                            // the rest circle round it
      float a = i * 2.39996f + spin, r = 6.3f + 0.6f * sinf(i * 1.7f + mv.mt);
      tx = 7.5f + cosf(a) * r;
      ty = 7.5f + sinf(a) * r;
      k = 6.f;
      d = 3.f;
    }
    w.vx[i] += ((tx - w.px[i]) * k - w.vx[i] * d) * dt;
    w.vy[i] += ((ty - w.py[i]) * k - w.vy[i] * d) * dt;
    w.vz[i] += (-w.pz[i] * k - w.vz[i] * d) * dt;
    w.px[i] += w.vx[i] * dt;
    w.py[i] += w.vy[i] * dt;
    w.pz[i] += w.vz[i] * dt;
    float b = on ? 0.8f + 0.5f * mv.kick : (0.15f + 0.15f * mv.kick) * (0.6f + 0.4f * mv.energy);
    b *= fminf(1.6f, fmaxf(0.3f, 1.f + w.pz[i] * 0.2f));
    splat(w.px[i], w.py[i], mtone(i * 0.012f + mv.mt * 0.05f, b));
  }
}

// ---------- SPIN: the letter as 3D blocks ----------
void drawSpin(float dt) {
  drawStars(dt, mv.playing ? (0.25f + 0.9f * mv.kick) * mv.tempo * mv.speedF * (0.5f + 0.5f * mv.energy) : 0.02f, 0.5f);
  double sf = mv.beatF / musPace() + 0.5;
  int step = (int)floor(sf);
  float u = (float)(sf - step) * 2.f - 1.f;          // -1 .. 1: edge-on, facing you on the beat, edge-on
  int g = seqAt(step);
  if (g < 0) g = findGlyph(0x266A);                  // between words: a note
  if (g < 0) return;
  float th = (u < 0.f ? -1.f : 1.f) * powf(fabsf(u), 1.6f) * 1.5707963f;
  float ct = cosf(th), st = sinf(th), tl = 0.25f * sinf(mv.mt * 0.8f), cl = cosf(tl), sl = sinf(tl);
  float sc = 1.f + 0.3f * fminf(mv.kick, 1.5f);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) mv.u.spin.zb[y][x] = 1e9f;
  int r0, r1;
  glyphRows(g, r0, r1);
  float gx = FONT[g].x0 + (FONT[g].w - 1) * 0.5f, gy = (r0 + r1) * 0.5f;
  for (int r = r0; r <= r1; r++)
    for (int c = FONT[g].x0; c < FONT[g].x0 + FONT[g].w; c++) {
      if (!glyphBit(g, c, r)) continue;
      float X = c - gx, Y = r - gy;
      for (int k = -1; k <= 1; k++) {                 // three layers deep
        float Z = k * 0.75f;
        float x1 = X * ct + Z * st, z1 = -X * st + Z * ct;
        float y2 = Y * cl - z1 * sl, z2 = Y * sl + z1 * cl;
        float p = 16.f / (16.f + z2);
        int ix = (int)lroundf(7.5f + x1 * p * sc), iy = (int)lroundf(7.5f + y2 * p * sc);
        if (ix < 0 || iy < 0 || ix >= W || iy >= H || z2 >= mv.u.spin.zb[iy][ix]) continue;
        float lum = k < 0 ? 0.5f + 0.5f * ct : k == 0 ? 0.25f + 0.35f * fabsf(st) : 0.2f + 0.3f * fabsf(st);
        lum *= fminf(1.2f, fmaxf(0.4f, 1.1f - z2 * 0.04f)) * (0.85f + 0.45f * mv.kick);
        mv.u.spin.zb[iy][ix] = z2;
        outBuf[iy][ix] = mtone(Y * 0.04f + mv.mt * 0.05f, lum);
      }
    }
  if (mv.beatNow) {                                   // the beat: sparks fly off it
    int n = 3 + (int)(5.f * mv.energy);
    for (int i = 0; i < n; i++) {
      float a = frand() * 6.2831853f, v = 5.f + frand() * 6.f;
      musSpark(7.5f + cosf(a) * 2.5f, 7.5f + sinf(a) * 3.5f, cosf(a) * v, sinf(a) * v, 0.5f + frand() * 0.5f, 0, (uint8_t)(128 + i * 8));
    }
  }
}

// ---------- SHAPES: a dot-matrix solid; each word picks its own ----------
float SHP_V[4][12][3];
uint8_t SHP_E[4][30][2], SHP_NV[4], SHP_NE[4];
void shapesInit() {
  const float P = 1.618034f;
  const float V[4][12][3] = {
    { { 1, 1, 1 }, { 1, 1, -1 }, { 1, -1, 1 }, { 1, -1, -1 }, { -1, 1, 1 }, { -1, 1, -1 }, { -1, -1, 1 }, { -1, -1, -1 } },
    { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } },
    { { 1, 1, 1 }, { 1, -1, -1 }, { -1, 1, -1 }, { -1, -1, 1 } },
    { { 0, 1, P }, { 0, 1, -P }, { 0, -1, P }, { 0, -1, -P }, { 1, P, 0 }, { 1, -P, 0 }, { -1, P, 0 }, { -1, -P, 0 },
      { P, 0, 1 }, { P, 0, -1 }, { -P, 0, 1 }, { -P, 0, -1 } },
  };
  const uint8_t NV[4] = { 8, 6, 4, 12 };
  for (int s = 0; s < 4; s++) {
    SHP_NV[s] = NV[s];
    for (int i = 0; i < NV[s]; i++) {                 // all of them 1.75 from the middle
      float l = sqrtf(V[s][i][0] * V[s][i][0] + V[s][i][1] * V[s][i][1] + V[s][i][2] * V[s][i][2]);
      for (int a = 0; a < 3; a++) SHP_V[s][i][a] = V[s][i][a] / l * 1.75f;
    }
    float dmin = 1e9f;                                // the edges: the shortest distances
    for (int i = 0; i < NV[s]; i++)
      for (int j = i + 1; j < NV[s]; j++) {
        float d = 0.f;
        for (int a = 0; a < 3; a++) d += (SHP_V[s][i][a] - SHP_V[s][j][a]) * (SHP_V[s][i][a] - SHP_V[s][j][a]);
        if (d < dmin) dmin = d;
      }
    SHP_NE[s] = 0;
    for (int i = 0; i < NV[s]; i++)
      for (int j = i + 1; j < NV[s]; j++) {
        float d = 0.f;
        for (int a = 0; a < 3; a++) d += (SHP_V[s][i][a] - SHP_V[s][j][a]) * (SHP_V[s][i][a] - SHP_V[s][j][a]);
        if (d < dmin * 1.05f && SHP_NE[s] < 30) { SHP_E[s][SHP_NE[s]][0] = i; SHP_E[s][SHP_NE[s]][1] = j; SHP_NE[s]++; }
      }
  }
}
void drawShapes(float dt, float bright, bool wave) {
  int s = wave && mv.nW ? (int)((mv.wHash[mv.wi] >> 5) & 3) : (mv.beatIdx / 4) & 3;
  float bar = (float)fmod(mv.beatF, 4.0) / 4.f;
  float pop = wave ? fminf(1.f, bar * 14.f) * (1.f - fmaxf(0.f, (bar - 0.95f) * 20.f)) : 1.f;
  if (wave && mv.nW) pop = 1.f;                       // the word decides: no popping between shapes
  float sc = 3.5f * (1.f + 0.22f * fminf(mv.kick, 1.5f)) * (0.15f + 0.85f * pop);
  mv.u.shp.ang += dt * (mv.playing && wave ? mv.bpm / 60.f * 0.785f * mv.speedF * (0.6f + 0.4f * mv.energy + 1.5f * mv.kick) : 0.35f);
  float ax = 0.45f + 0.35f * sinf(mv.mt * 0.31f), ay = mv.u.shp.ang, az = 0.2f * sinf(mv.mt * 0.23f);
  float ca = cosf(ax), sa = sinf(ax), cb = cosf(ay), sb = sinf(ay), cc = cosf(az), scz = sinf(az);
  float vx[12], vy[12], vz[12];
  for (int i = 0; i < SHP_NV[s]; i++) {
    float x = SHP_V[s][i][0], y = SHP_V[s][i][1], z = SHP_V[s][i][2];
    float x1 = x * cb + z * sb, z1 = -x * sb + z * cb;     // turn round y, then x, then z
    float y1 = y * ca - z1 * sa, z2 = y * sa + z1 * ca;
    float x2 = x1 * cc - y1 * scz, y2 = x1 * scz + y1 * cc;
    float p = 7.f / (7.f + z2);
    vx[i] = 7.5f + x2 * p * sc;
    vy[i] = 7.5f + y2 * p * sc;
    vz[i] = z2;
  }
  if (wave && mv.playing) {                           // the beat: a ring of light goes out
    float r = 1.5f + mv.phase * 9.f, a = (1.f - mv.phase) * (1.f - mv.phase) * 0.4f * fminf(1.4f, mv.energy);
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        float d = sqrtf((x - 7.5f) * (x - 7.5f) + (y - 7.5f) * (y - 7.5f)) - r;
        addPx(x, y, mtone(0.6f, expf(-d * d * 2.f) * a * bright));
      }
  }
  for (int e = 0; e < SHP_NE[s]; e++) {
    int i = SHP_E[s][e][0], j = SHP_E[s][e][1];
    float len = sqrtf((vx[j] - vx[i]) * (vx[j] - vx[i]) + (vy[j] - vy[i]) * (vy[j] - vy[i]));
    int n = 2 + (int)(len * 1.3f);
    for (int k = 1; k < n; k++) {
      float f = (float)k / n, z = vz[i] + (vz[j] - vz[i]) * f;
      float lum = (0.25f + 0.75f * clamp01((1.75f - z) / 3.5f)) * 0.5f * bright;
      splat(vx[i] + (vx[j] - vx[i]) * f, vy[i] + (vy[j] - vy[i]) * f, mtone(e * 0.03f + mv.mt * 0.04f, lum));
    }
  }
  for (int i = 0; i < SHP_NV[s]; i++) {
    float lum = (0.4f + 0.6f * clamp01((1.75f - vz[i]) / 3.5f)) * bright * (1.f + 0.6f * mv.kick);
    splat(vx[i], vy[i], cmix(mtone(i * 0.08f, lum), cmul(col(1, 1, 1), lum), 0.35f));
  }
}


// ---------- GENERATOR: new 3D shapes from the song's name, on the beat ----------
// Every bar (every 2 beats when it's loud) a new shape grows: the song's name and the word now seed it (the same song
// always grows the same shapes), the word's length sets its symmetry, the loudness makes it spikier, the song's
// progress more intricate. It morphs into the next one in 3/4 of a beat, pulses and flares on every beat, bursts
// out every 4th shape. 8 kinds: SUPR (superformula), TORUS, KNOT (torus knot), LISA (3D Lissajous), URCHIN, SHELL,
// BLOB, TWIST. Its name (e.g. KNOT 3:5) is on the OLED and the MUSIC STUDIO page.
enum { GT_SPHERE, GT_TUBE, GT_LOOP, GT_LINE };        // a grid closed round and open along, closed both ways, a closed curve, an open one
char musGenName[12] = "";
static float genSf(float a, float m, float n1, float n2, float n3) {   // Gielis' superformula
  float c = fabsf(cosf(m * a * 0.25f)), s = fabsf(sinf(m * a * 0.25f));
  float t = powf(c + 1e-4f, n2) + powf(s + 1e-4f, n3);
  return powf(t, -1.f / n1);
}
static int genGcd(int a, int b) { while (b) { int t = a % b; a = b; b = t; } return a; }
// one shape: GEN_N points (the furthest 1 from the middle), how they join (GT_), its name
static uint8_t genMake(uint32_t seed, int fam, int wlen, float wild, float grow, float (*p)[3], char *name) {
  uint32_t h = seed;
  auto rnd = [&h](int n) { h = hash32(h + 0x6D2B79F5u); return (int)(h % (uint32_t)n); };
  auto rf = [&h]() { h = hash32(h + 0x6D2B79F5u); return (h & 0xFFFF) / 65536.f; };
  const float GPI = 3.1415927f, GPI2 = 6.2831853f;
  int sym = 2 + (wlen + rnd(3)) % 5;                  // the word's length: the symmetry (2-6)
  uint8_t topo = GT_SPHERE;                           // grids: u round (th), v from pole to pole (ph); curves: i along
  switch (fam) {
    case 0: {                                         // SUPR: a superformula solid, spikier when loud
      float m1 = sym + (grow > 0.6f ? 1.f : 0.f), m2 = 1 + rnd(4);
      float n1 = 0.3f + (1.f - wild) * 1.1f + rf() * 0.4f, n2 = 0.5f + rf() * 1.5f, n3 = 0.5f + rf() * 1.5f;
      for (int u = 0; u < GEN_U; u++) {
        float th = u * GPI2 / GEN_U - GPI, r1 = genSf(th, m1, n1, n2, n3);
        for (int v = 0; v < GEN_V; v++) {
          float ph = ((v + 0.5f) / GEN_V - 0.5f) * GPI, r2 = genSf(ph, m2, n1, n2, n3);
          float *q = p[u * GEN_V + v];
          q[0] = r1 * cosf(th) * r2 * cosf(ph); q[1] = r1 * sinf(th) * r2 * cosf(ph); q[2] = r2 * sinf(ph);
        }
      }
      snprintf(name, 12, "SUPR %d/%d", (int)m1, (int)m2);
      break;
    }
    case 1: {                                         // TORUS: a ring with ripples, twisted
      topo = GT_TUBE;
      float rip = 0.15f + 0.35f * wild, tw = (float)rnd(3), lift = 0.6f * grow * (rf() - 0.5f);
      for (int u = 0; u < GEN_U; u++)
        for (int v = 0; v < GEN_V; v++) {
          float th = u * GPI2 / GEN_U, ps = v * GPI2 / GEN_V + tw * th;
          float r = 0.42f * (1.f + rip * sinf(sym * th));
          float *q = p[u * GEN_V + v];
          q[0] = (1.f + r * cosf(ps)) * cosf(th); q[1] = (1.f + r * cosf(ps)) * sinf(th); q[2] = r * sinf(ps) + lift * sinf(sym * th);
        }
      snprintf(name, 12, "TORUS %d", sym);
      break;
    }
    case 2: {                                         // KNOT: a (p,q) torus knot
      topo = GT_LOOP;
      int a = 2 + rnd(3), b = 3 + 2 * rnd(3) + (grow > 0.5f ? 2 : 0);
      while (genGcd(a, b) != 1) b++;
      float dz = 0.6f + 0.8f * wild;
      for (int i = 0; i < GEN_N; i++) {
        float t = i * GPI2 / GEN_N, r = 2.f + cosf(b * t);
        p[i][0] = r * cosf(a * t); p[i][1] = r * sinf(a * t); p[i][2] = -dz * sinf(b * t);
      }
      snprintf(name, 12, "KNOT %d:%d", a, b);
      break;
    }
    case 3: {                                         // LISA: a 3D Lissajous figure
      topo = GT_LOOP;
      int a = 1 + rnd(4), b = 1 + rnd(5), c = 1 + (sym + rnd(4)) % 5;
      if (a == b && b == c) c = c % 5 + 1;
      float d1 = rf() * GPI, d2 = rf() * GPI;
      for (int i = 0; i < GEN_N; i++) {
        float t = i * GPI2 / GEN_N;
        p[i][0] = sinf(a * t + d1); p[i][1] = sinf(b * t); p[i][2] = sinf(c * t + d2);
      }
      snprintf(name, 12, "LISA %d%d%d", a, b, c);
      break;
    }
    case 4: {                                         // URCHIN: a ball with spikes, longer when loud
      int n = 1 + rnd(3);
      float sp = 0.45f + 0.6f * wild, sh = 2.f + rnd(3);
      for (int u = 0; u < GEN_U; u++)
        for (int v = 0; v < GEN_V; v++) {
          float th = u * GPI2 / GEN_U, ph = ((v + 0.5f) / GEN_V - 0.5f) * GPI;
          float r = 0.6f + sp * powf(fabsf(sinf(sym * th * 0.5f) * cosf(n * ph)), sh);
          float *q = p[u * GEN_V + v];
          q[0] = r * cosf(th) * cosf(ph); q[1] = r * sinf(th) * cosf(ph); q[2] = r * sinf(ph);
        }
      snprintf(name, 12, "URCHIN %d", sym);
      break;
    }
    case 5: {                                         // SHELL: a conical spiral, growing out
      topo = GT_LINE;
      float turns = 2.f + rnd(3) + grow * 2.f, hz = 0.8f + rf() * 1.2f;
      for (int i = 0; i < GEN_N; i++) {
        float f = (float)i / (GEN_N - 1), t = f * turns * GPI2, r = (0.35f + 0.65f * f) * (1.f + 0.12f * sinf(sym * t));
        p[i][0] = r * cosf(t); p[i][1] = r * sinf(t); p[i][2] = hz * (f - 0.5f) * (1.f + wild) + 0.3f * sinf(sym * t);
      }
      snprintf(name, 12, "SHELL %d", (int)turns);
      break;
    }
    case 6: {                                         // BLOB: a ball with standing waves on it
      int l = 1 + rnd(4);
      float amp = 0.25f + 0.4f * wild, d = rf() * GPI2;
      for (int u = 0; u < GEN_U; u++)
        for (int v = 0; v < GEN_V; v++) {
          float th = u * GPI2 / GEN_U, ph = ((v + 0.5f) / GEN_V - 0.5f) * GPI;
          float r = 1.f + amp * cosf(l * ph * 2.f) * cosf(sym * th + d);
          float *q = p[u * GEN_V + v];
          q[0] = r * cosf(th) * cosf(ph); q[1] = r * sinf(th) * cosf(ph); q[2] = r * sinf(ph);
        }
      snprintf(name, 12, "BLOB %d/%d", l, sym);
      break;
    }
    default: {                                        // TWIST: a twisted prism (a star when loud), tapering
      int n = 3 + (sym + 1) % 4;
      bool star = wild > 0.55f;
      float tw = (0.5f + rf() * 1.5f) * GPI * (rnd(2) ? 1.f : -1.f), tap = 0.5f * grow;
      for (int u = 0; u < GEN_U; u++)
        for (int v = 0; v < GEN_V; v++) {
          float th = u * GPI2 / GEN_U, z = (float)v / (GEN_V - 1) * 2.f - 1.f;
          float seg = GPI2 / n, a = fmodf(th, seg) - seg * 0.5f, r = cosf(seg * 0.5f) / cosf(a);
          if (star && (u & 1)) r *= 0.5f;
          r *= 1.f - tap * z;
          float t2 = th + tw * z * 0.5f;
          float *q = p[u * GEN_V + v];
          q[0] = r * cosf(t2); q[1] = r * sinf(t2); q[2] = z * 1.1f;
        }
      snprintf(name, 12, "TWIST %d", n);
      break;
    }
  }
  float mx = 1e-4f, c[3] = { 0, 0, 0 };
  for (int i = 0; i < GEN_N; i++) for (int k = 0; k < 3; k++) c[k] += p[i][k] / GEN_N;   // in the middle
  for (int i = 0; i < GEN_N; i++) {
    float d = 0.f;
    for (int k = 0; k < 3; k++) { p[i][k] -= c[k]; d += p[i][k] * p[i][k]; }
    if (d > mx) mx = d;
  }
  float k = 1.f / sqrtf(mx);
  for (int i = 0; i < GEN_N; i++) for (int j = 0; j < 3; j++) p[i][j] *= k;
  return topo;
}
// the lines of a shape: style 1 the rings, 2 the lines along (both is too much on 16 x 16); curves: their line
static void genLines(uint8_t topo, uint8_t style, const float *px, const float *py, const float *pz, float lum, float hue) {
  auto line = [&](int i, int j) {
    float dx = px[j] - px[i], dy = py[j] - py[i], len = sqrtf(dx * dx + dy * dy);
    if (len < 1.f) return;
    float fz = clamp01((1.f - (pz[i] + pz[j]) * 0.5f) * 0.5f), l = lum * (0.04f + 0.96f * fz * fz * sqrtf(fz));   // the back: dark
    if (l < 0.01f) return;
    int n = 1 + (int)(len * 0.8f);
    Col c = mtone(hue + i * 0.006f, l);
    for (int s = 1; s < n; s++) { float f = (float)s / n; splat(px[i] + dx * f, py[i] + dy * f, c); }
  };
  if (topo == GT_LOOP || topo == GT_LINE) {
    for (int i = 0; i < GEN_N - 1; i++) line(i, i + 1);
    if (topo == GT_LOOP) line(GEN_N - 1, 0);
    return;
  }
  if (style & 1)
    for (int u = 0; u < GEN_U; u++) for (int v = 0; v < GEN_V; v++) line(u * GEN_V + v, ((u + 1) % GEN_U) * GEN_V + v);
  if (style & 2)
    for (int u = 0; u < GEN_U; u++) {
      for (int v = 0; v < GEN_V - 1; v++) line(u * GEN_V + v, u * GEN_V + v + 1);
      if (topo == GT_TUBE) line(u * GEN_V + GEN_V - 1, u * GEN_V);
    }
}
void drawGen(float dt, bool idle) {
  auto &G = mv.u.gen;
  float bpg = idle ? 1.f : (mv.energy > 1.35f ? 2.f : 4.f);   // beats a shape
  double bf = idle ? mv.mt * 0.12 : mv.beatF;          // no song: a slow clock
  int32_t g = (int32_t)floor(bf / bpg);
  float wild = clamp01((mv.energy - 0.4f) / 1.4f), grow = idle ? 0.3f : mv.prog;
  if (g != G.gen) {
    bool first = G.gen == INT32_MIN;
    for (int i = 0; i < GEN_N; i++)                   // from where it is now (also in the middle of a morph)
      for (int k = 0; k < 3; k++) G.a[i][k] += (G.b[i][k] - G.a[i][k]) * G.morph;
    if (G.morph > 0.5f) { G.topoA = G.topoB; G.styleA = G.styleB; }
    uint32_t seed = hash32(mv.songHash ^ ((uint32_t)g * 2654435761u)) ^ (mv.nW && !idle ? mv.wHash[mv.wi] : 0u);
    G.fam = (uint8_t)((G.fam + 1 + seed % 7u) % 8u);  // never the same kind twice in a row
    G.topoB = genMake(seed, G.fam, mv.nW ? mv.wLen[mv.wi] : 5, wild, grow, G.b, musGenName);
    G.styleB = (uint8_t)(1 + (seed >> 9) % 2u);
    G.axT = 0.25f + ((seed >> 13) & 255) / 255.f * 0.9f;
    if (first) { memcpy(G.a, G.b, sizeof(G.a)); G.topoA = G.topoB; G.styleA = G.styleB; G.ax = G.axT; }
    G.gen = g;
    G.morph = first ? 1.f : 0.f;
    if (!idle && !first) musBurst(7.5f, 7.5f, 3 + (int)(4.f * mv.energy) + ((g & 3) == 0 ? 6 : 0), (g & 3) == 0 ? 7.f : 4.f, 0.5f, 0);
  }
  float into = (float)(bf - (double)g * bpg);         // beats into this shape
  float mt = clamp01(into / (idle ? 0.6f : 0.75f));
  if (G.morph < 1.f) G.morph = mt * mt * (3.f - 2.f * mt);
  float kick = idle ? 0.f : fminf(mv.kick, 1.5f);
  float burst = !idle && (g & 3) == 0 ? expf(-into * 2.5f) * 0.45f * fminf(mv.energy, 1.5f) : 0.f;   // every 4th: out
  G.ay += dt * (idle ? 0.35f : 0.4f + mv.bpm / 60.f * 0.5f * mv.speedF * (0.5f + 0.4f * mv.energy + 1.4f * kick));
  G.ax += (G.axT - G.ax) * fminf(1.f, dt * 1.5f);
  float az = 0.3f * sinf(mv.mt * 0.27f);
  float ca = cosf(G.ax), sa = sinf(G.ax), cb = cosf(G.ay), sb = sinf(G.ay), cc = cosf(az), scz = sinf(az);
  float sc = 6.1f * (1.f + 0.17f * kick) * (1.f + burst);
  float px[GEN_N], py[GEN_N], pz[GEN_N];
  for (int i = 0; i < GEN_N; i++) {
    float b = 1.f + 0.09f * kick * sinf(i * 1.7f + mv.mt * 4.f);   // it breathes on the beat
    float x = (G.a[i][0] + (G.b[i][0] - G.a[i][0]) * G.morph) * b;
    float y = (G.a[i][1] + (G.b[i][1] - G.a[i][1]) * G.morph) * b;
    float z = (G.a[i][2] + (G.b[i][2] - G.a[i][2]) * G.morph) * b;
    float x1 = x * cb + z * sb, z1 = -x * sb + z * cb;     // turn round y, then x, then z
    float y1 = y * ca - z1 * sa, z2 = y * sa + z1 * ca;
    float x2 = x1 * cc - y1 * scz, y2 = x1 * scz + y1 * cc;
    float pp = 3.6f / (3.6f + z2);
    px[i] = 7.5f + x2 * pp * sc;
    py[i] = 7.5f + y2 * pp * sc;
    pz[i] = z2;
  }
  float br = idle ? 0.45f : 1.f, hue = G.gen * 0.13f + mv.mt * 0.02f;
  bool b2 = G.morph > 0.5f;
  uint8_t tp = b2 ? G.topoB : G.topoA;
  genLines(tp, b2 ? G.styleB : G.styleA, px, py, pz, (tp >= GT_LOOP ? 0.55f : 0.3f) * br, hue);
  for (int i = 0; i < GEN_N; i++) {
    float fz = clamp01((1.f - pz[i]) * 0.5f), l = (0.05f + 0.95f * fz * fz * sqrtf(fz)) * br * (0.8f + 0.7f * kick);
    Col c = mtone(hue + i * 0.007f, l);
    splat(px[i], py[i], cmix(c, cmul(col(1, 1, 1), l), 0.4f * fminf(kick, 1.f)));
  }
}

// ---------- TUNNEL: the letters fly at you (squares or rings: the word decides) ----------
void drawTunnel(float dt) {
  bool round = mv.nW && (mv.wHash[mv.wi] & 1);
  int n = 3 + (mv.energy > 1.1f) + (mv.energy > 1.5f);
  for (int k = 0; k < n; k++) {                       // one flies out every beat
    float age = mv.phase + k, r = 0.6f + age * age * 1.3f, a = clamp01(1.f - age / (n - 0.5f)) * 0.5f * fminf(1.4f, 0.5f + 0.5f * mv.energy);
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        float dx = x - 7.5f, dy = y - 7.5f;
        float d = round ? sqrtf(dx * dx + dy * dy) * 0.85f : fmaxf(fabsf(dx), fabsf(dy));
        float w = clamp01(1.f - fabsf(d - r) * 1.4f) * a;
        if (w > 0.f) addPx(x, y, mtone(k * 0.12f - mv.beatIdx * 0.12f, w));
      }
  }
  int g = mv.letter;
  if (g < 0) return;
  int r0, r1;
  glyphRows(g, r0, r1);
  float gx = FONT[g].x0 + FONT[g].w * 0.5f, gy = (r0 + r1 + 1) * 0.5f, lp = mv.lp;
  float s = 0.15f + 1.55f * powf(lp, 0.8f);           // from far away to past you
  float a = clamp01(lp / 0.12f) * (1.f - clamp01((lp - 0.7f) / 0.3f)) * (0.95f + 0.4f * mv.kick);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      int hit = 0;
      for (int sy = 0; sy < 2; sy++)                  // 2 x 2 samples a pixel: smooth edges
        for (int sx = 0; sx < 2; sx++) {
          float fx = (x - 7.75f + sx * 0.5f) / s + gx, fy = (y - 7.75f + sy * 0.5f) / s + gy;
          if (glyphBit(g, (int)floorf(fx), (int)floorf(fy))) hit++;
        }
      if (hit) {
        Col c = mtone(0.5f + y * 0.02f, a * hit * 0.25f);
        Col o = outBuf[y][x];
        outBuf[y][x] = col(fmaxf(o.r, c.r), fmaxf(o.g, c.g), fmaxf(o.b, c.b));
      }
    }
}

// ---------- MARQUEE: the whole name scrolls by, the letters hop on the beat ----------
void drawMarquee(float dt) {
  drawStars(dt, 0.12f * mv.tempo * mv.speedF, 0.22f);
  if (mv.nSeq <= 0) return;
  float span = mv.mqW + 16.f;
  mv.u.mq.x += dt * mv.speedF * mv.bpm / 60.f * 4.5f * (mv.playing ? 1.f : 0.2f);   // 4.5 pixels a beat
  while (mv.u.mq.x > span) mv.u.mq.x -= span;
  float pen = 16.f - mv.u.mq.x;
  for (int i = 0; i < mv.nSeq && pen < W; i++) {
    int g = mv.seq[i];
    if (g < 0) {                                      // between words: a dot that pulses
      if (pen > -6.f) splat(pen + 2.f, 8.5f, mtone(0.5f, 0.35f + 0.65f * mv.kick));
      pen += 6.f;
      continue;
    }
    if (pen + FONT[g].w >= 0.f) {
      int hop = ((i + mv.beatIdx) & 1) ? 0 : -(int)lroundf(2.6f * fminf(mv.kick, 1.f) * fminf(1.3f, mv.energy));
      glyphDraw(g, pen, -1 + hop, mtone(i * 0.07f + mv.mt * 0.05f, 0.85f + 0.35f * mv.kick), 1.f);
    }
    pen += FONT[g].w + 1.f;
  }
  for (int x = 0; x < W; x++) {                       // a floor that pumps on the beat
    float b = (0.12f + 0.45f * fminf(mv.kick, 1.5f) * mv.energy) * (0.6f + 0.4f * sinf(x * 0.8f + mv.mb * 3.f));
    addPx(x, 15, mtone(x * 0.03f, b));
  }
}

// ---------- FIREWORKS: a rocket every beat; every other one bursts into the next letter ----------
void fwBoom() {
  auto &f = mv.u.fw;
  f.on = false;
  float e = fminf(mv.energy, 1.6f);
  if (f.g >= 0) {
    int8_t xs[56], ys[56];
    int n = letterPixels(f.g, xs, ys, 56);
    uint8_t h0 = (uint8_t)(frand() * 255.f);
    for (int i = 0; i < n; i++)
      musSpark(xs[i], ys[i], (xs[i] - 7.5f) * 0.1f, (ys[i] - 7.5f) * 0.1f, 1.1f + 0.5f * e, 2, (uint8_t)(h0 + i * 2));
    musBurst(f.x, f.y, 4 + (int)(6.f * e), 7.f, 0.6f, 0);
  } else
    musBurst(f.x, f.y, 12 + (int)(14.f * e), 6.f + 3.f * e, 1.1f, 1);
}
// a rocket that bursts on the next beat, T seconds from now
void fwLaunch(float T) {
  auto &f = mv.u.fw;
  float tgt = 5.f + frand() * 3.f, g = 10.f;
  f.x = 3.5f + frand() * 8.f;
  f.y = 15.5f;
  f.vy = (tgt - 15.5f - 0.5f * g * T * T) / T;
  f.on = true;
  f.started = true;
  int nb = mv.beatIdx + 1;
  f.g = (nb & 1) ? -1 : (int16_t)seqAt(nb / 2);
}
void drawFireworks(float dt) {
  auto &f = mv.u.fw;
  float beat = 60.f / mv.bpm;
  if (mv.beatNow) {
    if (f.on) fwBoom();
    fwLaunch(beat);
  } else if (!f.started && mv.playing) {              // just started: the first one goes up right away
    float T = (1.f - mv.phase) * beat;
    fwLaunch(T < 0.3f ? T + beat : T);
    if (T < 0.3f) f.g = -1;
  }
  if (f.on) {
    f.vy += 10.f * dt;
    f.y += f.vy * dt;
    if (f.vy > 2.f) fwBoom();
    else {
      splat(f.x, f.y, cmix(mtone(0.1f, 1.f), col(1, 1, 1), 0.6f));
      if (frand() < dt * 45.f) musSpark(f.x + (frand() - 0.5f) * 0.4f, f.y + 0.6f, (frand() - 0.5f) * 0.8f, 1.f, 0.35f, 1, 20);
    }
  }
  for (int x = 0; x < W; x++)                         // the town below
    addPx(x, 15, mtone(0.7f + x * 0.01f, 0.05f + 0.06f * (hash32(x * 7 + 3) & 1)));
}

// ---------- EQUALIZER: bass, snare, hi-hat; the letter shapes it ----------
void drawEq(float dt) {
  auto &q = mv.u.eq;
  float prof[8] = { 0 };
  int g = mv.letter;
  if (g >= 0) {                                       // the letter's shape over the bars: its pixels in each column
    int r0, r1;
    glyphRows(g, r0, r1);
    float px;
    int yo;
    glyphMid(g, px, yo);
    glyphDraw(g, px, yo, mtone(0.5f, 0.13f), 1.f);    // and the letter itself, faint, behind them
    for (int b = 0; b < 8; b++) {
      int c = FONT[g].x0 + b * FONT[g].w / 8, cnt = 0;
      for (int r = r0; r <= r1; r++) cnt += glyphBit(g, c, r);
      prof[b] = (float)cnt / (r1 - r0 + 1);
    }
  }
  float ph2 = (float)fmod(mv.beatF * 2.0, 1.0), ph4 = (float)fmod(mv.beatF * 4.0, 1.0);
  float kick = fminf(mv.kick, 1.4f), snare = expf(-mv.phase * 6.f) * ((mv.beatIdx & 1) ? 1.f : 0.25f);
  float hat = expf(-ph2 * 10.f), hat16 = expf(-ph4 * 14.f);
  for (int b = 0; b < 8; b++) {
    float w = b < 3 ? kick * (1.f - b * 0.15f) + 0.2f * hat : b < 6 ? snare * 0.9f + kick * 0.3f + 0.15f * hat : hat * 0.7f + hat16 * 0.4f;
    float rnd = 0.55f + 0.45f * (hash32(mv.beatIdx * 8 + b + mv.wi * 131) & 255) / 255.f;
    float lvl = mv.playing ? w * rnd * mv.energy * 0.8f + prof[b] * 0.4f : prof[b] * 0.25f;
    float h = clamp01(lvl) * 15.f;
    q.h[b] = h > q.h[b] ? h : fmaxf(h, q.h[b] - dt * 30.f);
    if (q.h[b] >= q.pk[b]) { q.pk[b] = q.h[b]; q.pv[b] = 0.f; }
    else { q.pv[b] += dt * 25.f; q.pk[b] = fmaxf(0.f, q.pk[b] - q.pv[b] * dt); }
    for (int r = 0; r < 16; r++) {                    // r from the bottom
      float lit = clamp01(q.h[b] - r);
      if (lit <= 0.f) break;
      Col c = mtone(0.05f * r + b * 0.03f, (0.3f + 0.7f * r / 15.f) * lit);
      addPx(2 * b, 15 - r, c);
      addPx(2 * b + 1, 15 - r, c);
    }
    int pr = 15 - (int)q.pk[b];
    if (q.pk[b] > 0.5f) { Col c = cmix(mtone(0.3f, 0.9f), col(0.9f, 0.9f, 0.9f), 0.5f); setPx(2 * b, pr, c); setPx(2 * b + 1, pr, c); }
  }
}

// ---------- KALEIDO: a kaleidoscope of the letter; the length of the word sets its mirrors ----------
void drawKaleido(float dt) {
  int g = mv.letter, n = 3 + (mv.nW ? mv.wLen[mv.wi] % 4 : 0);
  float seg = 6.2831853f / n, rot = mv.mb * 0.25f, zoom = 1.f + 0.35f * fminf(mv.kick, 1.4f) * fminf(mv.energy, 1.3f);
  float gx = 0.f, gy = 0.f;
  if (g >= 0) { int r0, r1; glyphRows(g, r0, r1); gx = FONT[g].x0 + FONT[g].w * 0.5f; gy = (r0 + r1 + 1) * 0.5f; }
  float slide = 2.5f * sinf(mv.mb * 0.5f);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      float dx = x - 7.5f, dy = y - 7.5f, r = sqrtf(dx * dx + dy * dy), a = atan2f(dy, dx) - rot;
      a = fmodf(a, seg);
      if (a < 0.f) a += seg;
      if (a > seg * 0.5f) a = seg - a;                // the mirror
      float u = r * cosf(a) / zoom, v = r * sinf(a) / zoom;
      bool hit = g >= 0 && glyphBit(g, (int)floorf(gx - 3.f + u * 0.8f + slide), (int)floorf(gy - 4.f + v * 1.6f));
      float bg = (0.1f + 0.1f * sinf(r * 1.3f - mv.mb * 3.1416f)) * (0.6f + 0.5f * mv.energy);
      outBuf[y][x] = mtone(r * 0.04f + a * 0.6f + mv.mt * 0.05f, hit ? 0.75f + 0.45f * mv.kick : bg);
    }
  addPx(7, 7, mtone(0.f, 0.5f * mv.kick)); addPx(8, 8, mtone(0.f, 0.5f * mv.kick));
  addPx(7, 8, mtone(0.f, 0.5f * mv.kick)); addPx(8, 7, mtone(0.f, 0.5f * mv.kick));
}

// ---------- GALAXY: as many arms as the word has letters; it winds up as the song goes on ----------
void drawGalaxy(float dt) {
  int arms = mv.nW ? mv.wLen[mv.wi] : 3;
  if (arms < 2) arms = 2;
  if (arms > 6) arms = 6;
  float twist = 1.2f + 2.4f * mv.prog, rot = mv.mb * 0.5f, e = fminf(mv.energy, 1.6f);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      float dx = x - 7.5f, dy = y - 7.5f, r = sqrtf(dx * dx + dy * dy) + 0.01f, a = atan2f(dy, dx);
      float ph = arms * (a - rot) + twist * 2.2f * logf(1.f + r);
      float s = 0.5f + 0.5f * cosf(ph);
      float arm = s * s * s * expf(-r * 0.17f) * (0.45f + 0.35f * e);
      float core = expf(-r * r * 0.22f) * (0.5f + 0.7f * fminf(mv.kick, 1.4f));
      outBuf[y][x] = mtone(0.55f - r * 0.05f + a * 0.03f, arm + core);
    }
  for (int i = 0; i < 20; i++) {                      // stars going round: faster inside
    mv.sy[i] += dt * mv.sz[i] * mv.tempo * mv.speedF / sqrtf(mv.sx[i]);
    float tw = 0.25f + 0.25f * sinf(mv.mt * 3.f + i) + 0.4f * fminf(mv.kick, 1.f);
    splat(7.5f + cosf(mv.sy[i]) * mv.sx[i], 7.5f + sinf(mv.sy[i]) * mv.sx[i] * 0.9f, mtone(i * 0.05f, tw));
  }
  if (mv.letter >= 0 && mv.playing) {                 // the letter flashes up in the middle on the beat
    float px;
    int yo;
    glyphMid(mv.letter, px, yo);
    glyphDraw(mv.letter, px, yo, cmix(mtone(0.2f, 1.f), col(1, 1, 1), 0.4f), clamp01(mv.kick * 0.8f));
  }
}

// ---------- WAVES: Lissajous figures; the letters set their frequencies ----------
void drawWaves(float dt) {
  auto &w = mv.u.wav;
  int g0 = mv.letter, g1 = seqAt(mv.step + 1);
  float ta = 1.f + (g0 >= 0 ? FONT[g0].cp % 4 : 0), tb = 1.f + (g1 >= 0 ? FONT[g1].cp % 5 : 1);
  if (ta == tb) tb += 1.f;
  if (w.a == 0.f) { w.a = ta; w.b = tb; }
  float k = fminf(1.f, dt * 3.f);                     // morph from one figure to the next
  w.a += (ta - w.a) * k;
  w.b += (tb - w.b) * k;
  float amp = 5.f + 1.6f * fminf(mv.kick, 1.4f) * fminf(mv.energy, 1.4f), d = mv.mb * 0.4f, hd = (float)fmod(mv.mb * 0.5, 1.0);
  const int N = 150;
  for (int pass = 0; pass < (mv.energy > 1.f ? 2 : 1); pass++)
    for (int i = 0; i < N; i++) {
      float s = i * 6.2831853f / N, x = amp * sinf(w.a * s + d), y = amp * sinf(w.b * s);
      if (pass) { float t = x; x = y * 0.8f; y = t * 0.8f; }   // its mirror, smaller, when it gets wild
      float dist = fmodf((float)i / N - hd + 1.f, 1.f), b = (0.2f + 0.9f * powf(1.f - dist, 3.f)) * (pass ? 0.3f : 0.55f);
      splat(7.5f + x, 7.5f + y, mtone((float)i / N + mv.mt * 0.05f, b * (0.7f + 0.3f * mv.energy)));
    }
}

// ---------- SLOT: the word rolls in like a slot machine, two letters a beat ----------
void drawSlot(float dt) {
  auto &s = mv.u.slot;
  int pb = musPace();
  double sf = mv.beatF / pb;
  int st = (int)floor(sf);
  float tau = mv.playing ? (float)(sf - st) * pb * 60.f / mv.bpm : 9.f;   // seconds into this pair
  if (st != s.stepWas) { s.stepWas = st; s.won = false; }
  int note = findGlyph(0x266A);
  bool landed = true;
  for (int k = 0; k < 2; k++) {
    int g = seqAt(st * 2 + k);
    if (g < 0) g = note;
    float land = (0.12f + 0.16f * k) / mv.tempo / mv.speedF;
    if (tau < land) {                                 // the reel spins: letters rush down
      landed = false;
      float off = tau * 80.f;
      int idx = (int)(off / 14.f);
      float y = fmodf(off, 14.f);
      for (int j = 0; j < 2; j++) {
        int gg = seqAt(st * 7 + k * 3 + idx + j * 5);
        if (gg < 0) continue;
        float px = (float)(8 * k + (8 - FONT[gg].w) / 2);
        glyphDraw(gg, px, (int)y - 14 * j - 1, mtone(0.3f + j * 0.2f, 0.35f), 1.f);
      }
    } else if (g >= 0) {
      float d = tau - land;
      int yo = -1 + (int)lroundf(3.f * expf(-d * 12.f) * cosf(d * 26.f));   // thunk: it bumps and settles
      float px = (float)(8 * k + (8 - FONT[g].w) / 2);
      glyphDraw(g, px, yo, mtone(k * 0.35f + st * 0.13f, 0.85f + 0.6f * expf(-d * 8.f)), 1.f);
    }
  }
  if (landed && !s.won && mv.playing) {               // the word is complete: jackpot
    s.won = true;
    if (seqAt(st * 2 + 1) < 0 || seqAt(st * 2 + 2) < 0) musBurst(7.5f, 7.f, 10 + (int)(10.f * mv.energy), 7.f, 0.8f, 1);
  }
  for (int x = 1; x < 15; x++) {                      // the lights round the window
    float b = ((x + mv.beatIdx) % 3 == 0) ? 0.25f + 0.5f * fminf(mv.kick, 1.f) : 0.05f;
    addPx(x, 1, mtone(0.1f, b));
    addPx(15 - x, 14, mtone(0.1f, b));
  }
}

// ---------- FIRE TEXT: the letter burns ----------
void drawFireText(float dt) {
  auto &f = mv.u.fire;
  int g = mv.letter, r0 = 0, r1 = 0, ox = 0, oy = 0;
  if (g >= 0) { glyphRows(g, r0, r1); ox = 8 - (FONT[g].x0 + FONT[g].w / 2); oy = 9 - (r0 + (r1 - r0 + 1) / 2); }
  f.acc += dt * 30.f * (0.6f + 0.4f * mv.speedF);
  if (f.acc > 4.f) f.acc = 4.f;
  float e = fminf(mv.energy, 1.8f);
  while (f.acc >= 1.f) {
    f.acc -= 1.f;
    for (int x = 0; x < W; x++)                       // low flames flicker below
      for (int r = H; r < H + 2; r++) f.heat[r][x] = frand() < 0.3f ? frand() * (0.3f + 0.35f * e) * (mv.playing ? 1.f : 0.5f) : 0.f;
    if (g >= 0)                                       // the letter burns, harder on the beat
      for (int r = r0; r <= r1; r++)
        for (int c = FONT[g].x0; c < FONT[g].x0 + FONT[g].w; c++) {
          int x = c + ox, y = r + oy;
          if (glyphBit(g, c, r) && x >= 0 && x < W && y >= 0 && y < H)
            f.heat[y][x] = fmaxf(f.heat[y][x], (0.7f + 0.5f * fminf(mv.kick, 1.5f) * e) * (0.75f + 0.25f * frand()));
        }
    float cool = 0.03f * (1.35f - 0.3f * e);
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        float l = f.heat[y + 1][x > 0 ? x - 1 : x], m = f.heat[y + 1][x], rr = f.heat[y + 1][x < W - 1 ? x + 1 : x];
        float v = (l + m + rr + f.heat[y + 2][x]) * 0.25f - cool * (0.5f + frand());
        f.heat[y][x] = v > 0.f ? v : 0.f;
      }
  }
  int fp = cfg.mpal == 0 ? 1 : mv.pal;                // the song's own colours: real fire
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      float h = f.heat[y][x];
      outBuf[y][x] = h > 0.03f ? cmul(palRamp(fp, clamp01(h * 1.15f)), clamp01(h * 2.f)) : col(0, 0, 0);
    }
  if (g >= 0) {                                       // the letter on top, white hot
    float px;
    int yo;
    glyphMid(g, px, yo);
    glyphDraw(g, px, yo + 1, cmix(palRamp(fp, 1.f), col(1, 1, 1), 0.35f), 0.55f + 0.3f * fminf(mv.kick, 1.f));
  }
}

// ---------- LIFE: the Game of Life, seeded with the letters ----------
void drawLife(float dt) {
  auto &l = mv.u.life;
  if (mv.step != l.seedStep) {                        // a new letter: into the world it goes
    l.seedStep = mv.step;
    if (mv.letter >= 0) {
      int8_t xs[80], ys[80];
      int n = letterPixels(mv.letter, xs, ys, 80);
      for (int i = 0; i < n; i++)
        if ((uint8_t)xs[i] < W && (uint8_t)ys[i] < H) { l.c[ys[i]][xs[i]] = 1; l.age[ys[i]][xs[i]] = 0; }
    } else
      for (int i = 0; i < 10 + (int)(14.f * mv.energy); i++) { int x = (int)(frand() * W) & 15, y = (int)(frand() * H) & 15; l.c[y][x] = 1; l.age[y][x] = 0; }
  }
  l.acc += dt * mv.bpm / 60.f * 2.f * mv.speedF * (mv.playing ? 1.f : 0.f);   // two generations a beat
  if (l.acc > 3.f) l.acc = 3.f;
  while (l.acc >= 1.f) {
    l.acc -= 1.f;
    uint8_t nb[H][W];
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        int n = 0;
        for (int dy = -1; dy <= 1; dy++)
          for (int dx = -1; dx <= 1; dx++) if (dx || dy) n += l.c[(y + dy) & 15][(x + dx) & 15];
        nb[y][x] = (uint8_t)n;
      }
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        bool live = l.c[y][x] ? (nb[y][x] == 2 || nb[y][x] == 3) : nb[y][x] == 3;
        if (l.c[y][x] && !live) l.fade[y][x] = 255;
        if (live) { if (!l.c[y][x]) l.age[y][x] = 0; else if (l.age[y][x] < 255) l.age[y][x]++; }
        l.c[y][x] = live;
      }
  }
  int dec = (int)(dt * 500.f) + 1;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      if (l.c[y][x]) {
        float b = (0.5f + 0.4f * fminf(mv.kick, 1.3f)) * (l.age[y][x] < 2 ? 1.4f : 1.f);
        outBuf[y][x] = mtone(l.age[y][x] * 0.03f + 0.1f, b);
      } else if (l.fade[y][x]) {
        outBuf[y][x] = mtone(0.6f, l.fade[y][x] / 255.f * 0.28f);
        l.fade[y][x] = (uint8_t)(l.fade[y][x] > dec ? l.fade[y][x] - dec : 0);
      }
    }
}

// ---------- RADAR: a sweep a bar; the letter shows up as blips ----------
void drawRadar(float dt) {
  auto &r = mv.u.radar;
  float ang = (float)fmod(mv.beatF / 4.0, 1.0) * 6.2831853f, prev = r.ang;
  r.ang = ang;
  float swept = ang - prev;
  if (swept < 0.f) swept += 6.2831853f;
  if (swept > 1.5f) swept = 0.f;                      // a jump (a new song, a seek): nothing swept
  int g = seqAt(mv.beatIdx / 4);                      // one letter a bar: the sweep shows it all
  if (g >= 0 && swept > 0.f) {
    int8_t xs[80], ys[80];
    int n = letterPixels(g, xs, ys, 80);
    for (int i = 0; i < n; i++) {
      float a = atan2f(xs[i] - 7.5f, -(ys[i] - 7.5f));    // from the top, clockwise
      if (a < 0.f) a += 6.2831853f;
      float d = ang - a;
      if (d < 0.f) d += 6.2831853f;
      if (d <= swept && (uint8_t)xs[i] < W && (uint8_t)ys[i] < H) r.blip[ys[i]][xs[i]] = 255;
    }
  }
  if (mv.beatNow && frand() < 0.3f * mv.energy) r.blip[(int)(frand() * 14) + 1][(int)(frand() * 14) + 1] = 200;   // a contact
  int dec = (int)(dt * 150.f) + 1;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      float dx = x - 7.5f, dy = y - 7.5f, rr = sqrtf(dx * dx + dy * dy);
      float a = atan2f(dx, -dy);
      if (a < 0.f) a += 6.2831853f;
      float d = ang - a;
      if (d < 0.f) d += 6.2831853f;
      float b = rr < 8.5f ? 0.45f * expf(-d * 2.5f) : 0.f;                        // the sweep and its afterglow
      b += (fabsf(rr - 3.5f) < 0.5f || fabsf(rr - 7.f) < 0.5f) ? 0.05f : 0.f;    // the rings
      float ping = mv.phase * 9.f;                                               // the beat: a ping
      b += clamp01(1.f - fabsf(rr - ping) * 1.5f) * 0.25f * fminf(mv.kick, 1.f);
      Col c = mtone(0.33f, b);
      if (r.blip[y][x]) {
        c = cadd(c, cmix(mtone(0.05f, 1.f), col(1, 1, 1), 0.3f * r.blip[y][x] / 255.f));
        c = cmul(c, 0.25f + 0.75f * r.blip[y][x] / 255.f);
        r.blip[y][x] = (uint8_t)(r.blip[y][x] > dec ? r.blip[y][x] - dec : 0);
      }
      outBuf[y][x] = c;
    }
}

// ---------- the ring: where the song is ----------
void drawRing(float t, uint32_t now, uint8_t mode) {
  float dur = mv.m.duration;
  if (dur > 1.f && mode < 3) {
    float lit = clamp01(musPosAt(mv.m, now) / dur) * 60.f;
    int full = (int)lit;
    for (int i = 0; i < 60; i++) {
      int x, y;
      ringXY(i, x, y);
      float u = 0.1f + i / 120.f;
      Col c;
      if (i < full) c = mtone(u, mode == 2 ? 0.45f + 0.4f * fminf(mv.kick, 1.2f) : 0.5f);
      else if (i == full) {
        float h = mv.playing ? 0.75f + 0.25f * sinf(t * 12.f) : 0.4f + 0.4f * sinf(t * 3.f);
        c = cmul(cmix(mtone(u, 1.f), col(1, 1, 1), 0.5f), h);
      } else c = mtone(u, i % 5 == 0 ? 0.09f : 0.04f);
      outBuf[y][x] = c;
    }
  } else {                                            // a comet runs round with the beat (a stream has no length)
    float head = (float)fmod(mv.beatF * 60.0 / 16.0, 60.0);
    for (int i = 0; i < 60; i++) {
      int x, y;
      ringXY(i, x, y);
      float d = head - i;
      if (d < 0.f) d += 60.f;
      Col c = mtone(0.1f + i / 120.f, d < 8.f ? (1.f - d / 8.f) * 0.8f : 0.04f);
      if (mode == 3) outBuf[y][x] = d < 8.f ? c : outBuf[y][x];
      else outBuf[y][x] = c;
    }
  }
}

// ---------- not linked yet: the Bluetooth sign ----------
const char *const RUNE[13] = { "...#...", "...##..", "...#.#.", "#..#..#", ".#.#.#.", "..###..", "...#...",
                               "..###..", ".#.#.#.", "#..#..#", "...#.#.", "...##..", "...#..." };
void drawPairing(float t, uint32_t now) {
  uint8_t link = mv.m.link;
  float b = link == 0 ? 0.3f : link == 1 ? 0.6f + 0.35f * sinf(t * 3.f) : 1.f;
  Col c = link == 0 ? col(0.8f * b, 0.1f * b, 0.1f * b) : col(0.15f * b, 0.4f * b, 1.f * b);
  for (int r = 0; r < 13; r++)
    for (int x = 0; x < 7; x++) if (RUNE[r][x] == '#') setPx(4 + x, 1 + r, c);
  if (link == 2)                                      // pairing: dots run round
    for (int k = 0; k < 3; k++) {
      int x, y;
      ringXY(((int)(t * 30.f) + k * 20) % 60, x, y);
      setPx(x, y, col(0.3f, 0.6f, 1.f));
    }
  if (!note.on && (int32_t)(now - mv.idleNoteAt) >= 0) {
    mv.idleNoteAt = now + 40000;
    noteShow(link == 0 ? "THIS FIRMWARE HAS NO BLUETOOTH" : link == 1 ? "PAIR ME: iPhone SETTINGS > BLUETOOTH > MUSIC MATRIX"
                                                                     : "TAP PAIR ON YOUR iPhone");
  }
}

// ---------- SYNTHWAVE ... RULES (scenes3d.h) and the FILTERS (fx.h) ----------
volatile uint16_t musFxNow;                           // the filters on the LEDs now (ROULETTE's too), for the page
static void musPal3(float u, float v, float *o) {     // scenes3d.h's colours: this song's
  Col c = mtone(u * 0.35f, v);
  o[0] = c.r * 255.f; o[1] = c.g * 255.f; o[2] = c.b * 255.f;
}
// this frame for scenes3d.h and fx.h; wb gets the word's letters
void musS3D(S3D &S, int16_t *wb, float dt) {
  S.t = mv.mt;
  S.dt = dt * mv.speedF * (mv.playing ? 1.f : 0.08f);
  S.bpm = mv.bpm;
  S.bp = mv.phase;
  S.beat = (uint32_t)(mv.beatIdx < 0 ? 0 : mv.beatIdx);
  S.kick = fminf(mv.kick, 1.5f);
  S.vol = clamp01((mv.energy - 0.2f) / 1.6f);
  S.prog = mv.prog;
  int n = 0;
  for (int i = 0; i < mv.nSeq && n < 24; i++) if (mv.seqW[i] == mv.wi && mv.seq[i] >= 0) wb[n++] = mv.seq[i];
  S.word = wb;
  S.n = n;
  S.letter = (int16_t)mv.letter;
}
void drawS3D(int which, float dt) {
  int16_t wb[24];
  S3D S;
  musS3D(S, wb, dt);
  s3dPal = musPal3;
  float *fb = &outBuf[0][0].r;                        // 16 x 16 x RGB floats, 0-255 while it draws
  s3dDraw(which, S, mv.u.s3, fb);
  for (int i = 0; i < W * H * 3; i++) fb[i] *= 1.f / 255.f;
}
// ROULETTE: 1 to 3 filters (the RANDOMIZER's "filters at once") from the ones the RANDOMIZER picks from
uint16_t musRouletteFx(uint32_t seg) {
  uint16_t pool = mv.s.rfx & ((1u << FX_COUNT) - 1u);
  if (!pool) pool = (1u << FX_COUNT) - 1u;
  uint32_t h = hash32(seg * 2654435761u ^ mv.songHash);
  int most = mv.s.rfxmax < 1 ? 1 : mv.s.rfxmax > 3 ? 3 : mv.s.rfxmax, n = 1 + (int)((h >> 24) % (uint32_t)most);
  if (n > __builtin_popcount(pool)) n = __builtin_popcount(pool);
  uint16_t on = 0;
  for (int t = 0; t < 64 && __builtin_popcount(on) < n; t++) {
    h = hash32(h + 0x6D2B79F5u);
    int b = (int)(h % FX_COUNT);
    if (pool & (1u << b)) on |= (uint16_t)(1u << b);
  }
  return on;
}
void musFilters(float dt) {
  uint16_t on = mv.s.fx;
  if (mv.s.froul) {                                   // ROULETTE: other ones every few bars, each song its own order
    uint32_t seg = (uint32_t)(mv.beatIdx < 0 ? 0 : mv.beatIdx) / (4u * mv.s.froul);
    on = musRouletteFx(seg);
  }
  musFxNow = on;
  if (!on) return;
  int16_t wb[24];
  S3D S;
  musS3D(S, wb, dt);
  s3dPal = musPal3;
  float *fb = &outBuf[0][0].r;
  for (int i = 0; i < W * H * 3; i++) fb[i] *= 255.f;
  fxApply(fb, S, on, mv.s.famt / 10.f, mv.s.freact / 10.f);
  for (int i = 0; i < W * H * 3; i++) fb[i] *= 1.f / 255.f;
}

// a copy of the picture as it is now, for the MUSIC STUDIO and FIREPLACE pages (tag: the scene, 200 the fire)
void ledCapture(uint8_t tag, int beat) {
  if (!musPrev) return;
  musLockTake();
  uint8_t *p = musPrev;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      const Col &c = outBuf[y][x];
      const float v[3] = { c.r, c.g, c.b };
      for (int k = 0; k < 3; k++) *p++ = v[k] <= 0.f ? 0 : v[k] >= 1.f ? 255 : (uint8_t)(v[k] * 255.f + 0.5f);
    }
  musPrevAt = millis();
  musPrevScene = tag;
  musPrevBeat = beat;
  musLockGive();
}
// the BRIGHTNESS setting, and the copy for the page
void musFinish(float br, uint32_t now) {
  mv.lastBr = br;
  if (br != 1.f)
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) outBuf[y][x] = cmul(outBuf[y][x], br);
  ledCapture(mv.m.link < 3 || mv.scene >= SC_N ? 0 : mv.scene, mv.beatIdx);
}

// ---------- the music app ----------
// which scene AUTO shows now: a new one every few bars, each song starts on another one
// the scenes to pick from: 3D ONLY keeps the 3D ones (all of them if none is left)
uint32_t musPool(uint32_t m, bool only3d) {
  m &= MUS_ALLMASK;
  if (only3d) { m &= MUS_3DMASK; return m ? m : MUS_3DMASK; }
  return m ? m : MUS_ALLMASK;
}
// the BOOT button's next scene: AUTO, then the scenes (3D ONLY: the 3D ones)
uint8_t musNextScene(uint8_t cur) {
  musLockTake();
  bool o = msets.only3d;
  musLockGive();
  for (int k = 1; k <= SC_N; k++) {
    uint8_t s = (uint8_t)((cur + k) % SC_N);
    if (s == 0 || !o || (MUS_3DMASK >> s & 1u)) return s;
  }
  return 0;
}
uint8_t musAutoScene() {
  uint8_t list[SC_N];
  int n = 0;
  uint32_t pool = musPool(mv.s.mask, mv.s.only3d);
  bool gen = mv.s.only3d && (pool & (1u << SC_GEN)) && (pool & ~(1u << SC_GEN));
  if (gen) pool &= ~(1u << SC_GEN);                   // 3D ONLY: the GENERATOR every other turn, the others between
  for (int i = 1; i < SC_N; i++) if (pool & (1u << i)) list[n++] = (uint8_t)i;
  if (mv.s.shuffle) {                                 // this song's own order
    uint32_t h = mv.songHash;
    for (int i = n - 1; i > 0; i--) {
      h = hash32(h + i);
      int j = (int)(h % (uint32_t)(i + 1));
      uint8_t a = list[i]; list[i] = list[j]; list[j] = a;
    }
  }
  int bars = mv.s.bars < 1 ? 1 : mv.s.bars, slot = mv.beatIdx / (4 * bars);
  if (gen) { if (!(slot & 1)) return SC_GEN; slot >>= 1; }
  return list[(uint32_t)(slot + mv.songHash % (uint32_t)n) % (uint32_t)n];
}
void musSceneInit(uint8_t sc) {
  memset(&mv.u, 0, sizeof(mv.u));
  mv.fade = 0.f;
  if (sc == SC_SWARM) {
    mv.u.sw.st = INT32_MIN;
    for (int i = 0; i < MUS_NP; i++) { mv.u.sw.px[i] = frand() * 15.f; mv.u.sw.py[i] = frand() * 15.f; }
  }
  if (sc == SC_LIFE) mv.u.life.seedStep = INT32_MIN;
  if (sc == SC_SLOT) mv.u.slot.stepWas = INT32_MIN;
  if (sc == SC_GEN) mv.u.gen.gen = INT32_MIN;
  for (int i = 0; i < 20; i++) {
    if (sc == SC_GALAXY) { mv.sx[i] = 1.5f + frand() * 6.5f; mv.sy[i] = frand() * 6.2831853f; mv.sz[i] = 0.6f + frand() * 0.8f; }
    else mv.sz[i] = 0.f;                              // flying stars: from the start
  }
}
void musicStart() {
  memset(&mv, 0, sizeof(mv));                         // the memory was ART's or FIREPLACE's
  mv.fresh = true;
  mv.scene = 255;
  mv.lastBeat = INT32_MIN;
  mv.vol = 0.6f;
  mv.idleNoteAt = millis() + 1500;
}
void musicDraw(float t, float dt, uint32_t now) {
  musLockTake();
  memcpy(&mv.m, &mus, sizeof(mus));
  memcpy(&mv.s, &msets, sizeof(msets));
  musLockGive();
  bool song = mv.m.title[0] || mv.m.artist[0];
  bool newSong = mv.m.trackRev != mv.wordsRev || mv.fresh;
  if (newSong || cfg.mpal != mv.palFor) { mv.palFor = cfg.mpal; musColours(); }
  if (newSong || mv.s.words != mv.wordsFor) {
    mv.wordsRev = mv.m.trackRev;
    mv.wordsFor = mv.s.words;
    musWords();
    if (newSong) {
      mv.noteDue = song && mv.m.link == 3 && mv.s.banner ? now + 700 : 0;   // its name scrolls by
      mv.fade = 0.f;
      mv.lastBeat = INT32_MIN;
      if (!mv.fresh) mv.scene = 255;                  // the next song: its own scene
    }
    mv.fresh = false;
  }
  fillAll(col(0, 0, 0));
  float br = sfac(mv.s.bright);
  if (mv.m.link < 3) { drawPairing(t, now); musFinish(br, now); return; }

  // the beat, the song's progress, the volume
  float raw = musBpmKnown(mv.m), bpm = raw > 0.f ? raw : bpmDef;
  while (bpm < 70.f) bpm *= 2.f;
  while (bpm > 180.f) bpm *= 0.5f;
  mv.bpm = bpm;
  mv.tempo = bpm / 120.f;
  mv.speedF = sfac(mv.s.speed);
  mv.playing = mv.m.state == 1;
  float pos = musPosAt(mv.m, now);
  double bp = pos - (raw > 0.f ? mv.m.beatOfs : 0.f);
  mv.beatF = bp > 0.0 ? bp * bpm / 60.0 : 0.0;
  mv.beatIdx = (int)floor(mv.beatF);
  mv.phase = (float)(mv.beatF - mv.beatIdx);
  mv.beatNow = mv.playing && mv.beatIdx != mv.lastBeat && mv.lastBeat != INT32_MIN && mv.beatIdx - mv.lastBeat < 3;
  mv.lastBeat = mv.beatIdx;
  mv.prog = mv.m.duration > 1.f ? clamp01(pos / mv.m.duration) : 0.5f;
  float vol = mv.m.volume >= 0.f ? mv.m.volume : 0.6f;
  mv.vol += (vol - mv.vol) * fminf(1.f, dt * 4.f);
  float e = sfac(mv.s.energy);
  if (mv.s.react & 1) e *= 0.45f + 0.9f * mv.vol;    // louder: wilder
  if (mv.s.react & 2) e *= 0.75f + 0.5f * mv.prog;   // it builds up to the end of the song
  mv.energy = e < 0.2f ? 0.2f : e > 2.2f ? 2.2f : e;
  float punch = sfac(mv.s.punch) * (0.65f + 0.35f * fminf(mv.energy, 1.6f));
  float env = mv.playing ? expf(-mv.phase * 60.f / bpm * 5.f) : 0.f, dep = mv.s.depth / 10.f;   // 1 on the beat, then falls
  if (mv.playing && (mv.s.pulse & 4)) {               // accents: the first beat of a bar the hardest, the third next
    static const float ACC[4] = { 1.5f, 0.6f, 1.1f, 0.6f };
    punch *= 1.f + (ACC[mv.beatIdx & 3] - 1.f) * (0.5f + dep);
  }
  if (mv.playing && (mv.s.pulse & 2)) mv.speedF *= 1.f + dep * (1.8f * env - 0.6f);   // it surges on the beat
  mv.kick = mv.playing ? expf(-mv.phase * 60.f / bpm * 7.f) * punch : mv.kick * expf(-dt * 4.f);
  mv.mt += dt * mv.speedF * (mv.playing ? 1.f : 0.08f);
  mv.mb += dt * mv.speedF * bpm / 60.f * (mv.playing ? 1.f : 0.05f);
  // the letter
  int pb = musPace();
  double sf = mv.beatF / pb;
  mv.step = (int)floor(sf);
  mv.lp = (float)(sf - mv.step);
  mv.letter = seqAt(mv.step);
  mv.wi = mv.nSeq > 0 ? mv.seqW[seqIdx(mv.step)] : 0;
  float hw = mv.nW ? ((mv.wHash[mv.wi] >> 8) & 255) / 255.f * 0.3f - 0.15f : 0.f;   // each word its own shade
  if (mv.s.react & 2) hw += mv.prog * 0.2f;           // and the colours drift through the song
  mv.hueW += (hw - mv.hueW) * fminf(1.f, dt * 2.f);

  if (!song) {                                        // linked, nothing playing: the GENERATOR, slowly
    mv.beatF = 0.0;
    mv.beatIdx = 0;
    mv.kick = 0.f;
    if (mv.scene != 254) { mv.scene = 254; musSceneInit(SC_GEN); }
    drawGen(dt, true);
    musFxNow = 0;
    if (!note.on && (int32_t)(now - mv.idleNoteAt) >= 0) { mv.idleNoteAt = now + 60000; noteShow("PLAY SOME MUSIC ON YOUR iPhone"); }
    musFinish(br, now);
    return;
  }
  bool fixed = cfg.scene && cfg.scene < SC_N && (!mv.s.only3d || (MUS_3DMASK >> cfg.scene & 1u));
  uint8_t sc = fixed ? cfg.scene : musAutoScene();
  if (sc != mv.scene) { mv.scene = sc; musSceneInit(sc); }
  mv.fade = clamp01(mv.fade + dt * 3.f);
  switch (sc) {
    case SC_SWARM: drawSwarm(dt); break;
    case SC_SPIN: drawSpin(dt); break;
    case SC_SHAPES: drawShapes(dt, 1.f, true); break;
    case SC_TUNNEL: drawTunnel(dt); break;
    case SC_MARQUEE: drawMarquee(dt); break;
    case SC_FIREWORKS: drawFireworks(dt); break;
    case SC_EQ: drawEq(dt); break;
    case SC_KALEIDO: drawKaleido(dt); break;
    case SC_GALAXY: drawGalaxy(dt); break;
    case SC_WAVES: drawWaves(dt); break;
    case SC_SLOT: drawSlot(dt); break;
    case SC_FIRE: drawFireText(dt); break;
    case SC_LIFE: drawLife(dt); break;
    case SC_RADAR: drawRadar(dt); break;
    case SC_GEN: drawGen(dt, false); break;
    case SC_RIPPLE: drawRipple(dt); break;
    case SC_RAIN: drawRain(dt); break;
    case SC_FLOW: drawFlow(dt); break;
    case SC_KNOT: drawKnot(dt); break;
    case SC_LAVA: drawLava(dt); break;
    default: drawS3D(sc - SC_SYNTH, dt); break;
  }
  if (mv.prog > 0.93f && mv.m.duration > 30.f && mv.playing) {   // the finale: it sparkles
    float rate = 18.f * mv.energy;
    while (frand() < dt * rate && rate > 0.f) { musSpark(frand() * 15.f, frand() * 15.f, 0.f, -0.5f, 0.4f + frand() * 0.4f, 0, (uint8_t)(frand() * 255.f)); rate -= 1.f / dt; }
    if (mv.beatNow) musBurst(2.f + frand() * 11.f, 2.f + frand() * 9.f, 8 + (int)(8.f * mv.energy), 6.f, 0.8f, 1);
  }
  musParticles(dt);
  musFilters(dt);                                     // the FILTERS, over the scene and its sparks
  if (mv.beatNow && (mv.beatIdx & 3) == 0 && (mv.s.react & 4)) mv.flash = 0.25f * fminf(mv.energy, 1.5f);   // every bar: a flash
  if (mv.flash > 0.01f) {
    Col f = mtone(0.15f + mv.beatIdx * 0.031f, mv.flash);
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) outBuf[y][x] = cadd(outBuf[y][x], f);
  }
  mv.flash *= expf(-dt * 9.f);
  if (mv.fade < 1.f)
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) outBuf[y][x] = cmul(outBuf[y][x], mv.fade);
  if (!mv.playing) {                                  // paused: dim, two bars
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) outBuf[y][x] = cmul(outBuf[y][x], 0.3f);
    Col c = cmix(mtone(0.2f, 1.f), col(1, 1, 1), 0.4f);
    c = cmul(c, 0.55f + 0.45f * sinf(t * 2.5f));
    for (int y = 5; y <= 10; y++) { setPx(5, y, c); setPx(6, y, c); setPx(9, y, c); setPx(10, y, c); }
  }
  if (mv.s.ring) drawRing(t, now, mv.s.ring);
  if (mv.playing && (mv.s.pulse & 1)) br *= 1.f + dep * (1.1f * env - 0.45f);   // the brightness pulses on the beat
  if (mv.s.banner == 2 && mv.playing && !note.on && !mv.noteDue && (int32_t)(now - mv.bannerAt) >= 0) mv.noteDue = now;
  if (mv.noteDue && (int32_t)(now - mv.noteDue) >= 0) {
    mv.noteDue = 0;
    mv.bannerAt = now + 60000;
    char m[200];
    if (mv.m.title[0] && mv.m.artist[0]) snprintf(m, sizeof(m), "\xE2\x99\xAA %s \xC2\xB7 %s", mv.m.title, mv.m.artist);
    else snprintf(m, sizeof(m), "\xE2\x99\xAA %s", mv.m.title[0] ? mv.m.title : mv.m.artist);
    noteShow(m);
  }
  musFinish(br, now);
}

// ---------- the RANDOMIZER ----------
// A new look within its own settings: what it may change (rwhat), how wild (rwild: 1 nudges your settings a little,
// 10 anything goes), the scenes and filters it picks from (rsc, rfx), how many songs get filters and how many at
// once, and FOLLOW THE SONG: fast and loud songs get wild scenes, filters and colours, slow and soft ones calm ones.
// The look before is kept for BACK (/mset?undo=1). Never changes the song announcement, coming on by itself, the
// randomizer's own settings or (unless allowed) the brightness.
static const uint8_t SC_LEVEL[SC_N] = { 1, 1, 1, 0, 2, 1, 2, 2, 1, 0, 0, 1, 1, 1, 0,   // 0 calm, 1 lively, 2 wild
                                        2, 2, 1, 0, 1, 0, 0, 0, 1, 2, 2, 1,
                                        0, 1, 1, 2, 0 };                     // RIPPLE RAIN FLOW KNOT LAVA
static const uint8_t FX_LEVEL[FX_COUNT] = { 0, 1, 0, 1, 2, 1, 1, 1, 2, 0, 0, 2, 2, 1, 1 };
static const uint8_t PAL_LEVEL[9] = { 1, 2, 2, 0, 2, 0, 1, 1, 0 };   // SONG'S OWN RAINBOW FIRE OCEAN NEON FOREST SUNSET DOS ICE
MusicSettings musUndoSets;                            // the look before the last random one (musLock)
uint8_t musUndoScene, musUndoPal;
bool musHasUndo;
// how wild this song is (0 calm - 1 wild): its tempo and loudness
float musSongLevel(float bpm, float vol) {
  float b = bpm > 0.f ? bpm : bpmDef;
  while (b < 70.f) b *= 2.f;
  while (b > 180.f) b *= 0.5f;
  return clamp01((b - 85.f) / 70.f) * 0.7f + clamp01(vol >= 0.f ? vol : 0.6f) * 0.3f;
}
void musRandomize(uint32_t seed) {
  uint32_t h = hash32(seed ^ 0x9E3779B9u);
  auto rnd = [&h](int n) { h = hash32(h + 0x6D2B79F5u); return n > 0 ? (int)(h % (uint32_t)n) : 0; };
  auto rndf = [&h]() { h = hash32(h + 0x6D2B79F5u); return (h & 0xFFFFFF) / 16777216.f; };
  netLockTake();
  uint8_t sc = apps.scene, pal = apps.mpal, sc0 = sc, pal0 = pal;
  netLockGive();
  musLockTake();
  MusicSettings s = msets;
  float lvl = musSongLevel(musBpmKnown(mus), mus.volume);
  const uint16_t what = s.rwhat;
  const float w = (s.rwild < 1 ? 1 : s.rwild > 10 ? 10 : s.rwild) / 10.f;
  const bool mood = s.rmood & 1;
  float e = mood ? clamp01(lvl + (rndf() - 0.5f) * w * 0.5f) : rndf();   // how wild this look is
  auto fit = [&](float l) { float d = fabsf(l - e); return mood ? 0.12f + (1.f - d) * (1.f - d) * 2.f : 1.f; };
  auto change = [&]() { return rndf() < 0.25f + 0.75f * w; };        // calm settings change fewer things
  // a 1-10 kind of setting: from where it is, as far as the wildness lets it; toward the song's level if it follows
  auto nudge = [&](uint8_t cur, int lo, int hi, float toward) -> uint8_t {
    float v = cur + (rndf() * 2.f - 1.f) * (hi - lo) * w;
    if (toward >= 0.f) v = v * 0.5f + (lo + toward * (hi - lo)) * 0.5f;
    int iv = (int)lroundf(v);
    return (uint8_t)(iv < lo ? lo : iv > hi ? hi : iv);
  };
  uint32_t pool = musPool(s.rsc, s.only3d);
  auto pickScene = [&]() -> uint8_t {
    float tot = 0.f;
    for (int i = 1; i < SC_N; i++) if (pool & (1u << i)) tot += fit(SC_LEVEL[i] * 0.5f);
    float r = rndf() * tot;
    uint8_t last = 1;
    for (int i = 1; i < SC_N; i++) if (pool & (1u << i)) { last = (uint8_t)i; r -= fit(SC_LEVEL[i] * 0.5f); if (r <= 0.f) return last; }
    return last;
  };
  if (what & RW_SCENE) sc = rndf() < 0.15f + 0.3f * w ? 0 : pickScene();   // AUTO more often when wild
  if (what & RW_AUTO) {                               // AUTO's set: more scenes and quicker changes when wild
    static const uint8_t BARS[5] = { 16, 8, 4, 4, 2 };
    int avail = __builtin_popcount(pool), want = 2 + (int)(w * 5.f) + rnd(3);
    if (want > avail) want = avail;
    uint32_t mask = 0;
    for (int t = 0; t < 300 && __builtin_popcount(mask) < want; t++) mask |= 1u << pickScene();
    if (mask) s.mask = mask;
    int bi = (int)lroundf((mood ? e : rndf()) * 3.f) + rnd(2);
    s.bars = BARS[bi > 4 ? 4 : bi];
    s.shuffle = (uint8_t)rnd(2);
  }
  if (what & RW_COLOURS) {
    float tot = 0.f;
    for (int i = 0; i < 9; i++) tot += fit(PAL_LEVEL[i] * 0.5f);
    float r = rndf() * tot;
    for (int i = 0; i < 9; i++) { pal = (uint8_t)i; r -= fit(PAL_LEVEL[i] * 0.5f); if (r <= 0.f) break; }
  }
  if (what & RW_ENERGY) s.energy = nudge(s.energy, 2, 10, mood ? e : -1.f);
  if (what & RW_PUNCH) s.punch = nudge(s.punch, 2, 10, mood ? e : -1.f);
  if (what & RW_SPEED) s.speed = nudge(s.speed, 2, 10, mood ? e : -1.f);
  if (what & RW_BRIGHT) s.bright = nudge(s.bright, s.bright > 3 ? s.bright - 3 : 1, s.bright < 8 ? s.bright + 3 : 10, -1.f);
  if ((what & RW_PULSE) && change()) {
    s.pulse = (uint8_t)rnd(8);
    if (mood && e > 0.6f) s.pulse |= 4;               // wild songs: accents like a drummer
    s.depth = nudge(s.depth, 2, 10, mood ? e : -1.f);
  }
  if ((what & RW_RING) && change()) s.ring = (uint8_t)rnd(4);
  if ((what & RW_REACT) && change()) s.react = (uint8_t)rnd(8);
  if ((what & RW_WORDS) && change()) {
    uint8_t words = (uint8_t)(1 + rnd(7));
    if (!(words & 1) && rnd(3)) words |= 1;           // mostly with the title
    s.words = words;
  }
  if ((what & RW_PACE) && change()) {
    static const uint8_t PACES[4] = { 0, 1, 2, 4 };
    s.pace = PACES[rnd(4)];
  }
  if (what & RW_FILTERS) {
    uint16_t fpool = s.rfx & ((1u << FX_COUNT) - 1u);
    float c = s.rfxch / 10.f, chance = mood && c > 0.f && c < 1.f ? clamp01(c * (0.6f + 0.8f * e)) : c;   // 10: every song
    if (fpool && rndf() < chance) {
      int most = s.rfxmax < 1 ? 1 : s.rfxmax > 4 ? 4 : s.rfxmax;
      int n = 1 + rnd(1 + (int)((most - 1) * (0.3f + 0.7f * w) + 0.5f));
      if (n > most) n = most;
      if (n > __builtin_popcount(fpool)) n = __builtin_popcount(fpool);
      float tot = 0.f;
      for (int i = 0; i < FX_COUNT; i++) if (fpool & (1u << i)) tot += fit(FX_LEVEL[i] * 0.5f);
      uint16_t fx = 0;
      for (int t = 0; t < 200 && __builtin_popcount(fx) < n; t++) {
        float r = rndf() * tot;
        for (int i = 0; i < FX_COUNT; i++) if (fpool & (1u << i)) { r -= fit(FX_LEVEL[i] * 0.5f); if (r <= 0.f) { fx |= (uint16_t)(1u << i); break; } }
      }
      if ((fx & FX_MIRROR) && (fx & FX_QUAD)) fx &= (uint16_t)~FX_MIRROR;   // QUAD already mirrors
      s.fx = fx;
      s.famt = nudge(s.famt, 3, 10, mood ? 0.3f + 0.7f * e : -1.f);
      s.freact = nudge(s.freact, 2, 10, mood ? e : -1.f);
      s.froul = __builtin_popcount(fpool) >= 3 && rndf() < w * 0.35f ? (rnd(2) ? 8 : 16) : 0;
    } else {
      s.fx = 0;
      s.froul = 0;
    }
  }
  musUndoSets = msets;
  musUndoScene = sc0;
  musUndoPal = pal0;
  musHasUndo = true;
  msets = s;
  musLockGive();
  netLockTake();
  apps.scene = sc;
  apps.mpal = pal;
  netLockGive();
}
// BACK: the look before the last random one (and again: the random one)
void musUndo() {
  netLockTake();
  uint8_t sc = apps.scene, pal = apps.mpal;
  netLockGive();
  musLockTake();
  if (!musHasUndo) { musLockGive(); return; }
  MusicSettings now = msets, back = musUndoSets;
  uint8_t usc = musUndoScene, upal = musUndoPal;
  back.rsc = now.rsc; back.rwhat = now.rwhat; back.rfx = now.rfx; back.revery = now.revery;   // its own settings stay
  back.rwild = now.rwild; back.rmood = now.rmood; back.rfxch = now.rfxch; back.rfxmax = now.rfxmax; back.rnd = now.rnd;
  msets = back;
  musUndoSets = now;
  musUndoScene = sc;
  musUndoPal = pal;
  musLockGive();
  netLockTake();
  apps.scene = usc;
  apps.mpal = upal;
  netLockGive();
}
// the same song: always the same seed (SAME SONG, SAME LOOK)
uint32_t musSongSeed(const MusicShared &m) {
  uint32_t h = 2166136261u;
  for (const char *p = m.title; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
  for (const char *p = m.artist; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
  return hash32(h);
}

// starts or stops the music app by itself (appsUpdate, every frame): 255 = no change
uint8_t musicAuto(uint8_t a, uint32_t now) {
  musLockTake();
  bool linked = mus.link == 3, song = mus.title[0] || mus.artist[0], playing = linked && mus.state == 1 && song;
  uint32_t back = (msets.back < 5 ? 5u : msets.back) * 1000u, rev = mus.trackRev, revAt = mus.trackAt;
  bool rnd = msets.rnd, same = msets.rmood & 2, waitBpm = (msets.rmood & 1) && musBpmKnown(mus) <= 0.f;
  uint8_t every = msets.revery;
  uint32_t songSeed = musSongSeed(mus);
  float raw = musBpmKnown(mus), b = raw > 0.f ? raw : bpmDef, pos = musPosAt(mus, now) - (raw > 0.f ? mus.beatOfs : 0.f);
  musLockGive();
  while (b < 70.f) b *= 2.f;
  while (b > 180.f) b *= 0.5f;
  int32_t seg = every && pos > 0.f ? (int32_t)(pos * b / 60.f / (4.f * every)) : -1;
  if (!rnd || !linked || !song) musA.rndRev = rev;    // RANDOM: from the next song on
  else if (rev != musA.rndRev && now - revAt > 500 && (!waitBpm || now - revAt > 4000)) {
    musA.rndRev = rev;                                // a new song (its words, and its tempo if it follows it, are in)
    musA.rndSeg = seg;
    musRandomize(same ? songSeed : rev * 2654435761u ^ now);
    Serial.println("Music: a new song, random settings");
  }
  if (!every || !linked || !song || !playing || seg < 0) { if (!every || !song) musA.rndSeg = -1; }
  else if (seg != musA.rndSeg) {                      // during a song: every few bars
    if (musA.rndSeg >= 0 && seg > 0) musRandomize((same ? songSeed : rev * 2654435761u ^ now) ^ hash32((uint32_t)seg * 7919u));
    musA.rndSeg = seg;
  }
  bool started = playing && !musA.prevPlay;
  musA.prevPlay = playing;
  if (playing) musA.quietAt = now;
  if (a != APP_MUSIC) musA.autoOn = false;
  if (!cfg.mauto) return 255;
  if (started && a != APP_MUSIC) {
    bool game = (a == APP_SNAKE && snk.phase == 1) || (a == APP_BLOCKS && blk.phase == 1) || (a == APP_HOP && hop.phase == 1);
    if (!game) { musA.prevApp = a; musA.autoOn = true; return APP_MUSIC; }
  }
  if (a == APP_MUSIC && musA.autoOn && !playing && now - musA.quietAt > (linked ? back : 10000u)) {
    musA.autoOn = false;
    return musA.prevApp == APP_MUSIC ? (uint8_t)APP_OFF : musA.prevApp;
  }
  return 255;
}

// ============================================================================
//  The web side (network task)
// ============================================================================
void musClampSets(MusicSettings &s) {
  auto lim = [](uint8_t &v, uint8_t lo, uint8_t hi) { if (v < lo) v = lo; if (v > hi) v = hi; };
  s.ver = MSET_VER;
  lim(s.bars, 1, 32); lim(s.shuffle, 0, 1); lim(s.bright, 1, 10); lim(s.energy, 1, 10); lim(s.punch, 1, 10);
  lim(s.speed, 1, 10); lim(s.ring, 0, 3); lim(s.banner, 0, 2); lim(s.words, 1, 7); lim(s.react, 0, 7); lim(s.back, 5, 240);
  if (s.pace != 0 && s.pace != 1 && s.pace != 2 && s.pace != 4) s.pace = 0;
  s.mask &= MUS_ALLMASK;
  lim(s.pulse, 0, 7); lim(s.depth, 1, 10); lim(s.rnd, 0, 1);
  lim(s.famt, 1, 10); lim(s.freact, 0, 10);
  if (s.froul != 0 && s.froul != 4 && s.froul != 8 && s.froul != 16) s.froul = 0;
  s.fx &= (1u << FX_COUNT) - 1u;
  s.rsc &= MUS_ALLMASK; s.rwhat &= RW_ALL; s.rfx &= (1u << FX_COUNT) - 1u;
  if (s.revery != 0 && s.revery != 8 && s.revery != 16 && s.revery != 32 && s.revery != 64) s.revery = 0;
  lim(s.rwild, 1, 10); s.rmood &= 3; lim(s.rfxch, 0, 10); lim(s.rfxmax, 1, 4); lim(s.only3d, 0, 1);
}
String musicJson() {
  MusicShared m;
  MusicSettings s;
  musLockTake();
  memcpy(&m, &mus, sizeof(m));
  memcpy(&s, &msets, sizeof(s));
  bool live = millis() - musPrevAt < 1000;
  uint8_t nowSc = musPrevScene;
  bool undo = musHasUndo;
  musLockGive();
  uint8_t app, scene, mpal;
  bool mauto;
  netLockTake();
  app = apps.app; scene = apps.scene; mpal = apps.mpal; mauto = apps.mauto;
  netLockGive();
  float bpm = musBpmKnown(m);
  char b[1000];
  snprintf(b, sizeof(b),
           "{\"link\":%u,\"st\":%u,\"dur\":%.1f,\"pos\":%.1f,\"rate\":%.2f,\"bpm\":%.1f,\"src\":%u,\"vol\":%.2f,\"app\":%u,\"scene\":%u,"
           "\"now\":%d,\"mpal\":%u,\"mauto\":%s,\"fxl\":%u,\"set\":{\"bars\":%u,\"shuffle\":%u,\"bright\":%u,\"energy\":%u,\"punch\":%u,"
           "\"speed\":%u,\"ring\":%u,\"banner\":%u,\"words\":%u,\"pace\":%u,\"react\":%u,\"back\":%u,\"mask\":%lu,"
           "\"pulse\":%u,\"depth\":%u,\"rnd\":%u,\"fx\":%u,\"famt\":%u,\"freact\":%u,\"froul\":%u,"
           "\"rsc\":%lu,\"rwhat\":%u,\"rfx\":%u,\"revery\":%u,\"rwild\":%u,\"rmood\":%u,\"rfxch\":%u,\"rfxmax\":%u,\"only3d\":%u},"
           "\"undo\":%s,\"gen\":\"%s\",",
           m.link, m.state, m.duration, musPosAt(m, millis()), m.rate, bpm > 0.f ? bpm : bpmDef, bpm > 0.f ? m.bpmSrc : 0,
           m.volume, app, scene, live && app == APP_MUSIC ? (int)nowSc : -1, mpal, mauto ? "true" : "false",
           live && app == APP_MUSIC ? (unsigned)musFxNow : 0u, s.bars, s.shuffle,
           s.bright, s.energy, s.punch, s.speed, s.ring, s.banner, s.words, s.pace, s.react, s.back, (unsigned long)s.mask,
           s.pulse, s.depth, s.rnd, (unsigned)s.fx, s.famt, s.freact, s.froul,
           (unsigned long)s.rsc, (unsigned)s.rwhat, (unsigned)s.rfx, s.revery, s.rwild, s.rmood, s.rfxch, s.rfxmax, s.only3d,
           undo ? "true" : "false", musGenName);
  String j = b;
  j += String("\"title\":\"") + jsonEscape(m.title) + "\",\"artist\":\"" + jsonEscape(m.artist) + "\",\"album\":\"" +
       jsonEscape(m.album) + "\",\"player\":\"" + jsonEscape(m.player) + "\"}";
  return j;
}
void webMusicState() { webJson(musicJson()); }
void webMusicCmd() {                                  // /mc?c=0 play 1 pause 2 play/pause 3 next 4 back 5 louder 6 softer
  int c = argInt("c", 0, 13, -1);
  if (c >= 0) musicCommand(c);
  webJson(musicJson());
}
void webMusicTempo() {                                // /mt?tap=1 | x=2 | x=h | re=1 | n=1 | n=-1
  if (reqHas("tap")) musTap(millis());
  if (reqHas("x")) {
    bool up = reqArg("x") == "2";
    musLockTake();
    float b = musBpmKnown(mus);
    if (b <= 0.f) b = bpmDef;
    b = up ? b * 2.f : b * 0.5f;
    if (b >= 30.f && b <= 300.f) { mus.bpm = b; mus.bpmRev = mus.trackRev; mus.bpmSrc = 2; }
    musLockGive();
  }
  if (reqHas("re")) { musLockTake(); mus.redo = true; musLockGive(); }
  if (reqHas("n")) musNudge(reqArg("n").toInt() < 0 ? -1 : 1);
  webJson(musicJson());
}
// /mset?bars=&shuffle=&bright=&energy=&punch=&speed=&ring=&banner=&words=&pace=&react=&back=&mask=&pulse=&depth=&rnd=
//       &fx=&famt=&freact=&froul= (the FILTERS)
//       &rsc=&rwhat=&rfx=&revery=&rwild=&rmood=&rfxch=&rfxmax= (the RANDOMIZER) &undo=1 (BACK to the look before)
//       &only3d=0|1 (3D ONLY)
//       &reset=1 (all back to normal) &shake=1 (random settings now)
//       &scene=&mpal=&mauto= (kept with the other apps' settings)
void webMusicSet() {
  const char *const K[] = { "bars", "shuffle", "bright", "energy", "punch", "speed", "ring", "banner", "words", "pace", "react", "back",
                            "mask", "pulse", "depth", "rnd", "reset", "shake", "fx", "famt", "freact", "froul",
                            "rsc", "rwhat", "rfx", "revery", "rwild", "rmood", "rfxch", "rfxmax", "only3d" };
  static uint32_t shakes = 0;
  if (reqHas("undo")) musUndo();
  if (reqHas("shake")) musRandomize(millis() ^ hash32(++shakes * 7919u + mus.trackRev));
  bool any = false;
  for (unsigned i = 0; i < sizeof(K) / sizeof(K[0]); i++) if (reqHas(K[i])) any = true;
  if (any) {
    musLockTake();
    MusicSettings &s = msets;
    if (reqHas("reset")) s = MSET_DEFAULT;
    s.bars = (uint8_t)argInt("bars", 1, 32, s.bars);
    s.shuffle = (uint8_t)argInt("shuffle", 0, 1, s.shuffle);
    s.bright = (uint8_t)argInt("bright", 1, 10, s.bright);
    s.energy = (uint8_t)argInt("energy", 1, 10, s.energy);
    s.punch = (uint8_t)argInt("punch", 1, 10, s.punch);
    s.speed = (uint8_t)argInt("speed", 1, 10, s.speed);
    s.ring = (uint8_t)argInt("ring", 0, 3, s.ring);
    s.banner = (uint8_t)argInt("banner", 0, 2, s.banner);
    s.words = (uint8_t)argInt("words", 1, 7, s.words);
    s.pace = (uint8_t)argInt("pace", 0, 4, s.pace);
    s.react = (uint8_t)argInt("react", 0, 7, s.react);
    s.back = (uint8_t)argInt("back", 5, 240, s.back);
    if (reqHas("mask")) s.mask = (uint32_t)strtoul(reqArg("mask").c_str(), nullptr, 10);   // all 32 bits
    s.pulse = (uint8_t)argInt("pulse", 0, 7, s.pulse);
    s.depth = (uint8_t)argInt("depth", 1, 10, s.depth);
    s.rnd = (uint8_t)argInt("rnd", 0, 1, s.rnd);
    if (reqHas("fx")) s.fx = (uint16_t)(reqArg("fx").toInt() & ((1 << FX_COUNT) - 1));
    s.famt = (uint8_t)argInt("famt", 1, 10, s.famt);
    s.freact = (uint8_t)argInt("freact", 0, 10, s.freact);
    s.froul = (uint8_t)argInt("froul", 0, 16, s.froul);
    if (reqHas("rsc")) s.rsc = (uint32_t)strtoul(reqArg("rsc").c_str(), nullptr, 10);
    if (reqHas("rwhat")) s.rwhat = (uint16_t)reqArg("rwhat").toInt();
    if (reqHas("rfx")) s.rfx = (uint16_t)reqArg("rfx").toInt();
    s.revery = (uint8_t)argInt("revery", 0, 64, s.revery);
    s.rwild = (uint8_t)argInt("rwild", 1, 10, s.rwild);
    s.rmood = (uint8_t)argInt("rmood", 0, 3, s.rmood);
    s.rfxch = (uint8_t)argInt("rfxch", 0, 10, s.rfxch);
    s.rfxmax = (uint8_t)argInt("rfxmax", 1, 4, s.rfxmax);
    s.only3d = (uint8_t)argInt("only3d", 0, 1, s.only3d);
    musClampSets(s);
    MusicSettings c = s;
    musLockGive();
    prefs.begin("hfmatrix", false);
    prefs.putBytes("musx", &c, sizeof(c));
    prefs.end();
  }
  if (reqHas("scene") || reqHas("mpal") || reqHas("mauto") || reqHas("shake") || reqHas("undo")) {
    netLockTake();
    apps.scene = (uint8_t)argInt("scene", 0, SC_N - 1, apps.scene);
    apps.mpal = (uint8_t)argInt("mpal", 0, 8, apps.mpal);
    apps.mauto = argInt("mauto", 0, 1, apps.mauto ? 1 : 0) != 0;
    netLockGive();
    appsSave();
  }
  webJson(musicJson());
}
// the LEDs as they are now, for the page: {"on":true,"sc":3,"b":17,"f":"rrggbb..."} (256 pixels, row by row)
void webMusicFrame() {
  static const char HX[] = "0123456789abcdef";
  String s;
  s.reserve(1600);
  musLockTake();
  bool on = musPrev && millis() - musPrevAt < 1000;
  char head[64];
  snprintf(head, sizeof(head), "{\"on\":%s,\"sc\":%u,\"b\":%d,\"f\":\"", on ? "true" : "false", musPrevScene, musPrevBeat);
  s = head;
  if (on) {
    char row[97];
    for (int y = 0; y < H; y++) {
      const uint8_t *p = musPrev + y * W * 3;
      for (int i = 0; i < W * 3; i++) { row[i * 2] = HX[p[i] >> 4]; row[i * 2 + 1] = HX[p[i] & 15]; }
      row[96] = 0;
      s += row;
    }
  }
  musLockGive();
  s += "\"}";
  webJson(s);
}

// the saved MUSIC STUDIO settings (older ones keep what they had; the new settings start as normal,
// and AUTO goes through the new scenes too)
void musLoadSets() {
  msets = MSET_DEFAULT;
  if (prefs.begin("hfmatrix", true)) {
    size_t n = prefs.getBytesLength("musx");
    if (n == sizeof(MusicSettings) || n == MSET_V4_SIZE || n == MSET_V3_SIZE || n == MSET_V2_SIZE) {
      MusicSettings s = MSET_DEFAULT;
      prefs.getBytes("musx", &s, n);
      bool ok = ((s.ver >= 5 && s.ver <= MSET_VER) && n == sizeof(MusicSettings)) || (s.ver == 4 && n == MSET_V4_SIZE) ||
                (s.ver == 3 && n == MSET_V3_SIZE) || (s.ver == 2 && n == MSET_V2_SIZE);
      if (ok) {
        if (s.ver < 4) {
          s.famt = MSET_DEFAULT.famt; s.freact = MSET_DEFAULT.freact; s.froul = 0; s.fx = 0;
          s.mask |= MUS_NEWMASK;
        }
        if (s.ver < 5) {                              // the RANDOMIZER's settings start as normal
          s.rsc = MSET_DEFAULT.rsc; s.rwhat = MSET_DEFAULT.rwhat; s.rfx = MSET_DEFAULT.rfx; s.revery = MSET_DEFAULT.revery;
          s.rwild = MSET_DEFAULT.rwild; s.rmood = MSET_DEFAULT.rmood; s.rfxch = MSET_DEFAULT.rfxch; s.rfxmax = MSET_DEFAULT.rfxmax;
        }
        if (s.ver < 6) s.only3d = MSET_DEFAULT.only3d;  // 3D ONLY starts on
        if (s.ver < 7) { s.mask |= MUS_V7MASK; s.rsc |= MUS_V7MASK; }   // the 1.2 scenes join AUTO and the RANDOMIZER
        msets = s;
        msets.ver = MSET_VER;
      }
    }
    prefs.end();
  }
  musClampSets(msets);
}

// in setup(), before the network task starts
char btAddr[18] = "";                                 // its Bluetooth address (DEVICE page)
void musicSetup() {
  musLock = xSemaphoreCreateMutex();
  memset(&mus, 0, sizeof(mus));
  mus.cmd = -1;
  mus.rate = 1.f;
  mus.volume = -1.f;
  musLoadSets();
  musA.rndSeg = -1;
  musPrev = (uint8_t *)calloc(H * W * 3, 1);
  shapesInit();
  s2Init();
#if HAVE_BLE
  mus.link = 1;
  NimBLEDevice::init(HF_NAME);
  // its own Bluetooth address (static random, made from the chip's MAC): an iPhone that paired with this board under
  // another program (C3 MUSIC, MUSIC STUDIO) would otherwise see its old device again, and MUSIC MATRIX never shows up
  {
    uint8_t mac[6], a[6];
    esp_read_mac(mac, ESP_MAC_BT);
    for (int i = 0; i < 5; i++) a[i] = mac[5 - i] ^ (uint8_t)(0x4D + 0x13 * i);  // little-endian, as NimBLE wants it
    a[5] = (mac[0] ^ 0x6D) | 0xC0;                                               // the top two bits: static random
    if (NimBLEDevice::setOwnAddr(a) && NimBLEDevice::setOwnAddrType(BLE_OWN_ADDR_RANDOM))
      snprintf(btAddr, sizeof(btAddr), "%02X:%02X:%02X:%02X:%02X:%02X", a[5], a[4], a[3], a[2], a[1], a[0]);
    else
      strlcpy(btAddr, NimBLEDevice::getAddress().toString().c_str(), sizeof(btAddr));
  }
  NimBLEDevice::setPower(3);                          // +3 dBm, not +9: the phone is near, and the small C3 boards
                                                      // dip (and restart) on full-power radio bursts
  NimBLEDevice::setSecurityAuth(true, false, true);   // bonded, "Just Works": the iPhone asks Pair? once
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);
  NimBLEDevice::setMTU(185);
  NimBLEServer *srv = NimBLEDevice::createServer();
  srv->setCallbacks(&musServerCallbacks, false);
  srv->advertiseOnDisconnect(true);
  // a media remote (HID, play/pause/next/volume keys): iOS 18 only lists such devices in its Bluetooth settings
  static const uint8_t HID_MAP[] = { 0x05, 0x0C, 0x09, 0x01, 0xA1, 0x01, 0x85, 0x01, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01,
                                     0x95, 0x08, 0x09, 0xCD, 0x09, 0xB5, 0x09, 0xB6, 0x09, 0xE9, 0x09, 0xEA, 0x09, 0xE2,
                                     0x09, 0xB7, 0x09, 0xB3, 0x81, 0x02, 0xC0 };
  NimBLEHIDDevice *hid = new NimBLEHIDDevice(srv);
  hid->setManufacturer("error.blue");
  hid->setPnp(0x02, 0xE502, 0xA111, 0x0210);
  hid->setHidInfo(0x00, 0x01);
  hid->setReportMap((uint8_t *)HID_MAP, sizeof(HID_MAP));
  hid->getInputReport(1);
  hid->setBatteryLevel(100);
  NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
  NimBLEAdvertisementData ad, sr;
  ad.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
  ad.setAppearance(0x03C0);                           // a HID device
  ad.addServiceUUID(NimBLEUUID((uint16_t)0x1812));    // HID
  // and it asks for the iPhone's media service
  const uint8_t sol[18] = { 17, 0x15, 0xDC, 0xF8, 0x55, 0xAD, 0x02, 0xC5, 0xF4, 0x8E, 0x3A, 0x43, 0x36, 0x0F, 0x2B, 0x50, 0xD3, 0x89 };
  ad.addData(sol, sizeof(sol));
  sr.setName(HF_NAME);
  adv->enableScanResponse(true);
  adv->setMinInterval(244);                           // 152.5-211 ms (Apple's advice): leaves the WiFi room
  adv->setMaxInterval(338);
  adv->setAdvertisementData(ad);
  adv->setScanResponseData(sr);
  adv->start();
  xTaskCreatePinnedToCore(amsTask, "ams", 8192, nullptr, 1, nullptr, 0);
  Serial.printf("Music: Bluetooth on. On the iPhone: Settings > Bluetooth > %s\n", btName);
#else
  mus.link = 0;
#endif
}
