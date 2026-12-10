// RLCD-MUSIC (MUSIC.EXE): a music visualizer for the Waveshare ESP32-S3-RLCD-4.2 that knows what your iPhone plays.
// Flash it with Chrome at error.blue/rlcd.
//
// Phone:   Bluetooth LE: a media remote (HID, so the iPhone lists it) + Apple Media Service (ams.cpp).
//          Pair once: iPhone Settings > Bluetooth > RLCD MUSIC (under OTHER DEVICES) > Pair.
//          Then any app's song (title, artist, album, length, where it is) comes to the board, and BOOT is play/pause.
// Sound:   the board's two microphones, as in VISUAL.EXE (analysis.cpp): bands, levels and beats move the pictures.
// Scenes:  scenes.cpp, 13 of them; the title is high-resolution word art that the particles bump into.
// Speaker: songs from the phone over WiFi (stream.cpp): the board serves a player page at http://<its IP>/
//          (http://rlcd-music.local/); pick songs there and they play here, the pictures follow them.
// Buttons: KEY click = next scene, KEY hold = AUTO (a new scene every 30 s and with every new song),
//          BOOT click = play / pause (the player page's song, or the phone's), BOOT hold = next song.
// USB:     115200 baud, one command per line: HELLO, SCENE <1-24>, NEXT, AUTO 0|1, PAPER 0|1, HUD 0|1, GAIN <0-37>,
//          PLAY, PAUSE, TOGGLE, SKIP, BACK, FORGET, TRACK <title>|<artist>|<seconds> (without a phone), INFO,
//          SCAN (WiFi networks), WIFI <name><TAB><password> / WIFI OFF, VOL <0-100> (the speaker).
//
// Board: ESP32S3 Dev Module, USB CDC On Boot: Enabled, Flash Size: 16MB, PSRAM: OPI,
//        Partition Scheme: 16M Flash (3MB APP/9.9MB FATFS). Library: NimBLE-Arduino 2.x.
#include <Arduino.h>
#include <Preferences.h>
#include "gfx.h"
#include "rlcd.h"
#include "analysis.h"
#include "scenes.h"
#include "battery.h"
#include "ams.h"
#include "stream.h"
#include "wifi.h"
#include "qrcode.h"
#include <WiFi.h>
#include "src/ExternLib/codec_board/codec_board.h"
#include "src/ExternLib/codec_board/codec_init.h"

#define MUSIC_VERSION "1.3"

static const int PIN_BOOT = 0, PIN_KEY = 18;
static const int SAMPLE_RATE = 16000;
static const uint32_t AUTO_EVERY_MS = 30000, HUD_MS = 2500;

static Preferences prefs;
static int scene = 0;
static bool autoOn = true, paper = false, hudPinned = false;
static float gainDb = 30;
static uint32_t sceneAt = 0, hudUntil = 0;

// a track typed over USB (for trying it out without a phone)
static Track manual;
static bool manualOn = false;
static uint32_t manualAt = 0;

// ---------------------------------------------------------------- sound (as VISUAL.EXE)

static Analyzer analyzer;
static AudioFrame shared;
static SemaphoreHandle_t lock;
static esp_codec_dev_handle_t rec = nullptr, play = nullptr;
static bool micOk = false;
static volatile uint32_t lastSound = 0;

static void soundTask(void*) {
  static int16_t buf[256 * 2];
  for (;;) {
    if (esp_codec_dev_read(rec, buf, sizeof buf) == ESP_CODEC_DEV_OK) {
      lastSound = millis();
      if (!stream::active()) {  // (while the phone plays through the speaker, the pictures follow that instead)
        xSemaphoreTake(lock, portMAX_DELAY);
        if (analyzer.push(buf, 256)) shared = analyzer.f;
        xSemaphoreGive(lock);
      }
    } else {
      vTaskDelay(pdMS_TO_TICKS(20));
    }
  }
}

static bool soundBegin() {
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
    esp_codec_dev_set_out_vol(play, 100);  // (the volume is set in software, as RADIO.EXE / VOYAGE.EXE do)
    esp_codec_dev_set_out_mute(play, false);
  }
  if (esp_codec_dev_open(rec, &fs) != ESP_CODEC_DEV_OK) return false;
  esp_codec_dev_set_in_gain(rec, gainDb);
  analyzer.begin(SAMPLE_RATE);
  xTaskCreatePinnedToCore(soundTask, "sound", 8192, nullptr, 5, nullptr, 0);
  return true;
}

