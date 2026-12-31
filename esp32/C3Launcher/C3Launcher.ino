// C3APP: LAUNCHER | Stays on the board and runs one app at a time, sent from error.blue over WiFi.
// LAUNCHER for the ESP32-C3 board with the 0.42" OLED and the 16x16 LED panel (DIN GPIO3).
// It is put on the board once, over USB (error.blue/c3/flash), and stays in the first app slot. The app it runs is in the
// second: a new one replaces it. See README.md for how that works and how to make an app.
//
// At power on: the WiFi, a look at error.blue for something new, the app. No WiFi yet: PHONE SETUP by itself.
// The menu (hold BOOT 1 s in an app (PLAYER: a tap), or tap BOOT while this starts):
//   BOOT: a tap = the next one; leave it and the one shown opens by itself after 3 s (no holding)
// Nobody touches it for three minutes: it goes on with the app (the last 20 seconds are counted down). No WiFi: the menu
// opens on WIFI. The little screen: oled_ui.h.
#include <ErrorLink.h>
#include <CloudBoard.h>
#include <C3Panel.h>
#include <U8g2lib.h>
#include <WiFi.h>
#include "launch_fx.h"
#include "oled_ui.h"

using namespace ErrorLink;

#define APPS_MAX 14
#define BTN CB_BOOT
#define OPEN_MS 3000                               // after a tap, the one shown opens this much later
#define MENU_MS 180000                             // untouched this long: on with the app
static LaunchApp apps[APPS_MAX + 1];              // the list, then WIFI
static int appN = 0, sel = 0;
static bool listed = false;                       // the list came from error.blue

// ------------------------------------------------------------------ the panel and the buttons, in their own task
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static lf::State ui = {};
static uint32_t uiAt = 0;
static OledState os = {};                         // the little screen, drawn by the same task
static U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, CB_SCL, CB_SDA);
static QueueHandle_t keys;
enum { K_NEXT = 1, K_OK };
static volatile bool btnMine = true;              // PHONE SETUP reads BOOT itself

static void setUi(uint8_t what) {
  portENTER_CRITICAL(&mux);
  if (ui.what != what) uiAt = millis();
  ui.what = what;
  portEXIT_CRITICAL(&mux);
}
static void say(int what, const char* word = nullptr, int pct = 0) {
  portENTER_CRITICAL(&mux);
  os.what = what; os.pct = pct;
  if (word) strlcpy(os.word, word, sizeof(os.word));
  portEXIT_CRITICAL(&mux);
}
static void setIcon(const char* ic, int dir) {
  portENTER_CRITICAL(&mux);
  memcpy(ui.prev, ui.icon, sizeof(ui.icon));
  strlcpy(ui.icon, ic, sizeof(ui.icon));
  ui.dir = dir; ui.slide = dir ? 1.f : 0.f;
  portEXIT_CRITICAL(&mux);
}
static void paint(const char* what, const char* word, int pct) {
  say(!strcmp(what, "INSTALL") ? O_INSTALL : !strcmp(what, "SETUP") ? O_SETUP : !strcmp(what, "PHONE") ? O_PHONE : !strcmp(what, "JOIN") ? O_JOIN :
      !strcmp(what, "WIFIOK") ? O_WIFIOK : !strcmp(what, "BADPASS") ? O_BADPASS : O_FAIL, word, pct > 0 ? pct : 0);
  if (pct == 0 && !strcmp(what, "INSTALL")) setIcon(launcherAppIcon(), 0);
  if (pct >= 0) ui.pct = pct;
  setUi(!strcmp(what, "INSTALL") ? lf::S_INSTALL : !strcmp(what, "SETUP") || !strcmp(what, "PHONE") ? lf::S_SETUP : !strcmp(what, "JOIN") ? lf::S_JOIN :
        !strcmp(what, "WIFIOK") ? lf::S_OK : lf::S_FAIL);
}
static void push(uint8_t k) { xQueueSend(keys, &k, 0); }
static void uiTask(void*) {
  static lf::Img img;
  static lf::State s;
  bool was = false;
  uint32_t downAt = 0, last = millis(), oledAt = 0;
  cbOled(oled); oled.begin(); oled.setBusClock(400000); oled.setDisplayRotation(Panel::oledFlip ? U8G2_R2 : U8G2_R0);
  for (;;) {
    uint32_t now = millis();
    float dt = (now - last) / 1000.f;
    last = now;
    portENTER_CRITICAL(&mux);
    ui.slide = ui.slide > dt * 4.f ? ui.slide - dt * 4.f : 0.f;
    s = ui;
    uint32_t at = uiAt;
    portEXIT_CRITICAL(&mux);
    lf::draw(img, s, (now - at) / 1000.f);
    Panel::show(img);
    bool down = digitalRead(BTN) == LOW && btnMine;
    if (down && !was) downAt = now;
    if (now - oledAt > 60) {
      oledAt = now;
      static OledState o;
      portENTER_CRITICAL(&mux); o = os; portEXIT_CRITICAL(&mux);
      o.ms = now; o.wifi = online();
      oledDraw(oled.getU8g2(), &o);
      oled.sendBuffer();
    }
    if (!down && was && now - downAt > 30) push(K_NEXT);   // however long: a press is a tap
    was = down;
    vTaskDelay(pdMS_TO_TICKS(25));
  }
}
static uint8_t key(uint32_t ms) { uint8_t k = 0; launcherUsb(); xQueueReceive(keys, &k, pdMS_TO_TICKS(ms)); return k; }

