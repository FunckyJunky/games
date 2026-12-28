const $=i=>document.getElementById(i),cv=$('c');const clamp=(v,a,b)=>v<a?a:v>b?b:v,ease=t=>{t=clamp(t,0,1);return t*t*(3-2*t)},mix=(a,b,t)=>a+(b-a)*t,rnd=i=>{const v=Math.sin(i*127.1+311.7)*43758.5453;return v-Math.floor(v)};
let AC=null,buf={},out,vo,sfx,wet,wetV,dbl,air,drone,whis,loaded=0,ready=false,CN=null,ZOOM=1,f_,r_,u_;
let dream=0,im=0,stage='bk',st=0,T=0,last=0,cur=null,door=0,gap=0,breath=0,held=0,shake=0,flash=0,after=0,eyes=0,hole=0,hb=.6,dragX=0,dragY=0;
let mode='poster',OV=99,took=true,barsK=0,mus=null,live=[],calmMus=null;
const applyVol=()=>{};const key={},hit={},cam={x:0,y:1.5,z:0,yaw:0,pitch:0,vx:0,vz:0},VZ={n:0,out:0,cam:0,Q:[0,0,0,0]},el=()=>99,behind=()=>false,look=()=>null,nearDoor=()=>false,nearWard=()=>false,hid=()=>true;
function basis(){const c=Math.cos(cam.pitch),s=Math.sin(cam.pitch),a=Math.sin(cam.yaw),b=Math.cos(cam.yaw);f_=[a*c,s,b*c];r_=[-b,0,a];u_=[r_[1]*f_[2]-r_[2]*f_[1],r_[2]*f_[0]-r_[0]*f_[2],r_[0]*f_[1]-r_[1]*f_[0]]}basis();
const get=n=>fetch(n+'.mp3').then(r=>{if(!r.ok)throw new Error(n);return r.arrayBuffer()});
// ==== sound
function makeAudio(){if(AC)return;AC=new(window.AudioContext||window.webkitAudioContext)();AC.resume();const G=(v,to)=>{const n=AC.createGain();n.gain.value=v;n.connect(to);return n},lim=AC.createDynamicsCompressor();lim.threshold.value=-8;lim.connect(AC.destination);out=G(1,lim);
 const ir=AC.createBuffer(2,AC.sampleRate*3.2,AC.sampleRate);for(let c=0;c<2;c++){const d=ir.getChannelData(c);for(let i=0;i<d.length;i++)d[i]=(Math.random()*2-1)*Math.pow(1-i/d.length,2.6)}const cv_=AC.createConvolver();cv_.buffer=ir;cv_.connect(out);
 wet=G(0,cv_);vo=G(1,out);sfx=G(.9,out);wetV=G(0,cv_);vo.connect(wetV);sfx.connect(wet);dbl=G(0,cv_);air=G(0,out);whis=G(0,cv_);drone=G(0,out);[41.2,43.1].forEach((f,i)=>{const o=AC.createOscillator();o.type=i?'sine':'triangle';o.frequency.value=f;const a=G(.3,drone);o.connect(a);o.start()})}
async function wake(){if(!AC)makeAudio();if(AC.state!='running')await Promise.race([AC.resume(),new Promise(r=>setTimeout(r,600))])}
function play(n,to,gain=1,when=0,off=0,rate=1){const s=AC.createBufferSource();s.buffer=buf[n];s.playbackRate.value=rate;const a=AC.createGain();a.gain.value=gain;s.connect(a);a.connect(to);s.start(AC.currentTime+when,off);live.push(s);return{s,a}}
function stopAll(){live.forEach(s=>{try{s.stop()}catch(e){}});live=[]}
function music(n,g=.5,fade=2,loop=true){if(!AC)return;const t=AC.currentTime;if(mus&&mus.n==n){mus.g=g;return}if(mus){const o=mus;o.dead=true;o.bus.gain.cancelScheduledValues(t);o.bus.gain.setTargetAtTime(0,t,Math.max(.01,(n?fade:g)/3));setTimeout(()=>o.src.forEach(s=>{try{s.stop()}catch(e){}}),((n?fade:g)*2+.6)*1000)}
 mus=null;if(!n||!buf[n])return;const m={n,g,src:[],bus:AC.createGain(),next:0,loop};m.bus.gain.setValueAtTime(0,t);m.bus.gain.setTargetAtTime(g,t,fade/3);m.bus.connect(out);mus=m;lay(m,t,true)}
function lay(m,t,first){const b=buf[m.n],s=AC.createBufferSource(),a=AC.createGain(),X=m.loop?4:0;s.buffer=b;a.gain.setValueAtTime(first?1:0,t);if(m.loop){if(!first)a.gain.linearRampToValueAtTime(1,t+X);a.gain.setValueAtTime(1,t+b.duration-X);a.gain.linearRampToValueAtTime(0,t+b.duration)}s.connect(a);a.connect(m.bus);s.start(t);m.src.push(s);
 if(m.n=='m_theme'&&buf.m_vox){if(!m.vb){m.vb=AC.createGain();m.vb.gain.value=0;m.vb.connect(m.bus)}const v=AC.createBufferSource();v.buffer=buf.m_vox;v.connect(m.vb);v.start(t);m.src.push(v);m.at=t}if(m.src.length>6)m.src.shift();m.next=m.loop?t+b.duration-X:1e12}
function musicStep(){if(AC&&AC.state=='running'&&mus&&mus.loop&&AC.currentTime>mus.next-.3)lay(mus,mus.next,false)}
