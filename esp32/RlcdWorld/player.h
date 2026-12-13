// MP3.EXE's player: MP3 files from the TF card (SDMMC 1-bit: CLK 38, CMD 21, D0 39), decoded with Helix,
// played on the board's speaker (ES8311) at 44.1 kHz, and a picture of the sound (stereo) for the views.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "analysis.h"

namespace player {

enum Repeat : uint8_t { REP_ALL = 0, REP_ONE = 1, REP_OFF = 2 };

struct Now {
  char title[96] = "", artist[64] = "", album[64] = "", file[64] = "";
  float elapsed = 0, duration = 0;  // seconds
  bool playing = false, paused = false;
  int index = -1, total = 0;       // song number (0..), songs on the card
  int kbps = 0, rate = 0, chans = 0;
  uint32_t changes = 0;            // goes up with every new song
  uint32_t artOff = 0, artLen = 0;  // the cover picture in its ID3 tag (APIC): where in the file, how many bytes
  uint8_t artType = 0;             // 0 none, 1 JPEG, 2 PNG
};

bool begin(int vol);               // card, speaker, tasks; false: no speaker
const char* card();                // "NO CARD", "NO MP3 FILES", "123 SONGS", "READING CARD..."
const char* speaker();             // "READY", "NO CODEC (I2C)", ...
void rescan();                     // read the card again (also when it was put in after start)
int  count();
bool name(int i, char* out, int n); // file name of song i (no folders)
bool path(int i, char* out, int n);
int  find(const char* path);       // index of a path, -1

void play(int i, float at = 0);    // song i from `at` (0..1)
void toggle();
void pause(bool p);
bool paused();
void next();                       // by shuffle / repeat
int  peekNext();                   // WORLD.EXE: the song that will come next (chosen ahead), -1 none
void prev();                       // back to the start, or the song before when near the start
void seek(float frac);             // 0..1 of the song
void setVol(int v);                // 0..100
int  vol();
void setShuffle(bool on);
bool shuffle();
void setRepeat(Repeat r);
Repeat repeat();

void now(Now& out);
void sound(AudioFrame& out);       // the analysis of what plays now
bool silent();                     // paused, stopped or between songs

// the card from error.blue/rlcd (over WiFi, MP3.EXE 1.2)
uint64_t cardTotal();              // bytes (0 = no card)
uint64_t cardFree();
uint32_t fileSize(int i);
uint32_t listChanges();            // goes up when the song list changes (a rescan, an upload, a delete)
bool remove(const char* path);     // deletes the file (if it plays, the player lets go of it first)
bool rename(const char* path, const char* newName, char* out, int cap);   // a new name, same folder; out = new path
// a piece of an upload: "MP3U" u32 id, u32 offset, u32 total, u8 name length, name, data (little-endian). It goes to
// /MUSIC/<name>.part and is renamed when the last piece is in. reply = {"t":"up","u":id,"o":bytes so far,"d":done,"e":error}.
// false = not an upload
bool upload(const uint8_t* d, size_t n, char* reply, size_t cap);
void uploadCancel();                 // WORLD.EXE: an upload that stopped half way: its .part file goes

}  // namespace player
