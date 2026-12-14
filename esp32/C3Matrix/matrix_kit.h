// matrix_kit.h: what the LED matrix's MUSIC (music.h, from the matrix3d sketch) needs from the rest of that sketch,
// for the ESP32-C3: the picture buffer, colours, palettes, noise, the 16-pixel font, the scrolling note, the web
// helpers (reqHas / reqArg / webJson) and the bit of the apps' shared state that MUSIC reads. Mostly copied from
// matrix3d.ino and apps.h; noise2() is the fixed-point one (the C3 has no FPU), the same values.
#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <math.h>
#include "font.h"

#define W 16
#define H 16
#define TEXT_MAX 160
char btName[25] = "MATRIX";           // the name on the iPhone's Bluetooth list (DEVICE, saved)
#define HF_NAME btName
#define HAVE_BLE 1
#define HAVE_WIFI 0                    // MATRIX: no WiFi (Bluetooth for the iPhone, the settings over USB)
float bpmDef = 120.f;                  // the tempo when the song's own is not known (DEVICE: DEFAULT TEMPO)

struct Col { float r, g, b; };
Col outBuf[H][W];                      // the picture, before gamma
SemaphoreHandle_t netLock;
void netLockTake() { xSemaphoreTake(netLock, portMAX_DELAY); }
void netLockGive() { xSemaphoreGive(netLock); }

uint32_t rngState = 0x9E3779B9u;
float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
float frand() {
  rngState ^= rngState << 13; rngState ^= rngState >> 17; rngState ^= rngState << 5;
  return (rngState & 0xFFFFFF) * (1.0f / 16777215.0f);
}
uint32_t hash32(uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
Col col(float r, float g, float b) { Col c = { r, g, b }; return c; }
Col cmul(Col a, float s) { return col(a.r * s, a.g * s, a.b * s); }
Col cmix(Col a, Col b, float t) { return col(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t); }
Col rgb3(const uint8_t *c) { return col(c[0] / 255.f, c[1] / 255.f, c[2] / 255.f); }
Col cadd(Col a, Col b) { return col(a.r + b.r, a.g + b.g, a.b + b.b); }
void fillAll(Col c) { for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) outBuf[y][x] = c; }
void setPx(int x, int y, Col c) { if (x >= 0 && x < W && y >= 0 && y < H) outBuf[y][x] = c; }
Col hsvc(float h, float s, float v) {
  h = (h - floorf(h)) * 6.f;
  int i = (int)h;
  float f = h - i, p = v * (1.f - s), q = v * (1.f - s * f), u = v * (1.f - s * (1.f - f));
  switch (i) {
    case 0: return col(v, u, p);
    case 1: return col(q, v, p);
    case 2: return col(p, v, u);
    case 3: return col(p, q, v);
    case 4: return col(u, p, v);
    default: return col(v, p, q);
  }
}
const float PAL_PTS[8][5][3] = {
  { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } },                                       // RAINBOW (hsv)
  { { 0.05f, 0, 0 }, { 0.55f, 0.02f, 0 }, { 1, 0.3f, 0 }, { 1, 0.75f, 0.1f }, { 1, 1, 0.7f } },              // FIRE
  { { 0, 0.02f, 0.1f }, { 0, 0.15f, 0.45f }, { 0, 0.55f, 0.8f }, { 0.3f, 0.9f, 1 }, { 0.9f, 1, 1 } },        // OCEAN
  { { 0.15f, 0, 0.3f }, { 0.6f, 0, 0.8f }, { 1, 0.1f, 0.6f }, { 0.2f, 0.6f, 1 }, { 0.6f, 1, 1 } },           // NEON
  { { 0, 0.06f, 0.02f }, { 0.02f, 0.3f, 0.05f }, { 0.15f, 0.6f, 0.1f }, { 0.6f, 0.85f, 0.15f }, { 1, 1, 0.5f } }, // FOREST
  { { 0.1f, 0, 0.2f }, { 0.5f, 0, 0.4f }, { 0.95f, 0.15f, 0.2f }, { 1, 0.55f, 0.1f }, { 1, 0.9f, 0.4f } },   // SUNSET
  { { 0.01f, 0.05f, 0.02f }, { 0.05f, 0.3f, 0.12f }, { 0.22f, 1, 0.48f }, { 0.5f, 1, 0.7f }, { 0.75f, 1, 0.82f } }, // DOS
  { { 0, 0, 0.05f }, { 0.1f, 0.2f, 0.5f }, { 0.4f, 0.6f, 0.95f }, { 0.75f, 0.9f, 1 }, { 1, 1, 1 } },         // ICE
};
Col grad5(const float (*p)[3], float v) {
  v = clamp01(v) * 4.f;
  int i = (int)v;
  if (i > 3) i = 3;
  float f = v - i;
  return col(p[i][0] + (p[i + 1][0] - p[i][0]) * f, p[i][1] + (p[i + 1][1] - p[i][1]) * f, p[i][2] + (p[i + 1][2] - p[i][2]) * f);
}
Col palRamp(int pal, float v) {
  v = clamp01(v);
  if (pal == 0) return hsvc(0.95f - v * 0.85f, 1.f, clamp01(v * 1.6f));
  return grad5(PAL_PTS[pal & 7], v);
}
Col palCyc(int pal, float v) {
  v -= floorf(v);
  if (pal == 0) return hsvc(v, 1.f, 1.f);
  return palRamp(pal, 0.15f + 0.85f * (1.f - fabsf(2.f * v - 1.f)));
}
// value noise 0..1, as the matrix's noise2() (hash32 corners, smoothstep), in 16.16 fixed point
static inline int32_t ifloor(float v) { int32_t i = (int32_t)v; return (v < (float)i) ? i - 1 : i; }
float noise2(float x, float y) {
  int32_t ix = ifloor(x), iy = ifloor(y);
  uint32_t fx = (uint32_t)((x - (float)ix) * 65535.f), fy = (uint32_t)((y - (float)iy) * 65535.f);
  uint32_t ux = (uint32_t)(((uint64_t)((fx * fx) >> 16) * (196605u - 2u * fx)) >> 17);
  uint32_t uy = (uint32_t)(((uint64_t)((fy * fy) >> 16) * (196605u - 2u * fy)) >> 17);
#define HN(a, b) ((int32_t)(hash32((uint32_t)(a) * 374761393u + (uint32_t)(b) * 668265263u) & 0xFFFF))
  int32_t a = HN(ix, iy), b = HN(ix + 1, iy), c = HN(ix, iy + 1), d = HN(ix + 1, iy + 1);
#undef HN
  int32_t ab = a + (((b - a) * (int32_t)ux) >> 15), cd = c + (((d - c) * (int32_t)ux) >> 15);
  int32_t v = ab + (((cd - ab) * (int32_t)uy) >> 15);
  return v * (1.0f / 65535.f);
}
int rndi(int n) { return (int)(frand() * n) % n; }
String jsonEscape(const char *s) {
  String o;
  for (; *s; s++) {
    char c = *s;
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); o += b; }
    else o += c;
  }
  return o;
}

