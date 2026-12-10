// EINK-CLOCK (CLOCK.EXE): a clock with 22 faces for the Elecrow CrowPanel ESP32 2.13" E-Paper HMI (DIE01021S).
// Flash it from Chrome at error.blue/eink. That page also sets the time from your computer over USB, gives the clock
// your WiFi, and picks the face.
//
// Power:   on battery, once the time is set, the ESP32 is in deep sleep (WiFi, CPU, everything off) and wakes up only
//          to change the screen once a minute, or when you press a button. On USB power it stays awake (so error.blue
//          can talk to it), with WiFi off. POWER SAVE in the menu (or SAVE 0 over USB) keeps it awake on battery too.
// Battery: the board has no wire from the battery to the ESP32, so the level is an estimate: it counts charging time on
//          USB and the time spent asleep and awake on battery, for the battery size set (BATTERY in the menu), and it
//          drops to LOW when the 3.3 V supply starts to sag (an empty battery). Charging = USB power: the USB serial
//          chip's line to the ESP32 (UART0 RX, GPIO 44) is only pulled high while USB powers it.
// Time:    set it from error.blue/eink (SET TIME), or give the clock your WiFi there and it fetches the time from the
//          internet at start-up and every 3 hours (WiFi on for a few seconds). Or: press the dial > SET TIME.
// Weather: in the same WiFi visit every 3 hours it fetches the weather from Open-Meteo (free, no key) for LOC / PLACE
//          (default between Brück and Kloster Lehnin): now, the next 24 hours, today and the next days. Six faces show it
//          (23-28). Kept in RTC memory and flash; an hour after a fetch "now" comes from the hourly forecast.
//          The sleep timer runs on the ESP32's own RC oscillator (this board has no 32 kHz crystal), which drifts: the
//          clock learns how much from each time it's set again (WiFi or USB) and corrects every minute.
// Buttons: dial up / down = previous / next face, press the dial or MENU = the menu,
//          EXIT = a clean refresh, hold EXIT = paper / ink colours, hold BOOT = fetch the time now (WiFi, awake only).
//          In the menu: dial = move, press = change (dial up/down changes the value, press again = done), EXIT = back.
// USB:     115200 baud, one command per line (see handleLine): HELLO, TIME, TZ, WIFI, SYNC, SCAN, STYLE, STYLES, NEXT,
//          PREV, AUTO, MODE, DARK, LANG, FLIP, CLEAN, CHIP, LOC, PLACE, WEATHER, CITY, BAT, SAVE, REFRESH, SHOT, INFO.
//
// Board (arduino-esp32 3.x): ESP32S3 Dev Module, USB CDC On Boot: Disabled (the USB-C is a CH340 serial chip),
//        Flash Size: 8MB, Partition Scheme: 8M with spiffs (3MB APP/1.5MB SPIFFS), PSRAM: disabled.
#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <Preferences.h>
#include <driver/gpio.h>
#include <esp_rtc_time.h>
#include <esp_sleep.h>
#include <esp_sntp.h>
#include <esp_timer.h>
#include <math.h>
#include <sys/time.h>
#include <time.h>
#include "epd.h"
#include "faces.h"
#include "gfx.h"

#define CLOCK_VERSION "1.2"

static const int PIN_BOOT = 0, PIN_EXIT = 1, PIN_MENU = 2, PIN_DOWN = 4, PIN_OK = 5, PIN_UP = 6;
static const int PIN_LED = 19;        // the red LED (off)
static const int PIN_USB_SENSE = 44;  // UART0 RX: high only while USB powers the CH340
// buttons that wake it from deep sleep (they have 4.7k pull-ups on the board). Not BOOT: GPIO 0 low at a wake-up
// could start the download mode.
static const uint64_t WAKE_MASK = (1ULL << PIN_EXIT) | (1ULL << PIN_MENU) | (1ULL << PIN_DOWN) | (1ULL << PIN_OK) | (1ULL << PIN_UP);

static const char* DEFAULT_TZ = "CET-1CEST,M3.5.0,M10.5.0/3";
// WiFi once every 3 hours: the time (NTP) and the weather (Open-Meteo), then WiFi off again
static const uint64_t SYNC_EVERY_SAVE_US = 3ULL * 3600 * 1000000, SYNC_EVERY_AWAKE_US = 3ULL * 3600 * 1000000;
static const char* DEFAULT_PLACE = "BRÜCK/LEHNIN";
static const float DEFAULT_LAT = 52.26f, DEFAULT_LON = 12.76f;  // between Brück and Kloster Lehnin
static const uint64_t SYNC_RETRY_US = 3600ULL * 1000000;
static const int AUTO_MINS[] = {0, 1, 5, 15, 60, 1440};
static const char* const AUTO_NAMES[] = {"OFF", "EVERY MINUTE", "5 MIN", "15 MIN", "1 HOUR", "1 DAY"};
static const int CLEAN_MINS[] = {10, 30, 60};
static const char* const LANG_CODES[] = {"EN", "NL", "DE"};
static const char* const LANG_NAMES[] = {"ENGLISH", "NEDERLANDS", "DEUTSCH"};
static const int BAT_SIZES[] = {300, 500, 1000, 1500, 2000, 3000};
// the battery estimate's model (mA): asleep (ESP32 + the level shifters' leak + the 3.3 V converter), awake,
// with WiFi on, and what the charger (TP4054 type, 3k: about 330 mA) puts in
static const float I_SLEEP = 0.6f, I_AWAKE = 28.0f, I_WIFI = 100.0f, I_CHARGE = 300.0f;

struct CityCfg { String name, tz; };

// ---------------------------------------------------------------- kept through deep sleep

static const uint32_t RTC_MAGIC = 0xC10C0011;
struct RtcState {
  uint32_t magic;
  bool timeValid;
  char timeSrc[32];
  int8_t style;
  int16_t lastMinDrawn, minsSinceFull;
  char note[24];
  int16_t noteMin;          // -2: show from the next drawing on, else the minute it shows in
  uint64_t sleepStartRtc;   // esp_rtc_get_time_us() when it went to sleep
  double sleepAccum;        // seconds asleep since the time was last set from outside (for learning the drift)
  uint64_t lastSyncRtc, lastSyncTryRtc;
  float batMah;             // the battery estimate
  uint64_t batRtc, batSaveRtc, railRtc;
  bool railLow;
  uint32_t wakes;
  uint64_t lastWxRtc;       // when the weather last came in
};
RTC_DATA_ATTR static RtcState R;

// the weather, as Open-Meteo sent it (also saved in flash, so a restart still has it)
static const uint32_t WX_MAGIC = 0x57580002;
struct WxStore {
  uint32_t magic;
  uint32_t fetched;         // unix seconds
  int16_t t10, feels10;
  uint8_t hum, code, isDay, wind, gust;
  uint16_t windDir;
  uint8_t nD;
  uint32_t dStart;          // unix time of day 0 (local midnight)
  uint8_t dCode[4], dPop[4];
  int16_t dMax10[4], dMin10[4], dRain10[4];
  uint8_t nH;
  uint32_t hStart;          // unix time of hour 0
  int16_t hT10[25];
  uint8_t hPop[25], hCode[25], hDay[25];
};
RTC_DATA_ATTR static WxStore WXS;

// ---------------------------------------------------------------- settings (flash)

static Preferences prefs;
static String tzStr, ssid, pass, placeName;
static int style = S_BIG, autoIdx = 0, lang = LANG_EN, cleanIdx = 1, chipPref = epd::AUTO, batIdx = 2;
static bool h12 = false, dark = false, flip = false, powerSave = true;
static float lat = DEFAULT_LAT, lon = DEFAULT_LON, driftPpm = 0, railCal = 0;
static CityCfg cities[4] = {{"NEW YORK", "EST5EDT,M3.2.0,M11.1.0"}, {"LONDON", "GMT0BST,M3.5.0/1,M10.5.0"},
                            {"TOKYO", "JST-9"}, {"SYDNEY", "AEST-10AEDT,M10.1.0,M4.1.0/3"}};

