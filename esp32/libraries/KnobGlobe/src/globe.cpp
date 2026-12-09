// globe.cpp: one pixel at a time, a lit sphere with a map on it. See globe.h.
//
// For every pixel of the round screen: the point on the sphere under it (view space: x right, y up, z towards you),
// tilted into the globe's frame, then longitude (fast atan2) and latitude (fast acos) pick the texel. Light: the sun's
// angle to the surface (Lambert for the Earth, a flatter Lommel-Seeliger-like law for the Moon so the full moon looks
// like the real one), plus relief: tex.bin stores the height map's slopes pre-divided by cos(lat), so the bumped
// lighting is two multiply-adds per pixel. Earth also gets ocean glints, clouds, city lights on the night side and a
// blue atmosphere at the edge, which glows when the sun is behind the globe.
//
// Speed (the knob has no hardware divide or square root, and only 16 float registers), per row:
//   pass 1  geometry. Exact every 4th pixel; in the smooth middle of the globe everything in between is linear, so
//           those pixels are a few additions. Results go to small per-row arrays.
//   pass 2  shading, mostly in integers, with tables for everything that only depends on the sun angle.
#pragma GCC optimize("O2")
#pragma GCC optimize("fast-math")
#include "globe.h"
#include <math.h>
#include <string.h>

#ifdef ARDUINO
#include <esp_attr.h>
#define HOT IRAM_ATTR
#define FAST DRAM_ATTR
#else
#define HOT
#define FAST
#endif
#define AI __attribute__((always_inline)) inline

namespace globe {

static const uint16_t *ecol;
static const uint32_t *eaux;
static const uint32_t *mtex;
static float eBA, eBB, mBA, mBB;

static constexpr float PI = 3.14159265f;
static constexpr float HALO = 8.0f;             // atmosphere ring outside the Earth, pixels
static constexpr float KU = 2048.0f / (2 * PI);  // radians -> texel columns (2048 grid)
static constexpr float KV = 1024.0f / PI;        // radians -> texel rows (1024 grid)

static struct {
  float R, invR;
  float cT, sT;
  float Lx, Ly, Lz, Lqx, Lqy, Lqz;   // sun: view space, and tilted into the globe's frame
  float Hx, Hy, Hz;                  // half vector for the ocean glint
  float sdx, sdy, bk;                // sun direction across the screen, and how far behind the globe it is
  float uOff;
  Body body, other;
  bool morphing;
  float morphC, seam;
  float halo;                        // Earth's atmosphere ring, 0..1
  float flare, fx, fy;               // sunrise flare
  float edge;                        // r^2 beyond which a pixel is part edge
  bool fast;                         // shade every other pixel, blend the ones between
  int aR, aG, aB, hR, hG, hB;        // atmosphere haze and ring colours
  int flick;                         // lava glow x256
  int ruin;                          // dust x256
} F;

// ---------- tables ----------
// by sun angle d (-1..1, 512 steps): dayS | night lights << 8 | cloud light << 16 | atmosphere light << 24
static uint32_t FAST lutA[513];
// by d: twilight colour x texel scale per channel: r (11 bits) | g (10 bits) << 11 | b (11 bits) << 21
static uint32_t FAST lutT[513];
// by vz (0..1, 256 steps): how much atmosphere you look through near the edge, x256
static uint16_t FAST lutRim[257];

static inline float clamp01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }

static void makeTables() {
  for (int i = 0; i <= 512; i++) {
    const float d = i / 256.0f - 1.0f;
    const int dayS = (int)(clamp01((d + 0.06f) * 7.0f) * 255);
    const int nf = (int)fminf(255, clamp01((0.03f - d) * 6.0f) * 320);
    const int cl = (int)fminf(255, (0.035f + (d > 0 ? d : 0) * 1.12f) * 255);
    const int atl = (int)(clamp01(d * 1.6f + 0.35f) * 255);
    lutA[i] = dayS | nf << 8 | cl << 16 | (uint32_t)atl << 24;
    float tw = 1.0f - fabsf(d) * 6.0f;
    tw = tw > 0 ? tw * 0.35f : 0;
    const int mr = (int)((1 + tw) * 1053), mg = (int)((1 - tw * 0.15f) * 518), mb = (int)((1 - tw * 0.45f) * 1053);
    lutT[i] = mr | mg << 11 | (uint32_t)mb << 21;
  }
  for (int i = 0; i <= 256; i++) {
    const float rim = 1.0f - i / 256.0f;
    lutRim[i] = (uint16_t)(rim * rim * (0.22f + rim) * 256);
  }
}

