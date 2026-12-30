// MATRIX 1.9: NOTIFY MATRIX, ALARM MATRIX and MUSIC MATRIX in one app, set from its web app over USB.
// ESP32-C3 0.42" OLED board + 16x16 WS2812B panel (DIN on GPIO3). Install it in Chrome at error.blue/c3/flash (MATRIX).
//
//  - Bluetooth: pair it once with the iPhone (Settings > Bluetooth > MATRIX > Pair, then Allow notifications). One link
//    brings the notifications (ANCS: ble.cpp, inbox.cpp) and what plays (AMS: music.h), and the phone's clock.
//  - What the panel shows, first what matters most:
//      ALARM    the iPhone's alarm rings: bright orange (or as set), stays lit a while, fades; the SUNRISE before
//               your alarm; the night light (alarm.h, alarm_fx.h)
//      NOTIFY   each new notification as 3D word art, calls until answered, messages typed on the web app
//               (notify.h, notify_art.h)
//      the LOOK AUTO: the MUSIC (31 scenes on the beat: music.h) while the iPhone plays, else the IN BETWEEN look:
//               FIRE (fire.h, with its burn timer, fed by notifications if wanted), CLOCK, DIM CLOCK, BADGE (how
//               many new), STARS, GLOW or DARK. Or one of them all the time.
//  - No WiFi (1.0-1.2 had it): Bluetooth brings the iPhone, the web app (error.blue/c3/flash, MATRIX; or
//    error.blue/c3/matrix) sets everything over the USB cable: "@@<id> /path?k=v" -> "@@<id> {json}": /hi /s /f,
//    DEVICE /ds /dset /dcmd, MUSIC /ms /mc /mt /mset, NOTIFY /ns /nset /ncmd /fire /napps /nmute, ALARM /as /aset /acmd
//    /aapps /awake, REMOTE /ir /irmap /irlay /irset /irs /irsleep.
//  - A remote control (ir.h): an IR receiver on GPIO 4 (3V3, GND). The ELEGOO kit remote's buttons by name, any other
//    remote's by code; each button has a press, a hold and a double press, and what they do depends on the mode (what
//    shows: music, fire, clock... a notification, the alarm, standby), set in the web app (Device > Remote).
//  - BOOT: click = stop the alarm / the notification, else the next look; double-click = night light; triple-click =
//    the last notification again; four clicks = turn the picture 90 degrees; hold 2 s = standby (LEDs off) on / off;
//    hold 6 s = the launcher, when it runs from there.
//  - The OLED: what shows, the notification as text, the song, the fire's time left, the clock, the links.
// Libraries: FastLED, U8g2, NimBLE-Arduino 2.x. Partition scheme: Minimal SPIFFS (as the installer).
#include <Arduino.h>
#include <FastLED.h>
#include <U8g2lib.h>
#include <Preferences.h>
#include <NimBLEDevice.h>
#include <stddef.h>
#include "notify_art.h"
#include "fire.h"
#include "alarm_fx.h"
#include "ble.h"
#include "inbox.h"
#include <LinkSlot.h>                // as an app of the LAUNCHER (esp32/C3Launcher): any restart goes back to it
#include "matrix_kit.h"              // after the libraries and the na / fs / am headers: its W / H would clash
#include "music.h"
#include "dev.h"

#define LED_PIN   3                  // the panel's DIN
#define BTN       9                  // BOOT, pressed = LOW
#define BLUE_LED  8                  // the board's blue LED, lit when LOW
#define FRAME_MS  33

CRGB leds[256];
uint8_t gammaLut[1024];
U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, /*SCL*/ 6, /*SDA*/ 5);
float fps = 0.f, noteAlpha = 0.f;
uint32_t frames = 0, fpsAt = 0, drawUs = 0, bootMs = 0, rotNoteUntil = 0, lookNoteUntil = 0, stbyNoteUntil = 0;

// ---------------------------------------------------------------- the look in effect
uint32_t musicLastPlay = 0;
uint8_t autoLook = LOOK_CLOCK;
bool musicPlaying() { musLockTake(); bool p = mus.link == 3 && mus.state == 1; musLockGive(); return p; }
uint8_t lookNow() { return dev.mode == LOOK_AUTO ? autoLook : dev.mode; }
bool fireShows() { return dev.mode == LOOK_FIRE || (dev.mode == LOOK_AUTO && dev.inb == LOOK_FIRE); }
void lookUpdate(uint32_t now) {
  if (musicPlaying()) musicLastPlay = now ? now : 1;
  autoLook = musicLastPlay && now - musicLastPlay < dev.mback * 1000u ? (uint8_t)LOOK_MUSIC : dev.inb;
}

#include "notify.h"
#include "alarm.h"
#include "ir.h"

// a new look picked: the fire lights when it becomes what shows (unless notifications light it)
void lookPicked() {
  if (fireShows() && !fs::burning() && !fs::set.feed) fireLight();
  musicLastPlay = 0;
}
void nextLook() {
  dev.mode = (uint8_t)((dev.mode + 1) % LOOK_N);
  lookPicked();
  devSaveSoon();
  lookNoteUntil = millis() + 1800;
}
void prevLook() {
  dev.mode = (uint8_t)((dev.mode + LOOK_N - 1) % LOOK_N);
  lookPicked();
  devSaveSoon();
  lookNoteUntil = millis() + 1800;
}

