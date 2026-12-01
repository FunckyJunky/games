// bios_ui.cpp: ERROR-BIOS's screens, in the ERROR-DOS look (VT323, green on black). Everything the base system
// decides is here; the hardware is behind bios.h (CubeBios.ino on the cube, sim/bios_sim.cpp on a PC).
//   BOOT   the start-up lines (memory, SD card, slot, WiFi), then: a firmware asked for its update -> it's
//          downloaded and loaded by itself, then the firmware starts again; else the list
//   LIST   the firmwares (error.blue's catalog + what's on the SD card + what's in the slot); START, WIFI
//   INFO   one firmware: in the cube / on the SD card / on error.blue, its notes; LOAD + START (or START / UPDATE)
//   WIFI   the networks it finds (saved first); tap one, type the password on the keyboard
// Touch, or the buttons: - / + choose, hold + = OK, hold - = back. PWR held: off.
#include "bios.h"
#include "bios_font.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

// ------------------------------------------------------------------ drawing
static inline uint16_t rgb(uint32_t c) { return ((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x001F); }
static inline uint16_t blend(uint16_t d, uint16_t s, uint32_t a) {
  uint32_t dd = (d | ((uint32_t)d << 16)) & 0x07E0F81F, ss = (s | ((uint32_t)s << 16)) & 0x07E0F81F;
  uint32_t r = ((((ss - dd) * a) >> 5) + dd) & 0x07E0F81F;
  return (uint16_t)(r | (r >> 16));
}
static uint16_t FG, DIM, BG, RED, WARN;
static void fill(int x, int y, int w, int h, uint16_t c) {
  if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; }
  if (x + w > SCR) w = SCR - x; if (y + h > SCR) h = SCR - y;
  if (w <= 0 || h <= 0) return;
  for (int j = 0; j < h; j++) { uint16_t* r = fb + (y + j) * SCR + x; for (int i = 0; i < w; i++) r[i] = c; }
}
static void frame(int x, int y, int w, int h, uint16_t c) { fill(x, y, w, 2, c); fill(x, y + h - 2, w, 2, c); fill(x, y, 2, h, c); fill(x + w - 2, y, 2, h, c); }
static void dbox(int x, int y, int w, int h, uint16_t c) { frame(x, y, w, h, c); frame(x + 5, y + 5, w - 10, h - 10, c); }
static uint32_t cpNext(const char*& s) {
  uint8_t c = (uint8_t)*s++;
  if (c < 0x80) return c;
  int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
  uint32_t cp = c & (0x3F >> n);
  while (n-- && (*s & 0xC0) == 0x80) cp = (cp << 6) | (*s++ & 0x3F);
  return cp;
}
static const CubeGlyph* glyph(uint32_t cp) {
  int lo = 0, hi = FONT_T.n - 1;
  while (lo <= hi) { int m = (lo + hi) / 2; uint32_t v = FONT_T.g[m].cp; if (v == cp) return &FONT_T.g[m]; if (v < cp) lo = m + 1; else hi = m - 1; }
  return nullptr;
}
static int tlen(const char* s) { int n = 0; while (*s) { cpNext(s); n++; } return n; }
static int text(int x, int y, const char* s, uint16_t c) {
  while (*s) {
    uint32_t cp = cpNext(s);
    const CubeGlyph* g = glyph(cp); if (!g) g = glyph('?');
    if (g && g->w && cp != ' ') {
      const uint8_t* d = FONT_T.data + g->off;
      for (int j = 0; j < g->h; j++) {
        int yy = y + g->y + j;
        for (int i = 0; i < g->w; i++) {
          uint8_t v = *d++; if (!v) continue;
          int xx = x + g->x + i;
          if ((unsigned)xx >= SCR || (unsigned)yy >= SCR) continue;
          int core = v >> 4, gl = v & 15;
          int a = core * 32 / 15 + (gl * (15 - core) * 32 * 35 / 100) / 225;   // the letter + a little ERROR-DOS glow
          if (a > 32) a = 32;
          if (a) { uint16_t& p = fb[yy * SCR + xx]; p = a >= 32 ? c : blend(p, c, a); }
        }
      }
    }
    x += FONT_T.cw;
  }
  return x;
}
static void textC(int cx, int y, const char* s, uint16_t c) { text(cx - tlen(s) * FONT_T.cw / 2, y, s, c); }
static void textR(int rx, int y, const char* s, uint16_t c) { text(rx - tlen(s) * FONT_T.cw, y, s, c); }
static void cut(char* s, int n) { const char* p = s; for (int i = 0; i < n && *p; i++) cpNext(p); *(char*)p = 0; }
struct Btn { int x, y, w, h; };
static bool inside(const Btn& b, int x, int y) { return x >= b.x - 4 && x < b.x + b.w + 4 && y >= b.y - 4 && y < b.y + b.h + 4; }
static void button(const Btn& b, const char* l, bool on, uint16_t c = 0) {
  if (!c) c = FG;
  if (on) { fill(b.x, b.y, b.w, b.h, c); textC(b.x + b.w / 2, b.y + (b.h - 32) / 2, l, BG); }
  else { frame(b.x, b.y, b.w, b.h, c); textC(b.x + b.w / 2, b.y + (b.h - 32) / 2, l, c); }
}
static int wrap(const char* s, int cols, char out[][40], int max) {
  int n = 0; char line[40] = ""; int ll = 0;
  char w[64];
  while (*s && n < max) {
    while (*s == ' ') s++;
    int k = 0; while (*s && *s != ' ' && k < 62) w[k++] = *s++; w[k] = 0;
    if (!k) break;
    int wl = tlen(w);
    if (ll && ll + 1 + wl > cols) { snprintf(out[n++], 40, "%s", line); line[0] = 0; ll = 0; if (n >= max) break; }
    if (ll) { strcat(line, " "); ll++; }
    if ((int)strlen(line) + k < 39) { strcat(line, w); ll += wl; }
  }
  if (ll && n < max) snprintf(out[n++], 40, "%s", line);
  return n;
}

