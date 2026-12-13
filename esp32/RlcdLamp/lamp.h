// LAMP.EXE: the RGB lamp's 24-key IR remote (the codes IR-LAMP learned from the real remote, the same as
// error.blue/lamp's lamp.js), what the lamp should look like after the codes sent, and the screen. No Arduino code:
// sim/ draws it too.
#pragma once
#include <stdint.h>

namespace lamp {

enum Kind : uint8_t { K_DIM, K_POWER, K_COLOR, K_FX };
struct Key {
  const char* id;     // as in lamp.js: up down off on r g b w r1 g1 b1 flash ...
  uint32_t code;      // NEC, sent highest bit first (as IR-LAMP does)
  const char* name;   // in full, for the screen
  const char* label;  // on the key (up to 6 letters)
  Kind kind;
  int8_t d;           // dim: +1 / -1; power: 1 on / 0 off
  float lum;          // a colour key: how light the colour is (its key's dither on screen)
};
static const int NKEYS = 24, COLS = 4, ROWS = 6, LEVELS = 8;
extern const Key KEYS[NKEYS];
int find(const char* id);           // -1: no such key
int findCode(uint32_t code);

// what the lamp is doing, as far as we know (from what was sent)
struct State {
  bool on = true;
  int key = 7;        // the colour (index in KEYS), white
  int level = LEVELS - 1;
  int mode = -1;      // -1: a colour; else the effect key's index (FLASH, STROBE, FADE, SMOOTH)
  bool known = false;
};
void apply(State& s, int k);        // a key was sent
float brightness(const State& s, float t);  // 0..1 as the lamp would look at time t (the effects animate)
const char* showing(const State& s);        // "ORANGE", "FADE", "OFF"

// the screen
struct View {
  int cursor = 4;              // the key the cursor is on
  float sentAt = -10;          // when a key was last sent (its flash and the IR waves)
  int sentKey = -1, sentCopies = 0;
  uint32_t sentCount = 0;
  const char* scene = "";      // a scene running ("" = none): RAINBOW, CANDLE, SLEEP
  float sceneLeft = 0;         // seconds (SLEEP)
  int pin = 17, headerPin = 13;
  bool clockValid = false, h12 = false;
  int hour = 0, min = 0;
  bool hint = true;            // the buttons' line along the bottom
  const char* toast = "";
  float toastAge = 99;
};
void draw(const State& s, const View& v, float t);

}  // namespace lamp
