// core.h: the PLAYER's Lua side, the same on the board and on the PC (sim/run.cpp). A script draws in draw(t), called
// 30 times a second. x, y from 0, top left; colours 0-255. Lua errors jump out of these functions: no C++ objects in them.
//   cls([r,g,b])  px(x,y,r,g,b)  get(x,y)->r,g,b  rect(x,y,w,h,r,g,b)  line(x0,y0,x1,y1,r,g,b)  circle(x,y,rad,r,g,b)
//   text(s,x,y,r,g,b)->width   small 3x5 letters   big(s,x,y,r,g,b)   5x7 figures and :
//   hsv(h,s,v)->r,g,b (0-1)    time()->hour,min,sec,day,month,year,weekday (1 = Sunday),millisecond or nil    ms()
//   bright(5-255) the whole panel, until the next restart    wiring(1: zigzag rows, 0: not) kept    oled(line1,line2,line3)
//   input()->string, once, when a new one was sent (a move in a game), else nil: the board then keeps a line open for it
//   save(name,number)  load_(name)->number or nil      and Lua's math, string, table, utf8, coroutine
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <Lua54.h>
#include <initializer_list>

namespace core {
// what the board (or the PC) gives
extern uint32_t (*ms)();
extern bool (*now)(int out[8]);
extern void (*bright)(int);
extern void (*wiring)(int);
extern void (*save)(const char*, float);
extern bool (*load)(const char*, float*);
extern bool (*input)(char*, size_t);               // the newest input, once
extern bool wants;                                 // this script asked for input()
extern float img[16][16][3];
extern char oledL[3][19];
extern char err[160];
bool start(const char* src, size_t n, const char* name);   // false: err says why
bool start(lua_Reader rd, void* ud, const char* name);     // ... read piece by piece (from a file): no copy of the script in memory
bool frame(float t);
void stop();
size_t memory();
}

#ifdef CORE_IMPL
namespace core {
uint32_t (*ms)(); bool (*now)(int out[8]); void (*bright)(int); void (*wiring)(int); void (*save)(const char*, float); bool (*load)(const char*, float*);
bool (*input)(char*, size_t) = nullptr; bool wants = false;
float img[16][16][3]; char oledL[3][19]; char err[160] = "";
static lua_State* L = nullptr; static size_t used = 0; static uint32_t t0 = 0;
#if CONFIG_IDF_TARGET_ESP32S3
#define CORE_MEM 150000                            // a script's memory, bytes
#else
#define CORE_MEM 70000
#endif
#define CORE_MS 1500                               // a frame that takes longer is stopped
static void* alloc(void*, void* p, size_t o, size_t n) {
  if (!p) o = 0;
  if (!n) { free(p); used -= o; return nullptr; }
  if (used - o + n > CORE_MEM && n > o) return nullptr;
  void* q = realloc(p, n);
  if (q) used = used - o + n;
  return q;
}
static void hook(lua_State* l, lua_Debug*) { if (ms() - t0 > CORE_MS) luaL_error(l, "too slow (over 1.5 s)"); }
static void dot(int x, int y, const float c[3]) { if (x >= 0 && y >= 0 && x < 16 && y < 16) memcpy(img[y][x], c, 12); }
static int I(lua_State* l, int i) { return (int)floorf((float)luaL_checknumber(l, i) + 0.5f); }
static void C(lua_State* l, int i, float c[3]) { for (int k = 0; k < 3; k++) c[k] = (float)luaL_optnumber(l, i + k, 0) / 255.f; }
static int l_cls(lua_State* l) { float c[3]; C(l, 1, c); for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) dot(x, y, c); return 0; }
static int l_px(lua_State* l) { float c[3]; C(l, 3, c); dot(I(l, 1), I(l, 2), c); return 0; }
static int l_get(lua_State* l) { int x = I(l, 1), y = I(l, 2); bool in = x >= 0 && y >= 0 && x < 16 && y < 16; for (int k = 0; k < 3; k++) lua_pushnumber(l, in ? img[y][x][k] * 255.f : 0); return 3; }
static int l_rect(lua_State* l) { float c[3]; C(l, 5, c); int x0 = I(l, 1), y0 = I(l, 2), w = I(l, 3), h = I(l, 4);
  for (int y = y0 < 0 ? 0 : y0; y < y0 + h && y < 16; y++) for (int x = x0 < 0 ? 0 : x0; x < x0 + w && x < 16; x++) dot(x, y, c); return 0; }