// ------------------------------------------------------------------ the firmwares
struct Fw {
  char id[16], name[24], about[44], info[72];          // from the catalog
  char ver[16], path[72], md5[36], notes[124];         // from its info file (firmware.json) on error.blue
  uint32_t size;
  char sdVer[16], sdMd5[36];                           // the copy on the SD card
};
static Fw fws[12];
static int nfw = 0;
static char slotId[16] = "", slotVer[16] = "";
static bool slotOk = false;
static char* jbuf = nullptr;
static const int JMAX = 16384;

static const char* jstr(const char* s, const char* key, char* out, int n) {
  char k[24]; snprintf(k, sizeof(k), "\"%s\"", key);
  for (const char* p = strstr(s, k); p; p = strstr(p + 1, k)) {
    const char* q = p + strlen(k);
    while (*q == ' ' || *q == '\n' || *q == '\r' || *q == '\t') q++;
    if (*q != ':') continue;
    q++; while (*q == ' ' || *q == '\n' || *q == '\r' || *q == '\t') q++;
    if (*q != '"') continue;
    q++; int i = 0;
    while (*q && *q != '"' && i < n - 1) { if (*q == '\\' && q[1]) q++; out[i++] = *q++; }
    out[i] = 0;
    return q;
  }
  if (n) out[0] = 0;
  return nullptr;
}
static long jnum(const char* s, const char* key) {
  char k[24]; snprintf(k, sizeof(k), "\"%s\"", key);
  const char* p = strstr(s, k); if (!p) return -1;
  p += strlen(k); while (*p == ' ' || *p == ':') p++;
  return atol(p);
}
static void upper(char* s) { for (; *s; s++) if (*s >= 'a' && *s <= 'z') *s -= 32; }
static void parseCatalog(const char* b) {
  nfw = 0;
  const char* p = strstr(b, "\"firmwares\"");
  if (!p) return;
  while (nfw < 12 && (p = strchr(p, '{'))) {
    const char* e = strchr(p, '}'); if (!e) break;
    char seg[512]; int l = e - p + 1; if (l > 511) l = 511; memcpy(seg, p, l); seg[l] = 0;
    Fw& f = fws[nfw]; memset(&f, 0, sizeof(f));
    jstr(seg, "id", f.id, sizeof(f.id)); jstr(seg, "name", f.name, sizeof(f.name));
    jstr(seg, "about", f.about, sizeof(f.about)); jstr(seg, "info", f.info, sizeof(f.info));
    if (f.id[0] && f.name[0]) nfw++;
    p = e + 1;
  }
}
static void parseInfo(Fw& f, const char* b) {
  jstr(b, "ver", f.ver, sizeof(f.ver)); jstr(b, "path", f.path, sizeof(f.path));
  jstr(b, "md5", f.md5, sizeof(f.md5)); jstr(b, "notes", f.notes, sizeof(f.notes));
  long s = jnum(b, "size"); f.size = s > 0 ? (uint32_t)s : 0;
}
static void sdCopy(Fw& f) {                            // A:\FIRMWARE\<id>.sd: "ver md5" of the .bin next to it
  f.sdVer[0] = f.sdMd5[0] = 0;
  char p[64], b[96]; int n = 0;
  snprintf(p, sizeof(p), FW_DIR "/%s.bin", f.id); if (hwFileSize(p) <= 0) return;
  snprintf(p, sizeof(p), FW_DIR "/%s.sd", f.id);
  if (!hwReadFile(p, b, sizeof(b) - 1, &n)) return;
  b[n] = 0; sscanf(b, "%15s %35s", f.sdVer, f.sdMd5);
}
// the list: error.blue's (when online, then kept on the SD card), else the SD card's; then the slot
static void refresh(bool net, Progress pr) {
  if (!jbuf) jbuf = (char*)malloc(JMAX);
  if (!jbuf) return;
  int n = -1;
  nfw = 0;
  if (net && hwOnline()) {
    if (pr) pr(-1, "THE LIST FROM ERROR.BLUE");
    n = hwFetch(CATALOG_PATH, jbuf, JMAX - 1);
    if (n > 0) { jbuf[n] = 0; parseCatalog(jbuf); if (nfw && hwSd()) hwWriteFile(FW_DIR "/catalog.json", jbuf, n); }
  }
  if (!nfw && hwSd() && hwReadFile(FW_DIR "/catalog.json", jbuf, JMAX - 1, &n)) { jbuf[n] = 0; parseCatalog(jbuf); }
  for (int i = 0; i < nfw; i++) {
    Fw& f = fws[i]; char p[64];
    snprintf(p, sizeof(p), FW_DIR "/%s.json", f.id);
    bool got = false;
    if (net && hwOnline() && f.info[0]) {
      if (pr) pr(-1, f.name);
      n = hwFetch(f.info, jbuf, JMAX - 1);
      if (n > 0) { jbuf[n] = 0; parseInfo(f, jbuf); got = true; if (hwSd()) hwWriteFile(p, jbuf, n); }
    }
    if (!got && hwSd() && hwReadFile(p, jbuf, JMAX - 1, &n)) { jbuf[n] = 0; parseInfo(f, jbuf); }
    sdCopy(f);
  }
  slotOk = hwSlot(slotId, slotVer);
  if (slotOk && slotId[0]) {                           // a firmware in the slot that the list doesn't know
    bool known = false; for (int i = 0; i < nfw; i++) if (!strcmp(fws[i].id, slotId)) known = true;
    if (!known && nfw < 12) { Fw& f = fws[nfw++]; memset(&f, 0, sizeof(f)); snprintf(f.id, sizeof(f.id), "%s", slotId); snprintf(f.name, sizeof(f.name), "%s", slotId); upper(f.name); snprintf(f.about, sizeof(f.about), "in the cube"); }
  }
}
static Fw* slotFw() { for (int i = 0; i < nfw; i++) if (slotOk && !strcmp(fws[i].id, slotId)) return &fws[i]; return nullptr; }