bool setTextures(const uint8_t *t) {
  if (!t) return false;
  const TexHeader *h = (const TexHeader *)t;
  if (memcmp(h->magic, TEX_MAGIC, 8) != 0 || h->version != 1 || h->ecolW != 2048 || h->ecolH != 1024 ||
      h->eauxW != 1024 || h->eauxH != 512 || h->moonW != 1024 || h->moonH != 512)
    return false;
  ecol = (const uint16_t *)(t + h->ecolOff);
  eaux = (const uint32_t *)(t + h->eauxOff);
  mtex = (const uint32_t *)(t + h->moonOff);
  eBA = h->earthBumpA; eBB = h->earthBumpB; mBA = h->moonBumpA; mBB = h->moonBumpB;
  makeTables();
  return true;
}

void useCopy(const uint8_t *c, uint32_t bytes) {
  const TexHeader *h = (const TexHeader *)c;
  if (h->ecolOff + h->ecolW * h->ecolH * 2 <= bytes) ecol = (const uint16_t *)(c + h->ecolOff);
  if (h->eauxOff + h->eauxW * h->eauxH * 4 <= bytes) eaux = (const uint32_t *)(c + h->eauxOff);
}

static const uint32_t *fxMap;
static const uint8_t *fxLife, *fxShield;
void setEffects(const uint32_t *fx, const uint8_t *life, const uint8_t *shield) { fxMap = fx; fxLife = life; fxShield = shield; }

void prepare(const View &v) {
  const float m = v.morph < 0 ? 0 : (v.morph > 1 ? 1 : v.morph);
  F.morphing = m < 1;
  F.seam = sinf(m * PI);
  F.R = v.radius * (1.0f - 0.05f * F.seam);
  F.invR = 1.0f / F.R;
  F.cT = cosf(v.tilt); F.sT = sinf(v.tilt);
  // the sun circles the globe on an orbit tipped 20 degrees: in front it shines a little from above
  const float tau = 0.35f;
  F.Lx = sinf(v.sun);
  F.Ly = cosf(v.sun) * sinf(tau);
  F.Lz = cosf(v.sun) * cosf(tau);
  F.Lqx = F.Lx;
  F.Lqy = F.Ly * F.cT + F.Lz * F.sT;
  F.Lqz = F.Lz * F.cT - F.Ly * F.sT;
  float hx = F.Lx, hy = F.Ly, hz = F.Lz + 1, hl = sqrtf(hx * hx + hy * hy + hz * hz);
  hl = hl > 1e-4f ? 1 / hl : 0;
  F.Hx = hx * hl; F.Hy = hy * hl; F.Hz = hz * hl;
  float sl = sqrtf(F.Lx * F.Lx + F.Ly * F.Ly);
  F.sdx = sl > 1e-4f ? F.Lx / sl : 0; F.sdy = sl > 1e-4f ? F.Ly / sl : 0;
  F.bk = F.Lz < 0 ? -F.Lz : 0;
  float lon = fmodf(v.lon, 2 * PI);
  F.uOff = lon * KU + 1024.0f + 2048.0f * 4;   // keeps the column positive (and x65536 inside an int)
  F.body = v.body; F.other = v.body == EARTH ? MOON : EARTH;
  F.morphC = cosf(m * (PI * 0.5f + 0.3f));
  F.halo = v.body == EARTH ? m : 1 - m;
  // the sun just behind the edge: a sunrise where it peeks out
  float f = 1.0f - fabsf(F.Lz + 0.12f) / 0.26f;
  F.flare = f > 0 && sl > 0.2f ? f * f : 0;
  F.fx = 240.0f + F.sdx * F.R;
  F.fy = 240.0f - F.sdy * F.R;
  F.edge = 1.0f - F.invR;
  F.fast = v.fast;
  F.aR = (v.atmos >> 16) & 255; F.aG = (v.atmos >> 8) & 255; F.aB = v.atmos & 255;
  F.hR = F.aR * 3 / 2 > 255 ? 255 : F.aR * 3 / 2; F.hG = F.aG * 13 / 10 > 255 ? 255 : F.aG * 13 / 10; F.hB = F.aB;
  F.flick = (int)(v.heatFlicker * 256);
  F.ruin = (int)((v.ruin < 0 ? 0 : (v.ruin > 1 ? 1 : v.ruin)) * 256);
}

