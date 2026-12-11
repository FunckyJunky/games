// flight.h: FLIGHT MATRIX's flight sim, for the 16x16 panel.
//  - The world: 64 x 64 cells of hills, valleys, lakes, beaches and snowy peaks from tiling noise; it wraps round,
//    so you can fly on for ever. A new seed is a new world.
//  - The picture: a voxel landscape (one ray a column, front to back, the ground drawn up from the bottom) at 32 x 32,
//    then turned by the plane's bank and sampled into the 16 x 16. Fog, sky, sun or moon and stars, clouds, golden
//    rings, all with depth. Cockpit or chase view (a little plane in front of you, nav lights on its wing tips).
//  - Flying: arcade. Stick: bank and climb/dive; banking turns. Throttle: speed. Climbing costs speed; too slow and the
//    nose drops. Touch the ground or water and you crash; it starts you again above the same spot.
//  - Rings: fly through them (score, streak, best). Missed ones move ahead again.
//  - No hands on the controls for 5 s: the AUTOPILOT takes over and flies through the rings itself.
// Builds on a computer too (no Arduino in here): sim/ draws it into pictures.
#pragma once
#include "kit.h"

#define WM 64                    // the world: 64 x 64 cells, wrapping round
#define HS 0.085f                // the height of one step of the height map (a high peak: about 21)
#define IW 32                    // drawn at 32 x 32, then turned by the bank into the 16 x 16
#define FOCAL 19.5f              // pixels of the 32 per unit at distance 1 (the 16 x 16 sees about 57 degrees)
#define OSCALE (4.f / 3.f)       // pixels of the 32 per pixel of the 16
#define ZMAX 46.f
#define NSTEP 72
#define NRING 3
#define NCLOUD 8
#define SUN_YAW -2.3f

uint8_t hmap[WM][WM];            // the ground's height (water: flat, at the sea's height)
uint8_t cmap[WM][WM][3];         // its colour, lit by the sun
uint8_t seaLvl = 60;

struct FSet { uint8_t tod, rings, clouds, view; uint32_t seed; };   // tod: 0 day, 1 sunset, 2 night; view: 0 cockpit, 1 chase
FSet fs = { 0, 1, 1, 1, 1 };

struct Plane { float x, y, alt, yaw, pitch, roll, speed, thr; } pl;
struct Ring { float x, y, alt; };
Ring rings[NRING];
struct Cloud { float x, y, alt, r; };
Cloud clouds[NCLOUD];
struct Cam { float x, y, alt, yaw, pitch, roll; } cam;

struct FState {
  float pin, rin, thrIn;         // the controls: climb (-1..1, + = nose up), bank (-1..1, + = right), throttle 0..1
  uint32_t inputAt;              // when someone last touched the controls (ms)
  bool autoOn, autoForced, paused;
  float crash;                   // > 0: crashed, seconds to go
  int score, best, streak, crashes;
  float flash, t;                // flash: a ring went through
  bool bestChanged;
} fst;

float zb[IW][IW];
Col ib[IW][IW];
float stepZ[NSTEP], stepInv[NSTEP], stepFog[NSTEP];
int nStep = 0;

static inline float wrapW(float d) { while (d >= 32.f) d -= 64.f; while (d < -32.f) d += 64.f; return d; }
static inline float wrapPos(float v) { while (v >= 64.f) v -= 64.f; while (v < 0.f) v += 64.f; return v; }

static inline float hAt(float x, float y) {                // the ground's height, smooth between the cells
  int32_t ix = ifloor(x), iy = ifloor(y);
  float fx = x - ix, fy = y - iy;
  int x0 = ix & 63, y0 = iy & 63, x1 = (x0 + 1) & 63, y1 = (y0 + 1) & 63;
  float a = hmap[y0][x0] + (hmap[y0][x1] - hmap[y0][x0]) * fx;
  float b = hmap[y1][x0] + (hmap[y1][x1] - hmap[y1][x0]) * fx;
  return (a + (b - a) * fy) * HS;
}