// ------------------------------------------------------------------ screens
enum { S_BOOT, S_LIST, S_INFO, S_WIFI, S_KB, S_MSG };
static int scr = S_BOOT, sel = 0, top = 0, info = 0;
static bool dirty = true;
static uint32_t lastAct = 0;
static char msgT[40] = "", msgS[120] = ""; static int msgBack = S_LIST; static uint32_t msgUntil = 0; static bool msgBoot = false;
static Net nets[16]; static int nn = 0, wsel = 0, wtop = 0;
static char kbFor[33] = "", kbText[65] = ""; static int kbLayer = 0; static bool kbSaved = false;
static const Btn B_LEFT = {30, 396, 260, 50}, B_RIGHT = {300, 396, 150, 50};

static void header(const char* title) {
  fill(0, 0, SCR, SCR, BG);
  text(44, 18, title, FG);
  int pct; bool usb; hwBattery(&pct, &usb);
  char b[16]; if (pct >= 0) snprintf(b, sizeof(b), "%s%d%%", usb ? "+" : "", pct); else snprintf(b, sizeof(b), "%s", usb ? "USB" : "");
  textR(436, 18, b, DIM);
  fill(30, 56, 420, 2, DIM);
}
// a long job (downloading, loading): its own screen, drawn as it goes
static char busyT[40] = "";
static void busy(int pct, const char* what) {
  fill(0, 0, SCR, SCR, BG);
  dbox(30, 130, 420, 220, FG);
  textC(240, 156, busyT, FG);
  char w[30]; snprintf(w, sizeof(w), "%s", what ? what : ""); cut(w, 24);
  textC(240, 206, w, DIM);
  if (pct >= 0) {
    frame(60, 256, 360, 30, FG); fill(64, 260, 352 * (pct > 100 ? 100 : pct) / 100, 22, FG);
    char p[8]; snprintf(p, sizeof(p), "%d%%", pct); textC(240, 296, p, FG);
  } else { int k = (hwMs() / 300) % 4; char d[8] = ""; for (int i = 0; i < k; i++) strcat(d, "."); textC(240, 256, d, FG); }
  textC(240, 440, "DON'T SWITCH OFF", WARN);
  hwShow();
}
static void message(const char* t, const char* s, int back, uint32_t ms = 0, bool thenBoot = false) {
  snprintf(msgT, sizeof(msgT), "%s", t); snprintf(msgS, sizeof(msgS), "%s", s);
  msgBack = back; msgUntil = ms ? hwMs() + ms : 0; msgBoot = thenBoot; scr = S_MSG; dirty = true;
}

