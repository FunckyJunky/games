// tolkdb.cpp: TOLK-CUBE's dictionary on the SD card (A:\TOLK, made by tools/tolk/build_tolk.py; the format is
// described at the top of that file). Search: the first key of every index block is in memory (idx.dir); a search
// finds the block, inflates it (zlib, 4 KB) and reads the keys from there on. An entry: ent.chk says which chunk
// it's in; the chunk is inflated (8 KB) and the entry read from it. A few blocks and chunks stay cached.
// Also here: favourites and history, getting the dictionary from error.blue, the online translation.
#include "tolk.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <algorithm>
#ifdef ARDUINO
#include <esp_heap_caps.h>
#include "miniz.h"                                    // the ESP32-S3's ROM has tinfl (inflate)
#include "esp_rom_md5.h"
static void* psram(size_t n) { void* p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); return p ? p : malloc(n); }
#else
#include <zlib.h>
static void* psram(size_t n) { return malloc(n); }
#endif

TolkCfg tc;
DataState ds;
std::vector<Topic> topics;
std::vector<Saved> favs, hist;

static std::string P(const char* name) { return std::string(TOLK_DIR) + "/" + name; }

// ================================================================== keys: as build_tolk.py's norm()
static const char LATA[] = "aaaaaaccccccccdd??eeeeeeeeeegggggggghh??iiiiiiiii???jjkk?llllll????nnnnnn???oooooo??rrrrrrsssssssstttt??uuuuuuuuuuuuwwyyyzzzzzz?";
static const char LAT1[] = "aaaaaa?ceeeeiiii?nooooo ?uuuuy??aaaaaa?ceeeeiiii?nooooo ?uuuuy?y";
static void putU(std::string& o, uint32_t cp) {
  if (cp < 0x80) o += (char)cp;
  else if (cp < 0x800) { o += (char)(0xC0 | (cp >> 6)); o += (char)(0x80 | (cp & 63)); }
  else if (cp < 0x10000) { o += (char)(0xE0 | (cp >> 12)); o += (char)(0x80 | ((cp >> 6) & 63)); o += (char)(0x80 | (cp & 63)); }
  else { o += (char)(0xF0 | (cp >> 18)); o += (char)(0x80 | ((cp >> 12) & 63)); o += (char)(0x80 | ((cp >> 6) & 63)); o += (char)(0x80 | (cp & 63)); }
}
static bool isApos(uint32_t c) { return c == '\'' || c == 0x2019 || c == 0x2BC || c == '`' || c == 0xB4 || c == 0x2018 || c == 0x2B9 || c == 0x2032; }
std::string tolkNorm(const char* s) {
  std::string o;
  while (*s) {
    uint32_t c = utf8Next(s);
    if (c >= 'A' && c <= 'Z') c += 32;
    if (isApos(c)) { o += '\''; continue; }
    if (c == '-' || (c >= 0x2010 && c <= 0x2014)) { o += '-'; continue; }
    if (c >= 0x300 && c <= 0x36F) continue;                     // stress marks
    if (c >= 0x400 && c <= 0x4FF) {
      if (c >= 0x410 && c <= 0x42F) c += 0x20;
      else if (c >= 0x400 && c <= 0x40F) c += 0x50;
      else if (c == 0x490) c = 0x491;
      if (c == 0x451 || c == 0x450) c = 0x435;                  // ё ѐ -> е
      if (c == 0x45D) c = 0x438;                                // ѝ -> и
      putU(o, c); continue;
    }
    if (c >= 0xC0 && c <= 0xFF) { char b = LAT1[c - 0xC0]; if (b == ' ') o += ' '; else if (b != '?') o += b; else putU(o, c < 0xE0 && c != 0xDF ? c + 0x20 : c); continue; }
    if (c >= 0x100 && c <= 0x17F) {
      if (c == 0x132 || c == 0x133) { o += "ij"; continue; }
      char b = LATA[c - 0x100]; if (b != '?') o += b; else putU(o, c); continue;
    }
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == ' ') { o += (char)c; continue; }
    if (c < 0x80 || (c >= 0xA0 && c <= 0xBF) || (c >= 0x2000 && c <= 0x2BFF) || c == 0xD7 || c == 0xF7) { o += ' '; continue; }
    putU(o, c);                                                 // other letters as they are
  }
  // spaces: one at a time, none at the ends (nor - or ')
  std::string r; bool sp = false;
  for (char ch : o) { if (ch == ' ') { sp = true; continue; } if (sp && !r.empty()) r += ' '; sp = false; r += ch; }
  size_t a = 0, b = r.size();
  while (a < b && (r[a] == ' ' || r[a] == '-' || r[a] == '\'')) a++;
  while (b > a && (r[b - 1] == ' ' || r[b - 1] == '-' || r[b - 1] == '\'')) b--;
  return r.substr(a, b - a);
}
bool isCyrillic(const char* s) { while (*s) { uint32_t c = utf8Next(s); if (c >= 0x400 && c <= 0x4FF) return true; } return false; }