// what's on the screen
enum Screen { SCR_CLOCK, SCR_MENU, SCR_INFO };
static Screen screen = SCR_CLOCK;
static bool needDraw = true, needFull = false, usb = false;
static uint32_t lastInput = 0, awakeUntil = 0, lastUsbCheck = 0, lastBatTick = 0;
static int wakeClickPin = -1;

static uint64_t rtcUs() { return esp_rtc_get_time_us(); }
static int batCap() { return BAT_SIZES[batIdx]; }

static int64_t nowUs() {
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  return (int64_t)tv.tv_sec * 1000000LL + tv.tv_usec;
}
static void setNowUs(int64_t us) {
  struct timeval tv = {(time_t)(us / 1000000LL), (suseconds_t)(us % 1000000LL)};
  settimeofday(&tv, nullptr);
}

static void setNote(const char* s) {
  snprintf(R.note, sizeof R.note, "%s", s);
  R.noteMin = -2;
  needDraw = true;
}

static void applyTz() {
  setenv("TZ", tzStr.c_str(), 1);
  tzset();
}

static void markSynced(const char* how) {
  time_t now = time(nullptr);
  struct tm lt;
  localtime_r(&now, &lt);
  char hm[8];
  strftime(hm, sizeof hm, "%H:%M", &lt);
  snprintf(R.timeSrc, sizeof R.timeSrc, "%s %s", how, hm);
  R.timeValid = true;
  needDraw = true;
}

// the time was just set from outside (trueUs); ourUs is what the clock thought. The difference over the time spent
// asleep since the last setting is the RC timer's drift: learn it (most of it: some is the setting's own error).
static void learnDrift(int64_t trueUs, int64_t ourUs) {
  if (R.timeValid && R.sleepAccum > 1800) {
    const double err = (trueUs - ourUs) / 1e6;
    if (fabs(err) < R.sleepAccum * 0.05) {
      const double meas = err / R.sleepAccum * 1e6;
      driftPpm = (float)fmax(-50000.0, fmin(50000.0, driftPpm + 0.8 * meas));
      prefs.putFloat("drift", driftPpm);
      Serial.printf("DRIFT %.1f s over %.0f s asleep: now correcting %+.0f ppm\n", err, R.sleepAccum, driftPpm);
    }
  }
  R.sleepAccum = 0;
}

static void saveSettings() {
  prefs.putInt("style", style);
  prefs.putInt("auto", autoIdx);
  prefs.putBool("h12", h12);
  prefs.putBool("dark", dark);
  prefs.putInt("lang", lang);
  prefs.putBool("flip", flip);
  prefs.putInt("clean", cleanIdx);
  prefs.putInt("chip", chipPref);
  prefs.putInt("bat", batIdx);
  prefs.putBool("save", powerSave);
}

// ---------------------------------------------------------------- USB power and the battery estimate

static bool usbPowered() {
  // UART0 RX reads high while the CH340 is powered from USB (its line idles high); without USB the level shifter
  // pulls it low. Data on the line makes short lows: any high sample = USB.
  for (int i = 0; i < 20; i++) {
    if (gpio_get_level((gpio_num_t)PIN_USB_SENSE)) return true;  // (the UART owns the pin: read the pad directly)
    delayMicroseconds(100);
  }
  return false;
}

// count the time since the last count: charging on USB, else at mA
static void batCount(float mA) {
  const uint64_t r = rtcUs();
  double h = (double)(int64_t)(r - R.batRtc) / 3.6e9;
  R.batRtc = r;
  if (h < 0 || h > 72) return;
  if (usb) R.batMah += (float)(I_CHARGE * h);
  else R.batMah -= (float)(mA * h);
  if (R.batMah > batCap()) R.batMah = (float)batCap();
  if (R.batMah < 0) R.batMah = 0;
  if (r - R.batSaveRtc > 3600ULL * 1000000) {  // keep it over a restart (once an hour: little flash wear)
    prefs.putFloat("batmah", R.batMah);
    R.batSaveRtc = r;
  }
}

// the 3.3 V supply, seen on the EXIT button's line (4.7k pull-up to 3.3 V) against the ESP32's own pull-down
static int railMv() {
  if (digitalRead(PIN_EXIT) == LOW) return -1;  // pressed
  pinMode(PIN_EXIT, INPUT_PULLDOWN);
  delayMicroseconds(300);
  uint32_t s = 0;
  for (int i = 0; i < 8; i++) s += analogReadMilliVolts(PIN_EXIT);
  pinMode(PIN_EXIT, INPUT);
  return (int)(s / 8);
}

static void checkRail(bool force) {
  const uint64_t r = rtcUs();
  if (!force && r - R.railRtc < 600ULL * 1000000) return;  // every 10 minutes
  R.railRtc = r;
  const int mv = railMv();
  if (mv < 500) return;
  if (usb) {  // on USB the supply is a steady 3.3 V: that's the reference
    if (fabsf(mv - railCal) > 15) { railCal = (float)mv; prefs.putFloat("railcal", railCal); }
    R.railLow = false;
  } else if (railCal > 0) {
    if (mv < railCal * 0.955f) {  // the supply sags: the battery is nearly empty
      if (!R.railLow) Serial.printf("BATTERY LOW (supply %d mV, normal %.0f)\n", mv, railCal);
      R.railLow = true;
      if (R.batMah > batCap() * 0.08f) R.batMah = batCap() * 0.08f;
    } else if (mv > railCal * 0.97f) {
      R.railLow = false;
    }
  }
}

static int batLevel() {
  if (R.railLow && !usb) return 0;
  const float f = R.batMah / batCap();
  return f > 0.66f ? 2 : f > 0.25f ? 1 : 0;
}
static bool batCharging() { return usb && R.batMah < batCap() * 0.98f; }

// ---------------------------------------------------------------- time maths

static int64_t daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (int64_t)era * 146097 + (int64_t)doe - 719468;
}

static int64_t asUtc(const struct tm& t) {
  return daysFromCivil(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday) * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
}

// the stored weather, seen from now: the coming hours from the current one, the days from today
static void fillWeather(WeatherView& w, time_t now) {
  w = WeatherView();
  static char place[32];
  snprintf(place, sizeof place, "%s", placeName.c_str());
  w.place = place;
  if (WXS.magic != WX_MAGIC || !WXS.fetched || !R.timeValid) return;
  const long age = (long)now - (long)WXS.fetched;
  if (age > 36L * 3600 || age < -3600) return;  // too old to show
  w.valid = true;
  w.ageMin = age > 0 ? (int)(age / 60) : 0;
  time_t f = WXS.fetched;
  struct tm ft;
  localtime_r(&f, &ft);
  w.updHour = ft.tm_hour; w.updMin = ft.tm_min;
  w.temp10 = WXS.t10; w.feels10 = WXS.feels10; w.humidity = WXS.hum; w.code = WXS.code; w.isDay = WXS.isDay;
  w.wind = WXS.wind; w.gust = WXS.gust; w.windDir = WXS.windDir;
  // the coming hours, from the current one
  int k = (int)(((long)now - (long)WXS.hStart) / 3600);
  if (k < 0) k = 0;
  for (int i = k; i < WXS.nH && w.nHours < 24; i++) {
    const time_t ht = (time_t)WXS.hStart + (time_t)i * 3600;
    struct tm hl;
    localtime_r(&ht, &hl);
    w.hHour[w.nHours] = hl.tm_hour;
    w.hTemp10[w.nHours] = WXS.hT10[i]; w.hPop[w.nHours] = WXS.hPop[i]; w.hCode[w.nHours] = WXS.hCode[i];
    w.hDay[w.nHours] = WXS.hDay[i];
    w.nHours++;
  }
  // an hour or more after the fetch, "now" is better taken from the hourly forecast
  if (age > 3600 && w.nHours > 0) { w.temp10 = w.hTemp10[0]; w.code = w.hCode[0]; w.isDay = w.hDay[0]; }
  // the days from today (the forecast may have been fetched yesterday evening)
  int shift = (int)(((long)now - (long)WXS.dStart) / 86400);
  if (shift < 0) shift = 0;
  for (int d = 0; d < 3; d++) {
    const int j = d + shift < WXS.nD ? d + shift : WXS.nD - 1;
    if (j < 0) break;
    w.day[d] = {WXS.dCode[j], WXS.dMax10[j], WXS.dMin10[j], WXS.dPop[j], WXS.dRain10[j]};
  }
}

