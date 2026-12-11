#include "ancsproto.h"
#include <string.h>

namespace ancsp {

enum { AT_APP = 0, AT_TITLE = 1, AT_SUB = 2, AT_MSG = 3, AT_DATE = 5, AT_POS = 6, AT_NEG = 7 };
static const uint8_t ASK[F_COUNT] = {AT_APP, AT_TITLE, AT_SUB, AT_MSG, AT_DATE, AT_POS, AT_NEG};
static const uint16_t MAXLEN[F_COUNT] = {0, 96, 96, 400, 0, 0, 0};  // (only title, subtitle and message take a length)

static void put32(uint8_t* b, uint32_t v) { b[0] = v; b[1] = v >> 8; b[2] = v >> 16; b[3] = v >> 24; }
static uint32_t get32(const uint8_t* b) { return b[0] | (b[1] << 8) | (b[2] << 16) | ((uint32_t)b[3] << 24); }

static void str(char* out, size_t cap, const uint8_t* v, size_t n) {
  if (n >= cap) {  // too long: cut, not in the middle of a UTF-8 character
    n = cap - 1;
    while (n > 0 && (v[n] & 0xC0) == 0x80) n--;
  }
  memcpy(out, v, n);
  out[n] = 0;
}

size_t askNote(uint8_t* b, uint32_t uid) {
  size_t n = 0;
  b[n++] = CMD_NOTE;
  put32(b + n, uid);
  n += 4;
  for (int i = 0; i < F_COUNT; i++) {
    b[n++] = ASK[i];
    if (MAXLEN[i]) { b[n++] = MAXLEN[i] & 0xFF; b[n++] = MAXLEN[i] >> 8; }
  }
  return n;
}

size_t askApp(uint8_t* b, size_t cap, const char* app) {
  size_t L = strlen(app);
  if (L + 3 > cap) return 0;
  b[0] = CMD_APP;
  memcpy(b + 1, app, L + 1);  // with its 0
  b[L + 2] = 0;               // DisplayName
  return L + 3;
}

size_t action(uint8_t* b, uint32_t uid, bool positive) {
  b[0] = CMD_ACTION;
  put32(b + 1, uid);
  b[5] = positive ? 0 : 1;
  return 6;
}

int parse(const uint8_t* d, size_t len, uint8_t expect, Answer& a, bool lenient) {
  if (len < 1) return 0;
  if (d[0] != expect || (expect != CMD_NOTE && expect != CMD_APP)) return -1;
  if (expect == CMD_NOTE) {
    if (len < 5) return 0;
    size_t p = 5;
    for (int i = 0; i < F_COUNT; i++) a.f[i][0] = 0;
    for (int i = 0; i < F_COUNT; i++) {
      if (p + 3 > len) {
        if (!lenient || i == 0) return 0;
        break;  // the rest did not come
      }
      int k = 0;  // (they come in the order we asked, but don't count on it)
      while (k < F_COUNT && ASK[k] != d[p]) k++;
      if (k == F_COUNT) return -1;
      size_t L = d[p + 1] | (d[p + 2] << 8);
      if (p + 3 + L > len) {
        if (!lenient || i == 0) return 0;
        break;
      }
      str(a.f[k], sizeof a.f[k], d + p + 3, L);
      p += 3 + L;
    }
    a.cmd = CMD_NOTE;
    a.uid = get32(d + 1);
    return 1;
  }
  size_t z = 1;
  while (z < len && d[z]) z++;
  if (z >= len) return z > 200 ? -1 : 0;
  size_t p = z + 1;
  if (p + 3 > len) return 0;
  size_t L = d[p + 1] | (d[p + 2] << 8);
  if (p + 3 + L > len) return 0;
  str(a.app, sizeof a.app, d + 1, z - 1);
  str(a.name, sizeof a.name, d + p + 3, L);
  a.cmd = CMD_APP;
  return 1;
}

bool event(const uint8_t* d, size_t n, Event& e) {
  if (n < 8) return false;
  e.id = d[0];
  e.flags = d[1];
  e.cat = d[2];
  e.uid = get32(d + 4);
  return true;
}

}  // namespace ancsp
