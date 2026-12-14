// notify.h: NOTIFY MATRIX inside MATRIX: the iPhone's notifications as 3D word art (notify_art.h), calls, messages
// typed on the web app, and the FIRE with its burn timer (fire.h), fed by notifications if wanted.
// Settings saved in "c3notify" (as NOTIFY MATRIX had them: a board that ran it keeps its styles and fire).
//   /ns                  {cfg:{...}, info:{...}}
//   /nset?k=v&...        the keys below (style ... fgrow); answers as /ns
//   /ncmd?c=test&cat=&app=&who=&t=   c=call&who=   c=replay   c=stop   c=msg&who=&t= (a message from the web app)
//   /fire?c=light&v=min | out | off | add&v=min | wood&v=0-7 | poke | blow&v=ms | mm      answers as /ns
//   /napps               [{id, name, muted}]          /nmute?id=&on=0|1   answers as /napps
#pragma once
#include <stddef.h>

#define QMAX 6                 // notifications waiting their turn

struct NKey { const char *k; uint8_t off, wide, fire; int lo, hi; };
#define NK8(n, f, lo, hi) { n, (uint8_t)offsetof(na::Cfg, f), 0, 0, lo, hi }
#define NK16(n, f, lo, hi) { n, (uint8_t)offsetof(na::Cfg, f), 1, 0, lo, hi }
#define NF8(n, f, lo, hi) { n, (uint8_t)offsetof(fs::FireSet, f), 0, 1, lo, hi }
#define NF16(n, f, lo, hi) { n, (uint8_t)offsetof(fs::FireSet, f), 1, 1, lo, hi }
static const NKey NKEYS[] = {
  NK8("style", style, 0, 6), NK8("amask", autoMask, 0, 127), NK8("speed", speed, 1, 10), NK8("rep", repeats, 1, 5),
  NK8("intro", intro, 0, 2), NK8("colors", colors, 0, 9), NK8("depth", depth, 0, 4), NK8("motion", motion, 1, 10),
  NK8("back", backdrop, 0, 2), NK8("bold", bold, 0, 1), NK8("glint", glint, 0, 1), NK8("show", show, 0, 3),
  NK16("maxch", maxChars, 20, 400), NK8("ibright", idleBright, 0, 100), NK8("quiet", quiet, 0, 1),
  NK8("qfrom", quietFrom, 0, 23), NK8("qto", quietTo, 0, 23), NK8("qbright", quietBright, 0, 100), NK16("cats", cats, 0, 4095),
  NK8("silent", skipSilent, 0, 1), NK8("calls", calls, 0, 1),
  // the FIRE (fire.h FireSet)
  NF8("fscene", scene, 0, 10), NF8("fcolor", fcolor, 0, 13), NF8("fheight", flame, 1, 10), NF8("fsparks", embers, 0, 10),
  NF8("fflicker", flicker, 1, 10), NF8("fwind", wind, 0, 10), NF8("fglow", glow, 0, 10), NF8("fbright", fbright, 1, 10),
  NF8("flogs", logs, 0, 1), NF16("fmin", burnMin, 0, 1440), NF8("fcurve", curve, 0, 2), NF8("fcoal", coalPct, 5, 50),
  NF8("fauto", autoLight, 0, 1), NF8("fnotes", notes, 0, 1), NF8("fcrack", crackle, 0, 10), NF8("fsmoke", smoke, 0, 10),
  NF8("fweak", weakStart, 0, 1), NF8("fweaksec", weakSec, 10, 180),
  NF8("fbtlight", btLight, 0, 1), NF8("fbtout", btOut, 0, 1), NF16("fbtsec", btOutSec, 5, 600),
  NF8("ffeed", feed, 0, 1), NF8("ffirst", feedFirst, 1, 240), NF8("fadd", feedAdd, 1, 120), NF16("ffmax", feedMax, 5, 720),
  NF8("ffwood", feedWood, 0, 9), NF8("fremain", remain, 0, 2), NF8("fsmall", smallSize, 1, 10), NF8("fgrow", grow, 0, 1),
};
static inline uint8_t *nkBase(const NKey &k) { return k.fire ? (uint8_t *)&fs::set : (uint8_t *)&na::cfg; }
int nkGet(const NKey &k) {
  uint8_t *b = nkBase(k) + k.off;
  if (k.wide) { uint16_t v; memcpy(&v, b, 2); return v; }
  return *b;
}
void nkPut(const NKey &k, int v) {
  v = v < k.lo ? k.lo : v > k.hi ? k.hi : v;
  uint8_t *b = nkBase(k) + k.off;
  if (k.wide) { uint16_t w = (uint16_t)v; memcpy(b, &w, 2); } else *b = (uint8_t)v;
}
char muted[640] = "";          // muted apps: bundle ids, one a line
uint32_t nSaveAt = 0;
bool dnd = false;              // notifications muted (until unmuted or a restart)