// ---------------------------------------------------------------- the world
void worldGen(uint32_t seed) {
  static uint8_t raw[WM][WM];
  uint16_t hist[256];
  memset(hist, 0, sizeof(hist));
  for (int y = 0; y < WM; y++)
    for (int x = 0; x < WM; x++) {
      float h = 0.5f * noiseT(x / 16.f, y / 16.f, 4, seed) + 0.26f * noiseT(x / 8.f, y / 8.f, 8, seed + 1) +
                0.15f * noiseT(x / 4.f, y / 4.f, 16, seed + 2) + 0.09f * noiseT(x / 2.f, y / 2.f, 32, seed + 3);
      h = clamp01((h - 0.18f) / 0.66f);
      h = h * h * (1.25f - 0.25f * h);                   // wide valleys, steep peaks
      uint8_t b = (uint8_t)(clamp01(h) * 255.f);
      raw[y][x] = b;
      hist[b]++;
    }
  int acc = 0;                                           // the sea: the lowest 28% of the land is water
  for (int i = 0; i < 256; i++) { acc += hist[i]; if (acc >= WM * WM * 28 / 100) { seaLvl = (uint8_t)i; break; } }
  for (int y = 0; y < WM; y++)
    for (int x = 0; x < WM; x++) {
      uint8_t r = raw[y][x];
      hmap[y][x] = r < seaLvl ? seaLvl : r;
      Col c;
      float shade = 1.f;
      if (r < seaLvl) {
        float s = clamp01(1.f - (seaLvl - r) / 40.f);    // shallow water is lighter
        c = col(0.03f + 0.1f * s, 0.14f + 0.2f * s, 0.38f + 0.22f * s);
      } else {
        float t = (r - seaLvl) / (float)(256 - seaLvl);
        if (t < 0.05f) c = col(0.78f, 0.7f, 0.42f);                                    // sand
        else if (t < 0.42f) c = cmix(col(0.16f, 0.56f, 0.13f), col(0.24f, 0.42f, 0.1f), (t - 0.05f) / 0.37f);   // grass to forest
        else if (t < 0.68f) c = cmix(col(0.4f, 0.35f, 0.27f), col(0.5f, 0.46f, 0.42f), (t - 0.42f) / 0.26f);   // rock
        else c = col(0.92f, 0.94f, 1.f);                                                  // snow
        int dx = raw[y][(x + 1) & 63] - raw[y][(x + 63) & 63], dy = raw[(y + 1) & 63][x] - raw[(y + 63) & 63][x];
        shade = clampf(0.78f - (dx * 0.6f + dy * 0.4f) * 0.011f, 0.32f, 1.3f);          // lit from the sun's side
      }
      cmap[y][x][0] = (uint8_t)(clamp01(c.r * shade) * 255.f);
      cmap[y][x][1] = (uint8_t)(clamp01(c.g * shade) * 255.f);
      cmap[y][x][2] = (uint8_t)(clamp01(c.b * shade) * 255.f);
    }
  rngState ^= seed * 2654435761u;
  for (int i = 0; i < NCLOUD; i++) clouds[i] = { frand() * 64.f, frand() * 64.f, 22.f + frand() * 6.f, 2.f + frand() * 1.8f };
}

void stepsInit() {
  float z = 0.35f, dz = 0.12f;
  nStep = 0;
  while (z < ZMAX && nStep < NSTEP) {
    stepZ[nStep] = z;
    stepInv[nStep] = FOCAL / z;
    stepFog[nStep] = clamp01((z - 20.f) / (ZMAX - 20.f)) * 0.85f;
    nStep++;
    z += dz;
    dz *= 1.055f;
  }
}

