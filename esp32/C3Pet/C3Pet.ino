// C3APP: PET | A little creature that lives on the LED panel: feed it, play with it; it dances to your iPhone's music and wakes with your alarm.
// PET, the first app for the LAUNCHER (esp32/C3Launcher). ESP32-C3 board, 16x16 panel on GPIO3, ELEGOO remote on GPIO4.
// It gets hungry in about ten hours, sleeps from 23:00 until your iPhone's alarm (or 10:00), grows with its meals, and
// never dies: it only gets blue and thinks of food.
//   remote: 1 apple, 2 cookie, 3 fish, 4 ball, 5 stroke, 0 to bed / up, VOL+/- brightness, POWER panel off / on,
//           PLAY, < and > the iPhone's music, FUNC/STOP the launcher
//   BOOT: tap = an apple, hold 3 s = the launcher
#include <ErrorLink.h>
#include <C3Panel.h>
#include <U8g2lib.h>
#include <time.h>
#include <sys/time.h>
#include "ble.h"
#include "petlink.h"
#include "pet.h"

#define BTN 9
#define TZ_NL "CET-1CEST,M3.5.0,M10.5.0/3"
U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, /*SCL*/ 6, /*SDA*/ 5);
pet::Pet P;
pet::Img img;
bool dark = false, awayDone = false;
uint32_t saveAt = 0, brightAt = 0, minHeap = 0xFFFFFFFF;

int64_t utc() { time_t t = time(nullptr); return t > 1700000000 ? (int64_t)t : 0; }

void load() {
  Preferences p;
  pet::Saved s;
  if (p.begin("c3pet", true)) {
    if (p.getBytes("pet", &s, sizeof s) == sizeof s && s.ver == PET_VER) P.s = s;
    p.end();
  }
}
void save() {
  int64_t t = utc();
  if (t) { P.s.seen = t; if (!P.s.born) P.s.born = t; }
  Preferences p;
  if (p.begin("c3pet", false)) { p.putBytes("pet", &P.s, sizeof P.s); p.end(); }
  P.dirty = false;
}
void phoneClock() {                                // the iPhone's clock, for when there is no WiFi
  ancs::PhoneTime pt;
  if (!ancs::takeTime(pt) || utc()) return;
  struct tm tm = {};
  tm.tm_year = pt.year - 1900; tm.tm_mon = pt.mon - 1; tm.tm_mday = pt.day; tm.tm_hour = pt.hh; tm.tm_min = pt.mm; tm.tm_sec = pt.ss; tm.tm_isdst = -1;
  struct timeval tv = { mktime(&tm), 0 };
  settimeofday(&tv, nullptr);
}
void clockTick() {
  int64_t t = utc();
  if (!t) return;
  time_t tt = (time_t)t;
  struct tm tm;
  localtime_r(&tt, &tm);
  P.hour = tm.tm_hour;
  P.day = (int32_t)((t + (tm.tm_isdst > 0 ? 7200 : 3600)) / 86400);
  if (!awayDone) { awayDone = true; if (P.s.seen) P.away(t - P.s.seen); P.dirty = true; }
}

void remote(uint32_t now) {
  bool held;
  int c = IrRemote::poll(&held);
  if (c < 0) return;
  using namespace IrRemote;
  if (c == VOLUP || c == VOLDN) {
    Panel::bright = (uint8_t)constrain((int)Panel::bright + (c == VOLUP ? 1 : -1) * max(4, Panel::bright / 10), 10, 255);
    brightAt = now ? now : 1;
    return;
  }
  if (held) return;
  if (c == POWER) { dark = !dark; return; }
  dark = false;
  switch (c) {
    case K1: P.feed(pet::APPLE); break;
    case K2: P.feed(pet::COOKIE); break;
    case K3: P.feed(pet::FISH); break;
    case K4: P.play(); break;
    case K5: P.stroke(); break;
    case K0: P.bed(); break;
    case PLAY: petlink::command(2); break;
    case NEXT: petlink::command(3); break;
    case PREV: petlink::command(4); break;
    case FUNC: save(); ErrorLink::home(); break;
  }
}
void button(uint32_t now) {
  static bool was = false;
  static uint32_t downAt = 0;
  bool down = digitalRead(BTN) == LOW;
  if (down && !was) downAt = now;
  if (!down && was && now - downAt > 30 && now - downAt < 800) { if (dark) dark = false; else P.feed(pet::APPLE); }
  was = down;
}

