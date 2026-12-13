// portal.h: WiFi set up from the phone, without the cable. The board opens its own network (MATRIX-XXXX, the password on
// its little screen); joining it pops up a page (a captive portal: every address leads to it) that lists the networks
// around; pick yours, type its password, Connect. Once on it, the page shows the link to the web app from anywhere.
// Opens by itself when no WiFi is saved (or the saved one stays out of reach for 3 minutes), and when BOOT is held 6 s.
// Closes 2 minutes after the board got on the WiFi, or after 30 minutes.
#pragma once
#include <WebServer.h>
#include <DNSServer.h>

WebServer *portal = nullptr;
DNSServer *portalDns = nullptr;
char apName[20] = "", apPass[10] = "";
uint32_t portalUntil = 0, portalOkAt = 0;
volatile uint8_t staReason = 0;                     // why the WiFi let go last (the router said no, not found...)

const char *reasonText(uint8_t r) {
  switch (r) {
    case 0: return "";
    case 2: case 15: case 202: case 204: case 205: return "wrong password";
    case 201: return "network not found";
    case 203: return "the router refused it";
    default: return "could not connect";
  }
}
void wifiEvents() {
  static bool done = false;
  if (done) return;
  done = true;
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) { staReason = info.wifi_sta_disconnected.reason; }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t) { staReason = 0; }, ARDUINO_EVENT_WIFI_STA_GOT_IP);
}

