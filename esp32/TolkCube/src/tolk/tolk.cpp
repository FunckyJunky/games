// tolk.cpp: TOLK-CUBE, a Dutch <-> Ukrainian dictionary (with English and a military glossary) for the cube.
//   SEARCH     type on the keyboard (NL letters, or УКР: the Ukrainian ones); the results come as you type: Dutch,
//              Ukrainian and English words, ★ glossary cards, ¶ phrases. A word form finds its word ("liep" -> lopen).
//              Nothing found: translate it online (error.blue, machine translation).
//   A WORD     translations (tap one: that word), pronunciation, Ukrainian stress and Latin letters, meanings
//              (English, Dutch), forms, examples, phrases with it, synonyms, the glossary's cards. ☆: keep it.
//   HOME       ★ Military (the glossary by topic), ¶ Phrasebook, Saved, History, Online, Settings.
//   buttons    - / +: the previous / next row or link; hold +: open it; hold -: back.
//              PWR: screen off / on; twice: settings; held: the cube off.
// The dictionary lives on the SD card (A:\TOLK, tolkdb.cpp), downloaded once from error.blue/tolk/data.
#include "tolk.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <algorithm>
#include <time.h>

static constexpr uint16_t rgb(int r, int g, int b) { return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)); }
// printed like an old newspaper (NEWS-CUBE's paper and inks): the paper M_BG, ink M_FG (tgfx.h) and coloured inks
#define C_NL rgb(0xa3, 0x28, 0x1f)                // Dutch: red ink
#define C_UA rgb(0x2c, 0x4a, 0x78)                // Ukrainian: blue ink ...
#define C_UAY rgb(0xa8, 0x74, 0x0f)               // ... and ochre (the yellow)
#define C_EN rgb(0x6b, 0x63, 0x55)
#define C_MIL rgb(0x2f, 0x6b, 0x3a)               // the glossary: green ink
#define C_PHR rgb(0x7d, 0x2c, 0x5a)               // phrases: plum
#define C_SWR rgb(0x6e, 0x1f, 0x10)               // swear words: oxblood
#define C_LINE M_FAINT                            // hairlines between rows
#define PAPER3 rgb(0xd6, 0xcb, 0xae)              // the darkest paper (pressed keys, the selected row)
static uint16_t kindCol(int k) { return k == K_NL ? C_NL : k == K_UK ? C_UA : k == K_EN ? C_EN : k == K_MIL ? C_MIL : k == K_SWR ? C_SWR : C_PHR; }
static uint16_t tint(uint16_t c, int k) { return mMix(M_BG, c, k); }       // a coloured ink, thinned on the paper
static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
// Ukrainian is always printed upright: italic Cyrillic letters look too different for a learner (т, и, п, д, г)
static int fSmall(const char* s) { return isCyrillic(s) ? MF_SMALLR : MF_SMALL; }
static int fItal(const char* s) { return isCyrillic(s) ? MF_BODY : MF_ITAL; }

// ================================================================== settings, toast, shared drawing
static uint32_t tcDirtyAt = 0;
void tcSave() { tcDirtyAt = msNow() | 1; }
static void tcFlush() { if (tcDirtyAt && msNow() - tcDirtyAt > 2000) { fsWrite("/c/tolk.cfg", (const uint8_t*)&tc, sizeof(tc)); tcDirtyAt = 0; } }
static void tcLoad() { TolkCfg c; size_t n = 0; if (fsRead("/c/tolk.cfg", (uint8_t*)&c, sizeof(c), n) && n == sizeof(c) && c.magic == TolkCfg().magic) tc = c; }

static char toastT[96] = ""; static uint32_t toastAt = 0;
void tToast(const char* m) { snprintf(toastT, sizeof(toastT), "%s", m); toastAt = msNow() | 1; uiDirty(); }
static void drawToast() {                              // a stamp in ink
  if (!toastAt || msNow() - toastAt > 2200) return;
  char t[96]; snprintf(t, sizeof(t), "%s", toastT); mFit(t, MF_SEMI, 400);
  int w = mWidth(t, MF_SEMI) + 40, x = 240 - w / 2, y = 396;
  fillRect(x + 4, y + 4, w, 46, PAPER3); fillRect(x, y, w, 46, M_FG); rect(x + 3, y + 3, w - 6, 40, M_BG);
  mText(t, 240, y + 11, M_BG, MF_SEMI, 1);
}
static bool inBox(const Ev& e, int x, int y, int w, int h) { return e.x >= x - 6 && e.x < x + w + 6 && e.y >= y - 6 && e.y < y + h + 6; }
// rules, boxes and buttons as a printer sets them
static void rule2(int x, int y, int w) { fillRect(x, y, w, 3, M_FG); hline(x, y + 5, w, M_FG); }         // thick + thin
static void ruleT(int x, int y, int w) { hline(x, y, w, M_FG); fillRect(x, y + 2, w, 3, M_FG); }         // thin + thick
static void box2(int x, int y, int w, int h, uint16_t c) { rect(x, y, w, h, c); rect(x + 3, y + 3, w - 6, h - 6, c); }   // a double frame
static void pill(int x, int y, int w, int h, const char* t, bool on, uint16_t c) {   // a button: a printed box
  if (on) { fillRect(x, y, w, h, c); rect(x + 3, y + 3, w - 6, h - 6, M_BG); }
  else { fillRect(x, y, w, h, M_CARD); rect(x, y, w, h, c == M_RED ? M_RED : M_FG); }
  mText(t, x + w / 2, y + (h - mLineH(MF_SEMI)) / 2 + 2, on ? M_BG : (c == M_RED ? M_RED : M_FG), MF_SEMI, 1);
}
static void selRow(int y, int h) { fillRect(14, y + 1, 452, h - 2, M_CARD); fillRect(14, y + 1, 4, h - 2, M_FG); }
// little drawn icons, in ink
static void icStar(float cx, float cy, float r, uint16_t c, bool filled) {
  float px[10], py[10];
  for (int i = 0; i < 10; i++) { float a = -1.5708f + i * 0.6283f, rr = i & 1 ? r * 0.45f : r; px[i] = cx + cosf(a) * rr; py[i] = cy + sinf(a) * rr; }
  if (filled) for (int i = 0; i < 10; i += 2) { mTri(cx, cy, px[i], py[i], px[(i + 1) % 10], py[(i + 1) % 10], c); mTri(cx, cy, px[i], py[i], px[(i + 9) % 10], py[(i + 9) % 10], c); }
  else for (int i = 0; i < 10; i++) mThick(px[i], py[i], px[(i + 1) % 10], py[(i + 1) % 10], 1.8f, c);
}
static void icSearch(int cx, int cy, uint16_t c) { mCircle(cx - 3, cy - 3, 9, 2.4f, c); mThick(cx + 4, cy + 4, cx + 11, cy + 11, 3, c); }
static void icBack(int cx, int cy, uint16_t c) { mThick(cx + 6, cy - 12, cx - 5, cy, 3, c); mThick(cx - 5, cy, cx + 6, cy + 12, 3, c); }
static void icQuote(int cx, int cy, uint16_t c) { mDisc(cx - 6, cy, 4.5f, c); mDisc(cx + 6, cy, 4.5f, c); mThick(cx - 4, cy + 2, cx - 9, cy + 9, 2.4f, c); mThick(cx + 8, cy + 2, cx + 3, cy + 9, 2.4f, c); }
static void icClock(int cx, int cy, uint16_t c) { mCircle(cx, cy, 12, 2.2f, c); mThick(cx, cy, cx, cy - 7, 2.2f, c); mThick(cx, cy, cx + 5, cy + 3, 2.2f, c); }
static void icGlobe(int cx, int cy, uint16_t c) { mCircle(cx, cy, 12, 2, c); hline(cx - 11, cy, 23, c); mCircle(cx, cy, 6, 1.6f, c); vline(cx, cy - 12, 24, c); }
static void icGear(int cx, int cy, uint16_t c) {
  for (int i = 0; i < 8; i++) { float a = i * 0.7854f; mThick(cx + cosf(a) * 8, cy + sinf(a) * 8, cx + cosf(a) * 13, cy + sinf(a) * 13, 4, c); }
  mCircle(cx, cy, 8, 3, c);
}
static void icHeart(int cx, int cy, uint16_t c) { mDisc(cx - 5, cy - 3, 6, c); mDisc(cx + 5, cy - 3, 6, c); mTri(cx - 11, cy - 1, cx + 11, cy - 1, cx, cy + 11, c); }
static void icX(int cx, int cy, uint16_t c) { mThick(cx - 8, cy - 8, cx + 8, cy + 8, 2.6f, c); mThick(cx - 8, cy + 8, cx + 8, cy - 8, 2.6f, c); }
static void icWifi(int cx, int cy, uint16_t c, bool on) {
  for (int k = 1; k <= 3; k++) { float r = k * 5.5f; for (int i = 0; i < 8; i++) { float a0 = -2.36f + i * 0.196f, a1 = a0 + 0.196f; mThick(cx + cosf(a0) * r, cy + 6 + sinf(a0) * r, cx + cosf(a1) * r, cy + 6 + sinf(a1) * r, 2, on ? c : M_FAINT); } }
  mDisc(cx, cy + 6, 2.2f, on ? c : M_FAINT);
}
// the kind of an entry: a small stamp (NL / UA / EN in a frame, ★, ¶)
static void badge(int cx, int cy, int kind, int r = 17) {
  uint16_t c = kindCol(kind);
  if (kind == K_MIL) { icStar(cx, cy, r * 0.78f, c, true); return; }
  if (kind == K_PHR) { mText("\xC2\xB6", cx, cy - mLineH(MF_TITLE) / 2 + 2, c, MF_TITLE, 1); return; }     // ¶
  int w = r * 2 - 2, h = r + 6;
  rect(cx - w / 2, cy - h / 2, w, h, c); rect(cx - w / 2 + 2, cy - h / 2 + 2, w - 4, h - 4, tint(c, 60));
  mText(kind == K_NL ? "NL" : kind == K_UK ? "UA" : kind == K_SWR ? "#!" : "EN", cx, cy - mLineH(MF_CAPS) / 2 + 1, c, MF_CAPS, 1);
}
static void sectionTitle(const char* t, int x, int y, uint16_t c) { mText(t, x, y, c, MF_CAPS); }
// a heading in the middle of the column: ——— TEXT ———
static void headRule(const char* t, int y, uint16_t c) {
  int w = mWidth(t, MF_CAPS), x = 240 - w / 2;
  mText(t, 240, y, c, MF_CAPS, 1);
  int ly = y + mLineH(MF_CAPS) / 2 - 1;
  hline(24, ly, x - 36, c); hline(24, ly + 3, x - 36, c);
  hline(x + w + 12, ly, 444 - x - w, c); hline(x + w + 12, ly + 3, 444 - x - w, c);
}
static void thinBar(const Scroll& sc) {                // where on the page: a thin ink line at the edge
  if (!sc.hasBar()) return;
  int h = sc.h - 16, th = clampi((int)(h * sc.view / sc.total), 28, h), ty = sc.y + 8 + (int)((h - th) * sc.pos / sc.maxPos());
  vline(SCR_W - 7, sc.y + 8, h, M_FAINT); fillRect(SCR_W - 9, ty, 5, th, M_DIM);
}