void bar(int y, const char* name, float v) {
  oled.drawStr(0, y + 5, name);
  oled.drawFrame(19, y, 53, 6);
  oled.drawBox(20, y + 1, (int)(51 * v / 100.f), 4);
}
void screen() {
  char l[24];
  oled.clearBuffer();
  oled.setFont(u8g2_font_4x6_tf);
  oled.drawBox(0, 0, 72, 7);
  oled.setDrawColor(0);
  static const char* const AGE[] = { "BABY PET", "YOUNG PET", "PET" };
  oled.drawStr(1, 6, AGE[P.stage()]);
  time_t t = time(nullptr);
  if (utc()) { struct tm tm; localtime_r(&t, &tm); snprintf(l, sizeof l, "%02d:%02d", tm.tm_hour, tm.tm_min); oled.drawStr(51, 6, l); }
  oled.setDrawColor(1);
  bar(9, "FOOD", P.s.food);
  bar(17, "JOY", P.s.joy);
  if (P.now == pet::DANCE) { char ti[19]; petlink::title(ti, sizeof ti); for (char* c = ti; *c; c++) if ((uint8_t)*c > 126) *c = '.'; oled.drawStr(0, 31, ti[0] ? ti : "DANCING"); }
  else oled.drawStr(0, 31, P.hungry() && !P.asleep() ? "HUNGRY! TAP BOOT" : pet::DO_NAMES[P.now]);
  snprintf(l, sizeof l, "%s %s", ErrorLink::online() ? "WIFI" : "NO WIFI", ancs::link() == 3 ? "iPHONE" : ancs::link() ? "PHONE.." : "NO PHONE");
  oled.drawStr(0, 39, l);
  oled.sendBuffer();
}

void setup() {
  ErrorLink::begin("PET");
  Serial.setTxTimeoutMs(5);
  Panel::begin();
  uint8_t pin = 4;
  char name[25] = "MATRIX";
  Preferences p;
  if (p.begin("c3matrix", true)) { pin = p.getUChar("irpin", 4); p.getString("btname", name, sizeof name); p.end(); }
  if (!name[0]) strcpy(name, "MATRIX");
  IrRemote::begin(pin);
  pinMode(BTN, INPUT_PULLUP);
  oled.begin();
  oled.setBusClock(400000);
  oled.setDisplayRotation(Panel::oledFlip ? U8G2_R2 : U8G2_R0);
  P.rnd ^= esp_random();
  if (!P.rnd) P.rnd = 1;
  load();
  configTzTime(TZ_NL, "pool.ntp.org", "time.cloudflare.com");
  petlink::begin();
  ancs::begin(name, true);                         // one radio for WiFi and Bluetooth: a slower beat for Bluetooth
  saveAt = millis() + 600000;
}

void loop() {
  static uint32_t last = millis(), oledAt = 0, diagAt = 20000, clockAt = 0;
  uint32_t now = millis();
  remote(now);
  button(now);
  phoneClock();
  if (!clockAt || now - clockAt > 1000) { clockAt = now ? now : 1; clockTick(); }
  if (petlink::takeAlarm()) { dark = false; P.alarm(); }
  if (petlink::takeNote()) P.notice();
  if (now - last >= 33) {
    float dt = (now - last) / 1000.f;
    last = now;
    P.music = petlink::playing();
    if (P.music) P.beat = petlink::beat(now);
    P.tick(dt > 0.2f ? 0.2f : dt);
    float k = P.draw(img);
    if (dark) memset(img, 0, sizeof img);
    Panel::show(img, k);
  }
  if (now - oledAt >= 250) { oledAt = now; screen(); }
  if (brightAt && now - brightAt > 2000) { brightAt = 0; Panel::saveBright(); }
  if ((P.dirty && now > 15000) || (int32_t)(now - saveAt) >= 0) { static uint32_t did = 0; if (now - did > 5000 || !did) { did = now; save(); saveAt = now + 600000; } }
  uint32_t h = ESP.getFreeHeap();
  if (h < minHeap) minHeap = h;
  if ((int32_t)(now - diagAt) >= 0) {
    diagAt = now + 20000;
    char d[120];
    snprintf(d, sizeof d, "%s food %d joy %d fed %u phone %s, memory low %u block %u", pet::DO_NAMES[P.now], (int)P.s.food, (int)P.s.joy, P.s.fed, ancs::status(),
             (unsigned)minHeap, (unsigned)ESP.getMaxAllocHeap());
    ErrorLink::diag(d);
  }
  vTaskDelay(1);
}