// Ukrainian in Latin letters, the official way (KMU 2010), as build_tolk.py's translit()
std::string tolkTranslit(const char* s) {
  static const char* T[] = {"a", "b", "v", "h", "d", "e", "zh", "z", "y", "i", "k", "l", "m", "n", "o", "p", "r", "s", "t",
                            "u", "f", "kh", "ts", "ch", "sh", "shch", "", "y", "", "e", "iu", "ia"};   // а..я (ъ ы ь э as Russian)
  std::string o; bool start = true;
  while (*s) {
    uint32_t c = utf8Next(s);
    if (c >= 0x300 && c <= 0x36F) continue;
    bool up = (c >= 0x410 && c <= 0x42F) || (c >= 0x400 && c <= 0x40F) || c == 0x490;
    uint32_t l = c >= 0x410 && c <= 0x42F ? c + 0x20 : c >= 0x400 && c <= 0x40F ? c + 0x50 : c == 0x490 ? 0x491 : c;
    const char* r = nullptr; std::string tmp;
    if (l >= 0x430 && l <= 0x44F) {
      r = T[l - 0x430];
      if (l == 0x433 && !o.empty() && (o.back() == 'z' || o.back() == 'Z')) r = "gh";   // зг -> zgh
      if (l == 0x439) r = start ? "y" : "i";                    // й
      if (l == 0x44E) r = start ? "yu" : "iu";                  // ю
      if (l == 0x44F) r = start ? "ya" : "ia";                  // я
      if (l == 0x44B) r = "y"; if (l == 0x44D) r = "e";
    } else if (l == 0x454) r = start ? "ye" : "ie";             // є
    else if (l == 0x456) r = "i";                               // і
    else if (l == 0x457) r = start ? "yi" : "i";                // ї
    else if (l == 0x491) r = "g";                               // ґ
    else if (l == 0x451) r = "io";
    else if (isApos(l)) r = "";
    if (r) {
      tmp = r; if (up && !tmp.empty()) tmp[0] = toupper(tmp[0]);
      o += tmp; start = false;
    } else { putU(o, c); start = !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c >= 0xC0); }
  }
  return o;
}

// ================================================================== the files
static uint8_t* dirBuf = nullptr; static uint32_t dirLen = 0;
static std::vector<uint32_t> dirAt;                  // each block's record in dirBuf
static uint8_t* chkBuf = nullptr; static uint32_t nChk = 0;
static bool ready = false;
static char ver[16] = "";
static uint32_t nEnt = 0;
static uint64_t bytes = 0;
static void* fIdx[4] = {}; static void* fEnt[8] = {};

static uint8_t* readAll(const char* path, uint32_t& n) {
  long sz = fsSize(path);
  if (sz <= 0) return nullptr;
  uint8_t* b = (uint8_t*)psram(sz + 1);
  if (!b) return nullptr;
  void* f = fsOpen(path, "rb");
  if (!f) { free(b); return nullptr; }
  size_t got = fsReadF(f, b, sz); fsClose(f);
  if ((long)got != sz) { free(b); return nullptr; }
  b[sz] = 0; n = sz; return b;
}
static uint32_t rd32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint16_t rd16(const uint8_t* p) { return p[0] | p[1] << 8; }