// ---------------------------------------------------------------- rings
void ringPlace(Ring &r, float near) {
  for (int k = 0; k < 10; k++) {
    float a = pl.yaw + (frand() - 0.5f) * 1.2f, d = near + frand() * 10.f;
    float x = wrapPos(pl.x + cosf(a) * d), y = wrapPos(pl.y + sinf(a) * d);
    float g = hAt(x, y), alt = g + 2.5f + frand() * 5.5f;
    if (alt > 30.f) continue;
    r = { x, y, alt };
    return;
  }
  r = { wrapPos(pl.x + cosf(pl.yaw) * near), wrapPos(pl.y + sinf(pl.yaw) * near), fminf(33.f, pl.alt) };
}
void ringsAll() { for (int i = 0; i < NRING; i++) ringPlace(rings[i], 10.f + i * 9.f); }

void respawn() {
  pl.alt = hAt(pl.x, pl.y) + 9.f;
  pl.pitch = pl.roll = 0.f;
  pl.speed = 7.f;
  pl.thr = 0.55f;
  fst.crash = 0.f;
  ringsAll();
}

void flightInit() {
  kitInit();
  stepsInit();
  worldGen(fs.seed);
  pl = { 32.f, 32.f, 0.f, 0.3f, 0.f, 0.f, 7.f, 0.55f };
  fst.thrIn = 0.55f;
  respawn();
}

void newWorld() {
  fs.seed = hash32(fs.seed + 0x9E37u) | 1u;
  worldGen(fs.seed);
  respawn();
}

// ---------------------------------------------------------------- the autopilot
void autopilot(float &pin, float &rin, float &thr) {
  int best = -1;
  float bd = 1e9f;
  for (int i = 0; i < NRING; i++) {                      // the nearest ring in front
    float dx = wrapW(rings[i].x - pl.x), dy = wrapW(rings[i].y - pl.y);
    float f = dx * cosf(pl.yaw) + dy * sinf(pl.yaw), d = dx * dx + dy * dy;
    if (f > 1.f && d < bd) { bd = d; best = i; }
  }
  float tx, ty, ta;
  if (best >= 0) { tx = pl.x + wrapW(rings[best].x - pl.x); ty = pl.y + wrapW(rings[best].y - pl.y); ta = rings[best].alt; }
  else { tx = pl.x + cosf(pl.yaw + 0.3f) * 10.f; ty = pl.y + sinf(pl.yaw + 0.3f) * 10.f; ta = pl.alt; }
  float err = wrapAng(atan2f(ty - pl.y, tx - pl.x) - pl.yaw);
  float wantRoll = clampf(err * 1.5f, -0.85f, 0.85f);
  rin = clampf((wantRoll - pl.roll) * 2.5f, -1.f, 1.f);
  float ground = 0.f;                                    // keep clear of what's ahead
  for (int k = 1; k <= 3; k++) {
    float d = k * 3.5f;
    ground = fmaxf(ground, hAt(pl.x + cosf(pl.yaw) * d, pl.y + sinf(pl.yaw) * d));
  }
  float wantAlt = fmaxf(ta, fmaxf(ground, hAt(pl.x, pl.y)) + 3.5f);
  float wantPitch = clampf((wantAlt - pl.alt) * 0.15f, -0.45f, 0.55f);
  pin = clampf((wantPitch - pl.pitch) * 3.f, -1.f, 1.f);
  thr = 0.7f;
}

