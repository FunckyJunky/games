// news.cpp: how NEWS-CUBE starts. uiStart() (ui.cpp) opens the ERROR-DOS menu and this on top of it:
//   not connected yet  WIFI: the networks it finds (saved first, then the strongest); tap one, type the password on
//                      the cube. It tries the saved ones by itself first. Nothing else starts until it's connected.
//   connected          the NEWS web app (public/cube/apps/news.js): the morning paper. BACK: the ERROR-DOS menu,
//                      where NEWS is also in the WEB folder.
// The same WiFi screen as DREAM-CUBE 1.1 (esp32/DreamCube/src/dream/screens.cpp), started in the news instead.
#include "../ui/ui.h"
#include <string.h>
#include <stdio.h>
#include <string>
#include <vector>
#include "../js/jsapp.h"
#include "../net/net.h"

Screen* makeWebApp(const char* id, const char* name);     // apps_media.cpp

struct NewsGate : Screen {
  bool autoTry = false;
  WifiNet nets[16]; int nn = -1;
  ListView L;
  int mode = 0;                           // 0 pick a network, 1 connecting
  uint32_t joinAt = 0, scanAt = 0, bornAt = 0;
  char joining[33] = "", failMsg[72] = "";
  const char* name() override { return "NEWS"; }
  bool keepAwake() override { return true; }
  bool noSwipeBack() override { return true; }
  void enter() override {
    L.setBox(15, 134, 450, 290); L.rowH = 56;
    bornAt = msNow();
    if (S.net == NET_UP) return;
    if (S.net == NET_JOINING) { autoTry = true; mode = 1; joinAt = msNow(); snprintf(joining, sizeof(joining), "%s", S.ssid); }
    else scan();
  }
  void leave() override { netHold = false; }
  void scan() {
    netHold = true; autoTry = false; mode = 0;
    if (cfg.offline) { cfg.offline = 0; cfgSave(); netOffline(false); }
    if (!cfg.wifiOn || S.net == NET_OFF) { cfg.wifiOn = 1; cfgSave(); netWifi(true); }
    if (S.net != NET_UP) netStopTrying();
    nn = -1; scanAt = msNow(); netScan();
    uiDirty();
  }
  void join(const char* ssid, const char* pass) {
    netHold = true; autoTry = false;
    snprintf(joining, sizeof(joining), "%s", ssid); failMsg[0] = 0;
    netJoin(ssid, pass);
    mode = 1; joinAt = msNow(); uiDirty();
  }
  void pick(int i) {
    if (i < 0 || i >= nn) return;
    std::string ss = nets[i].ssid; bool saved = nets[i].saved;
    if (nets[i].open) { join(ss.c_str(), ""); return; }
    kbOpen(saved ? "PASSWORD \xC2\xB7 EMPTY = SAVED" : "PASSWORD", "", 63, [this, ss, saved](const char* p) {
      if (!p[0] && !saved) { toast("TYPE THE PASSWORD"); return; }
      join(ss.c_str(), p[0] ? p : nullptr);
    }, false);
  }
  void failed(const char* why) {
    snprintf(failMsg, sizeof(failMsg), "%s: %s", joining, why && why[0] ? why : "COULDN'T CONNECT");
    utf8Cut(failMsg, 29);
    scan();
  }
  void tick() override {
    if (S.net == NET_UP) {
      netHold = false;
      if (msNow() - bornAt > 400) toast("CONNECTED");
      uiBack();                                     // this screen is gone after this:
      uiOpen(makeWebApp(NEWS_APP, "NEWS"));         // the paper
      return;
    }
    uint32_t now = msNow();
    if (mode == 0) {
      if (nn < 0) {
        int k = netScanResults(nets, 16);
        if (k >= 0) {
          nn = k;
          for (int a = 0; a < nn; a++) for (int b = a + 1; b < nn; b++)
            if ((nets[b].saved && !nets[a].saved) || (nets[b].saved == nets[a].saved && nets[b].rssi > nets[a].rssi)) { WifiNet t = nets[a]; nets[a] = nets[b]; nets[b] = t; }
          L.n = nn; L.sel = 0; uiDirty();
        } else if (now - scanAt > 12000) scan();
      } else if (nn == 0 && now - scanAt > 6000) scan();
    } else if (autoTry) {
      if (S.net == NET_JOINING) snprintf(joining, sizeof(joining), "%s", S.ssid);
      else if (S.net == NET_FAIL || S.net == NET_NOSAVED || S.net == NET_OFF) failed(netReason());
      else if (now - joinAt > 30000) { netStopTrying(); failed("COULDN'T CONNECT"); }
    } else {
      bool bad = S.net == NET_FAIL || S.net == NET_NOSAVED || now - joinAt > 25000 || (netReason()[0] && now - joinAt > 7000);
      if (bad) { const char* r = netReason(); char why[40]; snprintf(why, sizeof(why), "%s", r); netStopTrying(); failed(why); }
    }
    L.tick();
    redrawIn(150);
  }
  void draw() override {
    pathLine("C:\\NEWS\\WIFI>");
    uint32_t now = msNow();
    if (S.net == NET_UP) { drawTextC(FT, 240, 200, "OPENING THE PAPER...", C_FG); return; }
    if (mode == 1) {
      drawTextC(FT, 240, 130, "CONNECTING TO", C_DIM, TX_FLAT);
      char n[40]; snprintf(n, sizeof(n), "%s", joining[0] ? joining : "YOUR WIFI"); utf8Cut(n, 18);
      drawTextC(FB, 240, 170, n, C_FG);
      int k = (now / 300) % 4; char d[8] = ""; for (int i = 0; i < k; i++) strcat(d, ".");
      drawTextC(FT, 240, 230, d, C_FG, TX_FLAT);
      int pct = (int)((now - joinAt) * 100 / 20000); if (pct > 100) pct = 100;
      meter(60, 280, 360, 26, pct, true);
      drawTextC(FT, 240, 330, "THEN THE PAPER OPENS", C_DIM, TX_FLAT);
      fkeys({{"ESC", autoTry ? "Pick a WiFi" : "Pick another", [this] { netStopTrying(); scan(); }}});
      return;
    }
    drawText(FT, 15, TOP_Y + 40, "PICK YOUR WIFI", C_FG);
    if (failMsg[0]) drawText(FT, 15, TOP_Y + 74, failMsg, C_RED, TX_FLAT);
    if (nn < 0) {
      int k = (now / 300) % 4; char b[24] = "SCANNING"; for (int i = 0; i < k; i++) strcat(b, ".");
      drawTextC(FT, 240, 250, b, C_DIM, TX_FLAT);
    } else if (nn == 0) {
      drawTextC(FT, 240, 230, "NO WIFI FOUND", C_WARN);
      drawTextC(FT, 240, 266, "LOOKING AGAIN...", C_DIM, TX_FLAT);
    } else {
      L.n = nn;
      L.draw([this](int i, int x, int y, int w, int h, bool sel) {
        const WifiNet& n = nets[i];
        if (sel) invBar(x + 2, y + 3, w - 4, h - 6);
        uint16_t c = sel ? C_BG : C_FG;
        char t[40]; snprintf(t, sizeof(t), "%s", n.ssid); utf8Cut(t, 19);
        drawText(FT, x + 10, y + 12, t, c, sel ? TX_FLAT : TX_GLOW);
        int bars = n.rssi > -55 ? 4 : n.rssi > -67 ? 3 : n.rssi > -78 ? 2 : 1;
        for (int b = 0; b < 4; b++) fillRect(x + w - 58 + b * 11, y + 38 - b * 6 - 8, 8, b * 6 + 8, b < bars ? c : (sel ? mix(C_BG, C_FG, 60) : C_DIM));
        if (!n.open) { rect(x + w - 86, y + 22, 16, 14, c); rect(x + w - 82, y + 15, 8, 8, c); }
        if (n.saved) drawText(FT, x + w - 112, y + 12, "*", c, TX_FLAT);
      }, [this](int i) { pick(i); });
    }
    fkeys({{"ESC", "Menu", [] { netHold = false; uiBack(); }}, {"R", "Scan again", [this] { scan(); }}});
  }
  bool ev(const Ev& e) override {
    if (mode == 0 && nn > 0) { L.n = nn; return L.ev(e, [this](int i) { pick(i); }); }
    return false;
  }
};

