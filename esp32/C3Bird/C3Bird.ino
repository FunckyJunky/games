// C3APP: BIRD.EXE | A tiny flappy bird on the OLED: tap BOOT to flap, the best score is kept.
// BIRD.EXE: a tiny flappy-bird game for the ESP32-C3 0.42" OLED board (72x40). Tap BOOT to flap.
// Carries ErrorLink, so the board keeps getting new code from error.blue (see esp32/C3Link/README.md).
#include <ErrorLink.h>
#include <U8g2lib.h>
#include <Preferences.h>

U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, /*SCL*/ 6, /*SDA*/ 5);
Preferences prefs;

#define BTN        9          // BOOT button, pressed = LOW
#define LED        8          // blue LED, lit when LOW
#define W          72
#define H          40
#define BIRD_X     14
#define PIPE_W     7
#define GAP        15         // opening between the pipes
#define NPIPES     3
#define SPACING    31         // pixels from one pipe to the next
#define FRAME_MS   33         // ~30 frames a second
#define GRAVITY    0.20f
#define FLAP       -1.9f
#define NSTARS     7

enum { TITLE, PLAY, OVER };
int state = TITLE;
float birdY, birdV, speed;
float pipeX[NPIPES];
int gapY[NPIPES];
bool scored[NPIPES];
float starX[NSTARS];
uint8_t starY[NSTARS];
int score = 0, best = 0;
bool newBest = false;
uint32_t overAt = 0, ledOffAt = 0, frameNo = 0;
bool btnWas = false;

// ------------------------------------------------------------------ helpers
bool tapped() {                         // sampled once a frame: bounces are shorter than a frame
  bool down = digitalRead(BTN) == LOW;
  bool tap = down && !btnWas;
  btnWas = down;
  return tap;
}
void ledBlink(uint32_t ms) { digitalWrite(LED, LOW); ledOffAt = millis() + ms; }

void newPipe(int i, float x) {
  pipeX[i] = x;
  gapY[i] = random(3, H - GAP - 2);
  scored[i] = false;
}
void resetGame() {
  birdY = 16; birdV = FLAP; speed = 1.0f; score = 0; newBest = false;
  for (int i = 0; i < NPIPES; i++) newPipe(i, W + 12 + i * SPACING);
}
void die() {
  state = OVER;
  overAt = millis();
  if (score > best) { best = score; newBest = true; prefs.putInt("best", best); }
  ledBlink(400);
  ErrorLink::holdUpdates(false);        // between games an update may restart the board
}

// ------------------------------------------------------------------ game step
void stepStars(float v) {
  for (int i = 0; i < NSTARS; i++) {
    starX[i] -= v;
    if (starX[i] < 0) { starX[i] += W; starY[i] = random(0, H); }
  }
}
void stepPlay(bool tap) {
  if (tap) birdV = FLAP;
  birdV += GRAVITY;
  if (birdV > 3.0f) birdV = 3.0f;
  birdY += birdV;
  if (birdY < 0) { birdY = 0; birdV = 0; }
  stepStars(speed * 0.3f);
  float maxX = 0;
  for (int i = 0; i < NPIPES; i++) if (pipeX[i] > maxX) maxX = pipeX[i];
  for (int i = 0; i < NPIPES; i++) {
    pipeX[i] -= speed;
    if (pipeX[i] < -PIPE_W - 1) { newPipe(i, maxX + SPACING); maxX = pipeX[i]; }
    if (!scored[i] && pipeX[i] + PIPE_W < BIRD_X) {
      scored[i] = true;
      score++;
      speed = 1.0f + (score > 30 ? 30 : score) * 0.025f;   // a little faster every pipe
      ledBlink(60);
    }
    // the bird's body: x BIRD_X..BIRD_X+4, y birdY+1..birdY+3
    int bx0 = BIRD_X, bx1 = BIRD_X + 4, by0 = (int)birdY + 1, by1 = (int)birdY + 3;
    int px0 = (int)pipeX[i], px1 = px0 + PIPE_W - 1;
    if (bx1 >= px0 && bx0 <= px1 && (by0 < gapY[i] || by1 >= gapY[i] + GAP)) { die(); return; }
  }
  if (birdY + 4 >= H) die();
}

