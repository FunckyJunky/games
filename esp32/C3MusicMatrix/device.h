// device.h: the MUSIC MATRIX's own settings (saved on the board, "mmatrix") and its pages
//   /device  DEVICE: rotate, panel wiring, brightness and power, when nothing plays, Bluetooth, WiFi, OLED, system,
//            firmware update from a file
//   /wifi    WIFI: pick a network (also what the setup hotspot opens by itself)
// The MUSIC STUDIO (/ and /music) is musicpage.h.
#pragma once
#include <Update.h>

#define FW_VERSION "1.0"

struct DevSet {
  uint8_t rot;        // 0-3: the picture turned 90 degrees that many times (BOOT click)
  uint8_t orient;     // 0-7: how the panel is wired (bits: 1 mirrored left-right, 2 upside down, 4 turned)
  uint8_t bright;     // 10-255: the LEDs' top brightness
  uint16_t maxMa;     // 300-1500: power limit for the panel (mA at 5 V)
  uint8_t idle;       // when nothing plays: 0 slow 3D shapes, 1 dimmed, 2 off
  uint8_t idleMin;    // 1-60: minutes without music before dimmed / off
  uint8_t oled;       // 0 off, 1 on
  uint8_t oledFlip;   // 1: the OLED upside down
};
DevSet dev = {0, 1, 102, 500, 0, 10, 1, 0};
uint16_t xyMap[H][W];                 // picture (x, y) -> LED number in the chain
uint32_t cornersUntil = 0;            // the corner test picture is shown until then
bool restartSoon = false;
uint32_t restartAt = 0;

void rebuildMap() {
  for (int y0 = 0; y0 < H; y0++)
    for (int x0 = 0; x0 < W; x0++) {
      int x = x0, y = y0;
      for (uint8_t r = 0; r < (dev.rot & 3); r++) { int t = x; x = W - 1 - y; y = t; }   // a quarter turn clockwise
      if (dev.orient & 4) { int s = x; x = y; y = s; }
      if (dev.orient & 1) x = W - 1 - x;
      if (dev.orient & 2) y = H - 1 - y;
      if (y & 1) x = W - 1 - x;                                                       // serpentine rows
      xyMap[y0][x0] = (uint16_t)(y * W + x);
    }
}

void devLoad() {
  Preferences p;
  uint8_t o = 1;
  if (p.begin("campfire", true)) { o = p.getUChar("orient", o); p.end(); }       // what the campfire had
  if (p.begin("c3music", true)) { o = p.getUChar("orient", o); p.end(); }
  dev.orient = o;
  if (p.begin("mmatrix", true)) {
    dev.rot = p.getUChar("rot", dev.rot) & 3;
    dev.orient = p.getUChar("orient", dev.orient) & 7;
    dev.bright = constrain(p.getUChar("bright", dev.bright), 10, 255);
    dev.maxMa = constrain(p.getUShort("maxma", dev.maxMa), 300, 1500);
    dev.idle = min<uint8_t>(p.getUChar("idle", dev.idle), 2);
    dev.idleMin = constrain(p.getUChar("idlemin", dev.idleMin), 1, 60);
    dev.oled = p.getUChar("oled", dev.oled) ? 1 : 0;
    dev.oledFlip = p.getUChar("oflip", dev.oledFlip) ? 1 : 0;
    p.getString("btname", btName, sizeof(btName));
    if (!btName[0]) strcpy(btName, "MUSIC MATRIX");
    p.end();
  }
  rebuildMap();
}

void devSave() {
  Preferences p;
  p.begin("mmatrix", false);
  p.putUChar("rot", dev.rot); p.putUChar("orient", dev.orient); p.putUChar("bright", dev.bright);
  p.putUShort("maxma", dev.maxMa); p.putUChar("idle", dev.idle); p.putUChar("idlemin", dev.idleMin);
  p.putUChar("oled", dev.oled); p.putUChar("oflip", dev.oledFlip);
  p.end();
}

void devRotate() { dev.rot = (dev.rot + 1) & 3; rebuildMap(); devSave(); }

// ---------------------------------------------------------------- JSON
String jsonStr(const char *s) {
  String o = "\"";
  for (const char *c = s; *c; c++) {
    if (*c == '"' || *c == '\\') { o += '\\'; o += *c; }
    else if ((uint8_t)*c < 0x20) o += ' ';
    else o += *c;
  }
  return o + "\"";
}

