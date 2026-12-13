#include "menu.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "battery.h"
#include "gfx.h"

using namespace gfx;

static const char* const ICONS[IC_COUNT][16] = {
  {"................", "................", "...........##...", "...........##...", ".......##..##...", ".......##..##...",  // visualizers
   "...##..##..##...", "...##..##..##...", "...##..##..##..#", "#..##..##..##..#", "#..##..##..##..#", "#..##..##..##..#",
   "................", "################", "................", "................"},
  {"................", ".......##.......", "..##..####..##..", "..############..", "...##########...", "..####....####..",  // settings
   "######....######", "#####......#####", "#####......#####", "######....######", "..####....####..", "...##########...",
   "..############..", "..##..####..##..", ".......##.......", "................"},
  {"................", "......####......", "....########....", "...###....###...", "..###..##..###..", "..##...##...##..",  // info
   ".##..........##.", ".##....##....##.", ".##....##....##.", ".##....##....##.", "..##...##...##..", "..###..##..###..",
   "...###....###...", "....########....", "......####......", "................"},
  {"................", "................", "##.........####.", "###.......#####.", "..##.....##.....", "...##...##......",  // shuffle
   "....##.##.......", ".....###........", ".....###........", "....##.##.......", "...##...##......", "..##.....##.....",
   "###.......#####.", "##.........####.", "................", "................"},
  {"................", "................", "....##########..", "...###########..", "..##.......##.#.", "..##......####..",  // repeat
   "..##.......##...", "..##............", "............##..", "...##.......##..", "..####......##..", ".#.##.......##..",
   "..###########...", "..##########....", "................", "................"},
  {"................", "################", "#######.........", "#######.........", "#######.........", "#######.........",  // colours
   "#######.........", "#######.........", "#######.........", "#######.........", "#######.........", "#######.........",
   "#######.........", "#######.........", "################", "................"},
  {"................", ".....######.....", "...###....###...", "..##........##..", ".##..........##.", ".##.............",  // rotate
   "##..............", "##..............", "##.........#####", "##..........###.", ".##..........#..", ".##.............",
   "..##........##..", "...###....###...", ".....######.....", "................"},
  {"................", "................", "....#...........", "...##...........", "..##############", ".###############",  // buttons
   "..##############", "...##...........", "....#......#....", "...........##...", "##############..", "###############.",
   "##############..", "...........##...", "...........#....", "................"},
  {"................", ".....######.....", "...##......##...", "..#....##....#..", ".#.....##.....#.", ".#.....##.....#.",  // clock
   "#......##......#", "#......#####...#", "#..............#", "#..............#", ".#............#.", ".#............#.",
   "..#..........#..", "...##......##...", ".....######.....", "................"},
  {"................", "......######....", "....####........", "...###..........", "..###...........", "..###......#.#..",  // sleep
   ".###........#...", ".###.......#.#..", ".###............", ".####...........", "..####.........#", "..######.....##.",
   "...###########..", ".....#######....", "................", "................"},
};

static void icon(int ic, int x, int y, int sc, bool lit) {
  if (ic < 0 || ic >= IC_COUNT) return;
  for (int j = 0; j < 16; j++)
    for (int i = 0; i < 16; i++)
      if (ICONS[ic][j][i] == '#') fill(x + i * sc, y + j * sc, sc, sc, lit);
}

static void textC(int cx, int y, const char* s, bool lit) { textSmall(cx - (int)strlen(s) * 4, y, s, lit); }
static void textBig(int cx, int y, const char* s, bool inv) { textPx(cx - (int)strlen(s) * 4, y, s, inv); }

// the hint bar at the bottom: what the buttons do here
static void hints(const char* const* parts, int n) {
  fill(0, H - 16, W, 16, true);
  int total = 0;
  for (int i = 0; i < n; i++) total += (int)strlen(parts[i]) * 8 + (i ? 16 : 0);
  int x = (W - total) / 2;
  for (int i = 0; i < n; i++) {
    textSmall(x, H - 12, parts[i], false);
    x += (int)strlen(parts[i]) * 8 + 16;
  }
}

static void arrow(int cx, int cy, int dir, bool lit) {  // a filled triangle pointing left (-1) or right (1), on a dark box
  fill(cx - 8, cy - 11, 16, 23, !lit);
  for (int k = 0; k < 9; k++) fill(cx + dir * (k - 4), cy - (8 - k), 1, 2 * (8 - k) + 1, lit);
}

