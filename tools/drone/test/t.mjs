// offline test: node test/t.mjs <folder with tile-results> <out folder>. Tiles recorded earlier, everything else made up.
import {createRequire} from 'module';import fs from 'fs';import http from 'http';import path from 'path';const {chromium}=createRequire('/')('playwright');
const [,,DIR,OUT]=process.argv,Q={};for(const f of fs.readdirSync(DIR).filter(f=>f.endsWith('.txt'))){const s=fs.readFileSync(DIR+'/'+f,'utf8');for(const m of s.matchAll(/(Q1[04]_\d+_\d+|W\d{4}):([A-Za-z0-9+/=]+):E/g)){const k=m[1][0]=='W'?'14/8406/'+m[1].slice(1):m[1].slice(1).replace(/_/g,'/');Q[k]=Buffer.from(m[2],'base64')}}
console.log('tiles',Object.keys(Q).join(' '));
const PUB=path.resolve('../../public'),MT={html:'text/html',js:'text/javascript',png:'image/png',woff2:'font/woff2',webmanifest:'application/json'};
const srv=http.createServer((q,r)=>{let p=q.url.split('?')[0];if(p.endsWith('/'))p+='index.html';if(p=='/other/glovia/m.glovia'){r.setHeader('content-type','text/html');return r.end(FAKE)}const f=PUB+p;if(!fs.existsSync(f)){r.statusCode=404;return r.end()}r.setHeader('content-type',MT[f.split('.').pop()]||'application/octet-stream');r.end(fs.readFileSync(f))}).listen(8123);
const FAKE=`<script>const h=parent.gloHut,L=parent.LOG=[];const m={conf:(k,v)=>v,set(s,l){L.push('set '+s)},said(){},frame(){},start(){m.set('wait','');setTimeout(()=>m.set('on',''),300)},halt(){m.set('off','')},note:x=>L.push('note '+x),app:x=>(L.push('app '+x),true),log:x=>L.push('log '+x),book:()=>[{k:'2026-12-27',title:'Wind',x:'Vandaag vlogen we.',log:''}],show:f=>L.push('show '+f.size),line(){}};h.join(m)</script>`;
const wx={c:3,w:14};const b=await chromium.launch({args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});const ctx=await b.newContext({viewport:{width:390,height:760},deviceScaleFactor:3,geolocation:{longitude:4.7605,latitude:52.9570},permissions:['geolocation'],hasTouch:true});
await ctx.route(/openfreemap/,r=>{const u=r.request().url(),m=/\/(\d+\/\d+\/\d+)(\.pbf)?/.exec(u);if(!m||/planet$/.test(u))return r.fulfill({json:{tiles:['https://tiles.openfreemap.org/planet/x/{z}/{x}/{y}.pbf']}});return Q[m[1]]?r.fulfill({body:Q[m[1]],contentType:'application/x-protobuf',headers:{'access-control-allow-origin':'*'}}):r.fulfill({status:204,headers:{'access-control-allow-origin':'*'}})});
await ctx.route(/open-meteo/,r=>r.fulfill({json:{current:{temperature_2m:7,weather_code:wx.c,wind_speed_10m:wx.w,precipitation:0,cloud_cover:60,visibility:wx.c==45?200:20000,snow_depth:0}}}));
await ctx.route(/nominatim/,r=>r.fulfill({json:[{lat:'53.0550',lon:'4.7970',name:'Den Burg',display_name:'Den Burg, Texel, Noord-Holland, Nederland'}]}));
await ctx.route(/api\/glo/,r=>r.fulfill({json:{ok:true,text:'Grey roofs and a canal with boats.'}}));
const p=await ctx.newPage();p.on('pageerror',e=>console.log('PAGEERROR',e.message,e.stack?.slice(0,400)));p.on('console',m=>/error|warn/.test(m.type())&&console.log(m.type(),m.text().slice(0,300)));
const shot=n=>p.screenshot({path:OUT+'/'+n+'.png',scale:'css'}),ev=f=>p.evaluate(f);const run=async(s,n)=>{await p.evaluate(s=>{app.hold=true;for(let i=0;i<s*20;i++)app.step(.05);app.draw()},s);n&&await shot(n)};
await p.goto('http://localhost:8123/other/drone/');await p.waitForSelector('#go:not([hidden])',{timeout:60000});console.log('ready',await p.textContent('#lt'));await shot('0');
await ev(()=>(localStorage.setItem('glovia.code',JSON.stringify('A'.repeat(24))),localStorage.setItem('glovia.mini','1')));await p.click('#go');await p.waitForTimeout(2500);
for(let i=0;i<40&&!(await ev(()=>app.LIST().length>40));i++)await p.waitForTimeout(500);await run(3);console.log('chunks',await ev(()=>app.LIST().length),'facts',await ev(()=>app.facts()));
await ev(()=>{app.OPT.licht='dag';app.light()});await run(2,'1dag');
for(const[n,c,w]of[['2regen',65,40],['3mist',45,5],['4sneeuw',75,12]]){await p.evaluate(([c,w])=>app.WX={code:c,c:3,wind:w,mm:1,cloud:100,vis:200,snow:0,n:'x'},[c,w]);await run(1,n)}
await ev(()=>{app.OPT.licht='nacht';app.light();app.WX={code:0,c:3,wind:5,cloud:10,vis:2e4,snow:0,n:'helder'}});await run(1,'5nacht');await ev(()=>{app.OPT.licht='dag';app.light()});
for(const r of['auto','bus','trein']){console.log(await p.evaluate(r=>app.order('we zitten in de '+r),r));await run(1,'6'+r)}console.log(await ev(()=>app.order('we lopen weer')));
if(process.env.SHORT){await b.close();srv.close();process.exit()}
await ev(()=>{app.HOME.v=20;const n=Date.now();app.RIDE.asked=0;app.RIDE.fast=n-20000;app.speedy();app.HOME.v=0});
for(const o of['vlieg naar de Spoorstraat','hoger','ask for a photo','kom terug'])console.log(o,'->',await p.evaluate(o=>app.order(o),o));await run(1,'7foto');
await p.setInputFiles('#pf',{name:'a.png',mimeType:'image/png',buffer:fs.readFileSync(OUT+'/1dag.png')});await p.waitForTimeout(600);await shot('8vergelijk');await ev(()=>document.getElementById('ph').hidden=true);
await p.click('#ham');await shot('9menu');await p.click('#ham');
console.log(await ev(()=>app.order('fly to Den Burg')));await run(2,'10wolken');await ev(()=>{app.hold=false});await p.waitForTimeout(14000);console.log('after travel',await ev(()=>[app.A.alt|0,!!app.TR(),app.LIST().length]));await shot('11');
console.log((await ev(()=>LOG)).map(x=>x.slice(0,230)).join('\n'));await b.close();srv.close();