// No hardware divide or square root on the ESP32-S3's FPU (they'd be library calls, ~100 cycles each):
// bit-trick estimates refined with Newton steps, multiplies only.
union FI { float f; uint32_t i; };       // (GCC defines punning through a union; memcpy here became a real call)
static AI float rsq(float x) {          // 1/sqrt(x), x > 0, rel. error ~5e-6
  FI u; u.f = x;
  u.i = 0x5f375a86u - (u.i >> 1);
  float y = u.f;
  const float hx = 0.5f * x;
  y = y * (1.5f - hx * y * y);
  y = y * (1.5f - hx * y * y);
  return y;
}
static AI float rcp(float x) {          // 1/x, x > 0, rel. error ~2e-4
  FI u; u.f = x;
  u.i = 0x7EF311C7u - u.i;
  float y = u.f;
  y = y * (2.0f - x * y);
  y = y * (2.0f - x * y);
  return y;
}

// atan2(y, x) in texel columns (2048 per turn)
static AI float atan2K(float y, float x) {
  const float ax = fabsf(x), ay = fabsf(y);
  const bool swap = ay > ax;
  const float mx = swap ? ay : ax, mn = swap ? ax : ay;
  const float a = mn * rcp(mx + 1e-20f);
  const float s = a * a;
  float r = a * (0.99997726f + s * (-0.33262347f + s * (0.19354346f + s * (-0.11643287f + s * (0.05265332f + s * -0.01172120f)))));
  if (swap) r = 1.57079633f - r;
  if (x < 0) r = 3.14159265f - r;
  if (y < 0) r = -r;
  return r * KU;
}

// texel position (column U on the 2048 grid, unwrapped; row V on the 1024 grid) of a point of the tilted sphere
static AI void texel(float qx, float qy, float qz, float &U, float &V) {
  U = atan2K(qx, qz) + F.uOff;
  float t = fabsf(qy);
  t = t > 1 ? 1 : t;
  const float om = 1.0f - t + 1e-12f;
  const float w = om * rsq(om) * (((-0.0187293f * t + 0.0742610f) * t - 0.2121144f) * t + 1.5707288f) * KV;   // acos(t)
  V = qy >= 0 ? w : 1024.0f - w;
}

static AI uint16_t outI(int r, int g, int b) {
  r = r < 0 ? 0 : (r > 255 ? 255 : r);
  g = g < 0 ? 0 : (g > 255 ? 255 : g);
  b = b < 0 ? 0 : (b > 255 ? 255 : b);
  return (uint16_t)(((b >> 3) << 11) | ((g >> 2) << 5) | (r >> 3));
}
static inline uint16_t out(float r, float g, float b) { return outI((int)r, (int)g, (int)b); }

// the atmosphere ring around the Earth. nx, ny: direction across the screen (unit), dist: pixels outside the edge
static void HOT haloColor(float nx, float ny, float dist, int &r, int &g, int &b) {
  const float lit = nx * F.Lx + ny * F.Ly;
  const float day = clamp01(lit * 1.3f + 0.3f);
  float fw = nx * F.sdx + ny * F.sdy;
  fw = fw > 0 ? fw : 0;
  const float fw2 = fw * fw;
  const float sun = F.bk * (fw2 * fw2 * 2.4f + F.bk * F.bk * 0.6f);
  float gg = dist <= 0 ? 1 : 1 - dist * (1 / HALO);
  if (gg <= 0) { r = g = b = 0; return; }
  gg *= gg;
  const float k = gg * (day * 0.85f + sun) * F.halo;
  const float w = gg * gg * sun * 0.7f * F.halo;
  r = (int)(F.hR * k + 255 * w); g = (int)(F.hG * k + 205 * w); b = (int)(F.hB * k + 160 * w);
}

static void HOT haloSpan(uint16_t *row, int x0, int x1, float vy) {
  if (F.halo <= 0.001f) { if (x1 > x0) memset(row + x0, 0, (x1 - x0) * 2); return; }
  for (int x = x0; x < x1; x++) {
    const float vx = (x + 0.5f - 240.0f) * F.invR;
    const float r2 = vx * vx + vy * vy, inv = rsq(r2);
    int r, g, b;
    haloColor(vx * inv, vy * inv, (r2 * inv - 1) * F.R, r, g, b);
    row[x] = outI(r, g, b);
  }
}

