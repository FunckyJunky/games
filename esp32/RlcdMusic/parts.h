// MUSIC.EXE particles: sparks, drops, bubbles and leaves that bump into whatever is already drawn on the screen
// (the word art, the ground, other effects' shapes), because they look at gfx::fb before they move.
#pragma once
#include <stdint.h>

enum { PK_SPARK, PK_DROP, PK_BUBBLE, PK_LEAF, PK_DOT };

struct Particle {
  float x, y, vx, vy;
  float life;        // seconds left (<0 = forever)
  float a, va;       // angle (leaves)
  uint8_t kind;
  uint8_t rest;      // lying still on something
  uint16_t tag;      // what it belongs to (a leaf's number on the tree)
};

struct Parts {
  static const int MAX = 900;
  Particle* p = nullptr;  // MAX of them, given by the owner (PSRAM on the board)
  int n = 0;
  Particle* add(uint8_t kind, float x, float y, float vx, float vy, float life);
  void clear(uint8_t kind = 255);  // 255 = all
  int count(uint8_t kind) const;
  // where sparks and drops hit something in the last step (the scenes use it to nudge the letters they hit)
  static const int MAXHITS = 24;
  int nHits = 0;
  int16_t hitX[MAXHITS], hitY[MAXHITS];
  // move them; gravity in px/s^2; anything lit on the screen so far (or in the word-art mask) is solid
  void step(float dt, float gravity, float wind);
  void draw(int which = 0) const;  // 0 all, 1 only the ones lying still, 2 only the moving ones
};

bool solidAt(int x, int y);  // lit pixel on the screen or in the mask (or off its sides / bottom)
// a second 1-bit picture (same layout as gfx::fb) that also counts as solid, e.g. the word art; nullptr = none
void solidMask(const uint8_t* m, bool only = false);  // only: ignore the screen, just the mask
void drawLeaf(int cx, int cy, float angle);  // the same little leaf the particles use
