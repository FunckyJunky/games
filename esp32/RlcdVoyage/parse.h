// VOYAGE.EXE: reading the game's messages (src/voyage_link.js has the format).
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "ship.h"

enum { MSG_OTHER, MSG_STATE, MSG_GAME, MSG_SAY };
int parseKind(const char* s, size_t n);                        // which text message it is
int parseGameOn(const char* s, size_t n);                      // {t:"game", on}: 1, 0, or -1
bool parseState(const char* s, size_t n, Ship& out);           // {t:"s", ...}
bool parseSay(const char* s, size_t n, Said& out);             // {t:"say", k, who, text, tm}
bool parseMapHead(const uint8_t* d, size_t n, MapFrame& out);  // "LVM1": its head into out (not the bits)