static int l_line(lua_State* l) { float c[3]; C(l, 5, c); float x = I(l, 1), y = I(l, 2), dx = I(l, 3) - x, dy = I(l, 4) - y; float n = fmaxf(fabsf(dx), fabsf(dy)); if (n > 200) n = 200;
  for (int i = 0; i <= (int)n; i++) dot((int)lroundf(x + (n ? dx * i / n : 0)), (int)lroundf(y + (n ? dy * i / n : 0)), c); return 0; }
static int l_circle(lua_State* l) { float c[3]; C(l, 4, c); float cx = luaL_checknumber(l, 1), cy = luaL_checknumber(l, 2), r = luaL_checknumber(l, 3);
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r) dot(x, y, c); return 0; }
// 3x5: 15 bits, rows from the top, for ' ' .. 'Z'
static const uint16_t SM[59] = {
  0,0x2482,0x5A00,0x5F7D,0x3C9E,0x52A5,0x2AAB,0x2400,0x1491,0x4494,0x5550&0x7FFF,0x05D0,0x0014,0x01C0,0x0002,0x12A4,
  0x7B6F,0x2C97,0x73E7,0x73CF,0x5BC9,0x79CF,0x79EF,0x7292,0x7BEF,0x7BCF,0x0410,0x0414,0x1511,0x0E38,0x4454,0x7282,0x7BE7,
  0x7BED,0x6BAE,0x7927,0x6B6E,0x79A7,0x79A4,0x796F,0x5BED,0x7497,0x126F,0x5BAD,0x4927,0x5FED,0x5FFD&0x7FFF,0x7B6F,0x7BE4,0x7B79,0x7BAD,0x79CF,0x7492,0x5B6F,0x5B6A,0x5BFD,0x5AAD,0x5A92,0x72A7 };
static int l_text(lua_State* l) {
  size_t n; const char* s = luaL_tolstring(l, 1, &n); int x0 = I(l, 2), y0 = I(l, 3), x = x0; float c[3]; C(l, 4, c);
  for (size_t i = 0; i < n && i < 200; i++, x += 4) {
    int ch = (uint8_t)s[i]; if (ch >= 'a' && ch <= 'z') ch -= 32;
    if (ch < 32 || ch > 90 || x > 15 || x < -3) continue;
    for (int b = 0; b < 15; b++) if (SM[ch - 32] >> (14 - b) & 1) dot(x + b % 3, y0 + b / 3, c);
  }
  lua_pushinteger(l, (int)n * 4 - 1); return 1; }
static const uint8_t BG[11][7] = { {14,17,17,17,17,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31}, {31,2,4,2,1,17,14}, {2,6,10,18,31,2,2},
  {31,16,30,1,1,17,14}, {6,8,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14}, {14,17,17,15,1,2,12}, {0,4,0,0,0,4,0} };
static int l_big(lua_State* l) {
  size_t n; const char* s = luaL_tolstring(l, 1, &n); int x = I(l, 2), y0 = I(l, 3); float c[3]; C(l, 4, c);
  for (size_t i = 0; i < n && i < 40; i++, x += 7) if (s[i] >= '0' && s[i] <= ':') for (int y = 0; y < 7; y++) for (int k = 0; k < 5; k++) if (BG[s[i] - '0'][y] >> (4 - k) & 1) dot(x + k, y0 + y, c);
  return 0; }
static int l_hsv(lua_State* l) {
  float h = luaL_checknumber(l, 1), s = luaL_optnumber(l, 2, 1), v = luaL_optnumber(l, 3, 1);
  for (int k = 0; k < 3; k++) { float q = h * 6.f + (k == 0 ? 5 : k == 1 ? 3 : 1); q -= 6.f * floorf(q / 6.f); float m = fminf(q, 4.f - q); m = m < 0 ? 0 : m > 1 ? 1 : m; lua_pushnumber(l, 255.f * v * (1.f - s * m)); }
  return 3; }
