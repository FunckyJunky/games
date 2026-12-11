// scenes2.h: five more music scenes for the 16x16 panel (MUSIC MATRIX 1.2), drawn into outBuf with music.h's helpers:
//   RIPPLE  a pond: a drop on every beat, rain in between when it's wild, the letter falls in on every bar
//   RAIN    streams of light rain down; where they cross the letter it freezes into it
//   FLOW    particles stream through a turning flow field, leaving trails, and gather into the letter every bar
//   KNOT    a 3D torus knot of light; the word picks its loops, every two bars it folds into the next knot   (3D)
//   LAVA    a lava lamp of glossy 3D blobs, one per letter of the word; the letter glows inside on the bar    (3D)
// Light on the C3 (no FPU): a sine table for the knot, whole-number waves for the pond, the trails as bytes.
// Their state is in scenes2_state.h (MusicView's union: all zero when a scene starts).
#pragma once

static float s2Sin[257];
static bool s2Ready = false;
static void s2Init() {
  if (s2Ready) return;
  for (int i = 0; i <= 256; i++) s2Sin[i] = sinf(i * 6.2831853f / 256.f);
  s2Ready = true;
}
static inline float fsin(float a) {
  float t = a * 40.743665f;                           // 256 / 2 pi
  int32_t i = ifloor(t);
  float f = t - (float)i;
  i &= 255;
  return s2Sin[i] + (s2Sin[i + 1] - s2Sin[i]) * f;
}
static inline float fcos(float a) { return fsin(a + 1.5707963f); }

// the letter as a 16x16 mask, in the middle (where letterPixels puts it); the number of its pixels
static int s2Mask(int g, uint8_t m[H][W]) {
  memset(m, 0, H * W);
  if (g < 0) return 0;
  int r0, r1;
  glyphRows(g, r0, r1);
  int ox = 8 - (FONT[g].x0 + FONT[g].w / 2), oy = 8 - (r0 + (r1 - r0 + 1) / 2), n = 0;
  for (int r = r0; r <= r1; r++)
    for (int c = FONT[g].x0; c < FONT[g].x0 + FONT[g].w; c++) {
      int x = c + ox, y = r + oy;
      if (x >= 0 && x < W && y >= 0 && y < H && glyphBit(g, c, r)) { m[y][x] = 1; n++; }
    }
  return n;
}
static inline int16_t s2Clamp16(int v) { return (int16_t)(v > 24000 ? 24000 : v < -24000 ? -24000 : v); }

// ---------- RIPPLE ----------
static void ripDrop(int16_t (*A)[W + 2], int x, int y, float amp) {   // x, y: 1..16 (the buffer has a border)
  int a = (int)amp;
  for (int dy = -1; dy <= 1; dy++)
    for (int dx = -1; dx <= 1; dx++) {
      int xx = x + dx, yy = y + dy;
      if (xx < 1 || xx > W || yy < 1 || yy > H) continue;
      A[yy][xx] = s2Clamp16(A[yy][xx] + ((dx || dy) ? a / 3 : a));
    }
}
void drawRipple(float dt) {
  S2Rip &R = mv.u.rip;
  int16_t (*A)[W + 2] = R.cur ? R.b : R.a, (*B)[W + 2] = R.cur ? R.a : R.b;   // A: now, B: the step before
  float amp = 1500.f * (0.55f + 0.45f * fminf(mv.energy, 1.6f));
  if (mv.beatNow) {
    if ((mv.beatIdx & 3) == 0 && mv.letter >= 0) {     // the bar: the letter falls in, all of it at once
      s2Mask(mv.letter, R.mask);
      for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
          if (R.mask[y][x]) A[y + 1][x + 1] = s2Clamp16(A[y + 1][x + 1] + (int)(amp * 0.6f));
      R.splash = 1.f;                                  // it flashes up as it hits the water
    } else ripDrop(A, 3 + rndi(11), 3 + rndi(11), amp);
  }
  R.rain += dt * (mv.energy - 0.6f) * 5.f;             // rain between the beats when it's wild
  if (R.rain < 0.f) R.rain = 0.f;
  while (R.rain > 1.f) { R.rain -= 1.f; ripDrop(A, 1 + rndi(16), 1 + rndi(16), amp * 0.22f); }
  R.acc += dt * 30.f;                                  // the water moves 30 steps a second
  int steps = (int)R.acc;
  R.acc -= steps;
  if (steps > 3) steps = 3;
  while (steps-- > 0) {
    for (int y = 1; y <= H; y++)
      for (int x = 1; x <= W; x++) {
        int v = ((A[y - 1][x] + A[y + 1][x] + A[y][x - 1] + A[y][x + 1]) >> 1) - B[y][x];
        B[y][x] = s2Clamp16(v - (v >> 5));             // and calms down a little each step
      }
    R.cur ^= 1;
    int16_t (*T)[W + 2] = A; A = B; B = T;
  }
  R.splash *= expf(-dt * 4.5f);
  // deep water; the crests light up in the song's colours, the troughs go dark; light glints off the steep slopes
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      float h = A[y + 1][x + 1] * (1.f / 1600.f);
      float sl = (A[y + 1][x] - A[y + 1][x + 2] + A[y][x + 1] - A[y + 2][x + 1]) * (1.f / 1300.f);
      Col c = mtone(0.58f + x * 0.008f + y * 0.006f, 0.06f);
      if (h > 0.f) c = cadd(c, mtone(0.12f + h * 0.2f, clamp01(h) * 0.85f));
      else c = cmul(c, clamp01(1.f + h));
      float g = clamp01((sl - 0.2f) * 1.25f);
      g *= g;
      c = cadd(c, col(g * 0.8f, g * 0.85f, g * 0.95f));
      if (R.splash > 0.02f && R.mask[y][x]) c = cadd(c, cadd(mtone(0.1f, R.splash * 0.8f), col(R.splash * 0.3f, R.splash * 0.3f, R.splash * 0.3f)));
      outBuf[y][x] = c;
    }
}

