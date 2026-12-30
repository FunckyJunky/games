// C3APP: DOTS | Two green dots, and a red one in the middle.
#include <ErrorLink.h>
#include <C3Panel.h>
static float img[16][16][3];
void setup() {
  ErrorLink::begin("DOTS");
  Panel::begin();
  for (int y = 7; y < 9; y++) for (int x : { 4, 5, 10, 11 }) img[y][x][1] = 1.f;
  for (int y = 7; y < 9; y++) for (int x : { 7, 8 }) img[y][x][0] = 1.f;
}
void loop() { Panel::show(img); delay(50); }
