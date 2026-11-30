// jsapp.cpp: see jsapp.h. One app at a time, its JavaScript heap in PSRAM.
#include "jsapp.h"
#include "duktape.h"
#include "paperfont.h"
#include "../ui/ui.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#ifdef ARDUINO
#include <esp_heap_caps.h>
static void* jsA(void*, duk_size_t n) { return heap_caps_malloc(n ? n : 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); }
static void* jsR(void*, void* p, duk_size_t n) { return heap_caps_realloc(p, n ? n : 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); }
static void jsF(void*, void* p) { heap_caps_free(p); }
#else
static void* jsA(void*, duk_size_t n) { return malloc(n ? n : 1); }
static void* jsR(void*, void* p, duk_size_t n) { return realloc(p, n ? n : 1); }
static void jsF(void*, void* p) { free(p); }
#endif

static duk_context* ctx = nullptr;
static char appId[24] = "";
static bool wantExit = false;
static int fpsWant = 30;
static bool awakeOn = true;           // stayAwake(false): the cube may turn the screen off as usual
static bool keepOn = false;           // keep(true): the picture stays from frame to frame (trails); overlay() draws on top, not kept
static char crash[160] = "";

static void fatal(void*, const char* msg) {
  // Duktape can't go on: there's no way back from here but a restart
  printf("JS FATAL: %s\n", msg ? msg : "?");
  sysRestart();
  for (;;) {}
}

// ------------------------------------------------------------------ helpers
static int I(duk_context* c, int i, int d) {     // a whole number (NaN = the default, huge = cut to +-1000000)
  if (!duk_is_number(c, i)) return d;
  double v = duk_get_number(c, i);
  if (v != v) return d;
  return v > 1e6 ? 1000000 : v < -1e6 ? -1000000 : (int)floor(v);
}
static double D(duk_context* c, int i, double d) { return duk_is_number(c, i) ? duk_get_number(c, i) : d; }
static uint16_t C(duk_context* c, int i) { return duk_is_number(c, i) ? rgb((uint32_t)duk_get_number(c, i)) : C_FG; }

// ------------------------------------------------------------------ drawing
static duk_ret_t j_cls(duk_context* c) { gfxClearTo(duk_is_number(c, 0) ? C(c, 0) : C_BG); return 0; }
static duk_ret_t j_rect(duk_context* c) { fillRect(I(c, 0, 0), I(c, 1, 0), I(c, 2, 0), I(c, 3, 0), C(c, 4)); return 0; }
static duk_ret_t j_frame(duk_context* c) { rect(I(c, 0, 0), I(c, 1, 0), I(c, 2, 0), I(c, 3, 0), C(c, 4)); return 0; }
static duk_ret_t j_line(duk_context* c) { line(I(c, 0, 0), I(c, 1, 0), I(c, 2, 0), I(c, 3, 0), C(c, 4)); return 0; }
static duk_ret_t j_thick(duk_context* c) { thickLine(I(c, 0, 0), I(c, 1, 0), I(c, 2, 0), I(c, 3, 0), I(c, 4, 3), C(c, 5)); return 0; }
static int R(duk_context* c, int i, int d) { int r = I(c, i, d); return r < 0 ? 0 : r > 1200 ? 1200 : r; }   // a radius: not so big it takes forever
static duk_ret_t j_circ(duk_context* c) { fillCircle(I(c, 0, 0), I(c, 1, 0), R(c, 2, 1), C(c, 3)); return 0; }
static duk_ret_t j_ring(duk_context* c) { ring(I(c, 0, 0), I(c, 1, 0), R(c, 2, 1), R(c, 4, 2), C(c, 3)); return 0; }
static duk_ret_t j_pset(duk_context* c) { pset(I(c, 0, 0), I(c, 1, 0), C(c, 2)); return 0; }
static duk_ret_t j_fade(duk_context* c) { blendRect(I(c, 0, 0), I(c, 1, 0), I(c, 2, 0), I(c, 3, 0), C(c, 4), (int)(D(c, 5, 0.5) * 32)); return 0; }
static duk_ret_t j_text(duk_context* c) {
  const char* s = duk_safe_to_string(c, 0);
  int size = I(c, 4, 1), f = size >= 3 ? FH : size == 2 ? FB : FT, align = I(c, 5, 0);
  int x = I(c, 1, 0), y = I(c, 2, 0);
  bool glow = duk_is_boolean(c, 6) ? duk_get_boolean(c, 6) : true;
  int w = textW(f, s);
  if (align == 1) x -= w / 2; else if (align == 2) x -= w;
  drawText(f, x, y, s, C(c, 3), glow ? TX_GLOW : TX_FLAT);
  duk_push_int(c, w);
  return 1;
}
static duk_ret_t j_textw(duk_context* c) { int size = I(c, 1, 1); duk_push_int(c, textW(size >= 3 ? FH : size == 2 ? FB : FT, duk_safe_to_string(c, 0))); return 1; }
static duk_ret_t j_box(duk_context* c) { dosBox(I(c, 0, 0), I(c, 1, 0), I(c, 2, 0), I(c, 3, 0), C(c, 4)); return 0; }
static duk_ret_t j_button(duk_context* c) {
  const char* s = duk_safe_to_string(c, 0);
  int x = I(c, 1, 0), y = I(c, 2, 0), w = I(c, 3, 120), h = I(c, 4, 50);
  bool on = duk_is_boolean(c, 5) && duk_get_boolean(c, 5);
  if (on) { invBar(x, y, w, h); drawTextC(FT, x + w / 2, y + (h - LH) / 2, s, C_BG, TX_FLAT); }
  else { rect(x, y, w, h, C_FG); rect(x + 1, y + 1, w - 2, h - 2, C_FG); drawTextC(FT, x + w / 2, y + (h - LH) / 2, s, C_FG); }
  return 0;
}
static duk_ret_t j_bar(duk_context* c) { meter(I(c, 0, 0), I(c, 1, 0), I(c, 2, 100), I(c, 3, 30), I(c, 4, 0), true); return 0; }

