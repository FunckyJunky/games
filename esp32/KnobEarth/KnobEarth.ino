// EARTH.EXE for the ELECROW CrowPanel 2.1" rotary display (ESP32-S3, 480 x 480 round touch screen + knob).
//
//   touch + drag     spin the globe (flick it and it keeps turning; it slowly turns by itself when left alone)
//   turn the knob    move the sun around the globe: day, sunset, night with city lights, sunrise behind the edge
//   press the knob   Earth <-> Moon (double-tap the screen does the same)
//   hold + turn      screen brightness
//
// Flashed from Chrome at error.blue/knob: the program at 0x10000 and the map data (tex.bin, 8 MB of NASA imagery) at
// 0x310000; the Earth part is copied into PSRAM at start-up when it fits. Both cores draw: rows are handed out 8 at a
// time to this loop (core 1) and a worker on core 0, into a back buffer that is then copied to the screen's.
// The screen is started exactly like ELECROW's factory firmware (board.cpp).
//
// Serial (115200): INFO, EARTH, MOON, SUN <deg>, LIGHT <0-100>, SPIN ON|OFF, FPS ON|OFF, TEST
#define EARTH_VERSION "1.1"

#include <Preferences.h>
#include <esp_heap_caps.h>
#include "board.h"
#include "globe.h"

static const float DEG = 3.14159265f / 180;

// ---------- state ----------
static globe::View view;
static float sunTarget = -34 * DEG, sunNow = -34 * DEG;
static float vLon = 0, vTilt = 0, spin = 0;
static bool autoSpin = true, showFps = false;
static int brightness = 85;
static uint32_t lastInput = 0, labelUntil = 0;
static char label[24] = "EARTH";
static float fps = 0, renderMs = 0, fullMs = 0;   // draw time: all frames / full-quality frames
static uint32_t movingUntil = 0;
static Preferences prefs;
static const char *mapWhere = "flash";
static uint32_t saveAt = 0;

// ---------- input task: touch + knob switch, 100 times a second ----------
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static struct {
  float dx = 0, dy = 0;     // drag since last frame (px)
  bool touching = false;
  int toggles = 0;          // knob clicks / double taps
  bool held = false;        // knob held
  bool heldUsed = false;    // ... and turned (brightness), so its release is no click
} in;