// ---------- RAIN ----------
void drawRain(float dt) {
  S2Rain &R = mv.u.rain;
  if (!R.init) {
    for (int x = 0; x < W; x++) { R.hy[x] = -frand() * 18.f; R.sp[x] = 7.f + frand() * 7.f; R.len[x] = 3 + rndi(7); }
    R.g = -2;
    R.init = 1;
  }
  if (mv.letter != R.g) { R.g = mv.letter; s2Mask(mv.letter, R.mask); }
  float sp = mv.speedF * (0.55f + 0.45f * mv.tempo) * (1.f + 1.4f * mv.kick);
  if (mv.beatNow)                                      // the beat: new streams start at the top
    for (int k = 0; k < 2 + (int)(2.f * mv.energy); k++) {
      int x = rndi(W);
      if (R.hy[x] - R.len[x] > 4.f) { R.hy[x] = -frand(); R.sp[x] = 8.f + frand() * 8.f; }
    }
  float fade = expf(-dt * (mv.letter < 0 ? 6.f : 2.2f));
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) R.lit[y][x] = (uint8_t)(R.lit[y][x] * fade);
  for (int x = 0; x < W; x++) {
    R.hy[x] += R.sp[x] * sp * dt;
    if (R.hy[x] - R.len[x] > H) { R.hy[x] = -frand() * 8.f; R.sp[x] = 6.f + frand() * 8.f; R.len[x] = 3 + rndi(8); }
    int hy = (int)floorf(R.hy[x]);
    for (int k = 0; k <= R.len[x]; k++) {              // a white-hot head, a tail in the song's colours
      int y = hy - k;
      if (y < 0 || y >= H) continue;
      if (k <= 1 && R.mask[y][x]) R.lit[y][x] = 255;   // where it crosses the letter, the letter freezes
      float b = 1.f - (float)k / (R.len[x] + 1);
      Col c = mtone(0.3f + x * 0.02f + y * 0.01f, b * b * 0.7f);
      if (k == 0) c = cmix(c, col(0.85f, 1.f, 0.9f), 0.6f);
      addPx(x, y, c);
    }
  }
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++)
      if (R.lit[y][x] > 3) {
        float v = R.lit[y][x] / 255.f;
        addPx(x, y, cadd(mtone(0.05f, v * (0.75f + 0.5f * mv.kick)), col(v * 0.3f, v * 0.3f, v * 0.3f)));
      }
}

