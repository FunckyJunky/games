#include "lamp.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "battery.h"
#include "font.h"
#include "gfx.h"

using namespace gfx;

namespace lamp {

// row by row as on the remote (lamp.js); the 20 colour / power / dim codes were learned from the real remote, the
// 4 effect keys are that remote's standard codes
const Key KEYS[NKEYS] = {
    {"up", 0x00F700FF, "BRIGHTER", "", K_DIM, 1, 0},       {"down", 0x00F7807F, "DIMMER", "", K_DIM, -1, 0},
    {"off", 0x00F740BF, "OFF", "OFF", K_POWER, 0, 0},       {"on", 0x00F7C03F, "ON", "ON", K_POWER, 1, 0},
    {"r", 0x00F720DF, "RED", "R", K_COLOR, 0, 0.40f},       {"g", 0x00F7A05F, "GREEN", "G", K_COLOR, 0, 0.62f},
    {"b", 0x00F7609F, "BLUE", "B", K_COLOR, 0, 0.30f},      {"w", 0x00F7E01F, "WHITE", "W", K_COLOR, 0, 0.95f},
    {"r1", 0x00F710EF, "ORANGE", "ORA", K_COLOR, 0, 0.52f}, {"g1", 0x00F7906F, "GREEN 1", "G1", K_COLOR, 0, 0.66f},
    {"b1", 0x00F750AF, "BLUE 1", "B1", K_COLOR, 0, 0.34f},  {"flash", 0x00F7D02F, "FLASH", "FLASH", K_FX, 0, 0},
    {"r2", 0x00F730CF, "LIGHT ORANGE", "LT OR", K_COLOR, 0, 0.62f}, {"g2", 0x00F7B04F, "GREEN 2", "G2", K_COLOR, 0, 0.70f},
    {"b2", 0x00F7708F, "BLUE 2", "B2", K_COLOR, 0, 0.38f},  {"strobe", 0x00F7F00F, "STROBE", "STROBE", K_FX, 0, 0},
    {"r3", 0x00F708F7, "YELLOW", "YEL", K_COLOR, 0, 0.78f}, {"g3", 0x00F78877, "GREEN 3", "G3", K_COLOR, 0, 0.74f},
    {"b3", 0x00F748B7, "BLUE 3", "B3", K_COLOR, 0, 0.44f},  {"fade", 0x00F7C837, "FADE", "FADE", K_FX, 0, 0},
    {"r4", 0x00F728D7, "YELLOW GREEN", "YL GR", K_COLOR, 0, 0.82f}, {"g4", 0x00F7A857, "GREEN 4", "G4", K_COLOR, 0, 0.58f},
    {"b4", 0x00F76897, "BLUE 4", "B4", K_COLOR, 0, 0.50f},  {"smooth", 0x00F7E817, "SMOOTH", "SMOOTH", K_FX, 0, 0},
};

int find(const char* id) {
  for (int k = 0; k < NKEYS; k++) if (!strcmp(KEYS[k].id, id)) return k;
  return -1;
}
int findCode(uint32_t code) {
  for (int k = 0; k < NKEYS; k++) if (KEYS[k].code == code) return k;
  return -1;
}

void apply(State& s, int k) {
  if (k < 0 || k >= NKEYS) return;
  const Key& key = KEYS[k];
  s.known = true;
  switch (key.kind) {
    case K_POWER: s.on = key.d != 0; break;
    case K_DIM: s.level += key.d; if (s.level < 0) s.level = 0; if (s.level > LEVELS - 1) s.level = LEVELS - 1; break;
    case K_FX: s.mode = k; s.on = true; break;
    case K_COLOR: s.key = k; s.mode = -1; s.on = true; break;
  }
}

float brightness(const State& s, float t) {
  if (!s.on) return 0;
  const float base = 0.3f + 0.7f * s.level / (LEVELS - 1);  // the lamp can't dim below about 30 %
  if (s.mode < 0) return base;
  const char* m = KEYS[s.mode].id;
  if (!strcmp(m, "flash")) return fmodf(t, 0.6f) < 0.45f ? base : base * 0.4f;
  if (!strcmp(m, "strobe")) return fmodf(t * 4, 1.0f) < 0.5f ? base : base * 0.15f;
  if (!strcmp(m, "fade")) return base * (0.5f - 0.5f * cosf(fmodf(t / 3, 1.0f) * 6.2831853f));
  return base * (0.85f + 0.15f * sinf(t * 1.7f));  // smooth
}

const char* showing(const State& s) {
  if (!s.on) return "OFF";
  if (s.mode >= 0) return KEYS[s.mode].name;
  return KEYS[s.key].name;
}

// ---------------------------------------------------------------- the screen
static inline void dpx(int x, int y, float v) { if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) px(x, y, dith(x, y, v)); }