// ---------- the 16-pixel font and the scrolling note (matrix3d.ino) ----------
struct Scroll { int16_t g[TEXT_MAX]; int n; float w, x; bool on; };
int findGlyph(uint32_t cp) {
  int lo = 0, hi = (int)(sizeof(FONT) / sizeof(FONT[0])) - 1;
  while (lo <= hi) {
    int mid = (lo + hi) / 2;
    if (FONT[mid].cp == cp) return mid;
    if (FONT[mid].cp < cp) lo = mid + 1; else hi = mid - 1;
  }
  return -2;
}
void scrollSet(Scroll &s, const char *text) {
  s.n = 0;
  s.w = 0.f;
  const uint8_t *p = (const uint8_t *)text;
  while (*p && s.n < TEXT_MAX) {
    uint32_t cp = *p++;
    int more = 0;
    if (cp >= 0xF0) { cp &= 0x07; more = 3; }
    else if (cp >= 0xE0) { cp &= 0x0F; more = 2; }
    else if (cp >= 0xC0) { cp &= 0x1F; more = 1; }
    else if (cp >= 0x80) continue;
    while (more-- > 0 && (*p & 0xC0) == 0x80) cp = (cp << 6) | (*p++ & 0x3F);
    if (cp == '\n' || cp == '\r') cp = ' ';
    if (cp == 0xFE0F || cp == 0x200D || (cp >= 0x1F3FB && cp <= 0x1F3FF)) continue;
    if (cp >= 0x1F300 && cp <= 0x1FAFF) cp = 0x263A;
    int g = (cp == ' ' || cp == 0xA0 || cp == '\t') ? -1 : findGlyph(cp);
    if (g == -2) g = findGlyph('?');
    s.g[s.n++] = (int16_t)g;
    s.w += g < 0 ? 4.f : FONT[g].w + 1.f;
  }
  s.x = W;
  s.on = s.n > 0;
}
void glyphDraw(int g, float px, int yo, Col c, float k) {
  const Glyph &G = FONT[g];
  for (int cc = 0; cc < G.w; cc++) {
    uint16_t bit = 1u << (15 - (G.x0 + cc));
    float x0 = px + cc, x1 = x0 + 1.f;
    for (int ix = (int)floorf(x0); ix < x1; ix++) {
      if (ix < 0 || ix >= W) continue;
      float cov = fminf(x1, ix + 1.f) - fmaxf(x0, (float)ix);
      if (cov <= 0.f) continue;
      for (int r = 0; r < 16; r++) {
        int y = r + yo;
        if ((G.rows[r] & bit) && y >= 0 && y < H) outBuf[y][ix] = cmix(outBuf[y][ix], c, cov * k);
      }
    }
  }
}
void scrollDraw(const Scroll &s, float x, int yo, Col c, bool shadow, float t, float wave, int upto) {
  for (int pass = shadow ? 0 : 1; pass < 2; pass++) {
    float pen = x + (pass == 0 ? 1.f : 0.f);
    for (int i = 0; i < s.n && (upto < 0 || i < upto); i++) {
      int g = s.g[i];
      if (pen > W) break;
      if (g < 0) { pen += 4.f; continue; }
      int y = yo + (pass == 0 ? 1 : 0) + (wave > 0.f ? (int)lroundf(sinf(t * 5.f - i * 0.8f) * wave) : 0);
      if (pen + FONT[g].w >= 0.f) glyphDraw(g, pen, y, pass == 0 ? col(0, 0, 0) : c, pass == 0 ? 0.85f : 1.f);
      pen += FONT[g].w + 1.f;
    }
  }
}
Scroll note;                           // a message scrolling over the picture ("PLAY SOME MUSIC ON YOUR iPhone")
void noteShow(const char *text) { scrollSet(note, text); }