// a screen of TOLK-CUBE: its own look, the buttons as keys
struct TScreen : Screen {
  bool fullScreen() override { return true; }
  bool plain() override { return true; }
  bool noSwipeBack() override { return true; }
  void tick() override { if (toastAt && msNow() - toastAt < 2300) redrawIn(80); }
};
struct AskPage : TScreen {
  std::string title, text, yes; std::function<void()> cb; int sel = 1;
  AskPage(const char* t, const char* x, const char* y, std::function<void()> c) : title(t), text(x), yes(y), cb(c) {}
  const char* name() override { return "ASK"; }
  void draw() override {
    gfxClearTo(M_BG);
    fillRect(34, 124, 416, 236, M_CARD); box2(30, 120, 420, 240, M_FG);
    mText(title.c_str(), 240, 146, M_FG, MF_TITLE, 1);
    hline(60, 186, 360, M_FG);
    int tf = fItal(text.c_str()); std::vector<std::string> L; mWrap(text.c_str(), tf, 360, L);
    int y = 198; for (auto& l : L) { mText(l.c_str(), 240, y, M_DIM, tf, 1); y += mLineH(tf); }
    pill(56, 290, 170, 48, yes.c_str(), sel == 0, M_RED);
    pill(254, 290, 170, 48, "Annuleren", sel == 1, M_FG);
  }
  bool ev(const Ev& e) override {
    if (e.t == EV_KEY) {
      if (e.key == K_PREV || e.key == K_NEXT) { sel ^= 1; uiDirty(); }
      else if (e.key == K_OK) { auto c = cb; bool y = sel == 0; uiBack(); if (y && c) c(); }
      else if (e.key == K_BACK) uiBack();
      return true;
    }
    if (e.t == EV_TAP) {
      if (inBox(e, 56, 290, 170, 48)) { auto c = cb; uiBack(); if (c) c(); }
      else if (inBox(e, 254, 290, 170, 48) || e.y < 120 || e.y > 360) uiBack();
    }
    return true;
  }
};
static void askPaper(const char* title, const char* text, const char* yes, std::function<void()> cb) { uiOpen(new AskPage(title, text, yes, cb)); }
static void openEntry(uint32_t id);
static void openWord(int kind, const std::string& w);
static void openOnline(const std::string& text);
static Screen* topicsScreen(int kind);
static Screen* savedScreen(bool history);
static Screen* dataScreen();
static Screen* wifiScreen();
static Screen* aboutScreen();

// a list of rows (topics, saved words, settings): drag to scroll, - / + choose, hold + open
struct RowList {
  int y0 = 96, y1 = 470, rh = 64, n = 0, sel = -1; float top = 0; bool drag = false; int lastY = 0; bool moved = false;
  int maxTop() const { int m = n * rh - (y1 - y0); return m > 0 ? m : 0; }
  void show(int i) { if (i < 0) return; float a = i * rh, b = a + rh; if (a < top) top = a; if (b > top + (y1 - y0)) top = b - (y1 - y0); }
  template <typename F> void draw(F row) {
    clipSet(0, y0, SCR_W, y1 - y0);
    for (int i = (int)top / rh; i < n && i * rh - top < y1 - y0; i++) row(i, y0 + i * rh - (int)top, i == sel);
    clipReset();
    if (maxTop() > 0) { int h = y1 - y0, th = clampi(h * h / (n * rh), 24, h), ty = y0 + (int)((h - th) * top / maxTop()); vline(470, y0, h, M_FAINT); fillRect(468, ty, 5, th, M_DIM); }
  }
  // returns the row tapped (or -1); keys move the selection
  int ev(const Ev& e) {
    if (e.t == EV_DOWN) { drag = e.y >= y0 && e.y < y1; lastY = e.y; moved = false; return -1; }
    if (e.t == EV_MOVE && drag) { top = fminf(fmaxf(top - (e.y - lastY), 0), maxTop()); lastY = e.y; moved = true; uiDirty(); return -1; }
    if (e.t == EV_UP) { drag = false; return -1; }
    if (e.t == EV_TAP && e.y >= y0 && e.y < y1) { int i = (int)((e.y - y0 + top) / rh); return i >= 0 && i < n ? i : -1; }
    if (e.t == EV_KEY && (e.key == K_PREV || e.key == K_NEXT) && n) {
      sel = sel < 0 ? (e.key == K_NEXT ? 0 : n - 1) : clampi(sel + (e.key == K_NEXT ? 1 : -1), 0, n - 1);
      show(sel); uiDirty(); return -1;
    }
    if (e.t == EV_KEY && e.key == K_OK && sel >= 0) return sel;
    return -1;
  }
};
static void header(const char* t, const char* sub = nullptr, uint16_t subc = M_DIM) {
  icBack(28, 34, M_FG);
  char h[80]; snprintf(h, sizeof(h), "%s", t); mFit(h, MF_TITLE, 400);
  mText(h, 52, 14, M_FG, MF_TITLE);
  if (sub) { char s2[110]; snprintf(s2, sizeof(s2), "%s", sub); int f = fSmall(s2); mFit(s2, f, 410); mText(s2, 52, 52, subc, f); }
  rule2(14, 80, 452);
}
static bool backTap(const Ev& e) { return e.t == EV_TAP && e.y < 80 && e.x < 100; }
static bool backEv(const Ev& e) { return backTap(e) || (e.t == EV_SWIPE && e.dir == SW_RIGHT) || (e.t == EV_KEY && e.key == K_BACK); }

// ================================================================== the keyboard (Dutch / Ukrainian letters)
struct Kb {
  struct Key { int x, y, w, h; std::string s; int act; };   // act: 0 a letter, 1 backspace, 2 switch, 3 space, 4 done
  std::vector<Key> keys; int lang = -1, pressed = -1; uint32_t pressAt = 0;
  static const int Y = 262, RH = 50, GAP = 4;
  void build(int l) {
    if (l == lang) return;
    lang = l; keys.clear();
    static const char* LAT[3] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
    static const char* CYR[3] = {"йцукенгшщзхї", "фівапролджє", "ячсмитьбюґ"};
    const char** R = l ? CYR : LAT;
    for (int r = 0; r < 3; r++) {
      std::vector<std::string> ch;
      for (const char* p = R[r]; *p; ) { const char* q = p; utf8Next(q); ch.push_back(std::string(p, q - p)); p = q; }
      int units = l ? 12 : 10;
      float kw = (SCR_W - 12.0f) / units;
      float total = ch.size() * kw + (r == 2 ? kw * 1.5f : 0);
      float x = (SCR_W - total) / 2;
      int y = Y + r * (RH + GAP);
      for (auto& c : ch) { keys.push_back({(int)x + 2, y, (int)kw - 4, RH, c, 0}); x += kw; }
      if (r == 2) keys.push_back({(int)x + 2, y, (int)(kw * 1.5f) - 4, RH, "\xE2\x86\x90", 1});   // ←
    }
    int y = Y + 3 * (RH + GAP);
    keys.push_back({8, y, 86, RH, l ? "NL" : "УКР", 2});
    keys.push_back({98, y, 46, RH, "'", 0});
    keys.push_back({148, y, 180, RH, " ", 3});
    keys.push_back({332, y, 46, RH, "-", 0});
    keys.push_back({382, y, 90, RH, "OK", 4});
  }
  void draw() {
    fillRect(0, Y - 10, SCR_W, SCR_H - Y + 10, M_BG);
    ruleT(0, Y - 10, SCR_W);
    for (int i = 0; i < (int)keys.size(); i++) {
      Key& k = keys[i];
      bool hi = i == pressed && msNow() - pressAt < 160;
      uint16_t bg = hi ? M_FG : k.act ? M_CARD : rgb(0xf7, 0xf1, 0xe1);
      if (k.act == 2 && !hi) bg = tint(lang ? C_NL : C_UA, 40);
      fillRect(k.x + 1, k.y + 2, k.w, k.h, PAPER3);                 // the key's shadow
      fillRect(k.x, k.y, k.w - 1, k.h - 2, bg); rect(k.x, k.y, k.w - 1, k.h - 2, hi ? M_FG : M_DIM);
      const char* s = k.act == 3 ? (lang ? "пробіл" : "spatie") : k.s.c_str();
      int f = k.act == 3 ? fSmall(s) : k.act == 4 || k.act == 2 ? MF_SEMI : MF_KEY;
      uint16_t c = hi ? M_BG : k.act == 2 ? (lang ? C_NL : C_UA) : k.act == 4 ? C_MIL : M_FG;
      mText(s, k.x + k.w / 2, k.y + (k.h - mLineH(f)) / 2 + (f == MF_KEY ? 1 : 2), c, f, 1);
    }
    if (pressed >= 0 && msNow() - pressAt < 170) redrawIn(40);
  }
  // a tap: the key's act (-1 = not a key); letter: what to add
  int tap(int x, int y, std::string& letter) {
    for (int i = 0; i < (int)keys.size(); i++) {
      Key& k = keys[i];
      if (x >= k.x - 2 && x < k.x + k.w + 2 && y >= k.y - 2 && y < k.y + k.h + 2) {
        pressed = i; pressAt = msNow(); if (cfg.clicks) snd(SND_KEY);
        letter = k.s; return k.act;
      }
    }
    return -1;
  }
};
static void backspace(std::string& s) { if (s.empty()) return; size_t n = s.size() - 1; while (n > 0 && (s[n] & 0xC0) == 0x80) n--; s.erase(n); }

// ================================================================== the search box
static void searchBox(const std::string& q, bool active, int lang, int y = 12) {
  fillRect(14, y, 452, 58, active ? rgb(0xf7, 0xf1, 0xe1) : M_CARD);
  box2(14, y, 452, 58, active ? (lang ? C_UA : C_NL) : M_FG);
  icSearch(42, y + 29, M_FG);
  if (q.empty()) { const char* ph = active ? (lang ? "Пошук…" : "Zoek een woord…") : "Zoek · Пошук · Search"; mText(ph, 66, y + 16, M_DIM, active && lang ? MF_BODY : MF_ITAL); }
  else {
    char t[200]; snprintf(t, sizeof(t), "%s", q.c_str());
    int w = mWidth(t, MF_TITLE);
    const char* s = t; while (w > 330 && *s) { utf8Next(s); w = mWidth(s, MF_TITLE); }   // the end of a long text
    mText(s, 66, y + 12, M_FG, MF_TITLE);
    if (active && (msNow() / 500) % 2 == 0) fillRect(68 + w, y + 13, 3, 32, lang ? C_UA : C_NL);
    icX(436, y + 29, M_FG);
  }
  if (active) redrawIn(250);
}

