// device.h: the MUSIC MATRIX's own settings (saved on the board, "mmatrix") and the USB settings link.
// The settings page is on error.blue/c3/flash (MUSIC MATRIX SETTINGS): Chrome talks to the board over the USB cable
// (Web Serial). One line per request, "@@<id> /path?k=v", one JSON line back (matrix_kit.h: reqHas / webJson).
//   /hi    is it a MUSIC MATRIX, which version
//   /ms /mc /mt /mset /mf   the MUSIC STUDIO (music.h): state, the iPhone's buttons, the tempo, the settings, the LEDs
//   /ds /dset /dcmd         DEVICE: rotate, panel wiring, brightness and power, when nothing plays, default tempo,
//                           Bluetooth name and forget, OLED, standby, restart
#pragma once

#define FW_VERSION "1.2"

struct DevSet {
  uint8_t rot;        // 0-3: the picture turned 90 degrees that many times (BOOT click)
  uint8_t orient;     // 0-7: how the panel is wired (bits: 1 mirrored left-right, 2 upside down, 4 turned)
  uint8_t bright;     // 10-255: the LEDs' top brightness
  uint16_t maxMa;     // 300-1500: power limit for the panel (mA at 5 V)
  uint8_t idle;       // when nothing plays: 0 slow 3D shapes, 1 dimmed, 2 off
  uint8_t idleMin;    // 1-60: minutes without music before dimmed / off
  uint8_t oled;       // 0 off, 1 on
  uint8_t oledFlip;   // 1: the OLED upside down
  uint8_t bpm;        // 60-200: the tempo when the song's own isn't known
};
DevSet dev = {0, 1, 102, 500, 0, 10, 1, 0, 120};
uint16_t xyMap[H][W];                 // picture (x, y) -> LED number in the chain
uint32_t cornersUntil = 0;            // the corner test picture is shown until then
bool standby = false;                 // LEDs off (hold BOOT 3 s, or the page)
bool restartSoon = false;
uint32_t restartAt = 0;
char diagLine[160] = "";

void rebuildMap() {
  for (int y0 = 0; y0 < H; y0++)
    for (int x0 = 0; x0 < W; x0++) {
      int x = x0, y = y0;
      for (uint8_t r = 0; r < (dev.rot & 3); r++) { int t = x; x = W - 1 - y; y = t; }   // a quarter turn clockwise
      if (dev.orient & 4) { int s = x; x = y; y = s; }
      if (dev.orient & 1) x = W - 1 - x;
      if (dev.orient & 2) y = H - 1 - y;
      if (y & 1) x = W - 1 - x;                                                       // serpentine rows
      xyMap[y0][x0] = (uint16_t)(y * W + x);
    }
}

void devLoad() {
  Preferences p;
  uint8_t o = 1;
  if (p.begin("campfire", true)) { o = p.getUChar("orient", o); p.end(); }       // what the campfire had
  if (p.begin("c3music", true)) { o = p.getUChar("orient", o); p.end(); }
  dev.orient = o;
  if (p.begin("mmatrix", true)) {
    dev.rot = p.getUChar("rot", dev.rot) & 3;
    dev.orient = p.getUChar("orient", dev.orient) & 7;
    dev.bright = constrain(p.getUChar("bright", dev.bright), 10, 255);
    dev.maxMa = constrain(p.getUShort("maxma", dev.maxMa), 300, 1500);
    dev.idle = min<uint8_t>(p.getUChar("idle", dev.idle), 2);
    dev.idleMin = constrain(p.getUChar("idlemin", dev.idleMin), 1, 60);
    dev.oled = p.getUChar("oled", dev.oled) ? 1 : 0;
    dev.oledFlip = p.getUChar("oflip", dev.oledFlip) ? 1 : 0;
    dev.bpm = constrain(p.getUChar("bpm", dev.bpm), 60, 200);
    p.getString("btname", btName, sizeof(btName));
    if (!btName[0]) strcpy(btName, "MUSIC MATRIX");
    p.end();
  }
  bpmDef = dev.bpm;
  rebuildMap();
}

void devSave() {
  Preferences p;
  p.begin("mmatrix", false);
  p.putUChar("rot", dev.rot); p.putUChar("orient", dev.orient); p.putUChar("bright", dev.bright);
  p.putUShort("maxma", dev.maxMa); p.putUChar("idle", dev.idle); p.putUChar("idlemin", dev.idleMin);
  p.putUChar("oled", dev.oled); p.putUChar("oflip", dev.oledFlip); p.putUChar("bpm", dev.bpm);
  p.end();
}

void devRotate() { dev.rot = (dev.rot + 1) & 3; rebuildMap(); devSave(); }

String jsonStr(const char *s) {
  String o = "\"";
  for (const char *c = s; *c; c++) {
    if (*c == '"' || *c == '\\') { o += '\\'; o += *c; }
    else if ((uint8_t)*c < 0x20) o += ' ';
    else o += *c;
  }
  return o + "\"";
}

void webHello() { webJson("{\"mm\":1,\"fw\":\"" FW_VERSION "\"}"); }

