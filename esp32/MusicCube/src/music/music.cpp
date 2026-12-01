// music.cpp: MUSIC-CUBE, an MP3 player for the cube. ERROR-BIOS loads it like the other firmwares.
//   the library   every MP3 (and WAV) in A:\MUSIC and its folders. MP3s put at the top of the card move into
//                 A:\MUSIC by themselves (the folder is made when it isn't there).
//   PLAYER        the song, a visualizer (tap it: the next one; hold it: full screen), the controls.
//                 Swipe left / right: next / previous song; up: the library; down: the settings.
//   buttons       - / +: previous / next song; held: volume down / up (it keeps going while held).
//                 PWR: play / pause (screen off: on again); twice: the settings; held: the cube off.
//   tilt volume   (SETTINGS) tilt the cube like a dial: louder one way, softer the other. Always, or only while
//                 a finger is on the screen; side to side or forward and back; how fast; dead zone; SET LEVEL.
//   screensavers  after a while without a touch: a clock, stars, lava, a drifting card, aurora, or screen off.
// The decoding is ERROR-CUBE's (core/media.cpp: minimp3, ID3 titles); the drawing kit is mgfx.cpp, the pictures
// of the sound vis.cpp. Settings: C:\music.cfg (and the cube's own: brightness, volume).
#include "music.h"
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <dirent.h>
#include <sys/stat.h>
#include <string>
#include <vector>
#include <algorithm>

MusicCfg mc;
const uint16_t VIS_AUTO_S[5] = {0, 30, 60, 120, 300};
const uint16_t SAVER_S[6] = {0, 30, 60, 120, 300, 600};
static uint32_t mcDirtyAt = 0;
void mcSave() { mcDirtyAt = msNow() | 1; }
static void mcFlush(bool now = false) {
  if (mcDirtyAt && (now || msNow() - mcDirtyAt > 3000)) { fsWrite("/c/music.cfg", (const uint8_t*)&mc, sizeof(mc)); mcDirtyAt = 0; }
}
static void mcLoad() {
  MusicCfg c; size_t n = 0;
  if (fsRead("/c/music.cfg", (uint8_t*)&c, sizeof(c), n) && n == sizeof(c) && c.magic == MusicCfg().magic) mc = c;
}

#ifdef ARDUINO
static std::string rp(const char* p) { return p; }
#else
std::string simRealPath(const char* p);
static std::string rp(const char* p) { return simRealPath(p); }
#endif
static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static void fmtMs(char* o, uint32_t ms) { uint32_t s = ms / 1000; if (s >= 3600) sprintf(o, "%u:%02u:%02u", (unsigned)(s / 3600), (unsigned)(s / 60 % 60), (unsigned)(s % 60)); else sprintf(o, "%u:%02u", (unsigned)(s / 60), (unsigned)(s % 60)); }

