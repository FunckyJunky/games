// MUSIC MATRIX 1.2: a standalone music visualizer. ESP32-C3 0.42" OLED board + 16x16 WS2812B panel (DIN on GPIO3).
// Install it in Chrome at error.blue/c3/flash (INSTALL MUSIC MATRIX). No WiFi: it needs nothing but the iPhone.
//
//  - Bluetooth: pair it once with the iPhone (Settings > Bluetooth > MUSIC MATRIX). The iPhone then tells it the song,
//    artist, album, position, play/pause and volume, from any app (Apple Media Service).
//  - The LED matrix's MUSIC: 31 scenes (word art from the title, artist and album, 3D scenes, the GENERATOR, and
//    RIPPLE, RAIN, FLOW, KNOT, LAVA from scenes2.h), the
//    filters, the RANDOMIZER, all on the beat (music.h, scenes3d.h, fx.h from the matrix3d sketch, via C3Music).
//    No WiFi means no tempo look-up: a song runs at the DEFAULT TEMPO unless you tap it in on the settings page.
//  - Settings: plug it into a computer and open error.blue/c3/flash in Chrome (MUSIC MATRIX SETTINGS): the MUSIC
//    STUDIO (every music setting, a live picture of the LEDs) and DEVICE (rotate, panel wiring, brightness and power,
//    when nothing plays, default tempo, Bluetooth, OLED). The page talks to the board over the cable (device.h).
//  - BOOT: click = turn the picture 90 degrees, double-click = next scene, triple-click = play / pause,
//    hold 3 s = standby (LEDs off / on).
//  - The OLED: the song, the scene, the tempo, the Bluetooth link, the song's progress.
// Libraries: FastLED, U8g2, NimBLE-Arduino 2.x. Partition scheme: Minimal SPIFFS (as the installer).
#include <FastLED.h>
#include <U8g2lib.h>
#include <Preferences.h>
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>
#include <esp_mac.h>
#include "matrix_kit.h"                  // after the libraries: its W / H would clash with their templates
#include "music.h"

#define LED_PIN   3                      // the panel's DIN
#define BTN       9                      // BOOT, pressed = LOW
#define GAMMA     2.2f
#define FRAME_MS  33

CRGB leds[W * H];
uint8_t gammaLut[1024];
float fps = 0.f, noteAlpha = 0.f;
uint32_t drawUs = 0, bootMs = 0, lastMusicAt = 0, rotNoteUntil = 0;
U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, /*SCL*/ 6, /*SDA*/ 5);

#include "device.h"

uint8_t toByte(float v) { return gammaLut[(int)(clamp01(v) * 1023.f)]; }

// BOOT: click = turn 90 degrees, double-click = next scene, triple-click = play / pause, hold 3 s = standby
void button(uint32_t now) {
  static bool was = false, held = false;
  static uint32_t downAt = 0, upAt = 0;
  static uint8_t clicks = 0;
  bool down = digitalRead(BTN) == LOW;
  if (down && !was) { downAt = now; held = false; }
  if (down && !held && now - downAt > 3000) {     // hold: standby (LEDs off) or back on
    held = true; clicks = 0;
    standby = !standby;
  }
  if (!down && was && !held && now - downAt > 30 && now - downAt < 700) { clicks++; upAt = now; }
  was = down;
  if (clicks && !down && now - upAt > 320) {
    if (clicks == 1) {
      devRotate();
      rotNoteUntil = now + 1500;
    } else if (clicks == 2) {
      netLockTake(); uint8_t cur = apps.scene; netLockGive();
      uint8_t sc = musNextScene(cur);                 // 3D ONLY: only the 3D scenes
      netLockTake(); apps.scene = sc; netLockGive();
      appsSave();
      noteShow(SCENE_NAMES[sc]);
    } else musicCommand(2);
    clicks = 0;
  }
}