// ---------- per-row scratch (one set per core) ----------
struct Row {
  uint32_t ci[W], ai[W];             // texel index: colour grid (2048 x 1024) and half grid (1024 x 512)
  float d[W], e[W], n[W], s[W], z[W];   // sun angle, relief basis (east, north), glint, vz
};
static Row FAST rows[2];

static AI int dIndex(float d) {
  int i = (int)((d + 1.0f) * 256.0f);
  return i < 0 ? 0 : (i > 512 ? 512 : i);
}

// pass 1 for the globe pixels x0..x1-1 of a row
static void HOT geometry(Row &o, int x0, int x1, float vy, bool fast) {
  const float invR = F.invR, vy2 = vy * vy, cT = F.cT, sT = F.sT;
  const float qyA = vy * cT, qzA = -vy * sT, dA = vy * F.Ly, sA = vy * F.Hy;
  const float Lx = F.Lx, Lz = F.Lz, Lqx = F.Lqx, Lqy = F.Lqy, Lqz = F.Lqz, Hx = F.Hx, Hz = F.Hz;
  auto put = [&](int x, float vx, float vz, float qy, float qz, float d, float U, float V) {
    const int ui = ((int)U) & 2047;
    int vi = (int)V;
    vi = vi < 0 ? 0 : (vi > 1023 ? 1023 : vi);
    o.ci[x] = vi * 2048 + ui;
    o.ai[x] = (vi >> 1) * 1024 + (ui >> 1);
    o.d[x] = d; o.z[x] = vz;
    o.e[x] = qz * Lqx - vx * Lqz;
    o.n[x] = Lqy - qy * d;
    o.s[x] = vx * Hx + sA + vz * Hz;
  };
  float vx0 = (x0 + 0.5f - 240.0f) * invR;
  float r20 = vx0 * vx0 + vy2, vz0 = 1 - r20 > 0 ? (1 - r20) * rsq(1 - r20) : 0;
  float qy0 = qyA + vz0 * sT, qz0 = qzA + vz0 * cT;
  float U0, V0;
  texel(vx0, qy0, qz0, U0, V0);
  bool ok0 = vz0 > 0.3f && fabsf(qy0) < 0.93f;
  for (int x = x0; x < x1;) {
    const int n = x1 - x < 4 ? x1 - x : 4;
    const float vx1 = vx0 + n * invR;
    const float r21 = vx1 * vx1 + vy2;
    const float vz1 = 1 - r21 > 0 ? (1 - r21) * rsq(1 - r21) : 0;
    const float qy1 = qyA + vz1 * sT, qz1 = qzA + vz1 * cT;
    float U1, V1;
    texel(vx1, qy1, qz1, U1, V1);
    const bool ok1 = vz1 > 0.3f && fabsf(qy1) < 0.93f;
    float dU = U1 - U0;
    if (dU > 1024) dU -= 2048;
    else if (dU < -1024) dU += 2048;
    if (ok0 && ok1 && fabsf(dU) < 256) {     // smooth: linear in between
      const float k = n == 4 ? 0.25f : (n == 3 ? 0.333333f : (n == 2 ? 0.5f : 1.0f));
      const float sz = (vz1 - vz0) * k, sy = (qy1 - qy0) * k, sq = (qz1 - qz0) * k, su = dU * k, sv = (V1 - V0) * k;
      float vx = vx0, vz = vz0, qy = qy0, qz = qz0, U = U0, V = V0;
      for (int i = 0; i < n; i++) {
        const int xi = x + i;
        if (!fast || !(xi & 1) || xi == x0 || xi == x1 - 1) put(xi, vx, vz, qy, qz, vx * Lx + dA + vz * Lz, U, V);
        vx += invR; vz += sz; qy += sy; qz += sq; U += su; V += sv;
      }
    } else {                                 // edge or pole: every pixel exact
      float vx = vx0;
      for (int i = 0; i < n; i++, vx += invR) {
        const int xi = x + i;
        if (fast && (xi & 1) && xi != x0 && xi != x1 - 1) continue;
        const float r2 = vx * vx + vy2, vz2 = 1.0f - r2;
        const float vz = vz2 > 0 ? vz2 * rsq(vz2) : 0;
        const float qy = qyA + vz * sT, qz = qzA + vz * cT;
        float U, V;
        texel(vx, qy, qz, U, V);
        put(xi, vx, vz, qy, qz, vx * Lx + dA + vz * Lz, U, V);
      }
    }
    x += n; vx0 = vx1; vz0 = vz1; qy0 = qy1; qz0 = qz1; U0 = U1; V0 = V1; ok0 = ok1;
  }
}

