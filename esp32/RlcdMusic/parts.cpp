#include "parts.h"
#include <math.h>
#include "gfx.h"

static const uint8_t* extraMask = nullptr;
static bool maskOnly = false;
void solidMask(const uint8_t* m, bool only) { extraMask = m; maskOnly = m && only; }

bool solidAt(int x, int y) {
  if (x < 0 || x >= gfx::W || y >= gfx::H) return true;
  if (y < 0) return false;
  if (extraMask && (extraMask[y * gfx::STRIDE + (x >> 3)] & (0x80 >> (x & 7)))) return true;
  return !maskOnly && gfx::get(x, y);
}

Particle* Parts::add(uint8_t kind, float x, float y, float vx, float vy, float life) {
  if (!p || n >= MAX) return nullptr;
  Particle& q = p[n++];
  q.x = x; q.y = y; q.vx = vx; q.vy = vy; q.life = life; q.kind = kind; q.rest = 0; q.a = 0; q.va = 0; q.tag = 0;
  return &q;
}

void Parts::clear(uint8_t kind) {
  if (kind == 255) { n = 0; return; }
  int k = 0;
  for (int i = 0; i < n; i++) if (p[i].kind != kind) p[k++] = p[i];
  n = k;
}

int Parts::count(uint8_t kind) const {
  int c = 0;
  for (int i = 0; i < n; i++) c += p[i].kind == kind;
  return c;
}

void Parts::step(float dt, float gravity, float wind) {
  int k = 0;
  nHits = 0;
  for (int i = 0; i < n; i++) {
    Particle q = p[i];
    if (q.life >= 0) { q.life -= dt; if (q.life < 0) continue; }
    switch (q.kind) {
      case PK_SPARK: case PK_DROP: {
        q.vy += gravity * dt;
        q.vx += wind * 0.2f * dt;
        float nx = q.x + q.vx * dt, ny = q.y + q.vy * dt;
        if (solidAt((int)nx, (int)ny)) {
          if (nHits < MAXHITS && fabsf(q.vy) > 40) { hitX[nHits] = (int16_t)nx; hitY[nHits] = (int16_t)ny; nHits++; }
          if (q.kind == PK_DROP) {  // a drop bursts into spray
            q.kind = PK_SPARK; q.life = 0.8f;
            q.vy = -fabsf(q.vy) * 0.35f; q.vx = (q.vx + ((i * 37) % 7 - 3) * 18.0f);
            break;
          }
          bool hitX = solidAt((int)nx, (int)q.y), hitY = solidAt((int)q.x, (int)ny);
          if (hitX) q.vx = -q.vx * 0.5f;
          if (hitY || !hitX) { q.vy = -q.vy * 0.45f; q.vx *= 0.8f; }
          if (fabsf(q.vy) < 25) { q.vy = 0; if (q.life < 0 || q.life > 0.6f) q.life = 0.6f; }
        } else { q.x = nx; q.y = ny; }
        break;
      }
      case PK_BUBBLE:
        q.y += q.vy * dt;
        q.x += sinf(q.y * 0.15f + q.tag) * 12.0f * dt;
        break;
      case PK_LEAF: {
        if (q.rest) {
          if (!solidAt((int)q.x, (int)q.y + 4) && !solidAt((int)q.x - 2, (int)q.y + 4) && !solidAt((int)q.x + 2, (int)q.y + 4)) q.rest = 0;
          break;
        }
        q.va = 2.0f + fabsf(wind) * 0.05f;
        q.a += q.va * dt * ((q.tag & 1) ? 1 : -1);
        q.vy += gravity * 0.3f * dt;
        if (q.vy > 50) q.vy = 50;
        float sway = sinf(q.a * 1.3f + q.tag) * 26.0f;
        float nx = q.x + (q.vx + wind + sway) * dt, ny = q.y + q.vy * dt;
        if (nx < -8 || nx > gfx::W + 8) continue;  // blown off the screen
        if (solidAt((int)nx, (int)ny + 3) || solidAt((int)nx - 2, (int)ny + 3) || solidAt((int)nx + 2, (int)ny + 3)) {
          // slide off a pile if one side is free, otherwise lie still
          bool l = !solidAt((int)nx - 5, (int)ny + 5), r = !solidAt((int)nx + 5, (int)ny + 5);
          if (l && (!r || (q.tag & 2))) q.x = nx - 1.5f;
          else if (r) q.x = nx + 1.5f;
          else if (q.vy > 0) { q.rest = 1; q.vy = 0; q.vx = 0; }
        } else { q.x = nx; q.y = ny; }
        break;
      }
      default:
        q.x += q.vx * dt; q.y += q.vy * dt;
        break;
    }
    p[k++] = q;
  }
  n = k;
}

void drawLeaf(int cx, int cy, float a) {
  float c = cosf(a), s = sinf(a);
  for (int y = -3; y <= 3; y++)
    for (int x = -4; x <= 4; x++) {
      float u = x * c + y * s, v = -x * s + y * c;
      if (u * u / 13.0f + v * v / 2.6f <= 1.0f) gfx::px(cx + x, cy + y, !(fabsf(v) < 0.5f && fabsf(u) < 3));  // a dark middle vein
    }
}

void Parts::draw(int which) const {
  for (int i = 0; i < n; i++) {
    const Particle& q = p[i];
    if ((which == 1 && !q.rest) || (which == 2 && q.rest)) continue;
    int x = (int)q.x, y = (int)q.y;
    switch (q.kind) {
      case PK_SPARK: gfx::fill(x, y, 2, 2, true); break;
      case PK_DROP: gfx::fill(x, y - 3, 1, 4, true); gfx::px(x - 1, y, true); gfx::px(x + 1, y, true); break;
      case PK_BUBBLE: gfx::fillCircle(x, y, 3 + (q.tag % 2), false); gfx::circle(x, y, 2 + (q.tag % 2), true); break;
      case PK_LEAF: drawLeaf(x, y, q.a); break;
      default: gfx::fill(x, y, 2, 2, true); break;
    }
  }
}