// ================================================================== MAIN: search + home
struct RRow { bool loaded = false; int kind = 0; std::string head, shortA; };
struct MainPage : TScreen {
  std::string q; bool kbOn = false; Kb kb; std::vector<Hit> res; std::vector<RRow> rows;
  RowList L; uint32_t searchAt = 0; bool searched = false; int tileSel = -1; bool online = false;
  const char* name() override { return "TOLK"; }
  void enter() override { kb.build(tc.kb); if (!q.empty()) doSearch(); }
  int lang() { return kb.lang < 0 ? tc.kb : kb.lang; }
  void setKb(bool on) { kbOn = on; L.y1 = on ? Kb::Y - 10 : 474; L.y0 = 80; uiDirty(); }
  void doSearch() {
    searchAt = 0; searched = true;
    res.clear(); rows.clear(); L.sel = -1; L.top = 0;
    online = false;
    if (q.empty()) { L.n = 0; return; }
    int prefer = isCyrillic(q.c_str()) ? K_UK : K_NL;
    dbSearch(q.c_str(), res, 60, prefer);
    // a sentence, or nothing found: offer the online translation too (first row)
    online = S.net == NET_UP && (res.empty() || q.find(' ') != std::string::npos);
    rows.resize(res.size());
    L.n = res.size() + (online ? 1 : 0); L.rh = 62;
    uiDirty();
  }
  void typed() { searchAt = msNow() + 140; searched = false; uiDirty(); }
  RRow& row(int i) {
    RRow& r = rows[i];
    if (!r.loaded) { r.loaded = true; dbHead(res[i].id, r.kind, r.head, r.shortA); }
    return r;
  }
  void tick() override {
    TScreen::tick();
    if (searchAt && (int32_t)(msNow() - searchAt) >= 0) doSearch();
  }
  // ---- home (nothing typed)
  struct Tile { const char* nl; const char* uk; int icon; uint16_t col; };
  static constexpr int NT = 8;
  Tile tile(int i) {
    static const Tile T[NT] = {{"Militair", "Військове", 0, C_MIL}, {"Zinnen", "Фрази", 1, C_PHR}, {"Scheldwoorden", "Лайка", 6, C_SWR},
                               {"Telegram", "Онлайн-переклад", 4, C_NL}, {"Bewaard", "Збережене", 2, C_UAY}, {"Geschiedenis", "Історія", 3, C_UA},
                               {"Instellingen", "Налаштування", 5, C_EN}, {"Over De Tolk", "Про програму", 7, M_DIM}};
    return T[i];
  }
  static const int HOME_BOX = 128;                                          // the search box on the front page
  bool home() { return q.empty() && !kbOn; }
  void tileBox(int i, int& x, int& y, int& w, int& h) { w = 222; h = 62; x = 14 + (i % 2) * 230; y = 198 + (i / 2) * 69; }
  void drawHome() {
    // the masthead
    char ed[40]; snprintf(ed, sizeof(ed), "%s", dbReady() ? dbVersion() : "—");
    mText("NEDERLANDS · УКРАЇНСЬКА", 16, 8, M_DIM, MF_CAPS);
    char no[40]; snprintf(no, sizeof(no), "EDITIE %s", ed); mText(no, 430, 8, M_DIM, MF_CAPS, 2);
    icWifi(452, 14, M_FG, S.net == NET_UP);
    hline(14, 28, 452, M_FG);
    mText("De Tolk", 240, 30, M_FG, MF_MAST, 1);
    rule2(14, 98, 452);
    char st[110]; uint16_t sc = M_DIM;
    if (!S.sd) { snprintf(st, sizeof(st), "Geen SD-kaart · Немає SD-картки · no SD card"); sc = C_NL; }
    else if (!dbReady()) { snprintf(st, sizeof(st), ds.st == DS_LOADING ? "Het woordenboek wordt gedrukt… · downloading" : "Woordenboek nog niet op de kaart · tik hier"); sc = C_NL; }
    else if (ds.newer) { snprintf(st, sizeof(st), "Nieuwe editie verschenen · tik om te halen"); sc = C_NL; }
    else snprintf(st, sizeof(st), "Woordenboek · Словник · %u woorden", (unsigned)dbEntries());
    mText(st, 240, 104, sc, fSmall(st), 1);
    searchBox(q, false, lang(), HOME_BOX);
    // the sections, as boxed headlines
    for (int i = 0; i < NT; i++) {
      int tx, ty, tw, th; tileBox(i, tx, ty, tw, th);
      Tile t = tile(i);
      bool sel = i == tileSel;
      fillRect(tx, ty, tw, th, sel ? M_CARD : M_BG);
      if (sel) box2(tx, ty, tw, th, M_FG); else rect(tx, ty, tw, th, M_FG);
      int cx = tx + 30, cy = ty + th / 2;
      switch (t.icon) {
        case 0: icStar(cx, cy, 15, t.col, true); break;
        case 1: mText("\xC2\xB6", cx, cy - mLineH(MF_HEAD) / 2 + 3, t.col, MF_HEAD, 1); break;
        case 2: icHeart(cx, cy, t.col); break;
        case 3: icClock(cx, cy, t.col); break;
        case 4: icGlobe(cx, cy, t.col); break;
        case 6: mText("#!", cx, cy - mLineH(MF_TITLE) / 2 + 2, t.col, MF_TITLE, 1); break;
        case 7: mCircle(cx, cy, 12, 2, t.col); mText("i", cx, cy - mLineH(MF_SEMI) / 2 + 1, t.col, MF_SEMI, 1); break;
        default: icGear(cx, cy, t.col); break;
      }
      vline(tx + 56, ty + 8, th - 16, M_FAINT);
      char a[40]; snprintf(a, sizeof(a), "%s", t.nl); mFit(a, MF_SEMI, 150);
      mText(a, tx + 66, ty + 8, M_FG, MF_SEMI);
      mText(t.uk, tx + 66, ty + 35, t.col, MF_SMALLR);
    }
  }
  void openTile(int i) {
    if (i == 0) uiOpen(topicsScreen(K_MIL));
    else if (i == 1) uiOpen(topicsScreen(K_PHR));
    else if (i == 2) uiOpen(topicsScreen(K_SWR));
    else if (i == 3) openOnline("");
    else if (i == 4) uiOpen(savedScreen(false));
    else if (i == 5) uiOpen(savedScreen(true));
    else if (i == 6) tolkSettingsOpen();
    else uiOpen(aboutScreen());
  }
  // ---- results
  void drawResults() {
    if (!searched) { mText("…", 240, 150, M_DIM, MF_TITLE, 1); return; }
    if (!dbReady()) {
      mText(S.sd ? "Het woordenboek staat nog niet op de kaart" : "Steek de SD-kaart in", 240, 120, C_NL, MF_SEMI, 1);
      mText(S.sd ? "Instellingen › Woordenboek › Download" : "Вставте SD-картку", 240, 152, M_DIM, MF_SMALL, 1);
    }
    if (L.n == 0) {
      mText("Niets gevonden · Нічого не знайдено", 240, 110, M_DIM, MF_SEMI, 1);
      if (S.net != NET_UP) mText("(online vertalen kan alleen met WiFi)", 240, 142, M_DIM, MF_SMALL, 1);
      return;
    }
    L.draw([&](int i, int y, bool sel) {
      if (sel) selRow(y, L.rh);
      if (online && i == 0) {
        icGlobe(38, y + L.rh / 2, C_NL);
        mText(isCyrillic(q.c_str()) ? "Telegram: online vertalen UA → NL" : "Telegram: online vertalen NL → UA", 66, y + 8, C_NL, MF_SEMI);
        char t[120]; snprintf(t, sizeof(t), "“%s”", q.c_str()); int tf = fSmall(t); mFit(t, tf, 380);
        mText(t, 66, y + 37, M_DIM, tf);
        hline(66, y + L.rh - 1, 394, C_LINE);
        return;
      }
      int k = i - (online ? 1 : 0);
      RRow& r = row(k); const Hit& h = res[k];
      badge(38, y + L.rh / 2, r.kind);
      char hd[120]; snprintf(hd, sizeof(hd), "%s", r.head.c_str()); mFit(hd, MF_SEMI, 380);
      int w = mText(hd, 66, y + 8, M_FG, MF_SEMI);
      if (h.form && !h.key.empty() && tolkNorm(r.head.c_str()) != h.key) {          // found by a word form
        char f[64]; snprintf(f, sizeof(f), "← %s", h.key.c_str()); int ff = fSmall(f);
        if (w + mWidth(f, ff) < 370) mText(f, 66 + w + 10, y + 12, M_DIM, ff);
      }
      char s[160]; snprintf(s, sizeof(s), "%s", r.shortA.c_str()); int sf = fSmall(s); mFit(s, sf, 390);
      mText(s, 66, y + 35, r.kind == K_NL ? C_UA : r.kind == K_UK ? C_NL : r.kind == K_SWR ? (isCyrillic(s) ? C_UA : C_NL) : M_DIM, sf);
      hline(66, y + L.rh - 1, 394, C_LINE);
    });
  }
  void draw() override {
    gfxClearTo(M_BG);
    if (home()) drawHome();
    else searchBox(q, kbOn, lang());
    if (home()) {}
    else if (q.empty()) {                                                    // typing, nothing yet: the last words
      headRule(lang() ? "ОСТАННІ ПОШУКИ" : "LAATST GEZOCHT", 84, M_DIM);
      for (int i = 0; i < (int)hist.size() && i < 3; i++) {
        int y = 108 + i * 48; badge(38, y + 20, hist[i].kind, 14);
        char t[100]; snprintf(t, sizeof(t), "%s", hist[i].head.c_str()); mFit(t, MF_SEMI, 380);
        mText(t, 62, y + 8, M_FG, MF_SEMI);
      }
    } else drawResults();
    if (kbOn) kb.draw();
    drawToast();
  }
  void openRow(int i) {
    if (online && i == 0) { openOnline(q); return; }
    int k = i - (online ? 1 : 0);
    if (k >= 0 && k < (int)res.size()) openEntry(res[k].id);
  }
  bool ev(const Ev& e) override {
    if (e.t == EV_TAP && (home() ? e.y >= HOME_BOX - 4 && e.y < HOME_BOX + 62 : e.y < 76)) {   // the search box
      if (!q.empty() && e.x > 400) { q.clear(); res.clear(); rows.clear(); L.n = 0; searched = false; setKb(true); return true; }
      setKb(true); return true;
    }
    if (kbOn && e.y >= Kb::Y - 6 && (e.t == EV_TAP || e.t == EV_DOWN || e.t == EV_UP || e.t == EV_MOVE)) {
      if (e.t != EV_TAP) return true;
      std::string letter; int a = kb.tap(e.x, e.y, letter);
      if (a == 0) { q += letter; typed(); }
      else if (a == 1) { backspace(q); typed(); }
      else if (a == 2) { kb.build(kb.lang ? 0 : 1); tc.kb = kb.lang; tcSave(); }
      else if (a == 3) { if (!q.empty() && q.back() != ' ') { q += ' '; typed(); } }
      else if (a == 4) { setKb(false); }
      uiDirty(); return true;
    }
    if (e.t == EV_KEY) {
      if (e.key == K_BACK) { if (kbOn) setKb(false); else if (!q.empty()) { q.clear(); L.n = 0; searched = false; } uiDirty(); return true; }
      if (q.empty() && !kbOn) {                                                // the tiles
        if (e.key == K_PREV || e.key == K_NEXT) { tileSel = tileSel < 0 ? 0 : (tileSel + (e.key == K_NEXT ? 1 : NT - 1)) % NT; uiDirty(); return true; }
        if (e.key == K_OK) { if (tileSel >= 0) openTile(tileSel); else setKb(true); return true; }
        return true;
      }
      if (kbOn && (e.key == K_PREV || e.key == K_NEXT)) setKb(false);       // the buttons: the whole list
      int i = L.ev(e); if (i >= 0) openRow(i);
      return true;
    }
    if (q.empty() && !kbOn) {
      if (e.t == EV_TAP) {
        if (e.y > 90 && e.y < 126 && (!dbReady() || ds.newer)) { uiOpen(dataScreen()); return true; }
        for (int i = 0; i < NT; i++) { int x, y, w, h; tileBox(i, x, y, w, h); if (inBox(e, x, y, w, h)) { openTile(i); return true; } }
      }
      return true;
    }
    if (q.empty()) {                                                         // the last words
      if (e.t == EV_TAP && e.y >= 108 && e.y < 108 + 3 * 48) { int i = (e.y - 108) / 48; if (i < (int)hist.size()) openWord(hist[i].kind, hist[i].head); }
      return true;
    }
    if (e.t == EV_SWIPE && (e.dir == SW_UP || e.dir == SW_DOWN) && kbOn && e.y0 < Kb::Y) { setKb(false); return true; }
    int i = L.ev(e);
    if (i >= 0 && !L.moved) openRow(i);
    return true;
  }
};
static MainPage* mainPage = nullptr;

