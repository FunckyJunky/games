// news.cpp: NEWS-CUBE 1.2 is only the paper. No ERROR-DOS: no menu, no apps, no boot text, no effects.
//   NewsHome     the screen at the bottom: the masthead while it starts, then the paper on top of it. Only a cube
//                without a saved WiFi (or without the app yet and no WiFi) shows the WiFi page first.
//   NewsWifi     the WiFi page: the networks it finds (saved first, then the strongest); tap one, type the password.
//   NewsSettings PWR twice (or hold PWR): WiFi, brightness, volume, game sounds, screen off after, updates,
//                restart, turn off.
//   newsLoop()   the morning download (the paper on the cube all day), the newest NEWS app, below.
// The paper itself is the NEWS web app (public/cube/apps/news.js); firmware updates come from
// /news/flash/firmware.json and install by themselves while the screen is off.
#include "../ui/ui.h"
#include <string.h>
#include <stdio.h>
#include <string>
#include <vector>
#include "../js/jsapp.h"
#include "../net/net.h"

Screen* makeWebApp(const char* id, const char* name);     // apps_media.cpp
extern const uint16_t OFF_SECS[];                        // apps_core.cpp

// ------------------------------------------------------------------ the paper's look
static uint16_t P_PAPER, P_PAPER2, P_INK, P_INK2, P_INK3, P_RED;
static void pcol() { P_PAPER = rgb(0xefe6cf); P_PAPER2 = rgb(0xe0d5b9); P_INK = rgb(0x1c1a16); P_INK2 = rgb(0x6b6355); P_INK3 = rgb(0xb3a993); P_RED = rgb(0xa3281f); }
enum { F_BODY, F_ITAL, F_BOLD, F_HEAD, F_MAST, F_BIG };
static void pt(const char* t, int x, int y, uint16_t c, int f, int a = 0) { paperText(t, x, y, c, f, a); }
static void prule(int x, int y, int w, int t = 1, uint16_t c = 0) { fillRect(x, y, w, t, c ? c : P_INK); }
static void pbtn(int x, int y, int w, int h, const char* l, bool on, uint16_t c = 0) {
  if (!c) c = P_INK;
  if (on) { fillRect(x, y, w, h, c); pt(l, x + w / 2, y + (h - 24) / 2, P_PAPER, F_BOLD, 1); }
  else { rect(x, y, w, h, c); rect(x + 1, y + 1, w - 2, h - 2, c); pt(l, x + w / 2, y + (h - 24) / 2, c, F_BOLD, 1); }
}
static bool inBox(const Ev& e, int x, int y, int w, int h) { return e.x >= x - 6 && e.x < x + w + 6 && e.y >= y - 6 && e.y < y + h + 6; }
static void pfit(char* t, int f, int w) {            // cut with … to fit
  if (paperWidth(t, f) <= w) return;
  size_t n = strlen(t);
  while (n > 1) { n--; while (n > 1 && (t[n] & 0xC0) == 0x80) n--; t[n] = 0; char b[96]; snprintf(b, sizeof(b), "%s…", t); if (paperWidth(b, f) <= w) { strcpy(t, b); return; } }
}
static void masthead(int y = 0) {
  pt("The Daily Cube", 240, y, P_INK, F_MAST, 1);
  prule(30, y + 61, 420, 3); prule(30, y + 66, 420, 1);
}
static void section(const char* l, int y, const char* right = nullptr) {
  int w = paperWidth(l, F_BOLD);
  pt(l, 30, y, P_INK, F_BOLD);
  int rw = right ? paperWidth(right, F_ITAL) : 0;
  prule(30 + w + 8, y + 12, 420 - w - 16 - (rw ? rw + 8 : 0), 1);
  if (right) pt(right, 450, y - 1, P_INK2, F_ITAL, 2);
}
static void bars(int x, int y, int rssi, uint16_t c) {   // WiFi strength
  int n = rssi > -55 ? 4 : rssi > -67 ? 3 : rssi > -78 ? 2 : 1;
  for (int b = 0; b < 4; b++) { int h = 6 + b * 5; if (b < n) fillRect(x + b * 9, y + 22 - h, 6, h, c); else rect(x + b * 9, y + 22 - h, 6, h, P_INK3); }
}
static bool paperReady() { char ss[1][33]; return S.net == NET_UP || (netSaved(ss, 1) > 0 && fsSize("/c/apps/" NEWS_APP ".js") > 0); }