// ---------- the apps' shared state: only what MUSIC reads (apps.h) ----------
enum { APP_OFF, APP_SNAKE, APP_BLOCKS, APP_HOP, APP_ART, APP_FIRE, APP_MUSIC };
struct AppShared { uint8_t app; uint32_t startRev; uint8_t scene, mpal; bool mauto; };
AppShared apps;                        // guarded by netLock
AppShared cfg;                         // this frame's copy (loop only)
struct GamePhase { uint8_t phase; };
GamePhase snk, blk, hop;               // no games here (musicAuto asks)
#define APP_MEM 12288
uint8_t appMemBuf[APP_MEM] __attribute__((aligned(8)));
uint8_t *const appMem = appMemBuf;
Preferences prefs, appPrefs;

// ---------- the settings over the USB cable (the MUSIC MATRIX page on error.blue/c3/flash) ----------
// The page sends one line "@@<id> /path?k=v&k=v"; the handlers read the k=v with reqHas / reqArg / argInt and answer
// with webJson, which writes one line "@@<id> {json}" back (in one write, so other tasks' log lines can't split it).
#define REQ_MAX 24
struct ReqArgs { uint8_t n; String k[REQ_MAX], v[REQ_MAX]; } req;
uint32_t reqId = 0, reqAt = 0;
bool reqHas(const char *k) { for (int i = 0; i < req.n; i++) if (req.k[i] == k) return true; return false; }
String reqArg(const char *k) { for (int i = 0; i < req.n; i++) if (req.k[i] == k) return req.v[i]; return String(); }
String *replyTo = nullptr;             // a relay request (net.h) collects the answer here instead of USB
void webJson(const String &s) {
  if (replyTo) { *replyTo = s; return; }
  String o = "@@" + String(reqId) + " ";
  o.reserve(o.length() + s.length() + 2);
  o += s;
  o += '\n';
  Serial.write((const uint8_t *)o.c_str(), o.length());
}
void webNone() { webJson("{}"); }
int argInt(const char *k, int lo, int hi, int d) {
  if (!reqHas(k)) return d;
  int v = reqArg(k).toInt();
  return v < lo ? lo : v > hi ? hi : v;
}
void appsSave() {                      // MUSIC's scene, colours and AUTO, for next time
  prefs.begin("c3music", false);
  prefs.putUChar("scene", apps.scene);
  prefs.putUChar("mpal", apps.mpal);
  prefs.putBool("mauto", apps.mauto);
  prefs.end();
}
void appsLoad() {
  prefs.begin("c3music", true);
  apps.scene = prefs.getUChar("scene", 0);
  apps.mpal = prefs.getUChar("mpal", 0);
  apps.mauto = prefs.getBool("mauto", false);
  prefs.end();
  apps.app = APP_MUSIC;
}
