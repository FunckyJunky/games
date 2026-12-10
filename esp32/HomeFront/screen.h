// What HOME FRONT draws. The same drawing as public/thuisfront/dev/render.js on error.blue,
// so the phone's preview and the browser screen look like the board.
#pragma once
#include <Arduino.h>
#include "lcd.h"
#include <time.h>

enum { IX_T = 0, IX_V = 16, IX_U = 32, IX_BLACK = 48, IX_RED = 49, IX_WHITE = 50, IX_PLANE = 255 };   // 255 = colour picture
// the ETA train scene (real colours): yellow and blue train, glass, rails, dark grey, brick, lamps, platform
enum { IX_NSY = 51, IX_NSB, IX_GLASS, IX_RAIL, IX_DARK, IX_BRICK, IX_LAMP, IX_PLAT, IX_ROOF, IX_LEAF, IX_LEAFD, IX_TRUNK, IX_CREAM };   // 51-63
enum Anim : uint8_t { A_STATIC, A_SCROLL, A_RISE, A_TYPE, A_BLINK, A_WAVE, A_GLITCH, A_PULSE };
enum Mode : uint8_t { M_TEXT, M_VIDEO, M_BOTH, M_PHOTO, M_CHAT };
#define NOFILTER 4                // vpal / ppal 4 = no filter, real colours

struct TextPic {                 // HFT1, unpacked: one byte per pixel (level 0-15), in PSRAM (C6: memory or flash)
  uint16_t w = 0, h = 0;
  int16_t x = 0, y = 0;
  uint16_t n = 0;
  uint16_t* boxes = nullptr;     // n x (x, y, w, h)
  uint8_t* px = nullptr;
  uint8_t where = 0;             // C6: 0 = px in memory, 1 / 2 = in the flash region PX0 / PX1 (media.h)
};
TextPic* textDecode(const uint8_t* d, size_t len);   // nullptr if broken (C6: in media_c6.cpp)
void textFree(TextPic* t);

enum App : uint8_t { APP_NONE, APP_COMM, APP_CLOCK, APP_ETA, APP_FOX, APP_MP3 };
// MP3 (RLCD board): view 0-4 (DOT MATRIX, DOS, CASSETTE, TAPE DECK, TURNTABLE), volume, shuffle, repeat 0 all / 1 one / 2 off, paper
struct Mp3Set { uint8_t view = 0, vol = 60, shuf = 0, rep = 0, paper = 0; };
// FOX: colour; ax/sg = which sensor axis (0 x, 1 y, 2 z) and sign gives the screen's right, up and out (SET UP on the phone)
struct FoxSet { uint8_t pal = 0; int8_t ax[3] = { 0, 1, 2 }, sg[3] = { 1, 1, 1 }; bool hasZero = false; float zero[6] = { 0, 1, 0, 0, 0, 0 }; };   // zero: CENTRE (up xyz, resting gyro xyz)
// ALARM (the clock's alarms, as clock.alarms in src/homefront.js): t = minutes after midnight, days = bits 0 (Sunday) .. 6,
// 0 = once (it turns itself off after ringing); snd 0-5 = the built-in sounds, 9 = the uploaded one (clock.snd);
// vol 10-100, fade = seconds to full volume, snooze minutes; skip = YYYYMMDD of a day it doesn't ring; k = changes count
#define MAX_ALARMS 4
struct AlarmSet { uint8_t on = 0, days = 0, snd = 0 /* 0-5 built in, 9 uploaded, 10 the card's song */, vol = 70, fade = 30, snooze = 9; uint16_t t = 420; uint32_t skip = 0, k = 0; char lb[24] = ""; };
struct ClockSet {
  uint8_t pal = 0, bg = 0, h24 = 1, sec = 1, date = 1, motion = 0, msens = 5; uint16_t mtime = 60;   // motion 1 = dark until moved, then on mtime s   // sec 0 = none, 1 = row of 60 dots, 2 = HH:MM:SS
  AlarmSet al[MAX_ALARMS]; uint8_t alN = 0;
  uint8_t alStop = 10, alZmax = 3, alSleep = 1, alGoal = 16;   // auto-stop after minutes; snoozes at most (10 = no limit); show the sleep left; goal in half hours
  char snd[20] = "";              // the uploaded sound (HFS1) the alarms with snd 9 play
  char amp[200] = "";             // RLCD: the song on the SD card (its path) the alarms with snd 10 play
};
// what the clock shows about the alarms (alarmView in alarm.cpp, the same as alarmView in render.js)
struct AlarmView {
  int next = -1;                  // the alarm that rings next (-1 = none on)
  int32_t secs = -1;              // seconds until then
  uint16_t at = 0;                // its time (minutes after midnight)
  int8_t wday = -1;               // its day, when that isn't today or tomorrow (-1)
  bool tomorrow = false;
  bool sleep = false;             // show the sleep left (an alarm within the goal + 3 hours)
  uint8_t goal = 16;              // half hours
  bool ringing = false, snoozing = false;
  int ring = -1;                  // the alarm that rings / is snoozed
  int32_t snoozeSecs = 0;         // until it rings again
  char lb[24] = "";
};
struct EtaSet { uint32_t from = 0, to = 0; uint8_t pal = 0, done = 0, lang = 0; char text[128] = ""; };   // lang 0 = English, 1 = Ukrainian   // text: UTF-8, up to 60 letters   // ETA: unix seconds, description
struct CommSet { uint8_t mode = M_TEXT, anim = A_STATIC, speed = 5, tpal = 0, vpal = 0, bg = 0, ppal = NOFILTER, motion = 0, msens = 5, csize = 1, cskin = 1; uint16_t mtime = 60; };   // motion: as ClockSet; csize: CHAT letters 1x / 2x

