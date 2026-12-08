// VOYAGE.EXE: what the network task (link.cpp) and the screen side share.
#pragma once
#include <Arduino.h>
#include "ship.h"

#define VL_HOST "error.blue"
#define VL_PORT 443
#define VL_PATH "/api/voyage/link/ws"

struct LinkShared {
  SemaphoreHandle_t lock = nullptr;
  // set by the screen side (USB, buttons)
  char ssid[40] = "", pass[72] = "";
  char code[8] = "";
  const char* ver = "";
  volatile bool newWifi = false, newCode = false, sendZoom = false, sendSpk = false;
  volatile int zoom = 1;
  // set by the network task (under lock)
  volatile int link = LK_NOWIFI;
  volatile bool game = false, dirty = true;
  char ip[20] = "";
  volatile int rssi = 0;
  Ship ship;
  MapFrame* map = nullptr;
  Trail trail;
  uint32_t states = 0, maps = 0, sounds = 0, words = 0;
  Said said[NSAID]; int nsaid = 0;                 // the radio, newest first
};
extern LinkShared L;

void linkBegin();
