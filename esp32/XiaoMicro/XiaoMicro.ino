// MICRO.OCO: a Seeed XIAO ESP32S3 Sense as a little WiFi camera for the web app error.blue/micro.oco.
//
// It joins your WiFi, keeps a link to error.blue and sends its picture only while somebody watches (the orange light is on
// then). The app also shows the battery and the signal. Everything is set over USB from the flash page, error.blue/xiao.
//
// USB: 115200, one command per line
//   HELLO                       MICRO.OCO <version>|<camera>|<1 = has a login code>|<networks it knows>
//   SCAN                        NET <dBm>|<channel>|<1 = open>|<name> ... END SCAN <n>
//   WIFI <name><TAB><password>  remembers it (the last four) and joins; WIFI OFF forgets them all
//   CODE <4 to 12 digits>       the web app's login code (never printed back)
//   LINK                        LINK <state>|<wifi>|<ip>|<dBm>|<watching>|<message> (also by itself when it changes)
//   BAT                         BAT <percent, -1 = none>|<mV>|<usb>|<mode>|<mAh>|<low %>|<fps>|<cal>
//   BATSET <mode>|<mAh>|<low %>|<fps>   mode 0 USB only, 1 battery (estimated), 2 battery + two resistors on D0
//   FULL                        mode 1: the battery is full now
//   CAL <mV>                    what a multimeter says right now (0 = forget)
//   SHOT                        SHOT <camera> <base64 JPEG>
//   RESTART
//
// Build: see README.md. Published by tools/xiao-fwpub.sh.
#include "app.h"
#include <Preferences.h>
#include "esp_sleep.h"

Settings S;

static void loadSettings() {
  Preferences p;
  p.begin("microset", true);
  S.res = p.getInt("res", S.res); S.q = p.getInt("q", S.q); S.flip = p.getBool("flip", false); S.mirror = p.getBool("mirror", false);
  S.night = p.getInt("night", 0); S.ev = p.getInt("ev", 0);
  S.bat = constrain(p.getInt("bmode", 0), 0, 2); S.cap = p.getInt("cap", S.cap); S.low = p.getInt("low", S.low); S.fps = p.getInt("fps", S.fps);
  S.cal = p.getFloat("cal", 1.0f);
  p.end();
}
void saveSettings() {
  Preferences p;
  p.begin("microset", false);
  p.putInt("res", S.res); p.putInt("q", S.q); p.putBool("flip", S.flip); p.putBool("mirror", S.mirror); p.putInt("night", S.night); p.putInt("ev", S.ev);
  p.putInt("bmode", S.bat); p.putInt("cap", S.cap); p.putInt("low", S.low); p.putInt("fps", S.fps); p.putFloat("cal", S.cal);
  p.end();
}

static void nap() {                                // the battery is nearly empty: look again in 15 minutes
  Serial.println("BATTERY EMPTY, sleeping");
  digitalWrite(21, HIGH);
  esp_sleep_enable_timer_wakeup(15ULL * 60 * 1000000);
  esp_deep_sleep_start();
}

static void addWifi(const String& s, const String& w) {
  Preferences p;
  p.begin("micro", false);
  String ss[4], pp[4];
  int n = 0;
  ss[n] = s; pp[n++] = w;                          // newest first
  for (int i = 0; i < 4 && n < 4; i++) {
    String a = p.getString(("s" + String(i)).c_str(), ""), b = p.getString(("p" + String(i)).c_str(), "");
    if (a.length() && a != s) { ss[n] = a; pp[n++] = b; }
  }
  for (int i = 0; i < n; i++) { p.putString(("s" + String(i)).c_str(), ss[i]); p.putString(("p" + String(i)).c_str(), pp[i]); }
  p.end();
}
static void printBat() {
  Serial.printf("BAT %d|%d|%d|%d|%d|%d|%d|%.4f\n", battery::percent(), battery::milli(), battery::usb(), S.bat, S.cap, S.low, S.fps, S.cal);
}