// pass 2, Earth
static AI uint16_t shadeEarth(const Row &o, int x, int seam, float vx, float vy) {
  const uint32_t c = ecol[o.ci[x]];
  const uint32_t a = eaux[o.ai[x]];
  const float d = o.d[x];
  const float db = d + (float)(int8_t)(a >> 16) * eBA * o.e[x] + (float)(int8_t)(a >> 24) * eBB * o.n[x];
  const int di = dIndex(d);
  const uint32_t la = lutA[di], lt = lutT[di];
  const int dayS = la & 255;
  int kdb = (int)(db * 256.0f);
  kdb = kdb < 0 ? 0 : kdb;
  const int kL = 9 + ((kdb * dayS * 282) >> 16);             // 0.035 + db * dayS * 1.1, x256
  const int mr = lt & 2047, mg = (lt >> 11) & 1023, mb = lt >> 21;
  int cr = c & 31, cg = (c >> 5) & 63, cb = c >> 11;
  if (F.ruin) {                                              // a dying world: towards grey-brown dust
    const int l = (cr * 77 + cg * 75 + cb * 29) >> 8, ru = F.ruin;
    cr += (((l * 9) >> 3) - cr) * ru >> 8;
    cg += (((l * 13) >> 3) - cg) * ru >> 8;
    cb += (((l * 6) >> 3) - cb) * ru >> 8;
  }
  int r = (cr * kL * mr) >> 15;
  int g = (cg * kL * mg) >> 15;
  int b = (cb * kL * mb) >> 15;
  float s = o.s[x];
  if (s > 0.6f) {                                            // the sun's glint on water (bluer than red: sharp coasts)
    const int wet = (int)(c >> 11) - (int)(c & 31);
    if (wet > 0) {
      s *= s; s *= s; s *= s; s *= s; s *= s;                // ^32
      const int sp = ((int)(s * 4352.0f) * dayS >> 16) * (wet > 10 ? 10 : wet);   // s^32 * 17 * dayS
      r += sp; g += (sp * 243) >> 8; b += (sp * 210) >> 8;
    }
  }
  int burn = 0, heat = 0, ash = 0, reg = 0;
  if (fxMap) {                                               // the game's damage
    const uint32_t ci = o.ci[x];
    const uint32_t fv = fxMap[((ci >> 13) << 9) | ((ci & 2047) >> 2)];
    burn = fv & 255; heat = (fv >> 8) & 255; ash = (fv >> 16) & 255; reg = fv >> 24;
    if (burn) {                                              // scorched ground, lit like the land
      const int sr = (40 * kL) >> 8, sg = (25 * kL) >> 8, sb = (17 * kL) >> 8;
      r += ((sr - r) * burn) >> 8; g += ((sg - g) * burn) >> 8; b += ((sb - b) * burn) >> 8;
    }
  }
  int ca = a & 255;
  if (burn) ca = (ca * (256 - (burn * 3 >> 2))) >> 8;      // the scorch shows through: clouds burnt off
  if (ca) {                                                  // clouds, lit by the smooth surface, twilight-tinted
    const int cl = (la >> 16) & 255;
    r += ((((cl * mr) >> 10) - r) * ca) >> 8;
    g += ((((cl * mg) >> 9) - g) * ca) >> 8;
    b += ((((cl * mb) >> 10) - b) * ca) >> 8;
  }
  if (ash) {                                                 // volcanic ash: a dark, dull cloud
    const int cl = (la >> 16) & 255, al = (ash * 225) >> 8;
    r += ((((cl * 95) >> 8) + 6 - r) * al) >> 8;
    g += ((((cl * 84) >> 8) + 5 - g) * al) >> 8;
    b += ((((cl * 74) >> 8) + 5 - b) * al) >> 8;
  }
  int li = (a >> 8) & 0xFE;
  if (fxMap && li) li = (li * (255 - burn) * fxLife[reg]) >> 16;   // dead cities go dark
  if (li) {                                                  // city lights on the night side
    const int nf = (la >> 8) & 255;
    if (nf) {
      li = (li * nf * (256 - ((ca * 218) >> 8))) >> 16;
      r += li; g += (li * 184) >> 8; b += (li * 102) >> 8;
    }
  }
  // atmosphere: blue haze towards the edge on the lit side; backlit when the sun is behind
  const float vz = o.z[x];
  int zi = (int)(vz * 256.0f);
  zi = zi > 256 ? 256 : zi;
  int atl = la >> 24;
  if (F.bk > 0 && vz < 0.55f) {
    float fw = (vx * F.sdx + vy * F.sdy) * rsq(vx * vx + vy * vy + 1e-6f);
    if (fw > 0) { fw *= fw; const float rim = 1 - vz; atl += (int)(F.bk * fw * fw * rim * rim * 765.0f); }
  }
  const int ai = (lutRim[zi] * atl) >> 8;
  r += (F.aR * ai + 4 * dayS) >> 8;
  g += (F.aG * ai + 9 * dayS) >> 8;
  b += (F.aB * ai + 22 * dayS) >> 8;
  if (reg && fxShield[reg]) {                                // a defended region: cyan shield shimmer
    const int sh = fxShield[reg];
    g += (sh * 34) >> 8; b += (sh * 60) >> 8;
  }
  if (heat) {                                                // lava and fire glow, day and night
    const int h = (heat * F.flick) >> 8;
    r += h; g += (h * 92) >> 8; b += (h * 18) >> 8;
  }
  if (seam) { r += (110 * seam) >> 8; g += (215 * seam) >> 8; b += seam; }
  return outI(r, g, b);
}

