// WORLD.EXE: a planet that a song builds, planned before it is heard (400x300, 1 bit). No Arduino code, so sim/ draws it.
//
// FIRST THE SCAN (score.h): the song is read ahead of the music, much faster than it plays: its exact length, every
// beat, every note, the loudness of 16 bands 20 times a second. Kept on the card, so a song is scanned only once.
// THEN THE PLAN: one turn of the planet is the whole song. Its 48 streets (meridians) are 48 slices of the song; the
// buildings of a street are planned from that slice: along the equator as tall as the bass was loud, towards the
// poles the higher bands. Streets with a strong character get a machine: a PUMP (bass), a WIND TURBINE (middle), a
// RADAR (treble) or a RADIO MAST (a lot of beats). Every note gets a satellite: launched from the planet before the
// note starts so that it is in orbit when it sounds; its height from the octave, its orbit's plane from the note's
// name, its trail as long as the note. The camera's path, the moon (once round in 8 beats) and the rings of light
// (one on each beat) are planned too.
// THEN THE BUILDING: the street facing you is the moment of the song: its buildings rise beat by beat to their planned
// height. Behind it the city stands; ahead of it the plan shows: blueprints for the next streets, plots further on,
// and while the scan is still running, a survey line where it has got to.
// AND LIVE: what is built moves with the sound as it plays: pumps nod with the bass, turbines turn with the middle,
// radars sweep with the treble, masts flash on the beats, and at night the windows light with their band.
#pragma once
#include <stdint.h>
#include "analysis.h"
#include "score.h"

struct WorldInfo {
  const char* title = "";
  const char* artist = "";
  float elapsed = 0, duration = 0;  // the player's (its length is an estimate until the scan is done)
  bool playing = false, paused = false;
  bool clockValid = false, h12 = false;
  int hour = 0, min = 0;
  bool labels = false;              // note names on the satellites and the ring (off: the screen is only the world)
  const char* scanLine = "";        // what the scanner is doing (for the corner), "" = nothing
};

void worldBegin();                                  // what never changes: the planet's map, the 3D table, the plots
void worldSetScore(const score::Score* s);          // the song's score (it may still be filling up)
void worldDraw(const WorldInfo& w, const AudioFrame& live, float T, float t, float dt);  // T: where the song is
uint32_t worldPopulation();
int worldBuildings();
int worldSatellites();
int worldMachines();
