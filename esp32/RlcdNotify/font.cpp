#include "font.h"
#include <math.h>
#include <string.h>
#include "fontdata.h"
#include "gfx.h"

const FtFont& F_CLOCK = FT_CLOCK;
const FtFont& F_NAME = FT_NAME;
const FtFont& F_TITLE = FT_TITLE;
const FtFont& F_BODY = FT_BODY;
const FtFont& F_SMALL = FT_SMALL;

uint32_t utf8Next(const char*& s, const char* end) {
  if (end && s >= end) return 0;
  const uint8_t* p = (const uint8_t*)s;
  uint32_t c = p[0];
  if (!c) return 0;
  int n = 1;
  auto ok = [&](int k) { return (!end || s + k < end) && (p[k] & 0xC0) == 0x80; };
  if (c >= 0xF0 && ok(1) && ok(2) && ok(3)) { c = ((c & 7) << 18) | ((p[1] & 63) << 12) | ((p[2] & 63) << 6) | (p[3] & 63); n = 4; }
  else if (c >= 0xE0 && c < 0xF0 && ok(1) && ok(2)) { c = ((c & 15) << 12) | ((p[1] & 63) << 6) | (p[2] & 63); n = 3; }
  else if (c >= 0xC0 && c < 0xE0 && ok(1)) { c = ((c & 31) << 6) | (p[1] & 63); n = 2; }
  else if (c >= 0x80) c = 0xFFFD;  // a broken or cut-off character
  s += n;
  if (end && s > end) s = end;
  return c;
}

static const FtGlyph* findExact(const FtFont& f, uint32_t cp) {
  if (cp > 0xFFFF) return nullptr;
  int lo = 0, hi = f.n - 1;
  while (lo <= hi) {
    int m = (lo + hi) >> 1;
    if (f.g[m].cp == cp) return &f.g[m];
    if (f.g[m].cp < cp) lo = m + 1; else hi = m - 1;
  }
  return nullptr;
}

const FtGlyph* ftFind(const FtFont& f, uint32_t cp) {
  if (const FtGlyph* g = findExact(f, cp)) return g;
  if (cp == 0x2032) return ftFind(f, '\'');
  if (cp == 0x00A0 || cp == 0x2002 || cp == 0x2003 || cp == 0x2009 || cp == 0x202F) return ftFind(f, ' ');
  if (const FtGlyph* g = findExact(f, '?')) return g;
  return &f.g[0];
}

// ---------------------------------------------------------------- emoji

enum { EM_GLYPH = 0, EM_SKIP, EM_FACE, EM_LAUGH, EM_SAD, EM_HEART, EM_THUMB, EM_THUMBDN, EM_STAR, EM_CHECK, EM_CROSS,
       EM_FIRE, EM_FLAG, EM_OTHER };

static int emojiKind(uint32_t c) {
  if (c == 0xFE0F || c == 0xFE0E || c == 0x200D || c == 0x200B || c == 0x200C || c == 0x2060 || c == 0xFEFF ||
      c == 0x20E3 || (c >= 0x1F3FB && c <= 0x1F3FF) || (c >= 0xE0020 && c <= 0xE007F) || c == '\r')
    return EM_SKIP;
  if (c == 0x1F602 || c == 0x1F923 || c == 0x1F606 || c == 0x1F604 || c == 0x1F601 || c == 0x1F600 || c == 0x1F603)
    return EM_LAUGH;
  if (c == 0x1F622 || c == 0x1F62D || c == 0x1F61E || c == 0x1F614 || c == 0x2639 || c == 0x1F641 || c == 0x1F625 ||
      c == 0x1F61F || c == 0x1F616 || c == 0x1F623 || c == 0x1F629 || c == 0x1F62B || c == 0x1F97A)
    return EM_SAD;
  if ((c >= 0x1F600 && c <= 0x1F644) || (c >= 0x1F910 && c <= 0x1F92F) || (c >= 0x1F970 && c <= 0x1F97F) ||
      c == 0x263A || c == 0x1F9D0 || (c >= 0x1FAE0 && c <= 0x1FAE8))
    return EM_FACE;
  if (c == 0x2764 || c == 0x2665 || c == 0x2763 || (c >= 0x1F493 && c <= 0x1F49F) || c == 0x1F5A4 || c == 0x1F90D ||
      c == 0x1F90E || c == 0x1F9E1 || c == 0x1FA75 || c == 0x1FA76 || c == 0x1FA77 || c == 0x1F498)
    return EM_HEART;
  if (c == 0x1F44D) return EM_THUMB;
  if (c == 0x1F44E) return EM_THUMBDN;
  if (c == 0x2B50 || c == 0x2605 || c == 0x1F31F || c == 0x2728 || c == 0x1F320) return EM_STAR;
  if (c == 0x2705 || c == 0x2714 || c == 0x2611) return EM_CHECK;
  if (c == 0x274C || c == 0x2716 || c == 0x274E || c == 0x2717) return EM_CROSS;
  if (c == 0x1F525) return EM_FIRE;
  if (c >= 0x1F1E6 && c <= 0x1F1FF) return EM_FLAG;
  if ((c >= 0x1F000 && c <= 0x1FAFF) || (c >= 0x2600 && c <= 0x27BF) || (c >= 0x2B00 && c <= 0x2BFF) ||
      (c >= 0x2300 && c <= 0x23FF) || c == 0x3030 || c == 0x303D || c == 0x3297 || c == 0x3299)
    return EM_OTHER;
  return EM_GLYPH;
}