// load a firmware: onto the SD card first when there is one (a copy for next time, offline), then into the slot
static bool load(Fw& f) {
  snprintf(busyT, sizeof(busyT), "LOADING %s", f.name);
  char bin[64]; snprintf(bin, sizeof(bin), FW_DIR "/%s.bin", f.id);
  bool net = f.ver[0] && f.path[0] && hwOnline();
  const char* file = nullptr;
  if (hwSd()) {
    bool have = f.sdVer[0] && (!f.ver[0] || !strcmp(f.sdVer, f.ver));
    if (!have && net) {
      snprintf(busyT, sizeof(busyT), "DOWNLOADING %s", f.name);
      if (!hwDownload(f.path, bin, f.size, f.md5, busy)) { message("DOWNLOAD FAILED", "Check the WiFi and try again. The cube keeps what it had.", S_LIST); return false; }
      char p[64], b[64]; snprintf(p, sizeof(p), FW_DIR "/%s.sd", f.id); int n = snprintf(b, sizeof(b), "%s %s", f.ver, f.md5);
      hwWriteFile(p, b, n); snprintf(f.sdVer, sizeof(f.sdVer), "%s", f.ver); snprintf(f.sdMd5, sizeof(f.sdMd5), "%s", f.md5);
      have = true;
    }
    if (have) file = bin;
  }
  if (!file && !net) { message("CAN'T LOAD IT", "It isn't on the SD card, and there's no WiFi to get it.", S_LIST); return false; }
  snprintf(busyT, sizeof(busyT), "LOADING %s", f.name);
  long fsz = file ? hwFileSize(bin) : 0;
  if (!hwFlash(file, file ? nullptr : f.path, file ? (uint32_t)fsz : f.size, file ? f.sdMd5 : f.md5, busy)) {
    slotOk = hwSlot(slotId, slotVer);
    message("LOADING FAILED", "The firmware in the cube may be broken now: try LOAD again.", S_LIST);
    return false;
  }
  hwSetSlot(f.id, file ? f.sdVer : f.ver);
  snprintf(busyT, sizeof(busyT), "STARTING %s", f.name); busy(100, "");
  hwBoot();
  return true;
}

// ALL TO SD (1.1): every firmware on error.blue onto the SD card (the ones it doesn't have, or has older); none is
// loaded. Then each starts from the card, also without WiFi.
static bool allReady() { return hwSd() && hwOnline() && nfw > 0; }
static void allToSd() {
  if (!hwSd()) { message("NO SD CARD", "Put a FAT32 card in first.", S_LIST); return; }
  if (!hwOnline()) { message("NO WIFI", "Connect to WiFi first: tap WIFI at the top.", S_LIST); return; }
  int need = 0;
  for (int i = 0; i < nfw; i++) if (fws[i].ver[0] && fws[i].path[0] && strcmp(fws[i].sdVer, fws[i].ver)) need++;
  if (!need) { message("ALL ON THE SD CARD", "Every firmware is on the card already, the newest of each.", S_LIST); return; }
  int k = 0, bad = 0;
  for (int i = 0; i < nfw; i++) {
    Fw& f = fws[i];
    if (!f.ver[0] || !f.path[0] || !strcmp(f.sdVer, f.ver)) continue;
    k++;
    snprintf(busyT, sizeof(busyT), "%d/%d %s", k, need, f.name);
    busy(0, "TO THE SD CARD");
    char bin[64]; snprintf(bin, sizeof(bin), FW_DIR "/%s.bin", f.id);
    if (!hwDownload(f.path, bin, f.size, f.md5, busy)) { bad++; continue; }
    char p[64], b[64]; snprintf(p, sizeof(p), FW_DIR "/%s.sd", f.id); int n = snprintf(b, sizeof(b), "%s %s", f.ver, f.md5);
    hwWriteFile(p, b, n); snprintf(f.sdVer, sizeof(f.sdVer), "%s", f.ver); snprintf(f.sdMd5, sizeof(f.sdMd5), "%s", f.md5);
  }
  lastAct = hwMs();
  if (bad) { char m[64]; snprintf(m, sizeof(m), "%d of %d didn't come. Check the WiFi and try again.", bad, need); message("NOT ALL OF THEM", m, S_LIST); }
  else message("ALL ON THE SD CARD", "Each one starts from the card now, also without WiFi.", S_LIST);
}