// ------------------------------------------------------------------ the WiFi page
struct NewsWifi : Screen {
  bool root;                      // true: the cube has no WiFi yet (no way back: it's the way in)
  WifiNet nets[16]; int nn = -1, sel = 0, top = 0;
  int mode = 0;                   // 0 pick, 1 connecting
  uint32_t joinAt = 0, scanAt = 0;
  char joining[33] = "", failMsg[80] = "";
  explicit NewsWifi(bool r) : root(r) {}
  const char* name() override { return "WIFI"; }
  bool fullScreen() override { return true; }
  bool plain() override { return true; }
  bool keepAwake() override { return true; }
  bool noSwipeBack() override { return root; }
  void enter() override { pcol(); if (S.net == NET_JOINING && root) { mode = 1; joinAt = msNow(); snprintf(joining, sizeof(joining), "%s", S.ssid); } else scan(); }
  void leave() override { netHold = false; }
  void scan() {
    netHold = true; mode = 0;
    if (cfg.offline) { cfg.offline = 0; cfgSave(); netOffline(false); }
    if (!cfg.wifiOn || S.net == NET_OFF) { cfg.wifiOn = 1; cfgSave(); netWifi(true); }
    if (S.net != NET_UP) netStopTrying();
    nn = -1; sel = 0; top = 0; scanAt = msNow(); netScan();
    uiDirty();
  }
  void join(const char* ssid, const char* pass) {
    netHold = true;
    snprintf(joining, sizeof(joining), "%s", ssid); failMsg[0] = 0;
    netJoin(ssid, pass);
    mode = 1; joinAt = msNow(); uiDirty();
  }
  void pick(int i) {
    if (i < 0 || i >= nn) return;
    std::string ss = nets[i].ssid; bool saved = nets[i].saved;
    if (nets[i].open) { join(ss.c_str(), ""); return; }
    kbOpen(saved ? "PASSWORD (EMPTY = THE SAVED ONE)" : "PASSWORD", "", 63, [this, ss, saved](const char* p) {
      if (!p[0] && !saved) { toast("TYPE THE PASSWORD"); return; }
      join(ss.c_str(), p[0] ? p : nullptr);
    }, false);
  }
  void failed(const char* why) { snprintf(failMsg, sizeof(failMsg), "%s: %s", joining, why && why[0] ? why : "couldn't connect"); scan(); }
  void tick() override {
    uint32_t now = msNow();
    if (mode == 1) {
      if (S.net == NET_UP && !strcmp(S.ssid, joining)) { netHold = false; uiBack(); return; }   // the paper comes next
      bool bad = S.net == NET_FAIL || S.net == NET_NOSAVED || now - joinAt > 25000 || (netReason()[0] && now - joinAt > 7000);
      if (bad) { char why[40]; snprintf(why, sizeof(why), "%s", netReason()); netStopTrying(); failed(why); }
    } else if (nn < 0) {
      int k = netScanResults(nets, 16);
      if (k >= 0) {
        nn = k;
        for (int a = 0; a < nn; a++) for (int b = a + 1; b < nn; b++)
          if ((nets[b].saved && !nets[a].saved) || (nets[b].saved == nets[a].saved && nets[b].rssi > nets[a].rssi)) { WifiNet t = nets[a]; nets[a] = nets[b]; nets[b] = t; }
        uiDirty();
      } else if (now - scanAt > 12000) scan();
    } else if (nn == 0 && now - scanAt > 6000) scan();
    redrawIn(250);
  }
  static const int WROW = 50, WY0 = 150, WROWS = 5;
  void draw() override {
    gfxClearTo(P_PAPER);
    masthead();
    pt("Pick your WiFi", 30, 72, P_INK, F_HEAD);
    uint32_t now = msNow();
    if (mode == 1) {
      char t[64]; snprintf(t, sizeof(t), "Connecting to %s", joining);  pfit(t, F_BODY, 420);
      pt(t, 240, 200, P_INK, F_BODY, 1);
      int k = (now / 300) % 4; char d[8] = ""; for (int i = 0; i < k; i++) strcat(d, ".");
      pt(d, 240, 232, P_INK, F_HEAD, 1);
      int pct = (int)((now - joinAt) * 100 / 20000); if (pct > 100) pct = 100;
      rect(60, 290, 360, 14, P_INK); fillRect(62, 292, 356 * pct / 100, 10, P_INK);
      pt("then the paper opens", 240, 320, P_INK2, F_ITAL, 1);
      pbtn(150, 392, 180, 42, "OTHER WIFI", false);
      return;
    }
    if (failMsg[0]) { char f[80]; snprintf(f, sizeof(f), "%s", failMsg); pfit(f, F_ITAL, 420); pt(f, 30, 112, P_RED, F_ITAL); }
    else pt(nn > 0 ? "tap yours, then type its password" : "", 30, 112, P_INK2, F_ITAL);
    prule(30, WY0 - 6, 420);
    if (nn < 0) { int k = (now / 300) % 4; char b[24] = "looking for WiFi"; for (int i = 0; i < k; i++) strcat(b, "."); pt(b, 240, 250, P_INK2, F_ITAL, 1); }
    else if (nn == 0) { pt("No WiFi found", 240, 230, P_INK, F_HEAD, 1); pt("looking again…", 240, 270, P_INK2, F_ITAL, 1); }
    else {
      for (int r = 0; r < WROWS && top + r < nn; r++) {
        int i = top + r, y = WY0 + r * WROW; const WifiNet& n = nets[i];
        bool on = i == sel;
        if (on) fillRect(24, y, 432, WROW - 4, P_PAPER2);
        char t[40]; snprintf(t, sizeof(t), "%s", n.ssid); pfit(t, F_BOLD, 280);
        pt(t, 34, y + 11, P_INK, F_BOLD);
        if (n.saved) pt("saved", 34 + paperWidth(t, F_BOLD) + 10, y + 12, P_INK2, F_ITAL);
        if (!n.open) { rect(376, y + 18, 14, 12, P_INK); rect(379, y + 11, 8, 8, P_INK); }
        bars(402, y + 10, n.rssi, P_INK);
        prule(30, y + WROW - 3, 420, 1, P_INK3);
      }
      if (nn > WROWS) { char m[24]; snprintf(m, sizeof(m), "%d–%d of %d", top + 1, top + WROWS < nn ? top + WROWS : nn, nn); pt(m, 450, 112, P_INK2, F_ITAL, 2); }
    }
    if (!root) pbtn(30, 412, 140, 40, "« BACK", false);
    pbtn(root ? 150 : 310, 412, root ? 180 : 140, 40, "SCAN AGAIN", false);
  }
  bool ev(const Ev& e) override {
    if (mode == 1) {
      if ((e.t == EV_TAP && inBox(e, 150, 392, 180, 42)) || (e.t == EV_KEY && e.key == K_BACK)) { netStopTrying(); scan(); return true; }
      return true;
    }
    if (e.t == EV_TAP) {
      if (!root && inBox(e, 30, 412, 140, 40)) { uiBack(); return true; }
      if (inBox(e, root ? 150 : 310, 412, root ? 180 : 140, 40)) { failMsg[0] = 0; scan(); return true; }
      if (nn > 0 && e.y >= WY0 && e.y < WY0 + WROWS * WROW) { int i = top + (e.y - WY0) / WROW; if (i < nn) { sel = i; pick(i); } return true; }
      return true;
    }
    if (e.t == EV_SWIPE && nn > WROWS) {
      if (e.dir == SW_UP) top = top + WROWS < nn ? top + WROWS : top;
      if (e.dir == SW_DOWN) top = top - WROWS > 0 ? top - WROWS : 0;
      uiDirty(); return true;
    }
    if (e.t == EV_KEY && nn > 0) {
      if (e.key == K_NEXT) sel = (sel + 1) % nn;
      else if (e.key == K_PREV) sel = (sel + nn - 1) % nn;
      else if (e.key == K_OK) pick(sel);
      else if (e.key == K_BACK && !root) { uiBack(); return true; }
      if (sel < top) top = sel; if (sel >= top + WROWS) top = sel - WROWS + 1;
      uiDirty(); return true;
    }
    return true;
  }
};