// ------------------------------------------------------------------ drawing
void drawBird(int x, int y, bool wingUp) {
  oled.drawBox(x, y + 1, 4, 3);         // body
  oled.drawPixel(x + 4, y + 2);         // beak
  oled.setDrawColor(0);
  oled.drawPixel(x + 2, y + 1);         // eye
  oled.setDrawColor(1);
  if (wingUp) oled.drawPixel(x + 1, y); else oled.drawPixel(x + 1, y + 4);
}
void drawStars() { for (int i = 0; i < NSTARS; i++) oled.drawPixel((int)starX[i], starY[i]); }
void drawPipes() {
  for (int i = 0; i < NPIPES; i++) {
    int x = (int)pipeX[i], g = gapY[i];
    if (x > W || x < -PIPE_W - 1) continue;
    if (g > 0) { oled.drawFrame(x, -1, PIPE_W, g + 1); oled.drawBox(x - 1, g - 2, PIPE_W + 2, 2); }   // top pipe + lip
    int b = g + GAP;
    if (b < H) { oled.drawFrame(x, b, PIPE_W, H - b + 1); oled.drawBox(x - 1, b, PIPE_W + 2, 2); } // bottom pipe + lip
  }
}
void drawScore(int s) {
  char t[8];
  snprintf(t, sizeof(t), "%d", s);
  oled.setFont(u8g2_font_4x6_tf);
  int w = oled.getStrWidth(t);
  oled.setDrawColor(0);
  oled.drawBox(W - w - 2, 0, w + 2, 7);
  oled.setDrawColor(1);
  oled.drawStr(W - w - 1, 6, t);
}
void drawPlay() {
  drawStars();
  drawPipes();
  drawBird(BIRD_X, (int)birdY, birdV < 0 || (frameNo & 4));
  drawScore(score);
}
void drawTitle() {
  stepStars(0.4f);
  drawStars();
  oled.setFont(u8g2_font_6x10_tf);
  oled.drawStr(12, 10, "BIRD.EXE");
  int y = 16 + (int)(3 * sinf(frameNo * 0.15f));
  drawBird(32, y, frameNo & 4);
  oled.setFont(u8g2_font_4x6_tf);
  char t[16];
  snprintf(t, sizeof(t), "BEST %d", best);
  oled.drawStr(0, 39, t);
  if (frameNo & 16) oled.drawStr(40, 39, "TAP BOOT");
  if (ErrorLink::online()) oled.drawPixel(W - 1, 0);   // tiny dot: on WiFi (updates can come in)
}
void drawOver() {
  drawPipes();
  drawBird(BIRD_X, (int)birdY, false);
  oled.setDrawColor(0);
  oled.drawBox(8, 6, 56, 29);
  oled.setDrawColor(1);
  oled.drawFrame(8, 6, 56, 29);
  oled.setFont(u8g2_font_4x6_tf);
  oled.drawStr(18, 14, "GAME OVER");
  char t[20];
  snprintf(t, sizeof(t), "SCORE %d", score);
  oled.drawStr(12, 22, t);
  if (newBest) strcpy(t, "NEW BEST!"); else snprintf(t, sizeof(t), "BEST %d", best);
  oled.drawStr(12, 29, t);
  if (millis() - overAt > 700 && (frameNo & 16)) oled.drawStr(48, 22, "TAP");
}

// ------------------------------------------------------------------ setup / loop
void setup() {
  ErrorLink::begin("BIRD.EXE");         // first: WiFi + updates from error.blue
  pinMode(BTN, INPUT_PULLUP);
  pinMode(LED, OUTPUT);
  digitalWrite(LED, HIGH);
  oled.begin();
  oled.setBusClock(400000);
  prefs.begin("bird", false);
  best = prefs.getInt("best", 0);
  randomSeed(esp_random());
  for (int i = 0; i < NSTARS; i++) { starX[i] = random(0, W); starY[i] = random(0, H); }
  resetGame();
}

void loop() {
  static uint32_t next = 0;
  uint32_t now = millis();
  if ((int32_t)(now - next) < 0) { delay(1); return; }
  next = now + FRAME_MS;
  frameNo++;
  bool tap = tapped();
  if (ledOffAt && (int32_t)(now - ledOffAt) >= 0) { digitalWrite(LED, HIGH); ledOffAt = 0; }

  if (state == TITLE && tap) { resetGame(); state = PLAY; ErrorLink::holdUpdates(true); }   // no update mid-game
  else if (state == PLAY) stepPlay(tap);
  else if (state == OVER && tap && now - overAt > 700) { resetGame(); state = PLAY; ErrorLink::holdUpdates(true); }

  oled.clearBuffer();
  if (state == TITLE) drawTitle();
  else if (state == PLAY) drawPlay();
  else drawOver();
  oled.sendBuffer();
}