static void buildView(ClockView& v, time_t now) {
  struct tm lt;
  localtime_r(&now, &lt);
  v.valid = R.timeValid;
  v.year = lt.tm_year + 1900; v.mon = lt.tm_mon + 1; v.mday = lt.tm_mday; v.wday = lt.tm_wday; v.yday = lt.tm_yday;
  v.hour = lt.tm_hour; v.min = lt.tm_min; v.sec = lt.tm_sec;
  v.h12 = h12;
  v.lang = lang;
  v.utc = (long long)now;
  v.utcOffMin = (int)((asUtc(lt) - (int64_t)now) / 60);
  static char zone[12];
  strftime(zone, sizeof zone, "%Z", &lt);
  v.zone = zone;
  v.lat = lat; v.lon = lon;
  if (style == S_WORLD) {
    v.nCities = 0;
    const int64_t here = daysFromCivil(v.year, v.mon, v.mday);
    for (int i = 0; i < 4; i++) {
      if (!cities[i].name.length() || !cities[i].tz.length()) continue;
      setenv("TZ", cities[i].tz.c_str(), 1);
      tzset();
      struct tm ct;
      localtime_r(&now, &ct);
      City& c = v.city[v.nCities++];
      snprintf(c.name, sizeof c.name, "%s", cities[i].name.c_str());
      c.hour = ct.tm_hour; c.min = ct.tm_min;
      c.dayDiff = (int)(daysFromCivil(ct.tm_year + 1900, ct.tm_mon + 1, ct.tm_mday) - here);
    }
    applyTz();
  }
  if (R.noteMin == -2) R.noteMin = lt.tm_min;
  v.note = (R.noteMin == lt.tm_min) ? R.note : "";
  static char w[40];
  snprintf(w, sizeof w, "%s", ssid.c_str());
  v.wifi = w;
  v.bat = batLevel();
  v.charging = batCharging();
  fillWeather(v.wx, now);
}

// ---------------------------------------------------------------- WiFi time (optional)

static volatile bool ntpGot = false;
static bool syncing = false, syncLoud = false;
static uint32_t syncStartMs = 0;
static int64_t syncOurUs = 0, syncTimerUs = 0;

static void onNtp(struct timeval*) { ntpGot = true; }

static void stopWifi() {
  esp_sntp_stop();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  syncing = false;
  setCpuFrequencyMhz(80);
}

static int16_t t10Of(JsonVariantConst v) { return (int16_t)lroundf((v | 0.0f) * 10); }

// the weather for lat/lon from Open-Meteo (free, no key): now, the next 25 hours, 4 days
static bool fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) return false;
  char url[640];
  snprintf(url, sizeof url,
           "https://api.open-meteo.com/v1/forecast?latitude=%.3f&longitude=%.3f"
           "&current=temperature_2m,apparent_temperature,relative_humidity_2m,weather_code,is_day,wind_speed_10m,"
           "wind_direction_10m,wind_gusts_10m"
           "&hourly=temperature_2m,precipitation_probability,weather_code,is_day"
           "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,precipitation_sum"
           "&timezone=auto&timeformat=unixtime&forecast_days=4&forecast_hours=25",
           lat, lon);
  WiFiClientSecure tls;
  tls.setInsecure();  // weather, not secrets: no certificate store needed
  HTTPClient http;
  http.setConnectTimeout(8000);
  http.setTimeout(12000);
  if (!http.begin(tls, url)) return false;
  const int code = http.GET();
  if (code != 200) {
    Serial.printf("ERR WEATHER HTTP %d\n", code);
    http.end();
    return false;
  }
  String body = http.getString();
  http.end();
  JsonDocument doc;
  if (deserializeJson(doc, body)) { Serial.println("ERR WEATHER JSON"); return false; }
  JsonObjectConst cur = doc["current"];
  if (cur.isNull()) { Serial.println("ERR WEATHER NO DATA"); return false; }
  WxStore w = {};
  w.magic = WX_MAGIC;
  w.fetched = (uint32_t)time(nullptr);
  w.t10 = t10Of(cur["temperature_2m"]);
  w.feels10 = t10Of(cur["apparent_temperature"]);
  w.hum = cur["relative_humidity_2m"] | 0;
  w.code = cur["weather_code"] | 0;
  w.isDay = cur["is_day"] | 1;
  w.wind = (uint8_t)lroundf(cur["wind_speed_10m"] | 0.0f);
  w.gust = (uint8_t)lroundf(cur["wind_gusts_10m"] | 0.0f);
  w.windDir = cur["wind_direction_10m"] | 0;
  JsonObjectConst hr = doc["hourly"];
  JsonArrayConst ht = hr["time"];
  const uint32_t now = w.fetched;
  int start = 0;
  if (R.timeValid)
    for (int i = 0; i < (int)ht.size(); i++)
      if ((uint32_t)(ht[i] | 0UL) + 3600 > now) { start = i; break; }
  for (int i = start; i < (int)ht.size() && w.nH < 25; i++) {
    if (w.nH == 0) w.hStart = ht[i] | 0UL;
    w.hT10[w.nH] = t10Of(hr["temperature_2m"][i]);
    w.hPop[w.nH] = hr["precipitation_probability"][i] | 0;
    w.hCode[w.nH] = hr["weather_code"][i] | 0;
    w.hDay[w.nH] = hr["is_day"][i] | 1;
    w.nH++;
  }
  JsonObjectConst dl = doc["daily"];
  JsonArrayConst dt = dl["time"];
  for (int i = 0; i < (int)dt.size() && w.nD < 4; i++) {
    if (w.nD == 0) w.dStart = dt[i] | 0UL;
    w.dCode[w.nD] = dl["weather_code"][i] | 0;
    w.dMax10[w.nD] = t10Of(dl["temperature_2m_max"][i]);
    w.dMin10[w.nD] = t10Of(dl["temperature_2m_min"][i]);
    w.dPop[w.nD] = dl["precipitation_probability_max"][i] | 0;
    w.dRain10[w.nD] = t10Of(dl["precipitation_sum"][i]);
    w.nD++;
  }
  if (!w.nH || !w.nD) { Serial.println("ERR WEATHER INCOMPLETE"); return false; }
  WXS = w;
  prefs.putBytes("wx", &WXS, sizeof WXS);
  R.lastWxRtc = rtcUs();
  Serial.printf("OK WEATHER %.1f C code %d, today %.1f..%.1f C rain %d%%, %d hours, %d days\n", w.t10 / 10.0f, w.code,
                w.dMin10[0] / 10.0f, w.dMax10[0] / 10.0f, w.dPop[0], w.nH, w.nD);
  return true;
}

static void startSync(bool loud) {
  if (!ssid.length() || syncing) return;
  batCount(I_AWAKE);
  ntpGot = false;
  syncing = true;
  syncLoud = loud || !R.timeValid;
  syncStartMs = millis();
  syncOurUs = nowUs();
  syncTimerUs = esp_timer_get_time();
  R.lastSyncTryRtc = rtcUs();
  setCpuFrequencyMhz(160);  // the HTTPS handshake for the weather goes a lot quicker
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());
  sntp_set_time_sync_notification_cb(onNtp);
  configTzTime(tzStr.c_str(), "pool.ntp.org", "time.google.com", "time.cloudflare.com");
  Serial.println("NTP START");
  if (!R.timeValid) needDraw = true;
}

static bool syncDue() {
  if (!ssid.length() || syncing) return false;
  const uint64_t r = rtcUs();
  const uint64_t every = (powerSave && !usb) ? SYNC_EVERY_SAVE_US : SYNC_EVERY_AWAKE_US;
  const bool wxStale = !R.lastWxRtc || r - R.lastWxRtc > every;
  const bool stale = !R.lastSyncRtc || r - R.lastSyncRtc > every || !R.timeValid || wxStale;
  return stale && (!R.lastSyncTryRtc || r - R.lastSyncTryRtc > SYNC_RETRY_US);
}