// the OLED: what plays, the scene, the tempo, the Bluetooth link, the song's progress
void drawOled(uint32_t now) {
  static char title[64], artist[48];
  static float bpm = 0.f;
  static uint8_t link = 0, state = 0;
  float pos, dur;
  musLockTake();
  pos = musPosAt(mus, now); dur = mus.duration;
  strlcpy(title, mus.title, sizeof(title));
  strlcpy(artist, mus.artist, sizeof(artist));
  bpm = musBpmKnown(mus);
  link = mus.link; state = mus.state;
  musLockGive();
  char l[40];
  oled.clearBuffer();
  oled.setFont(u8g2_font_4x6_tf);
  oled.drawBox(0, 0, 72, 7);
  oled.setDrawColor(0);
  oled.drawStr(1, 6, "MUSIC");
  oled.drawStr(32, 6, link == 3 ? (state == 1 ? "PLAYING" : "PAUSED") : link == 2 ? "LINKING" : "NO PHONE");
  oled.setDrawColor(1);
  if ((int32_t)(rotNoteUntil - now) > 0) {
    oled.setFont(u8g2_font_7x13B_tf);
    snprintf(l, sizeof(l), "TURN %d", dev.rot * 90);
    oled.drawStr(0, 24, l);
    oled.setFont(u8g2_font_4x6_tf);
  } else if (standby) {
    oled.setFont(u8g2_font_7x13B_tf);
    oled.drawStr(0, 24, "STANDBY");
    oled.setFont(u8g2_font_4x6_tf);
    oled.drawStr(0, 33, "HOLD BOOT: ON");
  } else if (link < 3) {
    oled.drawStr(0, 15, "PAIR THE iPHONE:");
    oled.drawStr(0, 22, "SETTINGS >");
    oled.drawStr(0, 29, "BLUETOOTH >");
    oled.drawStr(0, 36, btName);
    oled.sendBuffer();
    return;
  } else {
    int tw = oled.getStrWidth(title);             // the title scrolls when it is long
    int tx = tw > 72 ? -(int)((now / 60) % (tw + 24)) : 0;
    oled.drawStr(tx, 15, title[0] ? title : "(NO SONG)");
    if (tw > 72) oled.drawStr(tx + tw + 24, 15, title);
    oled.drawStr(0, 22, artist);
    uint8_t sc = mv.scene;                         // what's on the LEDs: the GENERATOR's shape by name
    snprintf(l, sizeof(l), "%s", sc == SC_GEN || sc == 254 ? musGenName : sc < SC_N ? SCENE_NAMES[sc] : cfg.scene ? SCENE_NAMES[cfg.scene] : "AUTO");
    oled.drawStr(0, 29, l);
    if (bpm > 0.f) snprintf(l, sizeof(l), "%d BPM", (int)lroundf(bpm)); else strcpy(l, "TEMPO ?");
    oled.drawStr(44, 29, l);
  }
  if (usbLinked()) oled.drawStr(0, 40, "USB SETTINGS ON");
  else if (link == 3 && dur > 0.f) {              // the song's progress
    oled.drawFrame(0, 35, 72, 5);
    oled.drawBox(1, 36, (int)(70.f * fminf(pos / dur, 1.f)), 3);
  }
  oled.sendBuffer();
}

// the corner test (DEVICE page): red top left, green top right, blue bottom left, white bottom right, arrow up
void drawCorners() {
  FastLED.clear();
  auto px = [](int x, int y, CRGB c) { leds[xyMap[y][x]] = c; };
  for (int d = 0; d < 4; d++) {
    int dx = d & 1, dy = d >> 1;
    px(dx, dy, CRGB(255, 0, 0)); px(W - 1 - dx, dy, CRGB(0, 255, 0));
    px(dx, H - 1 - dy, CRGB(0, 0, 255)); px(W - 1 - dx, H - 1 - dy, CRGB(255, 255, 255));
  }
  const CRGB Y(255, 190, 0);
  for (int y = 4; y <= 12; y++) { px(7, y, Y); px(8, y, Y); }
  for (int r = 0; r < 4; r++) for (int x = 7 - r; x <= 8 + r; x++) px(x, 3 + r, Y);
}