// a sun: the dim keys' icon (+ or - beside it)
static void sun(int cx, int cy, int r, bool lit, int sign) {
  fillCircle(cx, cy, r, lit);
  for (int k = 0; k < 8; k++) {
    float a = k * 0.785398f;
    int x0 = cx + (int)lroundf(cosf(a) * (r + 2)), y0 = cy + (int)lroundf(sinf(a) * (r + 2));
    int x1 = cx + (int)lroundf(cosf(a) * (r + 4)), y1 = cy + (int)lroundf(sinf(a) * (r + 4));
    line(x0, y0, x1, y1, lit);
  }
  int sx = cx + r + 8;
  fill(sx, cy - 1, 7, 2, lit);
  if (sign > 0) fill(sx + 2, cy - 3, 2, 7, lit);
}

// the lamp: a bulb, filled as bright as it should be; rays when it is on
static void bulb(int cx, int cy, float b, bool on, float t) {
  const int r = 40;
  // the glass (a circle and its neck), filled by dithering
  for (int y = cy - r - 1; y <= cy + r + 26; y++)
    for (int x = cx - r - 1; x <= cx + r + 1; x++) {
      float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
      bool in = dx * dx + dy * dy <= r * r;
      float neck = 18 - (dy - 26) * 0.35f;  // narrows towards the base
      if (!in && dy > 20 && dy < r + 26 && fabsf(dx) < fminf(neck, 24)) in = true;
      if (!in) continue;
      float v = on ? b * (0.75f + 0.25f * (1 - (dx * dx + dy * dy) / (r * r * 1.6f))) : 0;
      px(x, y, dith(x, y, v));
    }
  // its outline
  for (int k = 0; k < 120; k++) {
    float a = k * 0.0523599f;
    int x = cx + (int)lroundf(cosf(a) * (r + 1)), y = cy + (int)lroundf(sinf(a) * (r + 1));
    if (y - cy < 22) px(x, y, true);
  }
  // the base: three rings and the tip
  for (int k = 0; k < 3; k++) {
    int y = cy + r + 27 + k * 6;
    fill(cx - 17 + k, y, 34 - 2 * k, 4, true);
  }
  fill(cx - 7, cy + r + 45, 14, 4, true);
  // the filament (dark on a lit bulb, light on a dark one)
  bool fl = !(on && b > 0.5f);
  for (int k = 0; k < 4; k++) line(cx - 12 + k * 6, cy + 2 + (k & 1) * 6, cx - 9 + k * 6, cy + 8 - (k & 1) * 6, fl);
  line(cx - 12, cy + 2, cx - 12, cy + 34, fl);
  line(cx + 12, cy + 8, cx + 12, cy + 34, fl);
  // rays, as long as it is bright
  if (on && b > 0.05f) {
    for (int k = 0; k < 12; k++) {
      float a = -3.1415926f + k * 0.2855993f - 0.05f * (k > 5);
      if (sinf(a) > 0.35f) continue;  // (not down past the base)
      float len = 8 + 18 * b + 2 * sinf(t * 3 + k);
      int x0 = cx + (int)(cosf(a) * (r + 6)), y0 = cy + (int)(sinf(a) * (r + 6));
      int x1 = cx + (int)(cosf(a) * (r + 6 + len)), y1 = cy + (int)(sinf(a) * (r + 6 + len));
      thickLine(x0, y0, x1, y1, true);
    }
  }
}

static void keyCell(int k, int x, int y, int w, int h, bool sel, float flash) {
  const Key& key = KEYS[k];
  bool inv = flash > 0;  // just sent: the key lights
  if (inv) fill(x, y, w, h, true);
  else fill(x, y, w, h, false);
  // a colour key: its colour as a dither (lighter colours lighter)
  if (key.kind == K_COLOR && !inv) {
    for (int yy = y + 2; yy < y + h - 12; yy++)
      for (int xx = x + 2; xx < x + w - 2; xx++) px(xx, yy, dith(xx, yy, key.lum));
  }
  rect(x, y, w, h, !inv);
  if (sel) {  // the cursor: a thick frame round it, and brackets outside
    rect(x - 2, y - 2, w + 4, h + 4, true);
    rect(x - 3, y - 3, w + 6, h + 6, true);
  }
  // the label
  if (key.kind == K_DIM) {
    sun(x + w / 2 - 7, y + h / 2, 5, !inv, key.d);
  } else if (key.kind == K_COLOR) {
    fill(x + 1, y + h - 12, w - 2, 11, inv);
    int tw = (int)strlen(key.label) * 8;
    textSmall(x + (w - tw) / 2, y + h - 10, key.label, !inv);
  } else {
    int tw = (int)strlen(key.label) * 8;
    if (key.kind == K_POWER) {  // ON / OFF: the power sign above the word
      int cx = x + w / 2, cy = y + 13;
      for (int a = 0; a < 40; a++) {
        float an = 0.9f + a * 0.115f;
        px(cx + (int)lroundf(cosf(an - 1.5708f) * 7), cy + (int)lroundf(sinf(an - 1.5708f) * 7), !inv);
      }
      fill(cx - 1, cy - 9, 2, 8, !inv);
      textSmall(x + (w - tw) / 2, y + h - 12, key.label, !inv);
    } else {
      textSmall(x + (w - tw) / 2, y + (h - 8) / 2, key.label, !inv);
    }
  }
}

