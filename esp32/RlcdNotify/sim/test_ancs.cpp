// Tests NOTIFY.EXE's ANCS messages (ancsproto.cpp) and its notification list (inbox.cpp) on a PC.
//   g++ -O1 -Wall -std=c++17 -o /tmp/test_ancs sim/test_ancs.cpp ancsproto.cpp inbox.cpp && /tmp/test_ancs
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>
#include "../ancsproto.h"
#include "../inbox.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static void tuple(std::vector<uint8_t>& v, uint8_t id, const std::string& s) {
  v.push_back(id);
  v.push_back(s.size() & 0xFF);
  v.push_back(s.size() >> 8);
  v.insert(v.end(), s.begin(), s.end());
}

static std::vector<uint8_t> noteAnswer(uint32_t uid, const std::string& msg, bool shuffled = false) {
  std::vector<uint8_t> v = {0, (uint8_t)uid, (uint8_t)(uid >> 8), (uint8_t)(uid >> 16), (uint8_t)(uid >> 24)};
  if (shuffled) tuple(v, 3, msg);
  tuple(v, 0, "net.whatsapp.WhatsApp");
  tuple(v, 1, "Anna de Vries");
  tuple(v, 2, "");
  if (!shuffled) tuple(v, 3, msg);
  tuple(v, 5, "20261210T143000");
  tuple(v, 6, "");
  tuple(v, 7, "Clear");
  return v;
}

// feed an answer in pieces of `mtu` bytes, as the Data Source would
static int feed(const std::vector<uint8_t>& v, size_t mtu, uint8_t expect, ancsp::Answer& a, int& pieces) {
  uint8_t buf[1400];
  size_t len = 0;
  pieces = 0;
  for (size_t i = 0; i < v.size(); i += mtu) {
    size_t n = std::min(mtu, v.size() - i);
    memcpy(buf + len, v.data() + i, n);
    len += n;
    pieces++;
    int r = ancsp::parse(buf, len, expect, a);
    if (r != 0) return (i + n == v.size()) ? r : 100 + r;  // finished early = wrong
  }
  return 0;
}

