// HOME FRONT: a screen at home that shows one web app from error.blue, controlled from a phone at
// error.blue/thuisfront. Boards: ESP32-S3-LCD-1.47 (or 1.47B), the same board as pocket.DOS; or the
// ESP32-C6-Touch-AMOLED-1.8 (the build picks by chip: config.h).
//
//  - No WiFi yet (or none of the saved ones found): it makes the open WiFi HOMEFRONT-XXXX with a setup page
//    at http://192.168.4.1 where you pick your WiFi. It remembers up to 8 networks.
//  - Connected: it says CONNECTED for 3 seconds, then loads its web app from error.blue/thuisfront/dev.
//  - It remembers the last web app and its settings, and shows them again after a restart, also offline.
//  - BOOT button: press = info (name, WiFi, IP), hold 3 s = open the setup WiFi.
//  - C6 AMOLED: tap the screen = info (FOX: the fox goes there), tap twice = turn the picture a quarter,
//    hold 3 s = open the setup WiFi.
//
// Arduino IDE: board "ESP32S3 Dev Module", USB CDC On Boot: Enabled,
// Partition Scheme: Minimal SPIFFS (1.9MB APP with OTA/128KB SPIFFS) (two app slots: from 1.4 it updates itself over WiFi),
// PSRAM: OPI PSRAM. Libraries: ArduinoJson 7. Or put it on from the browser: error.blue/thuisfront/flash
// C6 AMOLED: board "ESP32C6 Dev Module", USB CDC On Boot: Enabled, Flash Size: 16MB, Partition Scheme: Minimal SPIFFS
// (photos and texts use the flash after the partitions: media.h). Or from the browser: error.blue/thuisfront/amoled/flash
#include <Arduino.h>
#include <WiFi.h>
#include <LittleFS.h>
#include "esp_mac.h"
#include <sys/time.h>
#include <time.h>
#include "config.h"
#include "lcd.h"
#include "screen.h"
#include "hf.h"
#include "motion.h"
#include "alarm.h"
#if HF_C6
#include "touch.h"
#include "media.h"
#endif
#if HF_RLCD
#include "battery.h"
#include "src/mp3/hfmp3.h"
#include "mbedtls/platform.h"
// TLS (the link to error.blue) takes its big buffers from PSRAM: the internal memory is for the speaker,
// the SD card and WiFi (with the MP3 player on it there was too little left for the connection: OFFLINE)
static void* tlsCalloc(size_t n, size_t sz) {
  void* p = n * sz >= 1024 ? heap_caps_calloc(n, sz, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) : nullptr;
  if (!p) p = heap_caps_calloc(n, sz, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!p) p = heap_caps_calloc(n, sz, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return p;
}
static void tlsFree(void* p) { heap_caps_free(p); }
#endif

static ScreenInfo info;
static uint32_t bootUntil = 0, infoUntil = 0, lastFrame = 0, t0Text = 0, frames = 0, fpsAt = 0, setupForcedAt = 0;
static int lastBl = -1, lastLed = -1;
static String textKey;
static char bootLines[12][40];
static const char* bootPtr[12];
static int bootN = 0;

static void led(uint8_t r, uint8_t g, uint8_t b) {
  int v = r << 16 | g << 8 | b;
  if (v == lastLed) return;
  lastLed = v;
#if PIN_RGB >= 0
  rgbLedWrite(PIN_RGB, r, g, b);
#endif
}

// CHAT and back. C6 AMOLED: two buttons on the side: LEFT = COMM CHAT, RIGHT = back to the photo or text that was
// on before it. Which one is left depends on how the picture is turned: with the picture sideways and the buttons on
// top, BOOT is the left one (the setup page can swap them: "swapbtn"). S3 board: its one button opens the chat when a
// message waits, and goes back from the chat. RLCD board: KEY opens the chat and goes back from it. On the screen at once; error.blue does it too and tells the phones.
static uint8_t lastPicMode = M_TEXT;           // COMM's photo or text, before CHAT
#if HF_C6
static bool bootIsLeft() { bool l = lcdTurnNow() <= 1; return prefGet("swapbtn", "0") == "1" ? !l : l; }
#endif
static void sideButton(bool left, uint32_t now) {
  Serial.printf("BUTTON: %s\n", left ? "left: chat" : "right: back to the photo / text");
  xSemaphoreTake(G.lock, portMAX_DELAY);
  if (G.haveState) {
    G.st.app = APP_COMM; G.st.screen = true;
    G.st.comm.mode = left ? M_CHAT : lastPicMode;
  }
  strlcpy(G.modeReq, left ? "chat" : "back", sizeof(G.modeReq));
  xSemaphoreGive(G.lock);
  G.kb.open = false; G.kb.press = -1; infoUntil = 0;
#if HF_C6
  G.touchAt = now;                               // (wakes a dark COMM)
#endif
}

// ALARM ringing (or snoozed): BOOT click = snooze, hold 1.5 s = stop; RLCD: KEY = stop. True = the press was for the alarm.
static bool alarmButtons(uint32_t now) {
  static uint32_t aDown = 0, kDown = 0;
  static bool aHeld = false, mine = false;
  const bool ringing = alarmRinging(), any = ringing || alarmSnoozing();
  bool down = digitalRead(PIN_BUTTON) == LOW;
  if (down && !aDown) { aDown = now; aHeld = false; mine = any; }
  if (down && mine && !aHeld && now - aDown > 1500) { aHeld = true; alarmStop(); }
  if (!down && aDown) {
    bool was = mine;
    if (mine && !aHeld && now - aDown > 30 && ringing) alarmSnooze();
    aDown = 0; mine = false;
    if (was) return true;
  }
#if HF_RLCD
  bool key = digitalRead(PIN_KEY) == LOW;
  if (key && !kDown) kDown = now;
  if (!key && kDown) { bool k = any && now - kDown > 30; kDown = 0; if (k) { alarmStop(); return true; } }
  if (key && any) return true;
#else
  (void)kDown;
#endif
  return mine;
}

#if HF_RLCD
// the MP3 app on the screen: BOOT = play / pause, KEY = next song (hold BOOT 3 s = WiFi setup, as always)
static bool mp3Shown() {
  xSemaphoreTake(G.lock, portMAX_DELAY);
  bool on = G.haveState && G.st.app == APP_MP3 && G.st.screen;
  xSemaphoreGive(G.lock);
  return on;
}
#endif

static void button(uint32_t now) {
  if (alarmButtons(now)) return;
  static uint32_t downAt = 0;
  static bool held = false;
  bool down = digitalRead(PIN_BUTTON) == LOW;
  if (down && !downAt) { downAt = now; held = false; }
  if (down && downAt && !held && now - downAt > 3000) {
    held = true; G.wantSetup = true; setupForcedAt = now; infoUntil = 0;
    Serial.println("BUTTON: setup WiFi");
  }
  if (!down && downAt) {
#if HF_C6
    if (!held && now - downAt > 30) sideButton(bootIsLeft(), now);   // BOOT: one of the two side buttons
#else
    if (!held && now - downAt > 30) {            // the one button: CHAT when a message waits, back from the chat, else info
#if HF_RLCD
      if (mp3Shown() && !G.chatUnread) { mp3Button(false); downAt = 0; return; }
#endif
      if (G.chatShown) sideButton(false, now);
      else if (G.chatUnread) sideButton(true, now);
      else infoUntil = infoUntil > now ? 0 : now + 6000;
    }
#endif
    downAt = 0;
  }
#if HF_C6
  if (pwrKeyShort()) sideButton(!bootIsLeft(), now);                  // PWR: the other one
#endif
#if HF_RLCD
  // RLCD board: KEY = COMM CHAT, and from the chat back to the photo or text (BOOT does what it does on the S3)
  static uint32_t keyAt = 0;
  bool key = digitalRead(PIN_KEY) == LOW;
  if (key && !keyAt) keyAt = now;
  if (!key && keyAt) { if (now - keyAt > 30) { if (mp3Shown()) mp3Button(true); else sideButton(!G.chatShown, now); } keyAt = 0; }
#endif
}

#if HF_C6
// ---------------- the touch screen ----------------
static uint32_t tapAt = 0;
static int tapX = 0, tapY = 0;
static bool hasTouch = false;
static bool chatShown(int* csize = nullptr) {    // COMM CHAT is on the screen: a tap opens the keyboard there
  xSemaphoreTake(G.lock, portMAX_DELAY);
  bool on = G.haveState && G.st.app == APP_COMM && G.st.comm.mode == M_CHAT && G.st.screen;
  if (csize) *csize = G.st.comm.csize;
  xSemaphoreGive(G.lock);
  return on;
}
static void singleTap(uint32_t now) {
  if (lastBl == 0) return;                       // the screen was dark: the touch only woke it
  if (chatShown()) { G.kb.open = true; G.kb.press = -1; infoUntil = 0; return; }   // CHAT: write something
  int fx, fy;
  bool fox = false;
  xSemaphoreTake(G.lock, portMAX_DELAY);
  if (G.haveState && G.st.app == APP_FOX && G.st.screen && lcdToFb(tapX, tapY, &fx, &fy)) {   // FOX: go there
    foxFloorAt(fx, fy, &G.foxGoX, &G.foxGoZ); G.foxGoNew = true; fox = true;
  }
  xSemaphoreGive(G.lock);
  if (!fox) infoUntil = infoUntil > now ? 0 : now + 6000;
}
static void touch(uint32_t now) {
  static bool was = false, held = false, moved = false, onKeys = false;
  static uint32_t downAt = 0;
  static int sx = 0, sy = 0, scroll0 = 0, fy0 = -1;
  int x, y, fx, fy, csize = 1;
  bool d = touchRead(&x, &y);
  if (d) G.touchAt = now;
  {  // ALARM ringing: a tap snoozes, holding 1.5 s stops it
    static uint32_t aT = 0; static bool aMine = false, aDone = false;
    if (d && !was) { aT = now; aMine = alarmRinging() || alarmSnoozing(); aDone = false; }
    if (aMine) {
      if (d && !aDone && now - aT > 1500) { aDone = true; alarmStop(); }
      if (!d && was && !aDone && alarmRinging()) alarmSnooze();
      if (!d) aMine = false;
      was = d; tapAt = 0;
      return;
    }
  }
  const bool chat = chatShown(&csize);
  if (!chat && G.kb.open) { G.kb.open = false; G.kb.press = -1; }
  // the keyboard: touch, slide to the right key (it shows big above the finger), let go
  if (G.kb.open || onKeys) {
    if (d) { onKeys = true; G.kb.press = lcdToFb(x, y, &fx, &fy) ? kbKeyAt(G.kb, fx, fy) : -1; }
    else if (was) {
      const int p = G.kb.press;
      G.kb.press = -1; onKeys = false;
      if (p >= 0) {
        KbKey keys[48];
        kbKeys(G.kb, keys);
        char text[CHAT_LEN * 2 + 4];
        if (kbAct(G.kb, keys[p].c, text, sizeof(text))) {   // SEND
          xSemaphoreTake(G.lock, portMAX_DELAY);
          if (G.chatOutN < 2) strlcpy(G.chatOut[G.chatOutN++], text, sizeof(G.chatOut[0]));
          xSemaphoreGive(G.lock);
          Serial.printf("CHAT: sending %s\n", text);
        }
      }
    }
    was = d; tapAt = 0;
    return;
  }
  if (d && !was) {
    downAt = now; sx = x; sy = y; held = moved = false;
    scroll0 = G.chatScroll; fy0 = lcdToFb(x, y, &fx, &fy) ? fy : -1;
  }
  if (d && moved && chat && fy0 >= 0 && lcdToFb(x, y, &fx, &fy))   // CHAT: drag down for older messages
    G.chatScroll = constrain(scroll0 + (fy - fy0) / (csize == 2 ? 18 : 10), 0, 300);
  if (d) {
    if (abs(x - sx) > 30 || abs(y - sy) > 30) moved = true;
    if (!held && !moved && now - downAt > 3000) {
      held = true; G.wantSetup = true; setupForcedAt = now; infoUntil = 0; tapAt = 0;
      Serial.println("TOUCH: setup WiFi");
    }
  }
  if (!d && was && !held && !moved && now - downAt < 600) {
    if (tapAt && now - tapAt < 350) {            // a second tap: turn the picture a quarter
      tapAt = 0; infoUntil = 0;
      int t = (lcdTurnNow() + 1) & 3;
      prefSet("turn", String(t)); lcdTurn(t);
    } else { tapAt = now; tapX = sx; tapY = sy; }
  }
  if (tapAt && now - tapAt >= 350) { tapAt = 0; singleTap(now); }   // no second tap came
  was = d;
}

// COMM's colour picture: the photo, or the GIF's frame for this moment, decoded into G.big when it isn't there yet
// (under the lock: the network task doesn't change the photo meanwhile); video frames the network task put there.
static uint32_t planeVer = 0;
static int planeFrame = -1, planePal = -1;
static bool planeOk = false;
static void c6Media(const CommSet& c, uint32_t now, Media& md) {
  md = Media();
  if (!G.big) return;
  if (c.mode == M_PHOTO) {
    if (!G.pfN) return;
    int i = 0;
    if (G.pfN > 1 && G.pfTotal) {                // a GIF: the frame for now (it plays also with effects off)
      uint32_t t = (now - G.pfT0) % G.pfTotal;
      while (i < G.pfN - 1 && t >= G.pf[i].delay) { t -= G.pf[i].delay; i++; }
    }
    if (G.bigUse != BIG_PIC || planeVer != G.pfVer || planeFrame != i || planePal != c.ppal) {
      planeVer = G.pfVer; planeFrame = i; planePal = c.ppal;
      planeOk = jpegToBig(G.pf[i].jpg, G.pf[i].len, c.ppal);
      G.bigUse = BIG_PIC;
    }
    if (planeOk) md.photo = (const uint16_t*)G.big;
  } else if (c.mode == M_VIDEO || c.mode == M_BOTH) {
    if (G.bigUse == BIG_GREY) { md.gray = G.big; md.fw = G.fw; md.fh = G.fh; md.grayAt = G.frameAt; }
    else if (G.bigUse == BIG_VIDEO) { md.color = (const uint16_t*)G.big; md.colorAt = G.colorAt; }
  }
}
// the FOX draws its triangles in G.big (COMM's picture isn't needed meanwhile)
uint8_t* foxScratch(size_t n) {
  if (!G.big || n > (size_t)LCD_W * LCD_H) return nullptr;
  G.bigUse = BIG_FOX;
  return G.big;
}
#endif

// USB: a line "WIFI name<TAB>password" saves that WiFi and joins it (the Chrome flasher sends it after flashing);
// "INFO" prints how the board is doing
static void serialCmd() {
  static char line[160];
  static int n = 0;
  while (Serial.available()) {
    int c = Serial.read();
    if (c == '\r') continue;
    if (c != '\n') { if (n < (int)sizeof(line) - 1) line[n++] = (char)c; continue; }
    line[n] = 0; n = 0;
    if (!strncmp(line, "WIFI ", 5)) {
      char* ss = line + 5;
      char* pw = strchr(ss, '\t');
      if (pw) *pw++ = 0; else pw = (char*)"";
      if (*ss && strlen(ss) <= 32 && strlen(pw) <= 64) { netJoin(ss, pw); Serial.printf("WIFI: saved %s, joining it\n", ss); }
      else Serial.println("WIFI: that name or password is too long");
    } else if (!strcmp(line, "INFO")) {
      Serial.printf("INFO: %s v%s %s, WiFi %s %s, error.blue %s, heap %u KB (lowest %u KB), %d fps\n", G.id, HF_VERSION, HF_HW,
                    G.staUp ? G.wifi : "-", G.staUp ? G.ip : "", G.wsUp ? "online" : "offline", (unsigned)(ESP.getFreeHeap() >> 10),
                    (unsigned)(ESP.getMinFreeHeap() >> 10), G.renderFps);
    }
  }
}

void setup() {
  Serial.begin(115200);
#if HF_C6 || HF_RLCD
  Serial.setTxTimeoutMs(0);                      // USB plugged in but nobody reading: don't wait
#endif
  pinMode(PIN_BUTTON, INPUT_PULLUP);
#if HF_RLCD
  pinMode(PIN_KEY, INPUT_PULLUP);
  battery::begin(4);
  mbedtls_platform_set_calloc_free(tlsCalloc, tlsFree);
#endif
  G.lock = xSemaphoreCreateMutex();
  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_STA);              // the chip's own address (WiFi isn't started yet)
  snprintf(G.id, sizeof(G.id), "HF-%02X%02X%02X", mac[3], mac[4], mac[5]);
  snprintf(G.ap, sizeof(G.ap), HF_AP_PREFIX "%02X%02X", mac[4], mac[5]);
  static const char* const WHY[] = { "UNKNOWN", "POWER ON", "RESET PIN", "SOFTWARE", "CRASH", "INT WATCHDOG", "TASK WATCHDOG",
                                     "WATCHDOG", "DEEP SLEEP", "BROWNOUT", "SDIO", "USB", "JTAG", "EFUSE", "PWR GLITCH", "CPU LOCKUP" };
  int why = (int)esp_reset_reason();
  const char* whyS = why >= 0 && why < 16 ? WHY[why] : "UNKNOWN";
  Serial.printf("\nHOME FRONT %s  %s  (start: %s, flash %u MB)\n", HF_VERSION, G.id, whyS, (unsigned)(ESP.getFlashChipSize() >> 20));

#if HF_C6
  lcdBegin(prefTurn());                          // (starts I2C: touch, motion sensor, IO expander)
  G.imu = motionBegin();
  bool tp = touchBegin();
  alarmBegin();
  hasTouch = tp;
  pwrKeyBegin();
  scrBegin();
  G.big = (uint8_t*)malloc(LCD_W * LCD_H);       // early, while the memory is in one piece
  if (!G.big) Serial.println("MEM: no room for photos, video and the FOX");
  lcdPlanePal(G.planePal);
  lcdBacklight(80);
  if (!LittleFS.begin(true)) Serial.println("FS: no flash file system");
  bool med = mediaBegin();
#else
  lcdBegin(prefFlip());
  G.imu = motionBegin();
  scrBegin();
  alarmBegin();
#if HF_RLCD
  mp3Begin();                                    // the speaker (the alarm's too), the SD card
  Serial.printf("MEM: internal free %u, biggest %u; PSRAM free %u\n", (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
#endif
  lcdBacklight(80);
  if (!LittleFS.begin(true)) Serial.println("FS: no flash file system");
#endif
  linkLoadSaved();

  Net nets[MAX_NETS];
  int nn = netsLoad(nets);
  snprintf(bootLines[bootN++], 40, "HOME FRONT BIOS %s", HF_VERSION);
#if HF_C6
  snprintf(bootLines[bootN++], 40, "CPU   ESP32-C6 %d MHZ", (int)getCpuFrequencyMhz());
  snprintf(bootLines[bootN++], 40, "RAM   %d KB FREE", (int)(ESP.getFreeHeap() / 1024));   // (27 letters fit 224)
  snprintf(bootLines[bootN++], 40, "MEDIA %s", med ? "IN FLASH, OK" : "NO ROOM IN FLASH!");
  snprintf(bootLines[bootN++], 40, "LCD   AMOLED %s %dx%d", lcdIsSh8601() ? "SH8601" : "CO5300", LCD_W, LCD_H);
  snprintf(bootLines[bootN++], 40, "TOUCH %s", tp ? touchName() : "NONE");
#else
  snprintf(bootLines[bootN++], 40, "CPU   ESP32-S3 %d MHZ", (int)getCpuFrequencyMhz());
  snprintf(bootLines[bootN++], 40, "PSRAM %d KB %s", (int)(ESP.getPsramSize() / 1024), ESP.getPsramSize() ? "OK" : "MISSING!");
#if HF_RLCD
  snprintf(bootLines[bootN++], 40, "LCD   RLCD %dx%d BLACK/WHITE", LCD_W, LCD_H);
#else
  snprintf(bootLines[bootN++], 40, "LCD   %dx%d (BACKLIGHT %d)", LCD_W, LCD_H, lcdBacklightPin());
#endif
#endif
  snprintf(bootLines[bootN++], 40, "ID    %s", G.id);
  snprintf(bootLines[bootN++], 40, "WIFI  %d SAVED NETWORK%s", nn, nn == 1 ? "" : "S");
  snprintf(bootLines[bootN++], 40, "APP   %s", !G.haveState || !G.st.app ? "NONE YET" : G.st.app == APP_CLOCK ? "CLOCK (SAVED)" : G.st.app == APP_ETA ? "ETA (SAVED)" : "COMM (SAVED)");
  snprintf(bootLines[bootN++], 40, "MOTION %s", G.imu ? "QMI8658 OK" : "NO SENSOR");
  snprintf(bootLines[bootN++], 40, "START %s", whyS);
  snprintf(bootLines[bootN++], 40, "C:\\>HOMEFRNT");
  for (int i = 0; i < bootN; i++) bootPtr[i] = bootLines[i];
  bootUntil = millis() + 1500;

  netBegin();
}

// CLOCK / COMM "on when moved": dark until the board is moved (or the button is pressed, or the phone changes something,
// or video is coming in: busy), then on for mtime seconds. Without a motion sensor it stays on.
static uint32_t movedAt = 0, movedRev = 0;
static float moveNow = 0;
static bool moveAsleep(uint32_t rev, int msens, int mtime, uint32_t now, bool busy) {
  if (moveNow < 0) return false;
  if (rev != movedRev) { movedRev = rev; movedAt = now; }
  if (busy || moveNow >= motionThreshold(msens) || infoUntil > now || !movedAt) movedAt = now;
#if HF_C6
  if (now - G.touchAt < 500) movedAt = now;     // a touch wakes it too
#endif
  return now - movedAt >= (uint32_t)mtime * 1000UL;
}

void loop() {
  uint32_t now = millis();
  button(now);
  serialCmd();
#if HF_RLCD
  battery::update();
#endif
#if HF_C6
  touch(now);
#endif
  webLoop();
  { float m = motionPoll(); if (m < 0) moveNow = -1; else if (m > moveNow) moveNow = m; }   // the biggest since the last frame
#if HF_C6
  if (G.flipChanged) { G.flipChanged = false; lcdTurn(prefTurn()); }
#else
  if (G.flipChanged) { G.flipChanged = false; lcdFlip(prefFlip()); }
#endif
  if (now - lastFrame < 33) { delay(1); return; }   // about 30 frames a second
  lastFrame = now;

  strlcpy(info.id, G.id, sizeof(info.id));
  static uint32_t nameAt = 0;
  if (!nameAt || now - nameAt > 1000) { nameAt = now; String nm = prefGet("name", G.id); strlcpy(info.name, nm.c_str(), sizeof(info.name)); }
  strlcpy(info.wifi, G.staUp ? G.wifi : "", sizeof(info.wifi));
  strlcpy(info.ip, G.staUp ? G.ip : "NO WIFI", sizeof(info.ip));
  strlcpy(info.ap, G.ap, sizeof(info.ap));
  info.online = G.wsUp;

  bool scan = false;
  const uint16_t* plane = nullptr;   // the colour picture behind the screen (photo / colour video)
  int bl = 80;
  uint8_t lr = 0, lg = 0, lb = 0;
  float tNow = now / 1000.0f;
  bool chatNow = false;
  xSemaphoreTake(G.lock, portMAX_DELAY);
#if HF_C6
  // a video frame is going into G.big right now: COMM's picture stays as it is on the screen until it's done
  if (G.bigBusy && G.haveState && G.st.app == APP_COMM && G.st.comm.mode != M_TEXT && G.otaPct < 0) { xSemaphoreGive(G.lock); return; }
#endif
  const HfState& st = G.st;
  bool appOn = G.haveState && st.app;
  // ALARM: rings whatever is on the screen (the clock's alarms, set on the phone)
  static AlarmView av;
  {
    struct timeval atv; gettimeofday(&atv, nullptr);
    struct tm atm;
    bool aknown = atv.tv_sec > 1600000000;
    if (aknown) localtime_r(&atv.tv_sec, &atm);
    alarmTick(st.clock, aknown ? &atm : nullptr, av);
  }
#if HF_RLCD
  if (G.haveState) mp3Apply(st.mp3);             // MP3: volume, shuffle, repeat (it plays on whatever is shown)
#endif
  scrEffects = !G.haveState || st.fx;
  bool setupScreen = G.apOn && (!G.everStaUp ? (!appOn || G.apClients > 0 || now - G.apSince < 60000)
                                             : (G.apClients > 0 || (setupForcedAt && now - setupForcedAt < 300000)));
  if (G.staUp && setupForcedAt && !G.apOn) setupForcedAt = 0;
  if (G.apOn) { float p = 0.5f + 0.5f * sinf(tNow * 2.5f); lb = 8 + p * 40; }

  bool otaShow = G.otaPct >= 0 || (G.otaPct == -2 && now - G.otaAt < 6000);
  if (otaShow) { scrUpdate(tNow, G.otaPct, G.otaMsg); bl = 80; }
  else if ((int32_t)(bootUntil - now) > 0) scrBoot((now - (bootUntil - 1500)) / 1000.0f, bootPtr, bootN);
  else if (G.connectedAt && now - G.connectedAt < 3000) scrConnected((now - G.connectedAt) / 1000.0f, info);
  else if (setupScreen) scrSetup(tNow, info, G.setupMsg);
  else if (!G.everStaUp && G.joining && !appOn) scrJoining(tNow, info, G.joinSsid, G.joinLow);
  else if (av.ringing) {
    struct timeval tv; gettimeofday(&tv, nullptr);
    struct tm tmv;
    bool known = tv.tv_sec > 1600000000;
    if (known) localtime_r(&tv.tv_sec, &tmv);
    const bool canSnooze = st.clock.alZmax >= 10 || alarmSnoozesLeft();
#if HF_RLCD
    const char* hint = canSnooze ? "BOOT: SNOOZE   KEY: STOP" : "KEY OR BOOT: STOP";
#elif HF_C6
    const char* hint = canSnooze ? "TAP: SNOOZE  HOLD: STOP" : "TAP: STOP";
#else
    const char* hint = canSnooze ? "BUTTON: SNOOZE  HOLD: STOP" : "BUTTON: STOP";
#endif
    scrAlarm(st.clock, known ? &tmv : nullptr, tv.tv_usec / 1000, av, hint, now);
    bl = 100;
    if ((now / 400) % 2 == 0) lr = 80;             // (S3: the LED blinks red)
  }
  else if (appOn && !st.screen) { memset(FB, IX_BLACK, LCD_W * LCD_H); bl = 0; }
  else if (appOn && st.app == APP_MP3) {
#if HF_RLCD
    static uint32_t mp3At = 0;
    float dt = mp3At ? (now - mp3At) / 1000.0f : 0.03f;
    mp3At = now;
    mp3Draw(st.mp3, st.clock, tNow, dt);
#else
    scrNoMp3();
#endif
    bl = st.bright;
  }
  else if (appOn && st.app == APP_CLOCK && st.clock.motion && moveAsleep(st.rev, st.clock.msens, st.clock.mtime, now, false)) { memset(FB, IX_BLACK, LCD_W * LCD_H); bl = 0; }
  else if (appOn && st.app == APP_CLOCK) {
    struct timeval tv; gettimeofday(&tv, nullptr);
    struct tm tmv;
    bool known = tv.tv_sec > 1600000000;           // the time comes from the internet (NTP)
    if (known) localtime_r(&tv.tv_sec, &tmv);
    scrClock(st.clock, known ? &tmv : nullptr, tv.tv_usec / 1000, &av);
    scan = st.scan && st.fx;
    bl = st.bright;
    if (!G.wsUp && G.everStaUp) scrOfflineDot(now);
  } else if (appOn && st.app == APP_ETA) {
    struct timeval tv; gettimeofday(&tv, nullptr);
    bool known = tv.tv_sec > 1600000000;
    struct tm toTm, fromTm;
    time_t tt = st.eta.to, tf = st.eta.from;
    if (known && tt) localtime_r(&tt, &toTm);
    if (known && tf) localtime_r(&tf, &fromTm);
    scrEta(st.eta, (int64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000, known, known && tt ? &toTm : nullptr, known && tf ? &fromTm : nullptr);
    scan = st.scan && st.fx;
    bl = st.bright;
    if (!G.wsUp && G.everStaUp) scrOfflineDot(now);
  } else if (appOn && st.app == APP_FOX) {
    // FOX: the sensor in screen directions (as SET UP MOTION found), the fox feels it, and is drawn
    static FoxSim fox;
    static uint32_t foxAt = 0;
    float a[3] = { 0, 0, 0 }, w[3] = { 0, 0, 0 }, f[3], g[3];
    bool imu = motionRead(a, w);
    if (imu) for (int i = 0; i < 3; i++) { f[i] = st.fox.sg[i] * a[st.fox.ax[i]]; g[i] = st.fox.sg[i] * w[st.fox.ax[i]]; }
    float dt = foxAt ? (now - foxAt) / 1000.0f : 0;
    foxAt = now;
    // its own position, smoothed, before CENTRE: the phone's CENTRE button takes this as the new 0
    static float lp[6] = { 0, 1, 0, 0, 0, 0 };
    if (imu) { float k = 1 - expf(-3 * dt); for (int i = 0; i < 3; i++) { lp[i] += (f[i] - lp[i]) * k; lp[3 + i] += (g[i] - lp[3 + i]) * k; } }
    memcpy(G.foxU, lp, sizeof(lp));
    // CENTRE: worked out again when it changes; then the fox doesn't take the change for a jolt
    static FoxZero Z;
    static float zKey[7] = { -9 };
    float key[7] = { st.fox.hasZero ? 1.0f : 0.0f };
    memcpy(key + 1, st.fox.zero, sizeof(st.fox.zero));
    bool newZero = memcmp(key, zKey, sizeof(key)) != 0;
    if (newZero) { memcpy(zKey, key, sizeof(key)); if (st.fox.hasZero) foxZeroOf(st.fox.zero, Z); else Z = FoxZero(); }
    if (imu) { foxZeroApply(Z, f, g); if (newZero) memcpy(fox.gl, f, sizeof(fox.gl)); }
    if (G.foxGoNew) { G.foxGoNew = false; foxGo(fox, G.foxGoX, G.foxGoZ); }   // a tap on a phone (the lock is held here)
    foxStep(fox, imu ? f : nullptr, imu ? g : nullptr, dt);
    FoxPose fp;
    foxPoseOf(fox, fp);
    scrFox(fp, tNow, st.fox.pal);
    G.foxPose = fp; memcpy(G.foxRaw, a, sizeof(G.foxRaw)); G.foxRawOk = imu; G.foxHave = true;
    scan = st.scan && st.fx;
    bl = st.bright;
    if (!G.wsUp && G.everStaUp) scrOfflineDot(now);
  } else if (appOn && st.app == APP_COMM && st.comm.motion &&
             moveAsleep(st.rev, st.comm.msens, st.comm.mtime, now, ((st.comm.mode == M_VIDEO || st.comm.mode == M_BOTH) &&
                        ((G.frameAt && now - G.frameAt < 1500) || (G.colorAt && now - G.colorAt < 1500))) ||
                        (st.comm.mode == M_CHAT && ((G.chatAt && now - G.chatAt < 1500) || G.kb.open)))) {   // (a new message, typing)
    memset(FB, IX_BLACK, LCD_W * LCD_H); bl = 0;
  } else if (appOn && st.app == APP_COMM && st.comm.mode == M_CHAT) {   // COMM CHAT: the messages, or the keyboard (C6 touch screen)
    if (G.chatAt && now - G.chatAt < 300) lg = 60;  // a new message: a green blink
    chatNow = true;
    if (G.chatUnread && G.chatN) { G.chat[G.chatN - 1].at = now; G.chatUnread = 0; }   // opened: the newest comes up big
#if HF_C6
    if (G.kb.open && now - G.touchAt > 60000) G.kb.open = false;   // left alone: the message waits for next time
    scrCommChat(st.comm, G.chat, G.chatN, &G.kb, now, scrEffects, hasTouch, G.chatScroll);
#else
    scrCommChat(st.comm, G.chat, G.chatN, nullptr, now, scrEffects, false, 0);
#endif
    scan = st.scan && st.fx;
    bl = st.bright;
    if (!G.wsUp && G.everStaUp) scrOfflineDot(now);
  } else if (appOn) {
    lastPicMode = st.comm.mode == M_PHOTO ? M_PHOTO : M_TEXT;   // what "back" from the chat goes back to
    String key = String(st.tb) + "|" + st.comm.anim + "|" + st.comm.speed;
    if (key != textKey) { textKey = key; t0Text = now; }
    if (G.textAt && now - G.textAt < 300) lg = 60;   // new text: a green blink
#if HF_C6
    Media md;
    c6Media(st.comm, now, md);
#else
    const uint16_t* pic = G.photo;
    if (G.animN > 1 && G.animTotal) {             // an animated photo: the frame for now (it plays also with effects off)
      uint32_t t = (now - G.animT0) % G.animTotal;
      int i = 0;
      while (i < G.animN - 1 && t >= G.animDelay[i]) { t -= G.animDelay[i]; i++; }
      pic = G.anim[i];
    }
    Media md = { G.frame, G.fw, G.fh, G.frameAt, G.color, G.colorAt, pic };
#endif
    plane = scrComm(st.comm, G.text, md, (now - t0Text) / 1000.0f, now);
    scan = st.scan && st.fx;
    bl = st.bright;
    if (!G.wsUp && G.everStaUp) scrOfflineDot(now);
  } else {
    if (G.haveState && !st.screen) { memset(FB, IX_BLACK, LCD_W * LCD_H); bl = 0; }
    else scrIdle(scrEffects ? tNow : STILL_T, info);
    if (G.haveState) bl = st.bright;
  }
  G.chatShown = chatNow;
  if (G.chatUnread && !chatNow && appOn && st.screen && !otaShow && !setupScreen && (int32_t)(bootUntil - now) <= 0) {   // a message waits: the envelope
    scrChatIcon(G.chatUnread, now, scrEffects);
    if ((now / 700) % 2 == 0) lb = 50;           // and the LED blinks blue (S3)
  }
  G.pushing = plane;
  xSemaphoreGive(G.lock);
  if (G.apOn && !setupScreen && (now / 1000) % 20 < 4) {
    char b[60]; snprintf(b, sizeof(b), LCD_W >= 320 ? "NO WIFI. SETUP: JOIN %s" : "SETUP: JOIN %s", G.ap); scrBanner(b);
  }
  if (infoUntil > now) { scrInfoBox(info, HF_C6 ? "HOLD:SETUP 2 TAPS:TURN" : "HOLD BUTTON 3 S = WIFI SETUP"); if (bl == 0) bl = 60; }
#if HF_RLCD
  scrBattery(bl > 0 && !(G.haveState && G.st.app == APP_MP3 && G.st.screen));   // (the MP3 views show it themselves)
#endif
  scrFlush(scan, plane);
  G.pushing = nullptr;
  if (bl != lastBl) { lcdBacklight(bl); lastBl = bl; }
  if (moveNow > 0) moveNow = 0;
  led(lr, lg, lb);

  frames++;
  if (now - fpsAt >= 2000) { G.renderFps = frames * 1000 / (now - fpsAt); frames = 0; fpsAt = now; }
}