// one step through a string: a glyph, an emoji, or nothing (joiners, variation selectors, the second half of a flag)
struct Step {
  uint32_t cp = 0;
  int kind = EM_GLYPH;
  const FtGlyph* g = nullptr;
  int adv = 0;
};
struct Walker {
  const FtFont& f;
  const char* s;
  const char* end;
  bool join = false, ri = false;
  Walker(const FtFont& f_, const char* s_, int n) : f(f_), s(s_), end(n < 0 ? s_ + strlen(s_) : s_ + n) {}
  int esize() const { int e = (int)lroundf(f.ascent * 0.82f); return e < 7 ? 7 : e; }
  bool next(Step& st) {
    uint32_t c = utf8Next(s, end);
    if (!c) return false;
    st.cp = c;
    st.g = nullptr;
    st.adv = 0;
    const FtGlyph* g = (c == 0xFE0F || c == 0x200D) ? nullptr : findExact(f, c);
    int k = g ? EM_GLYPH : emojiKind(c);
    if (c == '\n' || c == '\t') { g = findExact(f, ' '); k = EM_GLYPH; }
    if (k == EM_SKIP) {
      if (c == 0x200D) join = true;
      st.kind = EM_SKIP;
      return true;
    }
    if (k >= EM_FACE) {
      bool part = join || (k == EM_FLAG && ri);  // the rest of a joined emoji, or the second letter of a flag
      ri = k == EM_FLAG && !ri;
      join = false;
      if (part) { st.kind = EM_SKIP; return true; }
      st.kind = k;
      st.adv = esize() + 2;
      return true;
    }
    join = false;
    ri = false;
    st.kind = EM_GLYPH;
    st.g = g ? g : ftFind(f, c);
    st.adv = st.g->adv;
    return true;
  }
};

static void glyphAt(const FtFont& f, const FtGlyph* g, int x, int y, bool lit) {
  const int stride = (g->w + 7) >> 3;
  const uint8_t* d = f.d + g->off;
  for (int j = 0; j < g->h; j++)
    for (int i = 0; i < g->w; i++)
      if (d[j * stride + (i >> 3)] & (0x80 >> (i & 7))) gfx::px(x + g->ox + i, y + g->oy + j, lit);
}