// pass 2, Moon
static AI uint16_t shadeMoon(const Row &o, int x, int seam) {
  const uint32_t m = mtex[o.ai[x]];
  const float d = o.d[x];
  const float db = d + (float)(int8_t)(m >> 16) * mBA * o.e[x] + (float)(int8_t)(m >> 24) * mBB * o.n[x];
  float I = 0;    // flat full moon (Lommel-Seeliger-like); peaks just past the terminator catch a little light
  if (db > 0 && d > -0.08f) I = db * 2.0f * rcp(db + o.z[x] + 0.25f) * (d > 0.02f ? 1.0f : (d + 0.08f) * 10.0f);
  const int ki = (int)((I * 1.05f + 0.014f) * 256);   // + earthshine
  int r = ((int)(m & 31) * ki * 263) >> 13;
  int g = ((int)((m >> 5) & 63) * ki * 259) >> 14;
  int b = ((int)((m >> 11) & 31) * (ki + 2) * 263) >> 13;
  if (seam) { r += (110 * seam) >> 8; g += (215 * seam) >> 8; b += seam; }
  return outI(r, g, b);
}

void HOT renderRows(uint16_t *fb, int y0, int y1, int slot) {
  Row &o = rows[slot & 1];
  const float R = F.R, invR = F.invR;
  const float Rh = R + HALO, Re = R + 0.5f;
  for (int y = y0; y < y1; y++) {
    uint16_t *row = fb + y * W;
    const float dy = (y + 0.5f) - 240.0f, ady = fabsf(dy);
    if (ady >= Rh) { memset(row, 0, W * 2); continue; }
    const float vy = -dy * invR;
    const float hh = sqrtf(Rh * Rh - dy * dy);
    int xh0 = (int)ceilf(239.5f - hh), xh1 = (int)floorf(239.5f + hh) + 1;
    if (xh0 < 0) xh0 = 0;
    if (xh1 > W) xh1 = W;
    if (xh0 > 0) memset(row, 0, xh0 * 2);
    if (xh1 < W) memset(row + xh1, 0, (W - xh1) * 2);
    if (ady >= Re) { haloSpan(row, xh0, xh1, vy); continue; }
    const float hg = sqrtf(Re * Re - dy * dy);
    int xg0 = (int)ceilf(239.5f - hg), xg1 = (int)floorf(239.5f + hg) + 1;
    if (xg0 < xh0) xg0 = xh0;
    if (xg1 > xh1) xg1 = xh1;
    haloSpan(row, xh0, xg0, vy);
    haloSpan(row, xg1, xh1, vy);
    if (xg1 <= xg0) continue;

    const bool fast = F.fast;
    geometry(o, xg0, xg1, vy, fast);

    // fast: the even pixels and both ends; the odd ones in between are the average of their neighbours
    auto one = [&](int x) -> uint16_t {
      Body b = F.body;
      int seam = 0;
      if (F.morphing) {
        const float diff = o.z[x] - F.morphC, s = 1.0f - fabsf(diff) * 28.0f;
        if (s > 0) seam = (int)(s * F.seam * 256);
        if (diff < 0) b = F.other;
      }
      return b == EARTH ? shadeEarth(o, x, seam, (x + 0.5f - 240.0f) * invR, vy) : shadeMoon(o, x, seam);
    };
    const int step = fast ? 2 : 1;
    const int xs = fast ? ((xg0 + 1) & ~1) : xg0;
    if (!F.morphing && F.body == EARTH) {
      for (int x = xs; x < xg1; x += step) row[x] = shadeEarth(o, x, 0, (x + 0.5f - 240.0f) * invR, vy);
    } else if (!F.morphing) {
      for (int x = xs; x < xg1; x += step) row[x] = shadeMoon(o, x, 0);
    } else {
      for (int x = xs; x < xg1; x += step) row[x] = one(x);
    }
    if (fast) {
      const int last = xg1 - 1;
      if (xs != xg0) row[xg0] = one(xg0);
      if (last & 1) row[last] = one(last);
      for (int x = xs + 1; x < last; x += 2) {
        const uint32_t a = row[x - 1], b = row[x + 1];
        row[x] = (uint16_t)(((a & 0xF7DE) >> 1) + ((b & 0xF7DE) >> 1));
      }
    }

    // the edge pixels: part globe, part halo / black
    const float vy2 = vy * vy;
    for (int k = 0; k < 4; k++) {
      const int x = k < 2 ? xg0 + k : xg1 - 4 + k;
      if (x < xg0 || x >= xg1 || (k >= 2 && x < xg0 + 2)) continue;
      const float vx = (x + 0.5f - 240.0f) * invR, r2 = vx * vx + vy2;
      if (r2 <= F.edge) continue;
      const int cov = (int)(clamp01(R * (1 - r2) * 0.5f + 0.5f) * 256);
      const float inv = rsq(r2);
      int hr, hgc, hb;
      haloColor(vx * inv, vy * inv, (r2 * inv - 1) * R, hr, hgc, hb);
      const uint16_t p = row[x];
      const int pr = ((p & 31) * 263) >> 5, pg = (((p >> 5) & 63) * 259) >> 6, pb = ((p >> 11) * 263) >> 5;
      row[x] = outI((pr * cov + hr * (256 - cov)) >> 8, (pg * cov + hgc * (256 - cov)) >> 8, (pb * cov + hb * (256 - cov)) >> 8);
    }
  }
}