// ------------------------------------------------------------------ SETTINGS → SD card: make it FAT32 (1.3.1)
// The cube reads FAT32 cards only; most cards of 64 GB and more come as exFAT. This erases the card and formats it
// (sdFormat(), in a task of its own: about half a minute on 128 GB), then today's paper goes onto it.
static void archAgain();                 // below
struct NewsSdFormat : Screen {
  int fmtRes = 0;                        // 0 asking, 1 formatting, 2 done, 3 failed
  int sel = 1;                           // 0 FORMAT / TRY AGAIN, 1 CANCEL / BACK (CANCEL first: it erases)
  uint32_t t0 = 0, took = 0;
  const char* name() override { return "SDCARD"; }
  bool fullScreen() override { return true; }
  bool plain() override { return true; }
  bool keepAwake() override { return fmtRes == 1; }
  bool noSwipeBack() override { return true; }
  bool looked = false;
  void enter() override { pcol(); if (sdFormatState() == 1) fmtRes = 1; }
  void tick() override {
    if (!looked && fmtRes == 0) { looked = true; if (!S.sd) { sdMount(); uiDirty(); } }   // a card put in since the start
    if (fmtRes != 1) return;
    int k = sdFormatState();
    if (k == 1) { redrawIn(200); return; }
    fmtRes = k == 2 ? 2 : 3; took = (msNow() - t0) / 1000 + 1;
    if (fmtRes == 2) archAgain();
    sel = fmtRes == 2 ? 1 : 0; uiDirty();
  }
  void go() {
    if (fmtRes == 1) return;
    t0 = msNow(); took = 0;
    fmtRes = sdFormatStart() ? 1 : 3;
    uiDirty();
  }
  static const int BY = 316, BH = 56;
  void draw() override {
    gfxClearTo(P_PAPER);
    masthead();
    section("SD CARD", 74, fmtRes == 1 ? nullptr : S.sd ? S.sdInfo : "can't read it");
    if (fmtRes == 0) {
      pt("Format it as FAT32?", 240, 122, P_INK, F_HEAD, 1);
      pt("The cube can only read FAT32 cards.", 240, 180, P_INK2, F_BODY, 1);
      pt("Big cards often come as exFAT.", 240, 208, P_INK2, F_BODY, 1);
      pt("Everything on the card is erased.", 240, 252, P_RED, F_BOLD, 1);
      pbtn(60, BY, 170, BH, "FORMAT", sel == 0, P_RED);
      pbtn(250, BY, 170, BH, "CANCEL", sel == 1);
    } else if (fmtRes == 1) {
      uint32_t ms = msNow() - t0;
      int k = (ms / 300) % 4; char d[24] = "Formatting"; for (int i = 0; i < k; i++) strcat(d, ".");
      pt(d, 240, 140, P_INK, F_HEAD, 1);
      pt("about half a minute", 240, 200, P_INK2, F_ITAL, 1);
      pt("leave the card in", 240, 228, P_INK2, F_ITAL, 1);
      rect(60, 280, 360, 16, P_INK);
      int x = (int)(ms / 6 % 560); if (x > 280) x = 560 - x;                  // a block going to and fro
      fillRect(62 + x, 282, 76, 12, P_INK);
      char t[16]; snprintf(t, sizeof(t), "%u s", (unsigned)(ms / 1000)); pt(t, 240, 310, P_INK3, F_ITAL, 1);
    } else if (fmtRes == 2) {
      pt("Done", 240, 122, P_INK, F_HEAD, 1);
      char t[48]; snprintf(t, sizeof(t), "%s · FAT32", S.sdInfo); pt(t, 240, 180, P_INK, F_BODY, 1);
      pt("Every morning's paper is kept on it now.", 240, 220, P_INK2, F_ITAL, 1);
      char w[24]; snprintf(w, sizeof(w), "took %u s", (unsigned)took); pt(w, 240, 250, P_INK3, F_ITAL, 1);
      pbtn(150, BY, 180, BH, "« BACK", true);
    } else {
      pt("That didn't work", 240, 122, P_RED, F_HEAD, 1);
      pt("Is the card in all the way?", 240, 180, P_INK, F_BODY, 1);
      pt("Take it out, put it back, try again.", 240, 210, P_INK2, F_BODY, 1);
      pbtn(60, BY, 170, BH, "TRY AGAIN", sel == 0, P_RED);
      pbtn(250, BY, 170, BH, "« BACK", sel == 1);
    }
    if (fmtRes != 1) pt(fmtRes == 2 ? "hold + back" : "- / + choose · hold + press", 240, 446, P_INK3, F_ITAL, 1);
  }
  void press(int which) {
    if (fmtRes == 2 || which == 1) { uiBack(); return; }
    go();
  }
  bool ev(const Ev& e) override {
    if (fmtRes == 1) return true;                        // nothing until it's done
    if (e.t == EV_TAP) {
      if (fmtRes == 2) { if (inBox(e, 150, BY, 180, BH)) press(1); return true; }
      if (inBox(e, 60, BY, 170, BH)) { sel = 0; press(0); }
      else if (inBox(e, 250, BY, 170, BH)) { sel = 1; press(1); }
      return true;
    }
    if (e.t == EV_KEY) {
      if (e.key == K_NEXT || e.key == K_PREV) { if (fmtRes != 2) sel = !sel; }
      else if (e.key == K_OK) press(fmtRes == 2 ? 1 : sel);
      else if (e.key == K_BACK) uiBack();
      uiDirty(); return true;
    }
    if (e.t == EV_SWIPE && e.dir == SW_RIGHT) { uiBack(); return true; }
    return true;
  }
};