// ------------------------------------------------------------------ the start
static int bootY = 86;
static void bootLine(const char* l, const char* r, uint16_t c) {
  text(44, bootY, l, DIM);
  int x = 44 + tlen(l) * 15; for (; x < 300; x += 15) text(x, bootY, ".", DIM);
  text(306, bootY, r, c);
  bootY += 34; hwShow();
}
static char bootWhat[40] = "";
static void bootProg(int, const char* w) {
  snprintf(bootWhat, sizeof(bootWhat), "%s", w ? w : ""); cut(bootWhat, 26);
  fill(30, 420, 420, 34, BG); text(44, 420, bootWhat, DIM); hwShow();
}
void uiBegin() {
  FG = rgb(0x39ff7a); DIM = rgb(0x1b7a3c); BG = rgb(0x031208); RED = rgb(0xff5a6a); WARN = rgb(0xffb43a);
  lastAct = hwMs();
  fill(0, 0, SCR, SCR, BG);
  text(44, 18, "ERROR-BIOS " BIOS_VERSION, FG);
  textR(436, 18, "error.blue", DIM);
  fill(30, 56, 420, 2, DIM);
  hwShow();
  bootLine("MEMORY", "OK", FG);
  bootLine("SD CARD", hwSd() ? hwSdInfo() : "NONE", hwSd() ? FG : WARN);
  slotOk = hwSlot(slotId, slotVer);
  char s[40]; if (slotOk) { snprintf(s, sizeof(s), "%s %s", slotId, slotVer); upper(s); } else snprintf(s, sizeof(s), "EMPTY");
  bootLine("FIRMWARE", s, slotOk ? FG : WARN);
  char todo[16] = ""; bool asked = hwTodo(todo, sizeof(todo));
  char saved[1][33];
  if (hwSaved(saved, 1) > 0) {
    bool ok = hwConnectSaved(bootProg);
    bootLine("WIFI", ok ? hwSsidNow() : "NOT IN REACH", ok ? FG : WARN);
  } else bootLine("WIFI", "NONE SAVED", WARN);
  refresh(true, bootProg);
  bootLine("FIRMWARES", nfw ? "LIST READY" : "NO LIST", nfw ? FG : WARN);
  // a firmware asked for its update: get it, load it, start it again (no one needs to be there)
  if (asked && !strcmp(todo, "update")) {
    Fw* f = slotFw();
    if (f && f->ver[0] && strcmp(f->ver, slotVer)) { if (load(*f)) return; }
    else if (slotOk) { bootProg(0, "NOTHING NEWER: STARTING"); hwBoot(); return; }
    if (slotOk) { message("UPDATE FAILED", "Starting the firmware that's in the cube.", S_LIST, 5000, true); return; }
  }
  scr = S_LIST; dirty = true;
  if (!slotOk && nfw) { sel = 0; }
}

