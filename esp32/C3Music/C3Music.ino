// C3APP: MUSIC STUDIO | The LED matrix's music visualizer on a 16x16 panel (GPIO3): your iPhone's music over Bluetooth, 3D ONLY mode with a shape GENERATOR (new 3D shapes from the song's name, on the beat), 26 scenes, filters, a randomizer.
// C3PAGE: http://music.local/
// MUSIC STUDIO on the ESP32-C3 OLED board: the LED matrix's MUSIC (music.h, scenes3d.h, fx.h from the matrix3d sketch)
// on a 16x16 WS2812B panel (DIN on GPIO3). What plays on your iPhone, as an effect extravaganza: pair the board once
// in the iPhone's Bluetooth settings (C3 MUSIC); it gets the song, artist, album, position, play/pause and volume
// (Apple Media Service), looks the tempo up on Deezer, and runs 25 scenes on the beat, with filters and a randomizer.
//  - its page (the matrix's MUSIC STUDIO): http://music.local/ or http://<its IP>/
//  - BOOT: click = next scene, double-click = play / pause, triple-click = next song. Hold 3 s = WiFi setup.
//  - the OLED: the song, the tempo, the scene, the Bluetooth link.
// matrix_kit.h stands in for the rest of the matrix sketch. Carries ErrorLink (esp32/C3Link/README.md).
// Libraries: FastLED, U8g2, NimBLE-Arduino 2.x.
#include <ErrorLink.h>
#include <FastLED.h>
#include <U8g2lib.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>
#include "matrix_kit.h"                  // after the libraries: its W / H would clash with their templates
#include "music.h"

#define LED_PIN   3                      // the panel's DIN
#define BTN       9                      // BOOT, pressed = LOW
#define BRIGHT    102                    // FastLED brightness, as the matrix (128 x 80 %)
#define MAX_MA    700                    // power limit for the panel (mA at 5 V): the music flashes the whole panel
                                         // on the beat, and Bluetooth + WiFi draw on top: more dipped the USB power
#define GAMMA     2.2f
#define FRAME_MS  33
const bool SERPENTINE = true;

CRGB leds[W * H];
uint8_t gammaLut[1024];
uint8_t orient = 1;                      // bits: 1 mirrored left-right, 2 upside down, 4 turned (as the CAMPFIRE's PANEL)
float fps = 0.f, noteAlpha = 0.f;
uint32_t drawUs = 0;
U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, /*SCL*/ 6, /*SDA*/ 5);

uint16_t XY(int x, int y) {
  if (orient & 4) { int s = x; x = y; y = s; }
  if (orient & 1) x = W - 1 - x;
  if (orient & 2) y = H - 1 - y;
  if (SERPENTINE && (y & 1)) x = W - 1 - x;
  return y * W + x;
}
uint8_t toByte(float v) { return gammaLut[(int)(clamp01(v) * 1023.f)]; }

// /orient?o=0-7: how the panel is wired (the campfire's PANEL setting is the starting point)
void webOrient() {
  orient = (uint8_t)argInt("o", 0, 7, orient);
  prefs.begin("c3music", false); prefs.putUChar("orient", orient); prefs.end();
  webJson(String("{\"orient\":") + orient + "}");
}

// BOOT: click = next scene, double-click = play / pause, triple-click = next song
void button(uint32_t now) {
  static bool was = false;
  static uint32_t downAt = 0, upAt = 0;
  static uint8_t clicks = 0;
  bool down = digitalRead(BTN) == LOW;
  if (down && !was) downAt = now;
  if (!down && was && now - downAt > 30 && now - downAt < 700) { clicks++; upAt = now; }
  was = down;
  if (clicks && !down && now - upAt > 320) {
    if (clicks == 1) {
      netLockTake(); uint8_t cur = apps.scene; netLockGive();
      uint8_t sc = musNextScene(cur);                 // 3D ONLY: only the 3D scenes
      netLockTake(); apps.scene = sc; netLockGive();
      appsSave();
      char m[32];
      snprintf(m, sizeof(m), "%s", SCENE_NAMES[sc]);
      noteShow(m);
    } else if (clicks == 2) musicCommand(2);
    else musicCommand(3);
    clicks = 0;
  }
}

