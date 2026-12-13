// NOTIFY MATRIX (from NOTIFY.EXE): the notifications the phone has sent (Apple Notification Center Service, ancs.cpp), newest first.
// ANCS gives each notification a number (UID) for this connection; the board then asks for its app, title, message
// and time. The phone tells us when one goes away (read or cleared on the phone), so the list follows the phone's.
// Thread-safe: the Bluetooth task writes, the screen reads copies.
#pragma once
#include <stdint.h>
#include <stddef.h>

// ANCS categories and event flags (Apple, "ANCS Specification")
enum { CAT_OTHER = 0, CAT_CALL, CAT_MISSED, CAT_VOICEMAIL, CAT_SOCIAL, CAT_SCHEDULE, CAT_EMAIL, CAT_NEWS, CAT_HEALTH,
       CAT_FINANCE, CAT_LOCATION, CAT_FUN, CAT_COUNT };
enum { NF_SILENT = 1, NF_IMPORTANT = 2, NF_PREEXISTING = 4, NF_POSITIVE = 8, NF_NEGATIVE = 16 };

struct Note {
  uint32_t uid = 0;
  uint32_t seq = 0;          // order of arrival on the board
  uint8_t cat = 0, flags = 0;
  bool ready = false;        // its text has come
  bool fresh = false;        // came while connected (not one that was already on the phone) and not seen here yet
  char app[64] = "";         // the app's bundle id (com.apple.MobileSMS)
  char appName[32] = "";     // its name on the phone (Messages)
  char title[104] = "";      // who / what
  char sub[104] = "";        // subtitle (a group chat's name, an email's subject...)
  char msg[404] = "";        // the text
  char date[16] = "";        // yyyyMMddTHHmmSS, the phone's local time
  char pos[24] = "";         // positive action label (Answer, ...)
  char neg[24] = "";         // negative action label (Decline, Clear, ...)
};

namespace inbox {

constexpr int CAP = 12;   // (the C3 has no PSRAM, and MATRIX also runs WiFi and TLS: 12 x ~830 bytes)

void begin();
void clear();                                                  // a new connection: the phone sends them all again
void added(uint32_t uid, uint8_t cat, uint8_t flags);          // added or changed (its text comes later)
void removed(uint32_t uid);
// its text; returns true if this was a new one that came while connected (to pop up and chime)
bool filled(uint32_t uid, const char* app, const char* title, const char* sub, const char* msg, const char* date,
            const char* pos, const char* neg);
void appName(const char* bundle, const char* name);            // the phone told us an app's name
bool knowsApp(const char* bundle);
bool has(uint32_t uid);
bool get(uint32_t uid, Note& out);
void seen(uint32_t uid);                                       // shown on the board: no longer "new"
void dropLocal(uint32_t uid);                                  // hide it here (the phone keeps it)

int  count();      // ready ones
int  freshCount();
uint32_t stamp();  // changes whenever the list changes (to redraw)
// the ready ones, newest first (by the phone's time, then arrival): `max` from index `from`; returns how many
int  list(Note* out, int max, int from = 0);
int  indexOf(uint32_t uid);  // in that order, -1 if not there
uint32_t uidAt(int i);       // 0 if none
// an incoming call that is still ringing (the newest), 0 if none
uint32_t ringing();

// events for the screen: new notes to pop up, notes that went away
struct Event { uint8_t type; uint32_t uid; };  // type 1 = new (show it), 2 = gone
bool takeEvent(Event& e);

// a made-up notification (TEST over USB, and the simulator)
uint32_t fake(uint8_t cat, const char* appName, const char* title, const char* sub, const char* msg, const char* date,
              bool fresh = true, uint8_t flags = 0);

}  // namespace inbox