static void pollSync() {
  if (!syncing) {
    if (syncDue()) startSync(false);
    return;
  }
  if (ntpGot) {
    const int64_t trueUs = nowUs();
    const int64_t ourUs = syncOurUs + (esp_timer_get_time() - syncTimerUs);
    learnDrift(trueUs, ourUs);
    markSynced("NTP");
    R.lastSyncRtc = rtcUs();
    R.lastMinDrawn = -1;  // the minute may have changed
    if (syncLoud) { setNote("TIME OK (NTP)"); needFull = true; }
    Serial.printf("OK NTP (was %+.1f s off)\n", (trueUs - ourUs) / 1e6);
    if (fetchWeather()) needDraw = true;
    batCount(I_WIFI);
    stopWifi();
  } else if (millis() - syncStartMs > (usb ? 40000UL : 20000UL)) {
    const bool conn = WiFi.status() == WL_CONNECTED;
    Serial.println(conn ? "ERR NTP NO ANSWER" : "ERR NTP NO WIFI");
    if (conn && R.timeValid && fetchWeather()) needDraw = true;
    if (syncLoud) setNote(conn ? "NTP: NO ANSWER" : "WIFI: NOT FOUND");
    batCount(I_WIFI);
    stopWifi();
  }
}

static void scanWifi() {
  if (syncing) stopWifi();
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  const int n = WiFi.scanNetworks();
  int idx[40];
  int m = n < 40 ? n : 40;
  for (int i = 0; i < m; i++) idx[i] = i;
  for (int i = 1; i < m; i++)
    for (int j = i; j > 0 && WiFi.RSSI(idx[j - 1]) < WiFi.RSSI(idx[j]); j--) { int t = idx[j]; idx[j] = idx[j - 1]; idx[j - 1] = t; }
  for (int k = 0; k < m; k++) {
    const int i = idx[k];
    if (!WiFi.SSID(i).length()) continue;
    Serial.printf("NET %d|%d|%d|%s\n", (int)WiFi.RSSI(i), (int)WiFi.channel(i), WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? 1 : 0,
                  WiFi.SSID(i).c_str());
  }
  WiFi.scanDelete();
  WiFi.mode(WIFI_OFF);
  Serial.println("END SCAN");
}

// ---------------------------------------------------------------- menu

enum { MI_STYLE, MI_AUTO, MI_HOURS, MI_COLOURS, MI_LANG, MI_SCREEN, MI_CLEAN, MI_TIME, MI_DATE, MI_WIFI, MI_POWER, MI_BAT,
       MI_CHIP, MI_INFO, MI_EXIT, MI_N };
static int menuSel = 0, menuTop = 0;
static bool editing = false;
static int editPart = 0;        // SET TIME: 0 hours, 1 minutes; SET DATE: 0 day, 1 month, 2 year
static struct tm editTm;
static int chipEdit = 0;