// ------------------------------------------------------------------ newspaper letters, pictures, clip (NEWS-CUBE 1.1)
// ptext(s, x, y, c, font, align): proportional letters (paperfont.h: 0 BODY, 1 ITAL, 2 BOLD, 3 HEAD, 4 MAST, 5 BIG),
// y = the top of the line, align 0 left / 1 centre / 2 right. Returns the width. ptextw(s, font). pfont(font) ->
// [line height, ascent, size]. Letters a font doesn't have are drawn as '?'.
static uint32_t pNext(const char*& s) {
  uint8_t c = (uint8_t)*s++;
  if (c < 0x80) return c;
  int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
  uint32_t cp = c & (0x3F >> n);
  for (int i = 0; i < n && (*s & 0xC0) == 0x80; i++) cp = (cp << 6) | (*s++ & 0x3F);
  return cp;
}
static const PaperGlyph* pglyph(const PaperFont* f, uint32_t cp) {
  int lo = 0, hi = f->n - 1;
  while (lo <= hi) { int m = (lo + hi) / 2; if (f->g[m].cp == cp) return &f->g[m]; if (f->g[m].cp < cp) lo = m + 1; else hi = m - 1; }
  return cp == '?' ? nullptr : pglyph(f, '?');
}
static int pwidth(const PaperFont* f, const char* s) {
  int w = 0;
  while (*s) { const PaperGlyph* g = pglyph(f, pNext(s)); if (g) w += g->adv; }
  return w;
}
static void pdraw(const PaperFont* f, int x, int y, const char* s, uint16_t c) {
  int base = y + f->asc;
  while (*s) {
    const PaperGlyph* g = pglyph(f, pNext(s));
    if (!g) continue;
    const uint8_t* d = f->data + g->off;
    int gx = x + g->x, gy = base + g->y;
    if (g->w && gx < SCR_W && gx + g->w > 0 && gy < SCR_H && gy + g->h > 0)
      for (int j = 0, k = 0; j < g->h; j++)
        for (int i = 0; i < g->w; i++, k++) {
          int a = (k & 1) ? (d[k >> 1] & 15) : (d[k >> 1] >> 4);
          if (a) pblend(gx + i, gy + j, c, a >= 15 ? 32 : a * 2 + 1);
        }
    x += g->adv;
  }
}
static const PaperFont* PFn(duk_context* c, int i) { int f = I(c, i, 0); return PAPER_FONTS[f < 0 ? 0 : f >= N_PAPER_FONTS ? N_PAPER_FONTS - 1 : f]; }
static duk_ret_t j_ptext(duk_context* c) {
  const char* s = duk_safe_to_string(c, 0);
  const PaperFont* f = PFn(c, 4);
  int x = I(c, 1, 0), y = I(c, 2, 0), align = I(c, 5, 0), w = pwidth(f, s);
  if (align == 1) x -= w / 2; else if (align == 2) x -= w;
  pdraw(f, x, y, s, C(c, 3));
  duk_push_int(c, w);
  return 1;
}
// the same type for the firmware's own screens (NEWS-CUBE 1.2: its WiFi and settings pages look like the paper)
int paperText(const char* s, int x, int y, uint16_t c, int font, int align) {
  const PaperFont* f = PAPER_FONTS[font < 0 || font >= N_PAPER_FONTS ? 0 : font];
  int w = pwidth(f, s);
  if (align == 1) x -= w / 2; else if (align == 2) x -= w;
  pdraw(f, x, y, s, c);
  return w;
}
int paperWidth(const char* s, int font) { return pwidth(PAPER_FONTS[font < 0 || font >= N_PAPER_FONTS ? 0 : font], s); }
static duk_ret_t j_ptextw(duk_context* c) { duk_push_int(c, pwidth(PFn(c, 1), duk_safe_to_string(c, 0))); return 1; }
static duk_ret_t j_pfont(duk_context* c) {
  const PaperFont* f = PFn(c, 0);
  duk_idx_t a = duk_push_array(c);
  duk_push_int(c, f->lh); duk_put_prop_index(c, a, 0);
  duk_push_int(c, f->asc); duk_put_prop_index(c, a, 1);
  duk_push_int(c, f->size); duk_put_prop_index(c, a, 2);
  return 1;
}
// picture(x, y, w, h, bpp, scale, data, colours): a picture packed as base64: w x h pixels, bpp 1 / 2 / 4 bits each
// (rows from the top, the first pixel in the high bits), each pixel drawn scale x scale. colours = [0xRRGGBB, ...] for
// the values 0, 1, 2...; -1 = see-through. Returns false when the data is too short.
static int b64v(char ch) {
  if (ch >= 'A' && ch <= 'Z') return ch - 'A';
  if (ch >= 'a' && ch <= 'z') return ch - 'a' + 26;
  if (ch >= '0' && ch <= '9') return ch - '0' + 52;
  if (ch == '+' || ch == '-') return 62;
  if (ch == '/' || ch == '_') return 63;
  return -1;
}
static duk_ret_t j_picture(duk_context* c) {
  int x = I(c, 0, 0), y = I(c, 1, 0), w = I(c, 2, 0), h = I(c, 3, 0), bpp = I(c, 4, 1), sc = I(c, 5, 1);
  duk_size_t n = 0;
  const char* d = duk_is_string(c, 6) ? duk_get_lstring(c, 6, &n) : "";
  if (bpp != 1 && bpp != 2 && bpp != 4) bpp = 1;
  if (sc < 1) sc = 1; if (sc > 8) sc = 8;
  if (w <= 0 || h <= 0 || w > 960 || h > 960) { duk_push_false(c); return 1; }
  int32_t pal[16]; int np = 1 << bpp;
  for (int i = 0; i < 16; i++) pal[i] = i == 0 ? -1 : 0;
  if (duk_is_array(c, 7)) for (int i = 0; i < np; i++) {
    duk_get_prop_index(c, 7, i);
    pal[i] = duk_is_number(c, -1) ? (int32_t)duk_get_number(c, -1) : -1;
    duk_pop(c);
  }
  uint16_t col[16]; for (int i = 0; i < np; i++) col[i] = pal[i] < 0 ? 0 : rgb((uint32_t)pal[i]);
  uint32_t acc = 0; int bits = 0; duk_size_t k = 0; int px = 0, py = 0;
  long total = (long)w * h;
  for (long p = 0; p < total; p++) {
    while (bits < bpp) {
      int v = -1;
      while (k < n && (v = b64v(d[k++])) < 0) {}
      if (v < 0) { duk_push_false(c); return 1; }
      acc = (acc << 6) | v; bits += 6;
    }
    int idx = (acc >> (bits - bpp)) & (np - 1); bits -= bpp; acc &= (1u << bits) - 1;   // pixels packed on, no row padding
    if (pal[idx] >= 0) { if (sc == 1) pset(x + px, y + py, col[idx]); else fillRect(x + px * sc, y + py * sc, sc, sc, col[idx]); }
    if (++px == w) { px = 0; py++; }
  }
  duk_push_true(c);
  return 1;
}
// clip(x, y, w, h): drawing stays inside; clip() = the whole screen again (reset after every frame too)
static duk_ret_t j_clip(duk_context* c) {
  if (duk_get_top(c) >= 4) clipSet(I(c, 0, 0), I(c, 1, 0), I(c, 2, SCR_W), I(c, 3, SCR_H)); else clipReset();
  return 0;
}

