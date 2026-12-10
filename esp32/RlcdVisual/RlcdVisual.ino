// RLCD-VISUAL (VISUAL.EXE): sound visualizers and demo-style animations for the Waveshare ESP32-S3-RLCD-4.2.
// Flash it with Chrome at error.blue/rlcd.
//
// Sound:   the board's two microphones (ES7210), 16 kHz, read with Waveshare's own codec code (src/ExternLib).
//          analysis.cpp turns it into bands, a waveform, levels and beats; fx.cpp draws 12 modes from that.
// Buttons: KEY click = next mode, KEY hold = AUTO (a new mode every 20 s) on/off,
//          BOOT click = PAPER (dark on light) / DOS (light on dark), BOOT hold = keep the top bar on.
// USB:     115200 baud, one command per line: HELLO, MODE <1-12>, NEXT, AUTO 0|1, PAPER 0|1, HUD 0|1, GAIN <0-37>, INFO.
//
// Board: ESP32S3 Dev Module, USB CDC On Boot: Enabled, Flash Size: 16MB, PSRAM: OPI,
//        Partition Scheme: 16M Flash (3MB APP/9.9MB FATFS).
#include <Arduino.h>
#include <Preferences.h>
#include "gfx.h"
#include "rlcd.h"
#include "analysis.h"
#include "fx.h"
#include "battery.h"
#include "src/ExternLib/codec_board/codec_board.h"
#include "src/ExternLib/codec_board/codec_init.h"

#define VISUAL_VERSION "1.1"

static const int PIN_BOOT = 0, PIN_KEY = 18;
static const int SAMPLE_RATE = 16000;
static const uint32_t AUTO_EVERY_MS = 20000, HUD_MS = 2500;

static Preferences prefs;
static int mode = 0;
static bool autoOn = true, paper = false, hudPinned = false;
static float gainDb = 30;
static uint32_t modeAt = 0, hudUntil = 0;

// ---------------------------------------------------------------- sound

static Analyzer analyzer;
static AudioFrame shared;          // the newest analysis, written by the sound task
static SemaphoreHandle_t lock;
static esp_codec_dev_handle_t rec = nullptr, play = nullptr;
static bool micOk = false;
static volatile uint32_t lastSound = 0;

static void soundTask(void*) {
  static int16_t buf[256 * 2];
  for (;;) {
    if (esp_codec_dev_read(rec, buf, sizeof buf) == ESP_CODEC_DEV_OK) {
      lastSound = millis();
      if (analyzer.push(buf, 256)) {
        xSemaphoreTake(lock, portMAX_DELAY);
        shared = analyzer.f;
        xSemaphoreGive(lock);
      }
    } else {
      vTaskDelay(pdMS_TO_TICKS(20));
    }
  }
}

static bool soundBegin() {
  // the same set-up as Waveshare's 07_Audio_Test for this board (ES8311 out, ES7210 in, one I2S port)
  set_codec_board_type("S3_RLCD_4_2");
  codec_init_cfg_t cfg = {};
  cfg.in_mode = CODEC_I2S_MODE_TDM;
  cfg.out_mode = CODEC_I2S_MODE_TDM;
  cfg.in_use_tdm = false;
  cfg.reuse_dev = false;
  if (init_codec(&cfg) != 0) return false;
  play = get_playback_handle();
  rec = get_record_handle();
  if (!rec) return false;
  esp_codec_dev_sample_info_t fs = {};
  fs.sample_rate = SAMPLE_RATE;
  fs.channel = 2;
  fs.bits_per_sample = 16;
  if (play) {
    esp_codec_dev_open(play, &fs);
    esp_codec_dev_set_out_vol(play, 0);
    esp_codec_dev_set_out_mute(play, true);
  }
  if (esp_codec_dev_open(rec, &fs) != ESP_CODEC_DEV_OK) return false;
  esp_codec_dev_set_in_gain(rec, gainDb);
  analyzer.begin(SAMPLE_RATE);
  xTaskCreatePinnedToCore(soundTask, "sound", 8192, nullptr, 5, nullptr, 0);
  return true;
}

// ---------------------------------------------------------------- modes

static void setMode(int m, bool save = true) {
  mode = ((m % FX_COUNT) + FX_COUNT) % FX_COUNT;
  modeAt = millis();
  hudUntil = millis() + HUD_MS;
  if (save) prefs.putInt("mode", mode);
}

static void setAuto(bool on) {
  autoOn = on;
  prefs.putBool("auto", autoOn);
  modeAt = millis();
  hudUntil = millis() + HUD_MS;
}

static void setPaper(bool on) {
  paper = on;
  prefs.putBool("paper", paper);
}

// ---------------------------------------------------------------- USB commands

