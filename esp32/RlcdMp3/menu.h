// MP3.EXE 1.9: the menu on the board's screen. Big tiles in a row that slide sideways (LEFT / RIGHT), the one in the
// middle is chosen; the visualizer picker shows each visualizer live behind a strip. Drawing only (no Arduino code),
// so sim/ can draw it; RlcdMp3.ino runs it.
#pragma once
#include <stdint.h>

enum MenuIcon { IC_VIS, IC_SET, IC_INFO, IC_SHUFFLE, IC_REPEAT, IC_PAPER, IC_ROTATE, IC_BUTTONS, IC_CLOCK, IC_SLEEP,
                IC_COUNT };

struct MenuTile {
  const char* label;  // upper-case ASCII
  const char* value;  // "" for none
  int icon;
};

// title: the bar at the top; sel: the tile in the middle; slide: how far the row still has to move (-1..1 tiles)
void menuDraw(const char* title, const MenuTile* tiles, int n, int sel, float slide, float t);
// the visualizer picker, over the live view: its name, which of how many
void pickerDraw(const char* name, int idx, int n, float slide, float t);
// a page of text (INFO), with a title
void pageDraw(const char* title, const char* const* lines, int n);
