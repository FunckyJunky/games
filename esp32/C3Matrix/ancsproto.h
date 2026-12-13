// NOTIFY.EXE: the ANCS messages themselves (Apple, "ANCS Specification"), apart from Bluetooth so the PC can test them
// (sim/test_ancs.cpp): the requests the board writes to the Control Point, and the answers it gets back on the Data
// Source, which come in pieces (as many as the link's packet size needs) and are put together here.
#pragma once
#include <stdint.h>
#include <stddef.h>

namespace ancsp {

enum { CMD_NOTE = 0, CMD_APP = 1, CMD_ACTION = 2, CMD_NONE = 255 };
enum { F_APP, F_TITLE, F_SUB, F_MSG, F_DATE, F_POS, F_NEG, F_COUNT };

struct Answer {
  uint8_t cmd = CMD_NONE;
  uint32_t uid = 0;
  char f[F_COUNT][404];  // for CMD_NOTE: app id, title, subtitle, message, date, positive label, negative label
  char app[64];          // for CMD_APP: the app id and its name
  char name[32];
};

size_t askNote(uint8_t* out, uint32_t uid);                  // Get Notification Attributes (all we show); <= 32 bytes
size_t askApp(uint8_t* out, size_t cap, const char* appId);  // Get App Attributes (DisplayName)
size_t action(uint8_t* out, uint32_t uid, bool positive);    // Perform Notification Action; 6 bytes
// what has come so far: 1 = a whole answer (in `a`), 0 = more to come, -1 = not an answer to what we asked.
// lenient: when no more is coming (a timeout), take a notification with some attributes missing (whole ones only)
int parse(const uint8_t* d, size_t len, uint8_t expect, Answer& a, bool lenient = false);

// a Notification Source event (8 bytes)
struct Event { uint8_t id, flags, cat; uint32_t uid; };
bool event(const uint8_t* d, size_t n, Event& e);

}  // namespace ancsp