// ------------------------------------------------------------------ sensors, sound, time, system
static duk_ret_t j_tilt(duk_context* c) {
  float a[3] = {0, 0, 9.81f}, g[3];
  imuRead(a, g);
  duk_idx_t arr = duk_push_array(c);
  for (int i = 0; i < 3; i++) { duk_push_number(c, a[i] / 9.81); duk_put_prop_index(c, arr, i); }
  return 1;
}
static duk_ret_t j_gyro(duk_context* c) {
  float a[3], g[3] = {0, 0, 0};
  imuRead(a, g);
  duk_idx_t arr = duk_push_array(c);
  for (int i = 0; i < 3; i++) { duk_push_number(c, g[i]); duk_put_prop_index(c, arr, i); }
  return 1;
}
static duk_ret_t j_tone(duk_context* c) {
#ifdef NEWS_CUBE
  if (!cfg.sounds) return 0;                     // SETTINGS > Game sounds off (the voices still speak)
#endif
  tone(I(c, 0, 440), I(c, 1, 100), I(c, 2, 100)); return 0;
}
// volume() = the cube's volume 0..100 (voices, music and sounds); volume(v) sets it (kept)
static duk_ret_t j_volume(duk_context* c) {
  if (duk_is_number(c, 0)) { int v = duk_get_int(c, 0); cfg.vol = v < 0 ? 0 : v > 100 ? 100 : v; cfgSave(); }
  duk_push_int(c, cfg.vol);
  return 1;
}
static duk_ret_t j_beep(duk_context* c) {
#ifdef NEWS_CUBE
  if (!cfg.sounds) return 0;
#endif
  const char* n = duk_is_string(c, 0) ? duk_get_string(c, 0) : "beep";
  static const char* N[] = {"key", "move", "beep", "thud", "crackle", "disk", "ok", "err", "msg", "alarm"};
  for (int i = 0; i < 10; i++) if (!strcmp(n, N[i])) { snd(i); return 0; }
  snd(SND_BEEP);
  return 0;
}
static duk_ret_t j_ms(duk_context* c) { duk_push_number(c, msNow()); return 1; }
static duk_ret_t j_clock(duk_context* c) {
  struct tm t;
  if (!sysLocalTime(t)) { duk_push_null(c); return 1; }
  duk_idx_t o = duk_push_object(c);
  duk_push_int(c, t.tm_hour); duk_put_prop_string(c, o, "h");
  duk_push_int(c, t.tm_min); duk_put_prop_string(c, o, "m");
  duk_push_int(c, t.tm_sec); duk_put_prop_string(c, o, "s");
  duk_push_int(c, t.tm_mday); duk_put_prop_string(c, o, "day");
  duk_push_int(c, t.tm_mon + 1); duk_put_prop_string(c, o, "mon");
  duk_push_int(c, t.tm_year + 1900); duk_put_prop_string(c, o, "year");
  duk_push_int(c, t.tm_wday); duk_put_prop_string(c, o, "wday");
  return 1;
}
static duk_ret_t j_battery(duk_context* c) { duk_push_int(c, S.battery ? S.batPct : -1); return 1; }
static duk_ret_t j_exit(duk_context*) { wantExit = true; return 0; }
static duk_ret_t j_awake(duk_context* c) { awakeOn = duk_get_top(c) < 1 || duk_to_boolean(c, 0); duk_push_true(c); return 1; }
static duk_ret_t j_keep(duk_context* c) { keepOn = duk_get_top(c) < 1 || duk_to_boolean(c, 0); duk_push_true(c); return 1; }
static duk_ret_t j_fps(duk_context* c) { int f = I(c, 0, 30); fpsWant = f < 1 ? 1 : f > 60 ? 60 : f; return 0; }
static duk_ret_t j_print(duk_context* c) { printf("[%s] %s\n", appId, duk_safe_to_string(c, 0)); return 0; }
static duk_ret_t j_load(duk_context* c) {
  char p[64]; snprintf(p, sizeof(p), "/c/appdata/%s.json", appId);
  char* buf = (char*)jsA(nullptr, 8193); size_t n = 0;
  if (buf && fsRead(p, (uint8_t*)buf, 8192, n)) { buf[n] = 0; duk_push_string(c, buf); } else duk_push_null(c);
  if (buf) jsF(nullptr, buf);
  return 1;
}
static duk_ret_t j_save(duk_context* c) {
  char p[64]; snprintf(p, sizeof(p), "/c/appdata/%s.json", appId);
  const char* s = duk_safe_to_string(c, 0);
  size_t n = strlen(s);
  duk_push_boolean(c, n <= 8192 && fsWrite(p, (const uint8_t*)s, n));
  return 1;
}
// fsave(name, text) / fload(name): bigger files for an app (C:\appdata\<app>\<name>, up to 1 MB each), e.g. what it
// downloaded, so it works offline. name: letters, digits, . _ - (no folders). fload: the text, or null.
static bool fname(const char* n, char* out, size_t len) {
  size_t k = strlen(n);
  if (!k || k > 48 || n[0] == '.') return false;
  for (size_t i = 0; i < k; i++) { char ch = n[i]; if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '.' || ch == '_' || ch == '-')) return false; }
  snprintf(out, len, "/c/appdata/%s/%s", appId, n);
  return true;
}
static duk_ret_t j_fsave(duk_context* c) {
  char p[96]; duk_size_t n = 0;
  const char* s = duk_safe_to_lstring(c, 1, &n);
  bool ok = false;
  if (fname(duk_safe_to_string(c, 0), p, sizeof(p)) && n <= (1u << 20)) {
    char d[64]; snprintf(d, sizeof(d), "/c/appdata/%s", appId); fsMkdir(d);
    char t[100]; snprintf(t, sizeof(t), "%s.part", p);
    ok = fsWrite(t, (const uint8_t*)s, n);
    if (ok) { fsRemove(p); ok = fsRename(t, p); } else fsRemove(t);
  }
  duk_push_boolean(c, ok);
  return 1;
}
static duk_ret_t j_fload(duk_context* c) {
  char p[96];
  long sz = fname(duk_safe_to_string(c, 0), p, sizeof(p)) ? fsSize(p) : -1;
  if (sz < 0 || sz > (1 << 20)) { duk_push_null(c); return 1; }
  char* buf = (char*)jsA(nullptr, sz + 1); size_t n = 0;
  if (buf && fsRead(p, (uint8_t*)buf, sz, n)) duk_push_lstring(c, buf, n); else duk_push_null(c);
  if (buf) jsF(nullptr, buf);
  return 1;
}
// aplay(name): an MP3 / WAV from the app's folder (where fsave writes) plays in the background; aplay('') stops it.
// apause(on). astate(): [0 stopped, 1 playing, 2 paused, 3 ended, 4 failed; ms played; ms long] (NEWS-CUBE 1.2)
static bool jsAudio = false;
static duk_ret_t j_aplay(duk_context* c) {
  const char* n = duk_is_string(c, 0) ? duk_get_string(c, 0) : "";
  char p[96]; bool ok = false;
  if (n[0] && fname(n, p, sizeof(p)) && fsSize(p) > 0) { ok = musPlay(p); jsAudio = ok; }
  else { if (jsAudio) musStop(); jsAudio = false; }
  duk_push_boolean(c, ok);
  return 1;
}
static duk_ret_t j_fsize(duk_context* c) { char p[96]; duk_push_int(c, duk_is_string(c, 0) && fname(duk_get_string(c, 0), p, sizeof(p)) ? (int)fsSize(p) : -1); return 1; }
static duk_ret_t j_apause(duk_context* c) { if (jsAudio) musPause(duk_to_boolean(c, 0)); return 0; }
static duk_ret_t j_astate(duk_context* c) {
  duk_idx_t a = duk_push_array(c);
  duk_push_int(c, jsAudio ? musState() : 0); duk_put_prop_index(c, a, 0);
  duk_push_int(c, jsAudio ? (int)musPosMs() : 0); duk_put_prop_index(c, a, 1);
  duk_push_int(c, jsAudio ? (int)musLenMs() : 0); duk_put_prop_index(c, a, 2);
  return 1;
}
static duk_ret_t j_get(duk_context* c) { netFetch(I(c, 0, 0), duk_safe_to_string(c, 1)); return 0; }
static duk_ret_t j_send(duk_context* c) { netAppSend(appId, duk_safe_to_string(c, 0)); return 0; }