// ---------------------------------------------------------------- the picture
float img[16][16][3];                // this frame, 0..1 before gamma
uint8_t prevImg[16][16][3];          // the one before a change of what shows (it fades out), 0-255
uint8_t imgB = 0, prevB = 0;
int srcNow = -1;
uint32_t xfadeAt = 0;
const char *srcName = "";
uint8_t liveB = 0;
uint8_t livePx[768];                  // the picture as the panel shows it, for the web app (/f)

template <typename C> void takeImg(const C (&src)[16][16]) {
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) { img[y][x][0] = src[y][x].r; img[y][x][1] = src[y][x].g; img[y][x][2] = src[y][x].b; }
}
void black() { memset(img, 0, sizeof img); }
void drawCorners() {
  black();
  auto px = [](int x, int y, float r, float g, float b) { img[y][x][0] = r; img[y][x][1] = g; img[y][x][2] = b; };
  for (int d = 0; d < 4; d++) {
    int dx = d & 1, dy = d >> 1;
    px(dx, dy, 1, 0, 0); px(15 - dx, dy, 0, 1, 0); px(dx, 15 - dy, 0, 0, 1); px(15 - dx, 15 - dy, 1, 1, 1);
  }
  for (int y = 4; y <= 12; y++) { px(7, y, 1, 0.75f, 0); px(8, y, 1, 0.75f, 0); }
  for (int r = 0; r < 4; r++) for (int x = 7 - r; x <= 8 + r; x++) px(x, 3 + r, 1, 0.75f, 0);
}
uint8_t scaleB(float k) { float v = dev.bright * k; return (uint8_t)(v > 255.f ? 255.f : v < 0.f ? 0.f : v); }
// what shows: the picture in img and its brightness; returns which source it is (a change fades)
int drawFrame(uint32_t now, float t, float dt, uint8_t &B) {
  uint8_t ab;
  if ((int32_t)(cornersUntil - now) > 0) { drawCorners(); B = 60; srcName = "WIRING TEST"; return 1; }
  if (alarmFrame(now, t, ab)) { takeImg(am::img); B = ab; srcName = STATE_NAMES[aState]; return 2; }
  if (standby) { black(); B = 0; srcName = "STANDBY"; return 3; }
  if (na::active()) {
    na::frame(t, dt);
    takeImg(na::img);
    B = scaleB(playQuiet ? na::cfg.quietBright / 100.f : 1.f);
    srcName = na::play.phase == na::PH_CALL ? "CALL" : "NOTIFICATION";
    return 4;
  }
  uint8_t L = lookNow();
  float quiet = quietNow() ? na::cfg.quietBright / 100.f : 1.f;
  srcName = LOOK_NAMES[L];
  switch (L) {
    case LOOK_MUSIC: {
      musicDraw(t, dt, now);
      if (note.on) { note.x -= 22.f * dt; if (note.x + note.w < 0.f) note.on = false; }   // a name scrolling over it
      noteAlpha = clamp01(noteAlpha + (note.on ? dt : -dt) * 4.f);
      if (noteAlpha > 0.f) {
        float dim = 1.f - 0.45f * noteAlpha;
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) outBuf[y][x] = cmul(outBuf[y][x], dim);
        if (note.on) scrollDraw(note, note.x, 0, col(1.f, 1.f, 1.f), true, t, 0.f, -1);
      }
      takeImg(outBuf);
      B = scaleB(1.f);
      break;
    }
    case LOOK_FIRE:
      if (fs::burning()) { fs::fireDraw(t, dt, now); takeImg(fs::outBuf); } else black();
      B = scaleB(quiet);
      break;
    case LOOK_CLOCK: case LOOK_BADGE: case LOOK_STARS: {
      int32_t s = nowSec();
      na::cfg.idle = L == LOOK_CLOCK ? na::IDLE_CLOCK : L == LOOK_BADGE ? na::IDLE_BADGE : na::IDLE_STARS;
      na::cfg.h24 = dev.h24;
      na::idleFrame(t, dt, s >= 0 ? s / 3600 : -1, s >= 0 ? s / 60 % 60 : 0, s >= 0 ? s % 60 : 0, inbox::freshCount(), latestAccent);
      takeImg(na::img);
      float k = na::cfg.idleBright / 100.f;
      if (quiet < k) k = quiet;
      int link = ancs::link();
      if (link < 3 && !ancs::bonded()) {           // waiting for the phone: a blue dot breathes in the corner
        float b = (0.35f + 0.35f * sinf(t * 3.f)) / fmaxf(k, 0.15f);
        img[15][15][0] = 0.05f * b; img[15][15][1] = 0.25f * b; img[15][15][2] = b;
        if (k < 0.15f) k = 0.15f;
      }
      B = scaleB(k);
      break;
    }
    case LOOK_DIM: {
      int32_t d, s;
      bool known = localNow(d, s);
      am::cfg.h24 = dev.h24;
      am::clockFrame(known ? s / 3600 : -1, known ? s / 60 % 60 : 0, t);
      takeImg(am::img);
      B = am::cfg.idleBright;
      break;
    }
    case LOOK_GLOW: am::glowFrame(t); takeImg(am::img); B = (uint8_t)min(255, am::cfg.idleBright * 3); break;
    default: black(); B = 0; break;
  }
  return 10 + L;
}
void frame(uint32_t now) {
  static uint32_t last = millis();
  float dt = (now - last) / 1000.f;
  if (dt > 0.1f) dt = 0.1f;
  last = now;
  float t = now / 1000.f;
  uint32_t t0 = micros();
  netLockTake(); memcpy(&cfg, &apps, sizeof(cfg)); netLockGive();
  musicAuto(APP_MUSIC, now);                       // the randomizer's new song / every few bars
  fs::waitingNotes = inbox::freshCount();          // new ones still on the phone: they keep embers / a small fire
  fs::burnUpdate(now);                             // the burn timer runs on whatever shows
  uint8_t B = 0;
  int src = drawFrame(now, t, dt, B);
  if (src != srcNow) {                             // what shows changed: the last picture fades out
    if (srcNow >= 0 && dev.fade && src != 1 && srcNow != 1) xfadeAt = now;   // prevImg / prevB: the last frame
    srcNow = src;
  }
  float xf = dev.fade && xfadeAt ? (now - xfadeAt) / 600.f : 1.f;
  if (xf < 1.f) {                                  // mix in light: old * its brightness, new * its brightness
    float a = 1.f - xf, oB = prevB, nB = B, mB = fmaxf(oB, nB);
    if (mB > 0.f)
      for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) for (int c = 0; c < 3; c++)
        img[y][x][c] = (prevImg[y][x][c] * (1.f / 255.f) * oB * a + clamp01(img[y][x][c]) * nB * (1.f - a)) / mB;
    B = (uint8_t)mB;
  } else {
    xfadeAt = 0;
    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) for (int c = 0; c < 3; c++)   // kept for the next change
      prevImg[y][x][c] = (uint8_t)(clamp01(img[y][x][c]) * 255.f + 0.5f);
    prevB = B;
  }
  if ((int32_t)(irFlashUntil - now) > 0 && B) {   // a remote's press: a dot in the top right corner, the mode's colour
    static const uint8_t MC[M_N][3] = { {255,196,107}, {217,155,255}, {255,154,77}, {255,196,107}, {216,162,92}, {115,240,196},
                                        {169,192,255}, {255,180,200}, {154,146,166}, {118,205,255}, {255,125,144}, {184,176,196} };
    const uint8_t *c = MC[irLastMode < M_N ? irLastMode : 0];
    img[0][15][0] = c[0] / 255.f; img[0][15][1] = c[1] / 255.f; img[0][15][2] = c[2] / 255.f;
    if (B < 24) B = 24;
  }
  float of, orr, og, ob;
  if (B && osdBar(now, of, orr, og, ob)) {          // a level bar on the bottom row: brightness, volume, fire, sleep
    int lit = (int)lroundf(of * 16.f);
    for (int x = 0; x < 16; x++) {
      float k = x < lit ? 1.f : 0.06f;
      img[15][x][0] = orr * k; img[15][x][1] = og * k; img[15][x][2] = ob * k;
    }
    if (B < 30) B = 30;
  }
  B = (uint8_t)(B * sleepDim(now));                 // the sleep timer's last minute
  drawUs = (drawUs * 7 + (micros() - t0)) / 8;
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 16; x++) {
      uint8_t r = gammaLut[(int)(clamp01(img[y][x][0]) * 1023.f)], g = gammaLut[(int)(clamp01(img[y][x][1]) * 1023.f)],
              b = gammaLut[(int)(clamp01(img[y][x][2]) * 1023.f)];
      leds[xyMap[y][x]] = CRGB(r, g, b);
      uint8_t *p = livePx + (y * 16 + x) * 3;
      p[0] = (uint8_t)(clamp01(img[y][x][0]) * 255.f); p[1] = (uint8_t)(clamp01(img[y][x][1]) * 255.f); p[2] = (uint8_t)(clamp01(img[y][x][2]) * 255.f);
    }
  float fade = now - bootMs >= 1000 ? 1.f : (now - bootMs) / 1000.f;   // fade in after a start: no surge
  liveB = (uint8_t)(B * fade);
  FastLED.setBrightness(liveB);
  FastLED.show();
  frames++;
  if (now - fpsAt >= 1000) { fps = frames * 1000.f / (now - fpsAt); frames = 0; fpsAt = now; }
}