// ------------------------------------------------------------------ the list
static const int ROW = 68, LY = 74;
static void drawList() {
  header("ERROR-BIOS " BIOS_VERSION);
  char st[48];
  snprintf(st, sizeof(st), "WIFI %s", hwOnline() ? hwSsidNow() : "OFF"); cut(st, 16);
  int y0 = LY;
  // the status line
  char sd[24]; snprintf(sd, sizeof(sd), "%s", hwSd() ? hwSdInfo() : "NO SD");
  text(44, y0, st, hwOnline() ? DIM : WARN); textR(436, y0, sd, hwSd() ? DIM : WARN);
  y0 += 40;
  if (!nfw) {
    dbox(30, y0, 420, 4 * ROW, DIM);
    textC(240, y0 + 70, "NO FIRMWARES YET", WARN);
    textC(240, y0 + 110, hwOnline() ? "ERROR.BLUE DIDN'T ANSWER" : "CONNECT TO WIFI FIRST", DIM);
  }
  if (sel < top) top = sel; if (sel >= top + 4) top = sel - 3;
  for (int r = 0; r < 4 && top + r < nfw; r++) {
    int i = top + r, y = y0 + r * ROW; Fw& f = fws[i]; bool on = i == sel;
    if (on) fill(30, y, 420, ROW - 4, FG);
    uint16_t c = on ? BG : FG, d = on ? BG : DIM;
    text(44, y + 4, f.name, c);
    bool loaded = slotOk && !strcmp(f.id, slotId);
    char v[24] = ""; snprintf(v, sizeof(v), "%s", loaded ? slotVer : f.ver[0] ? f.ver : f.sdVer);
    textR(436, y + 4, v, c);
    char s[40];
    if (loaded && f.ver[0] && strcmp(f.ver, slotVer)) snprintf(s, sizeof(s), "IN THE CUBE · NEW: %s", f.ver);
    else if (loaded) snprintf(s, sizeof(s), "IN THE CUBE");
    else if (f.sdVer[0]) snprintf(s, sizeof(s), "ON THE SD CARD");
    else if (f.ver[0]) snprintf(s, sizeof(s), "ON ERROR.BLUE · %.1f MB", f.size / 1048576.0);
    else snprintf(s, sizeof(s), "%s", f.about[0] ? f.about : "NOT THERE YET");
    cut(s, 26);
    text(58, y + 34, s, loaded && f.ver[0] && strcmp(f.ver, slotVer) ? (on ? BG : WARN) : d);
  }
  if (nfw > 4) {                                     // where in the list (a bar at the right)
    int h = 4 * ROW - 4; fill(455, y0, 2, h, DIM);
    fill(453, y0 + h * top / nfw, 6, h * 4 / nfw, FG);
  }
  if (slotOk) { char l[32]; Fw* f = slotFw(); snprintf(l, sizeof(l), "START %s", f ? f->name : slotId); cut(l, 16); button(B_LEFT, l, true); }
  button(B_RIGHT, allReady() ? "ALL TO SD" : "WIFI", false);
}
static int rowAt(int y) { int y0 = LY + 40; if (y < y0 || y >= y0 + 4 * ROW) return -1; int i = top + (y - y0) / ROW; return i < nfw ? i : -1; }

// ------------------------------------------------------------------ one firmware
static void drawInfo() {
  Fw& f = fws[info];
  header(f.name);
  text(44, 74, f.about, DIM);
  bool loaded = slotOk && !strcmp(f.id, slotId);
  char b[48];
  text(44, 124, "IN THE CUBE", DIM); textR(436, 124, loaded ? slotVer : "-", loaded ? FG : DIM);
  text(44, 158, "ON THE SD CARD", DIM); textR(436, 158, f.sdVer[0] ? f.sdVer : hwSd() ? "-" : "NO CARD", f.sdVer[0] ? FG : DIM);
  if (f.ver[0]) snprintf(b, sizeof(b), "%s", f.ver); else snprintf(b, sizeof(b), "%s", hwOnline() ? "-" : "NO WIFI");
  text(44, 192, "ON ERROR.BLUE", DIM); textR(436, 192, b, f.ver[0] ? FG : DIM);
  fill(30, 234, 420, 2, DIM);
  char L[4][40]; int n = wrap(f.notes, 26, L, 4);
  for (int i = 0; i < n; i++) text(44, 248 + i * 34, L[i], DIM);
  const char* act = loaded && (!f.ver[0] || !strcmp(f.ver, slotVer)) ? "START" : loaded ? "UPDATE+START" : "LOAD+START";
  button(B_LEFT, act, true);
  button(B_RIGHT, "BACK", false);
}
static void infoGo() {
  Fw& f = fws[info];
  bool loaded = slotOk && !strcmp(f.id, slotId);
  if (loaded && (!f.ver[0] || !strcmp(f.ver, slotVer))) { snprintf(busyT, sizeof(busyT), "STARTING %s", f.name); busy(100, ""); hwBoot(); return; }
  load(f);
}