// ------------------------------------------------------------------ the settings (PWR twice, or hold PWR)
int netAppNewer(const char* id);
struct NewsSettings : Screen {
  int sel = 0;
  static const int N = 10;         // WiFi, brightness, volume, game sounds, screen off, updates, SD card, restart, turn off, back
  const char* name() override { return "SETTINGS"; }
  bool fullScreen() override { return true; }
  bool plain() override { return true; }
  bool keepAwake() override { return S.upd == UPD_LOADING; }
  void enter() override { pcol(); }
  void tick() override { redrawIn(S.upd == UPD_LOADING || S.upd == UPD_CHECKING ? 200 : 1000); }
  int rowY(int i) { return 108 + i * 33; }
  bool wrapKey = false;            // hold +: brightness / volume go up and round
  void act(int i, int dir) {
    if (i == 0) { uiOpen(new NewsWifi(false)); return; }
    if (i == 1) { int b = cfg.bright + dir * 10; if (wrapKey && b > 100) b = 10; cfg.bright = b < 10 ? 10 : b > 100 ? 100 : b; sysBrightness(uiBrightNow()); cfgSave(); }
    if (i == 2) { int v = cfg.vol + dir * 10; if (wrapKey && v > 100) v = 0; cfg.vol = v < 0 ? 0 : v > 100 ? 100 : v; cfgSave(); tone(660, 90); }
    if (i == 3) { cfg.sounds = !cfg.sounds; cfgSave(); if (cfg.sounds) snd(SND_BEEP); }
    if (i == 4) { int n = 8, k = (cfg.offIdx + dir + n) % n; cfg.offIdx = k; cfgSave(); }
    if (i == 5) { if (S.upd == UPD_NEW) netUpdateInstall(); else if (S.upd != UPD_LOADING) netUpdateCheck(); }
    if (i == 6) { uiOpen(new NewsSdFormat()); return; }
    if (i == 7) { toast("RESTARTING..."); sysRestart(); }
    if (i == 8) sysPowerOff();
    if (i == 9) uiBack();
    uiDirty();
  }
  void level(int y, int pct) {     // - ▮▮▮▮▮▯▯▯▯▯ + and the %
    for (int k = 0; k < 10; k++) { int x = 296 + k * 12; if (k < (pct + 5) / 10) fillRect(x, y + 8, 8, 14, P_INK); else rect(x, y + 8, 8, 14, P_INK3); }
    pt("-", 282, y, P_INK2, F_BOLD, 1); pt("+", 425, y, P_INK2, F_BOLD, 1);
    char b[8]; snprintf(b, sizeof(b), "%d%%", pct); pt(b, 270, y + 1, P_INK2, F_ITAL, 2);
  }
  void draw() override {
    gfxClearTo(P_PAPER);
    masthead();
    section("SETTINGS", 74, "NEWS-CUBE " CUBE_VERSION);
    char v[64];
    for (int i = 0; i < N; i++) {
      int y = rowY(i); bool on = i == sel;
      if (on) fillRect(24, y - 3, 432, 31, P_PAPER2);
      static const char* L[N] = {"WiFi", "Brightness", "Volume", "Game sounds", "Screen off after", "Updates", "SD card", "Restart", "Turn off", "« Back to the paper"};
      pt(L[i], 34, y + 1, i == 8 ? P_RED : P_INK, i == 9 ? F_ITAL : F_BOLD);
      v[0] = 0;
      if (i == 0) snprintf(v, sizeof(v), "%s »", S.net == NET_UP ? S.ssid : "not connected");
      if (i == 1) level(y, cfg.bright);
      if (i == 2) { if (cfg.vol) level(y, cfg.vol); else { pt("-", 282, y, P_INK2, F_BOLD, 1); pt("silent", 360, y + 1, P_RED, F_ITAL, 1); pt("+", 425, y, P_INK2, F_BOLD, 1); } }
      if (i == 3) snprintf(v, sizeof(v), "« %s »", cfg.sounds ? "on" : "off");
      if (i == 4) { int sx = OFF_SECS[cfg.offIdx]; if (!sx) snprintf(v, sizeof(v), "« never »"); else if (sx < 60) snprintf(v, sizeof(v), "« %d seconds »", sx); else snprintf(v, sizeof(v), "« %d min »", sx / 60); }
      if (i == 5) {
        if (S.upd == UPD_NEW) snprintf(v, sizeof(v), "install %s »", S.updVer);
        else if (S.upd == UPD_LOADING) snprintf(v, sizeof(v), "installing %d%%", S.updPct);
        else if (S.upd == UPD_CHECKING) snprintf(v, sizeof(v), "checking…");
        else if (S.upd == UPD_FAIL) snprintf(v, sizeof(v), "failed · check again »");
        else if (S.upd == UPD_LATEST) snprintf(v, sizeof(v), "up to date »");
        else snprintf(v, sizeof(v), "check now »");
      }
      if (i == 6) snprintf(v, sizeof(v), S.sd ? "%s »" : "can't read it · format »", S.sdInfo);
      if (v[0]) { pfit(v, F_ITAL, 230); pt(v, 446, y + 1, i == 5 && S.upd == UPD_NEW ? P_RED : P_INK2, F_ITAL, 2); }
      prule(30, y + 29, 420, 1, P_INK3);
    }
    pt("- / + choose · hold + change · hold - back", 240, 446, P_INK3, F_ITAL, 1);
  }
  bool ev(const Ev& e) override {
    if (e.t == EV_TAP) {
      for (int i = 0; i < N; i++) {
        int y = rowY(i);
        if (e.y >= y - 3 && e.y < y + 30) {
          sel = i; wrapKey = false;
          int dir = (i == 1 || i == 2) ? (e.x < 360 ? -1 : 1) : (i == 4 && e.x < 240 ? -1 : 1);
          act(i, dir); return true;
        }
      }
      return true;
    }
    if (e.t == EV_KEY) {
      if (e.key == K_NEXT) sel = (sel + 1) % N;
      else if (e.key == K_PREV) sel = (sel + N - 1) % N;
      else if (e.key == K_OK) { wrapKey = true; act(sel, 1); wrapKey = false; }
      else if (e.key == K_BACK) uiBack();
      uiDirty(); return true;
    }
    if (e.t == EV_SWIPE && e.dir == SW_RIGHT) { uiBack(); return true; }
    return true;
  }
};
void newsSettingsOpen() {
  Screen* c = uiCurrent();
  if (c && (!strcmp(c->name(), "SETTINGS") || !strcmp(c->name(), "WIFI"))) return;
  uiOpen(new NewsSettings());
}

