// What the network side (core 0) and the screen side (core 1) share. Lock G.lock to touch st/text/frame.
#pragma once
#include <Arduino.h>
#include "freertos/semphr.h"
#include "config.h"
#include "mem.h"
#include "screen.h"
#include "fox.h"

struct HfState {                   // the web app's state, as error.blue sends it
  uint32_t rev = 0;
  uint8_t app = APP_NONE;          // the web app that is open (APP_COMM, APP_CLOCK)
  bool screen = true;
  uint8_t bright = 80;
  bool scan = false;
  bool fx = true;                  // false = all effects off (still text, no scanlines, no glitches, no blinking)
  char name[24] = "";
  char tb[20] = "";                // which text picture
  char pb[20] = "";                // which photo
  CommSet comm;
  ClockSet clock;
  EtaSet eta;
  FoxSet fox;
  Mp3Set mp3;
  char ptz[64] = "";               // the clock's time zone, POSIX style (STD-1DST-2,M3.5.0/2,M10.5.0/3)
};

#define CHAT_DEV_KEEP 14            // the screen keeps the newest 14 (error.blue sends that many)
struct Shared {
  SemaphoreHandle_t lock;
  // device
  char id[16] = "";
  bool imu = false;                // the motion sensor is there (1.47B)
  // FOX: how many phones watch (the pose goes to them 12 times a second), and the latest pose / raw sensor
  int foxWatch = 0;
  FoxPose foxPose;
  float foxRaw[3] = { 0, 0, 0 };
  float foxU[6] = { 0, 1, 0, 0, 0, 0 };          // its own position, smoothed, before CENTRE (the phone's CENTRE takes it)
  bool foxHave = false, foxRawOk = false;
  bool foxGoNew = false;                          // a tap on a phone: go to foxGoX, foxGoZ on the floor
  float foxGoX = 0, foxGoZ = 0;
  // WiFi (written by the network task)
  volatile bool staUp = false, everStaUp = false, apOn = false, joining = false, joinLow = false;
  volatile int apClients = 0;
  volatile uint32_t connectedAt = 0, apSince = 0;
  char wifi[34] = "", ip[20] = "", ap[24] = "", joinSsid[34] = "", setupMsg[48] = "";
  // error.blue
  volatile bool wsUp = false;
  volatile uint32_t textAt = 0;    // when a new text picture arrived (LED flash)
  // the web app (lock!)
  bool haveState = false;
  HfState st;
  TextPic* text = nullptr;
  uint8_t* frame = nullptr;        // grey video frame: 4-bit packed, up to LCD_W x LCD_H
  int fw = 0, fh = 0;
  uint32_t frameAt = 0;
  uint16_t* color = nullptr;       // colour video frame, LCD_W x LCD_H RGB565
  uint32_t colorAt = 0;
  uint16_t* photo = nullptr;       // the photo, LCD_W x LCD_H RGB565, filter already applied
  // an animated photo (a GIF): animN > 1 frames like photo, each shown animDelay ms, looping from animT0
  uint16_t* anim[64] = {};
  uint16_t animDelay[64] = {};
  int animN = 0;
  uint32_t animTotal = 0, animT0 = 0;
  const uint16_t* volatile pushing = nullptr;   // the picture being sent to the screen right now
  // requests from the screen side / the setup page to the network task
  volatile bool wantSetup = false, wantRelink = false;
  volatile bool flipChanged = false;
  volatile int renderFps = 0;
  // a firmware update over WiFi: otaPct -1 = none, 0-100 = busy, -2 = it failed (otaMsg says why, shown a few seconds)
  volatile int otaPct = -1;
  volatile uint32_t otaAt = 0;
  char otaMsg[40] = "";
  // CHAT (COMM): the newest messages from error.blue (oldest first), the on-screen keyboard (C6 touch screen), and
  // messages typed here that wait to go (the network task sends them)
  ChatMsg chat[CHAT_DEV_KEEP];
  int chatN = 0;
  uint32_t chatAt = 0;             // when the last one came (wakes the screen, blinks the LED)
  int chatUnread = 0;              // from phones, while the chat wasn't on the screen (the envelope in the corner)
  bool chatShown = false;          // COMM CHAT is on the screen now
  int chatScroll = 0;              // lines up from the newest (dragging on the touch screen)
  Kb kb;
  char chatOut[2][CHAT_LEN * 2 + 4];
  int chatOutN = 0;
  char modeReq[8] = "";            // C6 side buttons: "chat" / "back" for error.blue (the network task sends it)
#if HF_C6
  // The C6 board has no PSRAM, so one LCD_W x LCD_H byte buffer ("big") does what PSRAM does on the S3, one thing at a time:
  //   BIG_PIC   the photo / the GIF's frame now, 8-bit: colours from planePal (a 252-colour cube with dithering, or
  //             the photo filter's 256 steps). The screen side decodes it (under the lock) from the flash (media.h).
  //   BIG_VIDEO a colour video frame (the same 8-bit form), decoded by the network task straight from the connection
  //   BIG_GREY  a grey video frame (HFV1, 4-bit), written by the network task
  //   BIG_FOX   the FOX's triangle lists
  // While the network task writes a video frame into it, bigBusy is set and the screen side doesn't redraw COMM.
  uint8_t* big = nullptr;
  uint8_t bigUse = 0;
  volatile bool bigBusy = false;
  uint16_t planePal[256];
  struct PicFrame { const uint8_t* jpg; uint32_t len; uint16_t delay; };
  PicFrame pf[64];                 // the photo (1 frame) or GIF frames, JPEGs in the flash
  int pfN = 0;
  uint32_t pfVer = 0, pfTotal = 0, pfT0 = 0;
  volatile uint32_t touchAt = 0;   // last time the screen was touched (wakes a sleeping CLOCK / COMM)
#endif
};
extern Shared G;

// settings (Preferences "hf")
struct Net { char s[33]; char p[65]; bool low; };
#define MAX_NETS 8
int netsLoad(Net* out);
void netsSave(const Net* n, int count);
void netsAdd(const char* ssid, const char* pass);
void netsForget(const char* ssid);
String prefGet(const char* key, const char* def = "");
void prefSet(const char* key, const String& v);
bool prefFlip();
int prefTurn();                    // C6: the picture's quarter turns, 0-3 (0 = upright)

// network.cpp
void netBegin();
void netJoin(const char* ssid, const char* pass);   // save this WiFi and join it now
void webLoop();                    // call often from loop(): setup page + captive DNS
// link.cpp
void linkLoadSaved();              // the last web app from flash
void linkStep();                   // keep the WebSocket to error.blue going (network task)
void linkDrop();
#if HF_C6
enum { BIG_NONE, BIG_PIC, BIG_VIDEO, BIG_GREY, BIG_FOX };
// JPEG -> G.big (8-bit, LCD_W x LCD_H stretched) and G.planePal, through a DOS filter (pal 0-3) or none (NOFILTER)
bool jpegToBig(const uint8_t* d, size_t n, int pal);
#endif