static void handleLine(String s) {
  s.trim();
  if (!s.length()) return;
  int sp = s.indexOf(' ');
  String c = sp < 0 ? s : s.substring(0, sp);
  String arg = sp < 0 ? String() : s.substring(sp + 1);
  c.toUpperCase();
  if (c == "HELLO" || c == "VER" || c == "?") {
    Serial.println("RLCD-VISUAL " VISUAL_VERSION);
  } else if (c == "MODE") {
    int m = arg.toInt();
    if (m < 1 || m > FX_COUNT) { Serial.println("ERR MODE"); return; }
    setMode(m - 1);
    Serial.printf("OK MODE %d %s\n", mode + 1, fxName(mode));
  } else if (c == "NEXT") {
    setMode(mode + 1);
    Serial.printf("OK MODE %d %s\n", mode + 1, fxName(mode));
  } else if (c == "AUTO") {
    setAuto(arg.toInt() != 0);
    Serial.println("OK AUTO");
  } else if (c == "PAPER") {
    setPaper(arg.toInt() != 0);
    Serial.println("OK PAPER");
  } else if (c == "HUD") {
    hudPinned = arg.toInt() != 0;
    prefs.putBool("hud", hudPinned);
    Serial.println("OK HUD");
  } else if (c == "GAIN") {
    float g = arg.toFloat();
    if (g < 0 || g > 37.5f) { Serial.println("ERR GAIN"); return; }
    gainDb = g;
    prefs.putFloat("gain", gainDb);
    if (rec) esp_codec_dev_set_in_gain(rec, gainDb);
    Serial.println("OK GAIN");
  } else if (c == "INFO") {
    xSemaphoreTake(lock, portMAX_DELAY);
    AudioFrame a = shared;
    xSemaphoreGive(lock);
    Serial.printf("INFO v=%s mode=%d name=%s auto=%d paper=%d hud=%d mic=%d gain=%.1f level=%.2f bass=%.2f bpm=%.0f beats=%u\n",
                  VISUAL_VERSION, mode + 1, fxName(mode), autoOn, paper, hudPinned, micOk, gainDb, a.level, a.bass, a.bpm,
                  (unsigned)a.beats);
    char b[64];
    battery::describe(b, sizeof b);
    Serial.printf("BATTERY %s\n", b);
  } else {
    Serial.println("ERR ?");
  }
}

static void pollSerial() {
  static String line;
  while (Serial.available()) {
    char ch = (char)Serial.read();
    if (ch == '\n') { handleLine(line); line = ""; }
    else if (ch != '\r' && line.length() < 120) line += ch;
  }
}

// ---------------------------------------------------------------- buttons

struct Button {
  int pin;
  bool down = false, held = false;
  uint32_t t0 = 0;
};
static Button keyBtn{PIN_KEY}, bootBtn{PIN_BOOT};

static int pollButton(Button& b) {  // 1 = click, 2 = held 0.7 s
  bool d = digitalRead(b.pin) == LOW;
  uint32_t now = millis();
  if (d && !b.down) { b.down = true; b.held = false; b.t0 = now; return 0; }
  if (d && b.down && !b.held && now - b.t0 > 700) { b.held = true; return 2; }
  if (!d && b.down) { b.down = false; if (!b.held && now - b.t0 > 30) return 1; }
  return 0;
}

static void pollButtons() {
  switch (pollButton(keyBtn)) {
    case 1: setMode(mode + 1); break;
    case 2: setAuto(!autoOn); break;
  }
  switch (pollButton(bootBtn)) {
    case 1: setPaper(!paper); break;
    case 2:
      hudPinned = !hudPinned;
      prefs.putBool("hud", hudPinned);
      hudUntil = millis() + HUD_MS;
      break;
  }
}

// ---------------------------------------------------------------- start and run

static void bootScreen(bool mic) {
  char l[3][40];
  snprintf(l[0], 40, "RLCD 400x300 ST7305 ........ OK");
  snprintf(l[1], 40, "MICS ES7210 2CH 16kHz ...... %s", mic ? "OK" : "--");
  snprintf(l[2], 40, "PSRAM %uK ................ OK", (unsigned)(ESP.getPsramSize() / 1024));
  const char* lines[] = {"ERROR-BIOS 1.0  (C) error.blue", "", l[0], l[1], l[2], "", "C:\\>VISUAL.EXE"};
  const int n = sizeof lines / sizeof lines[0];
  for (int i = 1; i <= n; i++) {
    gfx::clear(false);
    for (int k = 0; k < i; k++) gfx::text(0, k, lines[k]);
    gfx::cursor((int)strlen(lines[i - 1]), i - 1);
    rlcd::show(paper);
    delay(i == n ? 500 : 80);
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_KEY, INPUT_PULLUP);
  lock = xSemaphoreCreateMutex();

  prefs.begin("visual", false);
  mode = prefs.getInt("mode", 0) % FX_COUNT;
  autoOn = prefs.getBool("auto", true);
  paper = prefs.getBool("paper", false);
  hudPinned = prefs.getBool("hud", false);
  gainDb = prefs.getFloat("gain", 30);

  rlcd::begin(20000000);
  battery::begin(4);
  micOk = soundBegin();
  bootScreen(micOk);
  setMode(mode, false);
  Serial.println("RLCD-VISUAL " VISUAL_VERSION " READY");
}

void loop() {
  static AudioFrame a;
  static uint32_t lastUs = micros();
  static float t = 0;

  pollSerial();
  pollButtons();
  battery::update();

  uint32_t nowUs = micros();
  float dt = (nowUs - lastUs) / 1e6f;
  lastUs = nowUs;
  t += dt;

  xSemaphoreTake(lock, portMAX_DELAY);
  a = shared;
  xSemaphoreGive(lock);
  if (millis() - lastSound > 1000) a.live = false;

  if (autoOn && millis() - modeAt > AUTO_EVERY_MS) setMode(mode + 1, false);

  fxDraw(mode, a, t, dt);
  if (hudPinned || (int32_t)(hudUntil - millis()) > 0 || !micOk) {
    HudInfo h;
    h.mode = mode; h.autoOn = autoOn; h.micOk = micOk; h.paper = paper; h.level = a.level; h.version = VISUAL_VERSION;
    hudDraw(h);
  } else {
    batteryDraw(mode);
  }
  rlcd::show(paper);

  uint32_t spent = (micros() - nowUs) / 1000;  // about 40 frames a second at most
  if (spent < 25) delay(25 - spent);
}
