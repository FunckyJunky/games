// MUSIC.EXE pictures: 13 scenes that draw the song from the phone (title, artist, progress) and the sound from the
// microphones (bands, beats) into gfx::fb. The title is word art: built from the Oswald font, bent, extruded and
// sampled at full screen resolution, and the particles (sparks, drops, bubbles, leaves) bump into it.
// No Arduino code here (sim/ draws the same frames on a PC).
#pragma once
#include "analysis.h"
#include "track.h"

enum {
  SC_NOW, SC_WORDART, SC_WATER, SC_LEAVES, SC_SWARM, SC_FIREWORKS, SC_EQ,
  SC_PULSAR, SC_SYNTH, SC_TUNNEL, SC_GLOBE, SC_CASSETTE, SC_VINYL, SC_COUNT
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
void hudDraw(const HudInfo& h);
// the new song in a box at the bottom, for a few seconds after it changes (age = seconds since then)
void toastDraw(const Track& tr, float age);