// ---------------------------------------------------------------- flying
void flightStep(float dt, uint32_t nowMs) {
  fst.t += dt;
  if (fst.flash > 0.f) fst.flash = fmaxf(0.f, fst.flash - dt * 2.5f);
  for (int i = 0; i < NCLOUD; i++) clouds[i].x = wrapPos(clouds[i].x + dt * 0.35f);   // a light wind
  if (fst.paused) return;
  if (fst.crash > 0.f) { fst.crash -= dt; if (fst.crash <= 0.f) respawn(); return; }
  fst.autoOn = fst.autoForced || (nowMs - fst.inputAt > 5000);
  float pin = fst.pin, rin = fst.rin, thr = fst.thrIn;
  if (fst.autoOn) autopilot(pin, rin, thr);
  pl.thr += (thr - pl.thr) * clamp01(dt * 2.f);
  pl.roll += rin * 2.4f * dt;
  if (fabsf(rin) < 0.08f) pl.roll -= pl.roll * 1.1f * dt;    // levels out by itself
  pl.roll = clampf(pl.roll, -1.3f, 1.3f);
  pl.pitch += pin * 1.3f * dt;
  if (fabsf(pin) < 0.08f) pl.pitch -= pl.pitch * 0.6f * dt;
  if (pl.speed < 3.f) pl.pitch -= (3.f - pl.speed) * 0.9f * dt;   // too slow: the nose drops
  pl.pitch = clampf(pl.pitch, -0.9f, 0.9f);
  pl.yaw = wrapAng(pl.yaw + fsin(pl.roll) * 1.25f * dt * clampf(pl.speed / 7.f, 0.6f, 1.4f));   // banking turns
  float target = 3.5f + pl.thr * 9.5f;
  pl.speed += ((target - pl.speed) * 0.55f - fsin(pl.pitch) * 4.5f) * dt;   // climbing costs speed, diving gives it
  pl.speed = clampf(pl.speed, 1.5f, 17.f);
  float cp = fcos(pl.pitch);
  pl.x = wrapPos(pl.x + fcos(pl.yaw) * cp * pl.speed * dt);
  pl.y = wrapPos(pl.y + fsin(pl.yaw) * cp * pl.speed * dt);
  pl.alt += fsin(pl.pitch) * pl.speed * dt;
  if (pl.alt > 32.f) { pl.alt = 32.f; if (pl.pitch > 0.f) pl.pitch *= 0.9f; }   // the ceiling
  if (pl.alt < hAt(pl.x, pl.y) + 0.3f) {                  // into the ground or the water
    fst.crash = 1.6f;
    fst.crashes++;
    fst.streak = 0;
    return;
  }
  if (!fs.rings) return;
  for (int i = 0; i < NRING; i++) {
    float dx = wrapW(rings[i].x - pl.x), dy = wrapW(rings[i].y - pl.y), dz = rings[i].alt - pl.alt;
    float f = dx * fcos(pl.yaw) + dy * fsin(pl.yaw);
    if (dx * dx + dy * dy + dz * dz < 1.8f * 1.8f) {      // through it
      fst.score++; fst.streak++;
      if (fst.score > fst.best) { fst.best = fst.score; fst.bestChanged = true; }
      fst.flash = 1.f;
      ringPlace(rings[i], 18.f);
    } else if (f < -4.f || dx * dx + dy * dy > 30.f * 30.f) {   // missed: it moves on ahead
      fst.streak = 0;
      ringPlace(rings[i], 14.f);
    }
  }
}

// ---------------------------------------------------------------- the picture
static Col tint, skyHor, skyZen;
static float horizonY;

static void skyColours() {
  if (fs.tod == 1) { skyHor = col(0.9f, 0.34f, 0.12f); skyZen = col(0.12f, 0.03f, 0.26f); tint = col(0.95f, 0.66f, 0.55f); }
  else if (fs.tod == 2) { skyHor = col(0.04f, 0.06f, 0.16f); skyZen = col(0.f, 0.f, 0.03f); tint = col(0.2f, 0.25f, 0.45f); }
  else { skyHor = col(0.45f, 0.66f, 0.95f); skyZen = col(0.02f, 0.12f, 0.6f); tint = col(1.1f, 1.1f, 1.1f); }
  skyHor = cmul(skyHor, 0.55f);                           // the sky dimmer than the ground: the land stands out, easier on power
  skyZen = cmul(skyZen, 0.55f);
}

static bool proj(float wx, float wy, float wa, float &sx, float &sy, float &z) {
  float rx = wrapW(wx - cam.x), ry = wrapW(wy - cam.y);
  float cy = fcos(cam.yaw), syw = fsin(cam.yaw);
  float f = rx * cy + ry * syw, s = -rx * syw + ry * cy;
  if (f < 0.4f) return false;
  sx = IW * 0.5f + s / f * FOCAL;
  sy = horizonY - (wa - cam.alt) / f * FOCAL;
  z = f;
  return true;
}

