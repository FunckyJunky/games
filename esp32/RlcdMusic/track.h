// MUSIC.EXE: what the phone says is playing (Apple Media Service over Bluetooth LE, ams.cpp).
#pragma once
#include <stdint.h>

struct Track {
  char title[160] = "";
  char artist[120] = "";
  char album[120] = "";
  char app[40] = "";        // the player: Music, Spotify, ...
  float duration = 0;       // seconds, 0 = not known (radio)
  float elapsed = 0;        // seconds, now (the app works it out before every frame)
  bool playing = false;
  float volume = -1;        // 0..1, -1 = not known
  uint8_t link = 0;         // 0 = waiting for a phone (pair me), 1 = phone there, pairing / finding its music, 2 = ready
  uint32_t changes = 0;     // +1 for every new title
  char phone[32] = "";      // the phone's name, if known
};

// 0..1 through the song; a song of unknown length goes round every 4 minutes
float trackProgress(const Track& tr, float t);