static const duk_function_list_entry FUNCS[] = {
  {"cls", j_cls, DUK_VARARGS}, {"rect", j_rect, DUK_VARARGS}, {"frame", j_frame, DUK_VARARGS}, {"line", j_line, DUK_VARARGS},
  {"thick", j_thick, DUK_VARARGS}, {"circ", j_circ, DUK_VARARGS}, {"ring", j_ring, DUK_VARARGS}, {"pset", j_pset, DUK_VARARGS},
  {"fade", j_fade, DUK_VARARGS}, {"text", j_text, DUK_VARARGS}, {"textw", j_textw, DUK_VARARGS}, {"box", j_box, DUK_VARARGS},
  {"button", j_button, DUK_VARARGS}, {"bar", j_bar, DUK_VARARGS},
  {"ptext", j_ptext, DUK_VARARGS}, {"ptextw", j_ptextw, DUK_VARARGS}, {"pfont", j_pfont, 1}, {"picture", j_picture, DUK_VARARGS}, {"clip", j_clip, DUK_VARARGS},
  {"tilt", j_tilt, 0}, {"gyro", j_gyro, 0}, {"tone", j_tone, DUK_VARARGS}, {"beep", j_beep, DUK_VARARGS},
  {"ms", j_ms, 0}, {"clock", j_clock, 0}, {"battery", j_battery, 0}, {"exit", j_exit, 0}, {"fps", j_fps, 1}, {"keep", j_keep, DUK_VARARGS}, {"stayAwake", j_awake, DUK_VARARGS}, {"print", j_print, 1},
  {"fsave", j_fsave, 2}, {"fload", j_fload, 1}, {"aplay", j_aplay, 1}, {"volume", j_volume, DUK_VARARGS}, {"fsize", j_fsize, 1}, {"apause", j_apause, 1}, {"astate", j_astate, 0}, {"__load", j_load, 0}, {"__save", j_save, 1}, {"__get", j_get, 2}, {"__send", j_send, 1},
  {nullptr, nullptr, 0}};

