// C3APP: LAUNCHER | Stays on the board and runs one app at a time, sent from error.blue over WiFi.
// LAUNCHER for the ESP32-C3 board with the 0.42" OLED and the 16x16 LED panel (DIN GPIO3, ELEGOO remote GPIO4).
// It is put on the board once, over USB (error.blue/c3/flash), and stays in the first app slot. The app it runs is in the
// second: a new one replaces it. See README.md for how that works and how to make an app.
//
// At power on: the WiFi, a look at error.blue for something new, the app. No WiFi yet: PHONE SETUP by itself.
// The menu (hold BOOT 3 s in an app, or tap BOOT while this starts):
//   BOOT: tap = next, hold = OK      remote: < > or UP/DOWN = choose, PLAY = OK, 1-9 = that app, EQ = WIFI
// It goes on with the app by itself after a minute.
#include <ErrorLink.h>
#include <C3Panel.h>
#include "launch_fx.h"

using namespace ErrorLink;

#define APPS_MAX 14
#define BTN 9
static LaunchApp apps[APPS_MAX + 1];              // the list, then WIFI
static int appN = 0, sel = 0;
static bool listed = false;                       // the list came from error.blue

// ------------------------------------------------------------------ the panel and the buttons, in their own task
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static lf::State ui = {};
static uint32_t uiAt = 0;
static QueueHandle_t keys;
enum { K_NEXT = 1, K_PREV, K_OK, K_WIFI, K_MENU, K_NUM = 100 };
static volatile bool btnMine = true;              // PHONE SETUP reads BOOT itself

static void setUi(uint8_t what) {
  portENTER_CRITICAL(&mux);
  if (ui.what != what) uiAt = millis();
  ui.what = what;
  portEXIT_CRITICAL(&mux);
}
static void setIcon(const char* ic, int dir) {
  portENTER_CRITICAL(&mux);
  memcpy(ui.prev, ui.icon, sizeof(ui.icon));
  strlcpy(ui.icon, ic, sizeof(ui.icon));
  ui.dir = dir; ui.slide = dir ? 1.f : 0.f;
  portEXIT_CRITICAL(&mux);
}
static void paint(const char* what, const char*, int pct) {
  if (pct == 0 && !strcmp(what, "INSTALL")) setIcon(launcherAppIcon(), 0);
  if (pct >= 0) ui.pct = pct;
  setUi(!strcmp(what, "INSTALL") ? lf::S_INSTALL : !strcmp(what, "SETUP") ? lf::S_SETUP : !strcmp(what, "JOIN") ? lf::S_JOIN :
        !strcmp(what, "WIFIOK") ? lf::S_OK : lf::S_FAIL);
}
static void push(uint8_t k) { xQueueSend(keys, &k, 0); }
static void uiTask(void*) {
  static lf::Img img;
  static lf::State s;
  bool was = false, held = false;
  uint32_t downAt = 0, last = millis();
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
    if (down && !was) { downAt = now; held = false; }
    if (down && !held && now - downAt > 700) { held = true; push(K_OK); }
    if (!down && was && !held && now - downAt > 30) push(K_NEXT);
    was = down;
    bool rep;
    int c = IrRemote::poll(&rep);
    if (c >= 0 && !rep) {
      static const uint8_t NUM[9] = { IrRemote::K1, IrRemote::K2, IrRemote::K3, IrRemote::K4, IrRemote::K5, IrRemote::K6,
                                      IrRemote::K7, IrRemote::K8, IrRemote::K9 };
      if (c == IrRemote::NEXT || c == IrRemote::UP) push(K_NEXT);
      else if (c == IrRemote::PREV || c == IrRemote::DOWN) push(K_PREV);
      else if (c == IrRemote::PLAY) push(K_OK);
      else if (c == IrRemote::EQ) push(K_WIFI);
      else if (c == IrRemote::FUNC) push(K_MENU);
      else for (int i = 0; i < 9; i++) if (NUM[i] == c) push(K_NUM + i);
    }
    vTaskDelay(pdMS_TO_TICKS(25));
  }
}
static uint8_t key(uint32_t ms) { uint8_t k = 0; xQueueReceive(keys, &k, pdMS_TO_TICKS(ms)); return k; }