// the OLED: what plays, its tempo, the scene, the Bluetooth link
void drawOled(uint32_t now) {
  static char title[64], artist[48];
  static float bpm = 0.f;
  static uint8_t link = 0, state = 0;
  musLockTake();
  strlcpy(title, mus.title, sizeof(title));
  strlcpy(artist, mus.artist, sizeof(artist));
  bpm = musBpmKnown(mus);
  link = mus.link; state = mus.state;
  musLockGive();
  char l[32];
  oled.clearBuffer();
  oled.setFont(u8g2_font_4x6_tf);
  oled.drawBox(0, 0, 72, 7);
  oled.setDrawColor(0);
  oled.drawStr(1, 6, "MUSIC");
  oled.drawStr(36, 6, link == 3 ? (state == 1 ? "PLAYING" : "PAUSED") : link == 2 ? "LINKING" : "NO PHONE");
  oled.setDrawColor(1);
  if (link < 3) {
    oled.drawStr(0, 15, "PAIR THE iPHONE:");
    oled.drawStr(0, 22, "SETTINGS >");
    oled.drawStr(0, 29, "BLUETOOTH >");
    oled.drawStr(0, 36, "C3 MUSIC");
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
  oled.drawStr(0, 40, ErrorLink::online() ? ErrorLink::ip() : ErrorLink::status());
  oled.sendBuffer();
}

void setup() {
  ErrorLink::begin("MUSIC STUDIO");               // first: WiFi + updates from error.blue
  pinMode(BTN, INPUT_PULLUP);
  netLock = xSemaphoreCreateMutex();
  rngState ^= esp_random();
  for (int i = 0; i < 1024; i++) gammaLut[i] = (uint8_t)(powf(i / 1023.f, GAMMA) * 255.f + 0.5f);
  prefs.begin("campfire", true); orient = prefs.getUChar("orient", 1); prefs.end();   // as the campfire had it
  prefs.begin("c3music", true); orient = prefs.getUChar("orient", orient); prefs.end();
  appsLoad();
  memcpy(&cfg, &apps, sizeof(cfg));
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, W * H);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, MAX_MA);
  FastLED.setBrightness(BRIGHT);
  FastLED.clear(true);
  oled.begin();
  oled.setBusClock(400000);
  musicSetup();                                   // Bluetooth (the iPhone), the tempo look-up, the page's requests
  webSrv.on("/", webMusicPage);
  webSrv.on("/orient", webOrient);
  webSrv.begin();
  musicStart();
  Serial.println("[music] MUSIC STUDIO: panel on GPIO3, page at http://<IP>/");
}

void loop() {
  static uint32_t last = millis(), oledAt = 0, frames = 0, fpsAt = 0, diagAt = 0;
  static bool mdnsOn = false;
  uint32_t now = millis();
  webSrv.handleClient();
  button(now);
  if (!mdnsOn && ErrorLink::online() && MDNS.begin("music")) { MDNS.addService("http", "tcp", 80); mdnsOn = true; }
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
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) { Col c = outBuf[y][x]; leds[XY(x, y)] = CRGB(toByte(c.r), toByte(c.g), toByte(c.b)); }
  FastLED.show();
  frames++;
  if (now - fpsAt >= 1000) { fps = frames * 1000.f / (now - fpsAt); frames = 0; fpsAt = now; }
  if (now - oledAt >= 120) { oledAt = now; drawOled(now); }
  if (now - diagAt >= 2000) {                     // for error.blue/api/c3/status
    diagAt = now;
    char d[200], t[40];
    musLockTake();
    strlcpy(t, mus.title, sizeof(t));
    uint8_t link = mus.link, st = mus.state;
    float bpm = musBpmKnown(mus);
    musLockGive();
    snprintf(d, sizeof(d), "ble %s, %s, \"%s\", %d bpm, scene %u, %.1f fps, draw %lu us, heap %u",
             link == 3 ? "linked" : link == 2 ? "linking" : "no phone", st == 1 ? "playing" : "stopped", t, (int)lroundf(bpm),
             cfg.scene, fps, (unsigned long)drawUs, (unsigned)ESP.getFreeHeap());
    ErrorLink::diag(d);
  }
}
