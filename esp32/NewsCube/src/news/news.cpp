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

Screen* newsStart() {
  if (S.net == NET_UP) return makeWebApp(NEWS_APP, "NEWS");
  return new NewsGate();
}
