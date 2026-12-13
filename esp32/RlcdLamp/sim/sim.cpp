// LAMP.EXE on a PC (see build.sh): the screen through a little story: moving the cursor, sending, dimming, an effect,
// the lamp off, a scene, the menu.
#include <initializer_list>
#include <stdio.h>
#include <string.h>
#include "../battery.h"
#include "../gfx.h"
#include "../lamp.h"
#include "../menu.h"

static int fno = 0;
static void save(const char* pre) {
  char p[64];
  snprintf(p, sizeof p, "out/%s_%04d.pbm", pre, fno++);
  FILE* f = fopen(p, "wb");
  fprintf(f, "P4\n%d %d\n", gfx::W, gfx::H);
  fwrite(gfx::fb, 1, sizeof gfx::fb, f);
  fclose(f);
}

int main() {
  battery::simSet(3.95f, false);
  battery::update();
  lamp::State s;
  lamp::View v;
  v.clockValid = true;
  v.hour = 20;
  v.min = 31;
  float t = 0;
  auto frames = [&](int n, const char* tag = "f") { for (int i = 0; i < n; i++) { t += 0.1f; v.toastAge += 0.1f; lamp::draw(s, v, t); save(tag); } };
  auto send = [&](int k, int copies = 1) { lamp::apply(s, k); v.sentKey = k; v.sentAt = t; v.sentCopies = copies; v.sentCount++; };
  // the cursor walks to ORANGE and sends it
  frames(6);
  for (int k : {5, 6, 7, 8}) { v.cursor = k; frames(3); }
  send(8);
  frames(8);
  lamp::draw(s, v, t); save("x");
  // dims down three times
  v.cursor = 1;
  frames(3);
  for (int i = 0; i < 3; i++) { send(1); frames(4); }
  lamp::draw(s, v, t); save("x");
  // FADE
  v.cursor = 19;
  frames(3);
  send(19);
  frames(16);
  lamp::draw(s, v, t); save("x");
  // off
  v.cursor = 2;
  frames(3);
  send(2);
  v.toast = "LAMP OFF";
  v.toastAge = 0;
  frames(8);
  lamp::draw(s, v, t); save("x");
  // a scene
  send(3);
  send(lamp::find("r3"));
  v.scene = "CANDLE";
  v.sceneLeft = 0;
  frames(10);
  lamp::draw(s, v, t); save("x");
  // the menu
  MenuTile top[4] = {{"SCENES", "", IC_VIS}, {"SETTINGS", "", IC_SET}, {"TEST IR", "", IC_SLEEP}, {"INFO", "", IC_INFO}};
  menuDraw("MENU", top, 4, 0, 0, t);
  save("x");
  for (int i = 0; i < 6; i++) { menuDraw("MENU", top, 4, 0, 0, t); save("f"); }
  printf("ok: %d frames\n", fno);
  return 0;
}
