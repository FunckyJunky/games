// MATRIX <-> iPhone over Bluetooth LE (NimBLE): one link for the notifications (Apple Notification Center Service, ANCS)
// and the music (Apple Media Service, AMS: music.h, through the mus* hooks below). From the RLCD board's
// NOTIFY.EXE (esp32/RlcdNotify), with its own address and name. The board advertises as a Bluetooth remote (HID, so the iPhone lists it in Settings > Bluetooth), and
// asks for ANCS. Pair it once there and allow notifications: the phone then sends every notification it shows (app,
// title, text, time), tells the board when one is cleared, and takes actions (answer / decline a call, clear).
// It also reads the phone's clock (Current Time Service), name and battery, when the phone offers them.
#pragma once
#include <stdint.h>

namespace ancs {

// shareAir: the WiFi is on too (slower advertising and a slower link beat leave it room on the C3's one radio)
void begin(const char* name, bool shareAir);
int  link();              // 0 no phone, 1 connected (pairing / looking), 2 paired but notifications not shared, 3 ready
const char* status();     // WAIT, PAIRING, NO-ANCS, READY
const char* phoneName();  // "" if not known
int  phoneBattery();      // 0..100, -1 if not known
bool bonded();            // a phone has paired before
// an action on a notification: positive (Answer...) or negative (Decline, Clear...). False: no phone.
bool act(uint32_t uid, bool positive);
void forget();            // drop the pairing; the phone has to pair again (and forget the board in its settings)
void setBattery(uint8_t pct);  // the board's battery, for the phone

struct PhoneTime { int year, mon, day, hh, mm, ss; int offsetMin; bool hasOffset; };
bool takeTime(PhoneTime& t);  // the phone's local time, once after it comes (and when the phone changes it)
uint32_t received();          // notification events so far (for INFO)
const char* address();        // the board's Bluetooth address (its own for MATRIX)
bool advertising();           // showing itself to phones (it stops while one is connected)

bool musicLinked();           // the music service (AMS) is subscribed

}  // namespace ancs

// music.h's side of the Apple Media Service (defined there): the link came / went, subscribe (on the Bluetooth
// worker, after ANCS: one GATT procedure at a time), and the worker's turn to send a player command
class NimBLEClient;
void musOnConnect(NimBLEClient *c);
void musOnDisconnect();
bool musSubscribe();
void musBleWork();
