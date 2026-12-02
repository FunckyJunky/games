// C3APP: C3-LINK | The empty base: the board's name, WiFi, update channel and READY FOR CODE.
// C3-LINK: the base app for the ESP32-C3 boards with the built-in 0.42" OLED.
// It does nothing but wait: ErrorLink (esp32/libraries/ErrorLink) sets up the WiFi from your phone and installs
// whatever is published on the board's channel at error.blue/c3/ch/<channel>/. See README.md.
#include <ErrorLink.h>
#include <U8g2lib.h>

U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, /*SCL*/ 6, /*SDA*/ 5);

void drawScreen() {
  static uint8_t tick = 0;
  tick++;
  char line[24];
  oled.clearBuffer();
  oled.setFont(u8g2_font_4x6_tf);
  oled.drawBox(0, 0, 72, 7);
  oled.setDrawColor(0);
  oled.drawStr(1, 6, "ERROR-LINK");
  if (ErrorLink::online()) oled.drawDisc(67, 3, (tick & 4) ? 2 : 1);   // pulse = online
  oled.setDrawColor(1);
  oled.drawStr(0, 14, ErrorLink::boardName());
  oled.drawStr(0, 21, ErrorLink::online() ? ErrorLink::ip() : ErrorLink::status());
  snprintf(line, sizeof(line), "CH %s %s", ErrorLink::channel(), ErrorLink::buildId());
  oled.drawStr(0, 28, line);
  snprintf(line, sizeof(line), "READY FOR CODE%s", (tick & 2) ? "_" : "");
  oled.drawStr(0, 35, line);
  oled.sendBuffer();
}

void setup() {
  ErrorLink::begin("C3-LINK");
  oled.begin();
  oled.setBusClock(400000);
}

void loop() {
  static uint32_t last = 0;
  if (millis() - last >= 250) {
    last = millis();
    drawScreen();
  }
  delay(10);
}