// ================================================================== an entry: a word, a glossary card, a phrase
struct EntryPage : TScreen {
  enum { I_TEXT, I_CHIP, I_BOX, I_LINE, I_SEC, I_NOTE };
  struct It { uint8_t t; int x, y, w, h; std::string s, s2; uint8_t font; uint16_t col; int link; };
  struct Link { bool entry; uint32_t id; int kind; std::string word; };
  uint32_t id; int kind = 0; std::string head, shortA, text;
  std::vector<It> items; std::vector<Link> links; std::vector<int> foc; int focus = -1;
  int contentH = 0; Scroll sc; bool ok = false;
  static const int TOP = 56;
  explicit EntryPage(uint32_t i) : id(i) {}
  const char* name() override { return "WORD"; }
  // ---- building the page
  int y = 0;
  int addLink(bool entry, uint32_t eid, int k, const std::string& w) { links.push_back({entry, eid, k, w}); return links.size() - 1; }
  void gap(int h) { y += h; }
  void textLines(const std::string& s, int font, uint16_t col, int x, int w, int lineGap = 0) {
    std::vector<std::string> L; mWrap(s.c_str(), font, w, L);
    for (auto& l : L) { items.push_back({I_TEXT, x, y, w, mLineH(font), l, "", (uint8_t)font, col, -1}); y += mLineH(font) + lineGap; }
  }
  void section(const char* t, uint16_t c) { gap(16); items.push_back({I_SEC, 24, y, 432, 18, t, "", MF_CAPS, c, -1}); y += 28; }
  // words as tappable chips, flowing over lines
  void chips(const std::vector<std::string>& ws, int k, uint16_t c, int x0 = 24) {
    int x = x0, h = 36;
    for (auto& w : ws) {
      if (w.empty()) continue;
      char t[100]; snprintf(t, sizeof(t), "%s", w.c_str()); mFit(t, MF_SEMI, 400);
      int cw = mWidth(t, MF_SEMI) + 20;
      if (x + cw > 456 && x > x0) { x = x0; y += h + 2; }
      items.push_back({I_CHIP, x, y, cw, h, t, "", MF_SEMI, c, addLink(false, 0, k, w)});
      x += cw + 6;
    }
    y += h + 4;
  }
  void box(const std::string& a, const std::string& b, uint32_t eid, uint16_t c) {
    items.push_back({I_BOX, 24, y, 432, 64, a, b, MF_SEMI, c, addLink(true, eid, 0, "")});
    y += 72;
  }
  static std::vector<std::string> split(const std::string& s, char d) {
    std::vector<std::string> o; std::string cur;
    for (char ch : s) { if (ch == d) { o.push_back(cur); cur.clear(); } else cur += ch; }
    o.push_back(cur); return o;
  }
  static std::vector<std::string> wordsOf(const std::string& s) {   // the words in a sentence (for the chips)
    std::vector<std::string> o; std::string cur;
    auto add = [&]() { std::string n = tolkNorm(cur.c_str()); if (n.size() >= 3 && n.find(' ') == std::string::npos) { bool dup = false; for (auto& x : o) if (tolkNorm(x.c_str()) == n) dup = true; if (!dup) o.push_back(cur); } cur.clear(); };
    const char* p = s.c_str();
    while (*p) {
      const char* q = p; uint32_t c = utf8Next(q);
      bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= 0xC0 && c < 0x2000 && c != 0xD7 && c != 0xF7) || c == '\'' || c == 0x2019 || c == 0x2BC || c == '-';
      if (letter) cur.append(p, q - p); else add();
      p = q;
    }
    add(); return o;
  }
  void build() {
    items.clear(); links.clear(); foc.clear(); focus = -1;
    ok = dbEntry(id, text);
    y = TOP + 8;
    if (!ok) { textLines("This entry couldn't be read from the card.", MF_SEMI, C_NL, 24, 432); contentH = y; return; }
    std::vector<std::string> lines = split(text, '\n');
    { auto f = split(lines[0], '\t'); kind = atoi(f[0].c_str()); head = f.size() > 1 ? f[1] : ""; shortA = f.size() > 2 ? f[2] : ""; }
    int other = kind == K_NL ? K_UK : K_NL;
    std::string disp = head, sub;
    for (auto& l : lines) if (!l.empty() && l[0] == 'h') disp = l.substr(1);
    bool card = kind == K_MIL || kind == K_PHR || kind == K_SWR;
    if (!card) {
      int f = mWidth(disp.c_str(), MF_HEAD) <= 432 ? MF_HEAD : MF_TITLE;
      textLines(disp, f, M_FG, 24, 432);
      for (auto& l : lines) {
        if (l.empty()) continue;
        if (l[0] == 't') sub = l.substr(1);
        if (l[0] == 'i' && tc.ipa) sub += (sub.empty() ? "" : "  ·  ") + l.substr(1);
      }
      if (!sub.empty()) { gap(2); textLines(sub, MF_SMALL, M_DIM, 24, 432); }
      gap(6); items.push_back({I_LINE, 24, y, 432, 1, "", "", 0, M_FG, -1}); gap(2);
    }
    bool firstT = true, secM = false, secQ = false, secS = false, secW = false; int defN = 0; bool enLab = false, nlLab = false;
    int bodyF = tc.big ? MF_SEMI : MF_BODY;
    std::vector<std::string> cardWordsNL, cardWordsUK;
    for (size_t li = 1; li < lines.size(); li++) {
      const std::string& l = lines[li];
      if (l.empty()) continue;
      char t = l[0]; std::string v = l.substr(1);
      auto f = split(v, '\t');
      switch (t) {
        case 'm': {                                                        // a glossary card
          if (!secM) { section("★  MILITAIR  ·  ВІЙСЬКОВЕ", C_MIL); secM = true; }
          if (f.size() >= 3) box(f[1], f[2], strtoul(f[0].c_str(), nullptr, 10), C_MIL);
          break;
        }
        case 'T': {                                                        // translations
          if (firstT) {
            section(kind == K_EN ? "VERTALING  ·  ПЕРЕКЛАД" : kind == K_NL ? "OEKRAÏENS  ·  УКРАЇНСЬКОЮ" : "NEDERLANDS  ·  НІДЕРЛАНДСЬКОЮ", kind == K_NL ? C_UA : C_NL);
            firstT = false;
          }
          if (f.size() < 2) break;
          int k = other; uint16_t c = kindCol(other);
          if (kind == K_EN) { k = f[0] == "UA" ? K_UK : K_NL; c = kindCol(k); }
          std::string lab = kind == K_EN ? (k == K_UK ? "Українська" : "Nederlands") : f[0];
          textLines(lab, fSmall(lab.c_str()), M_DIM, 26, 430); gap(2);
          chips(split(f[1], '|'), k, c);
          break;
        }
        case 'p': {                                                        // part of speech
          gap(12); items.push_back({I_LINE, 24, y, 432, 1, "", "", 0, C_LINE, -1}); gap(10);
          std::string up; for (char ch : v) up += (ch >= 'a' && ch <= 'z') ? ch - 32 : ch;
          textLines(up, MF_CAPS, kindCol(kind), 24, 432); gap(4);
          defN = 0; enLab = nlLab = false;
          break;
        }
        case 'e': {
          if (!enLab && kind != K_EN) { textLines("English", MF_SMALL, C_EN, 24, 432); gap(2); enLab = true; }
          char n[8]; snprintf(n, sizeof(n), "%d.", ++defN);
          items.push_back({I_TEXT, 24, y, 24, mLineH(bodyF), n, "", (uint8_t)bodyF, M_DIM, -1});
          textLines(v, bodyF, M_FG, 52, 404, 1); gap(4);
          break;
        }
        case 'n': {
          if (!nlLab) { gap(4); textLines("Nederlands", MF_SMALL, C_NL, 24, 432); gap(2); nlLab = true; defN = 0; }
          char n[8]; snprintf(n, sizeof(n), "%d.", ++defN);
          items.push_back({I_TEXT, 24, y, 24, mLineH(bodyF), n, "", (uint8_t)bodyF, M_DIM, -1});
          textLines(v, bodyF, rgb(0x3a, 0x30, 0x26), 52, 404, 1); gap(4);
          break;
        }
        case 'f': {                                                        // forms
          if (f.size() < 2) break;
          gap(2);
          items.push_back({I_TEXT, 24, y + 3, 120, mLineH(MF_SMALL), f[0], "", MF_SMALL, M_DIM, -1});
          textLines(f[1], MF_BODY, M_FG, 150, 306); gap(2);
          break;
        }
        case 'x': {                                                        // an example
          gap(6);
          items.push_back({I_TEXT, 24, y, 20, mLineH(bodyF), "›", "", (uint8_t)bodyF, kindCol(kind), -1});
          textLines(f[0], fItal(f[0].c_str()), M_FG, 44, 412, 1);
          if (f.size() > 1 && !f[1].empty()) textLines(f[1], fItal(f[1].c_str()), kind == K_NL ? C_UA : C_NL, 44, 412, 1);
          break;
        }
        case 'q': {                                                        // a phrase (or a glossary line) with this word
          int qk = f.size() >= 4 ? atoi(f[3].c_str()) : K_PHR;
          if (qk == K_SWR && !secW) { section("SCHELDWOORD  ·  ЛАЙКА", C_SWR); secW = true; }
          if (qk == K_PHR && !secQ) { section("ZINNEN  ·  ФРАЗИ", C_PHR); secQ = true; }
          if (qk == K_MIL && !secS) { section("★  ZIE OOK  ·  ДИВ. ТАКОЖ", C_MIL); secS = true; }
          if (f.size() >= 3) box(f[1], f[2], strtoul(f[0].c_str(), nullptr, 10), kindCol(qk));
          break;
        }
        case 's': section("SYNONIEMEN  ·  СИНОНІМИ", M_DIM); chips(split(v, '|'), kind == K_EN ? K_NL : kind, kindCol(kind)); break;
        // a card
        case 'c': {
          if (f.size() < 2) break;
          std::string c = f[1]; char t2[80]; snprintf(t2, sizeof(t2), "%s  %s", kind == K_MIL ? "★" : kind == K_SWR ? "#!" : "¶", c.c_str());
          int w = mWidth(t2, MF_SMALL) + 24;
          items.push_back({I_CHIP, 24, y, w, 30, t2, "", MF_SMALL, kindCol(kind), -1}); y += 42;
          break;
        }
        case 'W': {                                                        // a swear word: the word itself
          if (f.size() < 2) break;
          bool uk = f[0] == "uk"; std::string w = f[1];
          textLines(uk ? "Українська" : "Nederlands", uk ? MF_SMALLR : MF_SMALL, uk ? C_UA : C_NL, 24, 432); gap(2);
          textLines(w, mWidth(w.c_str(), MF_HEAD) <= 432 ? MF_HEAD : MF_TITLE, M_FG, 24, 432, 2);
          if (uk) { std::string tr = tolkTranslit(w.c_str()); gap(2); textLines(tr, MF_SMALL, M_DIM, 24, 432); }
          for (auto& l2 : lines) if (l2.size() > 1 && l2[0] == 'S') {   // how coarse it is
            static const char* LV[5] = {"", "MILD  ·  М'ЯКО", "GROF  ·  ГРУБО", "ZEER GROF  ·  ДУЖЕ ГРУБО", "KWETSEND  ·  ОБРАЗЛИВО"};
            int lv = clampi(atoi(l2.c_str() + 1), 1, 4); gap(6);
            items.push_back({I_CHIP, 24, y, mWidth(LV[lv], MF_CAPS) + 24, 26, LV[lv], "", MF_CAPS, lv >= 3 ? C_NL : C_SWR, -1}); y += 34;
          }
          (uk ? cardWordsUK : cardWordsNL) = split(w, '/');
          for (auto& x : (uk ? cardWordsUK : cardWordsNL)) { while (!x.empty() && x[0] == ' ') x.erase(0, 1); while (!x.empty() && x.back() == ' ') x.pop_back(); }
          break;
        }
        case 'L': if (f.size() >= 2) { section("LETTERLIJK  ·  ДОСЛІВНО", M_DIM); textLines(f[1], MF_TITLE, f[0] == "uk" ? C_UA : C_NL, 24, 432, 2); } break;
        case 'R': {
          if (f.size() < 2) break;
          section("ZO ZEG JE HET ECHT  ·  ЯК КАЖУТЬ НАСПРАВДІ", C_SWR);
          std::vector<std::string> ws = split(f[1], '/');
          for (auto& x : ws) { while (!x.empty() && x[0] == ' ') x.erase(0, 1); while (!x.empty() && x.back() == ' ') x.pop_back(); }
          chips(ws, K_SWR, f[0] == "uk" ? C_UA : C_NL);
          gap(8); break;
        }
        case 'S': break;
        case 'N': textLines("Nederlands", MF_SMALL, C_NL, 24, 432); gap(2); textLines(v, MF_TITLE, M_FG, 24, 432, 2); gap(14); cardWordsNL = wordsOf(v); break;
        case 'U': {
          textLines("Українська", MF_SMALLR, C_UA, 24, 432); gap(2); textLines(v, MF_TITLE, M_FG, 24, 432, 2);
          std::string tr = tolkTranslit(v.c_str()); if (tr != v) { gap(2); textLines(tr, MF_SMALL, M_DIM, 24, 432); }
          gap(14); cardWordsUK = wordsOf(v); break;
        }
        case 'G': textLines("English", MF_SMALL, C_EN, 24, 432); gap(2); textLines(v, MF_ITAL, M_DIM, 24, 432); gap(12); break;
        case 'o': {
          std::vector<std::string> L; mWrap(v.c_str(), MF_SMALL, 400, L);
          int h = L.size() * mLineH(MF_SMALL) + 18;
          items.push_back({I_NOTE, 24, y, 432, h, v, "", MF_SMALL, M_DIM, -1});
          y += h + 8; break;
        }
        default: break;
      }
    }
    if (card && (cardWordsNL.size() + cardWordsUK.size())) {
      section("WOORDEN  ·  СЛОВА", M_DIM);
      if (!cardWordsNL.empty()) chips(cardWordsNL, K_NL, C_NL);
      if (!cardWordsUK.empty()) chips(cardWordsUK, K_UK, C_UA);
      if (kind == K_SWR) { gap(8); textLines("Om te begrijpen wat je hoort, niet om te gebruiken.", MF_SMALL, M_DIM, 24, 432); }
    }
    contentH = y + 30;
    for (int i = 0; i < (int)items.size(); i++) if (items[i].link >= 0) foc.push_back(i);
    sc.x = 0; sc.y = TOP; sc.w = SCR_W; sc.h = SCR_H - TOP; sc.view = sc.h; sc.total = contentH - TOP; sc.pos = 0;
  }
  void enter() override {
    if (items.empty()) {
      build();
      if (ok) histAdd(kind, head, shortA);
    }
  }
  void tick() override { TScreen::tick(); if (sc.gliding()) { sc.tick(); uiDirty(); } }
  void draw() override {
    gfxClearTo(M_BG);
    int off = (int)sc.pos;
    clipSet(0, TOP, SCR_W, SCR_H - TOP);
    for (int i = 0; i < (int)items.size(); i++) {
      It& it = items[i];
      int yy = it.y - off;
      if (yy > SCR_H || yy + it.h < TOP) continue;
      bool f = focus >= 0 && foc[focus] == i;
      switch (it.t) {
        case I_TEXT: mText(it.s.c_str(), it.x, yy, it.col, it.font); break;
        case I_SEC: headRule(it.s.c_str(), yy, it.col); break;
        case I_LINE: hline(it.x, yy, it.w, it.col); break;
        case I_CHIP:
          if (it.link < 0) {                                             // a label (the card's topic): a small frame
            rect(it.x, yy, it.w, it.h, it.col);
            mText(it.s.c_str(), it.x + it.w / 2, yy + (it.h - mLineH(it.font)) / 2 + 1, it.col, it.font, 1);
            break;
          }
          if (f) fillRect(it.x, yy + 2, it.w, it.h - 4, it.col);          // the chosen one: printed in reverse
          mText(it.s.c_str(), it.x + it.w / 2, yy + (it.h - mLineH(it.font)) / 2 + 1, f ? M_BG : it.col, it.font, 1);
          if (!f) for (int dx = it.x + 10; dx < it.x + it.w - 10; dx += 4) hline(dx, yy + it.h - 7, 2, tint(it.col, 150));   // dotted: tap me
          break;
        case I_BOX: {
          fillRect(it.x, yy, it.w, it.h, M_CARD);
          if (f) box2(it.x, yy, it.w, it.h, it.col); else rect(it.x, yy, it.w, it.h, M_FAINT);
          fillRect(it.x + 8, yy + 10, 4, it.h - 20, it.col);
          char a[160], b[160]; snprintf(a, sizeof(a), "%s", it.s.c_str()); snprintf(b, sizeof(b), "%s", it.s2.c_str());
          int bf = fItal(b); mFit(a, MF_SEMI, 396); mFit(b, bf, 396);
          mText(a, it.x + 22, yy + 8, M_FG, MF_SEMI); mText(b, it.x + 22, yy + 35, C_UA, bf);
          break;
        }
        case I_NOTE: {
          fillRect(it.x, yy, it.w, it.h, M_CARD); rect(it.x, yy, it.w, it.h, M_FAINT);
          int nf = fSmall(it.s.c_str()); std::vector<std::string> L; mWrap(it.s.c_str(), nf, 380, L);
          mText("N.B.", it.x + 12, yy + 9, C_NL, MF_CAPS);
          for (size_t k = 0; k < L.size(); k++) mText(L[k].c_str(), it.x + 50, yy + 7 + k * mLineH(nf), M_FG, nf);
          break;
        }
      }
    }
    clipReset();
    thinBar(sc);
    // the bar at the top: back, the kind, ☆
    fillRect(0, 0, SCR_W, TOP, M_BG);
    rule2(14, TOP - 8, 452);
    icBack(26, 26, M_FG);
    badge(72, 26, kind, 15);
    const char* what = kind == K_NL ? "NEDERLANDS → УКРАЇНСЬКА" : kind == K_UK ? "УКРАЇНСЬКА → NEDERLANDS" : kind == K_EN ? "ENGLISH → NL · UA" :
                       kind == K_MIL ? "MILITAIR · ВІЙСЬКОВЕ" : kind == K_SWR ? "SCHELDWOORD · ЛАЙКА" : "ZIN · ФРАЗА";
    if (off > 60) { char h[90]; snprintf(h, sizeof(h), "%s", head.c_str()); mFit(h, MF_SEMI, 300); mText(h, 98, 12, M_FG, MF_SEMI); }
    else mText(what, 98, 18, M_DIM, MF_CAPS);
    bool fv = favHas(kind, head);
    icStar(448, 26, 15, fv ? C_UAY : M_FG, fv);
    drawToast();
  }
  void openLink(int li) {
    if (li < 0 || li >= (int)links.size()) return;
    Link& L = links[li];
    if (L.entry) openEntry(L.id); else openWord(L.kind, L.word);
  }
  void showFocus() {
    if (focus < 0) return;
    It& it = items[foc[focus]];
    float top = it.y - TOP - 40, bot = it.y + it.h - TOP - (SCR_H - TOP) + 40;
    if (sc.pos > top) sc.pos = top; if (sc.pos < bot) sc.pos = bot;
    sc.stop(); sc.clamp();
  }
  bool ev(const Ev& e) override {
    if (e.t == EV_KEY) {
      if (e.key == K_BACK) { uiBack(); return true; }
      if (e.key == K_PREV || e.key == K_NEXT) {
        int d = e.key == K_NEXT ? 1 : -1;
        if (foc.empty()) { sc.pos += d * 160; sc.stop(); sc.clamp(); uiDirty(); return true; }
        // the next link, but first scroll through long text between links
        int nf = focus < 0 ? (d > 0 ? 0 : (int)foc.size() - 1) : clampi(focus + d, 0, (int)foc.size() - 1);
        It& it = items[foc[nf]];
        float view0 = sc.pos + TOP, view1 = sc.pos + SCR_H;
        if (d > 0 && it.y > view1 + 120) { sc.pos += 180; sc.clamp(); uiDirty(); return true; }
        if (d < 0 && it.y + it.h < view0 - 120) { sc.pos -= 180; sc.clamp(); uiDirty(); return true; }
        if (nf == focus && d > 0 && sc.pos < sc.maxPos()) { sc.pos += 160; sc.clamp(); uiDirty(); return true; }
        if (nf == focus && d < 0 && sc.pos > 0) { sc.pos -= 160; sc.clamp(); uiDirty(); return true; }
        focus = nf; showFocus(); uiDirty(); return true;
      }
      if (e.key == K_OK) { if (focus >= 0) openLink(items[foc[focus]].link); return true; }
      return true;
    }
    if (e.t == EV_TAP && e.y < TOP) {
      if (e.x < 100) { uiBack(); return true; }
      if (e.x > 400 && ok) { favToggle(kind, head, shortA); tToast(favHas(kind, head) ? "Bewaard · Збережено" : "Weggehaald · Прибрано"); return true; }
      return true;
    }
    if (e.t == EV_SWIPE && e.dir == SW_RIGHT) { uiBack(); return true; }
    if (sc.ev(e)) { uiDirty(); return true; }
    if (e.t == EV_TAP) {
      int cy = e.y + (int)sc.pos;
      for (int k = 0; k < (int)foc.size(); k++) {
        It& it = items[foc[k]];
        if (e.x >= it.x - 4 && e.x < it.x + it.w + 4 && cy >= it.y - 4 && cy < it.y + it.h + 4) { focus = k; uiDirty(); openLink(it.link); return true; }
      }
    }
    return true;
  }
};
static void openEntry(uint32_t id) { uiOpen(new EntryPage(id)); }
static std::string firstVariant(const std::string& s) {
  std::string v = s.substr(0, s.find(" / "));
  size_t p; while ((p = v.find('(')) != std::string::npos) { size_t q = v.find(')', p); v.erase(p, q == std::string::npos ? std::string::npos : q - p + 1); }
  if (v.rfind("≈", 0) == 0) v = v.substr(strlen("≈"));
  return v;
}
static void openWord(int kind, const std::string& w) {
  uint32_t id;
  std::string v = kind >= K_MIL ? firstVariant(w) : w;
  if (kind == K_SWR) {                                // a swear word: its card, else the word in the dictionary
    while (!v.empty() && (v.back() == '!' || v.back() == ' ')) v.pop_back();
    if (dbFind(K_SWR, v.c_str(), id)) { openEntry(id); return; }
    kind = isCyrillic(v.c_str()) ? K_UK : K_NL;
  }
  if (dbFind(kind, v.c_str(), id)) { openEntry(id); return; }
  std::vector<Hit> h;                                 // not that very word: the closest one that starts like it
  if (dbSearch(v.c_str(), h, 1, kind) > 0) { openEntry(h[0].id); return; }
  tToast(dbReady() ? "Niet gevonden · Не знайдено" : "No dictionary on the card");
}