// ------------------------------------------------------------------ WiFi
static void scan() {
  fill(0, 0, SCR, SCR, BG); header("WIFI"); textC(240, 220, "SCANNING...", FG); hwShow();
  nn = hwScan(nets, 16); if (nn < 0) nn = 0;
  for (int a = 0; a < nn; a++) for (int b = a + 1; b < nn; b++)
    if ((nets[b].saved && !nets[a].saved) || (nets[b].saved == nets[a].saved && nets[b].rssi > nets[a].rssi)) { Net t = nets[a]; nets[a] = nets[b]; nets[b] = t; }
  wsel = 0; wtop = 0; dirty = true;
}
static const int WY = 104, WROW = 56, WROWS = 5;
static void drawWifi() {
  header("WIFI");
  text(44, 70, hwOnline() ? hwSsidNow() : "TAP YOURS", hwOnline() ? FG : DIM);
  if (!nn) textC(240, 220, "NO WIFI FOUND", WARN);
  if (wsel < wtop) wtop = wsel; if (wsel >= wtop + WROWS) wtop = wsel - WROWS + 1;
  for (int r = 0; r < WROWS && wtop + r < nn; r++) {
    int i = wtop + r, y = WY + r * WROW; Net& n = nets[i]; bool on = i == wsel;
    if (on) fill(30, y + 2, 420, WROW - 6, FG);
    uint16_t c = on ? BG : FG;
    char s[34]; snprintf(s, sizeof(s), "%s", n.ssid); cut(s, 18);
    text(44, y + 12, s, c);
    if (n.saved) text(44 + tlen(s) * 15 + 8, y + 12, "*", c);
    int bars = n.rssi > -55 ? 4 : n.rssi > -67 ? 3 : n.rssi > -78 ? 2 : 1;
    for (int b = 0; b < 4; b++) { int h = 6 + b * 6; if (b < bars) fill(392 + b * 11, y + 38 - h, 8, h, c); else frame(392 + b * 11, y + 38 - h, 8, h, on ? BG : DIM); }
    if (!n.open) { frame(364, y + 22, 16, 14, c); frame(368, y + 15, 8, 9, c); }
  }
  button(B_LEFT, "SCAN AGAIN", false);
  button(B_RIGHT, "BACK", false);
}
static void join(const char* ssid, const char* pass) {
  snprintf(busyT, sizeof(busyT), "CONNECTING");
  if (hwConnect(ssid, pass, busy)) { refresh(true, busy); scr = S_LIST; dirty = true; }
  else message("COULDN'T CONNECT", "Wrong password, or too far away? Try again.", S_WIFI);
}
static void pick(int i) {
  if (i < 0 || i >= nn) return;
  if (nets[i].open) { join(nets[i].ssid, ""); return; }
  snprintf(kbFor, sizeof(kbFor), "%s", nets[i].ssid); kbText[0] = 0; kbLayer = 0; kbSaved = nets[i].saved;
  scr = S_KB; dirty = true;
}

// ------------------------------------------------------------------ the keyboard (for WiFi passwords)
static const char* KB[3][4] = {
  {"1234567890", "qwertyuiop", "asdfghjkl", "zxcvbnm"},
  {"1234567890", "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"},
  {"!@#$%^&*()", "-_=+[]{};:", "'\",.<>/?\\|", "`~ "}};
static const int KX = 20, KY = 150, KW = 40, KH = 50, KG = 4;
static void drawKb() {
  header("PASSWORD");
  char f[40]; snprintf(f, sizeof(f), "%s", kbFor); cut(f, 26); text(44, 70, f, DIM);
  frame(30, 102, 420, 42, FG);
  char t[40]; int L = tlen(kbText); const char* p = kbText; for (int i = 0; i < L - 25; i++) cpNext(p);
  snprintf(t, sizeof(t), "%s", p); text(40, 108, t, FG);
  if ((hwMs() / 500) % 2) fill(40 + tlen(t) * 15, 112, 10, 24, FG);
  for (int r = 0; r < 4; r++) {
    const char* row = KB[kbLayer][r]; int n = strlen(row), x0 = KX + (10 - n) * (KW + KG) / 2;
    for (int k = 0; k < n; k++) {
      int x = x0 + k * (KW + KG), y = KY + r * (KH + KG);
      frame(x, y, KW, KH, DIM); char c[2] = {row[k], 0}; textC(x + KW / 2, y + 9, row[k] == ' ' ? "_" : c, FG);
    }
  }
  int y = KY + 4 * (KH + KG);
  static const char* SPEC[] = {"ABC", "#+=", "DEL", "OK"};
  for (int s = 0; s < 4; s++) { int x = KX + s * 110; Btn b = {x, y, 104, KH}; bool on = s == 3; const char* l = SPEC[s];
    if (s == 0) l = kbLayer == 0 ? "ABC" : "abc"; if (s == 1) l = kbLayer == 2 ? "abc" : "#+="; button(b, l, on); }
  text(44, y + KH + 10, kbSaved ? "EMPTY = THE SAVED ONE" : "", DIM);
}
static void kbTap(int x, int y) {
  for (int r = 0; r < 4; r++) {
    const char* row = KB[kbLayer][r]; int n = strlen(row), x0 = KX + (10 - n) * (KW + KG) / 2;
    for (int k = 0; k < n; k++) {
      int kx = x0 + k * (KW + KG), ky = KY + r * (KH + KG);
      if (x >= kx - 2 && x < kx + KW + 2 && y >= ky - 2 && y < ky + KH + 2) {
        int l = strlen(kbText); if (l < 63) { kbText[l] = row[k]; kbText[l + 1] = 0; }
        dirty = true; return;
      }
    }
  }
  int by = KY + 4 * (KH + KG);
  if (y >= by - 2 && y < by + KH + 2) {
    int s = (x - KX) / 110;
    if (s == 0) kbLayer = kbLayer == 1 ? 0 : 1;
    else if (s == 1) kbLayer = kbLayer == 2 ? 0 : 2;
    else if (s == 2) { int l = strlen(kbText); if (l) kbText[l - 1] = 0; }
    else if (s == 3) {
      if (!kbText[0] && !kbSaved) return;
      join(kbFor, kbText[0] ? kbText : nullptr); return;
    }
    dirty = true;
  }
}