// the local manifest: "ver<TAB>total" then "name<TAB>size<TAB>md5" (written last, when every file is there)
struct ManFile { std::string name, md5; uint32_t size; };
static bool parseManifest(const char* t, char* verOut, uint64_t& total, std::vector<ManFile>& files) {
  files.clear(); total = 0; verOut[0] = 0;
  const char* p = t; int line = 0;
  while (*p) {
    const char* e = strchr(p, '\n'); size_t n = e ? e - p : strlen(p);
    std::string l(p, n);
    if (!l.empty()) {
      size_t a = l.find('\t'), b = a == std::string::npos ? a : l.find('\t', a + 1);
      if (line == 0) { snprintf(verOut, 16, "%s", l.substr(0, a).c_str()); if (a != std::string::npos) total = strtoull(l.c_str() + a + 1, nullptr, 10); }
      else if (b != std::string::npos) files.push_back({l.substr(0, a), l.substr(b + 1), (uint32_t)strtoul(l.c_str() + a + 1, nullptr, 10)});
      line++;
    }
    p += n; if (*p) p++;
  }
  return verOut[0] && !files.empty();
}

static void loadTopics() {
  topics.clear();
  uint32_t n = 0; uint8_t* t = readAll(P("topics.txt").c_str(), n);
  if (!t) return;
  char* s = (char*)t; Topic cur; bool have = false;
  while (*s) {
    char* e = strchr(s, '\n'); if (e) *e = 0;
    if (s[0] == '#') {
      if (have) topics.push_back(cur);
      cur = Topic(); have = true;
      std::vector<std::string> f; std::string x; for (char* q = s + 1; ; q++) { if (*q == '\t' || !*q) { f.push_back(x); x.clear(); if (!*q) break; } else x += *q; }
      if (f.size() >= 5) { cur.code = f[0]; cur.nl = f[1]; cur.uk = f[2]; cur.en = f[3]; cur.kind = atoi(f[4].c_str()); }
    } else if (have) {
      for (char* q = s; *q; ) { while (*q == ' ') q++; if (!*q) break; cur.ids.push_back(strtoul(q, &q, 10)); }
    }
    if (!e) break; s = e + 1;
  }
  if (have) topics.push_back(cur);
  free(t);
}

void dbClose() {
  for (auto& f : fIdx) if (f) { fsClose(f); f = nullptr; }
  for (auto& f : fEnt) if (f) { fsClose(f); f = nullptr; }
  free(dirBuf); dirBuf = nullptr; free(chkBuf); chkBuf = nullptr; dirAt.clear(); nChk = 0;
  ready = false;
}
static void cacheReset();
bool dbOpen() {
  dbClose(); cacheReset();
  if (!S.sd) return false;
  uint32_t n = 0; uint8_t* m = readAll(P("manifest.txt").c_str(), n);
  if (!m) return false;
  std::vector<ManFile> files; uint64_t total;
  bool ok = parseManifest((char*)m, ver, total, files); free(m);
  if (!ok) return false;
  bytes = total;
  dirBuf = readAll(P("idx.dir").c_str(), dirLen);
  uint32_t cl = 0; chkBuf = readAll(P("ent.chk").c_str(), cl);
  if (!dirBuf || !chkBuf) { dbClose(); return false; }
  for (uint32_t i = 0; i + 7 <= dirLen; ) { dirAt.push_back(i); i += 7 + dirBuf[i + 6]; }
  nChk = cl / 12;
  nEnt = nChk ? rd32(chkBuf + (nChk - 1) * 12) + 1 : 0;      // at least; the last chunk holds a few more
  loadTopics();
  ready = !dirAt.empty() && nChk > 0;
  return ready;
}
bool dbReady() { return ready; }
const char* dbVersion() { return ver; }
uint32_t dbEntries() { return nEnt; }
uint64_t dbBytes() { return bytes; }