// ================================================================== topics (★ the glossary, ¶ the phrasebook)
struct TopicPage : TScreen {
  int ti; RowList L; std::vector<RRow> rows;
  explicit TopicPage(int t) : ti(t) { L.n = topics[t].ids.size(); L.rh = 66; rows.resize(L.n); }
  const char* name() override { return "TOPIC"; }
  void draw() override {
    gfxClearTo(M_BG);
    Topic& t = topics[ti];
    char sub[96]; snprintf(sub, sizeof(sub), "%s · %d", t.uk.c_str(), (int)t.ids.size());
    header(t.nl.c_str(), sub, kindCol(t.kind));
    L.draw([&](int i, int y, bool sel) {
      RRow& r = rows[i];
      if (!r.loaded) { r.loaded = true; dbHead(t.ids[i], r.kind, r.head, r.shortA); }
      if (sel) selRow(y, L.rh);
      fillRect(26, y + 14, 3, L.rh - 28, kindCol(t.kind));
      char a[160], b[160]; snprintf(a, sizeof(a), "%s", r.head.c_str()); snprintf(b, sizeof(b), "%s", r.shortA.c_str());
      int bf = fItal(b); mFit(a, MF_SEMI, 410); mFit(b, bf, 410);
      mText(a, 40, y + 8, M_FG, MF_SEMI); mText(b, 40, y + 35, isCyrillic(b) ? C_UA : C_NL, bf);
      hline(40, y + L.rh - 1, 418, C_LINE);
    });
    drawToast();
  }
  bool ev(const Ev& e) override {
    if (backEv(e)) { uiBack(); return true; }
    int i = L.ev(e); if (i >= 0 && !L.moved) openEntry(topics[ti].ids[i]);
    return true;
  }
};
struct TopicsPage : TScreen {
  int kind; std::vector<int> idx; RowList L;
  explicit TopicsPage(int k) : kind(k) {}
  const char* name() override { return "TOPICS"; }
  void enter() override { idx.clear(); for (int i = 0; i < (int)topics.size(); i++) if (topics[i].kind == kind) idx.push_back(i); L.n = idx.size(); L.rh = 66; }
  void draw() override {
    gfxClearTo(M_BG);
    header(kind == K_MIL ? "Militair" : kind == K_SWR ? "Scheldwoorden" : "Zinnen",
           kind == K_MIL ? "Військовий словник · military glossary" : kind == K_SWR ? "Лайка · om te begrijpen, niet om te gebruiken" : "Розмовник · phrasebook", kindCol(kind));
    if (!dbReady()) { mText("Nog geen woordenboek op de kaart", 240, 200, C_NL, MF_SEMI, 1); return; }
    L.draw([&](int i, int y, bool sel) {
      Topic& t = topics[idx[i]];
      if (sel) selRow(y, L.rh);
      char num[8]; snprintf(num, sizeof(num), "%d.", i + 1); mText(num, 44, y + 9, kindCol(kind), MF_SEMI, 2);
      char a[100]; snprintf(a, sizeof(a), "%s", t.nl.c_str()); mFit(a, MF_SEMI, 300);
      int w = mText(a, 54, y + 9, M_FG, MF_SEMI);
      char n[12]; snprintf(n, sizeof(n), "%d", (int)t.ids.size());
      int nw = mText(n, 452, y + 9, M_FG, MF_SEMI, 2);
      for (int dx = 54 + w + 8; dx < 452 - nw - 8; dx += 7) fillRect(dx, y + 9 + mAsc(MF_SEMI) - 2, 2, 2, M_DIM);   // leader dots
      char b[100]; snprintf(b, sizeof(b), "%s · %s", t.uk.c_str(), t.en.c_str()); mFit(b, MF_SMALLR, 396);
      mText(b, 54, y + 37, kindCol(kind), MF_SMALLR);
      hline(54, y + L.rh - 1, 404, C_LINE);
    });
  }
  bool ev(const Ev& e) override {
    if (backEv(e)) { uiBack(); return true; }
    int i = L.ev(e); if (i >= 0 && !L.moved) uiOpen(new TopicPage(idx[i]));
    return true;
  }
};
static Screen* topicsScreen(int kind) { return new TopicsPage(kind); }

