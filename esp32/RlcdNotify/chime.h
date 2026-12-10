// NOTIFY.EXE sounds on the board's speaker (ES8311): short chimes made up on the spot (no files), in three styles,
// and a ring that repeats while a call comes in.
#pragma once
#include <stdint.h>

namespace chime {

enum Kind { MESSAGE = 0, MAIL, CALENDAR, RING, TEST, CLICK };
enum Style { OFF = 0, BELL, RETRO, SOFT, STYLES };

bool begin();             // false: no speaker
void setVolume(int v);    // 0..100 (0 = silent)
int  volume();
void setStyle(int s);
int  style();
const char* styleName(int s);
void play(Kind k);        // a chime (RING repeats until stopRing)
void stopRing();
bool ringing();
const char* state();      // READY, NO CODEC, ...

}  // namespace chime
