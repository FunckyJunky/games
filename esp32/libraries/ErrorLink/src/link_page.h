// The PHONE SETUP page (192.168.4.1 on the board's own WiFi). Same look as ERROR-OLED's setup page.
#pragma once
static const char LINK_PAGE[] PROGMEM = R"HTML(<!doctype html><html><head><meta charset=utf-8>
<meta name=viewport content="width=device-width,initial-scale=1"><title>ERROR-LINK SETUP</title><style>
body{background:#000;color:#9fe6ff;font:15px/1.4 ui-monospace,Consolas,monospace;margin:0;padding:12px;max-width:640px}
h1{font-size:17px;background:#9fe6ff;color:#000;padding:4px 8px;margin:0 0 8px}
h2{font-size:15px;margin:22px 0 6px;border-bottom:1px solid #2a6a80;padding-bottom:2px}
label{display:block;margin:12px 0 3px;color:#6cc3e0}
input{background:#000;color:#9fe6ff;border:1px solid #9fe6ff;font:inherit;padding:8px;box-sizing:border-box;width:100%}
button{background:#9fe6ff;color:#000;border:0;font:bold 15px ui-monospace,Consolas,monospace;padding:9px 14px;margin:10px 6px 0 0;cursor:pointer}
button.b2{background:#000;color:#9fe6ff;border:1px solid #9fe6ff}
.chip{display:inline-block;border:1px solid #2a6a80;margin:3px;padding:4px 8px;cursor:pointer}
.dim{color:#5aa}#st{color:#fff;min-height:1.4em}.bar{display:inline-block;width:5px;margin-right:1px;background:#9fe6ff;vertical-align:bottom}
table{border-collapse:collapse;margin-top:4px}td{padding:2px 10px 2px 0}td:first-child{color:#6cc3e0}
</style></head><body>
<h1>ERROR-LINK SETUP</h1><div id=st>...</div>
<h2>WIFI</h2>
<form id=f><label>WIFI NETWORK <span class=dim>(tap one below)</span></label><input type=text name=ssid id=ssid autocomplete=off autocapitalize=off>
<div id=nets><span class=dim>scanning...</span></div>
<label>PASSWORD <span class=dim>(empty = keep the saved one)</span></label><input type=password name=pass autocomplete=off>
<h2>BOARD</h2>
<label>BOARD NAME</label><input type=text name=name id=name maxlength=24 autocapitalize=characters>
<label>UPDATE CHANNEL <span class=dim>(the board installs what's published at error.blue/c3/ch/&lt;channel&gt;)</span></label>
<input type=text name=chan id=chan maxlength=16 autocapitalize=off>
<button type=submit>SAVE + CONNECT</button><button type=button class=b2 onclick="post('/scan').then(()=>setTimeout(info,4500))">SCAN WIFI</button></form>
<h2>THIS BOARD</h2><table id=me></table>
<p class=dim>After SAVE the board joins your WiFi, this hotspot goes away and the board starts its app.
Hold the BOOT button for 3 seconds any time to come back here.</p>
<script>
const $=id=>document.getElementById(id),esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const post=(u,d)=>fetch(u,{method:'POST',body:new URLSearchParams(d||{})}).then(r=>r.json()).catch(()=>({}));
const bars=r=>{let n=r>-60?4:r>-70?3:r>-80?2:1,h='';for(let i=0;i<4;i++)h+='<span class=bar style="height:'+(4+i*3)+'px;opacity:'+(i<n?1:.25)+'"></span>';return h};
let filled=false;
async function info(){const j=await fetch('/info.json').then(r=>r.json()).catch(()=>null);if(!j)return;
 $('st').textContent=j.msg||('WIFI: '+(j.state||'-'));
 if(!filled){$('ssid').value=j.ssid;$('name').value=j.name;$('chan').value=j.chan;filled=true}
 if(j.nets.length)$('nets').innerHTML=j.nets.map(n=>'<span class=chip data-s="'+esc(n.ssid)+'">'+esc(n.ssid)+' '+bars(n.rssi)+(n.open?'':' *')+'</span>').join('');
 $('me').innerHTML=[['BOARD ID',j.id],['APP',j.app],['BUILD',j.build],['CHANNEL',j.chan]].map(r=>'<tr><td>'+r[0]+'<td>'+esc(r[1])).join('')}
$('nets').onclick=e=>{const c=e.target.closest('.chip');if(c)$('ssid').value=c.dataset.s};
$('f').onsubmit=async e=>{e.preventDefault();$('st').textContent='SAVING...';const r=await post('/save',Object.fromEntries(new FormData($('f'))));$('st').textContent=r.msg||'SAVED'};
info();setInterval(info,2500);
</script></body></html>)HTML";