static bool inPoly(const float* xs, const float* ys, int n, float x, float y) {
  bool in = false;
  for (int i = 0, j = n - 1; i < n; j = i++)
    if ((ys[i] > y) != (ys[j] > y) && x < (xs[j] - xs[i]) * (y - ys[i]) / (ys[j] - ys[i]) + xs[i]) in = !in;
  return in;
}
static void fillPoly(const float* xs, const float* ys, int n, bool lit) {
  float x0 = xs[0], x1 = xs[0], y0 = ys[0], y1 = ys[0];
  for (int i = 1; i < n; i++) { x0 = fminf(x0, xs[i]); x1 = fmaxf(x1, xs[i]); y0 = fminf(y0, ys[i]); y1 = fmaxf(y1, ys[i]); }
  for (int y = (int)floorf(y0); y <= (int)ceilf(y1); y++)
    for (int x = (int)floorf(x0); x <= (int)ceilf(x1); x++)
      if (inPoly(xs, ys, n, x + 0.5f, y + 0.5f)) gfx::px(x, y, lit);
}
static void ring(float cx, float cy, float r, float w, bool lit) {
  for (int y = (int)(cy - r - 1); y <= (int)(cy + r + 1); y++)
    for (int x = (int)(cx - r - 1); x <= (int)(cx + r + 1); x++) {
      float d = hypotf(x + 0.5f - cx, y + 0.5f - cy);
      if (d <= r && d > r - w) gfx::px(x, y, lit);
    }
}
static void disc(float cx, float cy, float r, bool lit) {
  for (int y = (int)(cy - r - 1); y <= (int)(cy + r + 1); y++)
    for (int x = (int)(cx - r - 1); x <= (int)(cx + r + 1); x++)
      if (hypotf(x + 0.5f - cx, y + 0.5f - cy) <= r) gfx::px(x, y, lit);
}
static void arc(float cx, float cy, float r, float a0, float a1, float w, bool lit) {
  for (int y = (int)(cy - r - 1); y <= (int)(cy + r + 1); y++)
    for (int x = (int)(cx - r - 1); x <= (int)(cx + r + 1); x++) {
      float dx = x + 0.5f - cx, dy = y + 0.5f - cy, d = hypotf(dx, dy);
      if (d > r || d <= r - w) continue;
      float a = atan2f(dy, dx);
      if (a >= a0 && a <= a1) gfx::px(x, y, lit);
    }
}
static void thick(float x0, float y0, float x1, float y1, float w, bool lit) {
  float minx = fminf(x0, x1) - w, maxx = fmaxf(x0, x1) + w, miny = fminf(y0, y1) - w, maxy = fmaxf(y0, y1) + w;
  float dx = x1 - x0, dy = y1 - y0, L2 = dx * dx + dy * dy;
  for (int y = (int)miny; y <= (int)maxy; y++)
    for (int x = (int)minx; x <= (int)maxx; x++) {
      float px = x + 0.5f - x0, py = y + 0.5f - y0;
      float t = L2 > 0 ? (px * dx + py * dy) / L2 : 0;
      t = t < 0 ? 0 : (t > 1 ? 1 : t);
      if (hypotf(px - t * dx, py - t * dy) <= w * 0.5f) gfx::px(x, y, lit);
    }
}

