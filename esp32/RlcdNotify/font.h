// NOTIFY.EXE text: bitmap fonts made by tools/mkfont.py (Inter for the notifications, Oswald for the clock) with
// UTF-8 (Latin with accents, Greek, Cyrillic), simple drawn emoji (faces, hearts, thumbs up, stars, ticks; any other
// emoji becomes a small diamond), word wrap and "..." when text does not fit.
#pragma once
#include <stdint.h>

struct FtGlyph { uint16_t cp; uint8_t w, h; int8_t ox, oy; uint8_t adv; uint32_t off; };  // oy: from the top of the ascent
struct FtFont { const FtGlyph* g; int n; const uint8_t* d; int ascent, descent; };

extern const FtFont& F_CLOCK;  // Oswald 120 px: digits, ':', 'A', 'M', 'P' (digits are about 100 px high)
extern const FtFont& F_NAME;   // Inter Bold 34 (a caller's name)
extern const FtFont& F_TITLE;  // Inter Bold 23 (titles)
extern const FtFont& F_BODY;   // Inter SemiBold 19 (messages)
extern const FtFont& F_SMALL;  // Inter SemiBold 15 (app names, times)

inline int ftLineH(const FtFont& f) { return f.ascent + f.descent; }

uint32_t utf8Next(const char*& s, const char* end = nullptr);  // next code point (0 at the end or at `end`)
const FtGlyph* ftFind(const FtFont& f, uint32_t cp);           // unknown characters -> '?'
// widths and drawing; n = bytes to use (-1 = up to the end of the string). y is the top of the ascent.
int  ftWidth(const FtFont& f, const char* s, int n = -1);
int  ftDraw(const FtFont& f, int x, int y, const char* s, bool lit = true, int n = -1);  // returns the x after it
// fits in maxW (cut with "..." if not, or always when `ell`), left / centred / right at x (align -1 / 0 / 1)
void ftDrawFit(const FtFont& f, int x, int y, int maxW, const char* s, bool lit = true, int align = -1, int n = -1, bool ell = false);

// word wrap into lines of at most maxW pixels (breaks at spaces, at new lines, and inside words that are too long).
// starts/lens get each line's bytes; returns the number of lines (at most maxLines); *more = text was left over.
int  ftWrap(const FtFont& f, const char* s, int maxW, int maxLines, uint16_t* starts, uint16_t* lens, bool* more = nullptr);
// wraps and draws up to maxLines lines, the last one with "..." if the text goes on; returns the lines drawn
int  ftDrawWrapped(const FtFont& f, int x, int y, int maxW, int maxLines, int lineH, const char* s, bool lit = true,
                   int align = -1);

// small vector emoji the fonts do not have (kind from emojiKind); s = size in pixels, (x, y) its top-left
void emojiDraw(int kind, int x, int y, int s, bool lit);