// /ds: the DEVICE page's state
void webDevState() {
  char title[64];
  musLockTake();
  strlcpy(title, mus.title, sizeof(title));
  uint8_t link = mus.link, st = mus.state;
  musLockGive();
  String j = "{";
  j += "\"rot\":" + String(dev.rot) + ",\"orient\":" + String(dev.orient) + ",\"bright\":" + String(dev.bright);
  j += ",\"maxma\":" + String(dev.maxMa) + ",\"idle\":" + String(dev.idle) + ",\"idlemin\":" + String(dev.idleMin);
  j += ",\"oled\":" + String(dev.oled) + ",\"oflip\":" + String(dev.oledFlip);
  j += ",\"corners\":" + String((int32_t)(cornersUntil - millis()) > 0 ? 1 : 0);
  j += ",\"addr\":" + jsonStr(btAddr) + ",\"bt\":" + jsonStr(btName) + ",\"link\":" + String(link) + ",\"playing\":" + String(st == 1 ? 1 : 0);
  j += ",\"title\":" + jsonStr(title);
  j += ",\"ssid\":" + jsonStr(Net::ssid) + ",\"online\":" + String(Net::online() ? 1 : 0) + ",\"ip\":" + jsonStr(Net::online() ? Net::ip() : "");
  j += ",\"rssi\":" + String(Net::online() ? WiFi.RSSI() : 0) + ",\"setup\":" + String(Net::setupMode ? 1 : 0) + ",\"ap\":" + jsonStr(Net::apName);
  j += ",\"fw\":\"" FW_VERSION "\",\"up\":" + String(millis() / 1000) + ",\"heap\":" + String(ESP.getFreeHeap());
  j += ",\"diag\":" + jsonStr(Net::diagLine) + "}";
  webJson(j);
}

// /dset?rot=&orient=&bright=&maxma=&idle=&idlemin=&oled=&oflip=&corners=1&btname=
void webDevSet() {
  if (reqHas("rot")) dev.rot = (uint8_t)argInt("rot", 0, 3, dev.rot);
  if (reqHas("orient")) { dev.orient = (uint8_t)argInt("orient", 0, 7, dev.orient); cornersUntil = millis() + 20000; }
  if (reqHas("bright")) dev.bright = (uint8_t)argInt("bright", 10, 255, dev.bright);
  if (reqHas("maxma")) dev.maxMa = (uint16_t)argInt("maxma", 300, 1500, dev.maxMa);
  if (reqHas("idle")) dev.idle = (uint8_t)argInt("idle", 0, 2, dev.idle);
  if (reqHas("idlemin")) dev.idleMin = (uint8_t)argInt("idlemin", 1, 60, dev.idleMin);
  if (reqHas("oled")) dev.oled = argInt("oled", 0, 1, dev.oled);
  if (reqHas("oflip")) dev.oledFlip = argInt("oflip", 0, 1, dev.oledFlip);
  if (reqHas("corners")) cornersUntil = argInt("corners", 0, 1, 0) ? millis() + 20000 : 0;
  if (reqHas("btname")) {
    String n = reqArg("btname");
    n.trim();
    if (n.length() > 0 && n.length() < sizeof(btName)) {
      Preferences p; p.begin("mmatrix", false); p.putString("btname", n); p.end();
      restartSoon = true; restartAt = millis() + 1500;               // Bluetooth takes the name when it starts
    }
  }
  rebuildMap();
  FastLED.setMaxPowerInVoltsAndMilliamps(5, dev.maxMa);
  oled.setPowerSave(dev.oled ? 0 : 1);
  oled.setDisplayRotation(dev.oledFlip ? U8G2_R2 : U8G2_R0);
  devSave();
  webDevState();
}

// /dcmd?c=rotate|restart|forget|wifisetup|nowifi
void webDevCmd() {
  String c = reqArg("c");
  if (c == "rotate") devRotate();
  else if (c == "restart") { restartSoon = true; restartAt = millis() + 800; }
  else if (c == "forget") { NimBLEDevice::deleteAllBonds(); restartSoon = true; restartAt = millis() + 800; }
  else if (c == "wifisetup") Net::startSetup();
  else if (c == "nowifi") Net::stopSetup();
  webDevState();
}

