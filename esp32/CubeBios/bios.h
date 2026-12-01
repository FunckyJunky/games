// bios.h: ERROR-BIOS, the cube's base system. It stays on the cube (the "factory" part of the flash) and does only
// this: WiFi, the list of firmwares on error.blue (/cube/bios/catalog.json), downloading them onto the SD card
// (A:\FIRMWARE\) and loading one into the firmware slot. The cube then starts straight in that firmware; hold +
// while switching on to come back here. A firmware that crashes right after loading comes back here by itself.
//
// Flash (partitions.csv): factory 2 MB = this, app0 4 MB = the loaded firmware, ffat 9.9 MB = drive C: (where
// it always was: files stay), nvs (WiFi + settings, shared with the firmwares: the same "wifi" store).
//
// bios_ui.cpp draws and decides; CubeBios.ino is the hardware (screen, touch, buttons, SD, WiFi, flash);
// sim/bios_sim.cpp stands in for the hardware on a PC (screenshots).
#pragma once
#include <stdint.h>
#include <stddef.h>

#define BIOS_VERSION "1.0"
#define BIOS_HOST "error.blue"
#define CATALOG_PATH "/cube/bios/catalog.json"
#define FW_DIR "/sd/FIRMWARE"
#define SCR 480

extern uint16_t* fb;                 // 480 x 480, RGB565
enum { K_NONE, K_PREV, K_NEXT, K_OK, K_BACK, K_PWR };
struct Net { char ssid[33]; int rssi; bool open, saved; };
typedef void (*Progress)(int pct, const char* what);

// ------------------------------------------------------------------ the hardware (CubeBios.ino; sim/bios_sim.cpp)
uint32_t hwMs();
void hwShow();                                         // the picture onto the screen
bool hwSd();                                           // an SD card in
const char* hwSdInfo();                                // "119.1 GB"
bool hwOnline();
const char* hwSsidNow();
int hwSaved(char (*ssids)[33], int max);               // saved WiFi networks
bool hwConnectSaved(Progress p);                       // the strongest saved one in reach
bool hwConnect(const char* ssid, const char* pass, Progress p);   // pass nullptr: the saved one. Saved when it works
int hwScan(Net* out, int max);                         // blocking, a few seconds
int hwFetch(const char* path, char* buf, int max);     // GET from error.blue: the length, < 0 = failed
bool hwDownload(const char* path, const char* file, uint32_t size, const char* md5, Progress p);   // to the SD card, checked
bool hwFlash(const char* file, const char* path, uint32_t size, const char* md5, Progress p);      // into the slot: from the file, or from error.blue
bool hwSlot(char* id, char* ver);                      // what's in the slot (false: nothing that starts)
void hwSetSlot(const char* id, const char* ver);
void hwBoot();                                         // start the firmware in the slot (restarts)
void hwPowerOff();
bool hwTodo(char* what, int n);                        // a firmware asked for something ("update"); cleared
bool hwReadFile(const char* path, char* buf, int max, int* n);
bool hwWriteFile(const char* path, const char* buf, int n);
long hwFileSize(const char* path);                     // -1 = none
void hwBattery(int* pct, bool* usb);

// ------------------------------------------------------------------ the screens (bios_ui.cpp)
void uiBegin();
void uiLoop();                                         // about every 20 ms
void uiTap(int x, int y);
void uiKey(int k);