static void renderGround() {
  horizonY = IW * 0.5f + tanf(cam.pitch) * FOCAL;
  float waterT = fst.t * 2.2f;
  for (int c = 0; c < IW; c++) {
    float tx = (c + 0.5f - IW * 0.5f) / FOCAL;           // tan of this column's angle off the middle
    float cosOff = 1.f / sqrtf(1.f + tx * tx);
    float ang = cam.yaw + atanf(tx);
    float dx = fcos(ang), dy = fsin(ang);
    int ytop = IW;                                        // the rows from here down are drawn
    for (int k = 0; k < nStep && ytop > 0; k++) {
      float z = stepZ[k];
      float wx = cam.x + dx * z, wy = cam.y + dy * z;
      float h = hAt(wx, wy);
      float sy = horizonY + (cam.alt - h) * stepInv[k] / cosOff;
      int iy = (int)ceilf(sy);
      if (iy < 0) iy = 0;
      if (iy >= ytop) continue;
      int cx = ifloor(wx) & 63, cyy = ifloor(wy) & 63;
      const uint8_t *cc = cmap[cyy][cx];
      Col g = col(cc[0] * (1.f / 255.f) * tint.r, cc[1] * (1.f / 255.f) * tint.g, cc[2] * (1.f / 255.f) * tint.b);
      if (hmap[cyy][cx] == seaLvl) {                      // water glitters
        float s = fsin(waterT + cx * 0.9f + cyy * 1.7f) * fsin(waterT * 0.7f + cx * 0.4f);
        if (s > 0.6f) g = cadd(g, cmul(tint, (s - 0.6f) * 0.9f));
      }
      g = cmix(g, skyHor, stepFog[k]);
      float zp = z * cosOff;
      for (int y = iy; y < ytop; y++) { ib[y][c] = g; zb[y][c] = zp; }
      ytop = iy;
    }
    for (int y = 0; y < ytop; y++) {                      // the sky above
      float e = (horizonY - y) / FOCAL;
      ib[y][c] = cmix(skyHor, skyZen, clamp01(e * 1.4f));
      zb[y][c] = 1e9f;
      if (fs.tod == 2) {                                  // stars
        uint32_t hh = hash32((uint32_t)(int)(ang * 14.f + 1000.f) * 7919u + (uint32_t)(int)(e * 14.f + 1000.f));
        if ((hh & 63) == 0 && e > 0.05f) {
          float tw = 0.5f + 0.5f * fsin(fst.t * 3.f + (hh >> 8));
          ib[y][c] = cadd(ib[y][c], col(0.6f * tw, 0.6f * tw, 0.7f * tw));
        }
      }
    }
  }
  // the sun (the moon at night), with a glow
  float rel = wrapAng(SUN_YAW - cam.yaw);
  if (fabsf(rel) < 1.1f) {
    float elev = fs.tod == 1 ? 0.06f : 0.42f;
    float sx = IW * 0.5f + tanf(rel) * FOCAL, sy = horizonY - tanf(elev) * FOCAL;
    Col sc = fs.tod == 1 ? col(1.f, 0.55f, 0.2f) : fs.tod == 2 ? col(0.55f, 0.6f, 0.7f) : col(1.f, 0.95f, 0.75f);
    for (int y = (int)sy - 6; y <= (int)sy + 6; y++)
      for (int x = (int)sx - 6; x <= (int)sx + 6; x++) {
        if (x < 0 || y < 0 || x >= IW || y >= IW || zb[y][x] < 1e8f) continue;
        float d2 = (x + 0.5f - sx) * (x + 0.5f - sx) + (y + 0.5f - sy) * (y + 0.5f - sy);
        float a = d2 < 2.6f ? 1.f : 0.35f / (1.f + (d2 - 2.6f) * 0.25f);
        ib[y][x] = cadd(ib[y][x], cmul(sc, a));
      }
  }
}

