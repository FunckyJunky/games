// MUSIC.EXE on WiFi (for playing songs from the phone through the board's speaker): the network sent over USB first,
// then the ones RADIO.EXE / VOYAGE.EXE / CLOCK.EXE saved on the board; one that doesn't join in 20 s makes way for the
// next. The board is http://rlcd-music.local (and its IP) on that network.
#pragma once
#include <Arduino.h>
#include <Preferences.h>

namespace wifi {

void begin(Preferences& prefs);  // load what is saved and start joining (nothing saved: stays off)
void loop();                     // call often: notices a lost network, takes turns
bool online();
bool configured();               // anything to join at all
String ip();                     // "" when offline
String ssid();
const char* why();               // why it isn't joining ("" = no reason known)
int tries();
void set(const String& name, const String& pass);  // WIFI <name><TAB><password> (saved, and joined now)
void forget();                   // WIFI OFF: forget MUSIC.EXE's own (the others still count)
void scan();                     // NET <dBm>|<channel>|<1 = open>|<name> ... END SCAN <n> on Serial
void info();                     // WLAN: / SAVED lines on Serial

}  // namespace wifi