// /ds: the DEVICE settings and how it's doing
void webDevState() {
  char title[64];
  musLockTake();
  strlcpy(title, mus.title, sizeof(title));
  uint8_t link = mus.link, st = mus.state;
  musLockGive();
  String j = "{";
  j += "\"rot\":" + String(dev.rot) + ",\"orient\":" + String(dev.orient) + ",\"bright\":" + String(dev.bright);
  j += ",\"maxma\":" + String(dev.maxMa) + ",\"idle\":" + String(dev.idle) + ",\"idlemin\":" + String(dev.idleMin);
  j += ",\"oled\":" + String(dev.oled) + ",\"oflip\":" + String(dev.oledFlip) + ",\"bpm\":" + String(dev.bpm);
  j += ",\"corners\":" + String((int32_t)(cornersUntil - millis()) > 0 ? 1 : 0) + ",\"standby\":" + String(standby ? 1 : 0);
  j += ",\"addr\":" + jsonStr(btAddr) + ",\"bt\":" + jsonStr(btName) + ",\"link\":" + String(link) + ",\"playing\":" + String(st == 1 ? 1 : 0);
  j += ",\"title\":" + jsonStr(title);
  j += ",\"fw\":\"" FW_VERSION "\",\"up\":" + String(millis() / 1000) + ",\"heap\":" + String(ESP.getFreeHeap());
  j += ",\"diag\":" + jsonStr(diagLine) + "}";
  webJson(j);
}

void devApply() {
  rebuildMap();
  bpmDef = dev.bpm;
  FastLED.setMaxPowerInVoltsAndMilliamps(5, dev.maxMa);
  oled.setPowerSave(dev.oled ? 0 : 1);
  oled.setDisplayRotation(dev.oledFlip ? U8G2_R2 : U8G2_R0);
}

// /dset?rot=&orient=&bright=&maxma=&idle=&idlemin=&oled=&oflip=&bpm=&corners=0|1&standby=0|1&btname=
void webDevSet() {
  if (reqHas("rot")) dev.rot = (uint8_t)argInt("rot", 0, 3, dev.rot);
  if (reqHas("orient")) { dev.orient = (uint8_t)argInt("orient", 0, 7, dev.orient); cornersUntil = millis() + 20000; }
  if (reqHas("bright")) dev.bright = (uint8_t)argInt("bright", 10, 255, dev.bright);
  if (reqHas("maxma")) dev.maxMa = (uint16_t)argInt("maxma", 300, 1500, dev.maxMa);
  if (reqHas("idle")) dev.idle = (uint8_t)argInt("idle", 0, 2, dev.idle);
  if (reqHas("idlemin")) dev.idleMin = (uint8_t)argInt("idlemin", 1, 60, dev.idleMin);
  if (reqHas("oled")) dev.oled = argInt("oled", 0, 1, dev.oled);
  if (reqHas("oflip")) dev.oledFlip = argInt("oflip", 0, 1, dev.oledFlip);
  if (reqHas("bpm")) dev.bpm = (uint8_t)argInt("bpm", 60, 200, dev.bpm);
  if (reqHas("corners")) cornersUntil = argInt("corners", 0, 1, 0) ? millis() + 20000 : 0;
  if (reqHas("standby")) standby = argInt("standby", 0, 1, 0);
  if (reqHas("btname")) {
    String n = reqArg("btname");
    n.trim();
    if (n.length() > 0 && n.length() < sizeof(btName)) {
      Preferences p; p.begin("mmatrix", false); p.putString("btname", n); p.end();
      restartSoon = true; restartAt = millis() + 1500;               // Bluetooth takes the name when it starts
    }
  }
  devApply();
  devSave();
  webDevState();
}

// /dcmd?c=rotate|restart|forget
void webDevCmd() {
  String c = reqArg("c");
  if (c == "rotate") devRotate();
  else if (c == "restart") { restartSoon = true; restartAt = millis() + 800; }
  else if (c == "forget") { NimBLEDevice::deleteAllBonds(); restartSoon = true; restartAt = millis() + 800; }
  webDevState();
}

// ---------------------------------------------------------------- the USB link
struct Route { const char *path; void (*fn)(); };
const Route ROUTES[] = {
  {"/hi", webHello}, {"/ms", webMusicState}, {"/mc", webMusicCmd}, {"/mt", webMusicTempo}, {"/mset", webMusicSet},
  {"/mf", webMusicFrame}, {"/ds", webDevState}, {"/dset", webDevSet}, {"/dcmd", webDevCmd},
};

static int hexv(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
static String urlDec(const char *s, size_t n) {
  String o;
  for (size_t i = 0; i < n; i++) {
    if (s[i] == '+') o += ' ';
    else if (s[i] == '%' && i + 2 < n && hexv(s[i + 1]) >= 0 && hexv(s[i + 2]) >= 0) { o += (char)(hexv(s[i + 1]) * 16 + hexv(s[i + 2])); i += 2; }
    else o += s[i];
  }
  return o;
}

void usbLine(char *line) {
  if (line[0] != '@' || line[1] != '@') return;
  char *p = line + 2;
  reqId = strtoul(p, &p, 10);
  while (*p == ' ') p++;
  char *q = strchr(p, '?');
  if (q) *q++ = 0;
  req.n = 0;
  while (q && *q && req.n < REQ_MAX) {
    char *amp = strchr(q, '&');
    size_t len = amp ? (size_t)(amp - q) : strlen(q);
    char *eq = (char *)memchr(q, '=', len);
    req.k[req.n] = eq ? urlDec(q, eq - q) : urlDec(q, len);
    req.v[req.n] = eq ? urlDec(eq + 1, len - (eq + 1 - q)) : String();
    req.n++;
    q = amp ? amp + 1 : nullptr;
  }
  reqAt = millis();
  for (const Route &r : ROUTES)
    if (!strcmp(p, r.path)) { r.fn(); return; }
  webJson("{\"err\":\"unknown\"}");
}

void usbPoll() {
  static char buf[512];
  static size_t len = 0;
  int budget = 1024;
  while (Serial.available() > 0 && budget-- > 0) {
    int c = Serial.read();
    if (c == '\n') { buf[len] = 0; usbLine(buf); len = 0; }
    else if (c != '\r' && len < sizeof(buf) - 1) buf[len++] = (char)c;
  }
}

bool usbLinked() { return reqAt && millis() - reqAt < 4000; }