void nClamp() { for (const NKey &k : NKEYS) nkPut(k, nkGet(k)); na::cfg.ver = NA_CFG_VER; fs::set.ver = FS_VER; }
void nLoad() {
  na::cfg = na::CFG_DEFAULT;
  fs::set = fs::FS_DEFAULT;
  Preferences p;
  if (p.begin("c3notify", true)) {
    na::Cfg c;
    if (p.getBytes("cfg", &c, sizeof c) == sizeof c && c.ver == NA_CFG_VER) na::cfg = c;
    fs::FireSet f = fs::FS_DEFAULT;                // an older (shorter) block: the newer settings keep their defaults
    size_t n = p.getBytesLength("fire");
    if (n && n <= sizeof f && p.getBytes("fire", &f, n) == n && f.ver == FS_VER) fs::set = f;
    p.getString("muted", muted, sizeof muted);
    p.end();
  }
  nClamp();
}
void nSaveNow() {
  Preferences p;
  if (!p.begin("c3notify", false)) return;
  p.putBytes("cfg", &na::cfg, sizeof na::cfg);
  p.putBytes("fire", &fs::set, sizeof fs::set);
  p.putString("muted", muted);
  p.end();
  nSaveAt = 0;
}
void nSaveSoon() { nSaveAt = millis() + 1500; }

bool inList(const char *list, const char *bundle) {
  if (!bundle[0]) return false;
  size_t L = strlen(bundle);
  for (const char *p = list; *p;) {
    const char *e = strchr(p, '\n');
    size_t n = e ? (size_t)(e - p) : strlen(p);
    if (n == L && !strncmp(p, bundle, L)) return true;
    p += n + (e ? 1 : 0);
  }
  return false;
}
// a bundle id on / off a list (one a line, in a buffer of cap bytes)
bool listSet(char *list, size_t cap, const char *bundle, bool on) {
  if (!bundle[0] || strchr(bundle, '\n') || inList(list, bundle) == on) return false;
  if (on) {
    if (strlen(list) + strlen(bundle) + 2 >= cap) return false;
    if (list[0]) strcat(list, "\n");
    strcat(list, bundle);
  } else {
    char out[640] = "";
    size_t L = strlen(bundle);
    for (const char *p = list; *p;) {
      const char *e = strchr(p, '\n');
      size_t n = e ? (size_t)(e - p) : strlen(p);
      if (!(n == L && !strncmp(p, bundle, L))) { if (out[0]) strcat(out, "\n"); strncat(out, p, n); }
      p += n + (e ? 1 : 0);
    }
    strlcpy(list, out, cap);
  }
  return true;
}
bool quietNow() {
  int32_t s = nowSec();
  if (!na::cfg.quiet || s < 0) return false;
  int h = s / 3600, a = na::cfg.quietFrom, b = na::cfg.quietTo;
  if (a == b) return false;
  return a < b ? (h >= a && h < b) : (h >= a || h < b);
}

// ---------------------------------------------------------------- the queue, the call, the last one
na::NoteIn nQueue[QMAX];
int nqn = 0;
na::NoteIn nLast;
bool haveLast = false, playQuiet = false;
na::NoteIn oledNote;                     // a notification kept off the panel: the OLED shows it a while
uint32_t oledNoteUntil = 0;
uint32_t callUid = 0, callTestUntil = 0, ledUntil = 0, notesShown = 0;
na::Col latestAccent = na::col(0.3f, 0.6f, 1.f);

