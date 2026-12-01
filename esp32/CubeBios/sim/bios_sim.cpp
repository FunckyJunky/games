// bios_sim.cpp: ERROR-BIOS on a PC, for screenshots. The hardware is pretend: WiFi "HOME-WIFI", an SD card in
// /tmp/biossim/sd, error.blue's files from the repo's public/ folder (BIOS_WEB), downloads and loading take a moment.
//   g++ -O2 -std=c++17 -I.. -o biossim bios_sim.cpp ../bios_ui.cpp
//   printf 'wait 500\nshot list\ntap 240 140\nshot info\n' | BIOS_WEB=../../../public ./biossim /tmp/shots
// Commands: wait MS, tap X Y, key N (1 - 2 + 3 hold+ 4 hold- 5 PWR), shot NAME, todo update (a firmware asked)
#include "../bios.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <string>
#include <sys/stat.h>

uint16_t* fb = nullptr;
static uint32_t now = 0;
static std::string out = "/tmp/biossim", root = "/tmp/biossim";
static bool online = false, slotHas = true, wantTodo = false;
static char slotI[16] = "news", slotV[16] = "1.2.2";
static int shots = 0;

static std::string real(const char* p) { return root + p; }   // "/sd/..." -> /tmp/biossim/sd/...
uint32_t hwMs() { return now; }
void hwShow() {}
bool hwSd() { return !getenv("BIOS_NOSD"); }
const char* hwSdInfo() { return "119.1 GB"; }
bool hwOnline() { return online; }
const char* hwSsidNow() { return online ? "HOME-WIFI" : ""; }
int hwSaved(char (*s)[33], int max) { if (getenv("BIOS_NOWIFI")) return 0; if (max) strcpy(s[0], "HOME-WIFI"); return 1; }
bool hwConnectSaved(Progress p) { if (p) p(-1, "HOME-WIFI"); now += 2000; online = !getenv("BIOS_NOWIFI"); return online; }
bool hwConnect(const char* ssid, const char*, Progress p) { if (p) p(-1, ssid); now += 3000; online = true; return true; }
int hwScan(Net* o, int max) {
  static const Net N[] = {{"HOME-WIFI", -52, false, true}, {"Ziggo4821", -70, false, false}, {"KPN-Guest", -75, true, false}, {"iPhone van Alex", -81, false, false}};
  int n = 0; for (auto& x : N) if (n < max) o[n++] = x; now += 2500; return n;
}
int hwFetch(const char* path, char* buf, int max) {
  if (!online) return -1;
  std::string p = path; size_t q = p.find('?'); if (q != std::string::npos) p = p.substr(0, q);
  std::string f = std::string(getenv("BIOS_WEB") ? getenv("BIOS_WEB") : "../../../public") + p;
  FILE* fp = fopen(f.c_str(), "rb"); if (!fp) return -404;
  int n = fread(buf, 1, max, fp); fclose(fp); return n;
}
bool hwDownload(const char* path, const char* file, uint32_t, const char*, Progress p) {
  for (int i = 0; i <= 100; i += 25) { if (p) p(i, "TO THE SD CARD"); now += 400; }
  std::string d = real(file); system(("mkdir -p \"$(dirname '" + d + "')\"").c_str());
  FILE* f = fopen(d.c_str(), "wb"); if (!f) return false; fputs("firmware", f); fclose(f);
  printf("DOWNLOAD %s -> %s\n", path, file); return true;
}
bool hwFlash(const char* file, const char* path, uint32_t, const char*, Progress p) {
  for (int i = 0; i <= 100; i += 20) { if (p) p(i, file ? "FROM THE SD CARD" : "FROM ERROR.BLUE"); now += 500; }
  printf("FLASH %s\n", file ? file : path); return true;
}
bool hwSlot(char* id, char* ver) { if (!slotHas) return false; strcpy(id, slotI); strcpy(ver, slotV); return true; }
void hwSetSlot(const char* id, const char* ver) { snprintf(slotI, 16, "%s", id); snprintf(slotV, 16, "%s", ver); slotHas = true; }
void hwBoot() { printf("BOOT %s %s\n", slotI, slotV); }
void hwPowerOff() { printf("POWER OFF\n"); }
bool hwTodo(char* w, int n) { if (!wantTodo) return false; snprintf(w, n, "update"); wantTodo = false; return true; }
bool hwReadFile(const char* path, char* buf, int max, int* n) {
  FILE* f = fopen(real(path).c_str(), "rb"); if (!f) return false; *n = fread(buf, 1, max, f); fclose(f); return true;
}
bool hwWriteFile(const char* path, const char* buf, int n) {
  std::string d = real(path); system(("mkdir -p \"$(dirname '" + d + "')\"").c_str());
  FILE* f = fopen(d.c_str(), "wb"); if (!f) return false; fwrite(buf, 1, n, f); fclose(f); return true;
}
long hwFileSize(const char* path) { struct stat st; return stat(real(path).c_str(), &st) == 0 ? (long)st.st_size : -1; }
void hwBattery(int* pct, bool* usb) { *pct = 87; *usb = true; }

static void shot(const char* name) {
  std::string f = out + "/" + name + ".ppm";
  FILE* fp = fopen(f.c_str(), "wb"); if (!fp) return;
  fprintf(fp, "P6\n480 480\n255\n");
  for (int i = 0; i < SCR * SCR; i++) { uint16_t c = fb[i]; uint8_t px[3] = {(uint8_t)((c >> 8) & 0xF8), (uint8_t)((c >> 3) & 0xFC), (uint8_t)((c << 3) & 0xF8)}; fwrite(px, 1, 3, fp); }
  fclose(fp); shots++;
}
int main(int argc, char** argv) {
  if (argc > 1) out = argv[1];
  if (getenv("BIOS_EMPTY")) slotHas = false;
  if (getenv("BIOS_TODO")) wantTodo = true;
  mkdir(out.c_str(), 0777);
  fb = (uint16_t*)calloc(SCR * SCR, 2);
  uiBegin();
  char line[256];
  while (fgets(line, sizeof(line), stdin)) {
    char cmd[16] = ""; int a = 0, b = 0; char s[64] = "";
    sscanf(line, "%15s", cmd);
    if (!strcmp(cmd, "wait")) { sscanf(line, "%*s %d", &a); for (int t = 0; t < a; t += 20) { now += 20; uiLoop(); } }
    else if (!strcmp(cmd, "tap")) { sscanf(line, "%*s %d %d", &a, &b); uiTap(a, b); uiLoop(); }
    else if (!strcmp(cmd, "key")) { sscanf(line, "%*s %d", &a); uiKey(a); uiLoop(); }
    else if (!strcmp(cmd, "shot")) { sscanf(line, "%*s %63s", s); uiLoop(); shot(s); }
  }
  printf("%d shots\n", shots);
  return 0;
}
