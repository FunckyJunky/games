// alarm.h: ALARM MATRIX inside MATRIX: the iPhone's alarm (the Clock app's notification) turns the panel bright orange
// (or the colour and look set), it stays lit a while after you stop it, the SUNRISE rises before your alarm, a night
// light. Settings saved in "c3alarm" (as ALARM MATRIX had them).
//   /as                  {cfg:{...}, info:{...}}
//   /aset?k=v&...        the keys below (r ... cb); answers as /as
//   /acmd?c=test&v=s | sunrise&v=s | call | night&v=0|1 | stop | learn&d=0-6&m=minute | unlearn&d=0-6|all
//   /aapps               [{id, name, wake}]           /awake?id=&on=0|1   answers as /aapps
#pragma once

struct AKey { const char *k; uint8_t off, wide; int lo, hi; };
#define AK8(n, f, lo, hi) { n, (uint8_t)offsetof(am::Cfg, f), 0, lo, hi }
#define AK16(n, f, lo, hi) { n, (uint8_t)offsetof(am::Cfg, f), 1, lo, hi }
#define AKAT(i) { "at" #i, (uint8_t)(offsetof(am::Cfg, at) + 2 * i), 1, 0, 1439 }
static const AKey AKEYS[] = {
  AK8("r", r, 0, 255), AK8("g", g, 0, 255), AK8("b", b, 0, 255), AK8("look", look, 0, am::LK_N - 1), AK8("bright", bright, 10, 255),
  AK8("rise", riseSec, 0, 60), AK8("speed", speed, 1, 10), AK8("harder", harder, 0, 30), AK8("stay", stayMin, 0, 60),
  AK8("staypct", stayPct, 10, 100), AK8("max", maxMin, 5, 120), AK8("alarms", alarms, 0, 1), AK8("timers", timers, 0, 1),
  AK8("calls", calls, 0, 1), AK8("sunrise", sunrise, 0, 2), AK8("sunmin", sunMin, 5, 60), AK8("sunhold", sunHold, 5, 90),
  AK8("backup", backup, 0, 1), AK8("days", days, 0, 127), AKAT(0), AKAT(1), AKAT(2), AKAT(3), AKAT(4), AKAT(5), AKAT(6),
  AK8("nr", nr, 0, 255), AK8("ng", ng, 0, 255), AK8("nb", nb, 0, 255), AK8("nbright", nBright, 1, 120), AK8("nmin", nMin, 0, 180),
  AK8("ibright", idleBright, 1, 40), AK8("cr", cr, 0, 255), AK8("cg", cg, 0, 255), AK8("cb", cb, 0, 255),
};
int akGet(const AKey &k) {
  uint8_t *b = (uint8_t *)&am::cfg + k.off;
  if (k.wide) { uint16_t v; memcpy(&v, b, 2); return v; }
  return *b;
}
void akPut(const AKey &k, int v) {
  v = v < k.lo ? k.lo : v > k.hi ? k.hi : v;
  uint8_t *b = (uint8_t *)&am::cfg + k.off;
  if (k.wide) { uint16_t w = (uint16_t)v; memcpy(b, &w, 2); } else *b = (uint8_t)v;
}
char wakeApps[640] = "";       // other apps that wake it: bundle ids, one a line
int16_t learned[7] = { -1, -1, -1, -1, -1, -1, -1 };   // the phone's alarm per weekday (minutes after midnight), -1 none
int32_t learnedDay[7] = { 0 };                         // the day it was learned (only the day's first alarm counts)
uint32_t aSaveAt = 0;

void aLoad() {
  am::cfg = am::CFG_DEFAULT;
  Preferences p;
  if (p.begin("c3alarm", true)) {
    am::Cfg c = am::CFG_DEFAULT;
    size_t n = p.getBytesLength("cfg");
    if (n && n <= sizeof c && p.getBytes("cfg", &c, n) == n && c.ver == AM_CFG_VER) am::cfg = c;
    p.getString("wake", wakeApps, sizeof wakeApps);
    if (p.getBytesLength("learned") == sizeof learned) p.getBytes("learned", learned, sizeof learned);
    if (p.getBytesLength("lday") == sizeof learnedDay) p.getBytes("lday", learnedDay, sizeof learnedDay);
    p.end();
  }
  for (const AKey &k : AKEYS) akPut(k, akGet(k));
  am::cfg.ver = AM_CFG_VER;
}
void aSaveNow() {
  Preferences p;
  if (!p.begin("c3alarm", false)) return;
  p.putBytes("cfg", &am::cfg, sizeof am::cfg);
  p.putString("wake", wakeApps);
  p.putBytes("learned", learned, sizeof learned);
  p.putBytes("lday", learnedDay, sizeof learnedDay);
  p.end();
  aSaveAt = 0;
}
void aSaveSoon() { aSaveAt = millis() + 1500; }