// ---------------------------------------------------------------- WIFI
// /wscan: the networks around (the first call starts a scan; ask again)
void webWifiScan() {
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_FAILED) { WiFi.scanNetworks(true); webJson("{\"busy\":1}"); return; }
  if (n == WIFI_SCAN_RUNNING) { webJson("{\"busy\":1}"); return; }
  String j = "{\"nets\":[";
  int shown = 0;
  for (int i = 0; i < n && shown < 20; i++) {
    String s = WiFi.SSID(i);
    if (!s.length()) continue;
    bool dup = false;
    for (int k = 0; k < i; k++) if (WiFi.SSID(k) == s) { dup = true; break; }
    if (dup) continue;
    if (shown++) j += ",";
    j += "{\"s\":" + jsonStr(s.c_str()) + ",\"r\":" + String(WiFi.RSSI(i)) + ",\"o\":" + String(WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? 1 : 0) + "}";
  }
  j += "]}";
  WiFi.scanDelete();
  WiFi.scanNetworks(true);                                              // fresh for next time
  webJson(j);
}

// /wsave (s, p): save and try the network
void webWifiSave() {
  String s = reqArg("s"), pw = reqArg("p");
  if (!s.length() || s.length() > 32 || pw.length() > 64) { webSrv.send(400, "text/plain", "bad"); return; }
  Net::save(s.c_str(), pw.c_str());
  Net::tryNow();
  webDevState();
}

