// MATRIX TEST: checks the wiring of the music matrix: ESP32-C3 0.42" OLED board + 16x16 WS2812B panel, DIN on GPIO3.
// Standalone: no WiFi, nothing kept. Install it in Chrome at error.blue/c3/flash (INSTALL MATRIX TEST).
//
// Five tests run one after the other, then start again:
//   COLORS   the whole panel red, green, blue, white (wrong colours = wrong colour order)
//   WALK     one LED runs along the chain, LED 1 to 256 (where it stops, a solder joint or a LED is bad)
//   CORNERS  top left red, top right green, bottom left blue, bottom right white, a yellow arrow pointing up
//   RAINBOW  every LED at once
//   BARS     a music-style bar animation
// BOOT: click = next test. Hold 1.5 s = turn/mirror the picture (ORIENT 0-7), shown on the CORNERS test.
// The OLED shows the test, the LED number and the orientation. The blue LED on the board blinks while it runs.
// The panel is kept under 500 mA and fades in at start-up, so it runs from a laptop's USB port without a capacitor.
//
// Arduino IDE: board "ESP32C3 Dev Module" (esp32 by Espressif 3.x), USB CDC On Boot: Enabled. Libraries: FastLED, U8g2.
#include <FastLED.h>
#include <U8g2lib.h>

#define LED_PIN    3           // the panel's DIN
#define BTN        9           // BOOT, pressed = LOW
#define BLUE_LED   8           // the board's blue LED, lit when LOW
#define W          16
#define H          16
#define N          (W * H)
#define MAX_MA     500         // panel power limit (mA at 5 V): safe on a laptop port
#define BRIGHT     64          // FastLED brightness (of 255)
#define FRAME_MS   30

const bool SERPENTINE = true;  // rows run left-right, then right-left (like your other panels)
uint8_t orient = 1;            // bits: 1 mirrored left-right (your matrix's panels), 2 upside down, 4 turned 90 degrees

CRGB leds[N];
U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, /*SCL*/ 6, /*SDA*/ 5);

uint16_t XY(int x, int y) {    // x 0..15 left to right, y 0..15 top to bottom -> the LED's place in the chain
  if (orient & 4) { int s = x; x = y; y = s; }
  if (orient & 1) x = W - 1 - x;
  if (orient & 2) y = H - 1 - y;
  if (SERPENTINE && (y & 1)) x = W - 1 - x;
  return y * W + x;
}

enum { T_COLORS, T_WALK, T_CORNERS, T_RAINBOW, T_BARS, T_COUNT };
const char *NAMES[T_COUNT] = {"COLORS", "WALK", "CORNERS", "RAINBOW", "BARS"};
const uint32_t DUR[T_COUNT] = {8000, 7200, 9000, 6000, 8000};

int test = 0;
uint32_t testStart = 0, bootMs = 0, lastFrame = 0;
char detail[20] = "";
float peak[W];

void startTest(int t) {
  test = t % T_COUNT;
  testStart = millis();
  FastLED.clear();
  for (int i = 0; i < W; i++) peak[i] = 0;
  Serial.printf("[test] %s\n", NAMES[test]);
}

// ------------------------------------------------------------------ the tests
void colors(uint32_t ms) {
  static const CRGB C[4] = {CRGB(255, 0, 0), CRGB(0, 255, 0), CRGB(0, 0, 255), CRGB(255, 255, 255)};
  static const char *L[4] = {"red", "green", "blue", "white"};
  int p = (ms / 2000) % 4;
  fill_solid(leds, N, C[p]);
  snprintf(detail, sizeof detail, "all %s?", L[p]);
}

void walk(uint32_t ms) {       // the chain itself, no XY: LED 1 is where the data goes in
  int i = ms / 28;
  if (i > N - 1) i = N - 1;
  fadeToBlackBy(leds, N, 70);
  leds[i] = CHSV((uint8_t)i, 255, 255);
  snprintf(detail, sizeof detail, "LED %d of %d", i + 1, N);
}

void block(int x, int y, CRGB c) {   // 2x2 block from (x, y)
  for (int dy = 0; dy < 2; dy++)
    for (int dx = 0; dx < 2; dx++) leds[XY(x + dx, y + dy)] = c;
}