// ================================================================== saved words, history
struct SavedPage : TScreen {
  bool history; RowList L;
  explicit SavedPage(bool h) : history(h) {}
  const char* name() override { return "SAVED"; }
  std::vector<Saved>& v() { return history ? hist : favs; }
  void enter() override { favHas(0, ""); L.n = v().size(); L.rh = 64; }
  void draw() override {
    gfxClearTo(M_BG);
    header(history ? "Geschiedenis" : "Bewaard", history ? "Історія · what you looked up" : "Збережене · ☆ on a word keeps it");
    if (!v().empty()) pill(372, 20, 92, 40, "Wissen", false, M_RED);
    if (v().empty()) mText(history ? "Nog niets · Ще нічого" : "Nog niets bewaard · ☆ bij een woord", 240, 220, M_DIM, MF_BODY, 1);
    L.draw([&](int i, int y, bool sel) {
      Saved& s = v()[i];
      if (sel) selRow(y, L.rh);
      badge(38, y + L.rh / 2, s.kind);
      char a[120], b[160]; snprintf(a, sizeof(a), "%s", s.head.c_str()); snprintf(b, sizeof(b), "%s", s.shortA.c_str());
      int bf = fSmall(b); mFit(a, MF_SEMI, 380); mFit(b, bf, 380);
      mText(a, 66, y + 8, M_FG, MF_SEMI); mText(b, 66, y + 35, s.kind == K_NL ? C_UA : s.kind == K_UK ? C_NL : M_DIM, bf);
      hline(66, y + L.rh - 1, 394, C_LINE);
    });
    drawToast();
  }
  bool ev(const Ev& e) override {
    if (backEv(e)) { uiBack(); return true; }
    if (e.t == EV_TAP && !v().empty() && inBox(e, 372, 20, 92, 40)) {
      askPaper(history ? "Geschiedenis wissen?" : "Bewaarde woorden wissen?", "Dit kan niet ongedaan worden. · Це не можна скасувати.", "Wissen", [this]() { savedClear(history); L.n = 0; uiDirty(); });
      return true;
    }
    int i = L.ev(e);
    if (i >= 0 && !L.moved && i < (int)v().size()) { Saved s = v()[i]; openWord(s.kind, s.head); }
    return true;
  }
};
static Screen* savedScreen(bool h) { return new SavedPage(h); }

// ================================================================== online translation (error.blue)
struct OnlinePage : TScreen {
  std::string q; Kb kb; bool kbOn; int dir = 0;             // dir: 0 NL -> UA, 1 UA -> NL, 2 EN -> UA, 3 UA -> EN
  explicit OnlinePage(const std::string& s) : q(s), kbOn(s.empty()) {}
  const char* name() override { return "ONLINE"; }
  static const char* from(int d) { return d == 0 ? "nl" : d == 2 ? "en" : "uk"; }
  static const char* to(int d) { return d == 1 ? "nl" : d == 3 ? "en" : "uk"; }
  void enter() override { kb.build(tc.kb); if (!q.empty()) { dir = isCyrillic(q.c_str()) ? 1 : 0; go(); } }
  void go() { if (q.empty()) return; kbOn = false; onlineAsk(q.c_str(), from(dir), to(dir)); uiDirty(); }
  void tick() override { TScreen::tick(); if (onlineState() == 1) redrawIn(200); }
  void draw() override {
    gfxClearTo(M_BG);
    icBack(26, 30, M_FG);
    mText("TELEGRAM", 52, 10, M_FG, MF_TITLE);
    mText("ТЕЛЕГРАМА · online", 52, 40, M_DIM, MF_SMALLR);
    static const char* D[4] = {"NL → UA", "UA → NL", "EN → UA", "UA → EN"};
    pill(330, 14, 136, 42, D[dir], true, C_NL);
    // the form: the text to send
    int fh = kbOn ? 176 : 140;
    fillRect(14, 66, 452, fh, rgb(0xf7, 0xf1, 0xe1)); box2(14, 66, 452, fh, M_FG);
    mText("TE VERTALEN · ДЛЯ ПЕРЕКЛАДУ", 28, 74, M_DIM, MF_CAPS);
    for (int ly = 92 + mLineH(MF_SEMI) - 4; ly < 66 + fh - 6; ly += mLineH(MF_SEMI)) hline(28, ly, 424, M_FAINT);
    std::vector<std::string> L; mWrap(q.empty() ? (kbOn ? "Typ een zin · Введіть речення" : "") : q.c_str(), MF_SEMI, 420, L);
    int y = 92; for (size_t i = 0; i < L.size() && y + mLineH(MF_SEMI) < 66 + fh; i++) { mText(L[i].c_str(), 30, y, q.empty() ? M_DIM : M_FG, q.empty() ? MF_BODY : MF_SEMI); y += mLineH(MF_SEMI); }
    if (kbOn) { kb.draw(); return; }
    // the answer, as the telegram that came back
    int st = onlineState();
    if (st == 1) { mText("Het telegram wordt verstuurd…", 240, 290, M_DIM, MF_ITAL, 1); int k = (msNow() / 200) % 8; for (int i = 0; i < 8; i++) mDisc(184 + i * 16, 330, 4, i == k ? C_NL : M_FAINT); }
    else if (st == 2 || st == -1) {
      mText(st == 2 ? "ANTWOORD · ВІДПОВІДЬ" : "NIET GELUKT · НЕ ВДАЛОСЯ", 28, 218, st == 2 ? C_UA : M_RED, MF_CAPS);
      hline(28, 236, 424, M_FG);
      std::vector<std::string> A; mWrap(onlineResult(), st == 2 ? MF_TITLE : MF_SEMI, 424, A);
      int yy = 244; for (size_t i = 0; i < A.size() && yy < 380; i++) { mText(A[i].c_str(), 28, yy, st == 2 ? M_FG : M_RED, st == 2 ? MF_TITLE : MF_SEMI); yy += mLineH(st == 2 ? MF_TITLE : MF_SEMI); }
      if (st == 2 && dir != 3 && to(dir)[0] == 'u') { std::string tr = tolkTranslit(onlineResult()); char t[200]; snprintf(t, sizeof(t), "%s", tr.c_str()); mFit(t, MF_SMALL, 424); mText(t, 28, yy + 2, M_DIM, MF_SMALL); }
    }
    mText("Machinevertaling: controleer het · check it", 240, 398, M_DIM, MF_SMALL, 1);
    pill(14, 426, 150, 44, "Typen", false, C_NL);
    if (st == 2) pill(316, 426, 150, 44, "Opzoeken", false, C_NL);
    drawToast();
  }
  bool ev(const Ev& e) override {
    if (e.t == EV_KEY && e.key == K_BACK) { if (kbOn && !q.empty()) { kbOn = false; uiDirty(); } else uiBack(); return true; }
    if (e.t == EV_KEY && e.key == K_OK) { go(); return true; }
    if (e.t == EV_KEY) { dir = (dir + (e.key == K_NEXT ? 1 : 3)) % 4; go(); uiDirty(); return true; }
    if (e.t == EV_SWIPE && e.dir == SW_RIGHT && !kbOn) { uiBack(); return true; }
    if (e.t != EV_TAP) return true;
    if (e.y < 60 && e.x < 60) { uiBack(); return true; }
    if (inBox(e, 330, 14, 136, 42)) { dir = (dir + 1) % 4; go(); uiDirty(); return true; }
    if (kbOn && e.y >= Kb::Y - 6) {
      std::string letter; int a = kb.tap(e.x, e.y, letter);
      if (a == 0) q += letter; else if (a == 1) backspace(q); else if (a == 2) { kb.build(kb.lang ? 0 : 1); }
      else if (a == 3) { if (!q.empty() && q.back() != ' ') q += ' '; } else if (a == 4) { dir = isCyrillic(q.c_str()) ? (dir == 3 ? 3 : 1) : (dir == 2 ? 2 : 0); go(); }
      uiDirty(); return true;
    }
    if (!kbOn && e.y >= 66 && e.y < 206) { kbOn = true; uiDirty(); return true; }
    if (!kbOn && inBox(e, 14, 426, 150, 44)) { kbOn = true; uiDirty(); return true; }
    if (!kbOn && onlineState() == 2 && inBox(e, 316, 426, 150, 44)) {
      if (mainPage) { mainPage->q = q; mainPage->setKb(false); mainPage->doSearch(); }
      uiBack(); return true;
    }
    return true;
  }
};
static void openOnline(const std::string& t) { uiOpen(new OnlinePage(t)); }

