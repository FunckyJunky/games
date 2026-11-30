// jsapp.h: runs a web app (a JavaScript file from error.blue/cube/apps/) on the cube, with Duktape.
// The same file runs in the browser at error.blue/cube/apps/run.html. The API is in public/cube/apps/README.md.
#pragma once
#include <stdint.h>
#include <stddef.h>

bool jsStart(const char* id, const char* src, size_t n, char* err, size_t errLen);   // false = didn't start (err says why)
void jsStop();
bool jsRunning();
// newspaper type for firmware screens: font 0 regular, 1 italic, 2 bold, 3 headline, 4 masthead, 5 big digits;
// align 0 left, 1 centre, 2 right; returns the width
int paperText(const char* s, int x, int y, uint16_t c, int font, int align = 0);
int paperWidth(const char* s, int font);
const char* jsAppId();                                  // the app that runs ("" = none)
bool jsFrame(uint32_t dtMs, char* err, size_t errLen);   // update + draw into fb; false = the app crashed
void jsTouch(const char* type, int x, int y);
void jsSwipe(const char* dir);
bool jsKey(const char* k);                               // true = the app used it
void jsMsg(const char* json);                            // from the control page
void jsFetched(int id, int status, const char* body);
bool jsWantsExit();
bool jsWantsAwake();                                     // stayAwake(false): the screen may go to sleep while the app runs
int jsFps();
bool jsKeep();                                           // the app asked keep(true): draw() goes into a picture kept between frames
bool jsOverlay(char* err, size_t errLen);                // overlay(): on top of the kept picture, not kept (menus, text)