// ---------------------------------------------------------------- the light's states
enum { S_IDLE, S_NIGHT, S_SUNRISE, S_ALARM, S_AFTER, S_FADE };
const char *const STATE_NAMES[] = { "IDLE", "NIGHT LIGHT", "SUNRISE", "ALARM", "STAYS LIT", "FADING" };
uint8_t aState = S_IDLE, fadeKind = S_ALARM;
uint32_t stateAt = 0, sunLenMs = 0, sunHoldMs = 0, afterUntil = 0, nightUntil = 0, fadeMs = 60000, testUntil = 0;
float aLevel = 0.f, fadeFrom = 1.f;
uint8_t curB = 0, fadeB = 0;
uint32_t alarmUid = 0;
bool alarmCall = false, alarmTest = false, sunTest = false;
int32_t sunDayDone = -1;
char alarmLabel[48] = "";
char lastClock[160] = "";       // what the Clock app sent last (is the phone's alarm coming through?)

bool alarmActive() { return aState != S_IDLE; }
bool alarmLit() { return aState == S_ALARM || aState == S_AFTER || aState == S_SUNRISE || aState == S_FADE; }
void setState(uint8_t s) { aState = s; stateAt = millis(); }
void alarmOn(uint32_t uid, const char *label, bool call) {
  uint32_t now = millis();
  bool wasLit = aState == S_SUNRISE || aState == S_AFTER || aState == S_FADE || aState == S_ALARM;
  float from = aLevel;
  alarmUid = uid; alarmCall = call;
  strlcpy(alarmLabel, label, sizeof alarmLabel);
  setState(S_ALARM);
  if (wasLit && am::cfg.riseSec) stateAt = now - (uint32_t)(am::cfg.riseSec * 1000.f * sqrtf(am::clamp01(from)));   // no dip
  Serial.printf("[alarm] on: %s\n", label);
}
void fadeOut(uint32_t ms) {
  fadeKind = aState == S_SUNRISE ? S_SUNRISE : aState == S_NIGHT ? S_NIGHT : S_ALARM;
  fadeFrom = aLevel; fadeB = curB; fadeMs = ms;
  setState(S_FADE);
}
void alarmOff(bool byUser) {
  if (aState != S_ALARM && aState != S_AFTER && aState != S_SUNRISE) return;
  alarmUid = 0;
  if (byUser || alarmTest || alarmCall) { alarmTest = alarmCall = false; fadeOut(byUser ? 1500 : 2500); return; }
  if (aState == S_ALARM && am::cfg.stayMin) { afterUntil = millis() + am::cfg.stayMin * 60000u; setState(S_AFTER); }
  else fadeOut(60000);
}
void nightLight(bool on) {
  if (on) { setState(S_NIGHT); nightUntil = am::cfg.nMin ? millis() + am::cfg.nMin * 60000u : 0; }
  else if (aState == S_NIGHT) fadeOut(1500);
}
void sunriseStart(uint32_t lenMs, uint32_t alreadyMs, bool test) {
  sunLenMs = lenMs; sunHoldMs = test ? 6000 : am::cfg.sunHold * 60000u; sunTest = test;
  setState(S_SUNRISE);
  stateAt = millis() - alreadyMs;
}
bool nextTarget(int &wd, int &minute) {
  int32_t days, sec;
  if (!localNow(days, sec) || am::cfg.sunrise == am::SUN_OFF) return false;
  for (int k = 0; k < 8; k++) {
    int d = am::weekdayOf(days + k), m = -1;
    if (am::cfg.sunrise == am::SUN_LEARNED) m = learned[d];
    else if ((am::cfg.days >> d) & 1) m = am::cfg.at[d];
    if (m < 0) continue;
    if (k == 0 && m * 60 <= sec) continue;
    wd = d; minute = m;
    return true;
  }
  return false;
}
void schedule() {                                  // once a second: the sunrise (and the BACKUP alarm) when it is time
  int32_t days, sec;
  if (!localNow(days, sec) || am::cfg.sunrise == am::SUN_OFF || sunDayDone == days) return;
  int d = am::weekdayOf(days), m = -1;
  if (am::cfg.sunrise == am::SUN_LEARNED) m = learned[d];
  else if ((am::cfg.days >> d) & 1) m = am::cfg.at[d];
  if (m < 0) return;
  int32_t t = m * 60, s0 = t - am::cfg.sunMin * 60;
  if (sec >= s0 && sec < t && (aState == S_IDLE || aState == S_NIGHT)) {
    sunDayDone = days;
    sunriseStart(am::cfg.sunMin * 60000u, (uint32_t)(sec - s0) * 1000u, false);
  } else if (am::cfg.backup && sec >= t && sec < t + 60 && (aState == S_IDLE || aState == S_NIGHT)) {
    sunDayDone = days;
    alarmOn(0, "WAKE UP", false);
  }
}
static bool hasAny(const char *s, const char *const *words) {
  char low[200];
  size_t i = 0;
  for (; s[i] && i < sizeof low - 1; i++) low[i] = (char)tolower((unsigned char)s[i]);
  low[i] = 0;
  for (; *words; words++) if (strstr(low, *words)) return true;
  return false;
}
static const char *const TIMER_WORDS[] = { "timer", "minuteur", "temporizador", "temporizzatore", "zegar", "\xd1\x82\xd0\xb0\xd0\xb9\xd0\xbc\xd0\xb5\xd1\x80", nullptr };
void learn(const Note &n) {                        // the day's first phone alarm: its time, for that weekday's sunrise
  int y, mo, d, hh, mi;
  int32_t days = 0;
  int minute = -1;
  if (sscanf(n.date, "%4d%2d%2dT%2d%2d", &y, &mo, &d, &hh, &mi) == 5 && y > 2000) { days = am::daysFromCivil(y, mo, d); minute = hh * 60 + mi; }
  else { int32_t sec; if (localNow(days, sec)) minute = sec / 60; }
  if (minute < 0) return;
  int wd = am::weekdayOf(days);
  if (learnedDay[wd] == days) return;              // a snooze rings again later: the first one counts
  learnedDay[wd] = days; learned[wd] = (int16_t)minute;
  aSaveSoon();
}
// a notification: is it the alarm's? (true: the alarm took it; NOTIFY doesn't show it)
bool alarmNote(const Note &n) {
  if (!strcmp(n.app, "com.apple.mobiletimer")) {
    snprintf(lastClock, sizeof lastClock, "%s | %s | %s | %s", n.title, n.sub, n.msg, n.date);
    for (char *p = lastClock; *p; p++) if (*p == '"' || *p == '\\' || (uint8_t)*p < 0x20) *p = ' ';
    char all[320];
    snprintf(all, sizeof all, "%s %s %s", n.title, n.sub, n.msg);
    bool timer = hasAny(all, TIMER_WORDS);
    if (!timer) learn(n);
    if (timer ? am::cfg.timers : am::cfg.alarms) { alarmOn(n.uid, n.msg[0] ? n.msg : n.title[0] ? n.title : "ALARM", false); return true; }
    return false;
  }
  if (n.cat == CAT_CALL && am::cfg.calls) {        // a call flashes it (not over a ringing alarm)
    if (aState != S_ALARM || alarmCall) alarmOn(n.uid, n.title[0] ? n.title : "CALL", true);
    return true;
  }
  if (inList(wakeApps, n.app)) { alarmOn(n.uid, n.title[0] ? n.title : n.appName, false); return true; }
  return false;
}
void alarmGone(uint32_t uid) { if (uid && uid == alarmUid) alarmOff(false); }   // stopped / snoozed / answered
// stop what is lit (BOOT, the page): the alarm, the sunrise, the night light
void alarmStop() { alarmTest = false; if (aState == S_NIGHT) nightLight(false); else alarmOff(true); }