// CHAT (COMM mode "chat"): a message as error.blue sends it (f = who, s = typed on this screen, x = the text, UTF-8)
#define CHAT_LEN 160                 // letters
struct ChatMsg { char f[44]; char x[CHAT_LEN * 2 + 4]; uint8_t s; uint32_t at; };   // at: millis() when it came (0 = old)
// the on-screen keyboard (touch screens): the same keys and behaviour as kbKeys / kbAct in render.js
enum { KB_SHIFT = 1, KB_DEL, KB_NUM, KB_LANG, KB_SPACE, KB_SEND, KB_CLOSE, KB_PAD };
struct KbKey { uint32_t c; int16_t x, y, w, h; };   // c: a letter (code point) or KB_*
struct Kb { bool open = false, num = false, shift = true; uint8_t lang = 0; uint16_t d[CHAT_LEN]; int n = 0; int press = -1; };   // press: index in kbKeys
int kbKeys(const Kb& kb, KbKey* out);   // -> how many (max 48)
int kbKeyAt(const Kb& kb, int x, int y);   // -> index, -1 = none
bool kbAct(Kb& kb, uint32_t c, char* sendUtf8, int max);   // a key let go; true = SEND: the text is in sendUtf8

struct Media {                   // what there is to show besides the text
  const uint8_t* gray = nullptr; int fw = 0, fh = 0; uint32_t grayAt = 0;   // grey video frame (4-bit), for the DOS filters
  const uint16_t* color = nullptr; uint32_t colorAt = 0;                    // colour video frame, LCD_W x LCD_H RGB565
  const uint16_t* photo = nullptr;                                          // the photo, LCD_W x LCD_H RGB565 (filter already in)
};

struct ScreenInfo {
  char id[16] = "", name[24] = "", wifi[34] = "", ip[20] = "", ap[24] = "";
  bool online = false;
};

extern uint8_t* FB;              // LCD_W x LCD_H colour numbers
extern bool scrEffects;          // false: all effects off (still text, no glitches, no blinking, no noise)
#define STILL_T 5.3f             // effects off: the idle screen stands still at this moment

void scrBegin();
void scrFlush(bool scanlines, const uint16_t* plane);
void scrPhotoRamp(int pal, uint16_t* out256);       // brightness 0-255 -> a DOS look's colour (for photos)
// the parts
void scrFill(int x, int y, int w, int h, uint8_t c);
void scrTextRamp(int pal);       // text levels 0-15 in a DOS colour on black
void scrText(const char* s, int x, int y, int k, uint8_t c);
void scrCenter(const char* s, int y, int k, uint8_t c);
int scrTextW(const char* s, int k);
void scrLine(int x0, int y0, int x1, int y1, uint8_t c);
// whole screens
// returns the colour picture to show under the text (or nullptr)
const uint16_t* scrComm(const CommSet& c, const TextPic* t, const Media& m, float tA, uint32_t nowMs);
void scrClock(const ClockSet& c, const struct tm* t, int ms, const AlarmView* av = nullptr);   // t = nullptr: no time yet
// an alarm ringing: the time, the label, how to snooze / stop (hint); ringS = seconds it has rung
void scrAlarm(const ClockSet& c, const struct tm* t, int ms, const AlarmView& av, const char* hint, uint32_t nowMs);
void scrChat(const ChatMsg* list, int n, int k, uint32_t nowMs, bool fx, bool keys, int scroll, int skin);   // list oldest first; skin 0 DOS, 1 PAPER
void scrChatIcon(int n, uint32_t nowMs, bool fx);   // n new messages wait: the envelope in the corner
uint32_t chatCardMs(const ChatMsg& m);              // how long a new message's big card takes
void scrKeys(const Kb& kb, uint32_t nowMs, bool fx);
// COMM in CHAT mode: the keyboard when it is open, else the messages; and the colours (as drawComm in render.js)
void scrCommChat(const CommSet& c, const ChatMsg* list, int n, const Kb* kb, uint32_t nowMs, bool fx, bool keys, int scroll);
void scrEta(const EtaSet& e, int64_t nowMs, bool known, const struct tm* toTm, const struct tm* fromTm);
void scrUpdate(float t, int pct, const char* msg);              // new firmware coming in over WiFi
void scrIdle(float t, const ScreenInfo& in);
void scrConnected(float t, const ScreenInfo& in);
void scrConnecting(float t, const ScreenInfo& in);
void scrBoot(float t, const char* const* lines, int n);
void scrSetup(float t, const ScreenInfo& in, const char* status);
void scrJoining(float t, const ScreenInfo& in, const char* ssid, bool lowPower);
void scrInfoBox(const ScreenInfo& in, const char* extra);
void scrBanner(const char* s);
void scrNoMp3();                  // the MP3 app on a board without an SD card and speaker
void scrOfflineDot(uint32_t nowMs);
#if HF_RLCD
void scrBattery(bool show);     // the battery: in the bar if bars() drew one this frame, else (show) in the corner
#endif