void toIn(const Note &n, na::NoteIn &in) {
  memset(&in, 0, sizeof in);
  in.uid = n.uid;
  in.cat = n.cat;
  strlcpy(in.app, n.appName, sizeof in.app);
  strlcpy(in.bundle, n.app, sizeof in.bundle);
  strlcpy(in.title, n.title[0] ? n.title : n.sub, sizeof in.title);
  strlcpy(in.msg, n.msg[0] ? n.msg : (n.title[0] ? n.sub : ""), sizeof in.msg);
}
void blink() { if (dev.led) ledUntil = millis() + 900; }
void queuePush(const na::NoteIn &in) {
  if (nqn == QMAX) { memmove(&nQueue[0], &nQueue[1], (QMAX - 1) * sizeof(na::NoteIn)); nqn--; }   // full: the oldest goes
  nQueue[nqn++] = in;
}
void queueDrop(uint32_t uid) {
  for (int i = 0; i < nqn; i++)
    if (nQueue[i].uid == uid) { memmove(&nQueue[i], &nQueue[i + 1], (nqn - i - 1) * sizeof(na::NoteIn)); nqn--; i--; }
}
void offPanel(const na::NoteIn &in) { oledNote = in; oledNoteUntil = millis() + 20000; blink(); }
void macOnNote();
void noteArrived(const Note &n) {
  na::NoteIn in;
  toIn(n, in);
  int ic;
  na::appLook(in.bundle, in.cat, latestAccent, ic);
  const char *why = nullptr;
  if (!(na::cfg.cats & (1u << (n.cat < 12 ? n.cat : 0)))) why = "category off";
  else if (na::cfg.skipSilent && (n.flags & NF_SILENT)) why = "silent";
  else if (inList(muted, in.bundle)) why = "app muted";
  if (!why && fireShows()) fs::feed(millis(), n.cat);   // FED BY NOTIFICATIONS (also when muted or quiet)
  if (!why) macOnNote();                          // a macro waiting for a notification (ir.h)
  bool call = n.cat == CAT_CALL && na::cfg.calls;
  if (why) {}
  else if (dnd) why = "muted";
  else if (standby) { why = "standby"; offPanel(in); }
  else if (quietNow() && na::cfg.quietBright == 0) why = "quiet hours";
  else if (!call && lookNow() == LOOK_FIRE && fs::burning() && !fs::set.notes) { why = "the fire burns: OLED only"; offPanel(in); }
  else if (!call && !dev.nmusic && lookNow() == LOOK_MUSIC && musicPlaying()) { why = "music plays: OLED only"; offPanel(in); }
  Serial.printf("[notify] %s: %s (%s)\n", in.app, in.title, why ? why : call ? "call" : "shown");
  if (why) return;
  nLast = in; haveLast = true;
  blink();
  notesShown++;
  if (call) { callUid = n.uid; playQuiet = quietNow(); na::start(in, true); return; }   // a call: now, over anything else
  queuePush(in);
}
void noteGone(uint32_t uid) {                     // gone from the phone: a call that stopped ringing, or read
  if (uid == callUid) { na::callEnd(); callUid = 0; }
  queueDrop(uid);
}
void playNext() {
  if (na::active() || !nqn || dnd || standby) return;
  na::NoteIn in = nQueue[0];
  memmove(&nQueue[0], &nQueue[1], (nqn - 1) * sizeof(na::NoteIn));
  nqn--;
  playQuiet = quietNow();
  na::start(in);
}
void playTest(uint8_t cat, const char *bundle, const char *app, const char *who, const char *msg) {
  na::NoteIn in;
  memset(&in, 0, sizeof in);
  in.uid = 0xFFFF0000u + (millis() & 0xFFFF);
  in.cat = cat;
  strlcpy(in.bundle, bundle, sizeof in.bundle);
  strlcpy(in.app, app, sizeof in.app);
  strlcpy(in.title, who, sizeof in.title);
  strlcpy(in.msg, msg, sizeof in.msg);
  int ic;
  na::appLook(in.bundle, in.cat, latestAccent, ic);
  nLast = in; haveLast = true;
  blink();
  playQuiet = false;
  if (cat == CAT_CALL) { na::start(in, true); callTestUntil = millis() + 11000; }
  else { na::stop(); na::start(in); }
}

