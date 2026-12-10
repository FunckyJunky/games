// MUSIC.EXE pictures: 24 scenes that draw the song from the phone (title, artist, progress) and the sound from the
// microphones (bands, beats) into gfx::fb. The title is word art: built from the Oswald font, bent, extruded and
// sampled at full screen resolution, and the particles (sparks, drops, bubbles, leaves) bump into it.
// No Arduino code here (sim/ draws the same frames on a PC).
#pragma once
#include "analysis.h"
#include "track.h"

enum {
  SC_NOW, SC_WORDART, SC_WATER, SC_LEAVES, SC_SWARM, SC_FIREWORKS, SC_EQ,
  SC_PULSAR, SC_SYNTH, SC_TUNNEL, SC_GLOBE, SC_CASSETTE, SC_VINYL,
  SC_FIRE, SC_RADAR, SC_LIFE, SC_SPIRO, SC_KALEIDO, SC_HOURGLASS, SC_RAIN, SC_HYPER, SC_HYPERCUBE, SC_PLINKO, SC_SCOPE,
  SC_COUNT
};

const char* sceneName(int s);
// t = seconds since start, dt = seconds since the last frame
void sceneDraw(int scene, const AudioFrame& a, const Track& tr, float t, float dt);

struct HudInfo {
  int scene = 0;
  bool autoOn = false, micOk = true;
  float level = 0;
  uint8_t link = 0;  // Track::link
};
void hudDraw(const HudInfo& h);  // includes the battery
void batteryDraw(int scene);     // the battery when the HUD is off
// the new song in a box at the bottom, for a few seconds after it changes (age = seconds since then)
void toastDraw(const Track& tr, float age);