// ------------------------------------------------------------------ messages
static void drawMsg() {
  fill(0, 0, SCR, SCR, BG);
  dbox(30, 110, 420, 260, msgUntil ? FG : RED);
  textC(240, 136, msgT, msgUntil ? FG : RED);
  char L[4][40]; int n = wrap(msgS, 24, L, 4);
  for (int i = 0; i < n; i++) textC(240, 190 + i * 34, L[i], FG);
  if (!msgUntil) button({170, 300, 140, 50}, "OK", true);
}

// ------------------------------------------------------------------ input, the loop
void uiTap(int x, int y) {
  lastAct = hwMs(); dirty = true;
  if (scr == S_LIST) {
    int i = rowAt(y);
    if (i >= 0) { sel = i; info = i; scr = S_INFO; return; }
    if (slotOk && inside(B_LEFT, x, y)) { snprintf(busyT, sizeof(busyT), "STARTING"); busy(100, slotId); hwBoot(); return; }
    if (inside(B_RIGHT, x, y)) { if (allReady()) allToSd(); else { scr = S_WIFI; scan(); } return; }
    if (y >= LY - 10 && y < LY + 34) { scr = S_WIFI; scan(); return; }      // the WIFI line at the top
  } else if (scr == S_INFO) {
    if (inside(B_LEFT, x, y)) infoGo();
    else if (inside(B_RIGHT, x, y)) scr = S_LIST;
  } else if (scr == S_WIFI) {
    if (inside(B_LEFT, x, y)) { scan(); return; }
    if (inside(B_RIGHT, x, y)) { scr = S_LIST; return; }
    if (y >= WY && y < WY + WROWS * WROW) { int i = wtop + (y - WY) / WROW; if (i < nn) { wsel = i; pick(i); } }
  } else if (scr == S_KB) {
    if (y < 96) { scr = S_WIFI; return; }
    kbTap(x, y);
  } else if (scr == S_MSG) {
    if (!msgUntil) scr = msgBack;
  }
}
void uiKey(int k) {
  lastAct = hwMs(); dirty = true;
  if (k == K_PWR) { hwPowerOff(); return; }
  if (scr == S_LIST) {
    if (k == K_NEXT && nfw) sel = (sel + 1) % nfw;
    else if (k == K_PREV && nfw) sel = (sel + nfw - 1) % nfw;
    else if (k == K_OK && nfw) { info = sel; scr = S_INFO; }
  } else if (scr == S_INFO) {
    if (k == K_OK) infoGo(); else if (k == K_BACK) scr = S_LIST;
  } else if (scr == S_WIFI) {
    if (k == K_NEXT && nn) wsel = (wsel + 1) % nn;
    else if (k == K_PREV && nn) wsel = (wsel + nn - 1) % nn;
    else if (k == K_OK) pick(wsel);
    else if (k == K_BACK) scr = S_LIST;
  } else if (scr == S_KB) {
    if (k == K_BACK) scr = S_WIFI;
  } else if (scr == S_MSG) {
    if (!msgUntil && (k == K_OK || k == K_BACK)) scr = msgBack;
  }
}
void uiLoop() {
  uint32_t now = hwMs();
  if (scr == S_MSG && msgUntil && (int32_t)(now - msgUntil) >= 0) { if (msgBoot && slotOk) { hwBoot(); return; } scr = msgBack; msgUntil = 0; dirty = true; }
  if (scr == S_KB) { static uint32_t blink = 0; if (now - blink > 500) { blink = now; dirty = true; } }
  // left alone: after 3 minutes the firmware in the cube starts again (so the paper still comes in the morning);
  // with nothing loaded, on battery: off after 10 minutes
  if (scr == S_LIST && slotOk && now - lastAct > 180000) { snprintf(busyT, sizeof(busyT), "STARTING"); busy(100, slotId); hwBoot(); return; }
  int pct; bool usb; hwBattery(&pct, &usb);
  if (!usb && pct >= 0 && now - lastAct > 600000) hwPowerOff();
  if (!dirty) return;
  dirty = false;
  switch (scr) {
    case S_LIST: drawList(); break;
    case S_INFO: drawInfo(); break;
    case S_WIFI: drawWifi(); break;
    case S_KB: drawKb(); break;
    case S_MSG: drawMsg(); break;
    default: return;
  }
  hwShow();
}
