// VISUAL.EXE pictures: each mode draws one frame into gfx::fb from the sound analysis.
// No Arduino code here (sim/ draws the same frames on a PC).
#pragma once
#include "analysis.h"

enum {
  FX_SPECTRUM, FX_SCOPE, FX_RADIAL, FX_WATERFALL, FX_VU, FX_STARS,
  FX_HYPER, FX_PLASMA, FX_TUNNEL, FX_LIFE, FX_RAIN, FX_BLOBS, FX_COUNT
};

const char* fxName(int mode);
// t = seconds since start, dt = seconds since the last frame
void fxDraw(int mode, const AudioFrame& a, float t, float dt);

struct HudInfo {
  int mode = 0;
  bool autoOn = false, micOk = true, paper = false;
  float level = 0;
  const char* version = "1.0";
};
void hudDraw(const HudInfo& h);   // includes the battery
void batteryDraw(int mode);       // the battery when the HUD is off
