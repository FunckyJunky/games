// game.h: DOOMSDAY.EXE, a strategy game about ending the world, on the knob's round screen.
// Plain C++ (no board code): the PC simulator (sim/) plays the same game.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include "globe.h"

namespace game {

struct Input {
  float dx = 0, dy = 0;          // finger drag since the last frame (px)
  bool touching = false;
  bool tap = false;              // a short tap at tapX, tapY
  int tapX = 0, tapY = 0;
  int turn = 0;                  // knob steps since the last frame (+ = clockwise)
  bool press = false;            // knob click
  bool hold = false;             // knob held for a moment (once)
};

// tex: tex.bin (globe::setTextures done). alloc: big buffers (PSRAM on the knob). false: out of memory
bool begin(const uint8_t *tex, void *(*alloc)(size_t));
void update(float dt, const Input &in);
const globe::View &view();       // the globe to draw this frame
bool drawGlobe();                // false while the planet is gone (after it shattered)
void overlay(uint16_t *fb);      // after the globe: effects and the HUD
void shake(int &dx, int &dy);    // screen shake for this frame (pixels)

uint32_t best();                 // fastest extinction so far, seconds (0: none)
void setBest(uint32_t s);
bool bestChanged();              // a new record since the last call

// for the simulator's robot player and for INFO
struct Stats {
  int state;                     // 0 title, 1 playing, 2 paused, 3 won, 4 lost
  float pop, pop0;               // millions
  float ark, energy, elapsed;
  int doom, selected;
};
const Stats &stats();
void robot(Input &in, float dt);
// for the simulator: look at lat/lon (degrees) with the sun at `sun` (degrees), pick a disaster and fire it now
void debugFire(int weapon, float lat, float lon);
void debugView(float lat, float lon, float sun);
void debugAim(float lat, float lon);   // turn there smoothly, like a tap
void debugState(int st, float ark, float energy, int doom); // fills in what a simple player would do
}  // namespace game