static void renderClouds() {
  float wo = 0.f;                                         // inside a cloud: everything goes white
  Col woc = col(0.f, 0.f, 0.f);
  for (int i = 0; i < NCLOUD; i++) {
    Col cc = cmul(fs.tod == 2 ? col(0.25f, 0.28f, 0.4f) : fs.tod == 1 ? col(1.f, 0.7f, 0.6f) : col(1.f, 1.f, 1.f), 0.85f);
    float dx = wrapW(clouds[i].x - cam.x), dy = wrapW(clouds[i].y - cam.y), dz = (clouds[i].alt - cam.alt) * 1.6f;
    float d = sqrtf(dx * dx + dy * dy + dz * dz), rr = clouds[i].r * 1.2f;
    if (d < rr) { float k = clamp01(1.f - d / rr) * 1.6f; if (k > wo) { wo = clamp01(k); woc = cc; } }
    float sx, sy, z;
    if (!proj(clouds[i].x, clouds[i].y, clouds[i].alt, sx, sy, z) || z > ZMAX || z < 1.2f) continue;
    float r = clouds[i].r / z * FOCAL, fog = clamp01((z - 20.f) / (ZMAX - 20.f));
    cc = cmix(cc, skyHor, fog);
    int x0 = (int)(sx - r * 1.6f), x1 = (int)(sx + r * 1.6f), y0 = (int)(sy - r), y1 = (int)(sy + r);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > IW - 1) x1 = IW - 1;
    if (y1 > IW - 1) y1 = IW - 1;
    for (int y = y0; y <= y1; y++)
      for (int x = x0; x <= x1; x++) {
        if (zb[y][x] < z) continue;
        float u = (x + 0.5f - sx) / (r * 1.6f), v = (y + 0.5f - sy) / r, dd = u * u + v * v;   // a wide soft puff
        if (dd >= 1.f) continue;
        ib[y][x] = cmix(ib[y][x], cc, (1.f - dd) * 0.75f);
      }
  }
  if (wo > 0.f)
    for (int y = 0; y < IW; y++)
      for (int x = 0; x < IW; x++) ib[y][x] = cmix(ib[y][x], woc, wo * 0.8f);
}

static void renderRings() {
  if (!fs.rings) return;
  float pulse = 0.75f + 0.25f * fsin(fst.t * 6.f);
  for (int i = 0; i < NRING; i++) {
    float sx, sy, z;
    if (!proj(rings[i].x, rings[i].y, rings[i].alt, sx, sy, z) || z > ZMAX) continue;
    float r = 1.5f / z * FOCAL, fog = clamp01((z - 18.f) / (ZMAX - 18.f));
    Col rc = cmix(cmul(col(1.f, 0.78f, 0.15f), pulse * (fs.tod == 2 ? 1.2f : 1.f)), skyHor, fog * 0.7f);
    int n = (int)(r * 7.f) + 10;
    if (n > 90) n = 90;
    for (int k = 0; k < n; k++) {
      float a = k * 6.2831853f / n;
      int x = (int)(sx + fcos(a) * r), y = (int)(sy + fsin(a) * r);
      if (x < 0 || y < 0 || x >= IW || y >= IW || zb[y][x] < z) continue;
      ib[y][x] = cadd(cmul(ib[y][x], 0.3f), rc);
    }
  }
}

// the 32 x 32 turned by the bank into the 16 x 16
static void toOut() {
  float ca = fcos(cam.roll), sa = fsin(cam.roll);
  for (int oy = 0; oy < H; oy++)
    for (int ox = 0; ox < W; ox++) {
      float u = (ox - 7.5f) * OSCALE, v = (oy - 7.5f) * OSCALE;
      float px = 15.5f + u * ca - v * sa, py = 15.5f + u * sa + v * ca;
      px = clampf(px, 0.f, IW - 1.001f);
      py = clampf(py, 0.f, IW - 1.001f);
      int ix = (int)px, iy = (int)py;
      float fx = px - ix, fy = py - iy;
      Col a = cmix(ib[iy][ix], ib[iy][ix + 1], fx), b = cmix(ib[iy + 1][ix], ib[iy + 1][ix + 1], fx);
      outBuf[oy][ox] = cmix(a, b, fy);
    }
}

