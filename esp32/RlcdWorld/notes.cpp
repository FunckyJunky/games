#include "notes.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace notes {

static const int CAP = 160;  // events kept
static Event ev[CAP];
static int evHead = 0, evCount = 0;
static uint32_t nextId = 1, lastFrame = 0xFFFFFFFF;
static bool on[N];
static int streak[N], evAt[N];
static float lvl[N], lastT = 0;
static char chordName[24] = "";
static float chordUntil = 0;

static const char* const PC[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

int octave(int k) { return (AudioFrame::NOTE0 + k) / 12 - 1; }
int pitchClass(int k) { return (AudioFrame::NOTE0 + k) % 12; }
void name(int k, char* out) { snprintf(out, 8, "%s%d", PC[pitchClass(k)], octave(k) % 10); }

static int newEvent(int k, float t0, float s) {
  int i = (evHead + evCount) % CAP;
  if (evCount < CAP) evCount++;
  else {  // full: the oldest goes (if it still sounded, its note lets go of it)
    for (int q = 0; q < N; q++) if (on[q] && evAt[q] == evHead) on[q] = false;
    evHead = (evHead + 1) % CAP;
  }
  ev[i] = Event();
  ev[i].k = k;
  ev[i].t0 = t0;
  ev[i].strength = s;
  ev[i].id = nextId++;
  return i;
}

static void closeAll(float t) {
  for (int k = 0; k < N; k++)
    if (on[k]) { on[k] = false; ev[evAt[k]].t1 = t; }
  for (int k = 0; k < N; k++) { streak[k] = 0; lvl[k] = 0; }
}

void update(const AudioFrame& a, float t) {
  if (a.noteFrames == lastFrame) return;
  float dtA = t - lastT;
  lastT = t;
  lastFrame = a.noteFrames;
  if (!a.live) { closeAll(t); return; }
  float s[N], e[N];
  for (int k = 0; k < N; k++) s[k] = a.note[k];
  // how much each note stands out from the semitones around it (not counting its direct neighbours)
  for (int k = 0; k < N; k++) {
    float sum = 0;
    int n = 0;
    for (int j = k - 6; j <= k + 6; j++) {
      if (j < 0 || j >= N || (j >= k - 1 && j <= k + 1)) continue;
      sum += s[j];
      n++;
    }
    e[k] = s[k] - (n ? sum / n : 0);
  }
  auto peak = [&](int k) { return (k == 0 || s[k] >= s[k - 1]) && (k == N - 1 || s[k] >= s[k + 1]); };
  // overtones: a note at k also rings at k+12, k+19, k+24, k+28, k+31; take it off them
  static const int HO[] = {12, 19, 24, 28, 31};
  static const float HW[] = {0.9f, 0.75f, 0.65f, 0.55f, 0.5f};
  for (int k = 0; k < N; k++)
    if (e[k] > 0.08f && s[k] > 0.4f && peak(k))
      for (int h = 0; h < 5; h++)
        if (k + HO[h] < N) e[k + HO[h]] -= e[k] * HW[h];
  // which notes sound: a peak that stands out (a sounding note needs less to go on), 6 at most
  bool want[N];
  int nw = 0;
  for (int k = 0; k < N; k++) {
    want[k] = peak(k) && (on[k] ? (e[k] > 0.05f && s[k] > 0.34f) : (e[k] > 0.13f && s[k] > 0.48f));
    nw += want[k];
  }
  while (nw > 6) {  // too many: the weakest goes
    int w = -1;
    for (int k = 0; k < N; k++) if (want[k] && (w < 0 || e[k] < e[w])) w = k;
    want[w] = false;
    nw--;
  }
  for (int k = 0; k < N; k++) {
    lvl[k] = e[k] > 0 ? (e[k] > 1 ? 1 : e[k]) : 0;
    streak[k] = want[k] ? streak[k] + 1 : 0;
    if (!on[k] && streak[k] >= 2) {  // twice in a row: a note (it began at the first)
      on[k] = true;
      evAt[k] = newEvent(k, t - (dtA > 0 && dtA < 0.3f ? dtA : 0.07f), s[k]);
    } else if (on[k] && !want[k]) {
      on[k] = false;
      ev[evAt[k]].t1 = t;
    }
    if (on[k] && s[k] > ev[evAt[k]].strength) ev[evAt[k]].strength = s[k];
  }
  // the chord: the pitch classes of what sounds, held against the major and minor triads
  float chroma[12] = {};
  int nOn = 0;
  for (int k = 0; k < N; k++) {
    if (on[k]) { chroma[pitchClass(k)] += 0.5f + s[k]; nOn++; }
    else if (lvl[k] > 0.08f && peak(k)) chroma[pitchClass(k)] += lvl[k];
  }
  float best = 0;
  int bestRoot = -1;
  bool bestMinor = false;
  float total = 0;
  for (int i = 0; i < 12; i++) total += chroma[i];
  for (int r = 0; r < 12; r++)
    for (int m = 0; m < 2; m++) {
      int third = (r + (m ? 3 : 4)) % 12, fifth = (r + 7) % 12;
      float in = chroma[r] * 1.1f + chroma[third] + chroma[fifth] * 0.9f;
      int present = (chroma[r] > 0.2f) + (chroma[third] > 0.2f) + (chroma[fifth] > 0.2f);
      float score = in - 0.45f * (total - chroma[r] - chroma[third] - chroma[fifth]);
      if (present >= 2 && chroma[r] > 0.2f && score > best) { best = score; bestRoot = r; bestMinor = m; }
    }
  if (bestRoot >= 0 && best > 1.0f && nOn >= 1) {
    snprintf(chordName, sizeof chordName, "%s %s", PC[bestRoot], bestMinor ? "MINOR" : "MAJOR");
    chordUntil = t + 0.8f;
  } else if (t > chordUntil) chordName[0] = 0;
}

int recent(Event* out, int max, float t, float window) {
  int n = 0;
  for (int q = 0; q < evCount && n < max; q++) {
    const Event& e = ev[(evHead + q) % CAP];
    if (e.t1 < 0 || e.t1 > t - window) out[n++] = e;
  }
  return n;
}

bool byId(uint32_t id, Event& out) {
  for (int q = evCount - 1; q >= 0; q--) {
    const Event& e = ev[(evHead + q) % CAP];
    if (e.id == id) { out = e; return true; }
    if (e.id < id) break;
  }
  return false;
}

uint32_t lastId() { return nextId - 1; }

int sounding(int* ks, int max) {
  int n = 0;
  for (int k = 0; k < N; k++) if (on[k] && n < max) ks[n++] = k;
  for (int i = 1; i < n; i++)  // strongest first
    for (int j = i; j > 0 && lvl[ks[j]] > lvl[ks[j - 1]]; j--) { int x = ks[j]; ks[j] = ks[j - 1]; ks[j - 1] = x; }
  return n;
}

float stand(int k) { return k >= 0 && k < N ? lvl[k] : 0; }
const char* chord() { return chordName; }

}  // namespace notes
