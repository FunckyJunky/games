// What the mouse shows. No Arduino in here (tools/mini draws the same screens for the flasher page).
#pragma once
#include <stdio.h>
#include "MiniCanvas.h"
#include "gestures.h"
enum { BG, CARD, LINE, DIM, INK, HI, GRID, WARN };
static const uint8_t MOUSE_RGB[][3] = {{4, 14, 17}, {11, 40, 47}, {31, 84, 86}, {93, 156, 151}, {111, 224, 208}, {228, 255, 250}, {16, 50, 56}, {255, 154, 77}};
struct MouseView { bool linked; bool menu; bool sure; int light; int pct; const char* wifi; };   // wifi: nullptr in the USB build
#define MENU_ROWS 6
static void drawBar(MiniCanvas& c, const char* name, const char* right, uint8_t col) {
  c.rect(0, 0, MW, BAR_H, CARD); c.rect(0, BAR_H - 1, MW, 1, LINE);
  for (int i = 0; i < 3; i++) c.rect(14, 8 + i * 5, 12, 2, INK);
  c.text(32, 3, name, HI); c.right(MW - 14, 3, right, col);
}
static void drawMouse(MiniCanvas& c, const TouchMouse& m, const MouseView& v) {
  char b[24];
  c.clear(BG);
  if (v.pct >= 0) {
    drawBar(c, "WIFI", "", INK); c.mid(86, 110, "INSTALLING", HI);
    snprintf(b, sizeof b, "%d%%", v.pct); c.mid(86, 136, b, INK, 2);
    c.frame(16, 188, 140, 18, LINE); c.rect(19, 191, 134 * v.pct / 100, 12, INK); c.mid(86, 220, "keep it plugged in", DIM); return;
  }
  if (v.menu) {
    drawBar(c, "SETTINGS", "X", INK);
    const char* k[MENU_ROWS] = {"SPEED", "SCROLL", "LIGHT", "TURN SCREEN", v.sure ? "TAP AGAIN" : "PAIR NEW", "BACK"};
    for (int i = 0; i < MENU_ROWS; i++) {
      int y = 32 + i * 47;
      c.rect(6, y, 160, 42, i == 4 && v.sure ? WARN : CARD); c.frame(6, y, 160, 42, LINE, 1);
      c.text(14, y + 11, k[i], i == 4 && v.sure ? BG : HI);
      if (i == 0) for (int j = 0; j < 5; j++) c.rect(104 + j * 11, y + 27 - j * 3, 8, 5 + j * 3, j < m.speed ? INK : LINE);
      if (i == 1) c.right(158, y + 11, m.natural ? "PHONE" : "WHEEL", INK);
      if (i == 2) { snprintf(b, sizeof b, "%d%%", v.light); c.right(158, y + 11, b, INK); }
    }
    return;
  }
  drawBar(c, "MOUSE", v.linked ? "ON" : "PAIR", v.linked ? INK : WARN);
  for (int y = 40; y < BTN_Y - 4; y += 14) for (int x = 10; x < STRIP_X - 4; x += 14) c.rect(x, y, 2, 2, GRID);
  // scroll strip: ticks that roll with the finger
  c.rect(STRIP_X, BAR_H, MW - STRIP_X, BTN_Y - BAR_H, CARD); c.rect(STRIP_X, BAR_H, 1, BTN_Y - BAR_H, LINE);
  int ph = ((m.scrolled % 12) + 12) % 12;
  for (int y = 48 + ph; y < BTN_Y - 20; y += 12) { int e = abs(y - 148), w = e > 90 ? 6 : e > 50 ? 10 : 14; c.rect(155 - w / 2, y, w, 2, e > 90 ? LINE : e > 50 ? DIM : INK); }
  for (int i = 0; i < 5; i++) { c.rect(155 - i, 33 + i, i * 2 + 1, 1, INK); c.rect(155 - i, BTN_Y - 8 - i, i * 2 + 1, 1, INK); }
  // buttons
  uint8_t bt = m.buttons();
  for (int i = 0; i < 2; i++) {
    bool on = bt & (1 << i); int x = i ? 87 : 0, w = i ? 85 : 86;
    c.rect(x, BTN_Y, w, MH - BTN_Y, on ? INK : CARD); c.frame(x, BTN_Y, w, MH - BTN_Y, on ? HI : LINE, 1); c.mid(x + w / 2, BTN_Y + 14, i ? "RIGHT" : "LEFT", on ? BG : HI);
  }
  bool any = m.s[0].on || m.s[1].on;
  if (!v.linked) {
    c.mid(69, 58, "ON YOUR LAPTOP", DIM); c.mid(69, 78, "OPEN BLUETOOTH", DIM); c.mid(69, 98, "AND PICK", DIM);
    c.rect(5, 126, 128, 52, CARD); c.frame(5, 126, 128, 52, INK); c.mid(69, 132, "ERROR", HI); c.mid(69, 152, "MOUSE", HI);
  } else if (!any) {
    c.mid(69, 70, "1 finger", INK); c.mid(69, 88, "move, tap = click", DIM);
    c.mid(69, 124, "2 fingers", INK); c.mid(69, 142, "scroll", DIM); c.mid(69, 160, "tap = right", DIM);
    c.mid(69, 196, "tap, then hold", INK); c.mid(69, 214, "drag", DIM);
  } else if (m.drag) c.mid(69, 40, "DRAG", WARN);
  for (int i = 0; i < 2; i++) if (m.s[i].on && m.s[i].z == TouchMouse::PAD) { c.ring(m.s[i].x, m.s[i].y, 24, 2, m.drag ? WARN : INK); c.ring(m.s[i].x, m.s[i].y, 34, 1, LINE); }
}