// ---------------------------------------------------------------- the FIRE
void fireLight(int minutes = -1) {
  if (minutes < 0) minutes = fs::set.burnMin;
  if (minutes > 1440) minutes = 1440;
  fs::light(millis(), (uint32_t)minutes * 60000u);
}
// light, out, off, add (minutes), wood (0 kindling 1 log 2 big log 3 pine cone 4 birch 5 driftwood 6 paper 7 tree),
// poke, blow (ms), mm (a marshmallow)
bool fireDo(const String &c, int v) {
  uint32_t now = millis();
  if (c == "light") fireLight(v > 0 ? v : -1);
  else if (c == "out") fs::putOut(now);
  else if (c == "off") fs::stopNow();
  else if (c == "add") fs::addTime(now, v * 60000);
  else if (c == "wood") {
    int k = v < 0 || v >= fs::WOOD_N ? (int)fs::WOOD_LOG : v;
    if (!fs::burning()) fireLight();
    fs::fireQueue((uint8_t)k);
    fs::addTime(now, (int32_t)(fs::WOOD[k].fuel * 20.f * 60000.f));   // more wood, it burns longer
  } else if (c == "poke") fs::cfg.pokes++;
  else if (c == "blow") { fs::cfg.blowStr = 75; fs::cfg.blowUntil = now + (uint32_t)(v > 0 && v < 5000 ? v : 800); }
  else if (c == "mm") fs::cfg.mmRev++;
  else return false;
  return true;
}
// THE iPHONE: lights the fire when it connects, puts it out (over btOutSec) when the connection breaks
void phoneLinkFire(uint32_t now) {
  static bool was = false;
  bool on = ancs::link() >= 1;
  if (on == was) return;
  was = on;
  if (on && fs::set.btLight) {
    uint32_t len = (uint32_t)fs::set.burnMin * 60000u;
    if (fs::burn.state == fs::BURN_GOING || fs::burn.state == fs::BURN_WAITING) fs::rekindle(now, len);
    else if (!fs::burning()) fireLight();
  } else if (!on && fs::set.btOut && fs::burning()) fs::goOut(now, (uint32_t)fs::set.btOutSec * 1000u);
}