// ------------------------------------------------------------------ the screen at the bottom
// NEWS-CUBE's look, set once (1.1: buttons; 1.2: no ERROR-DOS effects; SETTINGS can change brightness etc.):
//   - / +          the previous / next page of the paper
//   PWR            screen off / on (the touch screen is off with it: only a button wakes it)
//   PWR twice, hold PWR   SETTINGS
static void newsDefaults() {
  if (cfg.newsSetup < 1) {
    cfg.tapWake = 0;
    cfg.btnAct[0][0] = BA_PREV; cfg.btnAct[1][0] = BA_NEXT;
    cfg.btnAct[2][0] = BA_SCREEN; cfg.btnAct[2][1] = BA_SETUP; cfg.btnAct[2][2] = BA_POWER;
    if (!cfg.btnDouble) cfg.btnDouble = 30;
  }
  if (cfg.newsSetup < 2) {
    cfg.glow = 0; cfg.scan = 0; cfg.glitch = 0; cfg.boot = 2; cfg.crt = 0; cfg.aod = 0; cfg.intro = 0;
    cfg.holo = 0; cfg.lens = 0; cfg.fringe = 0; cfg.anim = 0; cfg.parallax = 0; cfg.wallPic[0] = 0;
    cfg.clicks = 0; cfg.chatBeep = 0; cfg.online = 0; cfg.link = 0; cfg.updAsk = 0; cfg.autoUpd = 1;
    cfg.btnAct[2][1] = BA_SETUP; cfg.btnAct[2][2] = BA_POWER; cfg.tapWake = 0;
    cfg.newsSetup = 2;
    cfgSave();
  }
}
struct NewsHome : Screen {
  uint32_t bornAt = 0, backAt = 0; bool asked = false;
  const char* name() override { return "NEWS"; }
  bool fullScreen() override { return true; }
  bool plain() override { return true; }
  bool keepAwake() override { return true; }
  bool noSwipeBack() override { return true; }
  void enter() override { pcol(); if (!bornAt) bornAt = msNow(); backAt = msNow(); }
  void tick() override {
    uint32_t now = msNow();
    if (now - bornAt < 1200 || now - backAt < 300) { redrawIn(100); return; }      // the masthead for a moment
    if (paperReady()) { uiOpen(makeWebApp(NEWS_APP, "NEWS")); return; }
    char ss[1][33];
    if (netSaved(ss, 1) > 0 && (S.net == NET_JOINING || now - bornAt < 20000)) { redrawIn(200); return; }   // saved WiFi: give it a moment
    uiOpen(new NewsWifi(true));
  }
  void draw() override {
    gfxClearTo(P_PAPER);
    masthead(150);
    pt("the news, the weather, a game a day", 240, 226, P_INK2, F_ITAL, 1);
    uint32_t now = msNow(); int k = (now / 300) % 4; char d[40] = "";
    if (S.net == NET_JOINING) snprintf(d, sizeof(d), "connecting to %s", S.ssid);
    else snprintf(d, sizeof(d), "%s", paperReady() ? "opening the paper" : "starting");
    for (int i = 0; i < k; i++) strcat(d, ".");
    pt(d, 240, 300, P_INK, F_BODY, 1);
    pt("NEWS-CUBE " CUBE_VERSION, 240, 440, P_INK3, F_ITAL, 1);
  }
};
Screen* newsStart() { newsDefaults(); return new NewsHome(); }