int main() {
  // requests
  uint8_t b[80];
  size_t n = ancsp::askNote(b, 0x01020304);
  CHECK(n == 18);
  CHECK(b[0] == 0 && b[1] == 4 && b[2] == 3 && b[3] == 2 && b[4] == 1);
  CHECK(b[5] == 0 && b[6] == 1 && b[7] == 96 && b[8] == 0 && b[9] == 2 && b[12] == 3 && b[13] == (400 & 0xFF) && b[14] == 1);
  CHECK(b[15] == 5 && b[16] == 6 && b[17] == 7);
  n = ancsp::askApp(b, sizeof b, "com.apple.MobileSMS");
  CHECK(n == 1 + 19 + 1 + 1 && b[0] == 1 && b[20] == 0 && b[21] == 0);
  n = ancsp::action(b, 7, false);
  CHECK(n == 6 && b[0] == 2 && b[1] == 7 && b[5] == 1);

  // answers in pieces, small and large packets
  std::string msg = "Zullen we om 8 uur afspreken bij het caf\xC3\xA9? \xF0\x9F\x98\x8A";
  for (size_t mtu : {20u, 64u, 182u, 244u, 1000u}) {
    ancsp::Answer a;
    int pieces;
    int r = feed(noteAnswer(0xAABBCCDD, msg), mtu, ancsp::CMD_NOTE, a, pieces);
    CHECK(r == 1);
    CHECK(a.uid == 0xAABBCCDD);
    CHECK(!strcmp(a.f[ancsp::F_APP], "net.whatsapp.WhatsApp"));
    CHECK(!strcmp(a.f[ancsp::F_TITLE], "Anna de Vries"));
    CHECK(!strcmp(a.f[ancsp::F_MSG], msg.c_str()));
    CHECK(!strcmp(a.f[ancsp::F_DATE], "20261210T143000"));
    CHECK(!strcmp(a.f[ancsp::F_NEG], "Clear") && a.f[ancsp::F_SUB][0] == 0);
    printf("mtu %4zu: %d pieces, ok\n", mtu, pieces);
  }
  {  // another order
    ancsp::Answer a;
    int pieces;
    CHECK(feed(noteAnswer(5, "hi", true), 20, ancsp::CMD_NOTE, a, pieces) == 1 && !strcmp(a.f[ancsp::F_MSG], "hi"));
  }
  {  // a long message is cut without breaking a character
    std::string longMsg;
    for (int i = 0; i < 300; i++) longMsg += "\xC3\xA9";  // 600 bytes of é
    ancsp::Answer a;
    int pieces;
    CHECK(feed(noteAnswer(9, longMsg), 182, ancsp::CMD_NOTE, a, pieces) == 1);
    size_t L = strlen(a.f[ancsp::F_MSG]);
    CHECK(L <= 403 && L % 2 == 0);
  }
  {  // an app name
    std::vector<uint8_t> v = {1};
    std::string id = "com.apple.MobileSMS";
    v.insert(v.end(), id.begin(), id.end());
    v.push_back(0);
    tuple(v, 0, "Messages");
    ancsp::Answer a;
    int pieces;
    CHECK(feed(v, 20, ancsp::CMD_APP, a, pieces) == 1 && !strcmp(a.app, "com.apple.MobileSMS") && !strcmp(a.name, "Messages"));
  }
  {  // not what we asked for
    ancsp::Answer a;
    uint8_t x[] = {1, 'a', 0};
    CHECK(ancsp::parse(x, 3, ancsp::CMD_NOTE, a) == -1);
    uint8_t y[] = {0, 1, 2, 3, 4, 9, 0, 0};
    CHECK(ancsp::parse(y, sizeof y, ancsp::CMD_NOTE, a) == -1);
  }
  {  // a short answer, taken when nothing more comes
    std::vector<uint8_t> v = {0, 1, 0, 0, 0};
    tuple(v, 0, "x.y");
    tuple(v, 1, "Title");
    ancsp::Answer a;
    CHECK(ancsp::parse(v.data(), v.size(), ancsp::CMD_NOTE, a) == 0);
    CHECK(ancsp::parse(v.data(), v.size(), ancsp::CMD_NOTE, a, true) == 1 && !strcmp(a.f[ancsp::F_TITLE], "Title") && !a.f[ancsp::F_MSG][0]);
  }
  {  // events
    uint8_t e[8] = {0, NF_PREEXISTING | NF_NEGATIVE, CAT_SOCIAL, 1, 0x10, 0x20, 0, 0};
    ancsp::Event ev;
    CHECK(ancsp::event(e, 8, ev) && ev.id == 0 && ev.cat == CAT_SOCIAL && ev.uid == 0x2010 && (ev.flags & NF_PREEXISTING));
    CHECK(!ancsp::event(e, 7, ev));
  }

  // the list
  inbox::begin();
  inbox::added(1, CAT_SOCIAL, NF_PREEXISTING);
  inbox::added(2, CAT_EMAIL, 0);
  CHECK(inbox::count() == 0);  // no text yet
  CHECK(!inbox::filled(1, "a.b.Old", "old", "", "an old one", "20261209T100000", "", "Clear"));
  CHECK(inbox::filled(2, "com.apple.mobilemail", "new", "", "a new one", "20261210T100000", "", "Clear"));
  CHECK(inbox::count() == 2 && inbox::freshCount() == 1);
  inbox::Event ev;
  CHECK(inbox::takeEvent(ev) && ev.type == 1 && ev.uid == 2 && !inbox::takeEvent(ev));
  CHECK(inbox::uidAt(0) == 2 && inbox::uidAt(1) == 1);  // newest first
  Note nt;
  CHECK(inbox::get(2, nt) && !strcmp(nt.appName, "Mail"));
  CHECK(inbox::get(1, nt) && !strcmp(nt.appName, "Old"));
  inbox::appName("a.b.Old", "Old App");
  CHECK(inbox::get(1, nt) && !strcmp(nt.appName, "Old App"));
  CHECK(!inbox::filled(2, "com.apple.mobilemail", "new", "", "changed", "20261210T100000", "", "Clear"));  // modified: no pop-up
  inbox::seen(2);
  CHECK(inbox::freshCount() == 0);
  inbox::removed(1);
  CHECK(inbox::count() == 1 && inbox::takeEvent(ev) && ev.type == 2 && ev.uid == 1);
  inbox::added(3, CAT_CALL, NF_POSITIVE | NF_NEGATIVE);
  inbox::filled(3, "com.apple.mobilephone", "Papa", "", "Incoming Call", "20261210T110000", "Answer", "Decline");
  CHECK(inbox::ringing() == 3);
  inbox::removed(3);
  CHECK(inbox::ringing() == 0);
  // more than fit: the oldest go
  inbox::clear();
  for (uint32_t u = 100; u < 100 + inbox::CAP + 15; u++) {
    char date[20];
    snprintf(date, sizeof date, "20261210T%02u%02u00", 8 + (u - 100) / 60, (u - 100) % 60);
    inbox::added(u, CAT_NEWS, 0);
    inbox::filled(u, "x.News", "n", "", "m", date, "", "");
  }
  CHECK(inbox::count() == inbox::CAP);
  CHECK(!inbox::has(100) && inbox::has(100 + inbox::CAP + 14) && inbox::uidAt(0) == 100 + inbox::CAP + 14);
  Note rows[5];
  CHECK(inbox::list(rows, 5, 2) == 5 && rows[0].uid == 100 + inbox::CAP + 12);

  printf(fails ? "%d FAILED\n" : "all good\n", fails);
  return fails ? 1 : 0;
}