// ================================================================== the library
static char* pool = nullptr; static uint32_t poolCap = 0, poolUsed = 0;
static uint32_t* offs = nullptr; static int nT = 0, capT = 0;
static const int MAXT = 6000;
enum { LIB_WAIT, LIB_NOCARD, LIB_EMPTY, LIB_READY };
static int libState = LIB_WAIT;
static const char* tp(int i) { return i >= 0 && i < nT ? pool + offs[i] : ""; }
static bool libAdd(const char* path) {
  if (nT >= MAXT) return false;
  size_t L = strlen(path) + 1;
  if (poolUsed + L > poolCap) { uint32_t nc = poolCap ? poolCap * 2 : 65536; while (nc < poolUsed + L) nc *= 2; char* np = (char*)realloc(pool, nc); if (!np) return false; pool = np; poolCap = nc; }
  if (nT >= capT) { int nc = capT ? capT * 2 : 512; uint32_t* no = (uint32_t*)realloc(offs, nc * sizeof(uint32_t)); if (!no) return false; offs = no; capT = nc; }
  memcpy(pool + poolUsed, path, L); offs[nT++] = poolUsed; poolUsed += L;
  return true;
}
static bool isMusic(const char* n) { const char* e = strrchr(n, '.'); return e && (!strcasecmp(e, ".mp3") || !strcasecmp(e, ".wav")); }
static bool isDir(const std::string& dir, struct dirent* e) {
#ifdef DT_DIR
  if (e->d_type == DT_DIR) return true;
  if (e->d_type == DT_REG) return false;
#endif
  struct stat st; std::string f = rp(dir.c_str()) + "/" + e->d_name;
  return stat(f.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}
static void scanDir(const std::string& dir, int depth) {
  DIR* d = opendir(rp(dir.c_str()).c_str()); if (!d) return;
  std::vector<std::string> sub;
  while (struct dirent* e = readdir(d)) {
    if (e->d_name[0] == '.') continue;
    if (isDir(dir, e)) { if (depth < 3) sub.push_back(e->d_name); continue; }
    if (isMusic(e->d_name)) libAdd((dir + "/" + e->d_name).c_str());
  }
  closedir(d);
  for (auto& s : sub) scanDir(dir + "/" + s, depth + 1);
}
// the MP3s at the top of the card -> A:\MUSIC (a name that's taken there gets " (2)")
static int moveRoot() {
  DIR* d = opendir(rp("/sd").c_str()); if (!d) return 0;
  std::vector<std::string> mv;
  while (struct dirent* e = readdir(d)) {
    if (e->d_name[0] == '.') continue;
    const char* x = strrchr(e->d_name, '.');
    if (x && !strcasecmp(x, ".mp3") && !isDir("/sd", e)) mv.push_back(e->d_name);
  }
  closedir(d);
  if (mv.empty()) return 0;
  fsMkdir("/sd/MUSIC");
  int n = 0;
  for (auto& f : mv) {
    std::string base = f.substr(0, f.rfind('.')), ext = f.substr(f.rfind('.')), to = "/sd/MUSIC/" + f;
    for (int k = 2; fsSize(to.c_str()) >= 0 && k < 100; k++) to = "/sd/MUSIC/" + base + " (" + std::to_string(k) + ")" + ext;
    if (fsRename(("/sd/" + f).c_str(), to.c_str())) n++;
  }
  return n;
}
static int cur = -1;
static void libScan() {
  std::string keep = cur >= 0 ? tp(cur) : mc.last;
  poolUsed = 0; nT = 0; cur = -1;
  if (!S.sd && !sdMount()) { libState = LIB_NOCARD; return; }
  int moved = moveRoot();
  fsMkdir("/sd/MUSIC");
  scanDir("/sd/MUSIC", 0);
  std::sort(offs, offs + nT, [](uint32_t a, uint32_t b) { return strcasecmp(pool + a, pool + b) < 0; });
  for (int i = 0; i < nT; i++) if (keep == tp(i)) cur = i;
  libState = nT ? LIB_READY : LIB_EMPTY;
  if (moved) { char m[64]; snprintf(m, sizeof(m), "%d song%s moved into MUSIC", moved, moved == 1 ? "" : "s"); extern void mToast(const char*); mToast(m); }
  printf("[music] %d songs (%d moved into A:\\MUSIC)\n", nT, moved);
}
// "A:\MUSIC\Album\03 - Artist - Song_name.mp3" -> "Song name", "Artist" (or the folder)
static void niceName(const char* path, char* title, int tn, char* sub, int sn) {
  const char* s = strrchr(path, '/'); s = s ? s + 1 : path;
  char b[200]; snprintf(b, sizeof(b), "%s", s);
  char* dot = strrchr(b, '.'); if (dot) *dot = 0;
  for (char* p = b; *p; p++) if (*p == '_') *p = ' ';
  char* t = b;
  if (t[0] >= '0' && t[0] <= '9') {                    // a track number in front
    char* q = t; while (*q >= '0' && *q <= '9') q++;
    while (*q == ' ' || *q == '.' || *q == '-') q++;
    if (*q && q - t <= 6) t = q;
  }
  sub[0] = 0;
  if (char* dash = strstr(t, " - ")) { *dash = 0; snprintf(sub, sn, "%s", t); t = dash + 3; }
  snprintf(title, tn, "%s", t);
  if (!sub[0]) {                                       // the folder, unless it's MUSIC itself
    std::string p = path; size_t a = p.rfind('/'); size_t b2 = a != std::string::npos && a ? p.rfind('/', a - 1) : std::string::npos;
    if (b2 != std::string::npos) { std::string f = p.substr(b2 + 1, a - b2 - 1); if (strcasecmp(f.c_str(), "MUSIC")) snprintf(sub, sn, "%s", f.c_str()); }
  }
}

// ================================================================== the player
static std::vector<int> order; static int opos = 0;
static bool cued = false;                              // a song is chosen but not loaded (after the start: where it was)
static uint32_t cueMs = 0, trackAt = 0, errAt = 0; static int errs = 0;
static void makeOrder() {
  order.clear(); for (int i = 0; i < nT; i++) order.push_back(i);
  if (mc.shuffle) for (int i = nT - 1; i > 0; i--) { int j = rnd() % (i + 1); std::swap(order[i], order[j]); }
  opos = 0; for (int i = 0; i < (int)order.size(); i++) if (order[i] == cur) opos = i;
}
static void play(int i, uint32_t ms = 0) {
  if (i < 0 || i >= nT) return;
  cur = i; cued = false;
  musPlay(tp(i));
  if (ms > 1500) musSeek(ms);
  snprintf(mc.last, sizeof(mc.last), "%s", tp(i)); mc.lastMs = ms; mcSave();
  trackAt = msNow(); uiDirty();
}
static void nextSong(int d, bool byItself) {
  if (!nT) return;
  if ((int)order.size() != nT) makeOrder();
  if (mc.repeat == 2 && byItself) { play(cur, 0); return; }
  for (int i = 0; i < (int)order.size(); i++) if (order[i] == cur) opos = i;
  opos += d;
  if (opos >= nT) {
    if (mc.repeat == 0 && byItself) { musStop(); cued = true; cueMs = 0; opos = 0; cur = order[0]; uiDirty(); return; }
    if (mc.shuffle) { makeOrder(); opos = 0; } else opos = 0;
  }
  if (opos < 0) opos = nT - 1;
  play(order[opos], 0);
}
static void prevSong() {
  int st = musState();
  if ((st == MED_PLAY || st == MED_PAUSE) && musPosMs() > 3500) { musSeek(0); return; }
  nextSong(-1, false);
}
static void toggle() {
  int st = musState();
  if (st == MED_PLAY) { musPause(true); mc.lastMs = musPosMs(); mcSave(); }
  else if (st == MED_PAUSE) musPause(false);
  else if (nT) play(cur >= 0 ? cur : ((int)order.size() == nT ? order[0] : 0), cued ? cueMs : 0);
  uiDirty();
}
static bool playing() { return musState() == MED_PLAY; }
static void curNames(char* t, int tn, char* a, int an) {
  t[0] = a[0] = 0;
  if (cur < 0) return;
  niceName(tp(cur), t, tn, a, an);
  if (!strcmp(musFile(), tp(cur))) {
    if (musTitle()[0]) snprintf(t, tn, "%s", musTitle());
    if (musArtist()[0]) snprintf(a, an, "%s", musArtist());
  }
}

// ================================================================== what all the screens share
static uint32_t lastAct = 0, volAt = 0, toastAt = 0, tiltUsedAt = 0;
static char toastT[64] = "";
static bool touching = false, saverOn = false, swallow = false;   // swallow: the rest of the touch that ended a screensaver
static uint32_t saverAt = 0;
void mToast(const char* m) { snprintf(toastT, sizeof(toastT), "%s", m); toastAt = msNow() | 1; uiDirty(); }
static void activity() { lastAct = msNow(); if (saverOn) { saverOn = false; visReset(); } uiDirty(); }
static void volSet(int v) { v = clampi(v, 0, 100); if (v != cfg.vol) { cfg.vol = v; cfgSave(); } volAt = msNow() | 1; uiDirty(); }
static int theme() { return mc.theme ? mc.theme - 1 : visTheme(mc.vis); }
static uint16_t accent() { return mThemeCol(theme(), 190); }
static void drawToast() {
  if (!toastAt || msNow() - toastAt > 1800) return;
  int w = mWidth(toastT, MF_SEMI) + 40, x = 240 - w / 2, y = 244;
  mRound(x, y, w, 44, 22, M_CARD, 30); mText(toastT, 240, y + 9, M_FG, MF_SEMI, 1);
}
static void drawVolume() {
  if (!volAt || msNow() - volAt > 1400) return;
  int x = 120, y = 150, w = 240, h = 180;
  mRound(x, y, w, h, 28, M_CARD, 30);
  iconSpeaker(240, y + 40, 34, M_FG, cfg.vol == 0 ? 0 : cfg.vol < 34 ? 1 : cfg.vol < 67 ? 2 : 3);
  char v[8]; snprintf(v, sizeof(v), "%d", cfg.vol);
  mText(v, 240, y + 62, M_FG, MF_VOL, 1);
  mRound(x + 30, y + h - 30, w - 60, 8, 4, M_FAINT);
  if (cfg.vol) mRound(x + 30, y + h - 30, (w - 60) * cfg.vol / 100, 8, 4, accent());
}
struct MScreen : Screen {
  bool fullScreen() override { return true; }
  bool plain() override { return true; }
  bool keepAwake() override { return true; }            // the screensavers take over instead (one of them: screen off)
  bool noSwipeBack() override { return true; }
  virtual bool isPlayer() { return false; }
  void tick() override {
    // left alone for the screensaver's time: back to the player (it starts there)
    if (!isPlayer() && mc.saverAfter && msNow() - lastAct > SAVER_S[mc.saverAfter] * 1000u + 2000) { uiBack(); return; }
    if ((volAt && msNow() - volAt < 1500) || (toastAt && msNow() - toastAt < 1900)) redrawIn(60);
  }
  bool track(const Ev& e) {                              // every touch: activity, and the finger on the screen (tilt)
    bool end = e.t == EV_UP || e.t == EV_TAP || e.t == EV_SWIPE || e.t == EV_LONG;
    if (e.t == EV_DOWN) touching = true;
    if (end) touching = false;
    if (saverOn) swallow = true;
    activity();
    if (swallow) { if (end && e.t != EV_UP) swallow = false; return true; }   // up comes before tap: the tap ends it
    return false;
  }
};
static void header(const char* t, const char* right = nullptr) {
  mText(t, 44, 22, M_FG, MF_HEAD);
  if (right) mText(right, 44, 66, M_DIM, MF_SMALL);
}
static void pill(int x, int y, int w, int h, const char* t, bool on, uint16_t c) {
  if (on) mRound(x, y, w, h, h / 2, c); else mRound(x, y, w, h, h / 2, M_CARD);
  mText(t, x + w / 2, y + (h - mLineH(MF_SMALL)) / 2 + 1, on ? M_BG : M_FG, MF_SMALL, 1);
}
static bool inBox(const Ev& e, int x, int y, int w, int h) { return e.x >= x - 8 && e.x < x + w + 8 && e.y >= y - 8 && e.y < y + h + 8; }

// ================================================================== the library page
struct LibraryPage : MScreen {
  float top = 0; int lastY = 0; bool drag = false; uint32_t dragAt = 0;
  static const int Y0 = 96, RH = 60, Y1 = 470;
  const char* name() override { return "MLIBRARY"; }
  void enter() override { if (cur >= 0) top = (float)clampi(cur * RH - RH * 2, 0, maxTop()); }
  int maxTop() { int m = nT * RH - (Y1 - Y0); return m > 0 ? m : 0; }
  void draw() override {
    gfxClearTo(M_BG);
    char cnt[40]; snprintf(cnt, sizeof(cnt), libState == LIB_NOCARD ? "No SD card" : "%d song%s · A:\\MUSIC", nT, nT == 1 ? "" : "s");
    header("Library", cnt);
    pill(310, 26, 126, 38, mc.shuffle ? "Shuffle on" : "Shuffle all", mc.shuffle, accent());
    if (!nT) { iconNote(240, 250, 70, M_FAINT); mText(libState == LIB_NOCARD ? "Put an SD card in" : "No songs yet", 240, 310, M_DIM, MF_SEMI, 1); return; }
    clipSet(0, Y0, SCR_W, Y1 - Y0);
    int first = (int)top / RH;
    for (int i = first; i < nT && i * RH - top < Y1 - Y0; i++) {
      int y = Y0 + i * RH - (int)top;
      char t[160], a[120]; niceName(tp(i), t, sizeof(t), a, sizeof(a));
      bool on = i == cur;
      if (on) mRound(28, y + 2, 424, RH - 4, 14, M_CARD);
      mFit(t, MF_SEMI, on ? 320 : 360); mFit(a, MF_SMALL, 360);
      if (a[0]) { mText(t, 44, y + 8, on ? accent() : M_FG, MF_SEMI); mText(a, 44, y + 35, M_DIM, MF_SMALL); }
      else mText(t, 44, y + (RH - mLineH(MF_SEMI)) / 2, on ? accent() : M_FG, MF_SEMI);
      if (on) iconEq(418, y + RH / 2, 18, accent(), msNow(), playing());
      else hline(44, y + RH - 1, 392, M_FAINT);
    }
    clipReset();
    if (maxTop() > 0) {                                  // where in the list
      int h = Y1 - Y0, th = clampi(h * (Y1 - Y0) / (nT * RH), 24, h), ty = Y0 + (int)((h - th) * top / maxTop());
      mRound(458, ty, 4, th, 2, M_FAINT);
    }
    drawToast(); drawVolume();
  }
  void tick() override { MScreen::tick(); if (playing()) redrawIn(120); }
  bool ev(const Ev& e) override {
    track(e);
    if (e.t == EV_DOWN) { drag = e.y >= Y0; lastY = e.y; return true; }
    if (e.t == EV_MOVE && drag) { top = fminf(fmaxf(top - (e.y - lastY), 0), maxTop()); lastY = e.y; dragAt = msNow(); uiDirty(); return true; }
    if (e.t == EV_UP) { drag = false; return true; }
    if (e.t == EV_SWIPE) {
      if (e.dir == SW_RIGHT || (e.dir == SW_DOWN && top <= 0 && e.y0 < Y0)) { uiBack(); return true; }
      if (e.dir == SW_UP) top = fminf(top + 180, maxTop()); else if (e.dir == SW_DOWN) top = fmaxf(top - 180, 0);
      uiDirty(); return true;
    }
    if (e.t == EV_TAP) {
      if (inBox(e, 310, 26, 126, 38)) {
        mc.shuffle = !mc.shuffle; mcSave(); makeOrder();
        if (mc.shuffle && nT) { play(order[0]); uiBack(); }
        uiDirty(); return true;
      }
      if (e.y >= Y0 && e.y < Y1) {
        int i = (int)((e.y - Y0 + top) / RH);
        if (i >= 0 && i < nT) { play(i); if ((int)order.size() != nT) makeOrder(); uiBack(); }
      }
      return true;
    }
    return true;
  }
};

// ================================================================== WiFi (only for updates: the music needs none)
struct WifiPage : MScreen {
  WifiNet nets[16]; int nn = -1, mode = 0; uint32_t joinAt = 0, scanAt = 0; char joining[33] = "", fail[64] = "";
  const char* name() override { return "MWIFI"; }
  void enter() override { scan(); }
  void leave() override { netHold = false; }
  void scan() {
    netHold = true; mode = 0;
    if (cfg.offline) { cfg.offline = 0; cfgSave(); netOffline(false); }
    if (!cfg.wifiOn || S.net == NET_OFF) { cfg.wifiOn = 1; cfgSave(); netWifi(true); }
    if (S.net != NET_UP) netStopTrying();
    nn = -1; scanAt = msNow(); netScan(); uiDirty();
  }
  void pick(int i) {
    if (i < 0 || i >= nn) return;
    std::string ss = nets[i].ssid; bool saved = nets[i].saved;
    auto join = [this](const std::string& s, const char* p) { netHold = true; snprintf(joining, sizeof(joining), "%s", s.c_str()); fail[0] = 0; netJoin(s.c_str(), p); mode = 1; joinAt = msNow(); uiDirty(); };
    if (nets[i].open) { join(ss, ""); return; }
    kbOpen(saved ? "PASSWORD (EMPTY = THE SAVED ONE)" : "PASSWORD", "", 63, [join, ss, saved](const char* p) {
      if (!p[0] && !saved) return;
      join(ss, p[0] ? p : nullptr);
    }, false);
  }
  void tick() override {
    MScreen::tick();
    uint32_t now = msNow();
    if (mode == 1) {
      if (S.net == NET_UP && !strcmp(S.ssid, joining)) { netHold = false; mode = 0; mToast("Connected"); uiBack(); return; }
      if (S.net == NET_FAIL || S.net == NET_NOSAVED || now - joinAt > 25000 || (netReason()[0] && now - joinAt > 7000)) {
        snprintf(fail, sizeof(fail), "%s: %s", joining, netReason()[0] ? netReason() : "couldn't connect"); netStopTrying(); scan();
      }
    } else if (nn < 0) {
      int k = netScanResults(nets, 16);
      if (k >= 0) {
        nn = k;
        for (int a = 0; a < nn; a++) for (int b = a + 1; b < nn; b++)
          if ((nets[b].saved && !nets[a].saved) || (nets[b].saved == nets[a].saved && nets[b].rssi > nets[a].rssi)) std::swap(nets[a], nets[b]);
        uiDirty();
      } else if (now - scanAt > 12000) scan();
    }
    redrawIn(250);
  }
  void draw() override {
    gfxClearTo(M_BG);
    header("WiFi", S.net == NET_UP ? S.ssid : "Not connected · only needed for updates");
    pill(340, 26, 96, 38, "Done", true, accent());
    if (mode == 1) {
      char t[64]; snprintf(t, sizeof(t), "Connecting to %s", joining); mFit(t, MF_SEMI, 400);
      mText(t, 240, 220, M_FG, MF_SEMI, 1);
      int k = (msNow() / 250) % 8; for (int i = 0; i < 8; i++) mDisc(184 + i * 16, 270, 4, i == k ? accent() : M_FAINT);
      return;
    }
    if (fail[0]) { char f[64]; snprintf(f, sizeof(f), "%s", fail); mFit(f, MF_SMALL, 400); mText(f, 44, 92, M_RED, MF_SMALL); }
    if (nn < 0) { mText("Looking for WiFi…", 240, 230, M_DIM, MF_SEMI, 1); return; }
    if (!nn) { mText("No WiFi found", 240, 230, M_DIM, MF_SEMI, 1); }
    for (int i = 0; i < nn && i < 5; i++) {
      int y = 120 + i * 56;
      char s[40]; snprintf(s, sizeof(s), "%s", nets[i].ssid); mFit(s, MF_SEMI, 290);
      mText(s, 44, y + 12, M_FG, MF_SEMI);
      if (nets[i].saved) mText("saved", 44 + mWidth(s, MF_SEMI) + 10, y + 16, M_DIM, MF_SMALL);
      int bars = nets[i].rssi > -55 ? 4 : nets[i].rssi > -67 ? 3 : nets[i].rssi > -78 ? 2 : 1;
      for (int b = 0; b < 4; b++) mRound(398 + b * 9, y + 36 - (6 + b * 5), 6, 6 + b * 5, 2, b < bars ? M_FG : M_FAINT);
      if (!nets[i].open) mText("•", 380, y + 12, M_DIM, MF_SEMI, 1);
      hline(44, y + 55, 392, M_FAINT);
    }
    pill(170, 416, 140, 40, "Scan again", false, accent());
  }
  bool ev(const Ev& e) override {
    track(e);
    if (e.t == EV_SWIPE && e.dir == SW_RIGHT) { uiBack(); return true; }
    if (e.t != EV_TAP) return true;
    if (inBox(e, 340, 26, 96, 38)) { uiBack(); return true; }
    if (mode == 1) return true;
    if (inBox(e, 170, 416, 140, 40)) { fail[0] = 0; scan(); return true; }
    if (e.y >= 120 && e.y < 120 + 5 * 56) pick((e.y - 120) / 56);
    return true;
  }
};

// ================================================================== tilt volume
static float tiltAng[2] = {0, 0}; static bool tiltInit = false; static float volAcc = 0; static uint32_t tiltAt = 0;
static void tiltTick(uint32_t now) {
  if (now - tiltAt < 40) return;
  float dt = (now - tiltAt) / 1000.0f; if (dt > 0.2f) dt = 0.2f;
  tiltAt = now;
  float a[3], g[3];
  if (!S.imu || !imuRead(a, g)) return;
  // x right, y down, z out of the screen: side to side = the screen turning like a dial; forward and back = leaning
  float side = atan2f(a[0], sqrtf(a[1] * a[1] + a[2] * a[2])) * 57.2958f, fwd = atan2f(-a[2], sqrtf(a[0] * a[0] + a[1] * a[1])) * 57.2958f;
  if (!tiltInit) { tiltAng[0] = side; tiltAng[1] = fwd; tiltInit = true; }
  else { tiltAng[0] += (side - tiltAng[0]) * 0.25f; tiltAng[1] += (fwd - tiltAng[1]) * 0.25f; }
  if (!mc.tiltMode || (mc.tiltMode == 2 && !touching)) { volAcc = 0; return; }
  float d = tiltAng[mc.tiltAxis ? 1 : 0] - mc.tiltZero[mc.tiltAxis ? 1 : 0];
  float ex = fabsf(d) - mc.tiltDead;
  if (ex <= 0) { volAcc = 0; return; }
  float rate = mc.tiltSens * 5.0f * fminf(ex / 10.0f, 3.0f);      // % a second: further = faster
  volAcc += (d > 0 ? 1 : -1) * (mc.tiltRev ? -1 : 1) * rate * dt;
  int k = (int)volAcc;
  if (k) { volAcc -= k; volSet(cfg.vol + k); tiltUsedAt = now; lastAct = now; }
}

// ================================================================== the settings page
enum RowId { S_PLAY, R_SHUFFLE, R_REPEAT, R_VOL, S_LOOK, R_VIS, R_VISAUTO, R_THEME, R_BRIGHT, S_SAVER, R_SAVER, R_SAVERAFTER,
             S_TILT, R_TILT, R_TILTAXIS, R_TILTSENS, R_TILTDEAD, R_TILTREV, R_TILTLEVEL, S_CARD, R_SONGS, S_CUBE, R_WIFI, R_UPD,
             R_RESTART, R_OFF, R_ABOUT, N_ROWS };
static const char* const SEC_NAMES[] = {"PLAYBACK", "LOOK", "SCREENSAVER", "TILT VOLUME", "SD CARD", "CUBE"};
static bool isSec(int r) { return r == S_PLAY || r == S_LOOK || r == S_SAVER || r == S_TILT || r == S_CARD || r == S_CUBE; }
static const char* secName(int r) { return SEC_NAMES[r == S_PLAY ? 0 : r == S_LOOK ? 1 : r == S_SAVER ? 2 : r == S_TILT ? 3 : r == S_CARD ? 4 : 5]; }
static int rowH(int r) { return isSec(r) ? 44 : 56; }
static const char* const ROW_LABEL[N_ROWS] = {"", "Shuffle", "Repeat", "Volume", "", "Visualizer", "Next visualizer", "Colours", "Brightness",
  "", "Screensaver", "Starts after", "", "Tilt volume", "Tilt", "Speed", "Dead zone", "Direction", "Level", "", "Songs", "", "WiFi",
  "Updates", "Restart", "Turn off", "MUSIC-CUBE"};
struct SettingsPage : MScreen {
  float top = 0; int lastY = 0; bool drag = false, moved = false; int slider = -1;
  static const int Y0 = 88, Y1 = 474, SX = 262, SW = 150;
  const char* name() override { return "MSETTINGS"; }
  void leave() override { mcFlush(true); }
  int total() { int h = 0; for (int r = 0; r < N_ROWS; r++) h += rowH(r); return h; }
  int maxTop() { int m = total() - (Y1 - Y0) + 20; return m > 0 ? m : 0; }
  int rowAt(int y) { int yy = Y0 - (int)top; for (int r = 0; r < N_ROWS; r++) { if (y >= yy && y < yy + rowH(r)) return r; yy += rowH(r); } return -1; }
  void value(int r, char* v, int n) {
    static const char* const REP[] = {"Off", "All", "One"};
    static const char* const AUTO[] = {"Never", "30 s", "1 min", "2 min", "5 min"};
    static const char* const AFTER[] = {"Never", "30 s", "1 min", "2 min", "5 min", "10 min"};
    static const char* const TM[] = {"Off", "Always", "While touching"};
    v[0] = 0;
    switch (r) {
      case R_SHUFFLE: snprintf(v, n, "%s", mc.shuffle ? "On" : "Off"); break;
      case R_REPEAT: snprintf(v, n, "%s", REP[mc.repeat % 3]); break;
      case R_VIS: snprintf(v, n, "%s", visName(mc.vis)); break;
      case R_VISAUTO: snprintf(v, n, "%s", AUTO[mc.visAuto % 5]); break;
      case R_THEME: snprintf(v, n, "%s", mc.theme ? THEME_NAMES[mc.theme - 1] : "Each its own"); break;
      case R_SAVER: snprintf(v, n, "%s", mc.saver == 0 ? "All in turn" : mc.saver > saverCount() ? "Screen off" : saverName(mc.saver - 1)); break;
      case R_SAVERAFTER: snprintf(v, n, "%s", AFTER[mc.saverAfter % 6]); break;
      case R_TILT: snprintf(v, n, "%s", TM[mc.tiltMode % 3]); break;
      case R_TILTAXIS: snprintf(v, n, "%s", mc.tiltAxis ? "Forward and back" : "Side to side"); break;
      case R_TILTSENS: snprintf(v, n, "%d", mc.tiltSens); break;
      case R_TILTDEAD: snprintf(v, n, "%d°", mc.tiltDead); break;
      case R_TILTREV: snprintf(v, n, "%s", mc.tiltRev ? "Reversed" : "Normal"); break;
      case R_TILTLEVEL: { int a = (int)lroundf(tiltAng[mc.tiltAxis ? 1 : 0] - mc.tiltZero[mc.tiltAxis ? 1 : 0]); snprintf(v, n, "%+d° · set level", a); break; }
      case R_SONGS: snprintf(v, n, libState == LIB_NOCARD ? "No card · look again" : "%d · scan again", nT); break;
      case R_WIFI: snprintf(v, n, "%s", S.net == NET_UP ? S.ssid : "Not connected"); break;
      case R_UPD:
        if (S.upd == UPD_NEW) snprintf(v, n, "Install %s", S.updVer);
        else if (S.upd == UPD_LOADING) snprintf(v, n, "Installing…");
        else if (S.upd == UPD_CHECKING) snprintf(v, n, "Checking…");
        else if (S.upd == UPD_LATEST) snprintf(v, n, "Up to date");
        else if (S.upd == UPD_FAIL) snprintf(v, n, "Failed · again");
        else snprintf(v, n, "Check now");
        break;
      case R_ABOUT: snprintf(v, n, "%s", CUBE_VERSION); break;
      default: break;
    }
  }
  bool isSlider(int r) { return r == R_VOL || r == R_BRIGHT; }
  void act(int r, int dir) {
    switch (r) {
      case R_SHUFFLE: mc.shuffle = !mc.shuffle; makeOrder(); break;
      case R_REPEAT: mc.repeat = (mc.repeat + 3 + dir) % 3; break;
      case R_VIS: mc.vis = (mc.vis + visCount() + dir) % visCount(); visReset(); break;
      case R_VISAUTO: mc.visAuto = (mc.visAuto + 5 + dir) % 5; break;
      case R_THEME: mc.theme = (mc.theme + TH_N + 1 + dir) % (TH_N + 1); break;
      case R_SAVER: mc.saver = (mc.saver + saverCount() + 2 + dir) % (saverCount() + 2); break;
      case R_SAVERAFTER: mc.saverAfter = (mc.saverAfter + 6 + dir) % 6; break;
      case R_TILT: mc.tiltMode = (mc.tiltMode + 3 + dir) % 3; break;
      case R_TILTAXIS: mc.tiltAxis = !mc.tiltAxis; break;
      case R_TILTSENS: mc.tiltSens = clampi(mc.tiltSens + dir, 1, 5); break;
      case R_TILTDEAD: mc.tiltDead = clampi(mc.tiltDead + dir * 5, 5, 30); break;
      case R_TILTREV: mc.tiltRev = !mc.tiltRev; break;
      case R_TILTLEVEL: mc.tiltZero[0] = tiltAng[0]; mc.tiltZero[1] = tiltAng[1]; mToast("Level set"); break;
      case R_SONGS: libScan(); makeOrder(); { char m[40]; snprintf(m, sizeof(m), "%d songs", nT); mToast(m); } break;
      case R_WIFI: uiOpen(new WifiPage()); return;
      case R_UPD: if (S.upd == UPD_NEW) netUpdateInstall(); else if (S.upd != UPD_LOADING) netUpdateCheck(); break;
      case R_RESTART: mcFlush(true); cfgFlushNow(); sysRestart(); break;
      case R_OFF: mcFlush(true); cfgFlushNow(); sysPowerOff(); break;
      default: return;
    }
    mcSave(); uiDirty();
  }
  void sliderSet(int r, int x) {
    int v = clampi((x - SX) * 100 / SW, 0, 100);
    if (r == R_VOL) volSet(v);
    if (r == R_BRIGHT) { cfg.bright = clampi(v, 10, 100); sysBrightness(uiBrightNow()); cfgSave(); }
    uiDirty();
  }
  void draw() override {
    gfxClearTo(M_BG);
    header("Settings");
    pill(340, 26, 96, 38, "Done", true, accent());
    clipSet(0, Y0, SCR_W, Y1 - Y0);
    int y = Y0 - (int)top; char v[64];
    for (int r = 0; r < N_ROWS; r++) {
      int h = rowH(r);
      if (y + h >= Y0 && y < Y1) {
        if (isSec(r)) mText(secName(r), 44, y + 18, accent(), MF_SMALL);
        else {
          mText(ROW_LABEL[r], 44, y + 15, r == R_OFF ? M_RED : M_FG, MF_SEMI);
          if (isSlider(r)) {
            int val = r == R_VOL ? cfg.vol : cfg.bright;
            mRound(SX, y + 26, SW, 6, 3, M_FAINT); mRound(SX, y + 26, SW * val / 100 > 6 ? SW * val / 100 : 6, 6, 3, accent());
            mDisc(SX + SW * val / 100, y + 29, 9, M_FG);
            char p[8]; snprintf(p, sizeof(p), "%d", val); mText(p, 436, y + 18, M_DIM, MF_SMALL, 2);
          } else {
            value(r, v, sizeof(v)); mFit(v, MF_BODY, 230);
            bool cycles = r != R_WIFI && r != R_UPD && r != R_RESTART && r != R_OFF && r != R_ABOUT && r != R_SONGS && r != R_TILTLEVEL;
            mText(v, 436 - (cycles ? 0 : 0), y + 17, r == R_UPD && S.upd == UPD_NEW ? accent() : M_DIM, MF_BODY, 2);
          }
          hline(44, y + h - 1, 392, M_FAINT);
        }
      }
      y += h;
    }
    clipReset();
    if (maxTop() > 0) { int H = Y1 - Y0, th = clampi(H * H / total(), 24, H), ty = Y0 + (int)((H - th) * top / maxTop()); mRound(458, ty, 4, th, 2, M_FAINT); }
    drawToast(); drawVolume();
  }
  void tick() override { MScreen::tick(); redrawIn(S.upd == UPD_CHECKING || S.upd == UPD_LOADING || mc.tiltMode ? 200 : 1000); }
  bool ev(const Ev& e) override {
    track(e);
    if (e.t == EV_DOWN) {
      drag = e.y >= Y0; moved = false; lastY = e.y; slider = -1;
      int r = rowAt(e.y); if (r >= 0 && isSlider(r) && e.x >= SX - 20) { slider = r; sliderSet(r, e.x); }
      return true;
    }
    if (e.t == EV_MOVE) {
      if (slider >= 0) { sliderSet(slider, e.x); return true; }
      if (drag) { if (abs(e.y - e.y0) > 8) moved = true; top = fminf(fmaxf(top - (e.y - lastY), 0), maxTop()); lastY = e.y; uiDirty(); }
      return true;
    }
    if (e.t == EV_UP) { drag = false; if (slider >= 0) { slider = -1; return true; } return true; }
    if (e.t == EV_SWIPE) {
      if (slider >= 0) return true;
      if (e.dir == SW_RIGHT) { uiBack(); return true; }
      if (!moved) { if (e.dir == SW_UP) top = fminf(top + 200, maxTop()); if (e.dir == SW_DOWN) top = fmaxf(top - 200, 0); }
      uiDirty(); return true;
    }
    if (e.t == EV_TAP) {
      if (inBox(e, 340, 26, 96, 38)) { uiBack(); return true; }
      int r = rowAt(e.y);
      if (r < 0 || e.y < Y0 || isSec(r) || isSlider(r)) return true;
      act(r, e.x < 240 ? -1 : 1);
      return true;
    }
    return true;
  }
};
void musicSettingsOpen() {
  Screen* c = uiCurrent();
  if (c && !strcmp(c->name(), "MSETTINGS")) { uiBack(); return; }
  if (c && (!strcmp(c->name(), "MWIFI") || !strcmp(c->name(), "MLIBRARY"))) uiBack();
  uiOpen(new SettingsPage());
}

// ================================================================== the player
struct PlayerPage : MScreen {
  bool seeking = false; float seekU = 0; uint32_t visAt = 0, capAt = 0; int lastTrack = -1;
  static const int VY0 = 40, VY1 = 300, PY = 384, CY = 444;
  const char* name() override { return "PLAYER"; }
  bool isPlayer() override { return true; }
  void enter() override { visAt = msNow(); lastAct = msNow(); }
  void tick() override {
    MScreen::tick();
    uint32_t now = msNow();
    if (cur != lastTrack) { lastTrack = cur; capAt = now; }
    // the next visualizer by itself
    if (mc.visAuto && !saverOn && now - visAt > VIS_AUTO_S[mc.visAuto % 5] * 1000u) { mc.vis = (mc.vis + 1) % visCount(); visAt = now; visReset(); mcSave(); }
    // the screensaver
    if (!saverOn && mc.saverAfter && now - lastAct > SAVER_S[mc.saverAfter % 6] * 1000u && !seeking) {
      if (mc.saver > saverCount()) { lastAct = now; uiSleep(); }
      else { saverOn = true; saverAt = now; saverReset(); }
    }
    redrawIn(saverOn ? 40 : 33);
  }
  void drawEmpty() {
    mRound(60, VY0 + 40, 360, 190, 24, M_CARD);
    iconNote(240, VY0 + 94, 54, accent());
    if (libState == LIB_NOCARD) { mText("No SD card", 240, VY0 + 132, M_FG, MF_SEMI, 1); mText("Put a FAT32 card in, then tap here", 240, VY0 + 166, M_DIM, MF_SMALL, 1); }
    else if (libState == LIB_WAIT) mText("Looking for music…", 240, VY0 + 140, M_FG, MF_SEMI, 1);
    else { mText("No music yet", 240, VY0 + 132, M_FG, MF_SEMI, 1); mText("Put MP3s anywhere on the card:", 240, VY0 + 162, M_DIM, MF_SMALL, 1); mText("they move into MUSIC by themselves", 240, VY0 + 182, M_DIM, MF_SMALL, 1); }
  }
  void draw() override {
    bool pl = playing();
    soundUpdate(pl);
    int th = theme(); uint16_t ac = mThemeCol(th, 190);
    char t[160], a[120]; curNames(t, sizeof(t), a, sizeof(a));
    if (saverOn) {
      int s = mc.saver ? mc.saver - 1 : (int)((msNow() - saverAt) / 120000) % saverCount();
      saverDraw(s, t, a, msNow() - saverAt, mc.theme || saverTheme(s) < 0 ? th : saverTheme(s));
      drawVolume();
      return;
    }
    if (mc.full) {
      visDraw(mc.vis, 0, SCR_H, th);
      uint32_t k = msNow() - capAt;
      if (k < 4500 && t[0]) {                              // the song's name for a moment
        int al = k < 3500 ? 30 : 30 - (int)((k - 3500) * 30 / 1000);
        blendRect(0, 392, SCR_W, 70, 0, al / 2);
        mFit(t, MF_TITLE, 400); mText(t, 240, 398, M_FG, MF_TITLE, 1, al);
        if (a[0]) { mFit(a, MF_BODY, 380); mText(a, 240, 432, M_DIM, MF_BODY, 1, al); }
      }
      drawToast(); drawVolume();
      return;
    }
    gfxClearTo(M_BG);
    if (nT) {
      visDraw(mc.vis, VY0, VY1, th);
      for (int y = VY1 - 26; y < VY1; y++) blendRect(0, y, SCR_W, 1, 0, (y - (VY1 - 26)) * 32 / 26);   // into black
    } else drawEmpty();
    // the line at the top: where in the list, the time, the battery
    char s[24];
    if (nT && cur >= 0) { snprintf(s, sizeof(s), "%d / %d", cur + 1, nT); iconNote(70, 21, 14, M_DIM); mText(s, 82, 11, M_DIM, MF_SMALL); }
    struct tm tm; if (sysLocalTime(tm)) { snprintf(s, sizeof(s), "%02d:%02d", tm.tm_hour, tm.tm_min); mText(s, 240, 11, M_FG, MF_SMALL, 1); }
    if (S.battery) { snprintf(s, sizeof(s), "%d%%", S.batPct); int w = mWidth(s, MF_SMALL); mText(s, 410 - 30 - w, 11, M_DIM, MF_SMALL); iconBattery(384, 15, S.batPct, S.charging, M_DIM); }
    // the song
    if (!t[0]) snprintf(t, sizeof(t), "%s", nT ? "Ready" : "MUSIC-CUBE");
    mFit(t, MF_TITLE, 410); mText(t, 240, 306, M_FG, MF_TITLE, 1);
    if (a[0]) { mFit(a, MF_BODY, 390); mText(a, 240, 342, M_DIM, MF_BODY, 1); }
    // where in the song
    uint32_t len = musLenMs(), pos = cued ? cueMs : musPosMs();
    bool loaded = !cued && (musState() == MED_PLAY || musState() == MED_PAUSE);
    if (!loaded) len = 0;
    float u = seeking ? seekU : len ? fminf(1, pos / (float)len) : 0;
    mRound(70, PY, 340, 5, 2, M_FAINT);
    if (u > 0) mRound(70, PY, (int)(340 * u) > 5 ? (int)(340 * u) : 5, 5, 2, ac);
    mDisc(70 + 340 * u, PY + 2.5f, seeking ? 9 : 6, M_FG);
    char p1[16], p2[16]; fmtMs(p1, seeking ? (uint32_t)(seekU * len) : pos);
    if (len) { p2[0] = '-'; fmtMs(p2 + 1, len - (seeking ? (uint32_t)(seekU * len) : pos > len ? len : pos)); } else snprintf(p2, sizeof(p2), "--:--");
    mText(p1, 70, PY + 12, M_DIM, MF_SMALL); mText(p2, 410, PY + 12, M_DIM, MF_SMALL, 2);
    // the controls
    iconShuffle(96, CY, 26, mc.shuffle ? ac : M_DIM);
    iconPrev(168, CY, 26, M_FG);
    mDisc(240, CY, 30, M_FG);
    if (pl) iconPause(240, CY, 26, M_BG); else iconPlay(243, CY, 30, M_BG);
    iconNext(312, CY, 26, M_FG);
    iconRepeat(384, CY, 26, mc.repeat ? ac : M_DIM, mc.repeat == 2);
    drawToast(); drawVolume();
  }
  bool ev(const Ev& e) override {
    if (track(e)) return true;                           // the touch that ends the screensaver does nothing else
    if (mc.tiltMode == 2 && msNow() - tiltUsedAt < 700 && (e.t == EV_TAP || e.t == EV_LONG || e.t == EV_SWIPE)) return true;   // that finger was for the volume
    bool full = mc.full;
    if (e.t == EV_DOWN && !full && nT && e.y0 > PY - 22 && e.y0 < PY + 22 && e.x0 > 50 && e.x0 < 430 && !cued) {
      seeking = musLenMs() > 0; seekU = fminf(fmaxf((e.x - 70) / 340.0f, 0), 1); uiDirty(); return true;
    }
    if (e.t == EV_MOVE && seeking) { seekU = fminf(fmaxf((e.x - 70) / 340.0f, 0), 1); uiDirty(); return true; }
    if ((e.t == EV_UP || e.t == EV_TAP || e.t == EV_SWIPE) && seeking) { seeking = false; musSeek((uint32_t)(seekU * musLenMs())); uiDirty(); return true; }
    if (e.t == EV_SWIPE) {
      if (e.dir == SW_LEFT) { nextSong(1, false); mToast("Next"); }
      else if (e.dir == SW_RIGHT) { prevSong(); mToast("Previous"); }
      else if (e.dir == SW_UP) uiOpen(new LibraryPage());
      else if (e.dir == SW_DOWN) uiOpen(new SettingsPage());
      return true;
    }
    if (e.t == EV_LONG && (full || (e.y0 >= VY0 && e.y0 < VY1))) { mc.full = !mc.full; capAt = msNow(); visReset(); mcSave(); uiDirty(); return true; }
    if (e.t != EV_TAP) return true;
    if (!full && !nT && e.y >= VY0 && e.y < VY1) { libScan(); makeOrder(); return true; }
    if (full || (e.y >= VY0 && e.y < VY1)) {
      mc.vis = (mc.vis + 1) % visCount(); visAt = msNow(); visReset(); mcSave();
      mToast(visName(mc.vis)); return true;
    }
    if (e.y > CY - 40) {
      if (e.x < 132) { mc.shuffle = !mc.shuffle; makeOrder(); mcSave(); mToast(mc.shuffle ? "Shuffle on" : "Shuffle off"); }
      else if (e.x < 204) prevSong();
      else if (e.x < 276) toggle();
      else if (e.x < 348) nextSong(1, false);
      else { mc.repeat = (mc.repeat + 1) % 3; mcSave(); mToast(mc.repeat == 0 ? "Repeat off" : mc.repeat == 1 ? "Repeat all" : "Repeat one"); }
      uiDirty(); return true;
    }
    if (e.y > 296 && e.y < 370) { uiOpen(new LibraryPage()); return true; }   // the song's name: the library
    return true;
  }
};

// ================================================================== the buttons: - / + (raw), PWR presses
struct Btn { bool down = false, held = false; uint32_t at = 0, rep = 0; };
static Btn bs[2];
static bool pwrPending = false; static uint32_t pwrAt = 0;
static void pwrSingle() {
  if (!uiAwake()) { uiWake(); activity(); return; }
  if (saverOn) { activity(); return; }
  activity(); toggle();
}
static void pwrDouble() { uiWake(); activity(); musicSettingsOpen(); }
static bool hook(int id, bool down) {
  uint32_t now = msNow();
  if (id == 2) {                                        // the power chip tells a press when it's let go
    if (pwrPending && now - pwrAt < 450) { pwrPending = false; pwrDouble(); }
    else { pwrPending = true; pwrAt = now; }
    return true;
  }
  if (id < 0 || id > 1) return false;
  if (cfg.btnSwap) id ^= 1;
  Btn& b = bs[id];
  if (down && !b.down) { b.down = true; b.held = false; b.at = now; }
  else if (!down && b.down) {
    b.down = false;
    if (!b.held) { if (uiAwake()) activity(); else lastAct = now; if (id) nextSong(1, false); else prevSong(); }
  }
  return true;
}
static void buttonsTick(uint32_t now) {
  for (int id = 0; id < 2; id++) {
    Btn& b = bs[id];
    if (!b.down) continue;
    if (!b.held && now - b.at > 420) { b.held = true; b.rep = now; volSet(cfg.vol + (id ? 4 : -4)); lastAct = now; }
    else if (b.held && now - b.rep > 110) { b.rep = now; volSet(cfg.vol + (id ? 3 : -3)); lastAct = now; }
  }
  if (pwrPending && now - pwrAt > 450) { pwrPending = false; pwrSingle(); }
}

// ================================================================== start, loop
Screen* musicStart() {
  cfg.tapWake = 1;                                       // a touch wakes the screen (screensaver "screen off")
  btnHook = hook;
  lastAct = msNow();
  return new PlayerPage();
}
void musicLoop() {
  static bool started = false; static uint32_t saveAt = 0; static int lastSt = MED_STOP; static bool sdWas = false;
  uint32_t now = msNow();
  if (!started) {                                        // C: and the card are there now (after setup())
    started = true;
    mcLoad();
    inkReady();
    libScan(); makeOrder();
    if (cur >= 0) { cued = true; cueMs = mc.lastMs; }
    else if (nT) { cur = order.empty() ? 0 : order[0]; cued = true; cueMs = 0; }
    sdWas = S.sd;
    lastAct = now; uiDirty();
  }
  buttonsTick(now);
  tiltTick(now);
  // a song ended: the next one; one that won't play: skip it (not for ever)
  int st = musState();
  if (st == MED_END && lastSt != MED_END) { errs = 0; nextSong(1, true); }
  if (st == MED_ERR && lastSt != MED_ERR) { errAt = now; mToast("Can't play this one"); }
  if (st == MED_ERR && errAt && now - errAt > 900) { errAt = 0; if (++errs < nT && errs < 20) nextSong(1, false); }
  if (st == MED_PLAY) errs = 0;
  if (st != lastSt) uiDirty();
  lastSt = st;
  // where it is, now and then (it starts there again)
  if (st == MED_PLAY && now - saveAt > 60000) { saveAt = now; mc.lastMs = musPosMs(); mcSave(); }
  // the card taken out / put in again
  if (S.sd != sdWas) { sdWas = S.sd; if (S.sd) { libScan(); makeOrder(); } else { musStop(); libState = LIB_NOCARD; nT = 0; cur = -1; } uiDirty(); }
  mcFlush();
}
