// MUSIC.EXE: songs from the phone through the board's speaker. The board serves a player page (http://<its IP>/ or
// http://rlcd-music.local/); the page decodes the songs you pick (on the phone) to 16 kHz mono and sends them over a
// WebSocket (port 81) a little ahead of time. A speaker task plays them through the ES8311 (as RADIO.EXE / VOYAGE.EXE
// drive it) and hands the same sound to the visuals instead of the microphones.
#pragma once
#include <stdint.h>
#include "src/ExternLib/codec_board/codec_init.h"
#include "track.h"

namespace stream {

// play: the codec's playback handle (nullptr: no speaker); feed: gets every block that is played (stereo, 16 kHz)
void begin(esp_codec_dev_handle_t play, void (*feed)(const int16_t* lr, int frames));
void serve();                 // start the web page + WebSocket once WiFi is up (call again any time: it starts once)
bool active();                // sound from the phone is playing (the visuals follow it, not the microphones)
bool connected();             // a player page is open
bool track(Track& t);         // what the page says is playing (false: nothing)
void setVol(int v);
int vol();
void togglePause();
bool paused();
// what the page asked for (-1 = nothing new)
int takeScene();
int takeAuto();
void tell(int scene, bool autoOn, const char* sceneName);  // the board's state, for the page

}  // namespace stream