static void inputTask(void *) {
  bool was = false, moved = false, btn = false, btnRaw = false;
  int lx = 0, ly = 0, sx = 0, sy = 0;
  uint32_t downAt = 0, lastTap = 0, btnChange = 0, btnDown = 0;
  for (;;) {
    int x, y;
    bool t = board::touch(x, y);
    uint32_t now = millis();
    if (t) {
      if (!was) { sx = lx = x; sy = ly = y; downAt = now; moved = false; }
      else {
        if (!moved && abs(x - sx) + abs(y - sy) > 10) { moved = true; lx = x; ly = y; }
        if (moved) {
          portENTER_CRITICAL(&mux);
          in.dx += x - lx; in.dy += y - ly;
          portEXIT_CRITICAL(&mux);
          lx = x; ly = y;
        }
      }
    } else if (was && !moved && now - downAt < 300) {    // a tap (not the finger that presses the knob: that's a click)
      if (btn || btnRaw || now - btnChange < 500) lastTap = 0;
      else if (lastTap && now - lastTap < 400) {
        portENTER_CRITICAL(&mux); in.toggles++; portEXIT_CRITICAL(&mux);
        lastTap = 0;
      } else lastTap = now;
    }
    portENTER_CRITICAL(&mux); in.touching = t; portEXIT_CRITICAL(&mux);
    was = t;

    bool b = board::knobPressed();
    if (b != btnRaw) { btnRaw = b; btnChange = now; }
    if (btnRaw != btn && now - btnChange >= 25) {
      btn = btnRaw;
      portENTER_CRITICAL(&mux);
      if (btn) { in.held = true; in.heldUsed = false; btnDown = now; }
      else {
        if (!in.heldUsed && now - btnDown < 1500) in.toggles++;
        in.held = false;
      }
      lastTap = 0;
      portEXIT_CRITICAL(&mux);
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// ---------- drawing on both cores ----------
static uint16_t *volatile target;
static volatile int nextRow;
static SemaphoreHandle_t goSem, doneSem;

static void drawShare(int slot) {
  uint16_t *fb = target;
  for (;;) {
    int y = __atomic_fetch_add(&nextRow, 8, __ATOMIC_RELAXED);
    if (y >= globe::H) break;
    globe::renderRows(fb, y, y + 8 > globe::H ? globe::H : y + 8, slot);
  }
}
static void workerTask(void *) {
  for (;;) {
    xSemaphoreTake(goSem, portMAX_DELAY);
    drawShare(0);
    xSemaphoreGive(doneSem);
  }
}

// ---------- serial commands ----------
static void toggleBody();
static void command(String s) {
  s.trim();
  String u = s;
  u.toUpperCase();
  if (u == "INFO") {
    Serial.printf("INFO: EARTH.EXE %s · showing %s · %.1f fps (draw %.0f ms, full quality %.0f ms) · sun %.0f deg · light %d%% · spin %s · %s · map in %s · free PSRAM %u KB\n",
                  EARTH_VERSION, view.body == globe::EARTH ? "EARTH" : "MOON", fps, renderMs, fullMs,
                  fmodf(sunTarget / DEG + 3600, 360), brightness, autoSpin ? "on" : "off", board::status(), mapWhere,
                  (unsigned)(ESP.getFreePsram() / 1024));
  } else if (u == "EARTH" || u == "MOON") {
    if ((u == "MOON") != (view.body == globe::MOON)) toggleBody();
    Serial.println("OK");
  } else if (u.startsWith("SUN ")) {
    sunTarget = u.substring(4).toFloat() * DEG; Serial.println("OK");
  } else if (u.startsWith("LIGHT ")) {
    brightness = constrain(u.substring(6).toInt(), 5, 100); board::backlight(brightness); saveAt = millis() + 1500; Serial.println("OK");
  } else if (u == "SPIN ON" || u == "SPIN OFF") {
    autoSpin = u == "SPIN ON"; Serial.println("OK");
  } else if (u == "FPS ON" || u == "FPS OFF") {
    showFps = u == "FPS ON"; Serial.println("OK");
  } else if (u == "TEST") {   // colour bars for 3 s: red green blue white
    uint16_t *fb = board::back();
    for (int y = 0; y < 480; y++)
      for (int x = 0; x < 480; x++) {
        int k = x / 120;
        fb[y * 480 + x] = k == 0 ? globe::pack(255, 0, 0) : k == 1 ? globe::pack(0, 255, 0) : k == 2 ? globe::pack(0, 0, 255) : globe::pack(255, 255, 255);
      }
    globe::text(fb, "RED GREEN BLUE WHITE", 240, 228, 2, 0x000000, 1);
    board::present();
    Serial.println("OK");
    delay(3000);
  } else if (u.length()) {
    Serial.println("ERR commands: INFO, EARTH, MOON, SUN <deg>, LIGHT <0-100>, SPIN ON|OFF, FPS ON|OFF, TEST");
  }
}
static void serialPoll() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') { if (line.length()) command(line); line = ""; }
    else if (line.length() < 60) line += c;
  }
}

static void toggleBody() {
  view.body = view.body == globe::EARTH ? globe::MOON : globe::EARTH;
  view.morph = view.morph < 1 ? 1 - view.morph : 0;
  strcpy(label, view.body == globe::EARTH ? "EARTH" : "MOON");
  labelUntil = millis() + 2200;
  saveAt = millis() + 1500;   // remembered after the switch (writing flash briefly pauses the screen)
}

static void screenText(const char *a, const char *b, const char *c, uint32_t col = 0xCFE0FF) {
  uint16_t *fb = board::back();
  memset(fb, 0, 480 * 480 * 2);
  globe::text(fb, a, 240, 180, 3, col, 1);
  if (b) globe::text(fb, b, 240, 232, 2, 0xCFD0C6, 1);
  if (c) globe::text(fb, c, 240, 264, 2, 0xCFD0C6, 1);
  board::present();
}

static void fatal(const char *a, const char *b, const char *c) {
  screenText(a, b, c, 0xFF8A7A);
  for (;;) {   // still answers INFO over USB, so the flasher page can show what's wrong
    Serial.printf("EARTH.EXE: %s %s %s · %s\n", a, b, c, board::status());
    for (int i = 0; i < 20; i++) {
      while (Serial.available()) {
        static String l;
        char ch = Serial.read();
        if (ch == '\n' || ch == '\r') {
          l.trim(); l.toUpperCase();
          if (l == "INFO") Serial.printf("INFO: EARTH.EXE %s · %s %s %s · %s\n", EARTH_VERSION, a, b, c, board::status());
          else if (l.startsWith("LIGHT ")) { board::backlight(l.substring(6).toInt()); Serial.println("OK"); }
          else if (l.length()) Serial.println("ERR");
          l = "";
        } else if (l.length() < 60) l += ch;
      }
      delay(100);
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);   // never wait for the computer: drop log lines nobody reads
  delay(50);
  Serial.printf("\nEARTH.EXE %s for the ELECROW 2.1\" knob\n", EARTH_VERSION);
  prefs.begin("earth", false);
  brightness = prefs.getUChar("light", 85);
  view.body = prefs.getUChar("body", 0) ? globe::MOON : globe::EARTH;
  strcpy(label, view.body == globe::EARTH ? "EARTH" : "MOON");
  view.lon = 10 * DEG;
  view.tilt = 23 * DEG;
  view.sun = sunNow;
  view.morph = 1;
  bool ok = board::begin();
  Serial.printf("board: %s\n", board::status());
  if (!ok) {   // no screen: keep answering over USB
    for (;;) { Serial.printf("EARTH.EXE: the screen didn't start · %s\n", board::status()); delay(2000); }
  }
  // a picture first, then the light, like the factory firmware: you see at once that the screen works
  screenText("EARTH.EXE", "LOADING THE MAP", nullptr);
  delay(200);
  board::screenOn(brightness);
  uint32_t texSize = 0;
  const uint8_t *tex = board::mapTextures(texSize);
  if (!tex || !globe::setTextures(tex)) fatal("NO MAP DATA", "FLASH EARTH.EXE AGAIN", "AT ERROR.BLUE/KNOB");
  // the Earth part (colour + extras, 6 MB) is faster from PSRAM than from flash, and leaves the shared memory bus freer
  const uint32_t earthBytes = ((const TexHeader *)tex)->moonOff;
  uint8_t *copy = (uint8_t *)heap_caps_malloc(earthBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (copy) {
    for (uint32_t o = 0; o < earthBytes; o += 65536) memcpy(copy + o, tex + o, earthBytes - o < 65536 ? earthBytes - o : 65536);
    globe::useCopy(copy, earthBytes);
    mapWhere = "PSRAM (Earth) + flash (Moon)";
  }
  Serial.printf("map data: %u KB, Earth in %s\n", (unsigned)(texSize / 1024), copy ? "PSRAM" : "flash");
  goSem = xSemaphoreCreateBinary();
  doneSem = xSemaphoreCreateBinary();
  xTaskCreatePinnedToCore(workerTask, "draw0", 4096, nullptr, 2, nullptr, 0);
  xTaskCreatePinnedToCore(inputTask, "input", 4096, nullptr, 3, nullptr, 1);
  labelUntil = millis() + 2500;
  lastInput = millis();
}

void loop() {
  static uint32_t last = micros(), fpsT = millis(), fpsN = 0;
  static int32_t encLast = board::knobCount();
  serialPoll();
  const uint32_t nowUs = micros(), now = millis();
  float dt = (nowUs - last) * 1e-6f;
  last = nowUs;
  if (dt > 0.1f) dt = 0.1f;

  // ----- input -----
  float dx, dy; bool touching, held; int toggles;
  portENTER_CRITICAL(&mux);
  dx = in.dx; dy = in.dy; in.dx = in.dy = 0; touching = in.touching; held = in.held; toggles = in.toggles; in.toggles = 0;
  portEXIT_CRITICAL(&mux);
  int32_t e = board::knobCount(), de = e - encLast;
  encLast = e;
  if (de) {
    lastInput = now;
    if (held) {
      portENTER_CRITICAL(&mux); in.heldUsed = true; portEXIT_CRITICAL(&mux);
      brightness = constrain(brightness + de * 2, 5, 100);
      board::backlight(brightness);
      snprintf(label, sizeof label, "LIGHT %d%%", brightness);
      labelUntil = now + 1200;
      saveAt = now + 1500;
    } else {
      sunTarget += de * 5 * DEG;
    }
  }
  while (toggles-- > 0) { toggleBody(); lastInput = now; }
  if (saveAt && now > saveAt && view.morph >= 1) {
    if (prefs.getUChar("light", 85) != brightness) prefs.putUChar("light", brightness);
    if (prefs.getUChar("body", 0) != view.body) prefs.putUChar("body", view.body);
    saveAt = 0;
  }

  // ----- motion -----
  const float R = view.radius;
  if (touching) {
    lastInput = now;
    spin = 0;
    float wl = -dx / R, wt = dy / R;
    view.lon += wl;
    view.tilt += wt;
    if (dt > 0) {   // follow the finger's speed, for the flick
      vLon += (wl / dt - vLon) * 0.5f;
      vTilt += (wt / dt - vTilt) * 0.5f;
    }
  } else {
    view.lon += vLon * dt;
    view.tilt += vTilt * dt;
    vLon *= expf(-1.6f * dt);
    vTilt *= expf(-4.0f * dt);
    if (autoSpin && now - lastInput > 6000) spin += (0.10f - spin) * (dt * 0.6f > 1 ? 1 : dt * 0.6f);
    else if (!autoSpin) spin = 0;
    view.lon -= spin * dt;   // the Earth turns to the east: the surface moves right
  }
  const float TMAX = 80 * DEG;
  if (view.tilt > TMAX) { view.tilt = TMAX; vTilt = 0; }
  if (view.tilt < -TMAX) { view.tilt = -TMAX; vTilt = 0; }
  view.lon = fmodf(view.lon, 2 * 3.14159265f);
  float k = dt * 7; sunNow += (sunTarget - sunNow) * (k > 1 ? 1 : k);
  view.sun = sunNow;
  if (view.morph < 1) { view.morph += dt / 1.1f; if (view.morph > 1) view.morph = 1; }

  // moving fast and full quality is slow on this board: shade every other pixel until it calms down
  if (touching || fabsf(vLon) > 0.35f || fabsf(vTilt) > 0.35f || view.morph < 1) movingUntil = now + 250;
  view.fast = (int32_t)(movingUntil - now) > 0 && (fullMs == 0 || fullMs > 34);

  // ----- draw: both cores, into the back buffer -----
  uint16_t *fb = board::back();
  uint32_t t0 = micros();
  globe::prepare(view);
  target = fb;
  nextRow = 0;
  xSemaphoreGive(goSem);
  drawShare(1);
  xSemaphoreTake(doneSem, portMAX_DELAY);
  globe::post(fb);
  if ((int32_t)(labelUntil - now) > 0) {
    float a = (labelUntil - now) / 600.0f;
    globe::text(fb, label, 240, 388, 4, 0xFFFFFF, a > 1 ? 1 : a);
  }
  if (showFps) {
    char s[24];
    snprintf(s, sizeof s, "%.1f FPS", fps);
    globe::text(fb, s, 240, 60, 2, 0xD8F0C0, 1);
  }
  const float ms = (micros() - t0) / 1000.0f;
  renderMs += (ms - renderMs) * 0.1f;
  if (!view.fast) fullMs = fullMs == 0 ? ms : fullMs + (ms - fullMs) * 0.1f;
  board::present();

  fpsN++;
  if (now - fpsT >= 2000) {
    fps = fpsN * 1000.0f / (now - fpsT);
    fpsN = 0; fpsT = now;
    Serial.printf("fps %.1f · draw %.0f ms (full quality %.0f ms)%s\n", fps, renderMs, fullMs, view.fast ? " · fast" : "");
  }
}
