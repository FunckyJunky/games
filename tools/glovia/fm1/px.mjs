import {createRequire} from 'module'; const q=createRequire('/home/claude/fm1/'); let pw; for(const p of ['playwright','/usr/lib/node_modules/playwright','/usr/local/lib/node_modules/playwright','/opt/node22/lib/node_modules/playwright'])try{pw=q(p);break}catch{}
import http from 'http'; import fs from 'fs'; http.createServer((a,b)=>{try{b.setHeader('content-type',a.url.endsWith('.js')?'text/javascript':a.url.endsWith('.html')?'text/html':'application/octet-stream');b.end(fs.readFileSync('/tmp/r3'+a.url.split('?')[0]))}catch{b.statusCode=404;b.end()}}).listen(8123);
const b=await pw.chromium.launch({args:['--use-gl=swiftshader','--enable-unsafe-swiftshader']}), p=await b.newPage({viewport:{width:2160,height:2160}}); p.on('pageerror',e=>console.log(e.message)); await p.goto('http://127.0.0.1:8123/px.html'); await p.waitForFunction('window.ok',null,{timeout:60000}); 
const sh=async f=>{const d=await p.evaluate(()=>document.querySelector('canvas').toDataURL('image/png'));fs.writeFileSync('/tmp/r3/'+f,Buffer.from(d.split(',')[1],'base64'))};

for (const k of [0,1]) for (const w of ['id','li']) { const d=await p.evaluate(([w,k])=>pass(w,k),[w,k]); fs.writeFileSync(`/tmp/r3/${k?'key':'far'}_${w}.png`,Buffer.from(d.split(',')[1],'base64')); }
fs.writeFileSync('/tmp/r3/info.json',JSON.stringify(await p.evaluate(()=>info()))); await b.close(); process.exit();
