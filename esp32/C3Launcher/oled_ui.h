// oled_ui.h: the LAUNCHER's little screen (72 x 40): one big word, and at the bottom what the button does now.
// Plain u8g2, so the PC draws the same (sim/oled.c).
#pragma once
#include <stdio.h>
#include <string.h>

typedef struct {
  int what;                // O_*
  char word[34];           // the app, or the WiFi
  int pct, sel, n, left;   // install %; which of how many; seconds until it starts by itself (0: not soon)
  int wifi, isWifi, here;  // WiFi is there; the WIFI entry; this app is on the board
  float go;                // 0..1: how soon the one shown is opened by itself
  unsigned ms;
} OledState;
enum { O_BOOT, O_CHECK, O_MENU, O_INSTALL, O_START, O_FAIL, O_SETUP, O_PHONE, O_JOIN, O_WIFIOK, O_BADPASS, O_CRASHED, O_NOWIFI };

static void oMid(u8g2_t* g, int y, const char* s) { u8g2_DrawStr(g, (72 - (int)u8g2_GetStrWidth(g, s) + 1) / 2, y, s); }
static void oBig(u8g2_t* g, int y, const char* s, unsigned ms) {     // as big as fits; a longer one slides
  u8g2_SetFont(g, u8g2_font_helvB12_tr);
  if (u8g2_GetStrWidth(g, s) > 72) u8g2_SetFont(g, u8g2_font_helvB10_tr);
  if (u8g2_GetStrWidth(g, s) > 72) u8g2_SetFont(g, u8g2_font_helvB08_tr);
  int w = u8g2_GetStrWidth(g, s);
  if (w <= 72) { oMid(g, y, s); return; }
  int span = w - 72 + 40, p = (int)(ms / 40 % (unsigned)(2 * span)); if (p > span) p = 2 * span - p;
  p -= 20; if (p < 0) p = 0; if (p > w - 72) p = w - 72;
  u8g2_DrawStr(g, -p, y, s);
}
static void oBar(u8g2_t* g, const char* s) {                         // the bottom line, white
  u8g2_SetDrawColor(g, 1); u8g2_DrawBox(g, 0, 30, 72, 10);
  u8g2_SetDrawColor(g, 0); u8g2_SetFont(g, u8g2_font_5x7_tr); oMid(g, 38, s); u8g2_SetDrawColor(g, 1);
}
static void oTop(u8g2_t* g, const char* s) { u8g2_SetFont(g, u8g2_font_5x7_tr); oMid(g, 7, s); }
static void oledDraw(u8g2_t* g, const OledState* s) {
  char b[24];
  int flip = s->ms / 1800 % 2;
  u8g2_ClearBuffer(g); u8g2_SetFontMode(g, 1); u8g2_SetDrawColor(g, 1);
  switch (s->what) {
    case O_BOOT: oBig(g, 20, "HELLO", s->ms); oBar(g, "TAP = MENU"); break;
    case O_CHECK: oTop(g, "LOOKING FOR"); oBig(g, 23, "NEW APPS", s->ms); oBar(g, "TAP = MENU"); break;
    case O_MENU: case O_CRASHED:
      u8g2_SetFont(g, u8g2_font_5x7_tr);
      if (s->what == O_CRASHED && !flip) oTop(g, "IT CRASHED");
      else if (s->go > 0.f) oTop(g, "TAP = NEXT");
      else if (s->left > 0) { snprintf(b, sizeof b, "STARTS IN %d", s->left); oTop(g, b); }
      else {
        snprintf(b, sizeof b, "%d/%d", s->sel + 1, s->n); u8g2_DrawStr(g, 0, 7, b);
        const char* w = s->wifi ? "WIFI OK" : "NO WIFI"; u8g2_DrawStr(g, 72 - u8g2_GetStrWidth(g, w), 7, w);
      }
      oBig(g, 24, s->isWifi ? "WIFI" : s->word, s->ms);
      if (s->go > 0.f) {                                             // the bar fills: then it opens by itself
        u8g2_DrawFrame(g, 0, 30, 72, 10); u8g2_DrawBox(g, 0, 30, (int)(72 * s->go), 10);
        u8g2_SetDrawColor(g, 2); u8g2_SetFont(g, u8g2_font_5x7_tr); oMid(g, 38, s->isWifi ? "SET WIFI..." : s->here ? "STARTING..." : "GETTING IT..."); u8g2_SetDrawColor(g, 1);
      } else oBar(g, "TAP = CHOOSE");
      break;
    case O_INSTALL:
      oTop(g, "GETTING"); oBig(g, 23, s->word, s->ms);
      u8g2_DrawFrame(g, 0, 30, 72, 10); u8g2_DrawBox(g, 0, 30, 72 * s->pct / 100, 10);
      snprintf(b, sizeof b, "%d%%", s->pct); u8g2_SetDrawColor(g, 2); u8g2_SetFont(g, u8g2_font_5x7_tr); oMid(g, 38, b); u8g2_SetDrawColor(g, 1);
      break;
    case O_START: oTop(g, "STARTING"); oBig(g, 28, s->word, s->ms); break;
    case O_FAIL: oBig(g, 20, "FAILED", s->ms); oBar(g, s->wifi ? "TRY AGAIN" : "NO WIFI"); break;
    case O_SETUP:                                                     // two screens in turn
      if (!(s->ms / 3500 % 2)) { oTop(g, "ON YOUR PHONE"); oBig(g, 23, "OPEN WIFI", s->ms); oBar(g, "SETTINGS"); }
      else { oTop(g, "CHOOSE"); oBig(g, 23, "ERROR-LINK", s->ms); oBar(g, "TAP = BACK"); }
      break;
    case O_PHONE:
      if (!(s->ms / 3500 % 2)) { oTop(g, "PHONE IS HERE"); oBig(g, 23, "FILL IN", s->ms); oBar(g, "WIFI+PASSWORD"); }
      else { oTop(g, "NO PAGE? OPEN"); u8g2_SetFont(g, u8g2_font_6x12_tr); oMid(g, 23, "192.168.4.1"); oBar(g, "TAP = BACK"); }
      break;
    case O_JOIN: oTop(g, "CONNECTING TO"); oBig(g, 23, s->word, s->ms); oBar(g, "...   " + (s->ms / 400 % 4 > 3 ? 0 : 3 - s->ms / 400 % 4)); break;
    case O_WIFIOK: oTop(g, "WIFI"); oBig(g, 24, "WORKS!", s->ms); oBar(g, "SAVED"); break;
    case O_NOWIFI:
      oTop(g, "NO WIFI HERE"); oBig(g, 23, "NEW WIFI?", s->ms);
      u8g2_DrawFrame(g, 0, 30, 72, 10); u8g2_DrawBox(g, 0, 30, (int)(72 * s->go), 10);
      u8g2_SetDrawColor(g, 2); u8g2_SetFont(g, u8g2_font_5x7_tr); oMid(g, 38, "TAP = YES"); u8g2_SetDrawColor(g, 1);
      break;
    case O_BADPASS: oTop(g, "DID NOT WORK"); oBig(g, 23, flip ? "TOO FAR?" : "PASSWORD?", s->ms); oBar(g, "TRY AGAIN"); break;
  }
}