// ---------------------------------------------------------------- BOOT
// click = stop the alarm / the notification, else the next look; double = night light; triple = the last notification
// again; four = turn 90 degrees; hold 2 s = standby
void button(uint32_t now) {
  static bool was = false, held = false;
  static uint32_t downAt = 0, upAt = 0;
  static uint8_t clicks = 0;
  bool down = digitalRead(BTN) == LOW;
  if (down && !was) { downAt = now; held = false; }
  if (down && !held && now - downAt > 2000) { held = true; clicks = 0; standby = !standby; stbyNoteUntil = now + 2000; }
  if (held && !down && was && now - downAt > 6000 && LinkSlot::hosted()) {   // held 6 s: the LAUNCHER
    if (saveDevAt) devSaveNow();
    LinkSlot::home();
  }
  if (!down && was && !held && now - downAt > 30 && now - downAt < 700) { clicks++; upAt = now; }
  was = down;
  if (clicks && !down && now - upAt > 350) {
    if (clicks == 1) {
      if (alarmLit()) alarmStop();
      else if (aState == S_NIGHT) nightLight(false);
      else if (na::active()) { if (na::play.phase == na::PH_CALL && callUid) ancs::act(callUid, false); na::stop(); }
      else if (standby) { standby = false; stbyNoteUntil = now + 2000; }
      else nextLook();
    } else if (clicks == 2) nightLight(aState != S_NIGHT);
    else if (clicks == 3) { if (haveLast) { na::stop(); playQuiet = false; na::start(nLast); } }
    else { dev.rot = (dev.rot + 1) & 3; rebuildMap(); devSaveSoon(); rotNoteUntil = now + 1500; }
    clicks = 0;
  }
}

