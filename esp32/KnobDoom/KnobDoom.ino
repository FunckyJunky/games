// DOOMSDAY.EXE for the ELECROW CrowPanel 2.1" rotary display (ESP32-S3, 480 x 480 round touch screen + knob).
// A strategy game: you are the end of the world. Wipe out humanity before it finishes the ARK and escapes.
//
//   drag / tap       aim (the crosshair is the middle of the screen; a tap turns that spot to the middle)
//   turn the knob    pick a disaster on the dial: meteor, quake, volcano, tsunami, solar flare, cracker, charge+
//   press the knob   unleash it (or unlock / buy it with DOOM, earned per 8 million people)
//   hold the knob    world report (pause); hold + turn: brightness
//
// Uses the same map data as EARTH.EXE (tex.bin at 0x310000), and the same globe renderer with the game's damage on
// it: game.cpp holds the whole game and also runs in the PC simulator (sim/).
//
// Serial (115200): INFO, LIGHT <0-100>, FPS ON|OFF, BOT ON|OFF (the computer plays)
#define DOOM_VERSION "1.0"

#include <Preferences.h>
#include <esp_heap_caps.h>
#include "board.h"
#include "globe.h"
#include "game.h"

// ---------- input task: touch + knob switch, 100 times a second ----------
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static struct {
  float dx = 0, dy = 0;     // drag since last frame (px)
  bool touching = false;
  int taps = 0, tapX = 0, tapY = 0;
  int presses = 0, holds = 0;
  bool held = false;        // knob down
  bool heldUsed = false;    // ... and turned (brightness) or already a hold: its release is no press
} in;