// what every app gets before its own code: storage, get(), send(), 3D lines (as in pocket.DOS)
static const char PRELUDE[] = R"JS(
var W = 480, H = 480;
var __st = {}; try { __st = JSON.parse(__load() || '{}') || {}; } catch (e) { __st = {}; }
function save(k, v) { __st[k] = v; return __save(JSON.stringify(__st)); }
function load(k, d) { return (k in __st) ? __st[k] : d; }
var __cb = {}, __cbn = 0;
function get(path, cb) { var id = ++__cbn; __cb[id] = cb; __get(id, String(path)); }
function __done(id, status, text) { var f = __cb[id]; delete __cb[id]; if (f) f(status, text); }
function send(o) { __send(JSON.stringify(o)); }
function __msg(s) { if (typeof onmsg == 'function') { var o; try { o = JSON.parse(s); } catch (e) { o = s; } onmsg(o); } }
var P3 = { x: 0, y: 0, z: 0, cy: 1, sy: 0, cp: 1, sp: 0, cr: 1, sr: 0, f: 240, cx: 240, cyy: 240, ox: 0, oy: 0, oz: 0, oc: 1, os: 0, ok: 1, X: 0, Y: 0, Z: 0 };
function cam3(x, y, z, yaw, pitch, roll, f, cx, cy) {
  P3.x = x; P3.y = y; P3.z = z; P3.cy = Math.cos(yaw || 0); P3.sy = Math.sin(yaw || 0); P3.cp = Math.cos(pitch || 0); P3.sp = Math.sin(pitch || 0);
  P3.cr = Math.cos(roll || 0); P3.sr = Math.sin(roll || 0); P3.f = f || 240; P3.cx = cx === undefined ? 240 : cx; P3.cyy = cy === undefined ? 240 : cy;
  P3.ox = P3.oy = P3.oz = 0; P3.oc = 1; P3.os = 0; P3.ok = 1;
}
function xf3(x, y, z, a, k) { P3.ox = x || 0; P3.oy = y || 0; P3.oz = z || 0; P3.oc = Math.cos(a || 0); P3.os = Math.sin(a || 0); P3.ok = k === undefined ? 1 : k; }
function __tc3(x, y, z) {
  var lx = x * P3.oc + z * P3.os, lz = z * P3.oc - x * P3.os;
  var dx = P3.ox + lx * P3.ok - P3.x, dy = P3.oy + y * P3.ok - P3.y, dz = P3.oz + lz * P3.ok - P3.z;
  var x1 = dx * P3.cy - dz * P3.sy, z1 = dx * P3.sy + dz * P3.cy, y2 = dy * P3.cp - z1 * P3.sp;
  P3.Z = dy * P3.sp + z1 * P3.cp; P3.X = x1 * P3.cr - y2 * P3.sr; P3.Y = x1 * P3.sr + y2 * P3.cr;
}
function line3(ax, ay, az, bx, by, bz, c) {
  __tc3(ax, ay, az); var X0 = P3.X, Y0 = P3.Y, Z0 = P3.Z; __tc3(bx, by, bz); var X1 = P3.X, Y1 = P3.Y, Z1 = P3.Z, f;
  if (Z0 < 1 && Z1 < 1) return;
  if (Z0 < 1) { f = (1 - Z0) / (Z1 - Z0); X0 += (X1 - X0) * f; Y0 += (Y1 - Y0) * f; Z0 = 1; }
  else if (Z1 < 1) { f = (1 - Z1) / (Z0 - Z1); X1 += (X0 - X1) * f; Y1 += (Y0 - Y1) * f; Z1 = 1; }
  line(P3.cx + X0 * P3.f / Z0, P3.cyy - Y0 * P3.f / Z0, P3.cx + X1 * P3.f / Z1, P3.cyy - Y1 * P3.f / Z1, c);
}
function proj3(x, y, z) { __tc3(x, y, z); return P3.Z < 0.05 ? null : [P3.cx + P3.X * P3.f / P3.Z, P3.cyy - P3.Y * P3.f / P3.Z, P3.Z]; }
)JS";