// ---------------------------------------------------------------- scenes

static void setScene(int s, bool save = true) {
  scene = ((s % SC_COUNT) + SC_COUNT) % SC_COUNT;
  sceneAt = millis();
  hudUntil = millis() + HUD_MS;
  if (save) prefs.putInt("scene", scene);
}

static void setAuto(bool on) {
  autoOn = on;
  prefs.putBool("auto", autoOn);
  sceneAt = millis();
  hudUntil = millis() + HUD_MS;
}

// what the speaker plays from the phone goes to the pictures too
static void feedStream(const int16_t* lr, int frames) {
  xSemaphoreTake(lock, portMAX_DELAY);
  if (analyzer.push(lr, frames)) shared = analyzer.f;
  xSemaphoreGive(lock);
}

static void currentTrack(Track& tr) {
  if (stream::track(tr)) return;  // a song from the player page comes first
  ams::snapshot(tr);
  if (manualOn && tr.link != 2) {
    uint8_t link = tr.link;
    tr = manual;
    tr.link = 2;
    tr.playing = true;
    tr.elapsed = (millis() - manualAt) / 1000.0f;
    if (tr.duration > 1 && tr.elapsed > tr.duration) { manualAt = millis(); tr.elapsed = 0; }
    (void)link;
  }
}

// ---------------------------------------------------------------- USB commands

static void say(bool ok) { Serial.println(ok ? "OK" : "ERR NO PHONE"); }

