// C3APP: SIGNAL | Radio remote for the CAMPFIRE (board to board): signal bars and dBm on the OLED, BOOT = a log / a poke.
// SIGNAL (board 2): a radio remote for the CAMPFIRE on board 1 (esp32/C3Fire).
// Straight board to board (ESP-NOW, C3Sig.h): every 50 ms it pings; board 1 measures how strong each ping arrives
// and its fire burns with that (close: roaring, far: embers), then answers with what it measured.
// The screen: signal bars, the strength in dBm, and how hard the fire burns now.
// BOOT: click = throw a log on, double-click = poke the fire. Hold 3 s = WiFi setup (ErrorLink).
// Both boards must be on the same WiFi: that puts their radios on the same channel.
#include <ErrorLink.h>
#include <U8g2lib.h>
#include <C3Sig.h>

U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, /*SCL*/ 6, /*SDA*/ 5);

#define BTN 9                                  // BOOT, pressed = LOW
#define LED 8                                  // blue LED, lit when LOW

bool radio = false;
uint32_t sent = 0;                             // pings sent (shown while looking, to see the radio works)
uint16_t seq = 0;
uint8_t cmdSeq = 0, cmd = SIG_CMD_NONE, cmdLeft = 0;   // a button press goes out in the next 5 pings
float hear = -100.f;                           // how strong board 1's answers arrive here (dBm, smoothed)
uint32_t pongAt = 0, msgUntil = 0;
const char *msg = "";

// board 1's last answer (written by the radio callback)
volatile int8_t pRssi = 0, pRaw = 0;
volatile uint8_t pPower = 0, pFuel = 0, pLit = 0;
volatile uint32_t pAt = 0, pN = 0;

void onRecv(const esp_now_recv_info_t *info, const uint8_t *d, int n) {
  if (n < (int)sizeof(SigPong)) return;
  SigPong p;
  memcpy(&p, d, sizeof(p));
  if (p.magic != SIG_PONG_MAGIC) return;
  pRssi = p.rssi; pPower = p.power; pFuel = p.fuel; pLit = p.lit;
  pRaw = info->rx_ctrl->rssi;
  pAt = millis();
  pN++;
}

void press(uint8_t c, const char *say) {
  cmd = c; cmdSeq++; cmdLeft = 5;
  msg = say; msgUntil = millis() + 900;
}

// click / double-click (a long hold is ErrorLink's WiFi setup)
void button(uint32_t now) {
  static bool was = false;
  static uint32_t downAt = 0, upAt = 0;
  static uint8_t clicks = 0;
  bool down = digitalRead(BTN) == LOW;
  if (down && !was) downAt = now;
  if (!down && was && now - downAt > 30 && now - downAt < 700) { clicks++; upAt = now; }
  was = down;
  if (clicks && !down && now - upAt > 320) {
    if (clicks == 1) press(SIG_CMD_LOG, "LOG ON!"); else press(SIG_CMD_POKE, "POKE!");
    clicks = 0;
  }
}

void drawFlame(int x, int y, float k, uint32_t now) {   // a tiny flickering flame, 6 wide, up to 8 high, base at y
  int h = 2 + (int)(k * 6.f + 0.5f);
  for (int r = 0; r < h; r++) {
    float t = (float)r / h;
    int w = (int)((1.f - t * t) * 3.f + 0.5f);
    int sx = (int)(sinf(now * 0.012f + r * 0.9f) * t * 1.5f);
    if (w > 0) oled.drawHLine(x + 3 - w + sx, y - r, w * 2);
  }
}