// ------------------------------------------------------------------ the day's paper, kept on the cube (1.1)
// Every morning from 06:05, and whenever there's WiFi while the paper on the cube is older than it should be, it
// downloads the whole day into C:\appdata\news\: the paper (day.json), the weather for 7 days (wx.json, hour by hour),
// the game of the day and the pictures (2026-11-30_<name>). The NEWS app reads them from there: after the morning the
// cube works the whole day without WiFi. It runs with the screen off too; with "WiFi while the screen is off: OFF"
// (SETUP > POWER) it turns WiFi on for it and off again. The weather again every 2 hours while there's WiFi.
// With an SD card in, every paper is also kept on it: A:\NEWS\2026-11-30\ (C: keeps only the last one).
#define NDIR "/c/appdata/" NEWS_APP
static char haveDate[11] = "", gotDate[11] = "";
static bool fillDue = false;                    // the paper on the cube misses some of its files (e.g. the voices)
static char lat[12] = "52.149", lon[12] = "12.846";
static bool started = false, dlMine = false, wokeWifi = false;
static int phase = 0;                           // 0 waiting, 1 the paper, 2 its files, 3 the weather
static bool dayRun = false;
static std::vector<std::string> files, arch;    // still to download; still to copy to the SD card
static size_t fi = 0; static int tries = 0;
static uint32_t nextTry = 0, wxAt = 0, wxNext = 0, wakeAt = 0, tickAt = 0;