// ---------- FLOW ----------
void drawFlow(float dt) {
  S2Flow &F = mv.u.flow;
  if (!F.init) {
    for (int i = 0; i < FLOW_N; i++) { F.px[i] = frand() * 15.f; F.py[i] = frand() * 15.f; }
    F.init = 1;
  }
  if (mv.beatNow && (mv.beatIdx & 3) == 0 && mv.letter >= 0) {   // the bar: they gather into the letter
    uint8_t m[H][W];
    s2Mask(mv.letter, m);
    F.nT = 0;
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++)
        if (m[y][x] && F.nT < FLOW_N) { F.tx[F.nT] = (int8_t)x; F.ty[F.nT] = (int8_t)y; F.nT++; }
    F.gather = F.nT ? 1.f : 0.f;
  }
  if (mv.beatNow && (mv.beatIdx & 3) == 2) F.gather = 0.f;      // two beats later: off they go again
  uint16_t keep = (uint16_t)(256.f * expf(-dt * 2.6f));         // the trails fade
  uint8_t *tp = &F.trail[0][0][0];
  for (int i = 0; i < H * W * 3; i++) tp[i] = (uint8_t)((tp[i] * keep) >> 8);
  float z = mv.mt * 0.22f, sp = (2.f + 6.f * mv.kick) * mv.speedF * (0.6f + 0.4f * mv.tempo);
  for (int i = 0; i < FLOW_N; i++) {
    float ang = noise2(F.px[i] * 0.16f + 7.3f, F.py[i] * 0.16f + z) * 12.566f;   // the field turns slowly
    float vx = fcos(ang) * sp, vy = fsin(ang) * sp;
    if (F.gather > 0.f && F.nT) {
      int t = i % F.nT;
      vx = vx * (1.f - F.gather) + (F.tx[t] - F.px[i]) * 7.f * F.gather;
      vy = vy * (1.f - F.gather) + (F.ty[t] - F.py[i]) * 7.f * F.gather;
    }
    F.px[i] += vx * dt;
    F.py[i] += vy * dt;
    if (F.px[i] < -1.f || F.px[i] > 16.f || F.py[i] < -1.f || F.py[i] > 16.f) { F.px[i] = frand() * 15.f; F.py[i] = frand() * 15.f; }
    Col c = mtone(i * 0.011f + mv.mt * 0.04f, 1.f);
    float fx = floorf(F.px[i]), fy = floorf(F.py[i]), ax = F.px[i] - fx, ay = F.py[i] - fy;
    int ix = (int)fx, iy = (int)fy;
    const float wq[4] = { (1.f - ax) * (1.f - ay), ax * (1.f - ay), (1.f - ax) * ay, ax * ay };
    for (int q = 0; q < 4; q++) {                    // into the trail, shared over the 4 pixels round it
      int xx = ix + (q & 1), yy = iy + (q >> 1);
      if (xx < 0 || xx >= W || yy < 0 || yy >= H) continue;
      float w = wq[q] * 55.f * (1.f - 0.6f * F.gather);   // gathered, they pile up: less each
      uint8_t *p = F.trail[yy][xx];
      int r = p[0] + (int)(c.r * w), g = p[1] + (int)(c.g * w), b = p[2] + (int)(c.b * w);
      p[0] = (uint8_t)(r > 255 ? 255 : r); p[1] = (uint8_t)(g > 255 ? 255 : g); p[2] = (uint8_t)(b > 255 ? 255 : b);
    }
  }
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      const uint8_t *p = F.trail[y][x];
      outBuf[y][x] = col(p[0] * (0.9f / 255.f), p[1] * (0.9f / 255.f), p[2] * (0.9f / 255.f));
    }
  for (int i = 0; i < FLOW_N; i += 2) splat(F.px[i], F.py[i], col(0.1f, 0.1f, 0.1f));   // the heads glint
}

// ---------- KNOT ----------
static const uint8_t KNOTS[][2] = { {2, 3}, {2, 5}, {3, 4}, {3, 5}, {2, 7}, {3, 7}, {4, 5}, {5, 6}, {3, 8} };   // (p, q)
#define KNOT_N 9
static inline void knotPt(int p, int q, float t, float *o) {   // round the ring p times, through it q times
  float r = 1.f + 0.42f * fcos(q * t);
  o[0] = r * fcos(p * t);
  o[1] = r * fsin(p * t);
  o[2] = 0.42f * fsin(q * t);
}
void drawKnot(float dt) {
  S2Knot &K = mv.u.knot;
  uint32_t wh = mv.nW ? mv.wHash[mv.wi] : mv.songHash;
  if (!K.init) {
    int k = (int)((wh >> 5) % KNOT_N);
    K.pA = K.pB = KNOTS[k][0]; K.qA = K.qB = KNOTS[k][1];
    K.morph = 1.f;
    K.init = 1;
  }
  if (mv.beatNow && (mv.beatIdx & 7) == 0) {           // every two bars: it folds into another knot
    K.pA = K.pB; K.qA = K.qB;
    int k = (int)((hash32(wh + (uint32_t)mv.beatIdx) >> 7) % KNOT_N);
    if (KNOTS[k][0] == K.pA && KNOTS[k][1] == K.qA) k = (k + 1) % KNOT_N;
    K.pB = KNOTS[k][0]; K.qB = KNOTS[k][1];
    K.morph = 0.f;
  }
  K.morph = fminf(1.f, K.morph + dt * mv.bpm / 60.f * 0.5f);   // over two beats
  float m = K.morph * K.morph * (3.f - 2.f * K.morph);
  float spin = (0.5f + 1.6f * mv.kick) * mv.speedF;
  K.ay += dt * spin;
  K.ax += dt * spin * 0.43f;
  float cy = fcos(K.ay), sy = fsin(K.ay), cx = fcos(K.ax), sx = fsin(K.ax);
  float pulse = 1.f + 0.13f * mv.kick, lead = mv.phase;   // it swells on the beat; a hot spot runs round it
  const int N = 150;
  for (int i = 0; i < N; i++) {
    float t = i * (6.2831853f / N), a[3], b[3];
    knotPt(K.pA, K.qA, t, a);
    knotPt(K.pB, K.qB, t, b);
    float x = a[0] + (b[0] - a[0]) * m, y = a[1] + (b[1] - a[1]) * m, z = a[2] + (b[2] - a[2]) * m;
    float x1 = x * cy + z * sy, z1 = -x * sy + z * cy;           // turned round the vertical
    float y1 = y * cx - z1 * sx, z2 = y * sx + z1 * cx;          // and tipped
    float s = 4.3f * pulse * 3.2f / (3.2f + z2);
    float depth = clamp01(0.6f - z2 * 0.4f);                     // nearer: brighter
    Col c = mtone((float)i / N + mv.mt * 0.03f, 0.12f + 0.4f * depth);
    float d = fabsf((float)i / N - lead);
    if (d > 0.5f) d = 1.f - d;
    if (mv.playing && d < 0.06f) { float hot = (1.f - d / 0.06f) * fminf(mv.kick, 1.2f) * 0.8f; c = cadd(c, col(hot, hot, hot)); }
    splat(7.5f + x1 * s, 7.5f + y1 * s, c);
  }
}