static int daysIn(int y, int m) {
  static const int D[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
  return D[m - 1];
}

static const char* levelName(int l) { return l >= 2 ? "FULL" : l == 1 ? "MEDIUM" : "LOW"; }

static void buildMenu(MenuView& m) {
  m.title = "SETUP";
  m.n = MI_N;
  m.sel = menuSel;
  m.top = menuTop;
  m.editing = editing;
  static const char* const labels[MI_N] = {"FACE", "AUTO CHANGE", "HOURS", "COLOURS", "LANGUAGE", "SCREEN", "CLEAN EVERY",
                                           "SET TIME", "SET DATE", "WIFI TIME", "POWER SAVE", "BATTERY", "SCREEN CHIP", "INFO", "EXIT"};
  for (int i = 0; i < MI_N; i++) { m.item[i].label = labels[i]; m.item[i].value[0] = 0; }
  snprintf(m.item[MI_STYLE].value, 24, "%02d %s", style + 1, styleName(style));
  snprintf(m.item[MI_AUTO].value, 24, "%s", AUTO_NAMES[autoIdx]);
  snprintf(m.item[MI_HOURS].value, 24, "%s", h12 ? "12H" : "24H");
  snprintf(m.item[MI_COLOURS].value, 24, "%s", dark ? "INK (DARK)" : "PAPER");
  snprintf(m.item[MI_LANG].value, 24, "%s", LANG_NAMES[lang]);
  snprintf(m.item[MI_SCREEN].value, 24, "%s", flip ? "UPSIDE DOWN" : "NORMAL");
  snprintf(m.item[MI_CLEAN].value, 24, "%d MIN", CLEAN_MINS[cleanIdx]);
  time_t now = time(nullptr);
  struct tm lt;
  localtime_r(&now, &lt);
  const struct tm& t = (editing && (menuSel == MI_TIME || menuSel == MI_DATE)) ? editTm : lt;
  if (editing && menuSel == MI_TIME)
    snprintf(m.item[MI_TIME].value, 24, editPart == 0 ? "[%02d]:%02d" : "%02d:[%02d]", t.tm_hour, t.tm_min);
  else
    snprintf(m.item[MI_TIME].value, 24, R.timeValid ? "%02d:%02d" : "--:--", t.tm_hour, t.tm_min);
  if (editing && menuSel == MI_DATE) {
    const char* f = editPart == 0 ? "[%02d].%02d.%04d" : editPart == 1 ? "%02d.[%02d].%04d" : "%02d.%02d.[%04d]";
    snprintf(m.item[MI_DATE].value, 24, f, t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
  } else {
    snprintf(m.item[MI_DATE].value, 24, R.timeValid ? "%02d.%02d.%04d" : "--.--.----", t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
  }
  if (syncing) snprintf(m.item[MI_WIFI].value, 24, "SYNCING...");
  else snprintf(m.item[MI_WIFI].value, 24, "%s", ssid.length() ? ssid.substring(0, 18).c_str() : "NOT SET");
  snprintf(m.item[MI_POWER].value, 24, "%s", powerSave ? "ON (SLEEPS)" : "OFF (AWAKE)");
  if (editing && menuSel == MI_BAT) snprintf(m.item[MI_BAT].value, 24, "[%d MAH]", batCap());
  else snprintf(m.item[MI_BAT].value, 24, "%s %d MAH", usb ? (batCharging() ? "USB+" : "USB") : levelName(batLevel()), batCap());
  const int c = editing && menuSel == MI_CHIP ? chipEdit : chipPref;
  if (c == epd::AUTO) snprintf(m.item[MI_CHIP].value, 24, "AUTO: %s", epd::chipName());
  else snprintf(m.item[MI_CHIP].value, 24, "%s", c == epd::SSD1680 ? "SSD1680" : "JD79661");
  m.hint = editing ? "DIAL: CHANGE   PRESS: OK   EXIT: OK" : "DIAL: MOVE   PRESS: CHANGE   EXIT/MENU: CLOSE";
}

static void openMenu() {
  screen = SCR_MENU;
  menuSel = 0; menuTop = 0; editing = false;
  needDraw = true;
}

static void closeMenu() {
  screen = SCR_CLOCK;
  editing = false;
  saveSettings();
  needDraw = true;
  needFull = true;  // a clean picture after the menu
}

static void startEdit() {
  time_t now = time(nullptr);
  if (!R.timeValid) {  // start from the day this program was built
    static const char* M = "JanFebMarAprMayJunJulAugSepOctNovDec";
    char mon[4] = {__DATE__[0], __DATE__[1], __DATE__[2], 0};
    struct tm b = {};
    b.tm_year = atoi(__DATE__ + 7) - 1900;
    b.tm_mon = (int)((strstr(M, mon) - M) / 3);
    b.tm_mday = atoi(__DATE__ + 4);
    b.tm_hour = 12;
    b.tm_isdst = -1;
    editTm = b;
  } else {
    localtime_r(&now, &editTm);
  }
  editPart = 0;
}

static void commitTime() {
  editTm.tm_sec = 0;
  editTm.tm_isdst = -1;
  time_t t = mktime(&editTm);  // local time, with the time zone's rules
  setNowUs((int64_t)t * 1000000LL);
  R.sleepAccum = 0;            // set by hand: too rough to learn the drift from
  markSynced("MANUAL");
  R.lastMinDrawn = -1;
}

static void menuChange(int d) {  // dial while editing
  switch (menuSel) {
    case MI_STYLE: style = (style + d + NSTYLES) % NSTYLES; break;
    case MI_AUTO: autoIdx = (autoIdx + d + 6) % 6; break;
    case MI_HOURS: h12 = !h12; break;
    case MI_COLOURS: dark = !dark; needFull = true; break;
    case MI_LANG: lang = (lang + d + NLANGS) % NLANGS; break;
    case MI_SCREEN: flip = !flip; needFull = true; break;
    case MI_CLEAN: cleanIdx = (cleanIdx + d + 3) % 3; break;
    case MI_POWER: powerSave = !powerSave; break;
    case MI_BAT: {
      const float f = R.batMah / batCap();
      batIdx = (batIdx + d + 6) % 6;
      R.batMah = f * batCap();
      break;
    }
    case MI_CHIP: chipEdit = (chipEdit + d + 3) % 3; break;
    case MI_TIME:
      if (editPart == 0) editTm.tm_hour = (editTm.tm_hour + d + 24) % 24;
      else editTm.tm_min = (editTm.tm_min + d + 60) % 60;
      break;
    case MI_DATE:
      if (editPart == 0) editTm.tm_mday = (editTm.tm_mday - 1 + d + daysIn(editTm.tm_year + 1900, editTm.tm_mon + 1)) %
                                          daysIn(editTm.tm_year + 1900, editTm.tm_mon + 1) + 1;
      else if (editPart == 1) {
        editTm.tm_mon = (editTm.tm_mon + d + 12) % 12;
        const int dim = daysIn(editTm.tm_year + 1900, editTm.tm_mon + 1);
        if (editTm.tm_mday > dim) editTm.tm_mday = dim;
      } else {
        editTm.tm_year += d;
        if (editTm.tm_year < 124) editTm.tm_year = 124;
        if (editTm.tm_year > 199) editTm.tm_year = 199;
      }
      break;
  }
  needDraw = true;
}

static void finishEdit() {
  if (menuSel == MI_TIME || menuSel == MI_DATE) commitTime();
  if (menuSel == MI_CHIP && chipEdit != chipPref) {
    chipPref = chipEdit;
    epd::begin((epd::Chip)chipPref);
    needFull = true;
  }
  editing = false;
  saveSettings();
  needDraw = true;
}

static void menuPress() {
  if (!editing) {
    switch (menuSel) {
      case MI_EXIT: closeMenu(); return;
      case MI_INFO: screen = SCR_INFO; needDraw = true; return;
      case MI_WIFI:
        if (ssid.length()) { startSync(true); needDraw = true; }
        return;
      case MI_TIME: case MI_DATE: startEdit(); break;
      case MI_CHIP: chipEdit = chipPref; break;
    }
    editing = true;
    needDraw = true;
    return;
  }
  // pressed while editing: next part, or done
  if (menuSel == MI_TIME && editPart < 1) { editPart++; needDraw = true; return; }
  if (menuSel == MI_DATE && editPart < 2) { editPart++; needDraw = true; return; }
  finishEdit();
}

static void menuBack() {
  if (editing) finishEdit();  // EXIT while editing keeps what's set so far
  else closeMenu();
}

static void menuMove(int d) {
  menuSel = (menuSel + d + MI_N) % MI_N;
  if (menuSel < menuTop) menuTop = menuSel;
  if (menuSel >= menuTop + 7) menuTop = menuSel - 6;
  needDraw = true;
}

// ---------------------------------------------------------------- buttons

struct Button {
  int pin;
  bool down = false, held = false;
  uint32_t t0 = 0, lastRep = 0;
};
static Button bUp{PIN_UP}, bDown{PIN_DOWN}, bOk{PIN_OK}, bMenu{PIN_MENU}, bExit{PIN_EXIT}, bBoot{PIN_BOOT};
static Button* const BUTTONS[] = {&bUp, &bDown, &bOk, &bMenu, &bExit, &bBoot};

// 1 = click, 2 = held 0.7 s (once), 3 = auto-repeat while held (when repeat is on)
static int pollButton(Button& b, bool repeat = false) {
  const bool d = digitalRead(b.pin) == LOW;
  const uint32_t now = millis();
  if (d && !b.down) { b.down = true; b.held = false; b.t0 = b.lastRep = now; return 0; }
  if (d && b.down) {
    if (!b.held && now - b.t0 > 700) { b.held = true; b.lastRep = now; return repeat ? 3 : 2; }
    if (b.held && repeat && now - b.lastRep > 180) { b.lastRep = now; return 3; }
    return 0;
  }
  if (!d && b.down) {
    b.down = false;
    if (!b.held && now - b.t0 > 25) return 1;
  }
  return 0;
}

static bool anyButtonDown() {
  for (Button* b : BUTTONS)
    if (digitalRead(b->pin) == LOW) return true;
  return false;
}

static void showStyleNote() {
  char s[24];
  snprintf(s, sizeof s, "%02d %s", style + 1, styleName(style));
  setNote(s);
}

static void pollButtons() {
  const bool editingNow = screen == SCR_MENU && editing;
  int up = pollButton(bUp, editingNow), dn = pollButton(bDown, editingNow);
  int ok = pollButton(bOk), mn = pollButton(bMenu), ex = pollButton(bExit), bt = pollButton(bBoot);
  if (wakeClickPin >= 0) {  // the press that woke it up (already let go while it was starting)
    if (wakeClickPin == PIN_UP) up = 1;
    if (wakeClickPin == PIN_DOWN) dn = 1;
    if (wakeClickPin == PIN_OK) ok = 1;
    if (wakeClickPin == PIN_MENU) mn = 1;
    if (wakeClickPin == PIN_EXIT) ex = 1;
    wakeClickPin = -1;
  }
  if (up || dn || ok || mn || ex || bt) {
    lastInput = millis();
    if (awakeUntil < millis() + 6000) awakeUntil = millis() + 6000;  // stay up a moment for the next press
  }

  if (screen == SCR_INFO) {
    if (up == 1 || dn == 1 || ok == 1 || mn == 1 || ex == 1) { screen = SCR_MENU; needDraw = true; }
    return;
  }
  if (screen == SCR_MENU) {
    if (editing) {
      if (up == 1 || up == 3) menuChange(+1);
      if (dn == 1 || dn == 3) menuChange(-1);
    } else {
      if (up == 1) menuMove(-1);
      if (dn == 1) menuMove(+1);
    }
    if (ok == 1) menuPress();
    if (ex == 1) menuBack();
    if (mn == 1) closeMenu();
    return;
  }
  // the clock
  if (up == 1) { style = (style + NSTYLES - 1) % NSTYLES; prefs.putInt("style", style); showStyleNote(); }
  if (dn == 1) { style = (style + 1) % NSTYLES; prefs.putInt("style", style); showStyleNote(); }
  if (ok == 1 || mn == 1) openMenu();
  if (ex == 1) { needDraw = true; needFull = true; }
  if (ex == 2) { dark = !dark; prefs.putBool("dark", dark); needDraw = true; needFull = true; }
  if (bt == 2) {
    if (ssid.length()) { startSync(true); setNote("WIFI TIME..."); }
    else setNote("NO WIFI: error.blue/eink");
  }
}

// ---------------------------------------------------------------- the screen

static void draw() {
  time_t now = time(nullptr);
  bool full = needFull;
  if (screen == SCR_MENU) {
    MenuView m = {};
    buildMenu(m);
    drawMenu(m);
  } else if (screen == SCR_INFO) {
    char ver[40], chip[40], drift[40], wifi[40], bat[48], pwr[40], mac[24];
    snprintf(ver, sizeof ver, "CLOCK.EXE %s", CLOCK_VERSION);
    snprintf(chip, sizeof chip, "%s%s, %lu ms", epd::chipName(), epd::autoDetected() ? " (auto)" : "", (unsigned long)epd::lastMs());
    snprintf(drift, sizeof drift, "%+.0f ppm (%+.1f s/day) corrected", driftPpm, driftPpm * 0.0864f);
    snprintf(wifi, sizeof wifi, "%s", ssid.length() ? ssid.c_str() : "not set (error.blue/eink)");
    snprintf(bat, sizeof bat, "%s ~%d%% of %d mAh (estimate)%s", usb ? (batCharging() ? "CHARGING" : "FULL, USB") : levelName(batLevel()),
             (int)(R.batMah * 100 / batCap()), batCap(), R.railLow ? ", supply low" : "");
    snprintf(pwr, sizeof pwr, "%s", usb ? "USB: awake" : powerSave ? "battery: sleeps between minutes" : "battery: always awake");
    uint8_t m6[6];
    WiFi.macAddress(m6);
    snprintf(mac, sizeof mac, "%02X:%02X:%02X:%02X:%02X:%02X", m6[0], m6[1], m6[2], m6[3], m6[4], m6[5]);
    const char* keys[] = {"PROGRAM", "SCREEN", "TIME FROM", "DRIFT", "WIFI", "BATTERY", "POWER", "MAC"};
    const char* vals[] = {ver, chip, R.timeSrc, drift, wifi, bat, pwr, mac};
    drawInfo("INFO", keys, vals, 8, "ANY KEY: BACK");
  } else {
    ClockView v;
    buildView(v, now);
    if (!R.timeValid) {
      v.syncing = syncing;
      drawNotSet(v);
    } else {
      drawFace(style, v);
    }
    struct tm lt;
    localtime_r(&now, &lt);
    R.lastMinDrawn = lt.tm_min;
  }
  const bool partialOk = epd::chip() == epd::SSD1680;
  if (screen == SCR_CLOCK && R.minsSinceFull >= CLEAN_MINS[cleanIdx]) full = true;
  if (!epd::show(g::fb, full, flip, dark)) Serial.println("ERR SCREEN (no answer)");
  if (full || !partialOk) R.minsSinceFull = 0;
  needDraw = needFull = false;
}

static void bootScreen() {
  char l2[40], l3[40], l4[40], l5[40], l6[40];
  snprintf(l2, sizeof l2, "ESP32-S3 %d MHz .......... OK", (int)getCpuFrequencyMhz());
  snprintf(l3, sizeof l3, "E-PAPER 250x122 %s .. OK", epd::chipName());
  snprintf(l4, sizeof l4, "POWER .... %s", usb ? "USB" : powerSave ? "BATTERY, SAVING" : "BATTERY");
  snprintf(l5, sizeof l5, "WIFI ..... %s", ssid.length() ? ssid.c_str() : "NOT SET");
  snprintf(l6, sizeof l6, "TIME ..... %s", R.timeValid ? "OK" : (ssid.length() ? "FROM WIFI" : "NOT SET"));
  BootView b = {};
  const char* lines[] = {"ERROR-BIOS 1.1  (C) error.blue", "", l2, l3, l4, l5, l6, "", "C:\\>CLOCK.EXE"};
  b.n = 9;
  for (int i = 0; i < b.n; i++) b.lines[i] = lines[i];
  drawBoot(b);
  epd::show(g::fb, true, flip, false);
}

// ---------------------------------------------------------------- deep sleep

static void goSleep(uint64_t timerUs) {
  batCount(I_AWAKE);
  R.style = (int8_t)style;
  R.wakes++;
  Serial.printf("SLEEP %s\n", timerUs ? "till the next minute" : "till a button");
  Serial.flush();
  epd::holdForSleep();
  esp_sleep_enable_ext1_wakeup_io(WAKE_MASK, ESP_EXT1_WAKEUP_ANY_LOW);
  if (timerUs) esp_sleep_enable_timer_wakeup(timerUs);
  R.sleepStartRtc = rtcUs();
  esp_deep_sleep_start();
}

static void maybeSleep() {
  if (!powerSave || usb || syncing || screen != SCR_CLOCK || needDraw) return;
  if ((int32_t)(millis() - awakeUntil) < 0) return;
  if (anyButtonDown()) return;
  if (!R.timeValid) {
    // no time: sleep till a button (and try WiFi again in an hour, if it has some)
    goSleep(ssid.length() ? 3600ULL * 1000000 + 5000000 : 0);
    return;
  }
  if (syncDue()) { startSync(false); return; }
  const int64_t now = nowUs();
  const int64_t toNext = 60000000LL - (now % 60000000LL);
  if (toNext < 1500000) return;  // nearly the next minute: draw it awake, then sleep
  // the RC timer runs (1 + drift) slow: sleep that much less, and land just after the minute
  const double rtcWait = toNext / (1.0 + driftPpm * 1e-6) + 40000;
  goSleep((uint64_t)rtcWait);
}

// woken from deep sleep: count the sleep and correct the time for the timer's drift
static void afterSleep() {
  const uint64_t r = rtcUs();
  const int64_t slept = (int64_t)(r - R.sleepStartRtc);
  if (slept > 0 && slept < 3LL * 86400 * 1000000) {
    if (R.timeValid && driftPpm != 0) setNowUs(nowUs() + (int64_t)(slept * (double)driftPpm * 1e-6));
    R.sleepAccum += slept / 1e6;
  }
  batCount(I_SLEEP);
}

// ---------------------------------------------------------------- USB commands

static void sendShot() {  // the drawing as hex, 32 bytes per row, 122 rows
  Serial.print("SHOT ");
  static const char* H = "0123456789abcdef";
  for (int i = 0; i < g::H * g::STRIDE; i++) { Serial.write(H[g::fb[i] >> 4]); Serial.write(H[g::fb[i] & 15]); }
  Serial.printf(" dark=%d\n", dark);
}

static void handleLine(String s) {
  s.trim();
  if (!s.length()) return;
  lastInput = millis();
  int sp = s.indexOf(' ');
  String c = sp < 0 ? s : s.substring(0, sp);
  String arg = sp < 0 ? String() : s.substring(sp + 1);
  c.toUpperCase();

  if (c == "HELLO" || c == "VER" || c == "?") {
    Serial.printf("EINK-CLOCK %s chip=%s valid=%d usb=%d\n", CLOCK_VERSION, epd::chipName(), R.timeValid ? 1 : 0, usb ? 1 : 0);
  } else if (c == "TIME") {  // TIME <unix seconds, UTC, may have decimals>
    double e = arg.toDouble();
    if (e < 1600000000.0) { Serial.println("ERR TIME"); return; }
    const int64_t trueUs = (int64_t)(e * 1e6);
    learnDrift(trueUs, nowUs());
    setNowUs(trueUs);
    markSynced("PC");
    R.lastMinDrawn = -1;
    needFull = true;
    Serial.println("OK TIME");
  } else if (c == "TZ") {  // TZ <POSIX zone>, e.g. CET-1CEST,M3.5.0,M10.5.0/3
    arg.trim();
    if (!arg.length() || arg.length() > 60) { Serial.println("ERR TZ"); return; }
    tzStr = arg;
    prefs.putString("tz", tzStr);
    applyTz();
    needDraw = true;
    Serial.println("OK TZ");
  } else if (c == "WIFI") {  // WIFI <name><TAB><password>  /  WIFI OFF
    if (!arg.length() || arg.equalsIgnoreCase("OFF")) {
      ssid = pass = "";
      prefs.putString("ssid", "");
      prefs.putString("pass", "");
      if (syncing) stopWifi();
      Serial.println("OK WIFI OFF");
    } else {
      int t = arg.indexOf('\t');
      ssid = t < 0 ? arg : arg.substring(0, t);
      pass = t < 0 ? String() : arg.substring(t + 1);
      if (ssid.length() > 32 || pass.length() > 64) { Serial.println("ERR WIFI TOO LONG"); return; }
      prefs.putString("ssid", ssid);
      prefs.putString("pass", pass);
      Serial.println("OK WIFI");
      R.lastSyncTryRtc = 0;
      startSync(true);
    }
    needDraw = true;
  } else if (c == "SYNC") {
    if (ssid.length()) { startSync(true); Serial.println("OK SYNC"); }
    else Serial.println("ERR NO WIFI");
  } else if (c == "SCAN") {
    scanWifi();
  } else if (c == "STYLES") {
    for (int i = 0; i < NSTYLES; i++) Serial.printf("STYLE %d %s\n", i + 1, styleName(i));
    Serial.printf("END STYLES %d\n", style + 1);
  } else if (c == "STYLE" || c == "NEXT" || c == "PREV") {
    int n = c == "NEXT" ? style + 1 : c == "PREV" ? style - 1 : arg.toInt() - 1;
    if (c == "STYLE" && (n < 0 || n >= NSTYLES)) { Serial.println("ERR STYLE"); return; }
    style = (n + NSTYLES) % NSTYLES;
    prefs.putInt("style", style);
    if (screen != SCR_CLOCK) { screen = SCR_CLOCK; needFull = true; }
    showStyleNote();
    Serial.printf("OK STYLE %d %s\n", style + 1, styleName(style));
  } else if (c == "AUTO") {  // AUTO <minutes: 0, 1, 5, 15, 60, 1440>
    const int m = arg.toInt();
    int k = 0;
    for (int i = 0; i < 6; i++) if (AUTO_MINS[i] == m) k = i;
    autoIdx = k;
    prefs.putInt("auto", autoIdx);
    Serial.printf("OK AUTO %s\n", AUTO_NAMES[autoIdx]);
  } else if (c == "MODE") {
    h12 = arg.toInt() == 12;
    prefs.putBool("h12", h12);
    needDraw = true;
    Serial.println("OK MODE");
  } else if (c == "DARK" || c == "PAPER") {
    dark = c == "DARK" ? arg.toInt() != 0 : arg.toInt() == 0;
    prefs.putBool("dark", dark);
    needDraw = needFull = true;
    Serial.println("OK DARK");
  } else if (c == "LANG") {
    arg.toUpperCase();
    int k = -1;
    for (int i = 0; i < NLANGS; i++) if (arg == LANG_CODES[i]) k = i;
    if (k < 0) { Serial.println("ERR LANG (EN, NL or DE)"); return; }
    lang = k;
    prefs.putInt("lang", lang);
    needDraw = true;
    Serial.printf("OK LANG %s\n", LANG_CODES[lang]);
  } else if (c == "FLIP") {
    flip = arg.toInt() != 0;
    prefs.putBool("flip", flip);
    needDraw = needFull = true;
    Serial.println("OK FLIP");
  } else if (c == "CLEAN") {
    const int m = arg.toInt();
    cleanIdx = m <= 10 ? 0 : m <= 30 ? 1 : 2;
    prefs.putInt("clean", cleanIdx);
    Serial.printf("OK CLEAN %d\n", CLEAN_MINS[cleanIdx]);
  } else if (c == "CHIP") {  // CHIP AUTO / SSD1680 / JD79661
    arg.toUpperCase();
    chipPref = arg == "SSD1680" ? epd::SSD1680 : arg == "JD79661" ? epd::JD79661 : epd::AUTO;
    prefs.putInt("chip", chipPref);
    epd::begin((epd::Chip)chipPref);
    needDraw = needFull = true;
    Serial.printf("OK CHIP %s%s\n", epd::chipName(), epd::autoDetected() ? " (auto)" : "");
  } else if (c == "BAT") {  // BAT <mAh: 300 500 1000 1500 2000 3000>  /  BAT FULL (it is full now)
    arg.toUpperCase();
    if (arg == "FULL") {
      R.batMah = (float)batCap();
      R.railLow = false;
    } else {
      const int m = arg.toInt();
      int k = -1;
      for (int i = 0; i < 6; i++) if (BAT_SIZES[i] == m) k = i;
      if (k < 0) { Serial.println("ERR BAT (300, 500, 1000, 1500, 2000, 3000 or FULL)"); return; }
      const float f = R.batMah / batCap();
      batIdx = k;
      R.batMah = f * batCap();
      prefs.putInt("bat", batIdx);
    }
    prefs.putFloat("batmah", R.batMah);
    needDraw = true;
    Serial.printf("OK BAT %d %s\n", batCap(), levelName(batLevel()));
  } else if (c == "SAVE") {  // SAVE 1 = sleep between minutes on battery, SAVE 0 = always awake
    powerSave = arg.toInt() != 0;
    prefs.putBool("save", powerSave);
    Serial.printf("OK SAVE %d\n", powerSave);
  } else if (c == "LOC") {  // LOC <latitude> <longitude>
    int k = arg.indexOf(' ');
    if (k < 0) { Serial.println("ERR LOC"); return; }
    float a = arg.substring(0, k).toFloat(), b = arg.substring(k + 1).toFloat();
    if (a < -90 || a > 90 || b < -180 || b > 180) { Serial.println("ERR LOC"); return; }
    lat = a; lon = b;
    prefs.putFloat("lat", lat);
    prefs.putFloat("lon", lon);
    R.lastWxRtc = 0;  // fetch the weather for the new place at the next WiFi
    R.lastSyncTryRtc = 0;
    needDraw = true;
    Serial.println("OK LOC");
  } else if (c == "PLACE") {  // PLACE <name for the weather faces>
    arg.trim();
    if (!arg.length() || arg.length() > 24) { Serial.println("ERR PLACE"); return; }
    placeName = arg;
    placeName.toUpperCase();
    prefs.putString("place", placeName);
    needDraw = true;
    Serial.printf("OK PLACE %s\n", placeName.c_str());
  } else if (c == "WEATHER") {  // WEATHER: what it has; WEATHER NOW: fetch it now (WiFi)
    arg.toUpperCase();
    if (arg == "NOW") {
      if (!ssid.length()) { Serial.println("ERR NO WIFI"); return; }
      R.lastWxRtc = 0;
      startSync(true);
      Serial.println("OK WEATHER NOW");
      return;
    }
    ClockView v;
    buildView(v, time(nullptr));
    const WeatherView& w = v.wx;
    if (!w.valid) { Serial.println("WEATHER none"); return; }
    Serial.printf("WEATHER place=%s t=%.1f feels=%.1f code=%d (%s) wind=%d dir=%d max=%.1f min=%.1f pop=%d age=%dmin hours=%d\n",
                  w.place, w.temp10 / 10.0f, w.feels10 / 10.0f, w.code, wxName(LANG_EN, w.code), w.wind, w.windDir,
                  w.day[0].max10 / 10.0f, w.day[0].min10 / 10.0f, w.day[0].pop, w.ageMin, w.nHours);
  } else if (c == "CITY") {  // CITY <1-4> <NAME>|<POSIX zone>   (CITY 3 - = none)
    int k = arg.indexOf(' ');
    const int n = (k < 0 ? arg : arg.substring(0, k)).toInt();
    if (n < 1 || n > 4 || k < 0) { Serial.println("ERR CITY"); return; }
    String rest = arg.substring(k + 1);
    int bar = rest.indexOf('|');
    if (rest == "-") { cities[n - 1].name = ""; cities[n - 1].tz = ""; }
    else if (bar < 1) { Serial.println("ERR CITY"); return; }
    else {
      cities[n - 1].name = rest.substring(0, bar).substring(0, 13);
      cities[n - 1].name.toUpperCase();
      cities[n - 1].tz = rest.substring(bar + 1).substring(0, 60);
    }
    char key[8];
    snprintf(key, sizeof key, "city%d", n);
    prefs.putString(key, cities[n - 1].name + "|" + cities[n - 1].tz);
    needDraw = true;
    Serial.println("OK CITY");
  } else if (c == "REFRESH") {
    needDraw = needFull = true;
    Serial.println("OK REFRESH");
  } else if (c == "SHOT") {
    sendShot();
  } else if (c == "INFO") {
    Serial.printf("INFO v=%s chip=%s auto=%d valid=%d utc=%ld src=%s tz=%s wifi=%s style=%d h12=%d dark=%d lang=%s flip=%d "
                  "autoMin=%d clean=%d lat=%.2f lon=%.2f ms=%lu usb=%d save=%d bat=%s batPct=%d batCap=%d charging=%d "
                  "railLow=%d rail=%.0f drift=%.0f wakes=%lu wxAge=%ld place=%s heap=%u\n",
                  CLOCK_VERSION, epd::chipName(), epd::autoDetected(), R.timeValid, (long)time(nullptr), R.timeSrc, tzStr.c_str(),
                  ssid.length() ? ssid.c_str() : "-", style + 1, h12, dark, LANG_CODES[lang], flip, AUTO_MINS[autoIdx],
                  CLEAN_MINS[cleanIdx], lat, lon, (unsigned long)epd::lastMs(), usb, powerSave, levelName(batLevel()),
                  (int)(R.batMah * 100 / batCap()), batCap(), batCharging(), R.railLow, railCal, driftPpm,
                  (unsigned long)R.wakes, WXS.magic == WX_MAGIC && WXS.fetched ? (long)(time(nullptr) - WXS.fetched) / 60 : -1L,
                  placeName.c_str(), (unsigned)ESP.getFreeHeap());
  } else {
    Serial.println("ERR ?");
  }
}

static void pollSerial() {
  static String line;
  while (Serial.available()) {
    char ch = (char)Serial.read();
    if (ch == '\n') {
      handleLine(line);
      line = "";
    } else if (ch != '\r' && ch != 0 && line.length() < 200) {
      line += ch;
    }
  }
}

// ----------------------------------------------------------------

static void loadSettings() {
  prefs.begin("eclock", false);
  tzStr = prefs.getString("tz", DEFAULT_TZ);
  ssid = prefs.getString("ssid", "");
  pass = prefs.getString("pass", "");
  style = prefs.getInt("style", S_BIG);
  if (style < 0 || style >= NSTYLES) style = S_BIG;
  autoIdx = constrain(prefs.getInt("auto", 0), 0, 5);
  h12 = prefs.getBool("h12", false);
  dark = prefs.getBool("dark", false);
  lang = constrain(prefs.getInt("lang", LANG_EN), 0, NLANGS - 1);
  flip = prefs.getBool("flip", false);
  cleanIdx = constrain(prefs.getInt("clean", 1), 0, 2);
  chipPref = constrain(prefs.getInt("chip", epd::AUTO), 0, 2);
  batIdx = constrain(prefs.getInt("bat", 2), 0, 5);
  powerSave = prefs.getBool("save", true);
  lat = prefs.getFloat("lat", DEFAULT_LAT);
  lon = prefs.getFloat("lon", DEFAULT_LON);
  placeName = prefs.getString("place", DEFAULT_PLACE);
  driftPpm = prefs.getFloat("drift", 0);
  railCal = prefs.getFloat("railcal", 0);
  for (int i = 0; i < 4; i++) {
    char key[8];
    snprintf(key, sizeof key, "city%d", i + 1);
    String s = prefs.getString(key, "");
    int bar = s.indexOf('|');
    if (s.length() && bar >= 0) { cities[i].name = s.substring(0, bar); cities[i].tz = s.substring(bar + 1); }
  }
  applyTz();
}

void setup() {
  const esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  const bool fromSleep = (cause == ESP_SLEEP_WAKEUP_TIMER || cause == ESP_SLEEP_WAKEUP_EXT1) && R.magic == RTC_MAGIC;
  const uint64_t wakePins = cause == ESP_SLEEP_WAKEUP_EXT1 ? esp_sleep_get_ext1_wakeup_status() : 0;

  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);
  pinMode(PIN_USB_SENSE, INPUT);
  usb = usbPowered();
  Serial.begin(115200);
  setCpuFrequencyMhz(80);  // plenty for a clock, and WiFi still works
  for (int p : {PIN_BOOT, PIN_EXIT, PIN_MENU, PIN_DOWN, PIN_OK, PIN_UP}) pinMode(p, INPUT);  // 4.7k pull-ups on the board
  loadSettings();

  if (fromSleep) {
    style = R.style;
    afterSleep();
    epd::begin((epd::Chip)chipPref, true);
    if (wakePins) {  // a button woke it: was it let go already (a click), or is it still held?
      for (int i = 0; i < 64; i++) {
        if (!(wakePins & (1ULL << i))) continue;
        Button* b = nullptr;
        for (Button* x : BUTTONS) if (x->pin == i) b = x;
        if (!b) continue;
        if (digitalRead(i) == LOW) { b->down = true; b->t0 = b->lastRep = 0; }
        else wakeClickPin = i;
        break;
      }
      awakeUntil = millis() + 6000;
      if (!R.timeValid) awakeUntil = millis() + 180000;
    }
    needDraw = false;  // only if the minute changed or a button asks for it
  } else {
    memset(&R, 0, sizeof R);
    R.magic = RTC_MAGIC;
    R.style = (int8_t)style;
    R.lastMinDrawn = -1;
    R.noteMin = -1;
    snprintf(R.timeSrc, sizeof R.timeSrc, "NOT SET");
    const float saved = prefs.getFloat("batmah", -1);
    R.batMah = saved >= 0 ? saved : (float)batCap();  // nothing known: assume it's full
    R.batRtc = R.batSaveRtc = rtcUs();
    // a soft restart keeps the ESP32's clock running
    if (time(nullptr) > 1700000000) { R.timeValid = true; snprintf(R.timeSrc, sizeof R.timeSrc, "KEPT"); }
    if (prefs.getBytesLength("wx") == sizeof WXS) prefs.getBytes("wx", &WXS, sizeof WXS);
    else memset(&WXS, 0, sizeof WXS);
    epd::begin((epd::Chip)chipPref, false);
    bootScreen();
    checkRail(true);
    if (ssid.length()) startSync(false);
    awakeUntil = millis() + (R.timeValid ? 60000 : 180000);  // after a restart: a while awake for USB, the menu, WiFi
    needDraw = needFull = true;  // from the black boot screen: a clean picture
  }
  lastBatTick = lastUsbCheck = millis();
  if (usb || !fromSleep)
    Serial.printf("EINK-CLOCK %s READY chip=%s%s usb=%d\n", CLOCK_VERSION, epd::chipName(), epd::autoDetected() ? " (auto)" : "", usb);
}

void loop() {
  if (usb) pollSerial();
  pollButtons();
  pollSync();

  const uint32_t ms = millis();
  if (ms - lastUsbCheck > 2000) {  // plugged in or out?
    lastUsbCheck = ms;
    const bool u = usbPowered();
    if (u != usb) {
      batCount(syncing ? I_WIFI : I_AWAKE);
      usb = u;
      needDraw = true;  // the battery icon
      if (usb) Serial.printf("EINK-CLOCK %s USB\n", CLOCK_VERSION);
    }
  }
  if (ms - lastBatTick > 30000) {
    lastBatTick = ms;
    batCount(syncing ? I_WIFI : I_AWAKE);
  }
  checkRail(false);

  const uint32_t idleMs = usb || !powerSave ? 90000 : 30000;
  if (screen != SCR_CLOCK && ms - lastInput > idleMs) closeMenu();  // left open: back to the clock

  if (screen == SCR_CLOCK) {
    time_t now = time(nullptr);
    struct tm lt;
    localtime_r(&now, &lt);
    if (R.timeValid && lt.tm_min != R.lastMinDrawn) {
      R.minsSinceFull++;
      const int am = AUTO_MINS[autoIdx];
      const int dayMin = lt.tm_hour * 60 + lt.tm_min;
      if (am && R.lastMinDrawn >= 0 && dayMin % am == 0) style = (style + 1) % NSTYLES;
      needDraw = true;
    }
    static bool lastSyncing = false;
    if (!R.timeValid && syncing != lastSyncing) { lastSyncing = syncing; needDraw = true; }
  }
  if (needDraw) draw();
  maybeSleep();
  delay(10);
}