static const char WIFI_PAGE[] = R"HTML(<!doctype html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>MUSIC MATRIX wifi</title>
<style>
body{margin:0;background:#05020f;color:#cfc6ff;font:15px/1.5 ui-monospace,Consolas,Menlo,monospace;-webkit-tap-highlight-color:transparent}
main{max-width:480px;margin:0 auto;padding:14px}
h1{font-size:22px;margin:6px 0 0;letter-spacing:4px;background:linear-gradient(90deg,#ff5fa8,#a066ff,#28c8f0,#5fffb0);-webkit-background-clip:text;background-clip:text;color:transparent}
.sub,.hint{color:#7a6fa8;font-size:13px}.box{border:1px solid #2c1f5a;border-radius:12px;padding:12px;margin:12px 0;background:#0b0620}
h2{font-size:13px;letter-spacing:2px;color:#a066ff;margin:0 0 6px}b{color:#fff}a{color:#28c8f0}
button{background:#1a1040;color:#ece6ff;border:1px solid #5a3fb0;border-radius:8px;padding:11px;font:inherit;width:100%;margin:4px 0;text-align:left;min-height:44px}
button.go{background:linear-gradient(135deg,#ff5fa8,#a066ff);color:#0b0018;font-weight:bold;text-align:center}
input{width:100%;box-sizing:border-box;background:#120a30;color:#fff;border:1px solid #5a3fb0;border-radius:8px;padding:11px;font:inherit;font-size:16px;margin:4px 0}
.net span{float:right;color:#9d92d0}#msg{color:#5fffb0;min-height:1.5em}
</style></head><body><main>
<h1>WIFI</h1><div class="sub">MUSIC MATRIX joins your WiFi for its settings pages and the songs' tempo. The music itself comes from your iPhone over Bluetooth.</div>
<div class="box"><h2>NOW</h2><div id="now">...</div><div id="msg"></div></div>
<div class="box"><h2>PICK YOUR NETWORK</h2><div id="nets" class="hint">Looking...</div><button id="again">LOOK AGAIN</button></div>
<div class="box"><h2>NETWORK AND PASSWORD</h2>
<input id="s" placeholder="network name" autocapitalize="off" autocorrect="off">
<input id="p" type="password" placeholder="password" autocapitalize="off" autocorrect="off">
<label class="hint"><input type="checkbox" id="show" style="width:auto"> show the password</label>
<button class="go" id="save">SAVE AND CONNECT</button>
<div class="hint">If this page stops answering, join the WiFi <b id="apn"></b> again: the board may switch channel while it connects.</div></div>
<button id="skip">USE IT WITHOUT WIFI (CLOSE THE SETUP HOTSPOT)</button>
<p class="sub"><a href="/">MUSIC STUDIO</a> &middot; <a href="/device">DEVICE</a></p>
</main><script>
const $=i=>document.getElementById(i);let st={},saved=0;
const esc=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
async function get(u,o){try{const r=await fetch(u,o);return r.ok?await r.json():null}catch(e){return null}}
async function state(){const s=await get('/ds');if(!s)return;st=s;$('apn').textContent=s.ap;
 $('now').innerHTML=s.online?'On <b>'+esc(s.ssid)+'</b>: open <a href="http://music.local/">music.local</a> or <a href="http://'+esc(s.ip)+'/">'+esc(s.ip)+'</a>':s.ssid?'Connecting to <b>'+esc(s.ssid)+'</b>...':'No network yet.';
 if(saved&&s.online)$('msg').textContent='Connected. On your home WiFi, open music.local or '+s.ip+'.';
 else if(saved&&Date.now()-saved>25000)$('msg').textContent='Not connected yet: check the password and save again.'}
async function scan(){const r=await get('/wscan');if(!r||r.busy){setTimeout(scan,1500);return}
 r.nets.sort((a,b)=>b.r-a.r);$('nets').innerHTML='';
 if(!r.nets.length)$('nets').textContent='No networks found.';
 for(const n of r.nets){const b=document.createElement('button');b.className='net';
  b.innerHTML=esc(n.s)+'<span>'+(n.o?'open ':'')+(n.r>-60?'&#9679;&#9679;&#9679;':n.r>-72?'&#9679;&#9679;&#9675;':'&#9679;&#9675;&#9675;')+'</span>';
  b.onclick=()=>{$('s').value=n.s;$('p').focus()};$('nets').appendChild(b)}}
$('again').onclick=()=>{$('nets').textContent='Looking...';scan()};
$('show').onchange=()=>{$('p').type=$('show').checked?'text':'password'};
$('save').onclick=async()=>{const s=$('s').value.trim();if(!s){$('s').focus();return}
 $('msg').textContent='Connecting to '+s+'...';saved=Date.now();
 await get('/wsave',{method:'POST',body:new URLSearchParams({s,p:$('p').value})})};
$('skip').onclick=async()=>{await get('/dcmd?c=nowifi');$('msg').textContent='Setup hotspot closed. Hold BOOT 3 s to open it again.'};
scan();state();setInterval(state,2000);
</script></body></html>)HTML";

void webWifiPage() {
  webSrv.sendHeader("Cache-Control", "no-store");
  webSrv.send_P(200, "text/html", WIFI_PAGE);
}

// ---------------------------------------------------------------- DEVICE page
static const char DEVICE_PAGE[] = R"HTML(<!doctype html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>MUSIC MATRIX device</title>
<style>
body{margin:0;background:#05020f;color:#cfc6ff;font:15px/1.5 ui-monospace,Consolas,Menlo,monospace;-webkit-tap-highlight-color:transparent}
body:before{content:"";position:fixed;inset:0;background:radial-gradient(circle at 20% 0,#3a0d5c55,transparent 55%),radial-gradient(circle at 90% 30%,#0b4d7a44,transparent 50%);pointer-events:none}
main{position:relative;max-width:520px;margin:0 auto;padding:14px}
h1{font-size:24px;margin:6px 0 0;letter-spacing:4px;background:linear-gradient(90deg,#ff5fa8,#a066ff,#28c8f0,#5fffb0);-webkit-background-clip:text;background-clip:text;color:transparent}
.sub,.hint{color:#7a6fa8;font-size:12px;margin:4px 0}.sub{font-size:13px}
.box{border:1px solid #2c1f5a;border-radius:12px;padding:12px;margin:12px 0;background:#0b0620cc}
h2{font-size:13px;letter-spacing:2px;color:#a066ff;margin:0 0 6px}b{color:#fff}a{color:#28c8f0}
button{background:#1a1040;color:#ece6ff;border:1px solid #5a3fb0;border-radius:8px;padding:9px 11px;font:inherit;cursor:pointer;min-height:42px;touch-action:manipulation}
button.on{background:linear-gradient(135deg,#ff5fa8,#a066ff);color:#0b0018;border-color:#ff8fc4;font-weight:bold}
.big{width:100%;padding:13px;font-weight:bold;letter-spacing:1px;margin-top:6px}
.g4{display:grid;grid-template-columns:repeat(4,1fr);gap:6px}.g3{display:grid;grid-template-columns:repeat(3,1fr);gap:6px}
.row{display:flex;gap:10px;align-items:center;margin:8px 0}.row label{width:104px;color:#9d92d0;font-size:12px}
.row output{min-width:62px;text-align:right;color:#fff;font-size:13px;white-space:nowrap}
input[type=range]{flex:1;accent-color:#a066ff}
input[type=text]{flex:1;min-width:0;background:#120a30;color:#fff;border:1px solid #5a3fb0;border-radius:8px;padding:10px;font:inherit;font-size:16px}
.kv{display:grid;grid-template-columns:auto 1fr;gap:2px 12px;font-size:13px}.kv span:nth-child(odd){color:#9d92d0}
.pnl{width:132px;height:132px;margin:6px auto;display:grid;grid-template-columns:repeat(2,1fr);gap:4px;transition:transform .25s}
.pnl i{border-radius:6px;display:flex;align-items:center;justify-content:center;font-style:normal;font-size:11px;color:#000;font-weight:bold}
.bar{height:10px;border:1px solid #2c1f5a;border-radius:6px;overflow:hidden;margin-top:6px}.bar i{display:block;height:100%;width:0;background:linear-gradient(90deg,#28c8f0,#a066ff,#ff5fa8)}
</style></head><body><main>
<h1>DEVICE</h1><div class="sub">MUSIC MATRIX &middot; <a href="/">MUSIC STUDIO</a> &middot; <a href="/wifi">WIFI</a></div>

<div class="box"><h2>ROTATE THE PICTURE</h2>
<div class="pnl" id="pnl"><i style="background:#ff5f5f">TOP</i><i style="background:#5fffb0">&nbsp;</i><i style="background:#28c8f0">&nbsp;</i><i style="background:#fff">&nbsp;</i></div>
<div class="g4" id="rot"></div>
<button class="big" id="rot90">&#8635; TURN 90&deg; (same as a click on BOOT)</button>
<div class="hint">For standing the panel on another side. Everything turns: the letters, the 3D shapes, the bars.</div></div>

<div class="box"><h2>PANEL WIRING</h2>
<div class="g4" id="ori"></div>
<button class="big" id="corners">SHOW THE CORNER TEST</button>
<div class="hint">The MATRIX TEST's ORIENT number. With ROTATE at 0&deg;: red top left, green top right, blue bottom left, white bottom right, the yellow arrow up. Only needed if the picture is mirrored.</div></div>

<div class="box"><h2>BRIGHTNESS AND POWER</h2>
<div class="row"><label>BRIGHTNESS</label><input type="range" id="bright" min="10" max="255"><output id="bright_o"></output></div>
<div class="row"><label>POWER LIMIT</label><input type="range" id="maxma" min="300" max="1500" step="100"><output id="maxma_o"></output></div>
<div class="hint">The panel never draws more than the POWER LIMIT; it dims the picture instead. A laptop's USB port: 500 mA. A 2 A phone charger: up to 1000 mA. Wired without the extra parts, stay at 1000 mA or below.</div></div>

<div class="box"><h2>WHEN NOTHING PLAYS</h2>
<div class="g3" id="idle"></div>
<div class="row"><label>AFTER</label><input type="range" id="idlemin" min="1" max="60"><output id="idlemin_o"></output></div>
<div class="hint">SHAPES: slow 3D shapes and now and then a reminder to play music. DIMMED or OFF: after that many minutes without music. Music wakes it at once.</div></div>

<div class="box"><h2>BLUETOOTH (YOUR iPHONE)</h2>
<div id="bts" class="hint">...</div>
<div class="row"><input type="text" id="btname" maxlength="24" autocapitalize="characters"><button id="btsave">RENAME</button></div>
<div class="hint">The name on the iPhone's Bluetooth list. Renaming restarts the board.</div>
<button class="big" id="forget">FORGET MY iPHONE</button>
<div class="hint">Then on the iPhone: Settings &rsaquo; Bluetooth &rsaquo; (i) next to the old name &rsaquo; Forget This Device, and pair again. Use this if it won't connect.</div></div>

<div class="box"><h2>WIFI</h2><div id="wf" class="hint">...</div>
<a href="/wifi"><button class="big">CHANGE THE WIFI NETWORK</button></a>
<button class="big" id="hot">OPEN THE SETUP HOTSPOT</button></div>

<div class="box"><h2>THE SMALL SCREEN (OLED)</h2>
<div class="g3"><button id="oled">ON</button><button id="oflip">UPSIDE DOWN</button></div>
<div class="hint">It shows the song, the scene, the tempo and the board's address.</div></div>

<div class="box"><h2>BOOT BUTTON</h2>
<div class="kv"><span>click</span><span>turn the picture 90&deg;</span><span>double-click</span><span>next scene</span><span>triple-click</span><span>play / pause on the iPhone</span><span>hold 3 s</span><span>WiFi setup hotspot</span></div></div>

<div class="box"><h2>SYSTEM</h2><div class="kv" id="sys"></div>
<button class="big" id="restart">RESTART</button>
<h2 style="margin-top:14px">UPDATE FROM A FILE</h2>
<input type="file" id="fw" accept=".bin" style="width:100%;margin:6px 0">
<button class="big" id="upd">INSTALL THIS FIRMWARE</button><div class="bar"><i id="updb"></i></div><div class="hint" id="updm">Or install a new version in Chrome at error.blue/c3/flash.</div></div>
</main><script>
const $=i=>document.getElementById(i);let d={};
const esc=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
async function get(u){try{const r=await fetch(u);return r.ok?await r.json():null}catch(e){return null}}
function set(q){get('/dset?'+q).then(s=>{if(s)show(s)})}
const ROT=['0&deg;','90&deg;','180&deg;','270&deg;'],IDLE=['SHAPES','DIMMED','OFF'];
ROT.forEach((t,i)=>{const b=document.createElement('button');b.innerHTML=t;b.onclick=()=>set('rot='+i);$('rot').appendChild(b)});
for(let i=0;i<8;i++){const b=document.createElement('button');b.textContent=i;b.onclick=()=>set('orient='+i);$('ori').appendChild(b)}
IDLE.forEach((t,i)=>{const b=document.createElement('button');b.textContent=t;b.onclick=()=>set('idle='+i);$('idle').appendChild(b)});
const fmt={bright:v=>Math.round(v/2.55)+'%',maxma:v=>(v/1000).toFixed(1)+' A',idlemin:v=>v+' min'};
for(const k of ['bright','maxma','idlemin']){const e=$(k);e.oninput=()=>{$(k+'_o').textContent=fmt[k](+e.value)};e.onchange=()=>set(k+'='+e.value)}
$('rot90').onclick=async()=>{const s=await get('/dcmd?c=rotate');if(s)show(s)};
$('corners').onclick=()=>set('corners='+(d.corners?0:1));
$('oled').onclick=()=>set('oled='+(d.oled?0:1));$('oflip').onclick=()=>set('oflip='+(d.oflip?0:1));
$('btsave').onclick=()=>{const n=$('btname').value.trim();if(n){set('btname='+encodeURIComponent(n));$('bts').textContent='Restarting with the new name...'}};
let fg=0;$('forget').onclick=async()=>{if(!fg){fg=1;$('forget').textContent='TAP AGAIN TO FORGET';setTimeout(()=>{fg=0;$('forget').textContent='FORGET MY iPHONE'},4000);return}
 await get('/dcmd?c=forget');$('forget').textContent='FORGOTTEN: RESTARTING'};
$('hot').onclick=async()=>{const s=await get('/dcmd?c=wifisetup');if(s)show(s)};
$('restart').onclick=async()=>{await get('/dcmd?c=restart');$('sys').textContent='Restarting...'};
$('upd').onclick=()=>{const f=$('fw').files[0];if(!f){$('updm').textContent='Choose a .bin file first.';return}
 const x=new XMLHttpRequest(),fd=new FormData();fd.append('fw',f,f.name);
 x.upload.onprogress=e=>{if(e.lengthComputable)$('updb').style.width=(100*e.loaded/e.total)+'%'};
 x.onload=()=>{$('updm').textContent=x.responseText};x.onerror=()=>{$('updm').textContent='The upload broke off: try again.'};
 $('updm').textContent='Installing: keep this page open...';x.open('POST','/update');x.send(fd)};
function show(s){d=s;
 [...$('rot').children].forEach((b,i)=>b.classList.toggle('on',i==s.rot));$('pnl').style.transform='rotate('+(90*s.rot)+'deg)';
 [...$('ori').children].forEach((b,i)=>b.classList.toggle('on',i==s.orient));
 [...$('idle').children].forEach((b,i)=>b.classList.toggle('on',i==s.idle));
 $('corners').classList.toggle('on',!!s.corners);$('corners').textContent=s.corners?'CORNER TEST ON (TAP TO STOP)':'SHOW THE CORNER TEST';
 for(const k of ['bright','maxma','idlemin'])if(document.activeElement!==$(k)){$(k).value=s[k];$(k+'_o').textContent=fmt[k](s[k])}
 $('oled').classList.toggle('on',!!s.oled);$('oled').textContent=s.oled?'ON':'OFF';$('oflip').classList.toggle('on',!!s.oflip);
 if(document.activeElement!==$('btname'))$('btname').value=s.bt;
 $('bts').innerHTML=s.link==3?'Connected'+(s.playing?': playing <b>'+esc(s.title)+'</b>':' (nothing playing)'):s.link==2?'Your iPhone is connecting...':'Waiting for your iPhone: Settings &rsaquo; Bluetooth &rsaquo; <b>'+esc(s.bt)+'</b> (address '+esc(s.addr)+')';
 $('wf').innerHTML=s.online?'On <b>'+esc(s.ssid)+'</b> ('+s.rssi+' dBm): <a href="http://music.local/">music.local</a> or <a href="http://'+esc(s.ip)+'/">'+esc(s.ip)+'</a>':(s.ssid?'Not connected to <b>'+esc(s.ssid)+'</b>.':'No network saved.')+(s.setup?' Setup hotspot: <b>'+esc(s.ap)+'</b>':'');
 const up=s.up,h=Math.floor(up/3600),m=Math.floor(up/60)%60;
 $('sys').innerHTML='<span>firmware</span><span>MUSIC MATRIX '+esc(s.fw)+'</span><span>running</span><span>'+h+' h '+m+' min</span><span>memory free</span><span>'+Math.round(s.heap/1024)+' KB</span><span>now</span><span>'+esc(s.diag)+'</span>'}
get('/ds').then(s=>{if(s)show(s)});setInterval(()=>get('/ds').then(s=>{if(s)show(s)}),2500);
</script></body></html>)HTML";

void webDevicePage() {
  webSrv.sendHeader("Cache-Control", "no-store");
  webSrv.send_P(200, "text/html", DEVICE_PAGE);
}

// /update: a new firmware (.bin) uploaded from the DEVICE page
bool updOk = false;
void webUpdateDone() {
  webSrv.sendHeader("Connection", "close");
  if (updOk) {
    webSrv.send(200, "text/plain", "Installed. The board restarts with it now.");
    restartSoon = true; restartAt = millis() + 800;
  } else webSrv.send(200, "text/plain", String("Not installed: ") + Update.errorString());
}
void webUpdateChunk() {
  HTTPUpload &u = webSrv.upload();
  if (u.status == UPLOAD_FILE_START) { updOk = false; Update.begin(UPDATE_SIZE_UNKNOWN); }
  else if (u.status == UPLOAD_FILE_WRITE) { if (Update.write(u.buf, u.currentSize) != u.currentSize) Update.abort(); }
  else if (u.status == UPLOAD_FILE_END) updOk = Update.end(true);
  else if (u.status == UPLOAD_FILE_ABORTED) Update.abort();
}

// "/": the MUSIC STUDIO, or the WIFI page for a phone on the setup hotspot
void webRoot() {
  if (Net::fromHotspot(webSrv.client()) && !Net::online()) webWifiPage();
  else webMusicPage();
}
void webNotFound() {                                    // the phone's "is there internet?" checks: open the WIFI page
  if (Net::fromHotspot(webSrv.client())) {
    webSrv.sendHeader("Location", "http://192.168.4.1/wifi");
    webSrv.send(302, "text/plain", "");
  } else webSrv.send(404, "text/plain", "not here");
}

void deviceSetup() {
  webSrv.on("/", webRoot);
  webSrv.on("/device", webDevicePage);
  webSrv.on("/ds", webDevState);
  webSrv.on("/dset", webDevSet);
  webSrv.on("/dcmd", webDevCmd);
  webSrv.on("/wifi", webWifiPage);
  webSrv.on("/wscan", webWifiScan);
  webSrv.on("/wsave", webWifiSave);
  webSrv.on("/update", HTTP_POST, webUpdateDone, webUpdateChunk);
  webSrv.onNotFound(webNotFound);
}