// ================================================================== inflate, caches
static size_t inflateTo(const uint8_t* in, size_t n, uint8_t* out, size_t cap) {
#ifdef ARDUINO
  static tinfl_decompressor* d = nullptr;
  if (!d) d = (tinfl_decompressor*)malloc(sizeof(tinfl_decompressor));
  if (!d) return 0;
  tinfl_init(d);
  size_t inl = n, outl = cap;
  tinfl_status st = tinfl_decompress(d, in, &inl, out, out, &outl, TINFL_FLAG_PARSE_ZLIB_HEADER | TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
  return st == TINFL_STATUS_DONE ? outl : 0;
#else
  uLongf outl = cap;
  return uncompress(out, &outl, in, n) == Z_OK ? outl : 0;
#endif
}
static uint8_t* zin = nullptr;                       // the compressed bytes (at most a chunk's 8 KB + a little)
static const int ZIN = 9216;
static void* partFile(void** arr, int narr, const char* fmt, int part) {
  if (part < 0 || part >= narr) return nullptr;
  if (!arr[part]) { char nm[24]; snprintf(nm, sizeof(nm), fmt, part); arr[part] = fsOpen(P(nm).c_str(), "rb"); }
  return arr[part];
}
static bool readPacked(void** arr, int narr, const char* fmt, uint32_t pos, uint16_t clen) {
  if (!zin) zin = (uint8_t*)psram(ZIN);
  if (!zin || clen > ZIN) return false;
  void* f = partFile(arr, narr, fmt, pos >> 24);
  if (!f || !fsSeekF(f, pos & 0xFFFFFF)) return false;
  return fsReadF(f, zin, clen) == clen;
}
struct BlkCache { int bi = -1; uint32_t use = 0; uint16_t len = 0; uint8_t* d = nullptr; };
static BlkCache bc[8], cc[4]; static uint32_t useN = 0;
static void cacheReset() { for (auto& c : bc) c.bi = -1; for (auto& c : cc) c.bi = -1; }
static BlkCache* slot(BlkCache* arr, int n, int bi, size_t sz) {
  BlkCache* best = &arr[0];
  for (int i = 0; i < n; i++) { if (arr[i].bi == bi) { arr[i].use = ++useN; return &arr[i]; } if (arr[i].use < best->use) best = &arr[i]; }
  if (!best->d) best->d = (uint8_t*)psram(sz);
  best->bi = -1; best->use = ++useN;
  return best;
}
static const uint8_t* block(int bi, uint16_t& len) {
  if (bi < 0 || bi >= (int)dirAt.size()) return nullptr;
  BlkCache* c = slot(bc, 8, bi, 4096);
  if (c->bi == bi) { len = c->len; return c->d; }
  if (!c->d) return nullptr;
  const uint8_t* r = dirBuf + dirAt[bi];
  if (!readPacked(fIdx, 4, "idx%d.dat", rd32(r), rd16(r + 4))) return nullptr;
  size_t n = inflateTo(zin, rd16(r + 4), c->d, 4096);
  if (!n) return nullptr;
  c->bi = bi; c->len = n; len = n; return c->d;
}
static const uint8_t* chunk(int ci, uint16_t& len) {
  if (ci < 0 || ci >= (int)nChk) return nullptr;
  BlkCache* c = slot(cc, 4, ci, 8192);
  if (c->bi == ci) { len = c->len; return c->d; }
  if (!c->d) return nullptr;
  const uint8_t* r = chkBuf + ci * 12;
  if (!readPacked(fEnt, 8, "ent%d.dat", rd32(r + 4), rd16(r + 8))) return nullptr;
  size_t n = inflateTo(zin, rd16(r + 8), c->d, 8192);
  if (!n) return nullptr;
  c->bi = ci; c->len = n; len = n; return c->d;
}

// ================================================================== entries
bool dbEntry(uint32_t id, std::string& out) {
  if (!ready) return false;
  int lo = 0, hi = nChk - 1;                         // the last chunk whose first id <= id
  while (lo < hi) { int m = (lo + hi + 1) / 2; if (rd32(chkBuf + m * 12) <= id) lo = m; else hi = m - 1; }
  uint16_t len; const uint8_t* d = chunk(lo, len);
  if (!d) return false;
  uint32_t first = rd32(chkBuf + lo * 12), o = 0;
  for (uint32_t k = first; k < id && o + 2 <= len; k++) o += 2 + rd16(d + o);
  if (o + 2 > len) return false;
  uint16_t n = rd16(d + o);
  if (o + 2 + n > len) return false;
  out.assign((const char*)d + o + 2, n);
  return true;
}
bool dbHead(uint32_t id, int& kind, std::string& head, std::string& shortA) {
  std::string t;
  if (!dbEntry(id, t)) return false;
  size_t e = t.find('\n'); std::string l = t.substr(0, e);
  size_t a = l.find('\t'), b = a == std::string::npos ? a : l.find('\t', a + 1);
  kind = atoi(l.c_str());
  head = a == std::string::npos ? "" : l.substr(a + 1, b == std::string::npos ? std::string::npos : b - a - 1);
  shortA = b == std::string::npos ? "" : l.substr(b + 1);
  return true;
}

// ================================================================== search
static int cmpKey(const uint8_t* a, int an, const std::string& b) {
  int n = an < (int)b.size() ? an : (int)b.size();
  int c = memcmp(a, b.data(), n);
  return c ? c : an - (int)b.size();
}
// every record whose key starts with q: f(key, keylen, id, flags, score); f returns false to stop
template <typename F> static void scan(const std::string& q, F f, int maxRecs) {
  if (!ready || dirAt.empty()) return;
  int lo = 0, hi = dirAt.size() - 1;                 // the last block whose first key <= q
  while (lo < hi) {
    int m = (lo + hi + 1) / 2; const uint8_t* r = dirBuf + dirAt[m];
    if (cmpKey(r + 7, r[6], q) <= 0) lo = m; else hi = m - 1;
  }
  int seen = 0;
  for (int bi = lo; bi < (int)dirAt.size(); bi++) {
    uint16_t len; const uint8_t* d = block(bi, len);
    if (!d) return;
    for (uint32_t o = 0; o + 1 < len && d[o]; ) {
      int kl = d[o]; const uint8_t* k = d + o + 1;
      uint32_t id = k[kl] | k[kl + 1] << 8 | k[kl + 2] << 16; uint8_t fl = k[kl + 3], sc = k[kl + 4];
      o += 6 + kl;
      int c = cmpKey(k, kl, q);
      if (c < 0) continue;
      if (kl < (int)q.size() || memcmp(k, q.data(), q.size())) return;   // past the keys that start with q
      if (!f(k, kl, id, fl, sc) || ++seen >= maxRecs) return;
    }
  }
}
static int charsIn(const uint8_t* k, int n) { int c = 0; for (int i = 0; i < n; i++) if ((k[i] & 0xC0) != 0x80) c++; return c; }
int dbSearch(const char* qs, std::vector<Hit>& out, int maxn, int prefer) {
  out.clear();
  std::string q = tolkNorm(qs);
  if (q.empty() || !ready) return 0;
  std::vector<Hit> all;
  scan(q, [&](const uint8_t* k, int kl, uint32_t id, uint8_t fl, uint8_t sc) {
    Hit h; h.id = id; h.kind = fl & 7; h.form = fl & 8;
    bool exact = kl == (int)q.size();
    h.rank = (exact ? 1000 : 0) + sc - (h.form ? 30 : 0) - 2 * charsIn(k, kl) + (h.kind == prefer ? 15 : 0) - (h.kind == K_EN ? 10 : 0);
    if (h.form || h.kind >= K_MIL) h.key.assign((const char*)k, kl);
    all.push_back(h);
    return true;
  }, 600);
  std::sort(all.begin(), all.end(), [](const Hit& a, const Hit& b) { return a.rank != b.rank ? a.rank > b.rank : a.id < b.id; });
  for (auto& h : all) {
    bool dup = false; for (auto& o : out) if (o.id == h.id) { dup = true; break; }
    if (!dup) { out.push_back(h); if ((int)out.size() >= maxn) break; }
  }
  return out.size();
}
bool dbFind(int kind, const char* word, uint32_t& id) {
  std::string q = tolkNorm(word);
  if (q.empty()) return false;
  int best = -1000; bool found = false;
  scan(q, [&](const uint8_t* k, int kl, uint32_t eid, uint8_t fl, uint8_t sc) {
    if (kl != (int)q.size()) return false;            // only that very word
    int r = sc + ((fl & 7) == kind ? 500 : 0) - ((fl & 8) ? 200 : 0);
    if (r > best) { best = r; id = eid; found = true; }
    return true;
  }, 80);
  return found;
}

// ================================================================== favourites and history
static void savedLoad(const char* nm, std::vector<Saved>& v) {
  v.clear(); uint32_t n = 0; uint8_t* t = readAll(P(nm).c_str(), n);
  if (!t) return;
  char* s = (char*)t;
  while (*s) {
    char* e = strchr(s, '\n'); if (e) *e = 0;
    char* a = strchr(s, '\t'); char* b = a ? strchr(a + 1, '\t') : nullptr;
    if (a && b) { *a = 0; *b = 0; Saved x; x.kind = atoi(s); x.head = a + 1; x.shortA = b + 1; v.push_back(x); }
    if (!e) break; s = e + 1;
  }
  free(t);
}
static void savedSave(const char* nm, const std::vector<Saved>& v) {
  if (!S.sd) return;
  std::string o;
  for (auto& x : v) { char k[8]; snprintf(k, sizeof(k), "%d\t", x.kind); o += k + x.head + "\t" + x.shortA + "\n"; }
  fsMkdir(TOLK_DIR);
  fsWrite(P(nm).c_str(), (const uint8_t*)o.data(), o.size());
}
static bool savedLoaded = false;
static void savedEnsure() { if (!savedLoaded && S.sd) { savedLoaded = true; savedLoad("fav.txt", favs); savedLoad("hist.txt", hist); } }
bool favHas(int kind, const std::string& head) { savedEnsure(); for (auto& x : favs) if (x.kind == kind && x.head == head) return true; return false; }
void favToggle(int kind, const std::string& head, const std::string& shortA) {
  savedEnsure();
  for (size_t i = 0; i < favs.size(); i++) if (favs[i].kind == kind && favs[i].head == head) { favs.erase(favs.begin() + i); savedSave("fav.txt", favs); return; }
  Saved x; x.kind = kind; x.head = head; x.shortA = shortA; favs.insert(favs.begin(), x);
  savedSave("fav.txt", favs);
}
void histAdd(int kind, const std::string& head, const std::string& shortA) {
  savedEnsure();
  for (size_t i = 0; i < hist.size(); i++) if (hist[i].kind == kind && hist[i].head == head) { hist.erase(hist.begin() + i); break; }
  Saved x; x.kind = kind; x.head = head; x.shortA = shortA; hist.insert(hist.begin(), x);
  if (hist.size() > 80) hist.resize(80);
  savedSave("hist.txt", hist);
}
void savedClear(bool history) { savedEnsure(); if (history) { hist.clear(); savedSave("hist.txt", hist); } else { favs.clear(); savedSave("fav.txt", favs); } }

// ================================================================== getting the dictionary: error.blue/tolk/data -> A:\TOLK
enum { FETCH_MAN = 7101, FETCH_ONLINE = 7102 };
static std::vector<ManFile> remote;
static std::vector<int> todo;                        // files still to get (index into remote)
static bool wantGet = false, dlRunning = false; static int tries = 0; static uint32_t dlAt = 0;
static uint64_t doneBytes = 0;
// checking a file that came in: its md5 (a bit each loop, so the screen keeps going)
static void* vf = nullptr; static uint64_t vGot = 0;
#ifdef ARDUINO
static md5_context_t vmd;
#endif
static int onl = 0; static std::string onlText;

static void localManifest(std::vector<ManFile>& files, char* v) { uint64_t t; uint32_t n = 0; uint8_t* m = readAll(P("manifest.txt").c_str(), n); files.clear(); v[0] = 0; if (m) { parseManifest((char*)m, v, t, files); free(m); } }
static void planTodo() {
  std::vector<ManFile> loc; char lv[16]; localManifest(loc, lv);
  todo.clear(); ds.need = 0;
  for (size_t i = 0; i < remote.size(); i++) {
    bool have = false;
    for (auto& l : loc) if (l.name == remote[i].name && l.md5 == remote[i].md5 && fsSize(P(l.name.c_str()).c_str()) == (long)l.size) have = true;
    if (!have) { todo.push_back(i); ds.need += remote[i].size; }
  }
  ds.newer = !todo.empty() && strcmp(lv, ds.remote) != 0;
}
void dataCheck() {
  if (ds.st == DS_LOADING || ds.st == DS_CHECKING) return;
  if (S.net != NET_UP) { snprintf(ds.msg, sizeof(ds.msg), "No WiFi"); ds.st = DS_FAILED; return; }
  ds.st = DS_CHECKING; snprintf(ds.msg, sizeof(ds.msg), "Looking at error.blue…");
  char p[64]; snprintf(p, sizeof(p), TOLK_DATA_PATH "manifest.txt?t=%u", (unsigned)msNow());
  netFetch(FETCH_MAN, p);
}
void dataGet() {
  if (!S.sd) { snprintf(ds.msg, sizeof(ds.msg), "Put the SD card in"); ds.st = DS_FAILED; return; }
  wantGet = true;
  if (!ds.remote[0] || ds.st == DS_FAILED) { dataCheck(); return; }
  planTodo();
  if (todo.empty()) { wantGet = false; ds.st = DS_READY; snprintf(ds.msg, sizeof(ds.msg), "Up to date"); if (!ready) dbOpen(); return; }
  dbClose();
  fsMkdir(TOLK_DIR);
  fsRemove(P("manifest.txt").c_str());               // not ready until every file is there
  ds.st = DS_LOADING; ds.files = todo.size(); ds.file = 0; ds.got = 0; doneBytes = 0; tries = 0; dlRunning = false;
  snprintf(ds.msg, sizeof(ds.msg), "Downloading…");
}
void dataStop() { wantGet = false; if (ds.st == DS_LOADING) { ds.st = DS_FAILED; snprintf(ds.msg, sizeof(ds.msg), "Stopped"); } if (vf) { fsClose(vf); vf = nullptr; } }
void dataDelete() {
  dataStop(); dbClose();
  std::vector<ManFile> loc; char lv[16]; localManifest(loc, lv);
  fsRemove(P("manifest.txt").c_str());
  for (auto& f : loc) fsRemove(P(f.name.c_str()).c_str());
  FileEnt fe[40]; int n = fsList(TOLK_DIR, fe, 40);  // anything else it left (a part of a download)
  for (int i = 0; i < n; i++) if (!fe[i].dir && (strstr(fe[i].name, ".dat") || strstr(fe[i].name, ".part") || !strcmp(fe[i].name, "idx.dir") || !strcmp(fe[i].name, "ent.chk") || !strcmp(fe[i].name, "topics.txt")))
    fsRemove(P(fe[i].name).c_str());
  ds.st = DS_NONE; snprintf(ds.msg, sizeof(ds.msg), "Deleted");
}
static void writeLocalManifest() {
  std::string o = std::string(ds.remote) + "\t" + std::to_string(ds.remoteBytes) + "\n";
  for (auto& f : remote) o += f.name + "\t" + std::to_string(f.size) + "\t" + f.md5 + "\n";
  fsWrite(P("manifest.txt").c_str(), (const uint8_t*)o.data(), o.size());
}
static void hex16(const uint8_t* d, char* o) { for (int i = 0; i < 16; i++) sprintf(o + i * 2, "%02x", d[i]); }

void onlineAsk(const char* text, const char* from, const char* to) {
  if (S.net != NET_UP) { onl = -1; onlText = "No WiFi"; return; }
  std::string p = "/api/tolk/tr?from="; p += from; p += "&to="; p += to; p += "&q=";
  for (const unsigned char* c = (const unsigned char*)text; *c; c++) {
    if (isalnum(*c) || *c == '-' || *c == '.' || *c == '_' || *c == '~') p += (char)*c;
    else { char h[4]; snprintf(h, sizeof(h), "%%%02X", *c); p += h; }
  }
  onl = 1; onlText.clear();
  netFetch(FETCH_ONLINE, p.c_str());
}
int onlineState() { return onl; }
const char* onlineResult() { return onlText.c_str(); }
static std::string jsonStr(const char* body, const char* key) {   // "key":"value" -> value (with \" \\ \n \uXXXX)
  std::string k = std::string("\"") + key + "\"";
  const char* p = strstr(body, k.c_str()); if (!p) return "";
  p = strchr(p + k.size(), '"'); if (!p) return "";
  std::string o;
  for (p++; *p && *p != '"'; p++) {
    if (*p != '\\') { o += *p; continue; }
    p++;
    if (*p == 'n') o += '\n'; else if (*p == 't') o += ' ';
    else if (*p == 'u') { uint32_t c = strtoul(std::string(p + 1, 4).c_str(), nullptr, 16); p += 4;
      if (c >= 0xD800 && c < 0xDC00 && p[1] == '\\' && p[2] == 'u') { uint32_t c2 = strtoul(std::string(p + 3, 4).c_str(), nullptr, 16); c = 0x10000 + ((c - 0xD800) << 10) + (c2 - 0xDC00); p += 6; }
      putU(o, c); }
    else if (*p) o += *p;
    else break;
  }
  return o;
}

void dataTick() {
  int id, status; char* body;
  while (netFetchDone(id, status, body)) {
    if (id == FETCH_MAN) {
      char v[16]; uint64_t total = 0;
      if (status == 200 && body && parseManifest(body, v, total, remote)) {
        snprintf(ds.remote, sizeof(ds.remote), "%s", v); ds.remoteBytes = total;
        planTodo();
        ds.st = ready && todo.empty() ? DS_READY : DS_NONE;
        snprintf(ds.msg, sizeof(ds.msg), todo.empty() ? "Up to date" : ds.newer && ready ? "A newer dictionary is there" : "Ready to download");
        if (wantGet) dataGet();
      } else {
        ds.st = DS_FAILED; snprintf(ds.msg, sizeof(ds.msg), status ? "error.blue said %d" : "No connection", status);
        wantGet = false;
      }
    } else if (id == FETCH_ONLINE) {
      if (status == 200 && body) { onlText = jsonStr(body, "text"); onl = onlText.empty() ? -1 : 2; if (onl < 0) onlText = jsonStr(body, "error"); }
      else { onl = -1; onlText = status ? "error.blue said " + std::to_string(status) : "No connection"; }
    }
    free(body);
    uiDirty();
  }
  if (ds.st != DS_LOADING) return;
  // checking the file that just came in
  if (vf) {
#ifdef ARDUINO
    static uint8_t* vb = nullptr; if (!vb) vb = (uint8_t*)psram(32768);
    size_t n = vb ? fsReadF(vf, vb, 32768) : 0;
    if (n > 0) { esp_rom_md5_update(&vmd, vb, n); vGot += n; return; }
    fsClose(vf); vf = nullptr;
    uint8_t dg[16]; char hx[40]; esp_rom_md5_final(dg, &vmd); hex16(dg, hx);
    const ManFile& f = remote[todo[ds.file]];
    if (f.md5 != hx) { fsRemove(P(f.name.c_str()).c_str()); dlRunning = false; if (++tries > 3) { ds.st = DS_FAILED; snprintf(ds.msg, sizeof(ds.msg), "%s came in damaged", f.name.c_str()); } return; }
#else
    fsClose(vf); vf = nullptr;
#endif
    doneBytes += remote[todo[ds.file]].size; ds.got = doneBytes;
    ds.file++; tries = 0; dlRunning = false;
    if (ds.file >= ds.files) {
      writeLocalManifest();
      wantGet = false;
      bool ok = dbOpen(); savedLoaded = false;
      ds.st = ok ? DS_READY : DS_FAILED; ds.newer = false;
      snprintf(ds.msg, sizeof(ds.msg), ok ? "Ready" : "Downloaded, but it doesn't open");
    }
    uiDirty();
    return;
  }
  if (ds.file >= ds.files) return;
  const ManFile& f = remote[todo[ds.file]];
  if (!dlRunning) {
    if (S.net != NET_UP) { snprintf(ds.msg, sizeof(ds.msg), "Waiting for WiFi…"); return; }
    if (S.dlState == 1) return;                       // something else is downloading
    char path[96]; snprintf(path, sizeof(path), TOLK_DATA_PATH "%s?v=%s", f.name.c_str(), ds.remote);
    netDownload(path, P(f.name.c_str()).c_str());
    dlRunning = true; dlAt = msNow();
    snprintf(ds.msg, sizeof(ds.msg), "%s (%d of %d)", f.name.c_str(), ds.file + 1, ds.files);
    uiDirty();
    return;
  }
  if (S.dlState == 1) { ds.got = doneBytes + (uint64_t)f.size * S.dlPct / 100; return; }
  if (S.dlState == 2 && fsSize(P(f.name.c_str()).c_str()) == (long)f.size) {
    vf = fsOpen(P(f.name.c_str()).c_str(), "rb"); vGot = 0;
#ifdef ARDUINO
    esp_rom_md5_init(&vmd);
#endif
    snprintf(ds.msg, sizeof(ds.msg), "Checking %s…", f.name.c_str());
    if (!vf) { dlRunning = false; }
    uiDirty();
    return;
  }
  // it failed: again (three times), a little later
  if (msNow() - dlAt > 3000) {
    dlRunning = false;
    if (++tries > 3) { ds.st = DS_FAILED; wantGet = false; snprintf(ds.msg, sizeof(ds.msg), "Couldn't get %s", f.name.c_str()); }
    uiDirty();
  }
}