static uint32_t to888(uint16_t c) { return ((c >> 11) * 255 / 31) << 16 | (((c >> 5) & 63) * 255 / 63) << 8 | ((c & 31) * 255 / 31); }

static void setErr(char* err, size_t n, const char* what) { snprintf(err, n, "%s", what); snprintf(crash, sizeof(crash), "%s", what); printf("[%s] STOPPED: %s\n", appId, what); }

// call a global function of the app, if it has one. false = it threw
static bool call(const char* fn, int nargs, char* err, size_t errLen, bool* returned = nullptr) {
  // the arguments are already on the stack
  duk_get_global_string(ctx, fn);
  if (!duk_is_function(ctx, -1)) { duk_pop_n(ctx, nargs + 1); if (returned) *returned = false; return true; }
  duk_insert(ctx, -(nargs + 1));
  if (duk_pcall(ctx, nargs) != 0) {
    char m[160]; snprintf(m, sizeof(m), "%s(): %s", fn, duk_safe_to_string(ctx, -1));
    duk_pop(ctx);
    if (err) setErr(err, errLen, m); else snprintf(crash, sizeof(crash), "%s", m);
    return false;
  }
  if (returned) *returned = duk_to_boolean(ctx, -1);
  duk_pop(ctx);
  return true;
}