// ------------------------------------------------------------------ the app in the slot
static String ownIcon() { return String(launcherAppIcon()); }
static void start() {
  if (!launcherAppId()[0]) return;
  screen("LAUNCHER", "STARTING", launcherAppName());
  setIcon(ownIcon().c_str(), 0);
  setUi(lf::S_START);
  delay(520);
  launcherStart();                                 // comes back only when the slot is broken
  screen("LAUNCHER", "COULD NOT START", launcherAppName());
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
static void menuScreen(const char* note) {
  char l[24], st[24];
  if (isWifi(sel)) { screen("LAUNCHER", "WIFI", "NETWORK+PASSWORD", online() ? ip() : "NOT CONNECTED", "HOLD BOOT = SET"); return; }
  snprintf(l, sizeof(l), "%d/%d %s", sel + 1, appN, onBoard(sel) ? "ON BOARD" : "");
  bool same = onBoard(sel) && !strcmp(apps[sel].build, launcherAppBuild());
  strlcpy(st, note[0] ? note : online() ? "READY FOR CODE" : "NO WIFI", sizeof(st));
  screen("LAUNCHER", apps[sel].name, l, st, same ? "HOLD BOOT=START" : "HOLD BOOT=GET");
}
static void menu(const char* why) {
  char note[24];
  strlcpy(note, why, sizeof(note));
  loadList();
  show(0);
  uint32_t touched = millis(), checkAt = millis() + 5000, listAt = millis() + (listed ? 300000 : 8000), drawAt = 0;
  for (;;) {
    uint32_t now = millis();
    uint8_t k = key(60);
    if (k) { touched = now; drawAt = 0; note[0] = 0; }
    int n = appN + 1;
    if (k == K_NEXT) { sel = (sel + 1) % n; show(1); }
    else if (k == K_PREV) { sel = (sel + n - 1) % n; show(-1); }
    else if (k >= K_NUM && k - K_NUM < appN) { int to = k - K_NUM, d = to >= sel ? 1 : -1; sel = to; show(d); }
    else if (k == K_WIFI || (k == K_OK && isWifi(sel))) { setupWifi(); loadList(); show(0); touched = millis(); continue; }
    if ((k == K_OK || k >= K_NUM) && !isWifi(sel) && (k == K_OK || k - K_NUM < appN)) {
      launcherForgive();
      if (onBoard(sel) && !strcmp(apps[sel].build, launcherAppBuild())) start();
      else if (launcherInstall(apps[sel])) start();
      else strlcpy(note, "NOT INSTALLED", sizeof(note));
      show(0); xQueueReset(keys); touched = millis(); drawAt = 0;
      continue;
    }
    if ((int32_t)(now - checkAt) >= 0) {           // something sent from error.blue: at once
      if (launcherCheck(1500) == 1) start();
      checkAt = millis() + 20000;
      drawAt = 0;
      if (!listed && online()) listAt = millis();
      if (ui.what != lf::S_MENU) show(0);
    }
    if ((int32_t)(now - listAt) >= 0) { bool had = listed; loadList(); listAt = millis() + (listed ? 300000 : 20000); if (!had && listed) show(0); }
    if (now - touched > 60000 && launcherAppId()[0]) { launcherForgive(); start(); show(0); touched = millis(); }
    if (!drawAt || now - drawAt > 1000) { drawAt = now ? now : 1; menuScreen(note); }
  }
}

void setup() {
  Panel::begin();
  uint8_t pin = 4;
  { Preferences p; if (p.begin("c3matrix", true)) { pin = p.getUChar("irpin", 4); p.end(); } }
  IrRemote::begin(pin);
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
    screen("LAUNCHER", launcherAppId()[0] ? launcherAppName() : "NO APP YET", "LOOKING FOR", "NEW CODE...", "BOOT = MENU");
    int r = launcherCheck(why == L_UPDATE ? 20000 : 8000);
    if (r == 1 || !key(10)) start();
  }
  menu(why == L_CRASHED ? "THE APP CRASHED" : "");
}
void loop() {}
