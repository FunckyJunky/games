// pet.h: the pet itself: how it feels, what it does and how it looks on the 16x16 panel. Plain C++, no Arduino, so the
// PC draws the same (sim/petsheet.cpp).
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace pet {
typedef float Img[16][16][3];
enum Do { IDLE, WALK, EAT, PLAY, DANCE, SLEEP, WAKE, LOVE, STARTLE, NOPE, DO_N };
const char* const DO_NAMES[DO_N] = { "AWAKE", "WALKING", "EATING", "PLAYING", "DANCING", "ASLEEP", "WAKING UP", "HAPPY", "HUH?", "FULL!" };
enum Food { APPLE, COOKIE, FISH, FOOD_N };

struct Saved {                                     // kept on the board
  uint8_t ver; uint8_t x; uint16_t fed;            // fed: how often it ate; it grows with that
  float food, joy;                                 // 0-100
  int64_t born, seen;                              // UTC seconds; seen: when this was saved
  int32_t wokeDay;                                 // the day (since 1970, local) it was woken on
};
#define PET_VER 1

struct Rgb { float r, g, b; };

struct Pet {
  Saved s = { PET_VER, 0, 0, 70.f, 70.f, 0, 0, -1 };
  // from outside, every frame
  int hour = -1; int32_t day = -1;                 // local time, -1: not known
  bool music = false; float beat = 0.f;            // beats since the song began (whole number = on the beat)
  // inside
  Do now = IDLE; float t = 0.f, len = 2.f, clock = 0.f;
  float x = 7.5f, toX = 7.5f, face = 0.f;          // where it stands; face -1 left, 1 right
  uint8_t meal = APPLE; float mealX = 3.f;
  float awakeFor = 0.f;                            // woken in its sleeping time: awake this much longer (s)
  bool nap = false;                                // put to bed by hand
  float blinkAt = 2.f, lookAt = 1.f; uint32_t rnd = 0x1234567;
  bool dirty = false;                              // something worth saving

  float rand01() { rnd ^= rnd << 13; rnd ^= rnd >> 17; rnd ^= rnd << 5; return (rnd & 0xFFFFFF) / 16777216.f; }
  static float cl(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
  int stage() const { return s.fed < 8 ? 0 : s.fed < 30 ? 1 : 2; }     // baby, child, grown
  bool hungry() const { return s.food < 30.f; }
  void go(Do d, float l) { now = d; t = 0.f; len = l; }
  // its sleeping time: from 23 until its person is up (the iPhone's alarm), or 10 at the latest
  bool bedtime() const {
    if (nap) return true;
    if (hour < 0) return false;
    if (hour >= 23 || hour < 4) return true;
    return hour < 10 && s.wokeDay != day;
  }
  bool asleep() const { return now == SLEEP; }
  void rouse(float secs) { if (awakeFor < secs) awakeFor = secs; nap = false; if (hour >= 5 && hour < 12) s.wokeDay = day; }   // in the morning: up is up

  // ---- what its person does
  void feed(uint8_t kind) {
    rouse(40.f);
    if (now == EAT) return;
    if (s.food > 96.f) { go(NOPE, 1.6f); return; }
    meal = kind % FOOD_N; mealX = x > 7.5f ? 2.5f : 12.5f;
    go(EAT, 5.2f);
  }
  void play() { rouse(40.f); go(PLAY, 6.4f); }
  void stroke() { rouse(20.f); if (now != LOVE) go(LOVE, 2.6f); s.joy = cl(s.joy + 8.f, 0.f, 100.f); dirty = true; }
  void bed() { if (asleep()) { nap = false; rouse(600.f); go(WAKE, 6.f); } else { nap = true; awakeFor = 0.f; go(SLEEP, 1e9f); } }
  void notice() { if (now == IDLE || now == WALK) go(STARTLE, 1.4f); }                // a message on the phone
  void alarm() {                                                                       // the phone's alarm: good morning
    s.wokeDay = day; nap = false; dirty = true;
    if (asleep()) go(WAKE, 7.f);
  }
  // the hours it was off: hungrier, but never worse than peckish
  void away(int64_t secs) {
    if (secs <= 0) return;
    float h = secs / 3600.f;
    s.food = s.food - cl(h * 5.f, 0.f, 100.f); if (s.food < 12.f) s.food = 12.f;
    s.joy = s.joy - cl(h * 3.f, 0.f, 100.f); if (s.joy < 20.f) s.joy = 20.f;
  }

  void tick(float dt) {
    clock += dt; t += dt;
    if (awakeFor > 0.f) awakeFor -= dt;
    float slow = asleep() ? 0.25f : 1.f;
    s.food = cl(s.food - dt * slow * 100.f / 36000.f, 0.f, 100.f);
    s.joy = cl(s.joy - dt * slow * 100.f / 43200.f, 0.f, 100.f);
    if (now == DANCE) s.joy = cl(s.joy + dt * 0.4f, 0.f, 100.f);
    bool busy = now == EAT || now == PLAY || now == WAKE || now == LOVE || now == NOPE || now == STARTLE;
    if (busy && t >= len) {
      if (now == EAT) { s.food = cl(s.food + (meal == COOKIE ? 18.f : 28.f), 0.f, 100.f); s.joy = cl(s.joy + (meal == COOKIE ? 12.f : 5.f), 0.f, 100.f); s.fed++; dirty = true; go(LOVE, 1.8f); }
      else if (now == PLAY) { s.joy = cl(s.joy + 22.f, 0.f, 100.f); dirty = true; go(LOVE, 1.8f); }
      else go(IDLE, 2.f);
      busy = now == LOVE;
    }
    if (!busy) {
      if (music && !nap) { if (now != DANCE) go(DANCE, 1e9f); }
      else if (now == DANCE) go(IDLE, 2.f);
      else if (bedtime() && awakeFor <= 0.f) { if (now != SLEEP) go(SLEEP, 1e9f); }
      else if (now == SLEEP) go(WAKE, 6.f);
      else if (t >= len) {                         // what next: look about, or a stroll
        if (rand01() < 0.45f) { toX = 4.5f + rand01() * 7.f; go(WALK, fabsf(toX - x) / 3.2f + 0.01f); }
        else go(IDLE, 1.5f + rand01() * 3.5f);
      }
    }
    if (now == WALK) { float d = toX - x; face = d > 0 ? 1.f : -1.f; float st = dt * 3.2f; x = fabsf(d) <= st ? toX : x + face * st; }
    else if (now == EAT) { float want = mealX > 7.5f ? 6.f : 9.f; face = mealX > 7.5f ? 1.f : -1.f; x += (want - x) * cl(dt * 4.f, 0.f, 1.f); }
    else if (now != IDLE && now != STARTLE) x += (7.5f - x) * cl(dt * 3.f, 0.f, 1.f);
    if (now == IDLE && clock > lookAt) { float r = rand01(); face = r < 0.35f ? -1.f : r < 0.7f ? 1.f : 0.f; lookAt = clock + 0.8f + rand01() * 2.5f; }
    if (now != IDLE && now != WALK && now != EAT) face = 0.f;
    if (clock > blinkAt + 0.14f) blinkAt = clock + 1.5f + rand01() * 4.f;
  }

  // ------------------------------------------------------------------ the picture
  static void put(Img m, int px, int py, Rgb c, float a = 1.f) {
    if (px < 0 || py < 0 || px > 15 || py > 15 || a <= 0.f) return;
    if (a > 1.f) a = 1.f;
    float* p = m[py][px];
    p[0] += (c.r - p[0]) * a; p[1] += (c.g - p[1]) * a; p[2] += (c.b - p[2]) * a;
  }
  static Rgb hue(float h) {
    h = (h - floorf(h)) * 6.f; float f = h - floorf(h);
    switch ((int)h) { case 0: return { 1, f, 0 }; case 1: return { 1 - f, 1, 0 }; case 2: return { 0, 1, f };
                      case 3: return { 0, 1 - f, 1 }; case 4: return { f, 0, 1 }; default: return { 1, 0, 1 - f }; }
  }
  static void sprite(Img m, const char* const* rows, int n, int px, int py, const Rgb* pal, float a = 1.f) {
    for (int y = 0; y < n; y++) for (int c = 0; rows[y][c]; c++) if (rows[y][c] != '.') put(m, px + c, py + y, pal[rows[y][c] - 'a'], a);
  }
  static void food(Img m, uint8_t k, int px, int py, int bites) {
    static const char* const A[] = { "..ba", "caac", "caaa", ".aa." };
    static const char* const C[] = { ".aa.", "abaa", "aaba", ".aa." };
    static const char* const F[] = { "....", "a.aa", ".aab", "a.aa" };
    static const Rgb PA[] = { { 1, 0.08f, 0.1f }, { 0.1f, 0.8f, 0.1f }, { 1, 0.35f, 0.3f } };
    static const Rgb PC[] = { { 0.9f, 0.5f, 0.15f }, { 0.25f, 0.08f, 0.02f } };
    static const Rgb PF[] = { { 0.3f, 0.65f, 1 }, { 1, 1, 1 } };
    const char* const* r = k == APPLE ? A : k == COOKIE ? C : F;
    const Rgb* pal = k == APPLE ? PA : k == COOKIE ? PC : PF;
    for (int y = bites; y < 4; y++) for (int c = 0; c < 4; c++) if (r[y][c] != '.') put(m, px + c, py + y, pal[r[y][c] - 'a']);
  }
  static void heart(Img m, int px, int py, float a) {
    static const char* const H[] = { "a.a", "aaa", ".a." };
    static const Rgb P[] = { { 1, 0.1f, 0.35f } };
    sprite(m, H, 3, px, py, P, a);
  }

  // returns how bright the whole picture should be (share of the set brightness)
  float draw(Img m) {
    memset(m, 0, sizeof(Img));
    float k = 1.f, up = 0.f;                       // up: how far off the ground
    bool night = asleep();
    // ---- the room: sky and grass
    float day01 = hour < 0 ? 1.f : hour >= 8 && hour < 18 ? 1.f : hour >= 6 && hour < 21 ? 0.5f : 0.15f;
    if (night) day01 = 0.f;
    if (now == WAKE) day01 = cl(t / 4.f, 0.f, 1.f);
    for (int y = 0; y < 14; y++) for (int px = 0; px < 16; px++) {
      m[y][px][0] = 0.02f * day01; m[y][px][1] = (0.05f + 0.006f * y) * day01; m[y][px][2] = 0.05f + (0.12f + 0.006f * y) * day01;
    }
    for (int px = 0; px < 16; px++) {
      float g = 0.16f + 0.05f * ((px * 7) % 3);
      put(m, px, 14, { 0.03f, g * (0.4f + 0.6f * day01), 0.05f }); put(m, px, 15, { 0.03f, g * 0.7f * (0.4f + 0.6f * day01), 0.03f });
    }
    if (night) {                                   // moon and stars
      static const int8_t ST[][2] = { {1,2},{4,0},{7,3},{9,1},{2,6},{14,7} };
      int i = 0;
      for (auto& p : ST) put(m, p[0], p[1], { 0.7f, 0.75f, 1.f }, 0.25f + 0.25f * sinf(clock * 1.3f + i++ * 2.f));
      static const char* const MO[] = { ".aa.", "aa..", "aa..", ".aa." };
      static const Rgb PM[] = { { 1.f, 0.85f, 0.45f } };
      sprite(m, MO, 4, 12, 0, PM);
      k = 0.4f;
    }
    if (now == WAKE) {                             // the sun comes up
      float sy = 13.f - cl(t / 4.f, 0.f, 1.f) * 11.f;
      for (int y = 0; y < 14; y++) for (int px = 0; px < 16; px++) {
        float d = sqrtf((px - 13.f) * (px - 13.f) + (y - sy) * (y - sy));
        if (d < 2.3f) put(m, px, y, { 1.f, 0.75f, 0.1f }); else put(m, px, y, { 1.f, 0.35f, 0.05f }, 0.4f - d * 0.05f);
      }
      k = 0.4f + 0.6f * cl(t / 3.f, 0.f, 1.f);
    }
    float bf = beat - floorf(beat); int bn = (int)floorf(beat);
    if (now == DANCE) {                            // the dance floor
      float hit = 1.f - bf; hit *= hit;
      for (int px = 0; px < 16; px++) for (int y = 13; y < 16; y++) {
        Rgb c = hue(((px / 2 + y) * 5 + bn * 3) * 0.09f);
        float a = (((px / 2) + y + bn) & 1) ? 0.25f + 0.6f * hit : 0.12f;
        m[y][px][0] = c.r * a; m[y][px][1] = c.g * a; m[y][px][2] = c.b * a;
      }
      for (int y = 0; y < 13; y++) for (int px = 0; px < 16; px++) {   // two lights swing over the wall
        float a1 = 3.f + (13 - y) * 0.55f * sinf(beat * 0.8f) + 1.f, a2 = 12.f + (13 - y) * 0.55f * sinf(beat * 0.8f + 2.f);
        Rgb c1 = hue(bn * 0.17f), c2 = hue(bn * 0.17f + 0.5f);
        float w1 = cl(1.2f - fabsf(px - a1) * 0.6f, 0.f, 1.f) * 0.22f, w2 = cl(1.2f - fabsf(px - a2) * 0.6f, 0.f, 1.f) * 0.22f;
        m[y][px][0] = 0.02f + c1.r * w1 + c2.r * w2; m[y][px][1] = c1.g * w1 + c2.g * w2; m[y][px][2] = 0.04f + c1.b * w1 + c2.b * w2;
      }
    }

    // ---- its body: how big, how squashed, how it stands
    int st = stage();
    float rx = st == 0 ? 3.1f : st == 1 ? 3.9f : 4.7f, ry = st == 0 ? 2.8f : st == 1 ? 3.6f : 4.3f;
    float sq = 1.f + 0.03f * sinf(clock * 2.6f), cx = x;      // sq < 1: flat and wide
    bool shut = clock > blinkAt, glad = false, open = false, sad = hungry() || s.joy < 20.f;
    float arms = 0.f;                              // 0 down, 1 up
    float nod = 0.f;
    switch (now) {
      case WALK: { float h = fabsf(sinf(t * 7.f)); up = h * 1.3f; sq = 0.94f + 0.12f * h; break; }
      case EAT: if (t > 1.2f) { float b = (t - 1.2f) / 1.f; open = b - floorf(b) < 0.45f && t < 4.4f; sq = open ? 1.05f : 0.95f; glad = t > 4.4f; } break;
      case PLAY: { float p = t / 0.8f; p -= floorf(p); up = p < 0.3f ? sinf(p / 0.3f * 3.1416f) * 2.f : 0.f; sq = p > 0.9f ? 0.86f : 1.03f; glad = true; break; }
      case DANCE: {
        float s1 = (bn & 1) ? 1.f : -1.f, e = bf < 0.35f ? bf / 0.35f : 1.f;
        cx = 7.5f + s1 * (-1.8f + 3.6f * e);
        up = sinf(cl(bf * 2.f, 0.f, 1.f) * 3.1416f) * 1.6f; sq = bf > 0.8f ? 0.86f : 1.02f + 0.06f * sinf(bf * 6.28f);
        arms = (bn & 2) ? 1.f : 0.f; glad = true; break; }
      case SLEEP: sq = 0.74f + 0.05f * sinf(clock * 1.4f); shut = true; sad = false; break;
      case WAKE: open = t > 2.2f && t < 4.2f; shut = t < 4.4f; sq = t < 2.f ? 0.76f : open ? 1.14f : 1.f; arms = open ? 1.f : 0.f; glad = t > 5.f; sad = false; break;
      case LOVE: glad = true; sad = false; up = fabsf(sinf(t * 6.f)) * 1.2f; break;
      case STARTLE: up = t < 0.35f ? sinf(t / 0.35f * 3.1416f) * 3.f : 0.f; sq = 1.06f; shut = false; break;
      case NOPE: nod = sinf(t * 14.f) * 1.2f; shut = true; break;
      default: break;
    }
    ry *= sq; rx *= 1.f + (1.f - sq) * 0.6f;
    float ground = 13.9f, cy = ground - ry - up;
    Rgb body = { 0.1f, 0.88f, 0.28f };
    if (sad) body = { 0.12f, 0.5f, 0.45f };
    else if (st == 0) body = { 0.3f, 0.95f, 0.25f };
    Rgb dark = { body.r * 0.45f, body.g * 0.45f, body.b * 0.5f }, belly = { 1.f, 0.78f, 0.45f }, hornc = { 1.f, 0.7f, 0.1f };
    // feet, ears, arms behind the body
    float ex = rx * 0.55f, cxl = cx - ex, cxr = cx + ex;
    if (now != SLEEP) {
      float lift = now == WALK || now == DANCE ? 1.f : 0.f;
      put(m, (int)lroundf(cxl), (int)lroundf(ground + 0.1f - up - (lift && sinf(t * 14.f) > 0 ? 1 : 0)), { 1.f, 0.5f, 0.1f });
      put(m, (int)lroundf(cxr), (int)lroundf(ground + 0.1f - up - (lift && sinf(t * 14.f) <= 0 ? 1 : 0)), { 1.f, 0.5f, 0.1f });
    }
    int top = (int)lroundf(cy - ry);
    float droop = sad || now == SLEEP ? 1.f : 0.f;
    put(m, (int)lroundf(cxl - (droop ? 1 : 0)), top + (int)droop, body); put(m, (int)lroundf(cxr + (droop ? 1 : 0)), top + (int)droop, body);
    if (!droop) { put(m, (int)lroundf(cxl), top - 1, hornc); put(m, (int)lroundf(cxr), top - 1, hornc); }
    if (st > 0 && now != SLEEP) {
      int ay = (int)lroundf(cy + (arms > 0.f ? -1.5f : 1.f)), al = (int)ceilf(cx - rx - 1.f), ar = (int)floorf(cx + rx + 1.f);
      put(m, al, ay, body); put(m, ar, ay, body);
      if (arms > 0.f) { put(m, al, ay - 1, body); put(m, ar, ay - 1, body); }
    }
    // the body, soft at its edge, lit from the top left
    for (int y = 0; y < 16; y++) for (int px = 0; px < 16; px++) {
      float dx = (px - cx) / rx, dy = (y - cy) / ry, d = dx * dx + dy * dy;
      if (d > 1.25f) continue;
      float a = cl((1.22f - d) * 3.4f, 0.f, 1.f), l = cl(1.02f - 0.28f * (dx * 0.6f + dy), 0.55f, 1.2f);
      put(m, px, y, { body.r * l, body.g * l, body.b * l }, a);
      float bx = (px - cx) / (rx * 0.58f), by = (y - cy - ry * 0.62f) / (ry * 0.36f);
      if (bx * bx + by * by < 1.f) put(m, px, y, belly, 0.85f);
    }
    // the face
    float fx = cx + face * (st == 0 ? 0.6f : 1.f) + nod;
    int fxi = (int)floorf(fx), ey = (int)lroundf(cy - ry * 0.28f);
    Rgb ink = { 0.f, 0.f, 0.06f }, white = { 1, 1, 1 }, pink = { 1.f, 0.25f, 0.45f };
    bool big = st > 0;                             // eyes of 2 x 2; a baby's are 1 x 2
    int eyes[2] = { big ? fxi - 2 : fxi - 1, fxi + 2 };
    if (glad) {                                    // ^ ^
      for (int e : eyes) {
        put(m, e, ey, ink);
        if (big) { put(m, e + 1, ey, ink); put(m, e - 1, ey + 1, ink); put(m, e + 2, ey + 1, ink); }
      }
    } else if (shut) {
      for (int e : eyes) { put(m, e, ey + 1, ink); if (big) put(m, e + 1, ey + 1, ink); }
    } else if (big) {
      for (int i = 0; i < 2; i++) {                // white, and the pupil where it looks
        int e = eyes[i], q = face > 0.f ? 1 : face < 0.f ? 0 : i ? 0 : 1;
        for (int yy = 0; yy < 2; yy++) for (int xx = 0; xx < 2; xx++) put(m, e + xx, ey + yy, white);
        put(m, e + q, ey + 1, ink);
        if (now != STARTLE && !sad) put(m, e + q, ey, ink, 0.8f);
      }
    } else for (int e : eyes) { put(m, e, ey, ink); put(m, e, ey + 1, ink); }
    int my = ey + 2 + (st == 2 ? 1 : 0), mx = fxi; // the mouth: two dots wide, around the middle
    Rgb lip = { 0.8f, 0.03f, 0.12f }, in = { 0.4f, 0.f, 0.06f };
    if (open) { for (int xx = big ? -1 : 0; xx <= (big ? 2 : 1); xx++) for (int yy = 0; yy < 2; yy++) put(m, mx + xx, my + yy, xx < 0 || xx > 1 || !yy ? lip : in); }
    else if (glad) { put(m, mx, my, lip); put(m, mx + 1, my, lip); if (big) { put(m, mx - 1, my - 1 + (st == 2), lip); put(m, mx + 2, my - 1 + (st == 2), lip); } }
    else if (now != SLEEP) { put(m, mx, my, dark); put(m, mx + 1, my, dark); if (sad && big) { put(m, mx - 1, my + 1, dark); put(m, mx + 2, my + 1, dark); } }
    if (big && !sad && now != SLEEP) for (int e : { eyes[0] - 1, eyes[1] + 2 }) {
      float dx = (e - cx) / rx, dy = (ey + 2 - cy) / ry;
      if (dx * dx + dy * dy < 1.05f) put(m, e, ey + 2, pink, 0.75f);
    }

    // ---- what is around it
    if (now == EAT && t < 4.4f) {
      float fy = t < 0.7f ? -4.f + 14.f * (t / 0.7f) * (t / 0.7f) : 10.f;
      int bites = t < 1.6f ? 0 : (int)(t - 0.6f);
      if (bites < 4) food(m, meal, mealX > 7.5f ? 12 : 0, (int)fy, bites);
      if (t > 1.6f && t - floorf(t) > 0.6f && t - floorf(t) < 0.85f) { put(m, mealX > 7.5f ? 11 : 4, 11, { 1.f, 0.7f, 0.3f }); put(m, mealX > 7.5f ? 13 : 2, 9, { 1.f, 0.7f, 0.3f }); }
    }
    if (now == PLAY) {
      float p = t / 0.8f; int n = (int)p; p -= n; float side = (n & 1) ? 1.f : -1.f;
      float hy = cy - ry - 2.f, by = hy - 4.f * p * (1.f - p) * (hy + 0.5f), bx = 7.5f + side * sinf(p * 3.1416f) * 3.5f;
      int ix = (int)lroundf(bx), iy = (int)lroundf(by);
      put(m, ix, iy, { 1.f, 0.2f, 0.1f }); put(m, ix + 1, iy, { 1.f, 0.9f, 0.9f }); put(m, ix, iy + 1, { 1.f, 0.9f, 0.9f }); put(m, ix + 1, iy + 1, { 1.f, 0.2f, 0.1f });
    }
    if (now == LOVE) for (int i = 0; i < 2; i++) { float p = t * 0.8f + i * 0.5f; p -= floorf(p); heart(m, i ? 12 : 1, (int)(8.f - p * 9.f), 1.f - p * 0.7f); }
    if (now == SLEEP) for (int i = 0; i < 2; i++) {
      float p = clock * 0.28f + i * 0.5f; p -= floorf(p);
      static const char* const Z[] = { "aaa", ".a.", "aaa" }; static const Rgb P[] = { { 0.45f, 0.7f, 1.f } };
      sprite(m, Z, 3, (int)(8.f + p * 3.f), (int)(6.f - p * 7.f), P, (1.f - p) * 0.9f);
    }
    if (now == STARTLE) { for (int y = 0; y < 3; y++) put(m, 14, y, { 1.f, 0.8f, 0.1f }); put(m, 14, 4, { 1.f, 0.8f, 0.1f }); }
    if (now == DANCE) {                            // notes fly up
      for (int i = 0; i < 2; i++) {
        float p = beat * 0.25f + i * 0.5f; p -= floorf(p);
        static const char* const N[] = { ".aa", ".a.", "aa." }; Rgb P[] = { hue(bn * 0.13f + i * 0.4f) };
        sprite(m, N, 3, i ? 13 : 0, (int)(8.f - p * 10.f), P, 1.f - p * 0.5f);
      }
    }
    if (hungry() && (now == IDLE || now == WALK) && fmodf(clock, 4.f) < 2.4f) food(m, APPLE, x > 7.5f ? 0 : 12, 0, 0);   // it thinks of food
    return k;
  }
};
}  // namespace pet