static void inputTask(void *) {
  bool was = false, moved = false, btn = false, btnRaw = false;
  int lx = 0, ly = 0, sx = 0, sy = 0;
  uint32_t downAt = 0, btnChange = 0, btnDown = 0;
  for (;;) {
    int x, y;
    const bool t = board::touch(x, y);
    const uint32_t now = millis();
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
    } else if (was && !moved && now - downAt < 350 && !btn) {   // a tap: aim there
      portENTER_CRITICAL(&mux); in.taps++; in.tapX = sx; in.tapY = sy; portEXIT_CRITICAL(&mux);
    }
    portENTER_CRITICAL(&mux); in.touching = t && moved; portEXIT_CRITICAL(&mux);
    was = t;

    const bool b = board::knobPressed();
    if (b != btnRaw) { btnRaw = b; btnChange = now; }
    if (btnRaw != btn && now - btnChange >= 25) {
      btn = btnRaw;
      portENTER_CRITICAL(&mux);
      if (btn) { in.held = true; in.heldUsed = false; btnDown = now; }
      else {
        if (!in.heldUsed) in.presses++;
        in.held = false;
      }
      portEXIT_CRITICAL(&mux);
    }
    if (btn && now - btnDown >= 700) {   // held: the world report
      portENTER_CRITICAL(&mux);
      if (!in.heldUsed) { in.heldUsed = true; in.holds++; }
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

// ---------- state ----------
static Preferences prefs;
static int brightness = 85;
static bool showFps = false, bot = false;
static float fps = 0, renderMs = 0, fullMs = 0;   // draw time: all frames / full-quality frames
static uint32_t labelUntil = 0, saveAt = 0, movingUntil = 0;
static char label[24] = "";

static void *psram(size_t n) { return heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); }

// ---------- serial commands ----------
static const char *stateName(int s) { static const char *n[] = {"TITLE", "PLAYING", "REPORT", "WON", "LOST"}; return s >= 0 && s < 5 ? n[s] : "?"; }
static void command(String s) {
  s.trim();
  s.toUpperCase();
  if (s == "INFO") {
    const game::Stats &st = game::stats();
    Serial.printf("INFO: DOOMSDAY.EXE %s · %s · %.0fM of %.0fM alive · ARK %.0f%% · %.1f fps (draw %.0f ms, full quality %.0f ms) · light %d%% · best %u s · %s · free PSRAM %u KB\n",
                  DOOM_VERSION, stateName(st.state), st.pop, st.pop0, st.ark, fps, renderMs, fullMs, brightness, (unsigned)game::best(),
                  board::status(), (unsigned)(ESP.getFreePsram() / 1024));
  } else if (s.startsWith("LIGHT ")) {
    brightness = constrain(s.substring(6).toInt(), 5, 100); board::backlight(brightness); saveAt = millis() + 1500; Serial.println("OK");
  } else if (s == "FPS ON" || s == "FPS OFF") {
    showFps = s == "FPS ON"; Serial.println("OK");
  } else if (s == "BOT ON" || s == "BOT OFF") {
    bot = s == "BOT ON"; Serial.println("OK");
  } else if (s.length()) {
    Serial.println("ERR commands: INFO, LIGHT <0-100>, FPS ON|OFF, BOT ON|OFF");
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

static void screenText(const char *a, const char *b, const char *c, uint32_t col = 0xFFB060) {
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
    Serial.printf("DOOMSDAY.EXE: %s %s %s · %s\n", a, b, c, board::status());
    for (int i = 0; i < 20; i++) {
      while (Serial.available()) {
        static String l;
        char ch = Serial.read();
        if (ch == '\n' || ch == '\r') {
          l.trim(); l.toUpperCase();
          if (l == "INFO") Serial.printf("INFO: DOOMSDAY.EXE %s · %s %s %s · %s\n", DOOM_VERSION, a, b, c, board::status());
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
  Serial.setTxTimeoutMs(0);
  delay(50);
  Serial.printf("\nDOOMSDAY.EXE %s for the ELECROW 2.1\" knob\n", DOOM_VERSION);
  prefs.begin("doom", false);
  brightness = prefs.getUChar("light", 85);
  game::setBest(prefs.getULong("best", 0));
  const bool ok = board::begin();
  Serial.printf("board: %s\n", board::status());
  if (!ok) {
    for (;;) { Serial.printf("DOOMSDAY.EXE: the screen didn't start · %s\n", board::status()); delay(2000); }
  }
  screenText("DOOMSDAY.EXE", "LOADING THE WORLD", nullptr);
  delay(200);
  board::screenOn(brightness);
  uint32_t texSize = 0;
  const uint8_t *tex = board::mapTextures(texSize);
  if (!tex || !globe::setTextures(tex)) fatal("NO MAP DATA", "FLASH DOOMSDAY.EXE AGAIN", "AT ERROR.BLUE/KNOB");
  const uint32_t earthBytes = ((const TexHeader *)tex)->moonOff;   // the Earth part, faster from PSRAM
  uint8_t *copy = (uint8_t *)psram(earthBytes);
  if (copy) {
    for (uint32_t o = 0; o < earthBytes; o += 65536) memcpy(copy + o, tex + o, earthBytes - o < 65536 ? earthBytes - o : 65536);
    globe::useCopy(copy, earthBytes);
  }
  if (!game::begin(copy ? copy : tex, psram)) fatal("OUT OF MEMORY", "FOR THE DAMAGE MAP", nullptr);
  Serial.printf("map data: %u KB, Earth in %s · free PSRAM %u KB\n", (unsigned)(texSize / 1024), copy ? "PSRAM" : "flash", (unsigned)(ESP.getFreePsram() / 1024));
  goSem = xSemaphoreCreateBinary();
  doneSem = xSemaphoreCreateBinary();
  xTaskCreatePinnedToCore(workerTask, "draw0", 4096, nullptr, 2, nullptr, 0);
  xTaskCreatePinnedToCore(inputTask, "input", 4096, nullptr, 3, nullptr, 1);
}

void loop() {
  static uint32_t last = micros(), fpsT = millis(), fpsN = 0;
  static int32_t encLast = board::knobCount(), encAcc = 0;
  serialPoll();
  const uint32_t nowUs = micros(), now = millis();
  float dt = (nowUs - last) * 1e-6f;
  last = nowUs;
  if (dt > 0.1f) dt = 0.1f;

  // ----- input -----
  game::Input gi;
  bool held;
  portENTER_CRITICAL(&mux);
  gi.dx = in.dx; gi.dy = in.dy; in.dx = in.dy = 0;
  gi.touching = in.touching;
  gi.tap = in.taps > 0; gi.tapX = in.tapX; gi.tapY = in.tapY; in.taps = 0;
  gi.press = in.presses > 0; in.presses = 0;
  gi.hold = in.holds > 0; in.holds = 0;
  held = in.held;
  portEXIT_CRITICAL(&mux);
  const int32_t e = board::knobCount();
  int32_t de = e - encLast;
  encLast = e;
  if (de && held) {   // hold + turn: brightness
    portENTER_CRITICAL(&mux); in.heldUsed = true; portEXIT_CRITICAL(&mux);
    brightness = constrain(brightness + de * 2, 5, 100);
    board::backlight(brightness);
    snprintf(label, sizeof label, "LIGHT %d%%", brightness);
    labelUntil = now + 1200;
    saveAt = now + 1500;
    de = 0;
  }
  encAcc += de;   // one dial step per detent (2 counts)
  while (encAcc >= 2) { gi.turn++; encAcc -= 2; }
  while (encAcc <= -2) { gi.turn--; encAcc += 2; }
  if (bot) game::robot(gi, dt);
  game::update(dt, gi);
  if (game::bestChanged()) saveAt = now + 500;
  if (saveAt && now > saveAt) {
    if (prefs.getUChar("light", 85) != brightness) prefs.putUChar("light", brightness);
    if (prefs.getULong("best", 0) != game::best()) prefs.putULong("best", game::best());
    saveAt = 0;
  }

  // ----- draw: both cores, into the back buffer -----
  uint16_t *fb = board::back();
  const uint32_t t0 = micros();
  globe::View v = game::view();
  // while a finger drags the world, shade every other pixel if full quality is slow (it catches up when let go)
  if (gi.touching) movingUntil = now + 250;
  v.fast = (int32_t)(movingUntil - now) > 0 && (fullMs == 0 || fullMs > 34);
  if (game::drawGlobe()) {
    globe::prepare(v);
    target = fb;
    nextRow = 0;
    xSemaphoreGive(goSem);
    drawShare(1);
    xSemaphoreTake(doneSem, portMAX_DELAY);
    globe::post(fb);
  }
  game::overlay(fb);
  if ((int32_t)(labelUntil - now) > 0) {
    const float a = (labelUntil - now) / 600.0f;
    globe::text(fb, label, 240, 150, 3, 0xFFFFFF, a > 1 ? 1 : a);
  }
  if (showFps) {
    char s[24];
    snprintf(s, sizeof s, "%.1f FPS", fps);
    globe::text(fb, s, 240, 130, 2, 0xD8F0C0, 1);
  }
  const float ms = (micros() - t0) / 1000.0f;
  renderMs += (ms - renderMs) * 0.1f;
  if (!v.fast && game::drawGlobe()) fullMs = fullMs == 0 ? ms : fullMs + (ms - fullMs) * 0.1f;
  int sx, sy;
  game::shake(sx, sy);
  board::present(sx, sy);

  fpsN++;
  if (now - fpsT >= 2000) {
    fps = fpsN * 1000.0f / (now - fpsT);
    fpsN = 0; fpsT = now;
    const game::Stats &st = game::stats();
    Serial.printf("fps %.1f · draw %.0f ms · %s · %.0fM alive · ARK %.0f%%\n", fps, renderMs, stateName(st.state), st.pop, st.ark);
  }
}