// ---------------------------------------------------------------- the OLED (72 x 40)
bool usbLinked() { return reqAt && millis() - reqAt < 4000; }
void oledBig(const char *s, int y) { oled.setFont(u8g2_font_7x13B_tf); oled.drawStr(0, y, s); oled.setFont(u8g2_font_4x6_t_cyrillic); }
// UTF-8 text in up to n lines of 18 letters (Latin and Cyrillic; anything else is left out)
void oledLines(const char *s, int y, int n) {
  char line[64];
  for (int l = 0; l < n && *s; l++) {
    int bytes = 0, chars = 0, lastSp = -1;
    while (s[bytes] && chars < 18) {
      uint8_t c = (uint8_t)s[bytes];
      int k = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
      if (c == ' ') lastSp = bytes;
      bytes += k; chars++;
    }
    if (s[bytes] && lastSp > 0) bytes = lastSp + 1;
    int o = 0;
    for (int i = 0; i < bytes && o < 62;) {
      uint8_t c = (uint8_t)s[i];
      int k = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
      if (k <= 2 && (uint8_t)c >= 0x20) { memcpy(line + o, s + i, k); o += k; }
      i += k;
    }
    line[o] = 0;
    oled.drawUTF8(0, y + l * 7, line);
    s += bytes;
  }
}
void drawOled(uint32_t now) {
  char l[48];
  oled.clearBuffer();
  oled.setFont(u8g2_font_4x6_t_cyrillic);
  oled.drawBox(0, 0, 72, 7);
  oled.setDrawColor(0);
  oled.drawStr(1, 6, "MATRIX");
  const char *top = srcName;
  oled.drawUTF8(71 - oled.getUTF8Width(top), 6, top);
  oled.setDrawColor(1);
  int link = ancs::link();
  if ((int32_t)(cornersUntil - now) > 0) { snprintf(l, sizeof l, "WIRING %d", dev.orient); oledBig(l, 22); }
  else if ((int32_t)(rotNoteUntil - now) > 0) { snprintf(l, sizeof l, "TURN %d", dev.rot * 90); oledBig(l, 22); }
  else if ((int32_t)(lookNoteUntil - now) > 0) { oled.drawStr(0, 14, "LOOK:"); oledBig(LOOK_NAMES[dev.mode], 28); }
  else if ((int32_t)(stbyNoteUntil - now) > 0) oledBig(standby ? "STANDBY" : "ON", 24);
  else if ((int32_t)(irNoteUntil - now) > 0) {      // a remote's button: which, and what it did
    oled.drawStr(0, 14, irNoteHead());
    oledBig(irLastName, 28);
    irNoteLine(l, sizeof l);
    oled.drawStr(0, 36, l);
  }
  else if (learnI >= 0) {                            // teaching another remote
    oled.drawStr(0, 14, "TEACH: ON THE OTHER");
    oled.drawStr(0, 21, "REMOTE, PRESS:");
    oledBig(irMap[learnI].n, 34);
  }
  else if ((int32_t)(helpUntil - now) > 0) {        // what each button does here, 4 lines a page
    static char hl[IR_BINDS][20];
    int n = irHelp(helpMode, hl, IR_BINDS), pages = (n + 3) / 4, pg = pages ? (now - helpAt) / 3000 % pages : 0;
    snprintf(l, sizeof l, "%s %d/%d", helpMode ? MODE_NAMES[helpMode] : "EVERY MODE", pg + 1, pages ? pages : 1);
    oled.drawStr(0, 14, l);
    for (int k = 0; k < 4 && pg * 4 + k < n; k++) oled.drawStr(0, 21 + k * 6, hl[pg * 4 + k]);
  }
  else if (alarmActive()) {
    oledBig(aState == S_NIGHT ? "NIGHT" : aState == S_SUNRISE ? "SUNRISE" : "ALARM", 22);
    oledLines(aState == S_NIGHT ? "BOOT: OFF" : alarmLabel, 29, 1);
  } else if (na::active() || (int32_t)(oledNoteUntil - now) > 0) {
    const na::NoteIn &n = na::active() ? na::play.note : oledNote;
    oledLines(n.app, 14, 1);
    oledLines(n.title, 21, 1);
    oledLines(n.msg, 28, 2);
  } else if (link < 3 && !ancs::bonded()) {
    oled.drawStr(0, 14, "PAIR THE iPHONE:");
    oled.drawStr(0, 21, "SETTINGS >");
    oled.drawStr(0, 28, "BLUETOOTH >");
    oledLines(btName, 35, 1);
    oled.sendBuffer();
    return;
  } else {
    uint8_t L = lookNow();
    if (L == LOOK_MUSIC) {
      static char title[64], artist[48];
      float pos, dur;
      musLockTake(); pos = musPosAt(mus, now); dur = mus.duration; strlcpy(title, mus.title, sizeof title); strlcpy(artist, mus.artist, sizeof artist); musLockGive();
      int tw = oled.getUTF8Width(title);
      int tx = tw > 72 ? -(int)((now / 60) % (tw + 24)) : 0;
      oled.drawUTF8(tx, 14, title[0] ? title : "(NO SONG)");
      if (tw > 72) oled.drawUTF8(tx + tw + 24, 14, title);
      oledLines(artist, 21, 1);
      uint8_t sc = mv.scene;
      oled.drawStr(0, 28, sc == SC_GEN || sc == 254 ? musGenName : sc < SC_N ? SCENE_NAMES[sc] : "AUTO");
      if (dur > 0.f) { oled.drawFrame(0, 31, 72, 3); oled.drawBox(1, 32, (int)(70.f * fminf(pos / dur, 1.f)), 1); }
    } else if (L == LOOK_FIRE) {
      oled.drawStr(0, 14, fs::BURN_NAMES[fs::burn.state]);
      uint32_t left = fs::leftMs(now) / 1000;
      if (fs::burning() && fs::burn.lenMs) { snprintf(l, sizeof l, "%lu:%02lu", (unsigned long)(left / 60), (unsigned long)(left % 60)); oledBig(l, 29); }
      else oled.drawStr(0, 24, fs::burning() ? "ENDLESS" : "BOOT: NEXT LOOK");
    } else {
      int32_t d, s;
      if (localNow(d, s)) {
        int hh = s / 3600, mm = s / 60 % 60;
        if (!dev.h24) hh = hh % 12 == 0 ? 12 : hh % 12;
        snprintf(l, sizeof l, "%d:%02d", hh, mm);
        oledBig(l, 24);
        snprintf(l, sizeof l, "%s  %d NEW", am::DAY_NAMES[am::weekdayOf(d)], inbox::freshCount());
        oled.drawStr(0, 31, l);
      } else oled.drawStr(0, 20, "TIME: FROM THE iPHONE");
    }
  }
  // the links, at the bottom: Bluetooth, music, USB
  int x = 0;
  auto tag = [&](const char *s, bool on) { if (!on) return; oled.drawStr(x, 40, s); x += oled.getStrWidth(s) + 4; };
  tag(link == 3 ? "BT" : link >= 1 ? "bt.." : "", link >= 1);
  tag("AMS", ancs::musicLinked());
  tag("USB", usbLinked());
  if (standby) tag("STBY", true);
  if (sleepAt) { snprintf(l, sizeof l, "Z%lum", (unsigned long)((sleepLeft(now) + 59999) / 60000)); tag(l, true); }
  oled.sendBuffer();
}