// NEWS-CUBE's buttons, set once (1.1; afterwards SETUP > BUTTONS can change them):
//   - / +          the previous / next page of the paper (round and round)
//   PWR            screen off / on.  PWR twice: SETUP.  hold PWR: the power menu
//   TAP WAKES off  while the screen is off the touch screen is too: only a button turns it on
static void newsButtons() {
  if (cfg.newsSetup >= 1) return;
  cfg.tapWake = 0;
  cfg.btnAct[0][0] = BA_PREV; cfg.btnAct[1][0] = BA_NEXT;
  cfg.btnAct[2][0] = BA_SCREEN; cfg.btnAct[2][1] = BA_SETUP; cfg.btnAct[2][2] = BA_POWER;
  if (!cfg.btnDouble) cfg.btnDouble = 30;              // 300 ms for a double press (only buttons with a double action wait)
  cfg.newsSetup = 1;
  cfgSave();
}

// Starting: with a WiFi saved and the app on the cube it opens the paper straight away, also without WiFi (the paper
// of the morning is on the cube). Only a new cube (nothing saved) waits on the WiFi screen.
Screen* newsStart() {
  newsButtons();
  char ss[1][33];
  if (S.net == NET_UP || (netSaved(ss, 1) > 0 && fsSize("/c/apps/" NEWS_APP ".js") > 0)) return makeWebApp(NEWS_APP, "NEWS");
  return new NewsGate();
}