static void command(const String& c) {
  Preferences p;
  if (c == "HELLO") {
    p.begin("micro", true);
    int n = 0;
    for (int i = 0; i < 4; i++) n += p.isKey(("s" + String(i)).c_str());
    bool code = p.getString("code", "").length() > 0;
    p.end();
    Serial.printf("MICRO.OCO " MO_VERSION "|%s|%d|%d\n", cam::name(), code, n);
  } else if (c == "SCAN") net::scan();
  else if (c == "WIFI OFF") {
    p.begin("micro", false);
    for (int i = 0; i < 4; i++) { p.remove(("s" + String(i)).c_str()); p.remove(("p" + String(i)).c_str()); }
    p.end();
    net::newWifi();
    Serial.println("OK WIFI OFF");
  } else if (c.startsWith("WIFI ")) {
    int t = c.indexOf('\t');
    String s = t < 0 ? c.substring(5) : c.substring(5, t), w = t < 0 ? "" : c.substring(t + 1);
    if (!s.length() || s.length() > 32 || w.length() > 64) { Serial.println("ERR WIFI"); return; }
    addWifi(s, w);
    net::newWifi();
    Serial.println("OK WIFI");
  } else if (c.startsWith("CODE ")) {
    String k = c.substring(5);
    bool ok = k.length() >= 4 && k.length() <= 12;
    for (char ch : k) ok &= ch >= '0' && ch <= '9';
    if (!ok) { Serial.println("ERR CODE 4 to 12 digits"); return; }
    p.begin("micro", false);
    p.putString("code", k);
    p.end();
    net::newCode();
    Serial.println("OK CODE");
  } else if (c == "LINK") net::printState();
  else if (c == "BAT") printBat();
  else if (c.startsWith("BATSET ")) {
    int on, cap, low, fps;
    if (sscanf(c.c_str() + 7, "%d|%d|%d|%d", &on, &cap, &low, &fps) != 4) { Serial.println("ERR BATSET"); return; }
    S.bat = constrain(on, 0, 2); S.cap = constrain(cap, 20, 20000); S.low = constrain(low, 2, 40); S.fps = constrain(fps, 0, 20);
    saveSettings();
    Serial.println("OK BATSET");
  } else if (c.startsWith("CAL ")) {
    int mv = c.substring(4).toInt();
    float old = S.cal;
    S.cal = 1.0f;
    if (mv) {
      int now = battery::readNow();
      float k = now > 0 ? mv / (float)now : 0;
      if (mv < 2800 || mv > 4400 || k < 0.85f || k > 1.15f) { S.cal = old; Serial.printf("ERR CAL it measures %d mV itself\n", now); return; }
      S.cal = k;
    }
    saveSettings();
    battery::begin();
    Serial.println("OK CAL");
  } else if (c == "FULL") { battery::full(); Serial.println("OK FULL"); }
  else if (c == "SHOT") net::shot();
  else if (c == "RESTART") { Serial.println("OK RESTART"); delay(100); ESP.restart(); }
  else if (c.length()) Serial.println("ERR ?");
}

void setup() {
  pinMode(21, OUTPUT);
  digitalWrite(21, HIGH);                          // (on = LOW)
  Serial.setRxBufferSize(512);
  Serial.begin(115200);
  Serial.setTxTimeoutMs(20);                       // nobody listening: don't wait
  loadSettings();
  battery::begin();
  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER && S.bat == 2) {
    delay(400);                                    // (a computer on the USB-C shows after a moment)
    int mv = battery::readNow();
    if (mv > 2500 && mv < 4500 && battery::toPercent(mv) < S.low + 5 && !battery::usb()) nap();
  }
  Serial.println("\nMICRO.OCO " MO_VERSION);
  net::begin();
}

void loop() {
  static String line;
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n' || ch == '\r') { if (line.length()) command(line); line = ""; }
    else if (line.length() < 160) line += ch;
  }
  battery::tick();
  if (battery::empty()) { net::bye(); nap(); }
  delay(10);
}