static void handleLine(String s) {
  String raw = s;  // (WIFI keeps its password exactly as sent)
  while (raw.length() && raw[0] == ' ') raw.remove(0, 1);
  s.trim();
  if (!s.length()) return;
  int sp = s.indexOf(' ');
  String c = sp < 0 ? s : s.substring(0, sp);
  String arg = sp < 0 ? String() : s.substring(sp + 1);
  c.toUpperCase();
  if (c == "HELLO" || c == "VER" || c == "?") {
    Serial.println("RLCD-MUSIC " MUSIC_VERSION);
  } else if (c == "SCENE" || c == "MODE") {
    int m = arg.toInt();
    if (m < 1 || m > SC_COUNT) { Serial.println("ERR SCENE"); return; }
    setScene(m - 1);
    Serial.printf("OK SCENE %d %s\n", scene + 1, sceneName(scene));
  } else if (c == "NEXT") {
    setScene(scene + 1);
    Serial.printf("OK SCENE %d %s\n", scene + 1, sceneName(scene));
  } else if (c == "AUTO") {
    setAuto(arg.toInt() != 0);
    Serial.println("OK AUTO");
  } else if (c == "PAPER") {
    paper = arg.toInt() != 0;
    prefs.putBool("paper", paper);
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
  } else if (c == "PLAY") say(ams::command(ams::PLAY));
  else if (c == "PAUSE") say(ams::command(ams::PAUSE));
  else if (c == "TOGGLE") say(ams::command(ams::TOGGLE));
  else if (c == "SKIP") say(ams::command(ams::NEXT));
  else if (c == "BACK") say(ams::command(ams::PREV));
  else if (c == "FORGET") {
    ams::forget();
    Serial.println("OK FORGET");
  } else if (c == "SCAN") {
    wifi::scan();
  } else if (c == "WIFI") {  // WIFI <name><TAB><password>  /  WIFI OFF
    if (arg == "OFF") { wifi::forget(); Serial.println("WIFI: off (forgotten)"); return; }
    String a2 = raw.substring(raw.indexOf(' ') + 1);
    int tab = a2.indexOf('\t');
    String n = tab < 0 ? a2 : a2.substring(0, tab), p = tab < 0 ? String() : a2.substring(tab + 1);
    n.trim();
    if (!n.length()) { Serial.println("WIFI: ERR no name"); return; }
    Serial.printf("WIFI: saved, joining %s\n", n.c_str());
    wifi::set(n, p);
  } else if (c == "VOL") {
    stream::setVol(arg.toInt());
    prefs.putInt("vol", stream::vol());
    Serial.printf("OK VOL %d\n", stream::vol());
  } else if (c == "TRACK") {  // TRACK title|artist|seconds ; TRACK alone = stop
    if (!arg.length()) { manualOn = false; Serial.println("OK TRACK"); return; }
    Track t;
    int a = arg.indexOf('|'), b = a < 0 ? -1 : arg.indexOf('|', a + 1);
    String title = a < 0 ? arg : arg.substring(0, a);
    String artist = a < 0 ? String() : (b < 0 ? arg.substring(a + 1) : arg.substring(a + 1, b));
    strlcpy(t.title, title.c_str(), sizeof t.title);
    strlcpy(t.artist, artist.c_str(), sizeof t.artist);
    t.duration = b < 0 ? 200 : arg.substring(b + 1).toFloat();
    strlcpy(t.app, "USB", sizeof t.app);
    manual = t;
    manualOn = true;
    manualAt = millis();
    Serial.println("OK TRACK");
  } else if (c == "INFO") {
    wifi::info();
    {
      char b[64];
      battery::describe(b, sizeof b);
      Serial.printf("BATTERY %s\n", b);
    }
    Serial.printf("SPEAKER vol=%d page=%d playing=%d paused=%d heap=%u internal=%u\n", stream::vol(), stream::connected() ? 1 : 0,
                  stream::active() ? 1 : 0, stream::paused() ? 1 : 0, (unsigned)ESP.getFreeHeap(),
                  (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
    xSemaphoreTake(lock, portMAX_DELAY);
    AudioFrame a = shared;
    xSemaphoreGive(lock);
    Track tr;
    currentTrack(tr);
    Serial.printf("INFO v=%s scene=%d name=%s auto=%d paper=%d hud=%d mic=%d gain=%.1f level=%.2f bpm=%.0f bt=%s phone=%s\n",
                  MUSIC_VERSION, scene + 1, sceneName(scene), autoOn, paper, hudPinned, micOk, gainDb, a.level, a.bpm,
                  ams::status(), tr.phone);
    Serial.printf("SONG playing=%d t=%.0f/%.0f app=%s | %s | %s | %s\n", tr.playing, tr.elapsed, tr.duration, tr.app, tr.title,
                  tr.artist, tr.album);
  } else {
    Serial.println("ERR ?");
  }
}

static void pollSerial() {
  static String line;
  while (Serial.available()) {
    char ch = (char)Serial.read();
    if (ch == '\n') { handleLine(line); line = ""; }
    else if (ch != '\r' && line.length() < 300) line += ch;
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
    case 1: setScene(scene + 1); break;
    case 2: setAuto(!autoOn); break;
  }
  switch (pollButton(bootBtn)) {
    case 1: if (stream::connected()) stream::togglePause(); else ams::command(ams::TOGGLE); hudUntil = millis() + HUD_MS; break;
    case 2: ams::command(ams::NEXT); hudUntil = millis() + HUD_MS; break;
  }
}

// ---------------------------------------------------------------- start and run

static void bootScreen(bool mic) {
  char l[4][44];
  snprintf(l[0], 44, "RLCD 400x300 ST7305 ........ OK");
  snprintf(l[1], 44, "MICS ES7210 2CH 16kHz ...... %s", mic ? "OK" : "--");
  snprintf(l[2], 44, "BLUETOOTH LE \"RLCD MUSIC\" .. OK");
  snprintf(l[3], 44, "PSRAM %uK ................ OK", (unsigned)(ESP.getPsramSize() / 1024));
  const char* lines[] = {"ERROR-BIOS 1.0  (C) error.blue", "", l[0], l[1], l[2], l[3], "", "C:\\>MUSIC.EXE"};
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

  prefs.begin("music", false);
  scene = prefs.getInt("scene", 0) % SC_COUNT;
  autoOn = prefs.getBool("auto", true);
  paper = prefs.getBool("paper", false);
  hudPinned = prefs.getBool("hud", false);
  gainDb = prefs.getFloat("gain", 30);

  rlcd::begin(20000000);
  battery::begin(4);
  micOk = soundBegin();
  stream::begin(play, feedStream);
  stream::setVol(prefs.getInt("vol", 70));
  ams::begin("RLCD MUSIC");
  wifi::begin(prefs);
  bootScreen(micOk);
  setScene(scene, false);
  Serial.println("RLCD-MUSIC " MUSIC_VERSION " READY");
}

// ---------------------------------------------------------------- "play from your phone": the address and a QR code

static uint8_t qrMod[57 * 57];
static int qrN = 0;
static String qrFor;

static void qrTake(esp_qrcode_handle_t q) {
  int n = esp_qrcode_get_size(q);
  if (n > 57) n = 57;
  qrN = n;
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; x++) qrMod[y * 57 + x] = esp_qrcode_get_module(q, x, y) ? 1 : 0;
}

static void playerPanel() {
  String url = "http://" + wifi::ip() + "/";
  if (url != qrFor) {
    qrFor = url;
    qrN = 0;
    esp_qrcode_config_t c = {};
    c.display_func = qrTake;
    c.max_qrcode_version = 6;
    c.qrcode_ecc_level = ESP_QRCODE_ECC_LOW;
    esp_qrcode_generate(&c, url.c_str());
  }
  gfx::fill(0, 176, gfx::W, gfx::H - 176, false);
  if (qrN) {  // dark modules on a light square (in PAPER the screen flips, so flip them back)
    const int m = qrN <= 25 ? 4 : 3, size = (qrN + 2) * m, x0 = 6, y0 = gfx::H - 4 - size;
    gfx::fill(x0, y0, size, size, !paper);
    for (int y = 0; y < qrN; y++)
      for (int x = 0; x < qrN; x++)
        if (qrMod[y * 57 + x]) gfx::fill(x0 + (x + 1) * m, y0 + (y + 1) * m, m, m, paper);
  }
  const int tx = 128;
  gfx::textPx(tx, 184, "PLAY SONGS FROM YOUR PHONE");
  gfx::textPx(tx, 202, "ON THIS SPEAKER:");
  String l1 = "1. PHONE ON WIFI " + WiFi.SSID();
  if (l1.length() > 33) l1 = l1.substring(0, 33);
  gfx::textSmall(tx, 226, l1.c_str(), true);
  gfx::textSmall(tx, 240, "2. SCAN THE CODE OR OPEN", true);
  gfx::textPx(tx, 254, url.c_str());
  gfx::textSmall(tx, 276, "   OR rlcd-music.local", true);
}

void loop() {
  static AudioFrame a;
  static Track tr;
  static uint32_t lastUs = micros(), songChanges = 0, songAt = 0;
  static char lastTitle[160] = "";
  static float t = 0;

  pollSerial();
  pollButtons();
  battery::update();
  static int batSent = -1;
  if (battery::percent() != batSent) {
    batSent = battery::percent();
    ams::setBattery(batSent);
  }
  wifi::loop();
  if (wifi::online()) stream::serve();
  {  // the player page can pick the pictures too
    int s2 = stream::takeScene();
    if (s2 >= 0 && s2 < SC_COUNT) setScene(s2);
    int a2 = stream::takeAuto();
    if (a2 >= 0) setAuto(a2 != 0);
    stream::tell(scene, autoOn, sceneName(scene));
  }

  uint32_t nowUs = micros();
  float dt = (nowUs - lastUs) / 1e6f;
  lastUs = nowUs;
  t += dt;

  xSemaphoreTake(lock, portMAX_DELAY);
  a = shared;
  xSemaphoreGive(lock);
  if (millis() - lastSound > 1000) a.live = false;

  currentTrack(tr);
  if (strcmp(tr.title, lastTitle)) {  // a new song
    strlcpy(lastTitle, tr.title, sizeof lastTitle);
    songAt = millis();
    songChanges++;
    if (tr.title[0]) Serial.printf("SONG %s | %s\n", tr.title, tr.artist);
    if (autoOn && songChanges > 1 && tr.title[0]) setScene(scene + 1 + (int)(esp_random() % (SC_COUNT - 1)), false);
  }
  if (autoOn && millis() - sceneAt > AUTO_EVERY_MS) setScene(scene + 1, false);

  if (stream::active()) a.live = true;
  sceneDraw(scene, a, tr, t, dt);
  if (scene != SC_NOW) toastDraw(tr, (millis() - songAt) / 1000.0f);
  else if (wifi::online() && !stream::connected() && (!tr.title[0] || !tr.playing)) playerPanel();
  if (hudPinned || (int32_t)(hudUntil - millis()) > 0 || !micOk) {
    HudInfo h;
    h.scene = scene; h.autoOn = autoOn; h.micOk = micOk; h.level = a.level; h.link = tr.link;
    hudDraw(h);
  } else {
    batteryDraw(scene);
  }
  rlcd::show(paper);

  uint32_t spent = (micros() - nowUs) / 1000;  // about 40 frames a second at most
  if (spent < 25) delay(25 - spent);
}