void setup() {
  Serial.setTxBufferSize(4096);                   // the settings page's answers go out in one piece
  Serial.setRxBufferSize(1024);
  Serial.begin(115200);
  pinMode(BTN, INPUT_PULLUP);
  netLock = xSemaphoreCreateMutex();
  rngState ^= esp_random();
  for (int i = 0; i < 1024; i++) gammaLut[i] = (uint8_t)(powf(i / 1023.f, GAMMA) * 255.f + 0.5f);
  devLoad();                                      // rotation, wiring, power, the Bluetooth name...
  appsLoad();
  memcpy(&cfg, &apps, sizeof(cfg));
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, W * H);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, dev.maxMa);
  FastLED.setBrightness(0);
  FastLED.clear(true);
  oled.setBusClock(400000);
  oled.begin();
  oled.setPowerSave(dev.oled ? 0 : 1);
  oled.setDisplayRotation(dev.oledFlip ? U8G2_R2 : U8G2_R0);
  musicSetup();                                   // Bluetooth (the iPhone)
  musicStart();
  bootMs = lastMusicAt = millis();
  Serial.printf("[music] MUSIC MATRIX %s: panel on GPIO3, Bluetooth %s, settings at error.blue/c3/flash\n", FW_VERSION, btName);
}

void loop() {
  static uint32_t last = millis(), oledAt = 0, frames = 0, fpsAt = 0, diagAt = 0;
  uint32_t now = millis();
  usbPoll();                                      // the settings page, over the cable
  button(now);
  if (restartSoon && (int32_t)(now - restartAt) >= 0) ESP.restart();
  if (now - last < FRAME_MS) { delay(1); return; }
  float dt = (now - last) / 1000.f;
  if (dt > 0.1f) dt = 0.1f;
  last = now;
  netLockTake(); memcpy(&cfg, &apps, sizeof(cfg)); netLockGive();
  musicAuto(APP_MUSIC, now);                      // the randomizer's new song / every few bars
  uint32_t t0 = micros();
  musicDraw(now / 1000.f, dt, now);
  drawUs = (drawUs * 7 + (micros() - t0)) / 8;
  // a message scrolling over the picture (as on the matrix: the beat shows through)
  if (note.on) { note.x -= 22.f * dt; if (note.x + note.w < 0.f) note.on = false; }
  noteAlpha = clamp01(noteAlpha + (note.on ? dt : -dt) * 4.f);
  if (noteAlpha > 0.f) {
    float dim = 1.f - 0.45f * noteAlpha;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) outBuf[y][x] = cmul(outBuf[y][x], dim);
    if (note.on) scrollDraw(note, note.x, 0, col(1.f, 1.f, 1.f), true, now / 1000.f, 0.f, -1);
  }
  // when nothing plays: dimmed or off after a while (DEVICE page); music wakes it at once
  musLockTake(); bool playing = mus.link == 3 && mus.state == 1; musLockGive();
  if (playing) lastMusicAt = now;
  float idleF = 1.f;
  if (dev.idle && now - lastMusicAt > (uint32_t)dev.idleMin * 60000u) idleF = dev.idle == 1 ? 0.25f : 0.f;
  if (standby) idleF = 0.f;
  if ((int32_t)(cornersUntil - now) > 0) drawCorners();
  else
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) { Col c = outBuf[y][x]; leds[xyMap[y][x]] = CRGB(toByte(c.r), toByte(c.g), toByte(c.b)); }
  float fade = now - bootMs >= 1000 ? 1.f : (now - bootMs) / 1000.f;   // fade in after a start: no surge
  if ((int32_t)(cornersUntil - now) > 0) idleF = 1.f;
  FastLED.setBrightness((uint8_t)(dev.bright * fade * idleF));
  FastLED.show();
  frames++;
  if (now - fpsAt >= 1000) { fps = frames * 1000.f / (now - fpsAt); frames = 0; fpsAt = now; }
  if (now - oledAt >= 120) { oledAt = now; if (dev.oled) drawOled(now); }
  if (now - diagAt >= 2000) {                     // for the settings page's SYSTEM box
    diagAt = now;
    char d[160];
    musLockTake();
    uint8_t link = mus.link, st = mus.state;
    float bpm = musBpmKnown(mus);
    musLockGive();
    snprintf(d, sizeof(d), "%s, %s, %d bpm, scene %u, %.0f fps, draw %lu ms",
             link == 3 ? "iPhone linked" : link == 2 ? "linking" : "no iPhone", st == 1 ? "playing" : "stopped",
             (int)lroundf(bpm), cfg.scene, fps, (unsigned long)(drawUs / 1000));
    strlcpy(diagLine, d, sizeof(diagLine));
  }
  vTaskDelay(1);                                  // the single core's idle task and the radios get their turn
}
