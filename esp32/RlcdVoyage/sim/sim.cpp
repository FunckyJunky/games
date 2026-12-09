// Draws VOYAGE.EXE's screens on a PC from what the game really sent (a state JSON and a map frame, as
// rwt/fakedev.mjs saves them): ./build.sh [dir with state.json, map.bin] -> out/*.ppm / *.png.
// The picture is made from the packed buffer that goes to the screen (Waveshare's layout), so it checks gfx::pack().
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../gfx.h"
#include "../parse.h"
#include "../ship.h"

static uint8_t packed[gfx::PACKED];
static MapFrame mapf;
static Ship ship;
static Trail trail;

static void save(const char* name, bool paper) {
  gfx::pack(packed, paper);
  char path[160];
  snprintf(path, sizeof path, "out/%s.ppm", name);
  FILE* f = fopen(path, "wb");
  fprintf(f, "P6\n%d %d\n255\n", gfx::W, gfx::H);
  for (int y = 0; y < gfx::H; y++)
    for (int x = 0; x < gfx::W; x++) {
      int iy = gfx::H - 1 - y;
      uint8_t b = packed[(x >> 1) * (gfx::H / 4) + (iy >> 2)];
      bool white = b & (1 << (7 - (((iy & 3) << 1) | (x & 1))));
      uint8_t c[3] = {28, 30, 30};
      if (white) { c[0] = 206; c[1] = 208; c[2] = 198; }
      fwrite(c, 1, 3, f);
    }
  fclose(f);
}

static char* slurp(const char* path, size_t* n) {
  FILE* f = fopen(path, "rb");
  if (!f) return nullptr;
  fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET);
  char* b = (char*)malloc(*n + 1);
  if (fread(b, 1, *n, f) != *n) *n = 0;
  b[*n] = 0; fclose(f);
  return b;
}

int main(int argc, char** argv) {
  const char* dir = argc > 1 ? argv[1] : "data";
  char p[256];
  size_t n;
  snprintf(p, sizeof p, "%s/state.json", dir);
  char* s = slurp(p, &n);
  if (!s || !parseState(s, n, ship)) { fprintf(stderr, "no state in %s\n", p); return 1; }
  snprintf(p, sizeof p, "%s/map.bin", dir);
  char* m = slurp(p, &n);
  if (m && parseMapHead((const uint8_t*)m, n, mapf)) { memcpy(mapf.bits, m + 32, mapf.w * mapf.h / 8); mapf.have = true; mapf.at = 0; }
  // a trail behind her: back along her heading, a gentle curve
  for (int i = 60; i >= 0; i--) {
    double a = (ship.hdg - i * 0.9) * M_PI / 180, d = i * 14.0;
    trailAdd(trail, ship.x - sin(a) * d, ship.y - cos(a) * d);
  }
  View v;
  v.s = &ship; v.m = &mapf; v.tr = &trail;
  v.link = LK_UP; v.game = true; v.code = "K7Q4XM"; v.wifi = "HOMENET"; v.ip = "192.168.1.42"; v.ver = "1.1";
  v.rssi = -58; v.zoom = mapf.have ? mapf.zoom : 1; v.now = 1000; v.heapK = 212;
  drawScreen(v); save("live", true);
  save("live-dark", false);
  v.toast = " ZOOM 3: 6.6 KM ACROSS "; drawScreen(v); save("zoom", true); v.toast = "";
  // the other screens (RIGHT button), and the radio with two lines heard
  static Said said[3];
  said[0].k = 1; strcpy(said[0].who, "SCHIPHOL GROUND"); strcpy(said[0].tm, "09:12");
  strcpy(said[0].text, "AP-7, SCHIPHOL GROUND. RADAR CONTACT, 3 KILOMETRES WEST. CLEARED TO PAD TWO, WIND 240 AT 6.");
  said[1].k = 0; strcpy(said[1].who, "GLOVIA"); strcpy(said[1].tm, "09:10");
  strcpy(said[1].text, "TESTVELD IN SIGHT. I'LL TAKE HER DOWN ON THE PAD; THE CRATES ARE WAITING.");
  v.said = said; v.nsaid = 2; v.spk = true; v.vol = 60; v.states = 1234; v.maps = 56;
  static const char* NM[SCR_N] = {"map", "ship", "voyage", "near", "radio", "system"};
  Ship keepNear = ship;
  if (ship.npoi < 4) {                                    // (a few round her, for the NEAR screen)
    const struct { float dx, dy; int k; const char* n; } P[] = {{1447 - 0, 947 - 0, 0, "TESTVELD"}, {-2300, 800, 2, "HARBOR AMSTERDAM"},
      {2500, 900, 3, "R-17"}, {-3000, 1800, 4, "H-3"}, {600, -2400, 0, "SOESTERBERG"}, {-800, -600, 5, "X-2"}};
    ship.npoi = 0;
    for (auto& q : P) { Poi& o = ship.poi[ship.npoi++]; o.x = (float)(ship.x + q.dx); o.y = (float)(ship.y + q.dy); o.k = q.k; snprintf(o.name, sizeof o.name, "%s", q.n); }
  }
  if (!ship.ncg) {                                        // (three crates aboard, as the log book has them)
    const char* C[3][3] = {{"SCH-0417", "TESTVELD", "MACHINE PARTS"}, {"SCH-0418", "TESTVELD", "FLOWER BULBS"}, {"SCH-0419", "TESTVELD", "MEDICAL SUPPLIES"}};
    for (auto& c : C) { Crate& k = ship.cg[ship.ncg++]; snprintf(k.code, sizeof k.code, "%s", c[0]); snprintf(k.to, sizeof k.to, "%s", c[1]); snprintf(k.what, sizeof k.what, "%s", c[2]); }
  }
  for (int k = 1; k < SCR_N; k++) { v.scr = k; drawScreen(v); save(NM[k], true); }
  ship = keepNear;
  v.scr = SCR_MAP;
  v.info = true; drawScreen(v); save("info", true); v.info = false;
  v.game = false; drawScreen(v); save("game-off", true);
  {                                                       // the game closed, REAL TIME: error.blue flies her on
    Ship keep = ship;
    ship.aw = true; ship.st = 0; ship.ap = 1;
    strcpy(ship.doing, "AUTOPILOT: SHE FLIES ON ALONE");
    ship.ntodo = 0;
    drawScreen(v); save("away", true);
    ship = keep;
  }
  v.game = true;
  Ship none;
  v.s = &none; v.link = LK_UP; v.game = false; drawScreen(v); save("link", true);
  v.link = LK_NOWIFI; drawScreen(v); save("link-nowifi", true);
  printf("drew live, live-dark, zoom, ship, voyage, near, radio, system, info, game-off, away, link, link-nowifi\n");
  return 0;
}
