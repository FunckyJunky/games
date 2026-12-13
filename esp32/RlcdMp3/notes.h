// MP3.EXE 2.0: notes heard in the music, from the analysis' semitone spectrum (AudioFrame::note, C2 .. B6).
// Each semitone is compared with the ones around it (a note stands out from its neighbours), the overtones of a
// note (an octave, an octave and a fifth, two octaves...) are taken off the notes above it, and a note counts when it
// stands out twice in a row; it lasts until it fades. Up to 6 at once. From the notes sounding: the chord (major /
// minor). Used by the NOTES and COMETS views. It hears the strongest notes: a clear melody or a few instruments work
// best; a full band gives the loudest lines.
#pragma once
#include <stdint.h>
#include "analysis.h"

namespace notes {

constexpr int N = AudioFrame::NOTES;  // 60: C2 .. B6

struct Event {
  int k = 0;           // the note: 0 = C2 .. 59 = B6
  float t0 = 0;        // when it started (the views' clock, seconds)
  float t1 = -1;       // when it ended, -1 while it sounds
  float strength = 0;  // 0..1
  uint32_t id = 0;     // 1, 2, 3...: a new number for every note
};

void update(const AudioFrame& a, float t);  // every frame (it works when a new note analysis has come)
int  recent(Event* out, int max, float t, float window);  // the notes of the last `window` seconds, oldest first
bool byId(uint32_t id, Event& out);
uint32_t lastId();
int  sounding(int* ks, int max);  // the notes sounding now, strongest first
float stand(int k);               // how much note k stands out now, 0..1
void name(int k, char* out);      // "C#4" (out: 8 bytes)
const char* chord();              // "A MINOR", "" if none
int  octave(int k);               // C2 -> 2
int  pitchClass(int k);           // C = 0 .. B = 11

}  // namespace notes