void corners(uint32_t ms) {
  FastLED.clear();
  block(0, 0, CRGB(255, 0, 0));
  block(W - 2, 0, CRGB(0, 255, 0));
  block(0, H - 2, CRGB(0, 0, 255));
  block(W - 2, H - 2, CRGB(255, 255, 255));
  const CRGB Y(255, 190, 0);   // the arrow, pointing up
  for (int y = 4; y <= 12; y++) { leds[XY(7, y)] = Y; leds[XY(8, y)] = Y; }
  for (int r = 0; r < 4; r++)
    for (int x = 7 - r; x <= 8 + r; x++) leds[XY(x, 3 + r)] = Y;
  switch ((ms / 1500) % 3) {
    case 0: snprintf(detail, sizeof detail, "TL red TR grn"); break;
    case 1: snprintf(detail, sizeof detail, "BL blu BR wht"); break;
    default: snprintf(detail, sizeof detail, "ORIENT %d  up?", orient); break;
  }
}

void rainbow(uint32_t ms) {
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) leds[XY(x, y)] = CHSV((uint8_t)((x + y) * 8 + ms / 8), 255, 255);
  snprintf(detail, sizeof detail, "all 256 LEDs");
}

void bars(uint32_t ms) {
  FastLED.clear();
  float t = ms;
  for (int x = 0; x < W; x++) {
    float v = (sinf(t * .0047f + x * .71f) * .5f + .5f) * (.55f + .45f * sinf(t * .0021f + x * .37f)) + .18f * sinf(t * .013f + x * 2.1f);
    int h = constrain((int)(v * 15 + 2), 1, H);
    peak[x] = max(peak[x] - .25f, (float)h);
    for (int r = 0; r < h; r++) leds[XY(x, H - 1 - r)] = CHSV((uint8_t)(200 + x * 6 + r * 4), 255, 255);
    int p = (int)(peak[x] + .5f);
    if (p > h && p <= H) leds[XY(x, H - p)] = CRGB(230, 220, 255);
  }
  snprintf(detail, sizeof detail, "like music");
}

// ------------------------------------------------------------------ OLED and BOOT
void drawOled() {
  oled.clearBuffer();
  oled.setFont(u8g2_font_5x7_tf);
  oled.drawStr(0, 7, "MATRIX TEST");
  char n[6];
  snprintf(n, sizeof n, "%d/%d", test + 1, T_COUNT);
  oled.drawStr(72 - oled.getStrWidth(n), 7, n);
  oled.setFont(u8g2_font_7x13B_tf);
  oled.drawStr(0, 24, NAMES[test]);
  oled.setFont(u8g2_font_5x7_tf);
  oled.drawStr(0, 37, detail);
  oled.sendBuffer();
}

bool btnDown = false, btnHeld = false;
uint32_t btnMs = 0;
void readButton() {
  bool d = digitalRead(BTN) == LOW;
  uint32_t now = millis();
  if (d && !btnDown) { btnDown = true; btnHeld = false; btnMs = now; }
  else if (d && btnDown && !btnHeld && now - btnMs > 1500) {   // hold: next orientation, shown on CORNERS
    btnHeld = true;
    orient = (orient + 1) & 7;
    Serial.printf("[test] ORIENT %d\n", orient);
    startTest(T_CORNERS);
  } else if (!d && btnDown) {
    btnDown = false;
    if (!btnHeld && now - btnMs > 30) startTest(test + 1);      // click: next test
  }
}

// ------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  pinMode(BTN, INPUT_PULLUP);
  pinMode(BLUE_LED, OUTPUT);
  oled.setBusClock(400000);
  oled.begin();
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, N);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, MAX_MA);
  FastLED.setBrightness(0);
  FastLED.clear(true);
  bootMs = millis();
  startTest(T_COLORS);
  Serial.println("[test] MATRIX TEST: panel DIN on GPIO3, BOOT = next test, hold = turn the picture");
}

void loop() {
  readButton();
  uint32_t now = millis();
  if (now - lastFrame < FRAME_MS) return;
  lastFrame = now;
  uint32_t ms = now - testStart;
  if (ms > DUR[test]) { startTest(test + 1); ms = 0; }
  switch (test) {
    case T_COLORS:  colors(ms); break;
    case T_WALK:    walk(ms); break;
    case T_CORNERS: corners(ms); break;
    case T_RAINBOW: rainbow(ms); break;
    default:        bars(ms); break;
  }
  uint32_t up = now - bootMs;  // fade in over the first second (no big capacitor on the panel)
  FastLED.setBrightness(up >= 1000 ? BRIGHT : (uint8_t)(BRIGHT * up / 1000));
  FastLED.show();
  drawOled();
  digitalWrite(BLUE_LED, ((now / 500) & 1) ? HIGH : LOW);
}