bool jsStart(const char* id, const char* src, size_t n, char* err, size_t errLen) {
  jsStop();
  snprintf(appId, sizeof(appId), "%s", id);
  wantExit = false; fpsWant = 30; keepOn = false; awakeOn = true; crash[0] = 0;
  ctx = duk_create_heap(jsA, jsR, jsF, nullptr, fatal);
  if (!ctx) { setErr(err, errLen, "NO MEMORY FOR JAVASCRIPT"); return false; }
  duk_push_global_object(ctx);
  duk_put_function_list(ctx, -1, FUNCS);
  struct { const char* n; uint32_t v; } K[] = {{"FG", to888(C_FG)}, {"DIM", to888(C_DIM)}, {"BG", to888(C_BG)},
                                               {"RED", 0xff5a6a}, {"WARN", 0xffb43a}, {"WHITE", 0xffffff}, {"BLACK", 0}};
  for (auto& k : K) { duk_push_number(ctx, k.v); duk_put_prop_string(ctx, -2, k.n); }
  duk_push_string(ctx, id); duk_put_prop_string(ctx, -2, "APP");
  duk_push_string(ctx, CUBE_VERSION); duk_put_prop_string(ctx, -2, "VERSION");
  duk_pop(ctx);
  if (duk_peval_string(ctx, PRELUDE) != 0) { setErr(err, errLen, duk_safe_to_string(ctx, -1)); jsStop(); return false; }
  duk_pop(ctx);
  duk_push_lstring(ctx, src, n);
  duk_push_string(ctx, id);
  if (duk_pcompile(ctx, 0) != 0) {
    char m[160]; snprintf(m, sizeof(m), "%s", duk_safe_to_string(ctx, -1));
    setErr(err, errLen, m); jsStop(); return false;
  }
  if (duk_pcall(ctx, 0) != 0) {
    char m[160]; snprintf(m, sizeof(m), "%s", duk_safe_to_string(ctx, -1));
    setErr(err, errLen, m); jsStop(); return false;
  }
  duk_pop(ctx);
  if (!call("init", 0, err, errLen)) { jsStop(); return false; }
  return true;
}
void jsStop() { if (ctx) { duk_destroy_heap(ctx); ctx = nullptr; } if (jsAudio) { musStop(); jsAudio = false; } }
bool jsRunning() { return ctx != nullptr; }
const char* jsAppId() { return ctx ? appId : ""; }
bool jsWantsExit() { return wantExit; }
bool jsWantsAwake() { return awakeOn; }
int jsFps() { return fpsWant; }
bool jsKeep() { return ctx && keepOn; }
bool jsOverlay(char* err, size_t errLen) {
  if (!ctx) return false;
  bool ok = call("overlay", 0, err, errLen);
  clipReset();
  if (!ok) return false;
  if (crash[0]) { setErr(err, errLen, crash); return false; }
  return true;
}

