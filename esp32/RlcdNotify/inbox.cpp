#include "inbox.h"
#include <string.h>
#include <stdlib.h>
#include <new>

#ifdef ARDUINO
#include <Arduino.h>
static SemaphoreHandle_t mtx = nullptr;
struct Lock {
  Lock() { if (mtx) xSemaphoreTakeRecursive(mtx, portMAX_DELAY); }
  ~Lock() { if (mtx) xSemaphoreGiveRecursive(mtx); }
};
static Note* allocNotes(int n) {
  Note* p = (Note*)ps_calloc(n, sizeof(Note));
  if (!p) p = (Note*)calloc(n, sizeof(Note));
  for (int i = 0; i < n; i++) new (&p[i]) Note();
  return p;
}
#else
struct Lock { Lock() {} ~Lock() {} };
static Note* allocNotes(int n) { return new Note[n]; }
#endif

namespace inbox {

static Note* notes = nullptr;  // CAP slots; uid 0 = free
static uint32_t seqNext = 1, stampV = 1, fakeUid = 0xF0000000u;

struct App { char bundle[64]; char name[32]; };
static App apps[40];
static int appN = 0, appNext = 0;

static Event evq[16];
static int evHead = 0, evTail = 0;

static void push(uint8_t type, uint32_t uid) {
  int nx = (evTail + 1) % 16;
  if (nx == evHead) evHead = (evHead + 1) % 16;  // full: drop the oldest
  evq[evTail] = {type, uid};
  evTail = nx;
}

static void copy(char* d, size_t cap, const char* s) {
  if (!s) s = "";
  size_t n = strlen(s);
  if (n >= cap) {  // don't cut a UTF-8 character in half
    n = cap - 1;
    while (n > 0 && ((uint8_t)s[n] & 0xC0) == 0x80) n--;
  }
  memcpy(d, s, n);
  d[n] = 0;
}

void begin() {
#ifdef ARDUINO
  if (!mtx) mtx = xSemaphoreCreateRecursiveMutex();
#endif
  if (!notes) notes = allocNotes(CAP);
}

static Note* find(uint32_t uid) {
  if (!uid || !notes) return nullptr;
  for (int i = 0; i < CAP; i++)
    if (notes[i].uid == uid) return &notes[i];
  return nullptr;
}

static const char* nameOf(const char* bundle) {
  for (int i = 0; i < appN; i++)
    if (!strcmp(apps[i].bundle, bundle)) return apps[i].name;
  return nullptr;
}

// a name for apps the phone has not named (yet): Apple's own, the best-known ones, else the bundle id's last part
static void guessName(const char* b, char* out, size_t cap) {
  static const char* const KNOWN[][2] = {
    {"com.apple.MobileSMS", "Messages"}, {"com.apple.mobilephone", "Phone"}, {"com.apple.mobilemail", "Mail"},
    {"com.apple.mobilecal", "Calendar"}, {"com.apple.reminders", "Reminders"}, {"com.apple.facetime", "FaceTime"},
    {"com.apple.Health", "Health"}, {"com.apple.mobiletimer", "Clock"}, {"net.whatsapp.WhatsApp", "WhatsApp"},
    {"ph.telegra.Telegraph", "Telegram"}, {"org.whispersystems.signal", "Signal"}, {"com.burbn.instagram", "Instagram"},
    {"com.facebook.Messenger", "Messenger"}, {"com.google.Gmail", "Gmail"}, {"com.tinyspeck.chatlyio", "Slack"},
    {"com.atebits.Tweetie2", "X"}, {"com.zhiliaoapp.musically", "TikTok"}, {"com.toyopagroup.picaboo", "Snapchat"},
    {"com.microsoft.Office.Outlook", "Outlook"}, {"com.microsoft.skype.teams", "Teams"}, {"com.hammerandchisel.discord", "Discord"}};
  for (auto& k : KNOWN)
    if (!strcmp(k[0], b)) { copy(out, cap, k[1]); return; }
  const char* dot = strrchr(b, '.');
  copy(out, cap, dot && dot[1] ? dot + 1 : (b[0] ? b : "App"));
}

void clear() {
  Lock l;
  if (!notes) return;
  for (int i = 0; i < CAP; i++) notes[i] = Note();
  evHead = evTail = 0;
  stampV++;
}

void added(uint32_t uid, uint8_t cat, uint8_t flags) {
  Lock l;
  if (!notes) return;
  Note* n = find(uid);
  if (!n) {
    for (int i = 0; i < CAP && !n; i++)
      if (!notes[i].uid) n = &notes[i];
    if (!n) {  // full: the oldest goes
      Note* old = &notes[0];
      for (int i = 1; i < CAP; i++) {
        int d = strcmp(notes[i].date, old->date);
        if (d < 0 || (d == 0 && notes[i].seq < old->seq)) old = &notes[i];
      }
      n = old;
    }
    *n = Note();
    n->uid = uid;
    n->seq = seqNext++;
    n->fresh = !(flags & NF_PREEXISTING);
  }
  n->cat = cat < CAT_COUNT ? cat : CAT_OTHER;
  n->flags = flags;
  stampV++;
}

void removed(uint32_t uid) {
  Lock l;
  if (Note* n = find(uid)) {
    *n = Note();
    push(2, uid);
    stampV++;
  }
}

bool filled(uint32_t uid, const char* app, const char* title, const char* sub, const char* msg, const char* date,
            const char* pos, const char* neg) {
  Lock l;
  Note* n = find(uid);
  if (!n) return false;
  bool first = !n->ready;
  copy(n->app, sizeof n->app, app);
  const char* nm = nameOf(n->app);
  if (nm) copy(n->appName, sizeof n->appName, nm);
  else guessName(n->app, n->appName, sizeof n->appName);
  copy(n->title, sizeof n->title, title);
  copy(n->sub, sizeof n->sub, sub);
  copy(n->msg, sizeof n->msg, msg);
  copy(n->date, sizeof n->date, date);
  copy(n->pos, sizeof n->pos, pos);
  copy(n->neg, sizeof n->neg, neg);
  if (!n->title[0] && !n->msg[0]) copy(n->title, sizeof n->title, n->appName);
  n->ready = true;
  stampV++;
  bool isNew = first && n->fresh;
  if (!first && n->fresh) isNew = false;
  if (isNew) push(1, uid);
  return isNew;
}

void appName(const char* bundle, const char* name) {
  Lock l;
  if (!bundle[0] || !name[0]) return;
  App* a = nullptr;
  for (int i = 0; i < appN; i++)
    if (!strcmp(apps[i].bundle, bundle)) a = &apps[i];
  if (!a) {
    if (appN < (int)(sizeof apps / sizeof apps[0])) a = &apps[appN++];
    else { a = &apps[appNext]; appNext = (appNext + 1) % appN; }
    copy(a->bundle, sizeof a->bundle, bundle);
  }
  copy(a->name, sizeof a->name, name);
  for (int i = 0; notes && i < CAP; i++)
    if (notes[i].uid && !strcmp(notes[i].app, bundle)) copy(notes[i].appName, sizeof notes[i].appName, name);
  stampV++;
}

bool knowsApp(const char* bundle) {
  Lock l;
  return nameOf(bundle) != nullptr;
}

bool has(uint32_t uid) {
  Lock l;
  return find(uid) != nullptr;
}

bool get(uint32_t uid, Note& out) {
  Lock l;
  Note* n = find(uid);
  if (!n || !n->ready) return false;
  out = *n;
  return true;
}

void seen(uint32_t uid) {
  Lock l;
  Note* n = find(uid);
  if (n && n->fresh) { n->fresh = false; stampV++; }
}

void dropLocal(uint32_t uid) { removed(uid); }

// the ready ones in order: newest first
static int order(int* idx) {
  int k = 0;
  for (int i = 0; notes && i < CAP; i++)
    if (notes[i].uid && notes[i].ready) idx[k++] = i;
  // insertion sort (60 at most)
  for (int i = 1; i < k; i++) {
    int v = idx[i], j = i - 1;
    while (j >= 0) {
      const Note &a = notes[idx[j]], &b = notes[v];
      int d = strcmp(a.date, b.date);
      bool before = d < 0 || (d == 0 && a.seq < b.seq);  // a is older than b: b goes first
      if (!before) break;
      idx[j + 1] = idx[j];
      j--;
    }
    idx[j + 1] = v;
  }
  return k;
}

int count() {
  Lock l;
  int k = 0;
  for (int i = 0; notes && i < CAP; i++) k += notes[i].uid && notes[i].ready;
  return k;
}

int freshCount() {
  Lock l;
  int k = 0;
  for (int i = 0; notes && i < CAP; i++) k += notes[i].uid && notes[i].ready && notes[i].fresh;
  return k;
}

uint32_t stamp() { return stampV; }

int list(Note* out, int max, int from) {
  Lock l;
  int idx[CAP];
  int k = order(idx), n = 0;
  for (int i = from; i < k && n < max; i++) out[n++] = notes[idx[i]];
  return n;
}

int indexOf(uint32_t uid) {
  Lock l;
  int idx[CAP];
  int k = order(idx);
  for (int i = 0; i < k; i++)
    if (notes[idx[i]].uid == uid) return i;
  return -1;
}

uint32_t uidAt(int i) {
  Lock l;
  int idx[CAP];
  int k = order(idx);
  return i >= 0 && i < k ? notes[idx[i]].uid : 0;
}

uint32_t ringing() {
  Lock l;
  uint32_t best = 0, seq = 0;
  for (int i = 0; notes && i < CAP; i++)
    if (notes[i].uid && notes[i].ready && notes[i].cat == CAT_CALL && notes[i].seq >= seq) { best = notes[i].uid; seq = notes[i].seq; }
  return best;
}

bool takeEvent(Event& e) {
  Lock l;
  if (evHead == evTail) return false;
  e = evq[evHead];
  evHead = (evHead + 1) % 16;
  return true;
}

uint32_t fake(uint8_t cat, const char* name, const char* title, const char* sub, const char* msg, const char* date,
              bool fresh, uint8_t flags) {
  Lock l;
  uint32_t uid = ++fakeUid;
  added(uid, cat, fresh ? flags : (flags | NF_PREEXISTING));
  char bundle[64];
  copy(bundle, sizeof bundle, "test.");
  strncat(bundle, name, sizeof bundle - strlen(bundle) - 1);
  appName(bundle, name);
  filled(uid, bundle, title, sub, msg, date, cat == CAT_CALL ? "Answer" : "", cat == CAT_CALL ? "Decline" : "Clear");
  return uid;
}

}  // namespace inbox
