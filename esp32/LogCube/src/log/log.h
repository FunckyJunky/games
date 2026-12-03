// log.h: what LOG-CUBE's parts share (log.cpp: the screens and the buttons; sense.cpp: shaking and blowing;
// fire_link.cpp: talking to the LED matrix's fireplace over WiFi)
#pragma once
#include "mgfx.h"

// ------------------------------------------------------------------ its settings (C:\log.cfg)
struct LogCfg {
  uint32_t magic = 0x4C4F4731;               // "LOG1"
  char host[40] = "matrix3d.local";          // the fireplace: the matrix's name (.local) or its IP
  uint8_t holdSecs = 5;                      // hold a finger on the screen this long: the wood goes on (2..10)
  uint8_t shake = 3;                         // shake to poke: 0 off, 1 (hard shakes only) .. 5 (a little shake)
  uint8_t blow = 3;                          // blow to flare up the fire: 0 off, 1 (blow hard) .. 5 (a soft breath)
  uint8_t offIdx = 1;                        // the screen goes off after OFF_S[offIdx] seconds
  uint8_t wood = 1;                          // the piece in your hand: 0..7, the fireplace's woodpile
  uint8_t sounds = 1;                        // crackle and whoosh on the cube
  uint8_t dtap = 1;                          // 1: a double tap wakes the screen, 0: one tap
  uint8_t lightUp = 0;                       // 1: shaking / blowing lights the screen for a moment (to see it work)
  uint8_t fireSnd = 2;                       // the fire's sounds on the cube: 0 off, 1 effects (wood, poke), 2 + crackling
                                             // while the screen is on, 3 + crackling all the time
  uint8_t leanAway = 0;                      // 0: the flames bend toward the mic you blow into; 1: away from it
  // ---- 1.4: the way to the fireplace (older C:\log.cfg files end above: these start as below)
  uint8_t via = 0;                           // 0: HOME FRONT (error.blue; the WiFi at home while it isn't there yet),
                                             // 1: only at home (the matrix on the same WiFi, by name or IP)
  char hfHome[13] = "";                      // Home Front's home code ("" = the devices without one)
  char hfId[16] = "";                        // the LED MATRIX on Home Front ("" = the first one there)
  char hfKey[80] = "";                       // what Home Front gave for its password (the password itself isn't kept)
};
extern LogCfg lc;
extern const uint8_t OFF_S[5];
void lcSave();                               // soon (a few seconds later)

// ------------------------------------------------------------------ the woodpile (the same 8 as the fireplace's)
#define WOOD_N 8
const char* woodName(int k);                  // "LOG", "PINE CONE" ...
const char* woodAbout(int k);                 // "a good log", "pops and sparks" ...

// ------------------------------------------------------------------ the fireplace (fire_link.cpp)
enum { FL_NONE, FL_LOOKING, FL_OK, FL_FAIL };
enum { HF_OFF, HF_LOOKING, HF_UP, HF_LOCKED, HF_FAIL };
struct FireNow {
  uint8_t link = FL_NONE;                    // found the matrix?
  uint8_t hf = HF_OFF;                       // Home Front: linked (HF_UP), needs the password (HF_LOCKED), ...
  bool hfOnline = false;                     // ... and the matrix is online there
  bool viaHf = false;                        // the last request went through Home Front (else the WiFi at home)
  char hfName[24] = "";                      // the matrix's name and id on Home Front
  char hfErr[48] = "";
  int app = -1;                              // what the matrix shows (5 = the fireplace; -1 = not known yet)
  bool unlit = false;                        // laid and cold: it waits for a match
  // its FIREPLACE page's settings (BLOWING, MATCHES): a breath / poke may put the fireplace on; how a match catches
  bool bwake = true, mneed = false;
  int mstrikes = 3, mluck = 7;               // strikes before a match can catch; then the chance a strike catches (x10 %)
  bool matches = false;                      // the matrix knows matches (/fx?light=1; it said mstrikes)
  bool lit = false, dying = false;           // the fire burns on the LEDs; it is going out (sleep timer)
  int fuel = 0, heat = 0, left = -1, wood = 0, on = 0;   // %, degrees, minutes left (-1 kept burning), pieces, seconds
  char ip[16] = "";
  char err[48] = "";
  uint32_t at = 0;                           // when this came in (0 = never)
  uint32_t sent = 0, failed = 0;             // requests sent / failed
};
extern FireNow fn;
void fireBegin();
void fireSend(const char* path);              // "/fx?poke=1", "/fx?blow=1", "/fw?w=1" (queued; a task sends them)
void fireWatch(bool on);                      // ask the fireplace how it is (every 2 s) while the screen is on
void fireRelookup();                          // the address changed: look for it again
void fireHfRelink();                          // Home Front: the code / the way changed: link again
void fireHfPassword(const char* pw);          // Home Front: the matrix's password (once: then a key is kept)
bool fireLinked();                            // the fireplace answers (through Home Front or at home)

// ------------------------------------------------------------------ the senses (sense.cpp)
bool senseBegin();                            // the motion sensor is the board's; the microphones need the ES7210
void senseTick(uint32_t now);                 // every loop: shakes
uint32_t senseShakes();                       // shakes so far (a new one: poke)
bool senseBlowing();                          // someone blows into the microphones right now
int senseBlowStrength();                      // how hard: 1 (a soft breath: the embers glow) .. 100 (the flames go wild)
int senseBlowDir();                           // from where: -100 the left microphone .. 100 the right one
int senseMicLevel();                          // 0..100, how loud now (settings: the meter)
int senseMicGate();                           // 0..100, where blowing starts (settings: the mark on the meter)
float senseJolt();                            // the last jolt, m/s^2 (settings: the shake meter)
float senseShakeGate();                       // where a shake starts
void senseQuiet(uint32_t ms);                 // don't listen for a moment (the cube's own sounds)

// ------------------------------------------------------------------ the screens (log.cpp)
Screen* logStart();
void logLoop();