// ---------- LAVA ----------
void drawLava(float dt) {
  S2Lava &L = mv.u.lava;
  int n = mv.nW ? mv.wLen[mv.wi] : 4;                  // a blob for every letter of the word (3 to 7)
  n = n < 3 ? 3 : n > 7 ? 7 : n;
  if (!L.init) {
    for (int i = 0; i < 8; i++) { L.ph[i] = frand() * 6.283f; L.r[i] = 2.f; }
    L.init = 1;
  }
  if (mv.beatNow && (mv.beatIdx & 3) == 0 && mv.letter >= 0) { s2Mask(mv.letter, L.mask); L.imprint = 1.f; }
  L.imprint *= expf(-dt * mv.bpm / 60.f * 0.55f);
  float bx[8], by[8], r2[8];
  float sp = mv.speedF * (0.35f + 0.25f * mv.tempo);
  for (int i = 0; i < n; i++) {
    L.ph[i] += dt * sp * (0.55f + 0.13f * i);
    float rr = 1.75f + 0.4f * fsin(L.ph[i] * 1.7f + i);
    rr *= 1.f + 0.28f * mv.kick * (((i + mv.beatIdx) % 3) == 0 ? 1.f : 0.4f);   // the beat swells them, one more than the others
    L.r[i] += (rr - L.r[i]) * fminf(1.f, dt * 10.f);
    r2[i] = L.r[i] * L.r[i];
    bx[i] = 7.5f + 5.2f * fsin(L.ph[i] * 0.61f + i * 1.9f);
    by[i] = 7.5f + 6.3f * fsin(L.ph[i] + i * 2.3f);    // up the lamp and down again
  }
  float imp = L.imprint > 0.02f ? L.imprint : 0.f;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      float f = 0.f, gx = 0.f, gy = 0.f;
      for (int i = 0; i < n; i++) {
        float dx = x - bx[i], dy = y - by[i], inv = 1.f / (dx * dx + dy * dy + 0.6f), w = r2[i] * inv;
        f += w; gx += w * inv * dx; gy += w * inv * dy;
      }
      bool inL = imp > 0.f && L.mask[y][x];
      if (inL) f += 1.3f * imp;
      Col c;
      if (f < 1.f) c = mtone(0.62f, 0.03f + 0.15f * f * f);    // the glow round the wax
      else {
        float lit = clamp01(0.45f - (gx + gy) * 1.f);             // lit from the top left
        float spec = lit * lit; spec *= spec; spec *= spec; spec *= 0.65f;
        float core = clamp01((f - 1.f) * 0.6f);
        c = mtone(0.04f + core * 0.12f, 0.3f + 0.45f * lit + 0.2f * core);
        if (f < 1.3f) c = cadd(c, mtone(0.2f, (1.3f - f) * 1.4f));   // a bright rim
        c = cadd(c, col(spec * 0.7f, spec * 0.7f, spec * 0.7f));
      }
      if (inL) c = cadd(c, col(0.35f * imp, 0.3f * imp, 0.22f * imp));
      outBuf[y][x] = c;
    }
}
