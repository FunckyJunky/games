// C3APP: CLOCK | A plain blue clock: hours above, minutes below.
#include <ErrorLink.h>
#include <C3Panel.h>
#include <time.h>
#include "face.h"
static float img[16][16][3];
void setup() {
  ErrorLink::begin("CLOCK");
  Panel::begin();
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.cloudflare.com");   // Dutch time, summer time too
}
void loop() {
  time_t t = time(nullptr);
  struct tm tm = {};
  bool known = t > 1700000000;
  if (known) localtime_r(&t, &tm);
  face(img, known ? tm.tm_hour : -1, tm.tm_min, millis());
  Panel::show(img);
  delay(50);
}
