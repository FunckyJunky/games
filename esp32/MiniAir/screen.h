// What the air mouse shows. No Arduino in here (tools/mini/air.shots.cpp draws the same screens for the flasher page).
#pragma once
#include <stdio.h>
#include "MiniCanvas.h"
#include "aim.h"
enum { BG, CARD, LINE, DIM, INK, HI, GRID, WARN };
static const uint8_t AIR_RGB[][3] = {{4, 14, 17}, {11, 40, 47}, {31, 84, 86}, {93, 156, 151}, {111, 224, 208}, {228, 255, 250}, {16, 50, 56}, {255, 154, 77}};
#define BAR_H 26
#define ROWS 7
#define ROW_H 40
struct AirView { bool linked, menu, sure, imu, glide; int speed, offAfter, bat, pct; const char* wifi; bool half = false; const char* why = ""; };   // bat -1 = unknown, offAfter in seconds (0 = never)
static void drawBar(MiniCanvas& c, const char* name, const char* right, uint8_t col) {
  c.rect(0, 0, MW, BAR_H, CARD); c.rect(0, BAR_H - 1, MW, 1, LINE);
  for (int i = 0; i < 3; i++) c.rect(14, 8 + i * 5, 12, 2, INK);
  c.text(32, 3, name, HI); c.right(MW - 14, 3, right, col);
}
static void drawAir(MiniCanvas& c, const Aim& a, const Glass& g, uint8_t buttons, const AirView& v) {
  char b[24]; c.clear(BG);
  if (v.pct >= 0) {
    drawBar(c, "WIFI", "", INK); c.mid(86, 110, "INSTALLING", HI);
    snprintf(b, sizeof b, "%d%%", v.pct); c.mid(86, 136, b, INK, 2);
    c.frame(16, 188, 140, 18, LINE); c.rect(19, 191, 134 * v.pct / 100, 12, INK); c.mid(86, 220, "keep it plugged in", DIM); return;
  }
  if (!v.imu) { drawBar(c, "AIR", "", INK); c.mid(86, 120, "NO MOTION", WARN); c.mid(86, 140, "SENSOR FOUND", WARN); c.mid(86, 180, "scroll and click", DIM); c.mid(86, 198, "still work", DIM); return; }
  if (v.menu) {
    drawBar(c, "SETTINGS", "X", INK);
    const char* k[ROWS] = {"SPEED", "POINTER", "SCROLL", "SCREEN OFF", "LEARN FRONT", v.sure ? "TAP AGAIN" : "PAIR NEW", "BACK"};
    for (int i = 0; i < ROWS; i++) {
      int y = 30 + i * ROW_H + i; bool w = i == 5 && v.sure;
      c.rect(6, y, 160, ROW_H - 3, w ? WARN : CARD); c.frame(6, y, 160, ROW_H - 3, LINE, 1); c.text(14, y + 9, k[i], w ? BG : HI);
      if (i == 0) for (int j = 0; j < 5; j++) c.rect(104 + j * 11, y + 24 - j * 3, 8, 5 + j * 3, j < v.speed ? INK : LINE);
      if (i == 1) c.right(158, y + 9, v.glide ? "GLIDE" : "POINT", INK);
      if (i == 2) c.right(158, y + 9, g.natural ? "PHONE" : "WHEEL", INK);
      if (i == 3) { if (v.offAfter) snprintf(b, sizeof b, "%d s", v.offAfter); else snprintf(b, sizeof b, "NEVER"); c.right(158, y + 9, b, INK); }
    }
    return;
  }
  if (v.bat >= 0) snprintf(b, sizeof b, "%s %d%%", v.linked ? "ON" : "PAIR", v.bat); else snprintf(b, sizeof b, "%s", v.linked ? "ON" : "PAIR");
  drawBar(c, "AIR", b, v.linked ? INK : WARN);
  if (!v.linked) {
    if (v.half) { c.mid(86, 84, "CONNECTED,", HI); c.mid(86, 104, "PAIRING...", HI); }
    else { c.mid(86, 64, "ON YOUR LAPTOP", DIM); c.mid(86, 84, "OPEN BLUETOOTH", DIM); c.mid(86, 104, "AND PICK", DIM); }
    c.rect(20, 134, 132, 38, CARD); c.frame(20, 134, 132, 38, INK); c.mid(86, 143, "ERROR AIR", HI);
    c.mid(86, 196, v.why, WARN);
    c.mid(86, 250, "two fingers, held", DIM); c.mid(86, 268, "= settings", DIM); return;
  }
  if (!a.known) {
    bool up = a.lstage == 1; c.mid(86, 44, up ? "2 of 2" : "1 of 2", DIM);
    if (!up) { c.mid(86, 68, "POINT AT", HI); c.mid(86, 88, "YOUR SCREEN", HI); c.mid(86, 108, "(a bit still)", INK); }
    else { c.mid(86, 68, "NOW TILT", HI); c.mid(86, 88, "THE FRONT UP", HI); c.mid(86, 108, "slowly", INK); for (int i = 0; i < 26; i++) c.rect(86 - i, 146 + i, i * 2 + 1, 1, INK); c.rect(77, 172, 19, 26, INK); }
    if (!up) { c.ring(86, 172, 26, 3, INK); c.disc(86, 172, 5, HI); }
    c.frame(16, 226, 140, 16, LINE); c.rect(19, 229, (int)(134 * a.learnPart()), 10, INK); return;
  }
  // the computer's picture, small, with where you point
  c.rect(8, 36, 156, 98, CARD); c.frame(8, 36, 156, 98, LINE, 1);
  for (int y = 48; y < 130; y += 14) for (int x = 20; x < 160; x += 14) c.rect(x, y, 2, 2, GRID);
  int px = 12 + (int)(147 * a.x), py = 40 + (int)(89 * a.y); uint8_t col = buttons & 2 ? WARN : buttons ? HI : INK;
  c.rect(px - 7, py, 15, 1, col); c.rect(px, py - 7, 1, 15, col); c.ring(px, py, 5, buttons ? 5 : 1, col);
  c.mid(86, 146, buttons & 2 ? "RIGHT" : buttons ? "CLICK" : a.frozen ? "HELD" : "", HI);
  static const char* const T[][2] = {{"button", "click"}, {"button, held", "right"}, {"slide", "scroll"}, {"tap", "click"}, {"hold", "middle"}, {"2 fingers", "off, on"}};
  for (int i = 0; i < 6; i++) { c.text(10, 172 + i * 21, T[i][0], INK); c.right(162, 172 + i * 21, T[i][1], DIM); }
  c.mid(86, 300, "2 held = settings", DIM);
}