// ---------------------------------------------------------------- JSON and routes
String nJson() {
  String o = "{\"cfg\":{";
  for (const NKey &k : NKEYS) { o += '"'; o += k.k; o += "\":"; o += nkGet(k); o += ','; }
  o += "\"dnd\":"; o += dnd ? 1 : 0;
  o += "},\"info\":{\"notes\":"; o += inbox::count();
  o += ",\"fresh\":"; o += inbox::freshCount();
  o += ",\"queue\":"; o += nqn;
  o += ",\"shown\":"; o += notesShown;
  o += ",\"quiet\":"; o += quietNow() ? 1 : 0;
  o += ",\"playing\":"; o += na::active() ? 1 : 0;
  o += ",\"style\":\""; o += na::active() ? na::STYLE_NAMES[na::play.style] : "-";
  o += "\",\"last\":";
  if (haveLast) { o += "{\"app\":"; jstr(o, nLast.app); o += ",\"who\":"; jstr(o, nLast.title); o += ",\"msg\":"; jstr(o, nLast.msg); o += '}'; }
  else o += "null";
  uint32_t now = millis();
  o += ",\"fire\":{\"state\":\""; o += fs::BURN_NAMES[fs::burn.state];
  o += "\",\"left\":"; o += fs::leftMs(now) / 1000;
  o += ",\"len\":"; o += fs::burn.lenMs / 1000;
  o += ",\"type\":\""; o += fs::SCENE_NAMES[fs::set.scene < fs::SC_N ? fs::set.scene : 0];
  o += "\",\"fed\":"; o += fs::burn.fed;
  o += ",\"waiting\":"; o += fs::waitingNotes;
  o += "}}}";
  return o;
}
void webNotify() { webJson(nJson()); }
void webNotifySet() {
  bool feedWas = fs::set.feed, btWas = fs::set.btLight;
  for (int i = 0; i < req.n; i++)
    for (const NKey &k : NKEYS) if (req.k[i] == k.k) nkPut(k, req.v[i].toInt());
  if (reqHas("dnd")) { dnd = argInt("dnd", 0, 1, 0); if (dnd) { na::stop(); nqn = 0; } }
  if (fs::set.btLight && !btWas && ancs::link() >= 1 && !fs::burning() && fireShows()) fireLight();
  if (fs::set.feed && !feedWas) {}               // FED BY NOTIFICATIONS: the next one lights it
  nSaveSoon();
  webNotify();
}
void webNotifyCmd() {
  String c = reqArg("c");
  if (c == "test") playTest((uint8_t)argInt("cat", 0, 11, CAT_SOCIAL), reqArg("id").c_str(), reqHas("app") ? reqArg("app").c_str() : "Test",
                            reqHas("who") ? reqArg("who").c_str() : "MATRIX", reqArg("t").c_str());
  else if (c == "call") playTest(CAT_CALL, "com.apple.mobilephone", "Phone", reqHas("who") ? reqArg("who").c_str() : "Test call", "");
  else if (c == "msg") {                          // a message from the web app: who wrote it, the text
    String who = reqArg("who"), t = reqArg("t");
    who.trim(); t.trim();
    if (t.length()) playTest(CAT_SOCIAL, "blue.error.matrix", "MATRIX", who.length() ? who.c_str() : "MESSAGE", t.c_str());
  } else if (c == "replay") { if (haveLast) { na::stop(); playQuiet = false; na::start(nLast); } }
  else if (c == "stop") { na::stop(); nqn = 0; }
  webNotify();
}
void webFire() {
  fireDo(reqArg("c"), argInt("v", -1440, 5000, -1));
  webNotify();
}
String appsJson(const char *list, const char *flag) {
  struct A { char b[64]; char n[32]; };
  A *al = (A *)malloc(32 * sizeof(A));             // only while it answers: the memory is short
  Note *ntp = (Note *)malloc(sizeof(Note));
  if (!al || !ntp) { free(al); free(ntp); return "[]"; }
  Note &nt = *ntp;
  int n = 0;
  for (int i = 0; i < inbox::CAP; i++) {
    if (inbox::list(ntp, 1, i) != 1) break;
    bool dup = false;
    for (int k = 0; k < n; k++) dup |= !strcmp(al[k].b, nt.app);
    if (!dup && n < 32 && nt.app[0]) { strlcpy(al[n].b, nt.app, 64); strlcpy(al[n].n, nt.appName, 32); n++; }
  }
  for (const char *p = list; *p && n < 32;) {
    const char *e = strchr(p, '\n');
    size_t L = e ? (size_t)(e - p) : strlen(p);
    char b[64];
    strlcpy(b, p, L + 1 < sizeof b ? L + 1 : sizeof b);
    bool dup = false;
    for (int k = 0; k < n; k++) dup |= !strcmp(al[k].b, b);
    if (!dup) { strlcpy(al[n].b, b, 64); const char *d = strrchr(b, '.'); strlcpy(al[n].n, d ? d + 1 : b, 32); n++; }
    p += L + (e ? 1 : 0);
  }
  String o = "[";
  for (int k = 0; k < n; k++) {
    if (k) o += ',';
    o += "{\"id\":"; jstr(o, al[k].b);
    o += ",\"name\":"; jstr(o, al[k].n);
    o += ",\""; o += flag; o += "\":"; o += inList(list, al[k].b) ? 1 : 0;
    o += '}';
  }
  o += ']';
  free(al); free(ntp);
  return o;
}
void webNotifyApps() { webJson(appsJson(muted, "muted")); }
void webNotifyMute() {
  if (reqHas("id") && listSet(muted, sizeof muted, reqArg("id").c_str(), argInt("on", 0, 1, 1))) nSaveSoon();
  webNotifyApps();
}