void emojiDraw(int kind, int x, int y, int s, bool lit) {
  const float S = (float)s, cx = x + S * 0.5f, cy = y + S * 0.5f, lw = S >= 22 ? 2.5f : (S >= 14 ? 1.8f : 1.2f);
  switch (kind) {
    case EM_FACE: case EM_LAUGH: case EM_SAD: {
      ring(cx, cy, S * 0.5f, lw, lit);
      float ex = S * 0.17f, ey = S * 0.13f, er = fmaxf(1.0f, S * 0.07f);
      disc(cx - ex, cy - ey, er, lit);
      disc(cx + ex, cy - ey, er, lit);
      if (kind == EM_LAUGH) {  // a wide open mouth
        for (int yy = (int)cy; yy <= (int)(cy + S * 0.3f); yy++)
          for (int xx = (int)(cx - S * 0.3f); xx <= (int)(cx + S * 0.3f); xx++)
            if (hypotf(xx + 0.5f - cx, (yy + 0.5f - cy) * 1.0f) <= S * 0.3f && yy + 0.5f >= cy + S * 0.04f) gfx::px(xx, yy, lit);
      } else if (kind == EM_SAD) {
        arc(cx, cy + S * 0.42f, S * 0.24f, -2.6f, -0.55f, lw, lit);
      } else {
        arc(cx, cy, S * 0.3f, 0.45f, 2.7f, lw, lit);
      }
      break;
    }
    case EM_HEART: {
      float r = S * 0.25f;
      disc(cx - r * 0.95f, y + S * 0.33f, r, lit);
      disc(cx + r * 0.95f, y + S * 0.33f, r, lit);
      float xs[] = {cx - S * 0.47f, cx + S * 0.47f, cx}, ys[] = {y + S * 0.42f, y + S * 0.42f, y + S * 0.92f};
      fillPoly(xs, ys, 3, lit);
      break;
    }
    case EM_THUMB: case EM_THUMBDN: {
      bool dn = kind == EM_THUMBDN;
      auto Y = [&](float v) { return dn ? y + S - v * S : y + v * S; };
      // fist
      for (int yy = (int)(dn ? y + S * 0.08f : y + S * 0.42f); yy < (int)(dn ? y + S * 0.58f : y + S * 0.92f); yy++)
        for (int xx = (int)(x + S * 0.3f); xx < (int)(x + S * 0.9f); xx++) gfx::px(xx, yy, lit);
      gfx::fill((int)(x + S * 0.08f), (int)fminf(Y(0.45f), Y(0.9f)), (int)fmaxf(2, S * 0.18f), (int)(S * 0.45f), lit);  // the cuff
      thick(x + S * 0.42f, Y(0.45f), x + S * 0.52f, Y(0.08f), fmaxf(2.5f, S * 0.22f), lit);                     // the thumb
      for (int k = 1; k < 3; k++)  // finger lines
        gfx::fill((int)(x + S * 0.55f), (int)(dn ? y + S * (0.58f - k * 0.16f) : y + S * (0.42f + k * 0.16f)), (int)(S * 0.35f), 1, !lit);
      break;
    }
    case EM_STAR: {
      float xs[10], ys[10];
      for (int i = 0; i < 10; i++) {
        float a = -1.5708f + i * 0.6283f, r = (i & 1) ? S * 0.22f : S * 0.52f;
        xs[i] = cx + r * cosf(a);
        ys[i] = cy + S * 0.04f + r * sinf(a);
      }
      fillPoly(xs, ys, 10, lit);
      break;
    }
    case EM_CHECK:
      thick(x + S * 0.12f, y + S * 0.52f, x + S * 0.4f, y + S * 0.82f, fmaxf(2.5f, S * 0.18f), lit);
      thick(x + S * 0.4f, y + S * 0.82f, x + S * 0.9f, y + S * 0.18f, fmaxf(2.5f, S * 0.18f), lit);
      break;
    case EM_CROSS:
      thick(x + S * 0.18f, y + S * 0.18f, x + S * 0.82f, y + S * 0.82f, fmaxf(2.5f, S * 0.18f), lit);
      thick(x + S * 0.82f, y + S * 0.18f, x + S * 0.18f, y + S * 0.82f, fmaxf(2.5f, S * 0.18f), lit);
      break;
    case EM_FIRE: {
      disc(cx, y + S * 0.64f, S * 0.32f, lit);
      float xs[] = {cx - S * 0.32f, cx + S * 0.1f, cx + S * 0.32f}, ys[] = {y + S * 0.62f, y + S * 0.02f, y + S * 0.62f};
      fillPoly(xs, ys, 3, lit);
      disc(cx, y + S * 0.72f, S * 0.12f, !lit);
      break;
    }
    case EM_FLAG:
      gfx::fill((int)(x + S * 0.12f), (int)(y + S * 0.08f), (int)fmaxf(1, lw), (int)(S * 0.88f), lit);
      gfx::fill((int)(x + S * 0.12f), (int)(y + S * 0.1f), (int)(S * 0.76f), (int)(S * 0.48f), lit);
      break;
    default: {
      float xs[] = {cx, cx + S * 0.36f, cx, cx - S * 0.36f}, ys[] = {cy - S * 0.36f, cy, cy + S * 0.36f, cy};
      fillPoly(xs, ys, 4, lit);
      break;
    }
  }
}

// ---------------------------------------------------------------- text

int ftWidth(const FtFont& f, const char* s, int n) {
  Walker w(f, s, n);
  Step st;
  int x = 0;
  while (w.next(st)) x += st.adv;
  return x;
}