// ---------------------------------------------------------------- DEVICE and the whole picture, for the web app
void webHello() {
  String o = "{\"matrix\":1,\"fw\":\"" FW_VERSION "\",\"name\":";
  jstr(o, btName);
  o += '}';
  webJson(o);
}
// /s: everything the web app's first screen shows
void webStatus() {
  uint32_t now = millis();
  static char title[100], artist[64];
  musLockTake();
  uint8_t st = mus.state, ml = mus.link;
  float bpm = musBpmKnown(mus), pos = musPosAt(mus, now), dur = mus.duration, vol = mus.volume;
  strlcpy(title, mus.title, sizeof title); strlcpy(artist, mus.artist, sizeof artist);
  musLockGive();
  String o = "{\"fw\":\"" FW_VERSION "\",\"name\":";
  jstr(o, btName);
  o += ",\"mode\":"; o += dev.mode; o += ",\"inb\":"; o += dev.inb; o += ",\"look\":"; o += lookNow();
  o += ",\"shows\":"; jstr(o, srcName);
  o += ",\"stby\":"; o += standby ? 1 : 0; o += ",\"bright\":"; o += dev.bright;
  o += ",\"bt\":"; o += ancs::link(); o += ",\"bonded\":"; o += ancs::bonded() ? 1 : 0;
  o += ",\"phone\":"; jstr(o, ancs::phoneName()); o += ",\"bat\":"; o += ancs::phoneBattery();
  int32_t d, s;
  char tb[24] = "";
  if (localNow(d, s)) snprintf(tb, sizeof tb, "%s %02d:%02d", am::DAY_NAMES[am::weekdayOf(d)], (int)(s / 3600), (int)(s / 60 % 60));
  o += ",\"time\":\""; o += tb;
  o += "\",\"mu\":{\"link\":"; o += ml; o += ",\"ams\":"; o += ancs::musicLinked() ? 1 : 0;
  o += ",\"st\":"; o += st; o += ",\"t\":"; jstr(o, title); o += ",\"a\":"; jstr(o, artist);
  o += ",\"bpm\":"; o += (int)lroundf(bpm > 0.f ? bpm : bpmDef); o += ",\"src\":"; o += bpm > 0.f ? mus.bpmSrc : 0;
  o += ",\"pos\":"; o += (int)pos; o += ",\"dur\":"; o += (int)dur; o += ",\"vol\":"; o += (int)(vol * 100);
  netLockTake(); uint8_t scene = apps.scene, mpal = apps.mpal; netLockGive();
  o += ",\"scene\":"; o += scene; o += ",\"mpal\":"; o += mpal;
  o += ",\"now\":"; o += lookNow() == LOOK_MUSIC && srcNow == 10 + LOOK_MUSIC ? (int)mv.scene : -1;
  o += ",\"gen\":"; jstr(o, musGenName);
  o += "},\"no\":{\"n\":"; o += inbox::count(); o += ",\"fresh\":"; o += inbox::freshCount(); o += ",\"dnd\":"; o += dnd ? 1 : 0;
  o += ",\"last\":";
  if (haveLast) { o += "{\"app\":"; jstr(o, nLast.app); o += ",\"who\":"; jstr(o, nLast.title); o += ",\"msg\":"; jstr(o, nLast.msg); o += '}'; }
  else o += "null";
  o += "},\"fi\":{\"st\":\""; o += fs::BURN_NAMES[fs::burn.state]; o += "\",\"left\":"; o += fs::leftMs(now) / 1000;
  o += ",\"len\":"; o += fs::burn.lenMs / 1000; o += ",\"on\":"; o += fs::burning() ? 1 : 0;
  o += "},\"al\":{\"st\":\""; o += STATE_NAMES[aState]; o += "\",\"label\":"; jstr(o, alarmLabel);
  int wd, m;
  char nx[24] = "";
  if (nextTarget(wd, m)) snprintf(nx, sizeof nx, "%s %02d:%02d", am::DAY_NAMES[wd], m / 60, m % 60);
  o += ",\"next\":\""; o += nx; o += "\"}";
  o += ",\"heap\":"; o += ESP.getFreeHeap(); o += ",\"minheap\":"; o += minHeap; o += ",\"fps\":"; o += (int)lroundf(fps);
  o += ",\"draw\":"; o += (int)(drawUs / 1000); o += ",\"up\":"; o += now / 1000; o += ",\"usb\":"; o += viaUsb ? 1 : 0;
  o += '}';
  webJson(o);
}
// /f: the picture as the panel shows it now (256 pixels, row by row, hex) and its brightness
void webFrame() {
  static const char HX[] = "0123456789abcdef";
  String o;
  o.reserve(1600);
  o = "{\"b\":"; o += liveB; o += ",\"s\":"; jstr(o, srcName); o += ",\"f\":\"";
  char row[97];
  for (int y = 0; y < 16; y++) {
    const uint8_t *p = livePx + y * 48;
    for (int i = 0; i < 48; i++) { row[i * 2] = HX[p[i] >> 4]; row[i * 2 + 1] = HX[p[i] & 15]; }
    row[96] = 0;
    o += row;
  }
  o += "\"}";
  webJson(o);
}
String dJson() {
  String o = "{";
  o += "\"mode\":" + String(dev.mode) + ",\"inb\":" + String(dev.inb) + ",\"mback\":" + String(dev.mback);
  o += ",\"bright\":" + String(dev.bright) + ",\"maxma\":" + String(dev.maxMa) + ",\"rot\":" + String(dev.rot);
  o += ",\"orient\":" + String(dev.orient) + ",\"oled\":" + String(dev.oled) + ",\"oflip\":" + String(dev.oflip);
  o += ",\"h24\":" + String(dev.h24) + ",\"led\":" + String(dev.led) + ",\"nmusic\":" + String(dev.nmusic);
  o += ",\"bpm\":" + String(dev.bpm) + ",\"fade\":" + String(dev.fade);
  o += ",\"stby\":" + String(standby ? 1 : 0) + ",\"corners\":" + String((int32_t)(cornersUntil - millis()) > 0 ? 1 : 0);
  o += ",\"tz\":" + String(tzOff) + ",\"tzph\":" + String(tzFromPhone ? 1 : 0);
  o += ",\"bt\":"; jstr(o, btName); o += ",\"addr\":"; jstr(o, ancs::address());
  o += ",\"looks\":["; for (int i = 0; i < LOOK_N; i++) { if (i) o += ','; o += '"'; o += LOOK_NAMES[i]; o += '"'; }
  o += "]}";
  return o;
}
void webDev() { webJson(dJson()); }
void devApply() {
  rebuildMap();
  bpmDef = dev.bpm;
  FastLED.setMaxPowerInVoltsAndMilliamps(5, dev.maxMa);
  oled.setPowerSave(dev.oled ? 0 : 1);
  oled.setDisplayRotation(dev.oflip ? U8G2_R2 : U8G2_R0);
}
// /dset?mode=&inb=&mback=&bright=&maxma=&rot=&orient=&oled=&oflip=&h24=&led=&nmusic=&bpm=&fade=&stby=&corners=&btname=&tzo=
void webDevSet() {
  uint8_t was = dev.mode, inbWas = dev.inb, orWas = dev.orient;
  struct K { const char *k; uint8_t *v; int lo, hi; } K8[] = {
    {"mode", &dev.mode, 0, LOOK_N - 1}, {"inb", &dev.inb, LOOK_FIRE, LOOK_N - 1}, {"mback", &dev.mback, 3, 120},
    {"bright", &dev.bright, 10, 255}, {"rot", &dev.rot, 0, 3}, {"orient", &dev.orient, 0, 7}, {"oled", &dev.oled, 0, 1},
    {"oflip", &dev.oflip, 0, 1}, {"h24", &dev.h24, 0, 1}, {"led", &dev.led, 0, 1}, {"nmusic", &dev.nmusic, 0, 1},
    {"bpm", &dev.bpm, 60, 200}, {"fade", &dev.fade, 0, 1} };
  for (auto &k : K8) if (reqHas(k.k)) *k.v = (uint8_t)argInt(k.k, k.lo, k.hi, *k.v);
  if (reqHas("maxma")) dev.maxMa = (uint16_t)argInt("maxma", 300, 3000, dev.maxMa);
  if (dev.orient != orWas) cornersUntil = millis() + 20000;
  if (reqHas("corners")) cornersUntil = argInt("corners", 0, 1, 0) ? millis() + 20000 : 0;
  if (reqHas("stby")) standby = argInt("stby", 0, 1, 0);
  if (reqHas("tzo") && viaUsb && !tzFromPhone) { tzOff = (int16_t)argInt("tzo", -720, 840, tzOff); tzSave(); }
  if (reqHas("btname")) {
    String n = reqArg("btname");
    n.trim();
    for (unsigned i = 0; i < n.length(); i++) if ((uint8_t)n[i] < 0x20 || n[i] == '"') n[i] = ' ';
    if (n.length() > 0 && n.length() < sizeof(btName) && n != btName) {
      strlcpy(btName, n.c_str(), sizeof btName);
      devSaveNow();
      restartAt = millis() + 1500;                 // Bluetooth takes the name when it starts
    }
  }
  if (dev.mode != was || (dev.mode == LOOK_AUTO && dev.inb != inbWas)) lookPicked();
  devApply();
  devSaveSoon();
  webDev();
}
// /dcmd?c=look|rotate|restart|forget|defaults
void webDevCmd() {
  String c = reqArg("c");
  if (c == "look") nextLook();
  else if (c == "rotate") { dev.rot = (dev.rot + 1) & 3; rebuildMap(); devSaveSoon(); rotNoteUntil = millis() + 1500; }
  else if (c == "restart") restartAt = millis() + 800;
  else if (c == "forget") ancs::forget();
  else if (c == "defaults") { uint8_t r = dev.rot, o = dev.orient; dev = DEV_DEFAULT; dev.rot = r; dev.orient = o; devApply(); devSaveNow(); }
  webDev();
}

