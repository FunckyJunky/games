#include "stations.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void copy(char* dst, size_t cap, const char* s, size_t n) {
  if (n >= cap) n = cap - 1;
  memcpy(dst, s, n);
  dst[n] = 0;
}
static void set(char* dst, size_t cap, const char* s) { copy(dst, cap, s, strlen(s)); }

int stationDefaults(Station* out, int max) {
  // mounts as LiveATC names them; frequencies only where LiveATC shows them. LOOKUP refreshes these from LiveATC.
  static const char* const D[][4] = {
      {"LKPR", "PRAHA", "APPROACH", "lkpr_a"},
      {"EKCH", "COPENHAGEN", "APPROACH/RADAR", "ekch"},
      {"EPWA", "WARSAW", "TOWER", "epwa_twr2"},
      {"EPWA", "WARSAW", "APPROACH", "epwa_app"},
      {"EHAM", "AMSTERDAM", "TOWER 18C/36C", "eham01_twr_main1"},
      {"EHAM", "AMSTERDAM", "TOWER 18L/36R", "eham01_twr_main2"},
      {"EHAM", "AMSTERDAM", "APP/DEP TMA EAST", "eham01_app_tma_e"},
      {"EHAM", "AMSTERDAM", "GROUND", "eham01_gnd_bu"},
  };
  static const char* const F[] = {"", "", "118.300", "128.805", "", "", "", ""};
  int n = 0;
  for (size_t i = 0; i < sizeof D / sizeof D[0] && n < max; i++, n++) {
    Station& s = out[n];
    memset(&s, 0, sizeof s);
    set(s.icao, sizeof s.icao, D[i][0]);
    set(s.city, sizeof s.city, D[i][1]);
    set(s.name, sizeof s.name, D[i][2]);
    set(s.freq, sizeof s.freq, F[i]);
    set(s.mount, sizeof s.mount, D[i][3]);
  }
  return n;
}

int stationsToText(const Station* s, int n, char* out, size_t cap) {
  size_t used = 0;
  out[0] = 0;
  for (int i = 0; i < n; i++) {
    int k = snprintf(out + used, cap - used, "%s|%s|%s|%s|%s|%d\n", s[i].icao, s[i].city, s[i].name, s[i].freq, s[i].mount,
                     s[i].down ? 1 : 0);
    if (k < 0 || used + k >= cap) break;
    used += k;
  }
  return (int)used;
}

int stationsFromText(const char* text, Station* out, int max) {
  int n = 0;
  const char* p = text;
  while (*p && n < max) {
    const char* e = strchr(p, '\n');
    if (!e) e = p + strlen(p);
    const char* f[6] = {};
    size_t len[6] = {};
    int k = 0;
    const char* q = p;
    while (k < 6) {
      const char* bar = (const char*)memchr(q, '|', e - q);
      const char* end = bar ? bar : e;
      f[k] = q; len[k] = end - q; k++;
      if (!bar) break;
      q = bar + 1;
    }
    if (k >= 5 && len[4] > 0) {
      Station& s = out[n++];
      memset(&s, 0, sizeof s);
      copy(s.icao, sizeof s.icao, f[0], len[0]);
      copy(s.city, sizeof s.city, f[1], len[1]);
      copy(s.name, sizeof s.name, f[2], len[2]);
      copy(s.freq, sizeof s.freq, f[3], len[3]);
      copy(s.mount, sizeof s.mount, f[4], len[4]);
      s.down = k >= 6 && len[5] && f[5][0] == '1';
    }
    p = *e ? e + 1 : e;
  }
  return n;
}

void stationUrl(const Station& s, char* out, size_t cap) {
  if (!strncmp(s.mount, "http://", 7) || !strncmp(s.mount, "https://", 8)) snprintf(out, cap, "%s", s.mount);
  else snprintf(out, cap, "http://d.liveatc.net/%s", s.mount);
}

float stationMHz(const Station& s) { return s.freq[0] ? (float)atof(s.freq) : 0.0f; }

// ---------------------------------------------------------------- LiveATC's airport page

// the last place `needle` starts in [a, b)
static const char* lastIn(const char* a, const char* b, const char* needle) {
  size_t n = strlen(needle);
  for (const char* p = b - n; p >= a; p--)
    if (!memcmp(p, needle, n)) return p;
  return nullptr;
}

static void upper(char* s) {
  for (; *s; s++) *s = (char)toupper((unsigned char)*s);
}