void menuDraw(const char* title, const MenuTile* tiles, int n, int sel, float slide, float t) {
  clear(false);
  // the title bar
  fill(0, 0, W, 18, true);
  textPx(8, 1, title, true);
  battery::drawRight(W - 6, 3, gfx::px, false, 1);
  // the tiles: the middle one big and light, the ones beside it smaller, sliding
  for (int i = 0; i < n; i++) {
    float d = i - sel + slide;
    if (fabsf(d) > 2.2f) continue;
    float ad = fabsf(d) > 1 ? 1 : fabsf(d);
    int size = (int)lroundf(176 - 60 * ad);
    int cx = (int)lroundf(W / 2 + d * 168), cy = 132;
    int x0 = cx - size / 2, y0 = cy - size / 2;
    bool mid = fabsf(d) < 0.5f;
    if (mid) {
      fill(x0 + 5, y0 + 5, size, size, false);  // its shadow (drawn first, in the dark)
      for (int y = y0 + 5; y < y0 + size + 5; y++)
        for (int x = x0 + 5; x < x0 + size + 5; x++) if (((x + y) & 1) == 0) gfx::px(x, y, true);
      fill(x0, y0, size, size, true);
      rect(x0 + 3, y0 + 3, size - 6, size - 6, false);
    } else {
      fill(x0, y0, size, size, false);
      rect(x0, y0, size, size, true);
      rect(x0 + 2, y0 + 2, size - 4, size - 4, true);
    }
    int sc = size >= 150 ? 4 : 3;
    icon(tiles[i].icon, cx - 8 * sc, y0 + (mid ? 22 : 14), sc, !mid);
    const char* lb = tiles[i].label;
    if (mid) textBig(cx, y0 + size - 58, lb, true);
    else textC(cx, y0 + size - 34, lb, true);
    if (tiles[i].value && tiles[i].value[0]) {
      if (mid) {
        int vw = (int)strlen(tiles[i].value) * 8 + 12;
        fill(cx - vw / 2, y0 + size - 34, vw, 16, false);
        textC(cx, y0 + size - 30, tiles[i].value, true);
      } else {
        textC(cx, y0 + size - 20, tiles[i].value, true);
      }
    }
  }
  // arrows and the dots: where in the row
  if (sel > 0) arrow(14, 132, -1, true);
  if (sel < n - 1) arrow(W - 14, 132, 1, true);
  int dw = n * 12, dx = (W - dw) / 2;
  for (int i = 0; i < n; i++) {
    if (i == sel) fill(dx + i * 12, 236, 8, 8, true);
    else rect(dx + i * 12, 236, 8, 8, true);
  }
  const char* h[] = {"L/R: MOVE", "HOLD R: CHOOSE", "HOLD L: BACK"};
  hints(h, 3);
  (void)t;
}

void pickerDraw(const char* name, int idx, int n, float slide, float t) {
  // a tag at the top and a strip at the bottom; the view itself is already drawn
  const int y0 = H - 62;
  fill(0, 0, 112, 16, true);
  textSmall(6, 4, "VISUALIZER", false);
  fill(0, y0, W, 46, false);
  line(0, y0, W - 1, y0, true);
  line(0, y0 + 2, W - 1, y0 + 2, true);
  int off = (int)lroundf(slide * 40);
  textBig(W / 2 + off, y0 + 8, name, false);
  char b[24];
  snprintf(b, sizeof b, "%d / %d", idx + 1, n);
  textC(W / 2, y0 + 30, b, true);
  if (idx > 0) arrow(20, y0 + 22, -1, true);
  if (idx < n - 1) arrow(W - 20, y0 + 22, 1, true);
  const char* h[] = {"L/R: NEXT ONE", "HOLD R: KEEP IT", "HOLD L: BACK"};
  hints(h, 3);
  (void)t;
}

void pageDraw(const char* title, const char* const* lines, int n) {
  clear(false);
  fill(0, 0, W, 18, true);
  textPx(8, 1, title, true);
  battery::drawRight(W - 6, 3, gfx::px, false, 1);
  for (int i = 0; i < n && i < 16; i++) textSmall(12, 28 + i * 15, lines[i], true);
  const char* h[] = {"HOLD L: BACK"};
  hints(h, 1);
}