void draw(uint32_t now) {
  bool link = pAt && now - pAt < 1500;
  float rssi = pRssi, p = pPower / 100.f;        // board 1's own reading (its range calibrates itself)
  char t[24];
  oled.clearBuffer();
  oled.setFont(u8g2_font_4x6_tf);
  oled.drawBox(0, 0, 72, 7);
  oled.setDrawColor(0);
  oled.drawStr(1, 6, "SIGNAL");
  if (link) oled.drawStr(52, 6, (now / 400) % 2 ? "LINK" : "LINK.");
  oled.setDrawColor(1);
  // five bars
  int lvl = link ? (int)(p * 5.f + 0.5f) : 0;
  if (link && lvl < 1 && rssi > -95) lvl = 1;
  for (int i = 0; i < 5; i++) {
    int bh = 6 + i * 6, x = i * 5, y = 40 - bh;
    if (i < lvl) oled.drawBox(x, y, 4, bh); else oled.drawFrame(x, y, 4, bh);
  }
  if (!link) {
    int dots = (now / 350) % 4;
    snprintf(t, sizeof(t), "LOOKING%.*s", dots, "...");
    oled.drawStr(28, 15, t);
    oled.drawStr(28, 23, "FOR THE");
    oled.drawStr(28, 31, "CAMPFIRE");
    if (!ErrorLink::online()) oled.drawStr(28, 39, "NO WIFI!");
    else { snprintf(t, sizeof(t), "CH%u TX%lu", sigChannel(), (unsigned long)(sent % 100000)); oled.drawStr(28, 39, t); }
  } else if (msg[0] && (int32_t)(msgUntil - now) > 0) {
    oled.setFont(u8g2_font_6x10_tf);
    oled.drawStr(30, 25, msg);
  } else {
    oled.setFont(u8g2_font_logisoso16_tr);
    snprintf(t, sizeof(t), "%d", (int)rssi);
    oled.drawStr(27, 27, t);
    oled.setFont(u8g2_font_4x6_tf);
    oled.drawStr(61, 27, "dBm");
    // how hard the fire burns now: a little flame and a bar
    drawFlame(28, 39, pPower / 100.f, now);
    oled.drawFrame(36, 33, 36, 7);
    int w = pLit ? (int)(34 * pPower / 100) : 0;
    if (w > 0) oled.drawBox(37, 34, w, 5);
  }
  oled.sendBuffer();
}

void setup() {
  ErrorLink::begin("SIGNAL");                    // first: WiFi + updates from error.blue
  pinMode(BTN, INPUT_PULLUP);
  pinMode(LED, OUTPUT);
  digitalWrite(LED, HIGH);
  oled.begin();
  oled.setBusClock(400000);
  radio = sigRadioBegin(onRecv);
  Serial.println(radio ? "[sig] radio on: pinging the campfire" : "[sig] radio not ready yet");
}

void loop() {
  static uint32_t pingAt = 0, drawAt = 0, tryAt = 0, blinkAt = 0, seen = 0;
  uint32_t now = millis();
  button(now);
  if (!radio && now - tryAt > 5000) { tryAt = now; radio = sigRadioBegin(onRecv); }
  static uint32_t awakeAt = 0, logAt = 0;
  if (now - awakeAt > 3000) { awakeAt = now; sigAwake(); }   // the core may have put power save back
  static uint32_t diagAt = 0;
  if (now - diagAt > 2000) {                     // for error.blue/api/c3/status: what the radio does
    diagAt = now;
    char d[200];
    snprintf(d, sizeof(d), "radio %s, wifi ch %u, pings sent %lu, answers %lu (last %lds ago), board1 hears me %d dBm, I hear it %d dBm",
             radio ? "on" : "OFF", sigChannel(), (unsigned long)sent, (unsigned long)pN, pAt ? (long)((now - pAt) / 1000) : -1L,
             (int)pRssi, (int)lroundf(hear));
    ErrorLink::diag(d);
  }
  if (now - logAt > 10000) {
    logAt = now;
    Serial.printf("[sig] radio %s  channel %u  pings sent %lu  answers %lu  board 1 hears me at %d dBm\n", radio ? "on" : "OFF",
                  sigChannel(), (unsigned long)sent, (unsigned long)pN, (int)pRssi);
  }
  if (pN != seen) {                              // an answer: how strong it arrives here
    seen = pN;
    hear = hear < -99.f ? (float)pRaw : hear + ((float)pRaw - hear) * 0.15f;
  }
  if (radio && now - pingAt >= 50) {
    pingAt = now;
    SigPing m = { SIG_PING_MAGIC, ++seq, cmdSeq, (uint8_t)(cmdLeft ? cmd : SIG_CMD_NONE), (int8_t)(pAt && now - pAt < 1500 ? lroundf(hear) : 0) };
    if (sigSend(&m, sizeof(m))) sent++;
    if (cmdLeft) cmdLeft--;
  }
  // the LED beats faster the stronger the signal
  bool link = pAt && now - pAt < 1500;
  uint32_t every = link ? 1100 - (uint32_t)(9.f * pPower) : 2500;
  if (now - blinkAt >= every) { blinkAt = now; digitalWrite(LED, LOW); }
  if (now - blinkAt > 30) digitalWrite(LED, HIGH);
  if (now - drawAt >= 66) { drawAt = now; draw(now); }
  delay(2);
}
