// VOYAGE.EXE: the game's messages into Ship / MapFrame (ArduinoJson; no Arduino code, so sim/ uses it too).
#include <ArduinoJson.h>
#include <string.h>
#include "parse.h"

static void str(char* d, size_t n, JsonVariantConst v) {
  const char* s = v.is<const char*>() ? v.as<const char*>() : "";
  size_t k = 0;
  for (; s[k] && k + 1 < n; k++) d[k] = (s[k] >= 32 && s[k] < 127) ? s[k] : '?';
  d[k] = 0;
}

int parseKind(const char* s, size_t n) {
  // {"t":"s"... or {"t":"game"...: a look at the start is enough (the page writes t first)
  if (n > 8 && !strncmp(s, "{\"t\":\"s\"", 8)) return MSG_STATE;
  if (n > 11 && !strncmp(s, "{\"t\":\"game\"", 11)) return MSG_GAME;
  if (n > 10 && !strncmp(s, "{\"t\":\"say\"", 10)) return MSG_SAY;
  return MSG_OTHER;
}

int parseGameOn(const char* s, size_t n) {
  JsonDocument d;
  if (deserializeJson(d, s, n)) return -1;
  return d["on"] | 0;
}

bool parseState(const char* s, size_t n, Ship& o) {
  JsonDocument d;
  if (deserializeJson(d, s, n)) return false;
  if (strcmp(d["t"] | "", "s")) return false;
  o.x = d["x"] | 0.0; o.y = d["y"] | 0.0;
  o.hdg = d["h"] | 0; o.spd = d["v"] | 0; o.agl = d["a"] | 0; o.vs = d["vs"] | 0.0f;
  o.st = d["st"] | 0; o.ap = d["ap"] | 0; o.aw = (d["aw"] | 0) != 0;
  o.cells = d["c"] | 0; o.gas = d["g"] | 0; o.hull = d["hl"] | 0; o.chg = d["ch"] | 0; o.leaks = d["lk"] | 0; o.pwr = d["pw"] | 1;
  o.wfrom = d["w"][0] | 0; o.wkn = d["w"][1] | 0;
  str(o.wx, sizeof o.wx, d["wx"]);
  str(o.tm, sizeof o.tm, d["tm"]);
  o.lat = d["la"] | 0.0; o.lon = d["lo"] | 0.0;
  str(o.base, sizeof o.base, d["base"]);
  JsonArrayConst c = d["crs"];
  o.crs = c.size() >= 4;
  if (o.crs) { o.cx = c[0] | 0.0; o.cy = c[1] | 0.0; str(o.cname, sizeof o.cname, c[2]); o.cdist = c[3] | 0; }
  o.eta = d["eta"] | -1;
  str(o.rk, sizeof o.rk, d["rk"]);
  str(o.run, sizeof o.run, d["run"]);
  JsonObjectConst g = d["gl"];
  o.gl = !g.isNull();
  o.ntodo = 0;
  if (o.gl) {
    o.gon = g["on"] | 0; o.gheld = g["held"] | 0;
    str(o.doing, sizeof o.doing, g["d"]);
    for (JsonArrayConst t : g["td"].as<JsonArrayConst>()) {
      if (o.ntodo >= 3) break;
      Todo& td = o.todo[o.ntodo++];
      td.tag = t[0] | 0; str(td.text, sizeof td.text, t[1]); td.prog = t[2] | -1.0f;
    }
  }
  JsonArrayConst gt = d["gt"];
  o.gt = gt.size() >= 3;
  if (o.gt) { o.gtx = gt[0] | 0.0; o.gty = gt[1] | 0.0; str(o.gtname, sizeof o.gtname, gt[2]); }
  o.yd.have = false;
  JsonObjectConst Y = d["yd"].as<JsonObjectConst>();
  if (!Y.isNull()) {
    Yard& y = o.yd;
    JsonArrayConst pa = Y["pad"].as<JsonArrayConst>();
    y.have = pa.size() == 8;
    for (int i = 0; i < 8 && y.have; i++) y.pad[i] = pa[i] | 0.f;
    y.nbl = 0;
    for (JsonArrayConst q : Y["bl"].as<JsonArrayConst>()) { if (y.nbl >= 4 || q.size() != 8) break; for (int i = 0; i < 8; i++) y.bl[y.nbl][i] = q[i] | 0.f; y.nbl++; }
    y.mx = Y["mast"][0] | 0.f; y.my = Y["mast"][1] | 0.f;
    auto bot = [](JsonArrayConst a, Bot& b) { b.x = a[0] | 0.f; b.y = a[1] | 0.f; b.hdg = a[2] | 0; b.st = a[3] | 0; b.load = a[4] | 0; };
    y.nld = 0;
    for (JsonArrayConst a : Y["ld"].as<JsonArrayConst>()) { if (y.nld >= 6) break; bot(a, y.ld[y.nld++]); }
    y.hasch = Y["ch"].is<JsonArrayConst>(); if (y.hasch) bot(Y["ch"].as<JsonArrayConst>(), y.ch);
    y.hasgt = Y["gt"].is<JsonArrayConst>(); if (y.hasgt) bot(Y["gt"].as<JsonArrayConst>(), y.gt);
  }
  o.rstep = d["rs"] | -1;
  o.lp[0] = d["lp"][0] | 0; o.lp[1] = d["lp"][1] | 0; o.lp[2] = d["lp"][2] | 0;
  o.ncg = 0;
  for (JsonArrayConst c : d["cg"].as<JsonArrayConst>()) {
    if (o.ncg >= 6) break;
    Crate& k = o.cg[o.ncg++];
    str(k.code, sizeof k.code, c[0]); str(k.to, sizeof k.to, c[1]); str(k.what, sizeof k.what, c[2]);
  }
  o.npoi = 0;
  for (JsonArrayConst p : d["poi"].as<JsonArrayConst>()) {
    if (o.npoi >= NPOI) break;
    Poi& q = o.poi[o.npoi++];
    q.x = p[0] | 0.0f; q.y = p[1] | 0.0f; q.k = p[2] | 0; str(q.name, sizeof q.name, p[3]);
  }
  o.have = true;
  return true;
}

bool parseSay(const char* s, size_t n, Said& o) {
  JsonDocument d;
  if (deserializeJson(d, s, n)) return false;
  o.k = d["k"] | 0;
  str(o.who, sizeof o.who, d["who"]);
  str(o.text, sizeof o.text, d["text"]);
  str(o.tm, sizeof o.tm, d["tm"]);
  return o.text[0] != 0;
}

static uint16_t u16(const uint8_t* p) { return (uint16_t)(p[0] | p[1] << 8); }

bool parseMapHead(const uint8_t* d, size_t n, MapFrame& o) {
  if (n < 32 || memcmp(d, "LVM1", 4)) return false;
  int w = u16(d + 4), h = u16(d + 6);
  if (w < 8 || h < 8 || w > 400 || h > 300 || (w & 7) || n < 32 + (size_t)w * h / 8) return false;
  o.w = w; o.h = h; o.seq = u16(d + 8); o.zoom = u16(d + 10) & 0xff; o.kind = (u16(d + 10) >> 8) & 3;
  memcpy(&o.cx, d + 12, 8); memcpy(&o.cy, d + 20, 8); memcpy(&o.mpp, d + 28, 4);   // (little-endian, as the ESP32)
  if (!(o.mpp > 0.1f && o.mpp < 10000)) return false;
  return true;
}
