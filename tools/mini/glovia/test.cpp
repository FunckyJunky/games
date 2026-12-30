// Glovia's hut on a computer: g++ -std=c++17 -O2 -w -I esp32/libraries/MiniBoard/src -I esp32/MiniGlovia tools/mini/glovia/test.cpp -o /tmp/glotest && /tmp/glotest FOLDER
#include "hut.h"
#include <string>
static MiniCanvas c; static int bad = 0; static const char* dir; static std::string logged;
static void ok(const char* n, bool v) { printf("%s  %s\n", v ? "ok    " : "FAILED", n); if (!v) bad++; }
static void shot(const char* n) {
  hutDraw(c, ""); FILE* f = fopen((std::string(dir) + "/" + n + ".ppm").c_str(), "wb"); fprintf(f, "P6 %d %d 255\n", MW, MH);
  for (int i = 0; i < MW * MH; i++) { int p = c.px[i]; fwrite(p < 8 ? HUT_UI[p] : HUT_PAL[light_] + (p - 8) * 3, 1, 3, f); } fclose(f);
}
static void run(float s) { for (float t = 0; t < s; t += .07f) hutStep(.07f); }
static void press(int x, int y, float s) { for (float t = 0; t < s; t += .07f) { hutTouch(1, x, y, .07f); hutStep(.07f); } }
static void tap(int x, int y) { press(x, y, .1f); hutTouch(0, 0, 0, .07f); }
static void calm() { q_ = -1; qwait = 1e6; nextIdle = 1e6; sayLeft = 0; }
int main(int, char** a) {
  dir = a[1]; hutAnswer = [](const char* q, const char* x) { logged = std::string(q) + "=" + x; }; qkeep = true;
  shot("a-start"); mon_ = 12; day_ = 30; wday_ = 3; nowm = 15 * 60 + 8; wknown = true; wtemp = 6; wx = WX_RAIN; calm(); run(1); ok("day", light_ == 0); shot("b-day");
  tap(150, 185); run(.5f); ok("a tap on the floor: she runs there", walking && marker); shot("c-run"); run(6); ok("and arrives", !walking && !marker);
  calm(); doing(I_LOOK, 1e6); run(3); press((int)(gx - cam), 160, 1.5f); ok("a long press: she holds the finger", idl == I_HUG); shot("d-hug"); hutTouch(0, 0, 0, .07f); ok("until it lets go", idl != I_HUG);
  calm(); ask(11); run(3); shot("e-ask"); tap(40, 290); ok("JA goes to the journal", qa_ == 1 && logged == "Ben je vandaag buiten geweest?=Ja"); run(1); shot("f-ja"); run(6); ok("then she goes on", q_ < 0);
  logged = ""; calm(); ask(4); tap(130, 290); ok("NEE to an offer does not", qa_ == 2 && logged == ""); run(6);
  calm(); cozyAt(3); run(12); shot("g-fire"); calm(); cozyAt(0); run(12); shot("h-sofa"); calm(); walk(OX[1] + 22, 184, I_SKY); run(9); shot("i-window");
  nowm = 20 * 60; calm(); run(1); ok("evening", light_ == 1); doing(I_DANCE, 1e6); run(1.3f); shot("j-dance"); cam = 590; camHold = 9; tap(88, 60); run(16); ok("a tap on a lamp: she puts the lights out", light_ == 2); shot("k-dark"); lampsOff = false;
  nowm = 1; calm(); doing(I_LOOK, 1); nextIdle = 0; run(24); ok("at night she sleeps by the fire", asleep() && fabsf(gx - OX[5]) < 60); shot("l-sleep"); tap((int)(gx - cam), 185); run(1); ok("woken up", !asleep()); shot("m-woken");
  mon_ = 6; day_ = 20; nowm = 22 * 60 - 20; calm(); run(1); ok("in June it is still light at 21:40", light_ == 0); mon_ = 12; nowm = 8 * 60; run(1); ok("in December not yet at 8:00", light_ == 1);
  nowm = 11 * 60; qwait = 5; nextIdle = 1; int asked = 0, was = -1; bool in = true;
  for (int i = 0; i < 60000; i++) { hutStep(.12f); if (i % 40 == 0) hutDraw(c, ""); if (q_ != was) { was = q_; if (q_ >= 0) { asked++; if (rnd(3)) answer(rnd(2)); } } if (gx < 0 || gx > RW || cam < 0 || cam > RW - W || kx < 0 || kx > RW) in = false; }
  ok("two hours by herself: she and the cat stay in the hut", in); printf("        %d questions\n", asked); ok("not too many", asked > 3 && asked < 40);
  printf("%d failed\n", bad); return bad;
}
