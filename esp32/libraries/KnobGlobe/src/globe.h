// globe.h: draws the Earth (or the Moon) filling the 480 x 480 round screen, lit by a sun you can move.
// Plain C++ with no board code, so the PC simulator (sim/) draws exactly what the knob draws.
#pragma once
#include <stdint.h>
#include "tex.h"

namespace globe {

constexpr int W = 480, H = 480;

enum Body : uint8_t { EARTH = 0, MOON = 1 };

struct View {
  float lon = 0;        // longitude in the middle of the screen (radians, east +)
  float tilt = 0;       // + shows more of the north pole (radians)
  float sun = 0;        // where the sun is on its orbit around the globe (radians; 0 = in front, + = to the right)
  Body body = EARTH;    // what is shown (the target, while switching)
  float morph = 1;      // 0..1: switching from the other body to `body` (1 = done)
  float radius = 233;   // globe radius in pixels
  bool fast = false;    // while moving fast: shade every other pixel (about twice the frame rate)
  uint32_t atmos = 0x3773FF;   // atmosphere colour 0xRRGGBB (the haze; the ring outside is a brighter version)
  float heatFlicker = 1;       // lava glow brightness this frame
  float ruin = 0;              // 0..1: the land dries to dust and the seas go murky (a dying world)
};

// Damage drawn onto the Earth (a game): FX_W x FX_H texels over the same equirectangular map (4 colour texels each),
// one uint32 each: burn (scorched ground) | heat (glowing lava, << 8) | ash (dark cloud, << 16) | region (<< 24).
// life[region] 0..255 dims the city lights, shield[region] 0..255 tints the land cyan. nullptr: off.
constexpr int FX_W = 512, FX_H = 256;
void setEffects(const uint32_t *fx, const uint8_t *life, const uint8_t *shield);

bool setTextures(const uint8_t *tex);   // tex.bin as mapped in flash; false if it isn't one
void useCopy(const uint8_t *copy, uint32_t bytes);   // a copy of tex.bin's first bytes (e.g. in PSRAM): what it holds is read from there
void prepare(const View &v);            // once per frame, before renderRows
void renderRows(uint16_t *fb, int y0, int y1, int slot = 0);   // rows y0..y1-1 (any order); slot: 0/1, one per thread
void post(uint16_t *fb);                 // after all rows: the sunrise flare
// text in the 5x7 DOS font, scale s, centred on cx; alpha 0..1; colour 0xRRGGBB
void text(uint16_t *fb, const char *s, int cx, int y, int scale, uint32_t rgb, float alpha);
int textWidth(const char *s, int scale);

// panel pixel: blue in the top 5 bits, red in the low 5 (this board's ST7701 wiring)
static inline __attribute__((always_inline)) uint16_t pack(int r, int g, int b) {
  return (uint16_t)(((b >> 3) << 11) | ((g >> 2) << 5) | (r >> 3));
}

}  // namespace globe