void draw(const State& s, const View& v, float t) {
  clear(false);
  char b[64];
  // ---- the top line
  fill(0, 0, W, 15, true);
  textSmall(5, 4, "LAMP.EXE", false);
  int bx = battery::drawRight(W - 5, 3, px, false, 1);
  if (v.clockValid) {
    int hh = v.hour;
    if (v.h12) hh = hh % 12 ? hh % 12 : 12;
    snprintf(b, sizeof b, "%02d:%02d", hh, v.min);
    textSmall(bx - 8 - (int)strlen(b) * 8, 4, b, false);
  }
  float since = t - v.sentAt;
  // ---- the lamp, left
  const float br = brightness(s, t);
  bulb(88, 80, br, s.on, t);
  if (since >= 0 && since < 0.7f) {  // IR going out: arcs above the bulb
    for (int k = 0; k < 3; k++) {
      float rr = 6 + since * 60 + k * 8;
      for (int a = -18; a <= 18; a++) {
        float an = -1.5708f + a * 0.04f;
        int x = 160 + (int)(cosf(an) * rr), y = 34 + (int)(sinf(an) * rr * 0.6f);
        if (x > 0 && x < 178 && y > 15) px(x, y, true);
      }
    }
    fill(156, 28, 8, 6, true);  // the LED
  }
  // what it shows, in big letters
  const char* what = showing(s);
  ftDrawFit(FONT_SMALL, 88, 168, 170, what, true, 0);
  // its brightness: 8 steps
  int y0 = 206;
  textSmall(8, y0, "LIGHT", true);
  for (int k = 0; k < LEVELS; k++) {
    int x = 56 + k * 14;
    if (s.on && k <= s.level) fill(x, y0 - 2, 11, 11, true);
    else rect(x, y0 - 2, 11, 11, true);
  }
  // the last key sent / a scene
  if (v.scene && v.scene[0]) {
    if (v.sceneLeft > 0) snprintf(b, sizeof b, "SCENE %s %d:%02d", v.scene, (int)v.sceneLeft / 60, (int)v.sceneLeft % 60);
    else snprintf(b, sizeof b, "SCENE %s", v.scene);
    fill(4, 222, 172, 12, true);
    textSmall(8, 224, b, false);
  } else if (v.sentKey >= 0) {
    if (v.sentCopies > 1) snprintf(b, sizeof b, "SENT %s x%d", KEYS[v.sentKey].name, v.sentCopies);
    else snprintf(b, sizeof b, "SENT %s", KEYS[v.sentKey].name);
    b[21] = 0;
    textSmall(8, 224, b, true);
  }
  snprintf(b, sizeof b, "IR: GPIO%d (PIN %d)", v.pin, v.headerPin);
  textSmall(8, 240, b, true);
  if (!s.known) textSmall(8, 256, "(STATE: A GUESS)", true);

  // ---- the remote, right: 4 x 6 keys as on the real one
  const int KX = 186, KY = 22, KW = 48, KH = 38, GX = 4, GY = 4;
  fill(KX - 6, KY - 5, 4 * KW + 3 * GX + 12, 6 * KH + 5 * GY + 10, false);
  rect(KX - 6, KY - 5, 4 * KW + 3 * GX + 12, 6 * KH + 5 * GY + 10, true);
  for (int k = 0; k < NKEYS; k++) {
    int c = k % COLS, r = k / COLS;
    float flash = (k == v.sentKey && since >= 0 && since < 0.25f) ? 1 : 0;
    keyCell(k, KX + c * (KW + GX), KY + r * (KH + GY), KW, KH, k == v.cursor, flash);
  }
  // ---- the buttons' line
  if (v.hint) {
    fill(0, H - 13, W, 13, false);
    line(0, H - 14, W - 1, H - 14, true);
    const char* hint = "L/R:MOVE  HOLD R:SEND  2xR:POWER  HOLD L:MENU";
    textSmall((W - (int)strlen(hint) * 8) / 2, H - 10, hint, true);
  }
  // ---- a toast
  if (v.toast && v.toast[0] && v.toastAge < 1.6f) {
    int tw = (int)strlen(v.toast) * 8 + 16, x = (W - tw) / 2, y = H - 50;
    fill(x, y, tw, 16, true);
    rect(x - 1, y - 1, tw + 2, 18, false);
    textSmall(x + 8, y + 4, v.toast, false);
  }
  (void)dpx;
}

}  // namespace lamp