// ---------------------------------------------------------------- the requests, over USB
struct Route { const char *path; void (*fn)(); };
const Route ROUTES[] = {
  {"/hi", webHello}, {"/s", webStatus}, {"/f", webFrame},
  {"/ds", webDev}, {"/dset", webDevSet}, {"/dcmd", webDevCmd},
  {"/ms", webMusicState}, {"/mc", webMusicCmd}, {"/mt", webMusicTempo}, {"/mset", webMusicSet},
  {"/ns", webNotify}, {"/nset", webNotifySet}, {"/ncmd", webNotifyCmd}, {"/fire", webFire}, {"/napps", webNotifyApps}, {"/nmute", webNotifyMute},
  {"/as", webAlarm}, {"/aset", webAlarmSet}, {"/acmd", webAlarmCmd}, {"/aapps", webAlarmApps}, {"/awake", webAlarmWake},
  {"/ir", webIr}, {"/irmap", webIrMap}, {"/irset", webIrSet}, {"/irs", webIrFeel}, {"/irlay", webIrLayRoute}, {"/irsleep", webSleep},
};
static int hexv(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
static String urlDec(const char *s, size_t n) {
  String o;
  for (size_t i = 0; i < n; i++) {
    if (s[i] == '+') o += ' ';
    else if (s[i] == '%' && i + 2 < n && hexv(s[i + 1]) >= 0 && hexv(s[i + 2]) >= 0) { o += (char)(hexv(s[i + 1]) * 16 + hexv(s[i + 2])); i += 2; }
    else o += s[i];
  }
  return o;
}
// "/path?k=v&k=v": parsed into req, then its handler (which answers with webJson)
void route(char *p) {
  char *q = strchr(p, '?');
  if (q) *q++ = 0;
  req.n = 0;
  while (q && *q && req.n < REQ_MAX) {
    char *amp = strchr(q, '&');
    size_t len = amp ? (size_t)(amp - q) : strlen(q);
    char *eq = (char *)memchr(q, '=', len);
    req.k[req.n] = eq ? urlDec(q, eq - q) : urlDec(q, len);
    req.v[req.n] = eq ? urlDec(eq + 1, len - (eq + 1 - q)) : String();
    req.n++;
    q = amp ? amp + 1 : nullptr;
  }
  for (const Route &r : ROUTES)
    if (!strcmp(p, r.path)) { r.fn(); return; }
  webJson("{\"err\":\"unknown\"}");
}
void usbLine(char *line) {
  if (line[0] != '@' || line[1] != '@') return;
  char *p = line + 2;
  reqId = strtoul(p, &p, 10);
  while (*p == ' ') p++;
  reqAt = millis();
  route(p);
}
void usbPoll() {
  static char buf[600];
  static size_t len = 0;
  int budget = 1024;
  while (Serial.available() > 0 && budget-- > 0) {
    int c = Serial.read();
    if (c == '\n') { buf[len] = 0; usbLine(buf); len = 0; }
    else if (c != '\r' && len < sizeof(buf) - 1) buf[len++] = (char)c;
  }
}
void eventsTake() {                                // the phone's notifications: the alarm's first, then NOTIFY's
  inbox::Event e;
  static Note n;
  while (inbox::takeEvent(e)) {
    if (e.type == 2) { alarmGone(e.uid); noteGone(e.uid); continue; }
    if (inbox::get(e.uid, n) && !alarmNote(n)) noteArrived(n);
  }
}

void setup() {
  Serial.setTxBufferSize(2048);                    // the web app's answers go out in one piece
  Serial.setRxBufferSize(512);
  Serial.begin(115200);
  Serial.setTxTimeoutMs(20);                       // no PC reading: don't hold up the picture
  pinMode(BTN, INPUT_PULLUP);
  pinMode(BLUE_LED, OUTPUT);
  digitalWrite(BLUE_LED, HIGH);
  netLock = xSemaphoreCreateMutex();
  rngState ^= esp_random();
  na::rng ^= esp_random();
  for (int i = 0; i < 1024; i++) gammaLut[i] = (uint8_t)(powf(i / 1023.f, 2.2f) * 255.f + 0.5f);
  devLoad();
  nLoad();
  aLoad();
  appsLoad();
  irLoad();                                        // the remote control's receiver
  memcpy(&cfg, &apps, sizeof(cfg));
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, 256);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, dev.maxMa);
  FastLED.setBrightness(0);
  FastLED.clear(true);
  oled.setBusClock(400000);
  oled.begin();
  oled.enableUTF8Print();
  oled.setPowerSave(dev.oled ? 0 : 1);
  oled.setDisplayRotation(dev.oflip ? U8G2_R2 : U8G2_R0);
  fs::heatLutInit();
  musicSetup();                                    // the MUSIC (its Bluetooth is ble.cpp's)
  musicStart();
  inbox::begin();
  ancs::begin(btName, false);                      // Bluetooth: the iPhone (notifications, music, clock)
  if (fireShows() && fs::set.autoLight) fireLight();   // plugged in: the fire lights itself
  playTest(CAT_OTHER, "", "", "MATRIX", "");       // hello: the name in 3D
  haveLast = false;
  bootMs = millis();
  Serial.printf("[matrix] MATRIX %s: Bluetooth \"%s\" %s\n", FW_VERSION, btName, ancs::address());
}

