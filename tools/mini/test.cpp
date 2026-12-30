// The mouse's fingers and both programs' screens on a computer: g++ -std=c++17 -I esp32/libraries/MiniBoard/src tools/mini/test.cpp -o /tmp/minitest && /tmp/minitest /tmp/minishots
#include <stdio.h>
#include <string>
#include <vector>
#include "../../esp32/MiniMouse/gestures.h"
#include "MiniCanvas.h"
namespace M {
#include "../../esp32/MiniMouse/screen.h"
}
#undef BAR_H
namespace B {
#include "../../esp32/MiniBuddy/screen.h"
}
struct R { int b, x, y, w, p; }; static std::vector<R> r;
static void rep(uint8_t b, int x, int y, int w, int p) { r.push_back({b, x, y, w, p}); }
static TouchMouse m; static uint32_t T = 1000; static int fails = 0;
static void f(int n, int x0 = 0, int y0 = 0, int x1 = 0, int y1 = 0) { int xs[2] = {x0, x1}, ys[2] = {y0, y1}; m.step(T, n, xs, ys); T += 10; }
static void rest(int ms) { for (int i = 0; i < ms / 10; i++) f(0); }
static void hold(int ms, int x, int y) { for (int i = 0; i < ms / 10; i++) f(1, x, y); }
static void go(const char* what) { rest(1500); m.reset(); r.clear(); printf("%-34s", what); }
static void ok(bool v) { puts(v ? "ok" : "FAILED"); if (!v) { fails++; for (auto& a : r) printf("   b%d x%d y%d w%d p%d\n", a.b, a.x, a.y, a.w, a.p); } }
static std::string btns() { std::string s; int was = 0; for (auto& a : r) if (a.b != was) { was = a.b; s += char('0' + was); } return s; }
static int sum(int R::*k) { int s = 0; for (auto& a : r) s += a.*k; return s; }
static void ppm(const char* dir, const char* n, const MiniCanvas& c, const uint8_t (*pal)[3]) {
  FILE* o = fopen((std::string(dir) + "/" + n + ".ppm").c_str(), "wb"); fprintf(o, "P6 %d %d 255\n", MW, MH); for (int i = 0; i < MW * MH; i++) fwrite(pal[c.px[i]], 1, 3, o); fclose(o);
}
int main(int, char** a) {
  m.report = rep; m.speed = 3;
  go("move right"); for (int i = 0; i < 20; i++) f(1, 20 + i * 5, 100); rest(100); ok(sum(&R::x) > 80 && sum(&R::y) == 0 && btns() == "");
  go("slow is finer than fast"); for (int i = 0; i < 60; i++) f(1, 20 + i, 100); rest(100); int slow = sum(&R::x); r.clear(); for (int i = 0; i < 7; i++) f(1, 20 + i * 10, 100); rest(100); ok(slow > 20 && sum(&R::x) > slow);
  go("tap = left click"); hold(80, 60, 100); rest(400); ok(btns() == "10" && sum(&R::x) == 0);
  go("a shaky tap still clicks"); f(1, 60, 100); f(1, 62, 101); f(1, 61, 99); rest(400); ok(btns() == "10" && sum(&R::x) == 0);
  go("two taps = double click"); hold(60, 60, 100); rest(80); hold(60, 60, 100); rest(400); ok(btns() == "1010");
  go("tap, hold and move = drag"); hold(60, 60, 100); rest(80); for (int i = 0; i < 20; i++) f(1, 60 + i * 3, 100); { bool d = m.drag && m.buttons() == 1; rest(400); ok(d && btns() == "10" && sum(&R::x) > 20); }
  go("a long press is no click"); hold(600, 60, 100); rest(400); ok(btns() == "");
  go("two finger tap = right click"); f(1, 40, 100); for (int i = 0; i < 6; i++) f(2, 40, 100, 90, 110); f(1, 90, 110); rest(400); ok(btns() == "20");
  go("two fingers up: page goes down"); for (int i = 0; i < 20; i++) f(2, 40, 200 - i * 5, 90, 210 - i * 5); f(1, 90, 115); f(0); ok(sum(&R::w) <= -5 && sum(&R::x) == 0 && sum(&R::p) == 0 && btns() == "");
  go("the chip swaps the two fingers"); for (int i = 0; i < 20; i++) { if (i % 2) f(2, 40, 200 - i * 5, 90, 210 - i * 5); else f(2, 90, 210 - i * 5, 40, 200 - i * 5); } f(0); ok(sum(&R::w) <= -5 && sum(&R::w) >= -10);
  go("two fingers sideways"); for (int i = 0; i < 20; i++) f(2, 20 + i * 4, 100, 50 + i * 4, 110); f(0); ok(sum(&R::p) < -3 && sum(&R::w) == 0);
  go("strip scrolls, and rolls on"); for (int i = 0; i < 12; i++) f(1, 155, 220 - i * 8); { int w = sum(&R::w); rest(1500); ok(w < -3 && sum(&R::w) < w && sum(&R::x) == 0); }
  go("strip the wheel way"); m.natural = false; for (int i = 0; i < 12; i++) f(1, 155, 220 - i * 8); ok(sum(&R::w) > 3); m.natural = true;
  go("LEFT held while the other moves"); f(1, 40, 300); for (int i = 0; i < 20; i++) f(2, 40, 300, 30 + i * 4, 120); rest(50); ok(btns() == "10" && sum(&R::x) > 40);
  go("RIGHT button"); hold(100, 130, 300); rest(200); ok(btns() == "20");
  go("top bar opens the settings"); hold(80, 60, 10); f(0); ok(m.barTap && btns() == ""); m.barTap = false;
  if (a[1]) {
    static MiniCanvas c; M::MouseView v = {false, false, false, 80, -1, nullptr};
    m.reset(); M::drawMouse(c, m, v); ppm(a[1], "mouse-pair", c, M::MOUSE_RGB);
    v.linked = true; M::drawMouse(c, m, v); ppm(a[1], "mouse", c, M::MOUSE_RGB);
    f(2, 60, 150, 40, 300); M::drawMouse(c, m, v); ppm(a[1], "mouse-hold", c, M::MOUSE_RGB); m.reset();
    v.menu = true; v.sure = true; M::drawMouse(c, m, v); ppm(a[1], "mouse-menu", c, M::MOUSE_RGB); v.pct = 43; M::drawMouse(c, m, v); ppm(a[1], "wifi", c, M::MOUSE_RGB);
    B::BuddyState s; B::drawBuddy(c, s, 1700); ppm(a[1], "buddy-pair", c, B::BUDDY_RGB);
    s.showPin = true; s.pin = 42917; B::drawBuddy(c, s, 1700); ppm(a[1], "buddy-pin", c, B::BUDDY_RGB); s.showPin = false;
    s.linked = s.live = true; s.total = 3; s.running = 1; s.today = 31200; strcpy(s.msg, "building the flasher page"); strcpy(s.entry[0], "10:42 git push"); strcpy(s.entry[1], "10:41 yarn test"); strcpy(s.entry[2], "10:39 reading file");
    B::drawBuddy(c, s, 1700); ppm(a[1], "buddy", c, B::BUDDY_RGB); s.happyTill = 9000; s.running = 0; B::drawBuddy(c, s, 1700); ppm(a[1], "buddy-happy", c, B::BUDDY_RGB); s.happyTill = 0;
    strcpy(s.ask, "x"); strcpy(s.tool, "Bash"); s.waiting = 1; miniLatin("rm -rf /tmp/foo && git push origin main  \xD0\x9F\xD1\x80\xD0\xB8\xD0\xB2\xD1\x96\xD1\x82 caf\xC3\xA9", s.hint, sizeof s.hint); s.press = 2; B::drawBuddy(c, s, 1700); ppm(a[1], "buddy-ask", c, B::BUDDY_RGB);
  }
  printf("%d failed\n", fails); return fails;
}