static void drawStep(const FtFont& f, const Walker& w, const Step& st, int x, int y, bool lit) {
  if (st.kind == EM_GLYPH) glyphAt(f, st.g, x, y, lit);
  else if (st.kind > EM_SKIP) {
    int e = w.esize();
    emojiDraw(st.kind, x + 1, y + f.ascent - e, e, lit);
  }
}

int ftDraw(const FtFont& f, int x, int y, const char* s, bool lit, int n) {
  Walker w(f, s, n);
  Step st;
  while (w.next(st)) {
    drawStep(f, w, st, x, y, lit);
    x += st.adv;
  }
  return x;
}

void ftDrawFit(const FtFont& f, int x, int y, int maxW, const char* s, bool lit, int align, int n, bool ell) {
  int wAll = ftWidth(f, s, n);
  if (wAll <= maxW && !ell) {
    int x0 = align < 0 ? x : (align == 0 ? x - wAll / 2 : x - wAll);
    ftDraw(f, x0, y, s, lit, n);
    return;
  }
  const char* E = "\xE2\x80\xA6";  // the ellipsis
  const int dots = ftWidth(f, E);
  // how much fits before the "..."
  Walker w(f, s, n);
  Step st;
  int used = 0, keep = 0, lastNonSpace = 0, lastNonSpaceW = 0;
  while (true) {
    const char* before = w.s;
    if (!w.next(st)) break;
    if (used + st.adv > maxW - dots) break;
    used += st.adv;
    keep = (int)(w.s - s);
    if (st.cp != ' ') { lastNonSpace = keep; lastNonSpaceW = used; }
    (void)before;
  }
  keep = lastNonSpace;
  used = lastNonSpaceW;
  int total = used + dots;
  int x0 = align < 0 ? x : (align == 0 ? x - total / 2 : x - total);
  int xe = ftDraw(f, x0, y, s, lit, keep);
  ftDraw(f, xe, y, E, lit);
}

int ftWrap(const FtFont& f, const char* s, int maxW, int maxLines, uint16_t* starts, uint16_t* lens, bool* more) {
  const int N = (int)strlen(s);
  int lines = 0, pos = 0;
  if (more) *more = false;
  while (pos < N) {
    // skip spaces at the start of a line (not new lines: an empty line stays)
    while (pos < N && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\r')) pos++;
    if (pos >= N) break;
    if (lines >= maxLines) { if (more) *more = true; break; }
    Walker w(f, s + pos, N - pos);
    Step st;
    int x = 0, lastBreak = -1, end = 0;
    bool hard = false;
    while (true) {
      const char* before = w.s;
      if (!w.next(st)) { end = N - pos; break; }
      int at = (int)(before - (s + pos));
      if (st.cp == '\n') { end = at; hard = true; break; }
      if (x + st.adv > maxW && st.cp != ' ') {
        end = lastBreak > 0 ? lastBreak : (at > 0 ? at : (int)(w.s - (s + pos)));
        break;
      }
      x += st.adv;
      if (st.cp == ' ' || st.cp == '-' || st.cp == '/' || st.cp == 0x2014 || st.cp == 0x2013)
        lastBreak = st.cp == ' ' ? at : (int)(w.s - (s + pos));
    }
    int len = end;
    while (len > 0 && (s[pos + len - 1] == ' ')) len--;
    starts[lines] = (uint16_t)pos;
    lens[lines] = (uint16_t)len;
    lines++;
    pos += end + (hard ? 1 : 0);
  }
  return lines;
}

int ftDrawWrapped(const FtFont& f, int x, int y, int maxW, int maxLines, int lineH, const char* s, bool lit, int align) {
  if (maxLines > 24) maxLines = 24;
  uint16_t st[24], ln[24];
  bool more = false;
  int n = ftWrap(f, s, maxW, maxLines, st, ln, &more);
  for (int i = 0; i < n; i++) {
    bool last = i == n - 1 && more;
    int ax = align < 0 ? x : (align == 0 ? x + maxW / 2 : x + maxW);
    ftDrawFit(f, ax, y + i * lineH, maxW, s + st[i], lit, align, ln[i], last);
  }
  return n;
}
