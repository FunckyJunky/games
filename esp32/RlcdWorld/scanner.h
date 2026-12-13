// WORLD.EXE's scanner: a task (core 0, below the player) that reads songs from the card ahead of the music, decodes
// them with a second Helix decoder much faster than they play and makes their scores (score.h). The song playing comes
// first (if it has no score on the card yet, it is scanned from its start while it plays: the scan is soon far ahead),
// then the song that will come next, then (SCAN ALL) every song on the card. Scores are kept in /WORLD on the card.
#pragma once
#include <stdint.h>
#include "score.h"

namespace scanner {

void begin();
void songChanged(int index, float durationGuess);  // the player has a new song (call when Now.changes goes up)
const score::Score* lock();  // the score of the song playing (it may still be filling up); hold it for one frame
void unlock();
void scanAll(bool on);       // read every song on the card that has no score yet
bool scanningAll();
void status(char* out, int n);  // "SCANNING THIS SONG 63%", "PLANNING THE NEXT SONG 40%", "" when there is nothing to do
int  scores();               // scores kept on the card
void forget();               // delete every score on the card (they are made again)

}  // namespace scanner