// "/news/days/2026-11-30/sport.pic?d=..." -> "2026-11-30_sport.pic" (the NEWS app makes the same names);
// "/api/news/say?d=2026-11-30&id=sport" -> "2026-11-30_sport.mp3"
static bool cacheName(const char* path, char* out, size_t n) {
  if (!strncmp(path, "/api/news/say?d=", 16)) {
    const char* d = path + 16; const char* id = strstr(path, "&id=");
    if (!id || strlen(d) < 10) return false;
    snprintf(out, n, "%.10s_%s.mp3", d, id + 4);
    return strlen(out) <= 48;
  }
  char cut[160]; snprintf(cut, sizeof(cut), "%s", path); if (char* q = strchr(cut, '?')) *q = 0;
  path = cut;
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
        for (const char* p = jstr(b, k, v); p; p = jstr(p, k, v)) if (v.size() > 1 && v[0] == '/') need->push_back(v + "?d=" + date);
      // every story read aloud (1.2): error.blue makes it once (a man's voice, sometimes a woman's) -> DATE_<id>.mp3
      for (const char* p = jstr(b, "id", v); p; p = jstr(p, "id", v))
        if (!v.empty() && v.size() < 40 && v.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") == std::string::npos)
          need->push_back(std::string("/api/news/say?d=") + date + "&id=" + v);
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
static void archAgain() {               // a card just formatted (or put in): today's paper onto it too
  if (!haveDate[0] || !S.sd) return;
  FileEnt* e = (FileEnt*)malloc(sizeof(FileEnt) * 96);
  int k = e ? fsList(NDIR, e, 96) : 0;
  arch.clear();
  for (int i = 0; i < k; i++) if (!strncmp(e[i].name, haveDate, 10) && (e[i].name[10] == '_' || e[i].name[10] == '.')) arch.push_back(e[i].name);
  if (e) free(e);
  arch.push_back("day.json"); arch.push_back("wx.json");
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
// the weather that came (wx.new): only a real forecast replaces the one on the cube (it's what shows without WiFi)
static bool wxKeep() {
  long sz = fsSize(NDIR "/wx.new");
  bool ok = false;
  if (sz > 200 && sz < 200000) {
    char* b = (char*)malloc(sz + 1);
    size_t n = 0;
    if (b && fsRead(NDIR "/wx.new", (uint8_t*)b, sz, n)) { b[n] = 0; ok = strstr(b, "\"ok\":true") && strstr(b, "\"t\":[") && strstr(b, "\"at\""); }
    free(b);
  }
  if (ok) { fsRemove(NDIR "/wx.json"); ok = fsRename(NDIR "/wx.new", NDIR "/wx.json"); }
  else { fsRemove(NDIR "/wx.new"); printf("[paper] the weather that came isn't a forecast: kept the one on the cube\n"); }
  return ok;
}
// a file of today's paper gone from C: (or never there) while the SD card has the day's copy: back from the card
static void fromCard(const char* name) {
  if (!haveDate[0] || !S.sd) return;
  char f[120], t[120];
  snprintf(t, sizeof(t), NDIR "/%s", name);
  if (fsSize(t) > 0) return;
  snprintf(f, sizeof(f), "/sd/NEWS/%s/%s", haveDate, name);
  if (fsSize(f) > 0 && fsCopy(f, t)) printf("[paper] %s back from the SD card\n", name);
}
static void stepDone(bool ok) {
  if (phase == 1) {
    if (!ok || !readPaper(NDIR "/day.new", gotDate, &files)) { finished(false); return; }
    phase = 2; fi = 0; tries = 0;
  } else if (phase == 2) {
    if (ok || ++tries >= 3) { fi++; tries = 0; }       // a picture that won't come: the paper without it
  } else if (phase == 3) {
    ok = ok && wxKeep();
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
      startDl(files[fi], nm);
      return;
    }
    phase = 3;
  }
  if (phase == 3) startDl(std::string("/api/news/weather?lat=") + lat + "&lon=" + lon, "wx.new");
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
  if (!started) {
    started = true;
    std::vector<std::string> need;
    if (readPaper(NDIR "/day.json", haveDate, &need)) {
      fromCard("wx.json");                               // 1.3.5: whatever the card has (no WiFi needed), then the rest later
      for (auto& f : need) {
        char nm[56], pth[120];
        if (!cacheName(f.c_str(), nm, sizeof(nm))) continue;
        fromCard(nm);
        snprintf(pth, sizeof(pth), NDIR "/%s", nm); if (fsSize(pth) <= 0) fillDue = true;
      }
    }
  }
  newsApp(now);
  if (dlMine) {
    if (S.dlState == 1) return;
    dlMine = false; stepDone(S.dlState == 2);
    return;
  }
  if (phase) { stepNext(); return; }
  if (!arch.empty() && !S.sd) arch.clear();             // the card went (taken out, being formatted)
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
  bool dayDue = (strcmp(haveDate, want) < 0 || fillDue) && (int32_t)(now - nextTry) >= 0;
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
    dayRun = true; phase = 1; fillDue = false;
    if (!startDl(std::string("/news/today.json?t=") + std::to_string(now), "day.new")) { phase = 0; dayRun = false; }
    else nextTry = now + 10 * 60000;                     // if this isn't today's paper yet: again in 10 minutes
  } else {
    dayRun = false; phase = 3;
    if (!startDl(std::string("/api/news/weather?lat=") + lat + "&lon=" + lon, "wx.new")) phase = 0;
    else wxNext = now + 10 * 60000;
  }
}
