// Draws NOTIFY.EXE's screens on a PC with made-up notifications: out/sNN_FFF.pbm frames -> out/sNN.gif per screen,
// out/preview.gif (for error.blue/rlcd), out/sheet.png and out/extras.png (build.sh).
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../battery.h"
#include "../font.h"
#include "../gfx.h"
#include "../inbox.h"
#include "../views.h"

static void savePbm(const char* path) {
  FILE* f = fopen(path, "wb");
  fprintf(f, "P4\n%d %d\n", gfx::W, gfx::H);
  fwrite(gfx::fb, 1, sizeof gfx::fb, f);
  fclose(f);
}

static int64_t daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (int64_t)era * 146097 + (int64_t)doe - 719468;
}

static Status status(float t) {
  Status s;
  s.link = 3;
  s.bonded = true;
  s.phone = "iPhone";
  s.phoneBat = 82;
  s.timeOk = true;
  s.year = 2026; s.mon = 12; s.mday = 10; s.wday = 4;
  int sec = 14 * 3600 + 32 * 60 + (int)t;
  s.hh = sec / 3600; s.mm = sec / 60 % 60; s.ss = sec % 60;
  s.nowLocal = daysFromCivil(2026, 12, 10) * 86400 + sec;
  s.fresh = inbox::freshCount();
  s.total = inbox::count();
  s.addr = "F6:3A:9C:41:E2:07";
  return s;
}

static void frames(int id, int n, float fps, void (*draw)(float t)) {
  char path[64];
  for (int i = 0; i < n; i++) {
    draw(i / fps);
    snprintf(path, sizeof path, "out/s%02d_%03d.pbm", id, i);
    savePbm(path);
  }
}

static uint32_t uMsg, uMail, uLong, uCall;
static Note rows[5];

static void dHome(float t) {
  Status s = status(t);
  Note n;
  inbox::get(inbox::uidAt(0), n);
  viewHome(s, &n, t);
}
static void dList(float t) {
  Status s = status(t);
  int sel = (int)(t / 0.6f) % 5;
  int k = inbox::list(rows, 5, 0);
  viewList(s, rows, k, 0, sel, inbox::count(), t);
}
static void dPopup(float t) {
  Status s = status(t);
  Note n;
  inbox::get(uMsg, n);
  viewDetail(s, n, 0, 1.0f - t / 3.0f, 0, inbox::count(), t);
}
static void dLong(float t) {
  Status s = status(t);
  Note n;
  inbox::get(uLong, n);
  viewDetail(s, n, t < 1.0f ? 0 : 1, -1, 2, inbox::count(), t);
}
static void dCall(float t) {
  Status s = status(t);
  Note n;
  inbox::get(uCall, n);
  viewCall(s, n, t);
}
static void dPair(float t) {
  Status s = status(t);
  s.link = t < 1.5f ? 0 : 1;
  s.bonded = false;
  s.timeOk = true;
  viewPair(s, t);
}
static void dToast(float t) {
  dList(0);
  viewToast("Cleared on the phone");
  (void)t;
}

int main() {
  battery::begin(4);
  battery::simSet(3.95f, false);
  battery::update();
  inbox::begin();
  inbox::fake(CAT_SCHEDULE, "Calendar", "Dentist", "Tomorrow 09:30", "Tandartspraktijk Centrum, Kerkstraat 12", "20261210T081500", false);
  inbox::fake(CAT_NEWS, "NOS", "Storm on the coast tonight", "", "Code orange for Zeeland and Zuid-Holland from 22:00: gusts up to 110 km/h.", "20261210T112000", false);
  uMail = inbox::fake(CAT_EMAIL, "Mail", "Bol.com", "Je pakket is onderweg", "Goed nieuws! Je bestelling wordt vandaag tussen 17:00 en 19:00 bezorgd.", "20261210T125800");
  uLong = inbox::fake(CAT_SOCIAL, "Messages", "Mama", "",
                      "Hoi schat! Zondag komen opa en oma ook eten, om half zes. Neem jij het toetje mee? Tiramisu "
                      "was vorige keer een groot succes \xF0\x9F\x98\x8B Oh en papa vraagt of je de ladder nog hebt, hij wil "
                      "de dakgoot schoonmaken voor de storm. Bel je straks even? Liefs \xE2\x9D\xA4\xEF\xB8\x8F",
                      "20261210T140500");
  uMsg = inbox::fake(CAT_SOCIAL, "WhatsApp", "Anna de Vries", "",
                     "Zullen we om 8 uur afspreken bij het caf\xC3\xA9? Ik heb een tafel gereserveerd "
                     "\xF0\x9F\x98\x8A\xF0\x9F\x91\x8D",
                     "20261210T143000");
  frames(0, 40, 10, dHome);
  frames(1, 30, 10, dList);
  frames(2, 30, 10, dPopup);
  frames(3, 20, 10, dLong);
  uCall = inbox::fake(CAT_CALL, "Phone", "Papa", "mobiel", "Incoming Call", "20261210T143200");
  frames(4, 28, 10, dCall);
  frames(5, 30, 10, dPair);
  frames(6, 1, 10, dToast);
  // extras: no notifications; phone away; notifications not shared; 12-hour clock; a missed call
  inbox::clear();
  {
    Status s = status(0);
    s.total = s.fresh = 0;
    viewHome(s, nullptr, 0);
    savePbm("out/x00_000.pbm");
    s.link = 0;
    viewHome(s, nullptr, 0);
    savePbm("out/x01_000.pbm");
    s.link = 2;
    viewPair(s, 0);
    savePbm("out/x02_000.pbm");
    s.link = 3;
    s.h12 = true;
    uint32_t u = inbox::fake(CAT_MISSED, "Phone", "Missed call", "", "Papa \xE2\x80\x94 mobiel", "20261210T143300");
    Note n;
    inbox::get(u, n);
    s.fresh = 1;
    s.total = 1;
    s.mute = true;
    viewHome(s, &n, 0);
    savePbm("out/x03_000.pbm");
  }
  printf("ok\n");
  return 0;
}