// ================================================================== the dictionary on the card
static void fmtMB(char* o, size_t n, uint64_t b) { snprintf(o, n, "%.1f MB", b / 1048576.0); }
struct DataPage : TScreen {
  const char* name() override { return "DATA"; }
  void enter() override { if (S.net == NET_UP && !ds.remote[0] && ds.st != DS_LOADING) dataCheck(); }
  void tick() override { TScreen::tick(); if (ds.st == DS_LOADING || ds.st == DS_CHECKING) redrawIn(300); }
  void draw() override {
    gfxClearTo(M_BG);
    header("Woordenboek", "Словник · the dictionary on the SD card (A:\\TOLK)");
    char t[120], a[24], b[24];
    int y = 100;
    if (dbReady()) { fmtMB(a, sizeof(a), dbBytes()); snprintf(t, sizeof(t), "On the card: %s · %s", dbVersion(), a); }
    else snprintf(t, sizeof(t), S.sd ? "Not on the card yet" : "No SD card in the cube");
    mText(t, 28, y, dbReady() ? M_FG : C_NL, MF_SEMI); y += 34;
    if (dbReady()) { snprintf(t, sizeof(t), "%u entries · %d topics", (unsigned)dbEntries(), (int)topics.size()); mText(t, 28, y, M_DIM, MF_SMALL); y += 26; }
    if (ds.remote[0]) { fmtMB(a, sizeof(a), ds.remoteBytes); snprintf(t, sizeof(t), "On error.blue: %s · %s", ds.remote, a); mText(t, 28, y, M_DIM, MF_SMALL); y += 26; }
    y += 10;
    if (ds.st == DS_LOADING) {
      uint64_t tot = ds.need ? ds.need : 1;
      int pct = (int)(ds.got * 100 / tot);
      rect(28, y, 424, 16, M_FG); fillRect(30, y + 2, 420 * clampi(pct, 0, 100) / 100, 12, M_FG);   // the press, filling up
      fmtMB(a, sizeof(a), ds.got); fmtMB(b, sizeof(b), ds.need);
      snprintf(t, sizeof(t), "%d%%  ·  %s of %s", pct, a, b); mText(t, 28, y + 24, M_FG, MF_SEMI); y += 60;
    }
    if (ds.msg[0]) { std::vector<std::string> L; mWrap(ds.msg, MF_SMALL, 424, L); for (auto& l : L) { mText(l.c_str(), 28, y, ds.st == DS_FAILED ? M_RED : M_DIM, MF_SMALL); y += 20; } }
    // the buttons
    bool loading = ds.st == DS_LOADING;
    const char* main = loading ? "Stop" : !dbReady() ? "Download" : ds.newer ? "Update" : "Check";
    pill(28, 330, 200, 48, main, true, loading ? M_RED : C_UA);
    if (dbReady() && !loading) pill(252, 330, 200, 48, "Delete", false, M_RED);
    std::vector<std::string> L;
    mWrap("Downloads once (about 40 MB, WiFi), then everything works without internet. Needs the SD card.", MF_SMALL, 424, L);
    hline(28, 390, 424, M_FAINT);
    int yy = 398; for (auto& l : L) { mText(l.c_str(), 28, yy, M_DIM, MF_SMALL); yy += 20; }
    if (S.net != NET_UP) { pill(28, 270, 200, 44, "WiFi…", false, C_UA); }
    drawToast();
  }
  bool ev(const Ev& e) override {
    if (backEv(e)) { uiBack(); return true; }
    if (e.t == EV_KEY && e.key == K_OK) { goMain(); return true; }
    if (e.t != EV_TAP) return true;
    if (inBox(e, 28, 330, 200, 48)) { goMain(); return true; }
    if (dbReady() && ds.st != DS_LOADING && inBox(e, 252, 330, 200, 48)) {
      askPaper("Woordenboek weghalen?", "Het gaat van de SD-kaart af. Bewaarde woorden blijven.", "Weghalen", []() { dataDelete(); uiDirty(); });
      return true;
    }
    if (S.net != NET_UP && inBox(e, 28, 270, 200, 44)) { uiOpen(wifiScreen()); return true; }
    return true;
  }
  void goMain() {
    if (ds.st == DS_LOADING) { dataStop(); return; }
    if (S.net != NET_UP) { uiOpen(wifiScreen()); return; }
    if (dbReady() && !ds.newer) { ds.remote[0] = 0; dataCheck(); return; }
    dataGet(); uiDirty();
  }
};
static Screen* dataScreen() { return new DataPage(); }

// ================================================================== WiFi
struct WifiPage : TScreen {
  WifiNet nets[16]; int nn = -1, mode = 0; uint32_t joinAt = 0, scanAt = 0; char joining[33] = "", fail[64] = "";
  const char* name() override { return "WIFI"; }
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
    kbOpen(saved ? "PASSWORD (EMPTY = THE SAVED ONE)" : "PASSWORD", "", 63, [join, ss, saved](const char* p) { if (!p[0] && !saved) return; join(ss, p[0] ? p : nullptr); }, false);
  }
  void tick() override {
    TScreen::tick();
    uint32_t now = msNow();
    if (mode == 1) {
      if (S.net == NET_UP && !strcmp(S.ssid, joining)) { netHold = false; mode = 0; tToast("Connected"); uiBack(); return; }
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
    header("WiFi", S.net == NET_UP ? S.ssid : "Not connected · for the download and online translation");
    if (mode == 1) {
      char t[64]; snprintf(t, sizeof(t), "Connecting to %s", joining); mFit(t, MF_SEMI, 400);
      mText(t, 240, 220, M_FG, MF_SEMI, 1);
      int k = (msNow() / 250) % 8; for (int i = 0; i < 8; i++) mDisc(184 + i * 16, 270, 4, i == k ? M_FG : M_FAINT);
      return;
    }
    if (fail[0]) { char f[64]; snprintf(f, sizeof(f), "%s", fail); mFit(f, MF_SMALL, 400); mText(f, 28, 84, M_RED, MF_SMALL); }
    if (nn < 0) { mText("Looking for WiFi…", 240, 230, M_DIM, MF_SEMI, 1); return; }
    if (!nn) mText("No WiFi found", 240, 230, M_DIM, MF_SEMI, 1);
    for (int i = 0; i < nn && i < 5; i++) {
      int y = 108 + i * 58;
      char s[40]; snprintf(s, sizeof(s), "%s", nets[i].ssid); mFit(s, MF_SEMI, 280);
      mText(s, 28, y + 14, M_FG, MF_SEMI);
      if (nets[i].saved) mText("saved", 28 + mWidth(s, MF_SEMI) + 10, y + 18, M_DIM, MF_SMALL);
      int bars = nets[i].rssi > -55 ? 4 : nets[i].rssi > -67 ? 3 : nets[i].rssi > -78 ? 2 : 1;
      for (int b = 0; b < 4; b++) fillRect(408 + b * 9, y + 38 - (6 + b * 5), 6, 6 + b * 5, b < bars ? M_FG : M_FAINT);
      if (!nets[i].open) mText("•", 390, y + 14, M_DIM, MF_SEMI, 1);
      hline(28, y + 57, 424, C_LINE);
    }
    pill(170, 420, 140, 42, "Scan again", false, C_UA);
  }
  bool ev(const Ev& e) override {
    if (backEv(e)) { uiBack(); return true; }
    if (e.t != EV_TAP || mode == 1) return true;
    if (inBox(e, 170, 420, 140, 42)) { fail[0] = 0; scan(); return true; }
    if (e.y >= 108 && e.y < 108 + 5 * 58) pick((e.y - 108) / 58);
    return true;
  }
};
static Screen* wifiScreen() { return new WifiPage(); }