// text inside a tag that starts at p (after the '>'), up to '<'; spaces trimmed, entities and newlines dropped
static void tagText(const char* p, const char* limit, char* out, size_t cap) {
  size_t k = 0;
  bool space = false;
  for (; p < limit && *p && *p != '<' && k + 1 < cap; p++) {
    char c = *p;
    if (c == '&') { while (p < limit && *p && *p != ';' && *p != '<') p++; c = ' '; }
    if (c == '\n' || c == '\r' || c == '\t') c = ' ';
    if (c == ' ') { space = k > 0; continue; }
    if (space && k + 2 < cap) out[k++] = ' ';
    space = false;
    out[k++] = c;
  }
  out[k] = 0;
}

// the first air band frequency (108.000 .. 137.000) in [a, b)
static bool findFreq(const char* a, const char* b, char* out, size_t cap) {
  for (const char* p = a; p + 6 <= b; p++) {
    if (!isdigit((unsigned char)p[0]) || !isdigit((unsigned char)p[1]) || !isdigit((unsigned char)p[2]) || p[3] != '.' ||
        !isdigit((unsigned char)p[4]) || !isdigit((unsigned char)p[5]))
      continue;
    if (p > a && (isdigit((unsigned char)p[-1]) || p[-1] == '.')) continue;
    int whole = (p[0] - '0') * 100 + (p[1] - '0') * 10 + (p[2] - '0');
    if (whole < 108 || whole > 137) continue;
    int n = 6;
    if (p + 6 < b && isdigit((unsigned char)p[6])) n = 7;
    char tmp[12];
    copy(tmp, sizeof tmp, p, n);
    if (n == 6) strcat(tmp, "0");
    copy(out, cap, tmp, strlen(tmp));
    return true;
  }
  return false;
}

int parseLiveAtc(const char* html, const char* icao, Station* out, int max) {
  const char* end = html + strlen(html);
  // the city
  char city[24] = "";
  if (const char* c = strstr(html, "City:")) {
    const char* p = c + 5;
    while (p < end && (*p == ' ' || *p == '<')) {  // past spaces and tags
      if (*p == '<') { while (p < end && *p != '>') p++; }
      p++;
    }
    tagText(p, end, city, sizeof city);
    upper(city);
  }
  // every feed has a /play/<mount>.pls link
  static const char* pos[48];
  static char mounts[48][64];
  int n = 0;
  for (const char* p = strstr(html, "/play/"); p && n < 48; p = strstr(p + 6, "/play/")) {
    const char* m = p + 6;
    const char* q = m;
    while (q < end && (isalnum((unsigned char)*q) || *q == '_' || *q == '-')) q++;
    if (q - m < 2 || strncmp(q, ".pls", 4)) continue;
    char mount[64];
    copy(mount, sizeof mount, m, q - m);
    bool dup = false;
    for (int i = 0; i < n; i++) dup |= !strcmp(mounts[i], mount);
    if (dup) continue;
    strcpy(mounts[n], mount);
    pos[n++] = p;
  }
  static Station tmp[48];
  int got = 0;
  for (int i = 0; i < n && got < 48; i++) {
    const char* from = i ? pos[i - 1] : html;
    const char* to = i + 1 < n ? pos[i + 1] : (pos[i] + 4000 < end ? pos[i] + 4000 : end);
    Station& s = tmp[got];
    memset(&s, 0, sizeof s);
    set(s.icao, sizeof s.icao, icao);
    upper(s.icao);
    set(s.city, sizeof s.city, city);
    set(s.mount, sizeof s.mount, mounts[i]);
    // the feed's title: the last <strong> before the link that is not its status
    char title[64] = "";
    const char* hi = pos[i];
    while (true) {
      const char* st = lastIn(from, hi, "<strong>");
      if (!st) break;
      char t[64];
      tagText(st + 8, pos[i], t, sizeof t);
      if (strlen(t) > 2 && strcmp(t, "DOWN") && !isdigit((unsigned char)t[0])) { strcpy(title, t); break; }
      hi = st;
    }
    upper(title);
    const char* name = title;
    size_t il = strlen(s.icao);
    if (!strncmp(name, s.icao, il) && name[il] == ' ') name += il + 1;
    set(s.name, sizeof s.name, *name ? name : "FEED");
    // UP or DOWN
    const char* up = lastIn(from, pos[i], ">UP<");
    const char* dn = lastIn(from, pos[i], ">DOWN<");
    s.down = dn && (!up || dn > up);
    findFreq(pos[i], to, s.freq, sizeof s.freq);
    got++;
  }
  int k = 0;
  for (int pass = 0; pass < 2; pass++)
    for (int i = 0; i < got && k < max; i++)
      if (tmp[i].down == (pass == 1)) out[k++] = tmp[i];
  return k;
}
