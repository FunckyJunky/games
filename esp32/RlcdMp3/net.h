// MP3.EXE 1.2: WiFi and the link to error.blue, so that error.blue/rlcd can list, play, upload and delete the songs
// over WiFi, from anywhere (no cable). The board keeps a WebSocket open to
//   wss://error.blue/api/rlcd/link/ws?code=XXXXXX&role=dev       (src/rlcd_link.js; the code is the board's LINK CODE)
// and the page joins the same code. It runs on its own task on core 0, below the card task, so the music never waits.
//
// WiFi: MP3.EXE's own (USB: WIFI name<TAB>password, kept in "mp3net"), else what RADIO.EXE, VOYAGE.EXE, CLOCK.EXE or
// MUSIC.EXE saved on the board, tried in turn. The link code is the board's (NVS "rlcdlink"), made once at random.
//
// From the page:   {"t":"cmd","r":n,"line":"LIST 1 300"}   the same commands as over USB; the loop runs them and all
//                                                          they print goes back as {"t":"out","r":n,"text":"..."}
//                  binary "MP3U"...                         a piece of an upload (player::upload), answered {"t":"up",...}
//                  {"t":"pages","n":k}                     how many pages are open (from the server)
// To the pages:    {"t":"hi","prog":"mp3",...} when it connects, {"t":"ev","text":"NOW ..."} when the song changes etc.
#pragma once
#include <Arduino.h>

namespace net {

enum State { NOWIFI = 0, JOINING = 1, LINKING = 2, LINKED = 3 };

void begin(const char* ver);
void setWifi(const String& ssid, const String& pass);   // saved; an empty name forgets MP3.EXE's own
int  scan(Print& o);                                     // NET <dBm>|<channel>|<1 = open>|<name> ... END SCAN <n>
void status(Print& o);                                   // NET <state>|<wifi>|<ip>|<rssi>|<code>|<pages>
const char* stateName();                                 // NO WIFI, JOINING, LINKING, ONLINE
const char* code();
void newCode();
int  state();
int  pages();
const char* wifiName();

// commands from a page, for the loop to run (as over USB); then reply() with all they printed
bool nextCmd(int& r, char* line, size_t cap);
void reply(int r, const String& text);
void event(const String& text);                          // to every open page (nothing when not linked)
bool news(char* out, size_t cap);                        // something to show on the screen for a moment

}  // namespace net