// this frame's picture (am::img) and brightness (0-255, its level applied); false: nothing to show
bool alarmFrame(uint32_t now, float t, uint8_t &bright) {
  if (testUntil && (int32_t)(now - testUntil) >= 0) { testUntil = 0; if (alarmTest) alarmOff(false); }
  if (aState == S_IDLE) return false;
  float ts = (now - stateAt) / 1000.f;
  uint8_t B = am::cfg.bright;
  switch (aState) {
    case S_ALARM: {
      bool harder = alarmCall || (am::cfg.harder && ts > am::cfg.harder * 60.f);
      aLevel = am::alarmFrame(ts, harder);
      if (!alarmTest && !alarmCall && ts > am::cfg.maxMin * 60.f) { alarmUid = 0; fadeOut(60000); }   // never stopped: it ends
      if (alarmCall && ts > 60.f) alarmOff(true);
      break;
    }
    case S_AFTER:
      aLevel = am::alarmFrame(1000.f, false) * am::cfg.stayPct / 100.f;
      if ((int32_t)(now - afterUntil) >= 0) fadeOut(60000);
      break;
    case S_SUNRISE: {
      float p = (now - stateAt) / (float)(sunLenMs ? sunLenMs : 1);
      aLevel = am::sunriseFrame(p, t);
      if (p >= 1.f) {
        if (sunTest) { sunTest = false; alarmOn(0, "TEST", false); alarmTest = true; testUntil = now + 6000; }
        else if (am::cfg.backup) alarmOn(0, "WAKE UP", false);
        else if ((now - stateAt) > sunLenMs + sunHoldMs) fadeOut(60000);
      }
      break;
    }
    case S_FADE: {
      float f = am::clamp01((now - stateAt) / (float)fadeMs);
      if (fadeKind == S_SUNRISE) am::sunriseFrame(1.f, t);
      else if (fadeKind == S_NIGHT) am::nightFrame();
      else am::alarmFrame(1000.f, false);
      aLevel = fadeFrom * (1.f - f) * (1.f - f);
      B = fadeB;
      if (f >= 1.f) { setState(S_IDLE); aLevel = 0.f; }
      break;
    }
    case S_NIGHT:
      am::nightFrame(); aLevel = 1.f; B = am::cfg.nBright;
      if (nightUntil && (int32_t)(now - nightUntil) >= 0) fadeOut(3000);
      break;
  }
  curB = B;
  float lv = am::clamp01(aLevel);
  bright = (uint8_t)(B * lv + 0.5f);
  return true;
}