// ------------------------------------------------------------------ the day's paper, kept on the cube (1.1)
// Every morning from 06:05, and whenever there's WiFi while the paper on the cube is older than it should be, it
// downloads the whole day into C:\appdata\news\: the paper (day.json), the weather for 7 days (wx.json, hour by hour),
// the game of the day and the pictures (2026-11-30_<name>). The NEWS app reads them from there: after the morning the
// cube works the whole day without WiFi. It runs with the screen off too; with "WiFi while the screen is off: OFF"
// (SETUP > POWER) it turns WiFi on for it and off again. The weather again every 2 hours while there's WiFi.
// With an SD card in, every paper is also kept on it: A:\NEWS\2026-11-30\ (C: keeps only the last one).
#define NDIR "/c/appdata/" NEWS_APP
static char haveDate[11] = "", gotDate[11] = "";
static char lat[12] = "52.149", lon[12] = "12.846";
static bool started = false, dlMine = false, wokeWifi = false;
static int phase = 0;                           // 0 waiting, 1 the paper, 2 its files, 3 the weather
static bool dayRun = false;
static std::vector<std::string> files, arch;    // still to download; still to copy to the SD card
static size_t fi = 0; static int tries = 0;
static uint32_t nextTry = 0, wxAt = 0, wxNext = 0, wakeAt = 0, tickAt = 0;