static inline void addPix(uint16_t *p, float r, float g, float b) {
  uint16_t v = *p;
  *p = out((v & 31) * 8.226f + r, ((v >> 5) & 63) * 4.048f + g, (v >> 11) * 8.226f + b);
}

void HOT post(uint16_t *fb) {
  if (F.flare <= 0.01f) return;
  const int B = 120;
  int x0 = (int)F.fx - B, x1 = (int)F.fx + B, y0 = (int)F.fy - B, y1 = (int)F.fy + B;
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 > W) x1 = W;
  if (y1 > H) y1 = H;
  const float tx = -F.sdy, ty = -F.sdx;   // along the edge, in screen coordinates (y down)
  for (int y = y0; y < y1; y++) {
    for (int x = x0; x < x1; x++) {
      float cx = x + 0.5f - 240.0f, cy = y + 0.5f - 240.0f;
      if (cx * cx + cy * cy > 241.0f * 241.0f) continue;
      float dx = x + 0.5f - F.fx, dy = y + 0.5f - F.fy, d2 = dx * dx + dy * dy;
      float along = dx * tx + dy * ty, across = dx * ty - dy * tx;   // a thin streak along the horizon
      float streak = 0.5f * rcp(1 + across * across * 0.06f + along * along * 0.00012f);
      float glow = F.flare * (rcp(1 + d2 * (1.0f / 150)) + 0.35f * rcp(1 + d2 * (1.0f / 2500)) + streak);
      if (glow < 0.004f) continue;
      addPix(fb + y * W + x, 255 * glow, 238 * glow, 210 * glow);
    }
  }
}