// ---------------------------------------------------------------- JSON and routes
String aJson() {
  uint32_t now = millis();
  String o = "{\"cfg\":{";
  for (const AKey &k : AKEYS) { o += '"'; o += k.k; o += "\":"; o += akGet(k); o += ','; }
  o += "\"lk\":["; for (int i = 0; i < am::LK_N; i++) { if (i) o += ','; o += '"'; o += am::LOOK_NAMES[i]; o += '"'; }
  o += "]},\"info\":{\"state\":\""; o += STATE_NAMES[aState];
  o += "\",\"label\":"; jstr(o, alarmLabel);
  o += ",\"level\":"; o += (int)(aLevel * 100);
  int wd, m;
  char nx[24] = "";
  if (nextTarget(wd, m)) snprintf(nx, sizeof nx, "%s %02d:%02d", am::DAY_NAMES[wd], m / 60, m % 60);
  o += ",\"next\":\""; o += nx;
  o += "\",\"learned\":[";
  for (int i = 0; i < 7; i++) { if (i) o += ','; o += learned[i]; }
  o += "],\"clock\":"; jstr(o, lastClock);
  o += ",\"night\":"; o += aState == S_NIGHT && nightUntil ? (int)((nightUntil - now) / 60000 + 1) : aState == S_NIGHT ? 0 : -1;
  o += "}}";
  return o;
}
void webAlarm() { webJson(aJson()); }
void webAlarmSet() {
  for (int i = 0; i < req.n; i++)
    for (const AKey &k : AKEYS) if (req.k[i] == k.k) akPut(k, req.v[i].toInt());
  if (aState == S_NIGHT && am::cfg.nMin) nightUntil = millis() + am::cfg.nMin * 60000u;
  aSaveSoon();
  webAlarm();
}
void webAlarmCmd() {
  String c = reqArg("c");
  uint32_t now = millis();
  int v = argInt("v", 0, 3600, 0);
  if (c == "sunrise") sunriseStart((uint32_t)(v > 0 ? v : 30) * 1000u, 0, true);
  else if (c == "call") { alarmOn(0, "TEST CALL", true); alarmTest = true; testUntil = now + 8000; }
  else if (c == "test") { alarmOn(0, "TEST", false); alarmTest = true; testUntil = now + (uint32_t)(v > 0 ? v : 10) * 1000u; }
  else if (c == "night") nightLight(argInt("v", 0, 1, aState != S_NIGHT) != 0 && aState != S_ALARM);
  else if (c == "stop") alarmStop();
  else if (c == "learn") {
    int d = argInt("d", -1, 6, -1), m = argInt("m", -1, 1439, -1);
    if (d >= 0) { learned[d] = (int16_t)m; learnedDay[d] = 0; aSaveSoon(); }
  } else if (c == "unlearn") {
    String d = reqArg("d");
    for (int i = 0; i < 7; i++) if (d == "all" || d.toInt() == i) { learned[i] = -1; learnedDay[i] = 0; }
    aSaveSoon();
  }
  webAlarm();
}
void webAlarmApps() { webJson(appsJson(wakeApps, "wake")); }
void webAlarmWake() {
  if (reqHas("id") && listSet(wakeApps, sizeof wakeApps, reqArg("id").c_str(), argInt("on", 0, 1, 1))) aSaveSoon();
  webAlarmApps();
}