// "/news/days/2026-11-30/sport.pic" -> "2026-11-30_sport.pic" (the NEWS app makes the same names)
static bool cacheName(const char* path, char* out, size_t n) {
  while (*path == '/') path++;
  if (!strncmp(path, "news/days/", 10)) path += 10;
  size_t k = strlen(path); if (!k || k >= n || k > 48 || path[0] == '.') return false;
  for (size_t i = 0; i <= k; i++) {
    char ch = path[i] == '/' ? '_' : path[i];
    if (ch && !((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '.' || ch == '_' || ch == '-')) return false;
    out[i] = ch;
  }
  return true;
}
// the next "key": "value" (a string) after s; nullptr = no more
static const char* jstr(const char* s, const char* key, std::string& out) {
  char k[24]; snprintf(k, sizeof(k), "\"%s\"", key);
  for (const char* p = strstr(s, k); p; p = strstr(p + 1, k)) {
    const char* q = p + strlen(k); while (*q == ' ' || *q == '\n' || *q == '\r' || *q == '\t') q++;
    if (*q != ':') continue;
    q++; while (*q == ' ' || *q == '\n' || *q == '\r' || *q == '\t') q++;
    if (*q != '"') continue;
    const char* e = strchr(q + 1, '"'); if (!e) return nullptr;
    out.assign(q + 1, e - q - 1);
    return e + 1;
  }
  return nullptr;
}
static void jnum(const char* s, const char* key, char* out, size_t n) {
  char k[24]; snprintf(k, sizeof(k), "\"%s\"", key);
  const char* p = strstr(s, k); if (!p) return;
  p += strlen(k); while (*p == ' ' || *p == ':') p++;
  size_t i = 0; while (i + 1 < n && ((*p >= '0' && *p <= '9') || *p == '.' || *p == '-')) out[i++] = *p++;
  if (i) out[i] = 0;
}
// read a paper: its date, the place for the weather and the files it uses (pictures, the game)
static bool readPaper(const char* path, char* date, std::vector<std::string>* need) {
  long sz = fsSize(path); if (sz <= 0 || sz > 400000) return false;
  char* b = (char*)malloc(sz + 1); if (!b) return false;
  size_t n = 0; bool ok = fsRead(path, (uint8_t*)b, sz, n); b[ok ? n : 0] = 0;
  std::string v;
  ok = ok && jstr(b, "date", v) && v.size() == 10;
  if (ok) {
    snprintf(date, 11, "%s", v.c_str());
    if (const char* pl = strstr(b, "\"place\"")) { jnum(pl, "lat", lat, sizeof(lat)); jnum(pl, "lon", lon, sizeof(lon)); }
    if (need) {
      need->clear();
      for (const char* k : {"pic", "file"})
        for (const char* p = jstr(b, k, v); p; p = jstr(p, k, v)) if (v.size() > 1 && v[0] == '/') need->push_back(v);
    }
  }
  free(b);
  return ok;
}
static bool startDl(const std::string& path, const char* name) {
  if (S.dlState == 1) return false;              // somebody else's download: after that
  char f[96]; snprintf(f, sizeof(f), NDIR "/%s", name);
  fsMkdir("/c/appdata"); fsMkdir(NDIR);
  S.dlState = 0;
  netDownload(path.c_str(), f);
  if (S.dlState == 0) return false;               // the download line is busy
  dlMine = true;
  return true;
}
static void tellApp() { if (jsRunning() && !strcmp(jsAppId(), NEWS_APP)) jsMsg("{\"cmd\":\"synced\"}"); }
static void wifiBack() {                          // WiFi off again if it was off (screen off, WiFi OFF then)
  if (!wokeWifi) return;
  wokeWifi = false;
  if (!uiAwake()) netSleepMode(cfg.aodWifi);
}
static void finished(bool ok) {
  uint32_t now = msNow();
  if (dayRun) {
    if (ok) {
      fsRemove(NDIR "/day.json");
      ok = fsRename(NDIR "/day.new", NDIR "/day.json");
    }
    if (ok) {
      snprintf(haveDate, sizeof(haveDate), "%s", gotDate);
      printf("[paper] the paper of %s is on the cube\n", haveDate);
      // C: keeps the newest paper only. SD card in: every paper goes to A:\NEWS\<date>\ too
      FileEnt* e = (FileEnt*)malloc(sizeof(FileEnt) * 96);
      int k = e ? fsList(NDIR, e, 96) : 0;
      arch.clear();
      for (int i = 0; i < k; i++) {
        const char* n = e[i].name;
        bool dated = strlen(n) > 11 && n[4] == '-' && n[7] == '-' && (n[10] == '_' || n[10] == '.');   // 2026-11-30_x.pic, 2026-11-30.js
        if (dated && strncmp(n, haveDate, 10)) { char p[96]; snprintf(p, sizeof(p), NDIR "/%s", n); fsRemove(p); }
        else if (dated) arch.push_back(n);
      }
      if (e) free(e);
      arch.push_back("day.json"); arch.push_back("wx.json");
      if (!S.sd && !sdMount()) arch.clear();
      // (not today's paper yet, e.g. 05:30: nextTry stays at 10 minutes after the start)
    } else nextTry = now + 5 * 60000;
  } else if (!ok) wxNext = now + 10 * 60000;
  if (ok) tellApp();
  phase = 0; dayRun = false; files.clear(); fi = 0;
  wifiBack();
}
static void stepDone(bool ok) {
  if (phase == 1) {
    if (!ok || !readPaper(NDIR "/day.new", gotDate, &files)) { finished(false); return; }
    phase = 2; fi = 0; tries = 0;
  } else if (phase == 2) {
    if (ok || ++tries >= 3) { fi++; tries = 0; }       // a picture that won't come: the paper without it
  } else if (phase == 3) {
    if (ok) wxAt = msNow();
    finished(dayRun ? true : ok);                       // no weather: the paper still counts (the weather comes later)
  }
}
static void stepNext() {
  if (phase == 2) {
    for (; fi < files.size(); fi++) {
      char nm[56];
      if (!cacheName(files[fi].c_str(), nm, sizeof(nm))) continue;
      char f[120]; snprintf(f, sizeof(f), NDIR "/%s", nm);
      if (fsSize(f) > 0) continue;                       // already here
      startDl(files[fi] + "?d=" + gotDate, nm);
      return;
    }
    phase = 3;
  }
  if (phase == 3) startDl(std::string("/api/news/weather?lat=") + lat + "&lon=" + lon, "wx.json");
}

// The app itself (public/cube/apps/news.js) is kept on the cube too (C:\apps\news.js) and opens before WiFi is
// up. So once apps.json is here: a newer version on error.blue is downloaded, and the paper restarts with it, at
// once in the first 3 minutes after the start, else the next time the screen goes off. apps.json again every 6 hours.
static int appSt = 0;                 // 0 check, 1 downloading, 2 restart the paper with it
static uint32_t appAt = 0, appsAskAt = 0;
static void newsApp(uint32_t now) {
  if (appSt == 1) {
    int st = netAppGet(NEWS_APP);
    if (st == 2) { appSt = 2; printf("[paper] the new NEWS app is on the cube\n"); }
    else if (st < 0) { appSt = 0; appAt = now + 10 * 60000; }
    return;
  }
  if (appSt == 2) {
    if (now > 180000 && uiAwake()) return;               // not in the middle of reading: at the next screen-off
    appSt = 0;
    if (jsRunning() && !strcmp(jsAppId(), NEWS_APP)) { uiBack(); uiOpen(makeWebApp(NEWS_APP, "NEWS")); }
    return;
  }
  if (S.net != NET_UP || (int32_t)(now - appAt) < 0) return;
  appAt = now + 5000;
  if (!appsAskAt || now - appsAskAt > 6 * 3600000UL) { appsAskAt = now | 1; netAppsRefresh(); }
  int k = netAppNewer(NEWS_APP);
  if (k < 0) netAppsRefresh();                             // (at most once a minute)
  else if (k == 1) { netAppRefetch(NEWS_APP); appSt = 1; }
}

// from loop() (NewsCube.ino), also with the screen off
void newsLoop() {
  uint32_t now = msNow();
  if (!started) { started = true; readPaper(NDIR "/day.json", haveDate, nullptr); }
  newsApp(now);
  if (dlMine) {
    if (S.dlState == 1) return;
    dlMine = false; stepDone(S.dlState == 2);
    return;
  }
  if (phase) { stepNext(); return; }
  if (!arch.empty()) {                                   // one file at a time onto the SD card
    char d[48], f[120], t[120];
    snprintf(d, sizeof(d), "/sd/NEWS/%s", haveDate);
    fsMkdir("/sd/NEWS"); fsMkdir(d);
    snprintf(f, sizeof(f), NDIR "/%s", arch.back().c_str());
    snprintf(t, sizeof(t), "%s/%s", d, arch.back().c_str());
    if (fsSize(f) > 0 && fsSize(t) != fsSize(f)) fsCopy(f, t);
    arch.pop_back();
    return;
  }
  if (now - tickAt < 1000) return;
  tickAt = now;
  struct tm t;
  if (!sysLocalTime(t)) return;                          // no clock yet (it comes with WiFi)
  char want[11];
  if (t.tm_hour * 60 + t.tm_min >= 6 * 60 + 5) strftime(want, sizeof(want), "%Y-%m-%d", &t);   // from 06:05: today's
  else { struct tm y = t; y.tm_mday -= 1; y.tm_isdst = -1; mktime(&y); strftime(want, sizeof(want), "%Y-%m-%d", &y); }
  bool dayDue = strcmp(haveDate, want) < 0 && (int32_t)(now - nextTry) >= 0;
  bool wxDue = (!wxAt || now - wxAt > 2 * 3600000UL) && (int32_t)(now - wxNext) >= 0;
  if (!dayDue && !wxDue) { wifiBack(); return; }
  if (!cfg.wifiOn || cfg.offline) return;
  if (S.net != NET_UP) {
    // screen off and its WiFi OFF: on for the paper (not for the weather alone)
    if (dayDue && !uiAwake() && cfg.aodWifi == 2 && !wokeWifi) { wokeWifi = true; wakeAt = now; netSleepMode(1); }
    if (wokeWifi && now - wakeAt > 90000) { nextTry = now + 15 * 60000; wifiBack(); }   // no WiFi here: later again
    return;
  }
  if (S.dlState == 1) return;
  if (dayDue) {
    dayRun = true; phase = 1;
    if (!startDl(std::string("/news/today.json?t=") + std::to_string(now), "day.new")) { phase = 0; dayRun = false; }
    else nextTry = now + 10 * 60000;                     // if this isn't today's paper yet: again in 10 minutes
  } else {
    dayRun = false; phase = 3;
    if (!startDl(std::string("/api/news/weather?lat=") + lat + "&lon=" + lon, "wx.json")) phase = 0;
    else wxNext = now + 10 * 60000;
  }
}
