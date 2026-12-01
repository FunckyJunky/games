// music.h: what MUSIC-CUBE's parts share (music.cpp: the player and its screens; vis.cpp: the sound, the
// visualizers and the screensavers; mgfx.cpp: the drawing kit)
#pragma once
#include "mgfx.h"

// ------------------------------------------------------------------ its settings (C:\music.cfg)
struct MusicCfg {
  uint32_t magic = 0x4D554331;
  uint8_t shuffle = 0, repeat = 1;          // repeat: 0 off, 1 all, 2 one
  uint8_t vis = 0, visAuto = 0;             // visAuto: index into VIS_AUTO_S (0 = stays)
  uint8_t theme = 0;                        // 0 = each visualizer its own colours, 1.. = THEME_NAMES[theme - 1]
  uint8_t saver = 0, saverAfter = 3;        // saver: 0 = all of them in turn, 1.. = saverName(saver - 1); after: SAVER_S
  uint8_t tiltMode = 0;                     // tilt volume: 0 off, 1 always, 2 only while a finger is on the screen
  uint8_t tiltAxis = 0;                     // 0 side to side (like a dial), 1 forward and back
  uint8_t tiltSens = 3;                     // 1..5
  uint8_t tiltDead = 15;                    // degrees before it does anything
  uint8_t tiltRev = 0;                      // the other way round
  uint8_t full = 0;                         // the visualizer fills the screen
  float tiltZero[2] = {0, 0};               // the level (degrees), per axis: SET LEVEL
  char last[200] = "";                      // the song it was on, and where
  uint32_t lastMs = 0;
};
extern MusicCfg mc;
void mcSave();                               // soon (a few seconds later)
extern const uint16_t VIS_AUTO_S[5];
extern const uint16_t SAVER_S[6];

// ------------------------------------------------------------------ the sound now (vis.cpp, every frame)
struct SoundNow {
  float band[32], peak[32];                 // 0..1, low to high (log spaced, 40 Hz .. 16 kHz)
  float level, bass, mid, high;             // 0..1
  float vuL, vuR, pkL, pkR;                 // 0..1, with a VU meter's slowness; the peaks
  float beat;                               // 1 at a beat, then down to 0
  uint32_t beats;                           // how many so far
  int16_t wave[512], L[256], R[256];
  bool playing;
};
extern SoundNow sn;
void soundUpdate(bool playing);

// ------------------------------------------------------------------ visualizers and screensavers (vis.cpp)
int visCount();
const char* visName(int i);
int visTheme(int i);                         // its own colours
void visReset();                             // a new one, or a new place: start clean
void visDraw(int i, int y0, int y1, int theme);   // fills screen rows y0..y1 (the whole width)
int saverCount();                            // without "Screen off" (that one is the caller's)
const char* saverName(int i);
void saverReset();
int saverTheme(int i);                       // its own colours (-1: the visualizer's)
void saverDraw(int i, const char* title, const char* artist, uint32_t ms, int theme);