// ---------- 5x7 DOS font ----------
static const uint8_t FONT[][5] = {
  {0x00,0x00,0x00,0x00,0x00}, // ' '
  {0x23,0x13,0x08,0x64,0x62}, // %
  {0x08,0x08,0x08,0x08,0x08}, // -
  {0x00,0x60,0x60,0x00,0x00}, // .
  {0x20,0x10,0x08,0x04,0x02}, // /
  {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00}, {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31},
  {0x18,0x14,0x12,0x7F,0x10}, {0x27,0x45,0x45,0x45,0x39}, {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
  {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}, // 0-9
  {0x00,0x36,0x36,0x00,0x00}, // :
  {0x7E,0x11,0x11,0x11,0x7E}, {0x7F,0x49,0x49,0x49,0x36}, {0x3E,0x41,0x41,0x41,0x22}, {0x7F,0x41,0x41,0x22,0x1C},
  {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01}, {0x3E,0x41,0x49,0x49,0x7A}, {0x7F,0x08,0x08,0x08,0x7F},
  {0x00,0x41,0x7F,0x41,0x00}, {0x20,0x40,0x41,0x3F,0x01}, {0x7F,0x08,0x14,0x22,0x41}, {0x7F,0x40,0x40,0x40,0x40},
  {0x7F,0x02,0x0C,0x02,0x7F}, {0x7F,0x04,0x08,0x10,0x7F}, {0x3E,0x41,0x41,0x41,0x3E}, {0x7F,0x09,0x09,0x09,0x06},
  {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46}, {0x46,0x49,0x49,0x49,0x31}, {0x01,0x01,0x7F,0x01,0x01},
  {0x3F,0x40,0x40,0x40,0x3F}, {0x1F,0x20,0x40,0x20,0x1F}, {0x3F,0x40,0x38,0x40,0x3F}, {0x63,0x14,0x08,0x14,0x63},
  {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43}, // A-Z
  {0x08,0x08,0x3E,0x08,0x08}, // +
  {0x00,0x00,0x5F,0x00,0x00}, // !
  {0x02,0x01,0x51,0x09,0x06}, // ?
  {0x00,0x00,0x07,0x00,0x00}, // '
  {0x00,0x00,0x18,0x18,0x00}, // middle dot
  {0x08,0x1C,0x2A,0x08,0x08}, // <- (written '<')
  {0x08,0x08,0x2A,0x1C,0x08}, // -> (written '>')
};
static int glyph(char c) {
  if (c >= 'a' && c <= 'z') c -= 32;
  if (c == '%') return 1;
  if (c == '-') return 2;
  if (c == '.') return 3;
  if (c == '/') return 4;
  if (c >= '0' && c <= '9') return 5 + (c - '0');
  if (c == ':') return 15;
  if (c >= 'A' && c <= 'Z') return 16 + (c - 'A');
  if (c == '+') return 42;
  if (c == '!') return 43;
  if (c == '?') return 44;
  if (c == '\'') return 45;
  if (c == '*') return 46;
  if (c == '<') return 47;
  if (c == '>') return 48;
  return 0;
}
int textWidth(const char *s, int scale) { int n = (int)strlen(s); return n ? (n * 6 - 1) * scale : 0; }

static void blendPix(uint16_t *p, int r, int g, int b, float a) {
  uint16_t v = *p;
  float pr = (v & 31) * 8.226f, pg = ((v >> 5) & 63) * 4.048f, pb = (v >> 11) * 8.226f;
  *p = out(pr + (r - pr) * a, pg + (g - pg) * a, pb + (b - pb) * a);
}

void text(uint16_t *fb, const char *s, int cx, int y, int scale, uint32_t rgb, float alpha) {
  if (alpha <= 0.01f) return;
  if (alpha > 1) alpha = 1;
  const int R = (rgb >> 16) & 255, G = (rgb >> 8) & 255, B = rgb & 255;
  const int x0 = cx - textWidth(s, scale) / 2;
  for (int pass = 0; pass < 2; pass++) {          // shadow, then the letters
    const int o = pass == 0 ? scale : 0;
    for (int i = 0; s[i]; i++) {
      const uint8_t *gl = FONT[glyph(s[i])];
      for (int col = 0; col < 5; col++)
        for (int bit = 0; bit < 7; bit++) {
          if (!(gl[col] >> bit & 1)) continue;
          for (int yy = 0; yy < scale; yy++)
            for (int xx = 0; xx < scale; xx++) {
              int px = x0 + (i * 6 + col) * scale + xx + o, py = y + bit * scale + yy + o;
              if (px < 0 || px >= W || py < 0 || py >= H) continue;
              if (pass == 0) blendPix(fb + py * W + px, 0, 0, 0, alpha * 0.75f);
              else blendPix(fb + py * W + px, R, G, B, alpha);
            }
        }
    }
  }
}

}  // namespace globe