static const char PORTAL_PAGE[] PROGMEM = R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>MATRIX WiFi</title><style>
body{margin:0;background:#211c27;color:#f1ece2;font:17px/1.45 -apple-system,system-ui,sans-serif}
main{max-width:480px;margin:0 auto;padding:22px 18px 40px}h1{font:800 34px/1 ui-monospace,monospace;letter-spacing:.06em;margin:0 0 6px}
p{margin:0 0 14px;color:#a39bad}.box{background:#2c2634;border-radius:14px;padding:14px 16px;margin:14px 0}
button,input{font:inherit;color:inherit}input{width:100%;box-sizing:border-box;background:#211c27;border:1px solid #463e52;border-radius:9px;padding:12px;margin:6px 0}
.go{width:100%;border:0;border-radius:9px;padding:13px;background:#ffc46b;color:#2a1d07;font-weight:600;margin-top:8px}
.q{background:transparent;border:1px solid #463e52;border-radius:9px;padding:9px 14px;color:#f1ece2}
.net{display:flex;justify-content:space-between;width:100%;text-align:left;background:transparent;border:1px solid #463e52;border-radius:9px;padding:11px 12px;margin:5px 0;color:#f1ece2}
.net small{color:#a39bad}.ok{color:#73f0c4}.no{color:#ff7d90}label{display:flex;gap:8px;align-items:center;color:#a39bad;font-size:15px}
label input{width:auto;margin:0}</style></head><body><main>
<h1>MATRIX</h1><p>Connect it to your WiFi. Then it runs from your phone wherever you are.</p>
<div id="setup"><div class="box"><div id="list"><p>Looking for networks…</p></div><button class="q" id="again">Look again</button></div>
<div class="box"><input id="s" placeholder="WiFi name" autocapitalize="off" autocorrect="off" autocomplete="off">
<input id="p" type="password" placeholder="Password" autocapitalize="off" autocorrect="off" autocomplete="off">
<label><input type="checkbox" id="show"> Show the password</label><button class="go" id="join">Connect</button><p id="msg" style="margin:12px 0 0"></p></div></div>
<div id="done" hidden><div class="box"><p class="ok" style="font-size:20px;margin-bottom:6px">Connected.</p><p id="on"></p>
<p>Your MATRIX from anywhere (open it once you are back on your own WiFi or mobile data, then Share &rsaquo; Add to Home Screen):</p>
<input id="link" readonly><button class="go" id="copy">Copy the link</button>
<p style="margin-top:12px">This setup network closes in 2 minutes.</p></div></div>
<script>
const $=i=>document.getElementById(i),wait=ms=>new Promise(r=>setTimeout(r,ms));
async function j(u,o){const r=await fetch(u,o);return r.json()}
function nets(l,err){const b=$('list');b.textContent='';if(!l.length){b.innerHTML='<p>'+(err?'No networks: '+err:'No networks heard')+'. Type the name below.</p>';return}
l.sort((a,c)=>c.r-a.r).forEach(n=>{const e=document.createElement('button');e.className='net';e.innerHTML='<span></span><small></small>';e.firstChild.textContent=n.s;
e.lastChild.textContent=(n.r>-60?'strong':n.r>-75?'good':'weak')+(n.e?'':', open');e.onclick=()=>{$('s').value=n.s;$('p').focus()};b.append(e)})}
async function scan(go){$('list').innerHTML='<p>Looking for networks (up to 20 seconds)…</p>';if(go)try{await j('/scan?go=1')}catch(e){}
for(let i=0;i<30;i++){await wait(800);let d;try{d=await j('/scan')}catch(e){continue}if(d.busy)continue;nets(d.nets||[],d.err);return}
$('list').innerHTML='<p>The search took too long. Type the name below.</p>'}
$('again').onclick=()=>scan(1);$('show').onchange=()=>{$('p').type=$('show').checked?'text':'password'};
$('join').onclick=async()=>{const s=$('s').value.trim();if(!s){$('msg').textContent='Pick or type the WiFi name.';return}
$('msg').className='';$('msg').textContent='Connecting to '+s+'…';try{await j('/join',{method:'POST',body:new URLSearchParams({s,p:$('p').value})})}catch(e){}
for(let i=0;i<40;i++){await wait(1000);let d;try{d=await j('/state')}catch(e){continue}
if(d.on){$('setup').hidden=true;$('done').hidden=false;$('on').textContent='MATRIX is on '+d.ssid+'.';$('link').value=d.link;return}
if(d.why&&i>5){$('msg').className='no';$('msg').textContent=s+': '+d.why+'. Check it and press Connect again.';return}}
$('msg').className='no';$('msg').textContent='It did not connect. Check the name and password and press Connect again.'};
$('copy').onclick=()=>{const l=$('link');l.select();l.setSelectionRange(0,999);try{navigator.clipboard.writeText(l.value)}catch(e){}try{document.execCommand('copy')}catch(e){}$('copy').textContent='Copied'};
scan(0);
</script></main></body></html>)HTML";

void portalPage() {
  portal->sendHeader("Cache-Control", "no-store");
  portal->send_P(200, "text/html", PORTAL_PAGE);
}
void portalScanReq() {
  String o;
  if (portal->hasArg("go")) { scanTries = 0; o = scanStart() ? "{\"busy\":1}" : String("{\"nets\":[],\"err\":\"") + scanErr + "\"}"; }
  else {
    int n = WiFi.scanComplete();
    if (n == WIFI_SCAN_RUNNING) o = "{\"busy\":1}";
    else if (n < 0) { if (!scanAt) { scanStart(); o = "{\"busy\":1}"; } else { o = "{\"nets\":[],\"err\":\"the scan did not finish\"}"; scanAt = 0; } }
    else {
      o = "{\"nets\":[";
      int k = 0;
      for (int i = 0; i < n && k < 20; i++) {
        String s = WiFi.SSID(i);
        bool dup = !s.length();
        for (int j = 0; j < i && !dup; j++) dup = WiFi.SSID(j) == s;
        if (dup) continue;
        if (k++) o += ',';
        o += "{\"s\":"; jstr(o, s.c_str()); o += ",\"r\":"; o += WiFi.RSSI(i); o += ",\"e\":"; o += WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? 0 : 1; o += '}';
      }
      o += "]}";
    }
  }
  portal->send(200, "application/json", o);
}
void wifiSave(const char *s, const char *p) {
  strlcpy(wifiSsid, s, sizeof wifiSsid);
  strlcpy(wifiPass, p, sizeof wifiPass);
  Preferences pr;
  if (pr.begin("c3matrix", false)) { pr.putString("ssid", wifiSsid); pr.putString("pass", wifiPass); pr.end(); }
}
void portalJoin() {
  String s = portal->arg("s"), p = portal->arg("p");
  s.trim();
  if (!s.length() || s.length() >= sizeof wifiSsid || p.length() >= sizeof wifiPass) { portal->send(200, "application/json", "{\"ok\":0}"); return; }
  wifiSave(s.c_str(), p.c_str());
  staReason = 0;
  WiFi.disconnect(false, false);
  WiFi.begin(wifiSsid, wifiPass);
  wifiBegunAt = millis();
  portal->send(200, "application/json", "{\"ok\":1}");
}
void portalState() {
  String o = "{\"on\":"; o += wifiOn() ? 1 : 0;
  o += ",\"ssid\":"; jstr(o, wifiSsid);
  o += ",\"why\":\""; o += wifiOn() ? "" : reasonText(staReason); o += '"';
  o += ",\"link\":\"https://error.blue/c3/matrix/#"; o += relayId; o += ':'; o += homeCode; o += "\"}";   // behind the WiFi password on the screen
  portal->send(200, "application/json", o);
}

bool portalOn() { return portal != nullptr; }
void portalStart(uint32_t minutes) {
  if (portal) { portalUntil = millis() + minutes * 60000u; return; }
  wifiEvents();
  if (!wifiStarted) { WiFi.persistent(false); WiFi.setHostname("matrix"); }
  if (!WiFi.mode(WIFI_AP_STA)) {
    Serial.printf("[wifi] the setup network could not start (%u bytes free)\n", (unsigned)ESP.getFreeHeap());
    return;
  }
  wifiStarted = true;
  WiFi.setTxPower(WIFI_POWER_11dBm);
  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  snprintf(apName, sizeof apName, "MATRIX-%02X%02X", mac[4], mac[5]);
  for (int i = 0; i < 8; i++) apPass[i] = '0' + esp_random() % 10;   // on the screen: only who sees the board joins
  apPass[8] = 0;
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
  WiFi.softAP(apName, apPass);
  portalDns = new DNSServer();
  portalDns->setErrorReplyCode(DNSReplyCode::NoError);
  portalDns->start(53, "*", IPAddress(192, 168, 4, 1));   // every name leads here: the phone pops the page up
  portal = new WebServer(80);
  portal->on("/", portalPage);
  portal->on("/scan", portalScanReq);
  portal->on("/join", HTTP_POST, portalJoin);
  portal->on("/state", portalState);
  portal->onNotFound(portalPage);                  // captive.apple.com/hotspot-detect.html, generate_204...: the page
  portal->begin();
  portalUntil = millis() + minutes * 60000u;
  portalOkAt = 0;
  scanTries = 0;
  scanStart();
  Serial.printf("[wifi] setup network %s (password %s) open\n", apName, apPass);
}
void portalStop() {
  if (!portal) return;
  portal->stop(); delete portal; portal = nullptr;
  portalDns->stop(); delete portalDns; portalDns = nullptr;
  WiFi.softAPdisconnect(true);
  if (!wifiSsid[0]) { WiFi.mode(WIFI_OFF); wifiStarted = false; }   // nothing to join: the radio off, the memory back
  Serial.println("[wifi] setup network closed");
}
void portalStep(uint32_t now) {
  static bool autoTried = false;
  // no WiFi saved, or the saved one out of reach for 3 minutes after the start: the setup network opens by itself
  if (!autoTried && !portal && now > 4000 && (!wifiSsid[0] || (now > 180000 && !wifiOn()))) {
    if (wifiSsid[0] || now < 30000) { autoTried = true; portalStart(30); }
  }
  if (!portal) return;
  portalDns->processNextRequest();
  portal->handleClient();
  if (wifiOn() && !portalOkAt) portalOkAt = now ? now : 1;
  if ((portalOkAt && now - portalOkAt > 120000) || (int32_t)(now - portalUntil) >= 0) portalStop();
}
// /wap?on=1|0 : the setup network on (30 minutes) or off, from the web app over USB
void webWifiAp() {
  if (!viaUsb) { webJson("{\"err\":\"usb only\"}"); return; }
  if (argInt("on", 0, 1, 1)) portalStart(30); else portalStop();
  webWifi();
}
