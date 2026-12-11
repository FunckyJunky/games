// NOTIFY MATRIX on a PC: plays made-up notifications through notify_art.h and writes the frames
// (16x16 RGB bytes each, 30 a second) for sim/run.sh to turn into LED-looking GIFs and contact sheets.
//   sim <out.bin> <style> <colors> <seconds> "<cat>|<bundle>|<app>|<title>|<message>" [call] [key=value ...]
#include "../notify_art.h"
#include "../fire.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
using namespace na;

int main(int argc, char **argv) {
  if (argc < 6) { fprintf(stderr, "sim out.bin style colors seconds \"cat|bundle|app|title|msg\" [call] [k=v]\n"); return 1; }
  FILE *f = fopen(argv[1], "wb");
  cfg.style = (uint8_t)atoi(argv[2]);
  cfg.colors = (uint8_t)atoi(argv[3]);
  float secs = (float)atof(argv[4]);
  NoteIn nt; memset(&nt, 0, sizeof nt);
  std::string s = argv[5], part[5];
  for (int i = 0, k = 0; i < (int)s.size(); i++) { if (s[i] == '|' && k < 4) k++; else part[k] += s[i]; }
  nt.cat = (uint8_t)atoi(part[0].c_str());
  strncpy(nt.bundle, part[1].c_str(), 63); strncpy(nt.app, part[2].c_str(), 31);
  strncpy(nt.title, part[3].c_str(), 103); strncpy(nt.msg, part[4].c_str(), 403);
  bool call = false, idle = false;
  int fireScene = -1, burnSec = 0, feedTest = 0, goOutAt = -1;
  int fresh = 3;
  for (int i = 6; i < argc; i++) {
    std::string a = argv[i];
    if (a == "call") { call = true; continue; }
    size_t e = a.find('=');
    std::string k = a.substr(0, e); int v = atoi(a.substr(e + 1).c_str());
    if (k == "intro") cfg.intro = v; else if (k == "depth") cfg.depth = v; else if (k == "motion") cfg.motion = v;
    else if (k == "speed") cfg.speed = v; else if (k == "back") cfg.backdrop = v; else if (k == "bold") cfg.bold = v;
    else if (k == "show") cfg.show = v; else if (k == "glint") cfg.glint = v; else if (k == "idle") { cfg.idle = v; idle = true; }
    else if (k == "fire") fireScene = v; else if (k == "burn") burnSec = v; else if (k == "curve") fs::set.curve = v;
    else if (k == "coal") fs::set.coalPct = v; else if (k == "fcolor") fs::set.fcolor = v; else if (k == "smoke") fs::set.smoke = v;
    else if (k == "goout") goOutAt = v; else if (k == "feedtest") feedTest = v; else if (k == "remain") fs::set.remain = v;
    else if (k == "fresh") fresh = v; else if (k == "rep") cfg.repeats = v; else if (k == "seed") rng = v;
  }
  if (fireScene >= 0) {
    fs::heatLutInit(); fs::set.scene = (uint8_t)fireScene; idle = true;
    if (feedTest) { fs::set.feed = 1; fs::set.feedFirst = 1; fs::set.feedAdd = 1; fs::set.feedMax = 10; }
    else fs::light(0, burnSec * 1000u);
  }
  if (!idle) start(nt, call);
  float dt = 1.f / 30.f;
  int frames = (int)(secs * 30), shown = 0;
  for (int i = 0; i < frames; i++) {
    float t = i * dt;
    if (fireScene >= 0) {
      uint32_t now = (uint32_t)(t * 1000.f);
      if (feedTest) {                                    // notifications at 2, 20 and 30 s; read (cleared) at 210 s
        if (i == 60 || i == 600 || i == 900) { fs::feed(now, i == 60 ? 4 : i == 600 ? 6 : 1); }
        fs::waitingNotes = t < 210.f ? (i >= 900 ? 3 : i >= 600 ? 2 : i >= 60 ? 1 : 0) : 0;
        if (i % 300 == 0) printf("t=%.0f %s left %u\n", t, fs::BURN_NAMES[fs::burn.state], (unsigned)(fs::leftMs(now) / 1000));
      }
      if (goOutAt >= 0 && i == goOutAt * 30) fs::goOut(now, 20000);   // the iPhone left
      fs::burnUpdate(now);
      clearImg();
      if (fs::burning()) {
        fs::fireDraw(t, dt, now);
        for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) img[y][x] = col(fs::outBuf[y][x].r, fs::outBuf[y][x].g, fs::outBuf[y][x].b);
      }
    } else if (idle) idleFrame(t, dt, 14, 7, (int)t % 60, fresh, hexc(0x25D366));
    else {
      if (call && t > secs - 1.2f) callEnd();
      if (!frame(t, dt) && i > 10) { shown = i; break; }
    }
    uint8_t px[N * N * 3];
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) {
        Col c = img[y][x];
        float v[3] = { c.r, c.g, c.b };
        for (int k = 0; k < 3; k++) px[(y * N + x) * 3 + k] = (uint8_t)(clamp01(v[k]) * 255.f + 0.5f);
      }
    fwrite(px, 1, sizeof px, f);
    shown = i + 1;
  }
  fclose(f);
  printf("%d frames, style %s, text %d columns, %d words, %.1f s body\n", shown, STYLE_NAMES[play.style], text.n, nWords, play.bodyLen);
  return 0;
}
