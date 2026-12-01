// tolk.h: what TOLK-CUBE's parts share. tolkdb.cpp: the dictionary on the SD card (search, entries, the download,
// favourites and history); tolk.cpp: the screens and the buttons; tgfx.cpp: the drawing kit.
#pragma once
#include "tgfx.h"
#include <string>
#include <vector>
#include <stdint.h>

enum { K_NL, K_UK, K_EN, K_MIL, K_PHR, K_SWR, K_N };   // kinds of entries (build_tolk.py: K_*); K_SWR: swear words

// ------------------------------------------------------------------ the dictionary (A:\TOLK, made by tools/tolk/build_tolk.py)
struct Hit {
  uint32_t id = 0; uint8_t kind = 0; bool form = false; int rank = 0;
  std::string key;                                    // the key that matched (a word form: "liep" for lopen)
};
bool dbOpen();                                        // reads A:\TOLK\idx.dir, ent.chk, topics.txt: true = ready
void dbClose();
bool dbReady();
const char* dbVersion();                              // "2026.12.01" (or "")
uint32_t dbEntries();
uint64_t dbBytes();                                   // its size on the card
std::string tolkNorm(const char* s);                  // the search key (as build_tolk.py's norm())
std::string tolkTranslit(const char* s);              // Ukrainian in Latin letters (the official way)
bool isCyrillic(const char* s);
int dbSearch(const char* q, std::vector<Hit>& out, int maxn, int prefer);   // prefix search, best first; prefer = K_NL / K_UK
bool dbEntry(uint32_t id, std::string& out);          // an entry's text (see build_tolk.py)
bool dbHead(uint32_t id, int& kind, std::string& head, std::string& shortA);   // its first line
bool dbFind(int kind, const char* word, uint32_t& id);   // a word -> its entry (that exact word; this kind first)

struct Topic { std::string code, nl, uk, en; int kind = 0; std::vector<uint32_t> ids; };
extern std::vector<Topic> topics;                     // the glossary's (K_MIL) and the phrasebook's (K_PHR) topics

// ------------------------------------------------------------------ saved words: A:\TOLK\fav.txt, hist.txt
struct Saved { int kind = 0; std::string head, shortA; };
extern std::vector<Saved> favs, hist;
bool favHas(int kind, const std::string& head);
void favToggle(int kind, const std::string& head, const std::string& shortA);
void histAdd(int kind, const std::string& head, const std::string& shortA);
void savedClear(bool history);

// ------------------------------------------------------------------ getting the dictionary onto the card
enum { DS_NONE, DS_CHECKING, DS_LOADING, DS_READY, DS_FAILED };
struct DataState {
  int st = DS_NONE;
  char remote[16] = "";                               // the version on error.blue ("" = not asked yet)
  uint64_t remoteBytes = 0, need = 0, got = 0;        // need: what's still to download
  int file = 0, files = 0;
  char msg[96] = "";
  bool newer = false;                                 // error.blue has a newer dictionary
};
extern DataState ds;
void dataCheck();                                     // what's on error.blue (manifest.txt)
void dataGet();                                       // download what's missing or changed (then dbOpen)
void dataStop();
void dataDelete();
void dataTick();                                      // every loop

// ------------------------------------------------------------------ settings (C:\tolk.cfg)
struct TolkCfg {
  uint32_t magic = 0x544F4C31;
  uint8_t kb = 0;                                     // the keyboard starts in 0 Dutch (Latin), 1 Ukrainian
  uint8_t ipa = 1;                                    // show pronunciations
  uint8_t autoUpd = 1;                                // look for a newer dictionary now and then
  uint8_t big = 0;                                    // bigger letters for meanings
  uint32_t checkedAt = 0;                             // when it last looked (unix time)
};
extern TolkCfg tc;
void tcSave();

// ------------------------------------------------------------------ online (error.blue: machine translation)
void onlineAsk(const char* text, const char* from, const char* to);   // GET /api/tolk/tr
int onlineState();                                    // 0 idle, 1 asking, 2 got it, -1 failed
const char* onlineResult();

// tolk.cpp
Screen* tolkStart();
void tolkLoop();
void tolkSettingsOpen();
void tToast(const char* m);
