// VOYAGE.EXE: what the game sends (the ship's state, the map round her) and what the screen draws from it.
// No Arduino code here: sim/ draws the same screens on a PC.
#pragma once
#include <stdint.h>

constexpr int MAP_W = 264, MAP_H = 300;                 // the map's part of the screen (left), asked of the game
constexpr int MAP_MAX_BYTES = 400 * 300 / 8;            // a map frame may be up to the whole screen
constexpr int TRAIL_N = 240;
constexpr int NPOI = 36;
static const float ZOOM_MPP[4] = {4, 10, 25, 60};       // metres a pixel at each zoom (as the game's LINK_MPP)

struct Poi { float x, y; uint8_t k; char name[20]; };   // k: 0 airport, 1 the base now, 2 the harbor,
                                                        //    3 an anomaly found, 4 catalogued, 5 looked into
struct Todo { uint8_t tag; char text[24]; float prog; };   // tag: 1 DOING, 2 TO DO, 3 YOU
struct Crate { char code[10]; char to[20]; char what[18]; };   // a crate aboard: its code (the log book's), for where, what is in it

struct Ship {
  bool have = false;
  uint32_t at = 0;                  // millis() of the last state
  double x = 0, y = 0;              // the game's world metres (x east, y north)
  int hdg = 0, spd = 0, agl = 0;    // degrees, km/h, m over the ground
  float vs = 0;                     // m/s up
  int st = 0, ap = 0;               // 0 flying, 1 landed, 2 moored at a base; autopilot on
  bool aw = false;                  // the game is closed (REAL TIME): error.blue flies her on by the game's plan
  int cells = 0, gas = 0, hull = 0, chg = 0, leaks = 0, pwr = 1;
  int wfrom = 0, wkn = 0;
  char wx[14] = "";
  char tm[16] = "";
  double lat = 0, lon = 0;
  char base[26] = "";
  bool crs = false; double cx = 0, cy = 0; char cname[26] = ""; int cdist = 0, eta = -1;
  char rk[16] = "";                 // "EXPORT 3": which run
  char run[72] = "";                // what it is at: "LOADING 2 OF 3 AT TESTVELD"
  bool gl = false, gon = false, gheld = false; char doing[112] = "";
  Todo todo[3]; int ntodo = 0;
  bool gt = false; double gtx = 0, gty = 0; char gtname[18] = "";
  Poi poi[NPOI]; int npoi = 0;
  Crate cg[6]; int ncg = 0;         // the crates aboard
};

struct MapFrame {
  bool have = false;
  int w = 0, h = 0, zoom = 1, kind = 0;   // kind 0 round her now, 1 all the way still to go, 2 where it ends
  uint16_t seq = 0;
  double cx = 0, cy = 0;            // its middle (world metres)
  float mpp = 10;                   // metres a pixel
  uint32_t at = 0;
  uint8_t bits[MAP_MAX_BYTES];      // rows of w/8 bytes, the left pixel in the top bit, 1 = dark
};

struct Trail { double x[TRAIL_N], y[TRAIL_N]; int n = 0, head = 0; };

// what was said on the radio: ground control (a base on COMS) or GLOVIA, as the game sends it ({t:"say"})
constexpr int NSAID = 8;
struct Said { uint8_t k = 0; char who[24] = ""; char text[164] = ""; char tm[8] = ""; };   // k: 0 GLOVIA, 1 ground control

// the screens, RIGHT button: the next one
enum { SCR_MAP, SCR_SHIP, SCR_VOYAGE, SCR_NEAR, SCR_RADIO, SCR_SYSTEM, SCR_N };
void trailAdd(Trail& t, double x, double y);

// the link to error.blue: 0 no WiFi saved, 1 joining the WiFi, 2 connecting to error.blue, 3 connected
enum { LK_NOWIFI, LK_WIFI, LK_SERVER, LK_UP };

struct View {
  const Ship* s = nullptr;
  const MapFrame* m = nullptr;
  const Trail* tr = nullptr;
  int link = LK_NOWIFI;
  bool game = false;                // the game page is connected (streaming)
  const char* code = "";            // this screen's link code
  const char* wifi = "";
  const char* ip = "";
  const char* ver = "";
  int rssi = 0;
  int zoom = 1;
  bool info = false;                // (1.0: BOOT's info box; now the SYSTEM screen)
  int scr = SCR_MAP;                // which screen
  const Said* said = nullptr;       // the radio, newest first
  int nsaid = 0;
  bool spk = false;                 // a speaker (the codec answered)
  int vol = 0;                      // its volume, 0 = off
  bool talking = false;             // it is saying something now
  bool swap = false;                // BOOT is the RIGHT button (not KEY)
  const char* spkst = "";           // how the speaker stands (READY, NO CODEC ...)
  uint32_t states = 0, maps = 0, words = 0, voices = 0;
  const char* toast = "";           // a line for a moment (ZOOM 2...)
  uint32_t now = 0;                 // millis()
  uint32_t heapK = 0;
};

void drawScreen(const View& v);