bool jsFrame(uint32_t dt, char* err, size_t errLen) {
  if (!ctx) return false;
  duk_push_number(ctx, dt);
  if (!call("update", 1, err, errLen)) { clipReset(); return false; }
  bool ok = call("draw", 0, err, errLen);
  clipReset();
  if (!ok) return false;
  if (crash[0]) { setErr(err, errLen, crash); return false; }
  return true;
}
void jsTouch(const char* type, int x, int y) {
  if (!ctx) return;
  duk_push_string(ctx, type); duk_push_int(ctx, x); duk_push_int(ctx, y);
  call("touch", 3, nullptr, 0);
}
void jsSwipe(const char* dir) { if (!ctx) return; duk_push_string(ctx, dir); call("swipe", 1, nullptr, 0); }
bool jsKey(const char* k) {
  if (!ctx) return false;
  bool r = false;
  duk_push_string(ctx, k);
  call("key", 1, nullptr, 0, &r);
  return r;
}
void jsMsg(const char* json) { if (!ctx) return; duk_push_string(ctx, json); call("__msg", 1, nullptr, 0); }
void jsFetched(int id, int status, const char* body) {
  if (!ctx) return;
  duk_push_int(ctx, id); duk_push_int(ctx, status); duk_push_string(ctx, body ? body : "");
  call("__done", 3, nullptr, 0);
}