// ------------------------------------------------------------------ the app in the slot
static String ownIcon() { return String(launcherAppIcon()); }
static void start() {
  if (!launcherAppId()[0]) return;
  say(O_START, launcherAppName());
  setIcon(ownIcon().c_str(), 0);
  setUi(lf::S_START);
  delay(520);
  launcherStart();                                 // comes back only when the slot is broken
  say(O_FAIL);
  setUi(lf::S_FAIL);
  delay(2000);
}
static void setupWifi() {
  btnMine = false;
  launcherSetup();
  btnMine = true;
  xQueueReset(keys);
  listed = false;
}

// ------------------------------------------------------------------ the menu
static bool isWifi(int i) { return i == appN; }
static bool onBoard(int i) { return !isWifi(i) && !strcmp(apps[i].id, launcherAppId()); }
static void show(int dir) {
  setIcon(isWifi(sel) ? lf::ICON_WIFI : apps[sel].icon, dir);
  portENTER_CRITICAL(&mux);
  ui.sel = sel; ui.n = appN + 1; ui.onBoard = onBoard(sel);
  portEXIT_CRITICAL(&mux);
  setUi(lf::S_MENU);
}
static void loadList() {
  static LaunchApp got[APPS_MAX];
  char keep[25];
  strlcpy(keep, appN && !isWifi(sel) ? apps[sel].id : launcherAppId(), sizeof(keep));
  bool wasWifi = appN && isWifi(sel);
  int n = launcherApps(got, APPS_MAX);
  if (n > 0) { memcpy(apps, got, sizeof(got)); appN = n; listed = true; }
  else if (!listed) {                              // offline: what is on the board
    appN = launcherAppId()[0] ? 1 : 0;
    strlcpy(apps[0].id, launcherAppId(), sizeof(apps[0].id));
    strlcpy(apps[0].name, launcherAppName(), sizeof(apps[0].name));
    strlcpy(apps[0].build, launcherAppBuild(), sizeof(apps[0].build));
    strlcpy(apps[0].icon, launcherAppIcon(), sizeof(apps[0].icon));
  }
  sel = wasWifi ? appN : 0;
  for (int i = 0; i < appN; i++) if (!strcmp(apps[i].id, keep)) sel = i;
}
static void menuScreen(bool crashed, int left, float go) {
  bool w = isWifi(sel);
  portENTER_CRITICAL(&mux);
  os.what = crashed ? O_CRASHED : O_MENU;
  strlcpy(os.word, w ? "WIFI" : apps[sel].name, sizeof(os.word));
  os.sel = sel; os.n = appN + 1; os.left = left; os.go = go; os.isWifi = w;
  os.here = !w && onBoard(sel) && !strcmp(apps[sel].build, launcherAppBuild());
  portEXIT_CRITICAL(&mux);
}
static void menu(bool crashed) {
  loadList();
  bool armed = false;                              // somebody chose: what is shown opens by itself
  if (!online() && !crashed) { sel = appN; armed = true; }   // no WiFi: that is what there is to do here
  show(0);
  uint32_t touched = millis(), checkAt = millis() + 5000, listAt = millis() + (listed ? 300000 : 8000);
  for (;;) {
    uint32_t now = millis();
    uint8_t k = key(60);
    if (!k && armed && now - touched > (uint32_t)OPEN_MS) k = K_OK;
    if (k) armed = k == K_NEXT;
    if (k) { touched = now; crashed = false; }
    int n = appN + 1;
    if (k == K_NEXT) { sel = (sel + 1) % n; show(1); }
    else if (k == K_OK && isWifi(sel)) { setupWifi(); loadList(); show(0); touched = millis(); continue; }
    if (k == K_OK && !isWifi(sel)) {
      launcherForgive();
      if (onBoard(sel) && !strcmp(apps[sel].build, launcherAppBuild())) start();
      else if (launcherInstall(apps[sel])) start();
      else { say(O_FAIL); setUi(lf::S_FAIL); delay(1800); }
      show(0); xQueueReset(keys); touched = millis();
      continue;
    }
    if ((int32_t)(now - checkAt) >= 0 && !armed) {   // (not while somebody is choosing: it takes a moment) something sent from error.blue: at once
      if (launcherCheck(1500) == 1) start();
      checkAt = millis() + 20000;
      if (!listed && online()) listAt = millis();
      if (ui.what != lf::S_MENU) show(0);
    }
    if ((int32_t)(now - listAt) >= 0 && !armed) { bool had = listed; loadList(); listAt = millis() + (listed ? 300000 : 20000); if (!had && listed) show(0); }
    if (now - touched > MENU_MS && launcherAppId()[0]) { launcherForgive(); start(); show(0); touched = millis(); }
    now = millis();
    uint32_t idle = now - touched;
    menuScreen(crashed, launcherAppId()[0] && idle > MENU_MS - 20000 && idle < MENU_MS ? (int)((MENU_MS - idle) / 1000) + 1 : 0, armed ? fminf(1.f, idle / (float)OPEN_MS + 0.01f) : 0.f);
  }
}