void loop() {
  static uint32_t lastFrame = millis(), oledAt = 0, schedAt = 0;
  uint32_t now = millis();
  usbPoll();                                       // the web app, over the cable
  button(now);
  irStep(now);                                     // a remote control's button
  ancs::PhoneTime pt;
  if (ancs::takeTime(pt)) timeFromPhone(pt);
  eventsTake();
  phoneLinkFire(now);
  lookUpdate(now);
  if (now - schedAt >= 1000) { schedAt = now; schedule(); }
  if (callTestUntil && (int32_t)(now - callTestUntil) >= 0) { callTestUntil = 0; na::callEnd(); }
  playNext();
  { uint32_t h = ESP.getFreeHeap(); if (h < minHeap) minHeap = h; }
  if (nSaveAt && (int32_t)(now - nSaveAt) >= 0) nSaveNow();
  if (aSaveAt && (int32_t)(now - aSaveAt) >= 0) aSaveNow();
  if (saveDevAt && (int32_t)(now - saveDevAt) >= 0) devSaveNow();
  if (restartAt && (int32_t)(now - restartAt) >= 0) { if (nSaveAt) nSaveNow(); if (aSaveAt) aSaveNow(); if (saveDevAt) devSaveNow(); ESP.restart(); }
  bool ring = aState == S_ALARM && dev.led;
  bool blinkOn = (int32_t)(ledUntil - now) > 0 && ((ledUntil - now) / 150) % 2;
  digitalWrite(BLUE_LED, (ring && ((now / 250) & 1)) || blinkOn ? LOW : HIGH);
  if (now - lastFrame >= FRAME_MS) { lastFrame = now; frame(now); }
  if (now - oledAt >= 150) { oledAt = now; if (dev.oled) drawOled(now); }
  vTaskDelay(1);                                   // the single core's idle task and the radios get their turn
}