static int l_time(lua_State* l) { int o[8] = { 0 }; if (!now(o)) { lua_pushnil(l); return 1; } for (int k = 0; k < 8; k++) lua_pushinteger(l, o[k]); return 8; }
static int l_ms(lua_State* l) { lua_pushinteger(l, (int)(ms() & 0x7FFFFFFF)); return 1; }
static int l_bright(lua_State* l) { bright((int)luaL_checknumber(l, 1)); return 0; }
static int l_wiring(lua_State* l) { wiring((int)luaL_checknumber(l, 1)); return 0; }
static int l_nokey(lua_State* l) { lua_pushnil(l); return 1; }   // (there is no remote; older scripts still ask)
static int l_oled(lua_State* l) { for (int i = 0; i < 3; i++) snprintf(oledL[i], sizeof oledL[i], "%s", luaL_optstring(l, i + 1, "")); return 0; }
static int l_save(lua_State* l) { save(luaL_checkstring(l, 1), luaL_checknumber(l, 2)); return 0; }
static int l_load(lua_State* l) { float v; if (load(luaL_checkstring(l, 1), &v)) lua_pushnumber(l, v); else lua_pushnil(l); return 1; }
static int l_input(lua_State* l) { static char b[704]; wants = true; if (input && input(b, sizeof b)) lua_pushstring(l, b); else lua_pushnil(l); return 1; }
static int l_print(lua_State* l) { printf("[lua] %s\n", luaL_tolstring(l, 1, nullptr)); return 0; }
static bool fail() { const char* m = lua_tostring(L, -1); snprintf(err, sizeof err, "%s", m ? m : "?"); lua_pop(L, 1); return false; }
void stop() { if (L) lua_close(L); L = nullptr; used = 0; wants = false; memset(oledL, 0, sizeof oledL); }
size_t memory() { return used; }
static int setup(lua_State* l) {                   // (inside a pcall: running out of memory here is an error, not a crash)
  static const luaL_Reg LIB[] = { { "_G", luaopen_base }, { "math", luaopen_math }, { "string", luaopen_string }, { "table", luaopen_table },
                                  { "utf8", luaopen_utf8 }, { "coroutine", luaopen_coroutine }, { nullptr, nullptr } };
  for (const luaL_Reg* r = LIB; r->func; r++) { luaL_requiref(l, r->name, r->func, 1); lua_pop(l, 1); }
  for (const char* n : { "dofile", "loadfile" }) { lua_pushnil(l); lua_setglobal(l, n); }
  static const luaL_Reg F[] = { { "cls", l_cls }, { "px", l_px }, { "get", l_get }, { "rect", l_rect }, { "line", l_line }, { "circle", l_circle }, { "text", l_text },
    { "big", l_big }, { "hsv", l_hsv }, { "time", l_time }, { "ms", l_ms }, { "key", l_nokey }, { "bright", l_bright }, { "wiring", l_wiring }, { "oled", l_oled }, { "save", l_save }, { "load_", l_load }, { "input", l_input }, { "print", l_print } };
  for (auto& f : F) lua_register(l, f.name, f.func);
  return 0;
}
struct Buf { const char* s; size_t n; };
static const char* bufRead(lua_State*, void* u, size_t* n) { Buf* b = (Buf*)u; *n = b->n; b->n = 0; return *n ? b->s : nullptr; }
bool start(const char* src, size_t n, const char* name) { Buf b = { src, n }; return start(bufRead, &b, name); }
bool start(lua_Reader rd, void* ud, const char* name) {
  stop(); err[0] = 0; memset(img, 0, sizeof img);
  L = lua_newstate(alloc, nullptr);
  if (!L) { strcpy(err, "no memory"); return false; }
  lua_gc(L, LUA_GCINC, 110, 400, 0);               // tidy up often: the connection needs the memory too
  t0 = ms();
  lua_pushcfunction(L, setup);
  if (lua_pcall(L, 0, 0, 0)) return fail();
  lua_sethook(L, hook, LUA_MASKCOUNT, 5000);
  char chunk[32]; snprintf(chunk, sizeof chunk, "=%s", name);
  if (lua_load(L, rd, ud, chunk, "t") || lua_pcall(L, 0, 0, 0)) return fail();
  if (lua_getglobal(L, "draw") != LUA_TFUNCTION) { lua_pop(L, 1); snprintf(err, sizeof err, "%s: no function draw(t)", name); return false; }
  lua_pop(L, 1);
  return true;
}
bool frame(float t) {
  if (!L) return false;
  t0 = ms();
  lua_getglobal(L, "draw"); lua_pushnumber(L, t);
  return lua_pcall(L, 1, 0, 0) ? fail() : true;
}
}  // namespace core
#endif
