// tgfx.h: TOLK-CUBE's drawing kit (MUSIC-CUBE's mgfx with TOLK-CUBE's letters: Ukrainian, IPA, the stress mark):
// Inter letters, rounded shapes, icons, colour themes.
#pragma once
#include "../ui/ui.h"
#include <vector>
#include <string>

// ------------------------------------------------------------------ letters (tolkfont.h, Inter)
enum { MF_SMALL, MF_BODY, MF_SEMI, MF_TITLE, MF_HEAD, MF_KEY, MF_CAPS, MF_MAST, MF_ITAL, MF_SMALLR, MF_N };
int mText(const char* s, int x, int y, uint16_t c, int font, int align = 0, int alpha = 32);   // y = top of the line; align 0 left, 1 centre, 2 right; returns the width
int mWidth(const char* s, int font);
int mLineH(int font);
int mAsc(int font);
void mFit(char* s, int font, int w);                 // cut with … so it fits in w
// a combining stress mark (U+0301) is drawn over the letter before it; other combining marks are left out
int mWrap(const char* s, int font, int w, std::vector<std::string>& out);   // lines that fit in w; returns how many

// ------------------------------------------------------------------ shapes (anti-aliased where it shows)
void mTri(float x0, float y0, float x1, float y1, float x2, float y2, uint16_t c);
void mRound(int x, int y, int w, int h, int r, uint16_t c, int a32 = 32);    // filled, rounded corners
void mRoundLine(int x, int y, int w, int h, int r, uint16_t c);             // the outline
void mDisc(float cx, float cy, float r, uint16_t c, int a32 = 32);          // filled circle, soft edge
void mCircle(float cx, float cy, float r, float t, uint16_t c, int a32 = 32);   // ring, t px thick
void mBar(int x, int y, int w, int h, uint16_t top, uint16_t bottom);       // a vertical gradient
void mLineAA(float x0, float y0, float x1, float y1, uint16_t c, int a32 = 32);
void mThick(float x0, float y0, float x1, float y1, float t, uint16_t c, int a32 = 32);
uint16_t mMix(uint16_t a, uint16_t b, int k256);     // k256 of b over a
uint16_t mDim(uint16_t c, int k256);                 // darker (k256 = what stays)

// ------------------------------------------------------------------ icons (centred on cx, cy; s = about the size)
void iconPlay(int cx, int cy, int s, uint16_t c);
void iconPause(int cx, int cy, int s, uint16_t c);
void iconNext(int cx, int cy, int s, uint16_t c);
void iconPrev(int cx, int cy, int s, uint16_t c);
void iconShuffle(int cx, int cy, int s, uint16_t c);
void iconRepeat(int cx, int cy, int s, uint16_t c, bool one);
void iconSpeaker(int cx, int cy, int s, uint16_t c, int level);   // level 0 muted, 1..3 waves
void iconNote(int cx, int cy, int s, uint16_t c);
void iconBattery(int x, int y, int pct, bool charging, uint16_t c);
void iconEq(int cx, int cy, int s, uint16_t c, uint32_t t, bool moving);   // three bars dancing (the song that plays)

// ------------------------------------------------------------------ colours
enum { TH_AURORA, TH_SUNSET, TH_NEON, TH_FIRE, TH_ICE, TH_MONO, TH_N };
extern const char* const THEME_NAMES[TH_N];
void mPalette(int theme, uint16_t* pal256);          // black -> the theme's colours -> white
uint16_t mThemeCol(int theme, int k256);             // one colour along it
// the interface's own colours: an old newspaper (as NEWS-CUBE): paper and ink
#define M_BG 0xEF39                                   // #efe6cf the paper
#define M_FG 0x18C2                                   // #1c1a16 ink
#define M_DIM 0x6B0A                                  // #6b6355 grey ink
#define M_FAINT 0xB552                                // #b3a993 pale ink (rules)
#define M_CARD 0xE6B7                                 // #e0d5b9 darker paper (boxes)
#define M_RED 0xA143                                  // #a3281f red ink

// ------------------------------------------------------------------ the glow buffer: 240 x 240 brightness, shown 2x with a palette
#define INK_W 240
#define INK_H 240
extern uint8_t* ink;
bool inkReady();                                     // allocates it (PSRAM) the first time
void inkClear();
void inkFade(int keep256);                           // everything a bit darker (trails)
void inkAdd(int x, int y, int v);                    // + v, up to 255
void inkLine(float x0, float y0, float x1, float y1, int v);
void inkBlob(float x, float y, float r, int v);       // a soft round light
void inkRing(float cx, float cy, float r, int v);
void inkShow(const uint16_t* pal, int y0 = 0, int y1 = SCR_H);   // onto the screen, rows y0..y1 (screen px)