void setup() {
  Panel::begin();
  pinMode(BTN, INPUT_PULLUP);
  keys = xQueueCreate(8, 1);
  ui.what = lf::S_BOOT;
  strcpy(ui.icon, lf::ICON_NONE);
  btnMine = false;                                 // PHONE SETUP may run inside launcherBegin
  xTaskCreate(uiTask, "ui", 4096, nullptr, 2, nullptr);
  int why = launcherBegin(paint);
  btnMine = true;
  if (launcherAppIcon()[0]) setIcon(launcherAppIcon(), 0);
  if (why == L_START) start();
  if (why == L_CHECK || why == L_UPDATE) {
    setUi(lf::S_CHECK);
    say(O_CHECK);
    int r = launcherCheck(why == L_UPDATE ? 20000 : 8000);
    uint8_t k = key(10);
    if (r != 1 && !k && !online()) {               // the saved WiFi isn't there: one tap = another one; else the app, without
      uint32_t t0 = millis();
      setUi(lf::S_SETUP);
      while (!k && millis() - t0 < 10000) { os.go = 1.f - (millis() - t0) / 10000.f; say(O_NOWIFI); k = key(50); }
      if (k) { setupWifi(); if (online() || WiFi.status() == WL_CONNECTED) { say(O_CHECK); launcherCheck(8000); } }
      k = 0;
    }
    if (r == 1 || !k) start();
  }
  if (why == L_MENU || why == L_CRASHED) {          // the saved WiFi first: only without it the menu opens on WIFI
    setUi(lf::S_CHECK);
    say(O_CHECK);
    if (launcherCheck(8000) == 1) start();
  }
  menu(why == L_CRASHED);
}
void loop() {}