static void drawPlane() {                                 // the chase view: the plane from behind
  Col body = fs.tod == 2 ? col(0.35f, 0.35f, 0.42f) : col(0.85f, 0.87f, 0.92f);
  Col dim = cmul(body, 0.6f);
  outBuf[9][7] = dim; outBuf[9][8] = dim;                // the fin
  for (int x = 5; x <= 10; x++) outBuf[10][x] = dim;      // the tailplane
  outBuf[10][7] = body; outBuf[10][8] = body;
  for (int x = 3; x <= 12; x++) outBuf[11][x] = body;     // the wings
  bool blink = fmodf(fst.t, 1.2f) < 0.15f;
  outBuf[11][3] = blink ? col(1.f, 1.f, 1.f) : col(1.f, 0.05f, 0.05f);   // nav lights: red left, green right
  outBuf[11][12] = blink ? col(1.f, 1.f, 1.f) : col(0.05f, 1.f, 0.15f);
  float e = 0.25f + 0.75f * pl.thr;                       // the engine glows with the throttle
  outBuf[12][7] = col(e, e * 0.45f, e * 0.1f); outBuf[12][8] = col(e, e * 0.45f, e * 0.1f);
}

void flightDraw() {
  skyColours();
  if (fs.view == 1) {                                     // behind and a little above the plane
    cam.x = wrapPos(pl.x - fcos(pl.yaw) * 2.4f);
    cam.y = wrapPos(pl.y - fsin(pl.yaw) * 2.4f);
    cam.alt = pl.alt + 0.85f - fsin(pl.pitch) * 2.f;
    cam.pitch = pl.pitch * 0.6f - 0.27f;                // looking down a little: more land in the picture
  } else {
    cam.x = pl.x; cam.y = pl.y; cam.alt = pl.alt; cam.pitch = pl.pitch;
  }
  cam.yaw = pl.yaw;
  cam.roll = pl.roll;
  if (fs.view == 1) {                                     // the chase camera mustn't sink into a hill
    float g = hAt(cam.x, cam.y) + 0.4f;
    if (cam.alt < g) cam.alt = g;
  }
  renderGround();
  if (fs.clouds) renderClouds();
  renderRings();
  toOut();
  if (fst.crash > 0.f) {                                   // crashed: a flash, then a fireball, then dark
    float k = fst.crash / 1.6f;
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        float d = sqrtf((x - 7.5f) * (x - 7.5f) + (y - 9.5f) * (y - 9.5f));
        float ring = clamp01(1.f - fabsf(d - (1.f - k) * 12.f) * 0.5f);
        Col c = cmul(outBuf[y][x], k * 0.5f);
        c = cadd(c, cmul(col(1.f, 0.45f + 0.4f * k, 0.1f), ring * k * 1.4f));
        if (k > 0.85f) c = cadd(c, cmul(col(1.f, 1.f, 1.f), (k - 0.85f) * 5.f));
        outBuf[y][x] = c;
      }
    return;
  }
  if (fs.view == 1) drawPlane();
  if (fst.flash > 0.f)                                     // through a ring: a golden flash
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) outBuf[y][x] = cadd(outBuf[y][x], cmul(col(1.f, 0.75f, 0.2f), fst.flash * 0.45f));
  if (fst.paused) {
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) outBuf[y][x] = cmul(outBuf[y][x], 0.35f);
    for (int y = 5; y <= 10; y++) { outBuf[y][6] = col(0.9f, 0.9f, 0.9f); outBuf[y][9] = col(0.9f, 0.9f, 0.9f); }
  }
}

// what the page and the OLED show
int hudSpeed() { return (int)lroundf(pl.speed * 25.f); }                 // km/h
int hudAlt() { return (int)lroundf(pl.alt * 40.f); }                     // m above the sea
int hudAgl() { return (int)lroundf((pl.alt - hAt(pl.x, pl.y)) * 40.f); } // m above the ground
int hudHdg() { int h = (int)lroundf(pl.yaw * 57.29578f) + 90; return ((h % 360) + 360) % 360; }