// ================================================================== about
struct AboutPage : TScreen {
  std::vector<std::pair<std::string, int>> L; Scroll sc; int contentH = 0;
  const char* name() override { return "ABOUT"; }
  void enter() override {
    const char* T[] = {
      "#TOLK-CUBE " CUBE_VERSION,
      "A Dutch ↔ Ukrainian dictionary for interpreters, with English, a military glossary and a phrasebook. Everything is on the SD card: no internet needed.",
      "#Using it",
      "Type on the keyboard. NL / УКР switches the letters. Results come as you type: Dutch, Ukrainian and English words, ★ glossary cards and ¶ phrases. A word form finds its word (liep → lopen, танка → танк).",
      "Tap a translation or a synonym to open that word. ☆ keeps a word (Saved).",
      "Buttons: - / + the previous / next row or link. Hold +: open it. Hold -: back. PWR: screen off / on; twice: settings.",
      "#How good is it?",
      "★ The military glossary and the phrasebook are made for TOLK-CUBE by hand (ranks: the closest equivalent, ≈). Check them before you rely on them.",
      "#! Scheldwoorden: Dutch and Ukrainian swear words, each with its word-for-word translation, what you'd really say in the other language, and how coarse it is (mild, coarse, very coarse, hurtful). To understand what you hear, not to use.",
      "Most Dutch ↔ Ukrainian translations are found through the English meaning both words share (soldaat = soldier = солдат). That works well for most words, but can bring in a wrong one: the English meanings are always shown too.",
      "Online translation (error.blue) is a machine translation.",
      "#Where it comes from",
      "Wiktionary (CC BY-SA 3.0): Dutch and Ukrainian words, meanings, forms, stress and pronunciations, via kaikki.org (wiktextract) and xxyzz/Proficiency.",
      "dmklinger/ukrainian (CC BY-SA 3.0): Ukrainian meanings (Wiktionary + DBnary), stressed forms, how common words are.",
      "FreeDict Dutch-English and English-Dutch (GPL).",
      "Open Dutch WordNet (CC BY-SA 4.0): Dutch synonyms. mythes-uk thesaurus (LibreOffice): Ukrainian synonyms.",
      "Tatoeba (CC BY 2.0 FR): Dutch-Ukrainian example sentences.",
      "The game Tussen de Linies (error.blue): instructor phrases.",
      "Printed like an old newspaper. Letters: Old Standard TT and UnifrakturMaguntia (SIL OFL 1.1), IPA from DejaVu Serif.",
    };
    L.clear(); int y = 100;
    for (const char* t : T) {
      bool h = t[0] == '#'; std::vector<std::string> w; mWrap(h ? t + 1 : t, h ? MF_SEMI : MF_BODY, 424, w);
      if (h) y += 12;
      for (auto& s : w) { L.push_back({s, (h ? 1 : 0) | (y << 1)}); y += mLineH(h ? MF_SEMI : MF_BODY); }
      y += 6;
    }
    contentH = y + 20;
    sc.x = 0; sc.y = 88; sc.w = SCR_W; sc.h = SCR_H - 88; sc.view = sc.h; sc.total = contentH - 88;
  }
  void tick() override { TScreen::tick(); if (sc.gliding()) { sc.tick(); uiDirty(); } }
  void draw() override {
    gfxClearTo(M_BG);
    clipSet(0, 88, SCR_W, SCR_H - 88);
    for (auto& l : L) {
      int y = (l.second >> 1) - (int)sc.pos;
      if (y < 60 || y > SCR_H) continue;
      mText(l.first.c_str(), 28, y, l.second & 1 ? C_NL : M_FG, l.second & 1 ? MF_SEMI : MF_BODY);
    }
    clipReset(); thinBar(sc);
    fillRect(0, 0, SCR_W, 88, M_BG);
    header("Over De Tolk", "Про програму · about");
  }
  bool ev(const Ev& e) override {
    if (backEv(e)) { uiBack(); return true; }
    if (e.t == EV_KEY) { sc.pos += e.key == K_NEXT ? 160 : -160; sc.stop(); sc.clamp(); uiDirty(); return true; }
    if (sc.ev(e)) uiDirty();
    return true;
  }
};
static Screen* aboutScreen() { return new AboutPage(); }

// ================================================================== settings
struct SettingsPage : TScreen {
  RowList L; std::vector<std::string> lab, val; std::vector<int> act;
  enum { A_DATA, A_WIFI, A_KB, A_IPA, A_BIG, A_BRIGHT, A_OFF, A_CLICK, A_AUTO, A_ABOUT, A_FW, A_BIOS, A_RESTART, A_POWER };
  const char* name() override { return "SETTINGS"; }
  void fill() {
    lab.clear(); val.clear(); act.clear();
    char t[96], a[24];
    auto add = [&](const char* l, const std::string& v, int ac) { lab.push_back(l); val.push_back(v); act.push_back(ac); };
    if (dbReady()) { fmtMB(a, sizeof(a), dbBytes()); snprintf(t, sizeof(t), "%s · %s%s", dbVersion(), a, ds.newer ? " · new version" : ""); }
    else snprintf(t, sizeof(t), ds.st == DS_LOADING ? "downloading…" : "not on the card");
    add("Dictionary · Словник", t, A_DATA);
    add("WiFi", S.net == NET_UP ? S.ssid : "not connected", A_WIFI);
    add("Keyboard starts in", tc.kb ? "Українська" : "Nederlands", A_KB);
    add("Pronunciation (IPA)", tc.ipa ? "shown" : "hidden", A_IPA);
    add("Bigger letters", tc.big ? "on" : "off", A_BIG);
    snprintf(t, sizeof(t), "%d%%", cfg.bright); add("Brightness", t, A_BRIGHT);
    int s = OFF_SECS[clampi(cfg.offIdx, 0, N_OFF - 1)];
    if (!s) snprintf(t, sizeof(t), "never"); else if (s < 60) snprintf(t, sizeof(t), "%d s", s); else snprintf(t, sizeof(t), "%d min", s / 60);
    add("Screen off after", t, A_OFF);
    add("Key clicks", cfg.clicks ? "on" : "off", A_CLICK);
    add("Look for a newer dictionary", tc.autoUpd ? "yes (once a day)" : "no", A_AUTO);
    add("About and sources", "", A_ABOUT);
    snprintf(t, sizeof(t), "%s %s%s", FW_NAME, CUBE_VERSION, S.upd == UPD_NEW ? " · update!" : ""); add("Firmware", t, A_FW);
    add("ERROR-BIOS menu (other firmwares)", "", A_BIOS);
    add("Restart", "", A_RESTART);
    add("Power off", "", A_POWER);
    L.n = lab.size(); L.rh = 58; L.y0 = 92;
  }
  void enter() override { fill(); }
  void tick() override { TScreen::tick(); static uint32_t at = 0; if (msNow() - at > 1000) { at = msNow(); fill(); uiDirty(); } }
  void draw() override {
    gfxClearTo(M_BG);
    header("Instellingen", "Налаштування · settings");
    L.draw([&](int i, int y, bool sel) {
      if (sel) selRow(y, L.rh);
      int a = act[i];
      uint16_t c = a == A_POWER || a == A_RESTART ? M_RED : M_FG;
      mText(lab[i].c_str(), 28, y + (val[i].empty() ? 17 : 7), c, MF_SEMI);
      if (!val[i].empty()) { char v[90]; snprintf(v, sizeof(v), "%s", val[i].c_str()); int vf = fSmall(v); mFit(v, vf, 400); mText(v, 28, y + 34, a == A_DATA && !dbReady() ? C_NL : M_DIM, vf); }
      hline(28, y + L.rh - 1, 424, C_LINE);
    });
    drawToast();
  }
  void doAct(int a) {
    switch (a) {
      case A_DATA: uiOpen(dataScreen()); return;
      case A_WIFI: uiOpen(wifiScreen()); return;
      case A_KB: tc.kb = !tc.kb; tcSave(); if (mainPage) mainPage->kb.build(tc.kb); break;
      case A_IPA: tc.ipa = !tc.ipa; tcSave(); break;
      case A_BIG: tc.big = !tc.big; tcSave(); break;
      case A_BRIGHT: cfg.bright = cfg.bright >= 100 ? 10 : clampi(cfg.bright + 15, 10, 100); cfgSave(); break;
      case A_OFF: cfg.offIdx = (cfg.offIdx + 1) % N_OFF; cfgSave(); break;
      case A_CLICK: cfg.clicks = !cfg.clicks; cfgSave(); break;
      case A_AUTO: tc.autoUpd = !tc.autoUpd; tcSave(); break;
      case A_ABOUT: uiOpen(aboutScreen()); return;
      case A_FW:
        if (S.upd == UPD_NEW) { netUpdateInstall(); tToast("Installing the update…"); }
        else { netUpdateCheck(); tToast("Looking for an update…"); }
        break;
      case A_BIOS: if (!biosMenu()) tToast("ERROR-BIOS isn't on this cube"); return;
      case A_RESTART: askPaper("Opnieuw starten?", "TOLK-CUBE start opnieuw.", "Herstart", []() { sysRestart(); }); return;
      case A_POWER: askPaper("Uitzetten?", "PWR zet hem weer aan.", "Uit", []() { sysPowerOff(); }); return;
    }
    fill(); uiDirty();
  }
  bool ev(const Ev& e) override {
    if (backEv(e)) { uiBack(); return true; }
    int i = L.ev(e); if (i >= 0 && !L.moved) doAct(act[i]);
    return true;
  }
};
void tolkSettingsOpen() {
  Screen* s = uiCurrent();
  if (s && !strcmp(s->name(), "SETTINGS")) return;
  uiOpen(new SettingsPage());
}

// ================================================================== the buttons
// - / + : previous / next; held: back (-) / open (+). PWR: screen off / on; twice: settings.
struct Btn { bool down = false, held = false; uint32_t at = 0; };
static Btn bs[2];
static bool pwrPending = false; static uint32_t pwrAt = 0;
static bool hook(int id, bool down) {
  uint32_t now = msNow();
  if (id == 2) {                                        // the power chip tells a press when it's let go
    if (pwrPending && now - pwrAt < 450) { pwrPending = false; uiWake(); tolkSettingsOpen(); }
    else { pwrPending = true; pwrAt = now; }
    return true;
  }
  if (id < 0 || id > 1) return false;
  if (cfg.btnSwap) id ^= 1;
  Btn& b = bs[id];
  if (down && !b.down) { b.down = true; b.held = false; b.at = now; }
  else if (!down && b.down) {
    b.down = false;
    if (!b.held) {
      if (!uiAwake()) { uiWake(); return true; }
      if (cfg.clicks) snd(SND_KEY);
      uiKey(id ? K_NEXT : K_PREV);
    }
  }
  return true;
}
static void buttonsTick(uint32_t now) {
  for (int id = 0; id < 2; id++) {
    Btn& b = bs[id];
    if (b.down && !b.held && now - b.at > 480) {
      b.held = true;
      if (!uiAwake()) { uiWake(); continue; }
      if (cfg.clicks) snd(SND_OK);
      uiKey(id ? K_OK : K_BACK);
    }
  }
  if (pwrPending && now - pwrAt > 450) { pwrPending = false; if (uiAwake()) uiSleep(); else uiWake(); }
}

// ================================================================== start, loop
Screen* tolkStart() {
  cfg.tapWake = 1;
  btnHook = hook;
  mainPage = new MainPage();
  return mainPage;
}
void tolkLoop() {
  static bool started = false; static bool sdWas = false; static uint32_t checkAt = 0; static bool autoGet = false;
  uint32_t now = msNow();
  if (!started) {                                       // C: and the card are there now (after setup())
    started = true;
    tcLoad();
    sdWas = S.sd;
    if (S.sd) { dbOpen(); favHas(0, ""); }
    if (mainPage) mainPage->kb.build(tc.kb);
    uiDirty();
  }
  buttonsTick(now);
  dataTick();
  // the card taken out / put in again
  if (S.sd != sdWas) { sdWas = S.sd; if (S.sd) { dbOpen(); favs.clear(); hist.clear(); favHas(0, ""); } else dbClose(); uiDirty(); }
  // no dictionary yet, WiFi there: get it (once by itself; after that from Settings)
  if (!autoGet && S.sd && !dbReady() && S.net == NET_UP && ds.st == DS_NONE && now > 4000) { autoGet = true; dataGet(); uiOpen(dataScreen()); }
  // a newer dictionary on error.blue? (only a look, once a day; the download stays the user's choice)
  if (tc.autoUpd && dbReady() && S.net == NET_UP && !ds.remote[0] && ds.st == DS_NONE && ((!checkAt && now > 60000) || now - checkAt > 600000)) {
    checkAt = now;
    time_t t = time(nullptr);
    if (t > 1700000000 && (uint32_t)t - tc.checkedAt > 86400) { tc.checkedAt = t; tcSave(); dataCheck(); }
  }
  tcFlush();
}
