// What the buddy shows. No Arduino in here (tools/mini draws the same screens for the flasher page). BIT, the little
// screen on legs, is made for this program.
#pragma once
#include <stdio.h>
#include "MiniCanvas.h"
enum { BG, CARD, LINE, DIM, INK, HI, WARN, OK_, SKY };
static const uint8_t BUDDY_RGB[][3] = {{4, 14, 17}, {11, 40, 47}, {31, 84, 86}, {93, 156, 151}, {111, 224, 208}, {228, 255, 250}, {255, 154, 77}, {130, 226, 120}, {7, 24, 30}};
#define BAR_H 26
#define ASK_Y 262
struct BuddyState {
  bool linked = false, live = false, menu = false, sure = false;
  uint32_t pin = 0; bool showPin = false;
  int total = 0, running = 0, waiting = 0; long today = 0;
  char msg[96] = "", entry[3][64] = {"", "", ""}, name[16] = "";
  char ask[80] = "", tool[40] = "", hint[400] = "";    // ask = the id to answer
  int sent = 0;                                        // 1 allowed, 2 denied: waiting for Claude
  int press = 0;                                       // the button under the finger: 1 DENY, 2 ALLOW
  uint32_t happyTill = 0;
  int light = 80, pct = -1; const char* self = "Claude-0000"; const char* radio = "bluetooth: on air";
};
static void buddyBar(MiniCanvas& c, const char* name, const char* right, uint8_t col) {
  c.rect(0, 0, MW, BAR_H, CARD); c.rect(0, BAR_H - 1, MW, 1, LINE);
  for (int i = 0; i < 3; i++) c.rect(14, 8 + i * 5, 12, 2, INK);
  c.text(32, 3, name, HI); c.right(MW - 14, 3, right, col);
}
enum Mood { SLEEP, IDLE, WORK, ASK, HAPPY };
static void drawBit(MiniCanvas& c, int cx, int top, Mood m, uint32_t t) {
  int bob = m == WORK ? (int)(t / 120 % 2) : m == HAPPY ? -(int)(t / 90 % 4 < 2 ? 6 : 0) : m == SLEEP ? 3 : (int)(t / 700 % 2);
  int x = cx - 40, y = top + 14 + bob; uint8_t body = m == ASK ? WARN : INK;
  c.rect(cx - 1, y - 12, 3, 12, LINE); c.disc(cx, y - 13, 3, m == ASK && t / 250 % 2 ? HI : body);            // antenna
  int foot = m == WORK ? (int)(t / 120 % 2) * 3 : 0;
  c.rect(cx - 24, y + 62, 6, 12 - bob - foot, LINE); c.rect(cx + 18, y + 62, 6, 9 - bob + foot, LINE);        // legs
  c.rect(cx - 28, y + 74 - bob - foot, 12, 4, body); c.rect(cx + 16, y + 71 - bob + foot, 12, 4, body);
  c.rect(x + 2, y, 76, 62, body); c.rect(x, y + 2, 80, 58, body); c.rect(x + 6, y + 7, 68, 46, SKY);           // the screen
  c.rect(x + 60, y + 55, 10, 3, BG); c.rect(x + 10, y + 55, 4, 3, m == SLEEP ? BG : HI);
  int ey = y + 20; uint8_t e = HI;
  if (m == SLEEP) {
    c.rect(cx - 20, ey + 9, 13, 3, DIM); c.rect(cx + 7, ey + 9, 13, 3, DIM);
    int k = t / 800 % 3; for (int i = 0; i <= k; i++) c.text(x + 80 + i * 9, y - 4 - i * 12, "z", DIM);
  } else if (m == HAPPY) {
    for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 7; i++) { c.rect(cx + s * 14 - 7 + i, ey + 10 - i, 3, 3, e); c.rect(cx + s * 14 + 5 - i, ey + 10 - i, 3, 3, e); }
    c.rect(cx - 7, ey + 20, 14, 3, e); c.rect(cx - 9, ey + 17, 3, 3, e); c.rect(cx + 6, ey + 17, 3, 3, e);
  } else {
    bool blink = m != ASK && t % 3400 < 130; int look = m == WORK ? (int)(t / 200 % 5) - 2 : m == IDLE ? (t / 1900 % 4 == 1 ? -4 : t / 1900 % 4 == 3 ? 4 : 0) : 0;
    int h = blink ? 3 : m == ASK ? 18 : 14;
    c.rect(cx - 19 + look, ey + (14 - h) / 2, 9, h, e); c.rect(cx + 10 + look, ey + (14 - h) / 2, 9, h, e);
    if (m == WORK) { int k = t / 160 % 6; for (int i = 0; i < k; i++) c.rect(cx - 20 + i * 7, ey + 23, 4, 3, OK_); }  // typing
    else if (m == ASK) { c.disc(cx, ey + 23, 4, e); c.disc(cx, ey + 23, 2, SKY); }
    else c.rect(cx - 5, ey + 22, 10, 3, e);
  }
}
static void drawBuddy(MiniCanvas& c, const BuddyState& s, uint32_t t) {
  char b[40]; c.clear(BG);
  if (s.pct >= 0) {
    buddyBar(c, "WIFI", "", INK); c.mid(86, 110, "INSTALLING", HI); snprintf(b, sizeof b, "%d%%", s.pct); c.mid(86, 136, b, INK, 2);
    c.frame(16, 188, 140, 18, LINE); c.rect(19, 191, 134 * s.pct / 100, 12, INK); c.mid(86, 220, "keep it plugged in", DIM); return;
  }
  if (s.showPin) {
    buddyBar(c, "BUDDY", "PAIR", WARN); drawBit(c, 86, 40, ASK, t);
    c.mid(86, 152, "TYPE THIS ON", DIM); c.mid(86, 170, "YOUR COMPUTER", DIM);
    snprintf(b, sizeof b, "%03lu %03lu", (unsigned long)(s.pin / 1000), (unsigned long)(s.pin % 1000)); c.rect(12, 200, 148, 56, CARD); c.frame(12, 200, 148, 56, INK); c.mid(86, 208, b, HI, 2); return;
  }
  if (s.menu) {
    buddyBar(c, "SETTINGS", "X", INK);
    const char* k[4] = {"LIGHT", "TURN SCREEN", s.sure ? "TAP AGAIN" : "FORGET PC", "BACK"};
    for (int i = 0; i < 4; i++) {
      int y = 40 + i * 60; bool w = i == 2 && s.sure;
      c.rect(6, y, 160, 50, w ? WARN : CARD); c.frame(6, y, 160, 50, LINE, 1); c.text(14, y + 15, k[i], w ? BG : HI);
      if (i == 0) { snprintf(b, sizeof b, "%d%%", s.light); c.right(158, y + 15, b, INK); }
    }
    return;
  }
  if (!s.linked || !s.live) {
    buddyBar(c, "BUDDY", s.linked ? "..." : "PAIR", WARN); drawBit(c, 80, 44, SLEEP, t);
    c.mid(86, 158, "In Claude on your", DIM); c.mid(86, 176, "computer: Developer", DIM); c.mid(86, 194, "> Hardware Buddy", DIM); c.mid(86, 212, "> Connect, and pick", DIM);
    c.rect(20, 242, 132, 36, CARD); c.frame(20, 242, 132, 36, INK); c.mid(86, 250, s.self, HI); c.mid(86, 290, s.radio, DIM); return;
  }
  if (s.ask[0] && !s.sent) {                 // Claude wants to do something
    buddyBar(c, "ALLOW THIS?", "", WARN);
    c.text(10, 32, s.tool, WARN); c.rect(4, 54, 164, 200, CARD);
    c.wrap(10, 58, 19, 10, s.hint[0] ? s.hint : "(no details given)", HI, 19);
    for (int i = 0; i < 2; i++) { bool p = s.press == i + 1; int x = i ? 88 : 2; uint8_t k = i ? OK_ : WARN; c.rect(x, ASK_Y, 82, 54, p ? k : CARD); c.frame(x, ASK_Y, 82, 54, k); c.mid(x + 41, ASK_Y + 17, i ? "ALLOW" : "DENY", p ? BG : k); }
    return;
  }
  bool happy = t < s.happyTill;
  Mood m = happy ? HAPPY : s.waiting ? ASK : s.running ? WORK : IDLE;
  buddyBar(c, "BUDDY", "ON", INK); drawBit(c, 86, 34, m, t);
  const char* h = s.sent == 1 ? "ALLOWED" : s.sent == 2 ? "DENIED" : s.waiting ? "NEEDS YOU" : s.running ? "WORKING" : s.total ? "READY" : "NOTHING OPEN";
  c.mid(86, 128, h, s.waiting && !s.sent ? WARN : HI);
  snprintf(b, sizeof b, "%d busy  %d waiting", s.running, s.waiting); c.mid(86, 146, b, DIM);
  c.rect(8, 170, 156, 1, LINE); c.wrap(10, 174, 19, 2, s.msg, INK);
  c.rect(8, 214, 156, 1, LINE);
  for (int i = 0; i < 3; i++) c.wrap(10, 218 + i * 18, 19, 1, s.entry[i], i ? DIM : HI);
  c.rect(0, 280, MW, 40, CARD); c.rect(0, 280, MW, 1, LINE);
  if (s.today >= 1000000) snprintf(b, sizeof b, "%ld.%ldM", s.today / 1000000, s.today / 100000 % 10); else if (s.today >= 1000) snprintf(b, sizeof b, "%ldK", s.today / 1000); else snprintf(b, sizeof b, "%ld", s.today);
  c.text(16, 288, "TODAY", DIM); c.right(156, 288, b, INK);
}
