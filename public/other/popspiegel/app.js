import * as T from 'three';
import {GLTFLoader} from './lib/GLTFLoader.js';
import {RoomEnvironment} from './lib/RoomEnvironment.js';
import {Pop,Rustig} from './nadoen.js?3';
const $=i=>document.getElementById(i), video=$('v'), k=$('k'), g=k.getContext('2d');
const r=new T.WebGLRenderer({canvas:$('t'),antialias:true});r.setPixelRatio(Math.min(devicePixelRatio,2));r.shadowMap.enabled=true;r.toneMapping=T.AgXToneMapping;r.toneMappingExposure=1.3;
const s=new T.Scene();s.background=new T.Color(0x17191e);s.fog=new T.Fog(0x17191e,6,13);s.environment=new T.PMREMGenerator(r).fromScene(new RoomEnvironment(),.04).texture;s.environmentIntensity=.35;
const lamp=(kl,sterk,x,y,z)=>{const l=new T.SpotLight(kl,sterk,0,.55,.8);l.position.set(x,y,z);l.target.position.set(0,.9,0);s.add(l,l.target);return l};
const hoofdlicht=lamp(0xffeedd,48,2.2,3.4,2.8);hoofdlicht.castShadow=true;hoofdlicht.shadow.mapSize.set(1024,1024);hoofdlicht.shadow.normalBias=.012;hoofdlicht.shadow.radius=5;lamp(0x77aaff,60,-2.6,2.6,-2.4);
const vloer=new T.Mesh(new T.CircleGeometry(14,64),new T.MeshStandardMaterial({color:0x2a2d33,roughness:.55}));vloer.rotation.x=-Math.PI/2;vloer.receiveShadow=true;s.add(vloer);
const ring=new T.Mesh(new T.RingGeometry(1.02,1.035,96),new T.MeshBasicMaterial({color:0x7fe3ee,toneMapped:false}));ring.rotation.x=-Math.PI/2;ring.position.y=.002;s.add(ring);
const c=new T.PerspectiveCamera(30,1,.1,40);let draai=0,hoogte=.08;
const maat=()=>{const w=innerWidth,h=innerHeight;r.setSize(w,h,false);c.aspect=w/h;c.updateProjectionMatrix()};addEventListener('resize',maat);maat();
let muis=null;$('t').onpointerdown=e=>{muis=[e.clientX,e.clientY];$('t').setPointerCapture(e.pointerId)};$('t').onpointermove=e=>{if(!muis)return;draai-=(e.clientX-muis[0])*.008;hoogte=Math.min(1,Math.max(-.05,hoogte+(e.clientY-muis[1])*.005));muis=[e.clientX,e.clientY]};$('t').onpointerup=$('t').onpointercancel=()=>muis=null;$('t').ondblclick=()=>{draai=0;hoogte=.08};

let pop,mixer,soort='',spiegel=true,stroom=null,kant='user',mp=null,mpSoort='',beurt=0,laad=false,zwaar=true,metVingers=true,meting=null;
let filter=new Rustig(),handF={L:new Rustig(2,1.6),R:new Rustig(2,1.6)},handOud={L:-9,R:-9},nu_=null,gezien=0,laatst=0,film=null;
const tip=(t,kl='',deel)=>{const e=$('tip');e.hidden=!t;e.textContent=t;e.className=kl;if(deel!==undefined){const p=document.createElement('progress');p.max=1;p.value=deel;e.append(p)}};
function plaats(gltf){const o=gltf.scene;o.traverse(q=>{if(q.isMesh){q.castShadow=q.receiveShadow=true;q.frustumCulled=false}});
  const doos=new T.Box3().setFromObject(o),nw=new Pop(o);// eerst keuren, dan pas wisselen
  if(pop)s.remove(pop.s);const sc=1.7/(doos.max.y-doos.min.y);o.scale.multiplyScalar(sc);const mid=doos.getCenter(new T.Vector3());o.position.x-=mid.x*sc;o.position.z-=mid.z*sc;o.position.y-=doos.min.y*sc;s.add(o);nw.rust();pop=nw;
  mixer=null;const a=gltf.animations.find(q=>/stil/i.test(q.name));if(a){mixer=new T.AnimationMixer(o);mixer.clipAction(a).play()}}
const klaar=new GLTFLoader().loadAsync('robotpop.glb?3').then(plaats).catch(e=>tip('De pop kon niet laden: '+e.message,'fout'));

const LIJN=[[11,12],[11,13],[13,15],[12,14],[14,16],[11,23],[12,24],[23,24],[23,25],[25,27],[24,26],[26,28],[27,31],[28,32]];
function kijk(b,l){const w=b.videoWidth||b.width,h=b.videoHeight||b.height;if(!w)return;const kw=300;if(k.width!==kw||k.height!==Math.round(kw*h/w)){k.width=kw;k.height=Math.round(kw*h/w)}
  g.save();if(spiegel){g.translate(k.width,0);g.scale(-1,1)}g.drawImage(b,0,0,k.width,k.height);
  if(l){g.strokeStyle='#7fe3ee';g.lineWidth=4;g.lineCap='round';for(const[a,e]of LIJN)if(l[a].visibility>.5&&l[e].visibility>.5){g.beginPath();g.moveTo(l[a].x*k.width,l[a].y*k.height);g.lineTo(l[e].x*k.width,l[e].y*k.height);g.stroke()}}g.restore()}
// Uit de herkenning één meting maken: lichaam in meters, handen los van hun plek en grootte
function lees(u,b){const l=u.poseLandmarks,w=u.poseWorldLandmarks||u.za;if(!l||!w)return null;const vh=(b.width||b.videoWidth)/(b.height||b.videoHeight);
  const hand=h=>{if(!h)return null;const X=i=>h[i].x*vh,Y=i=>h[i].y,Z=i=>h[i].z*vh,m=Math.hypot(X(9)-X(0),Y(9)-Y(0),Z(9)-Z(0))||1;return h.flatMap((_,i)=>[(X(i)-X(0))/m,(Y(i)-Y(0))/m,(Z(i)-Z(0))/m])};
  const z=i=>l[i].visibility>.5&&l[i].y<1.02;return{p:w.flatMap(q=>[q.x,q.y,q.z]),v:w.map((q,i)=>q.visibility??l[i].visibility??1),mid:(l[23].x+l[24].x)/2,L:hand(u.leftHandLandmarks),R:hand(u.rightHandLandmarks),voeten:z(27)&&z(28),knie:z(25)&&z(26),l}}
const vorm=(p,v)=>v.map((q,i)=>({x:p[i*3],y:p[i*3+1],z:p[i*3+2],v:q}));
const verklaar=m=>m.voeten?['Ze doet je na','ok']:[m.knie?'Je voeten vallen buiten beeld. Ga iets verder weg.':'Ik zie alleen je bovenlijf. Ga verder weg voor de benen.',''];
const schoon=()=>{filter=new Rustig();handF={L:new Rustig(2,1.6),R:new Rustig(2,1.6)};handOud={L:-9,R:-9};laatst=0};
function live(m,t){if(!m)return;const dt=Math.min(.2,Math.max(.008,t-laatst));if(t-gezien>1.2)schoon();laatst=gezien=t;const h={};
  for(const n of'LR'){if(m[n]){if(t-handOud[n]>.5)handF[n]=new Rustig(2,1.6);handOud[n]=t;h[n]=[...handF[n].doe(m[n],dt)]}else if(t-handOud[n]<.35&&handF[n].x)h[n]=handF[n].x}
  nu_={p:vorm(filter.doe(m.p,dt),m.v),mid:m.mid,h}}
async function herkenner(){const wil=metVingers?'holistic':'pose';if(mp&&mpSoort===wil)return mp;const N=metVingers?'Holistic':'Pose';
  if(!self[N])await new Promise((j,n)=>{const q=document.createElement('script');q.src=wil+'/'+wil+'.js';q.onload=j;q.onerror=()=>n(new Error('de herkenning laadt niet'));document.head.append(q)});
  if(mp)await mp.close().catch(()=>{});mp=null;const p=new self[N]({locateFile:f=>new URL(wil+'/'+f,document.baseURI).href});p.setOptions({modelComplexity:zwaar?1:0,smoothLandmarks:true,minDetectionConfidence:.5,minTrackingConfidence:.5});p.onResults(u=>{meting=u});await p.initialize();mp=p;mpSoort=wil;return p}
const doek=document.createElement('canvas'),dg=doek.getContext('2d',{willReadFrequently:false});
let klokMp=0;// tijd voor de herkenning mag nooit teruglopen
async function meet(t){t=klokMp=Math.max(t,klokMp+.001);const w=video.videoWidth,h=video.videoHeight,k_=Math.min(1,720/Math.max(w,h));if(doek.width!==Math.round(w*k_)||doek.height!==Math.round(h*k_)){doek.width=Math.round(w*k_);doek.height=Math.round(h*k_)}
  dg.drawImage(video,0,0,doek.width,doek.height);meting=null;await mp.send({image:doek},t*1000);return meting&&lees(meting,doek)}
function fout(e){tip(e.name==='NotAllowedError'?'De camera mag of kan hier niet. Open deze pagina in Safari of Chrome, of kies een filmpje.':e.name==='NotFoundError'?'Dit apparaat heeft geen camera. Kies een filmpje, of open de pagina op je telefoon.':'Het lukte niet: '+(e.message||e),'fout')}
const naarStart=()=>{$('start').hidden=true;$('balk').hidden=false;if(mixer)mixer.stopAllAction();pop?.naarRust()};
async function begin(wat,bron){if(laad)return;laad=true;const b=++beurt;soort='';film=null;nu_=null;schoon();const f=wat==='film';for(const i of['speel','tempo','tijd'])$(i).hidden=true;$('wissel').hidden=f;
  $('start').hidden=true;$('balk').hidden=false;tip('Herkenning laden, de eerste keer duurt dat even');
  try{await klaar;await bron();await herkenner();if(b!==beurt)return;naarStart();$('kijk').hidden=false;gezien=performance.now()/1000;soort=wat;laad=false;mp.setOptions({smoothLandmarks:true});f?await bekijk(b):await lus(b)}
  catch(e){if(b===beurt){stop();fout(e)}}finally{laad=false}}

// ---- camera: meteen nadoen
async function lus(b){let oud=-1,tijd=[];while(soort==='live'&&b===beurt){if(video.readyState>=2&&video.currentTime!==oud){oud=video.currentTime;const q=performance.now();
      if(mpSoort!==(metVingers?'holistic':'pose')){tip('Even omschakelen');await herkenner();tijd=[]}
      const m=await meet(performance.now()/1000);if(b!==beurt)return;tijd.push(performance.now()-q);kijk(doek,m?.l);
      const t=performance.now()/1000;if(m){live(m,t);tip(...verklaar(m))}else if(t-gezien>.8)tip('Ik zie nog niemand. Ga voor de camera staan.');
      // te traag voor dit apparaat: eerst een lichtere herkenning, dan pas een tip
      if(tijd.length>=26){const mid=tijd.slice(-14).sort((a,b)=>a-b)[7];tijd.length=12;if(mid>75&&zwaar){zwaar=false;mp.setOptions({modelComplexity:0})}else if(mid>130&&metVingers)tip('Loopt ze achter? Zet Vingers uit, dan gaat het sneller.')}}
    await new Promise(requestAnimationFrame)}}

// ---- filmpje: eerst helemaal bekijken, daarna precies gelijk nadoen
const naar=t=>new Promise(j=>{const k_=setTimeout(j,1500);video.addEventListener('seeked',()=>{clearTimeout(k_);requestAnimationFrame(()=>j())},{once:true});video.currentTime=t});
const LANG=60,PER=20;
async function bekijk(b){video.pause();const duur=Math.min(LANG,video.duration||0);if(!(duur>.2))throw new Error('dit filmpje heeft geen lengte');const n=Math.floor(duur*PER),rij=[];film={rij,duur,af:false};let mist=0;const basis_=klokMp+1;mp.setOptions({smoothLandmarks:false});
  for(let i=0;i<n;i++){const t=(i+.5)/PER;await naar(t);if(b!==beurt)return;const m=await meet(basis_+t);if(b!==beurt)return;if(m){const{l,...r}=m;rij.push({t,...r,l:l.map(q=>({x:q.x,y:q.y,visibility:q.visibility}))})}else mist++;kijk(doek,m?.l);
    if(m)live(m,t+1);tip('Ze bekijkt het filmpje, '+Math.round((i+1)/n*100)+'%','',(i+1)/n)}
  if(rij.length<3)throw new Error('ik zie niemand duidelijk in dit filmpje. Kies er een met één persoon goed in beeld');
  glad(rij);film.af=true;nu_=null;for(const i of['speel','tempo','tijd'])$(i).hidden=false;video.loop=duur>=(video.duration||0)-.05;await naar(0);await video.play().catch(()=>{});
  tip(video.duration>LANG+1?'Ze doet de eerste minuut na':mist>n*.4?'Ze doet het na. Soms was er niemand goed te zien.':'Ze doet het filmpje na','ok')}
// vooruit en achteruit gladstrijken: geen getril en geen vertraging
function glad(rij){const K=[.06,.24,.4,.24,.06],strijk=(veld)=>{const o=rij.map(r=>r[veld]&&[...r[veld]]);rij.forEach((r,i)=>{if(!o[i])return;for(let x=0;x<o[i].length;x++){let s_=0,w=0;for(let k_=-2;k_<=2;k_++){const q=rij[i+k_],p=o[i+k_];if(p&&Math.abs(q.t-r.t)<.16){s_+=p[x]*K[k_+2];w+=K[k_+2]}}r[veld][x]=s_/w}})};strijk('p');strijk('L');strijk('R');strijk('v');
  // korte gaten in een hand opvullen
  for(const n of'LR'){let v=-1;rij.forEach((r,i)=>{if(!r[n])return;if(v>=0&&i-v>1&&r.t-rij[v].t<.6)for(let j=v+1;j<i;j++){const a=(j-v)/(i-v);rij[j][n]=r[n].map((q,x)=>rij[v][n][x]*(1-a)+q*a)}v=i})}}
function opTijd(t){const r=film.rij;let a=0,b=r.length-1;if(t<=r[0].t)b=0;else if(t>=r[b].t)a=b;else while(b-a>1){const m=(a+b)>>1;r[m].t<=t?a=m:b=m}const A=r[a],B=r[b],f=b>a?(t-A.t)/(B.t-A.t):0,mix=(x,y)=>x&&y?x.map((q,i)=>q+(y[i]-q)*f):f<.5?x:y;
  return{p:vorm(mix(A.p,B.p),mix(A.v,B.v)),mid:A.mid+(B.mid-A.mid)*f,h:{L:mix(A.L,B.L),R:mix(A.R,B.R)},l:(f<.5?A:B).l}}

const sluit=()=>{stroom?.getTracks().forEach(t=>t.stop());stroom=null;video.pause();video.srcObject=null;if(video.src){URL.revokeObjectURL(video.src);video.removeAttribute('src');video.load()}};
function stop(){beurt++;soort='';film=null;sluit();nu_=null;$('kijk').hidden=$('balk').hidden=true;$('start').hidden=false;tip('');if(pop){pop.naarRust();if(mixer)mixer.clipAction(mixer._actions[0].getClip()).reset().play()}}
const camera=async()=>{if(!navigator.mediaDevices?.getUserMedia)throw Object.assign(new Error('geen camera'),{name:'NotAllowedError'});sluit();stroom=await navigator.mediaDevices.getUserMedia({audio:false,video:{facingMode:kant,width:{ideal:960},height:{ideal:720}}});video.loop=false;video.playbackRate=1;video.srcObject=stroom;await video.play()};
const zetSpiegel=x=>{spiegel=x;$('spiegel').setAttribute('aria-pressed',x)};
$('cam').onclick=()=>{zetSpiegel(true);begin('live',camera)};
const opent=f=>()=>new Promise((j,n)=>{sluit();video.src=URL.createObjectURL(f);video.preload='auto';video.playbackRate=1;$('tempo').textContent='Snelheid 1×';$('speel').textContent='Pauze';const w=setTimeout(()=>n(new Error('dit filmpje opent niet')),20000);video.onloadeddata=()=>{clearTimeout(w);j()};video.onerror=()=>{clearTimeout(w);if(video.getAttribute('src'))n(new Error('dit soort filmpje kan deze browser niet afspelen. Probeer een gewone MP4'))};video.load();video.play().then(()=>video.pause()).catch(()=>{})});
$('film').onchange=e=>{const f=e.target.files[0];e.target.value='';if(!f)return;zetSpiegel(false);begin('film',opent(f))};
$('speel').onclick=()=>{video.paused?video.play():video.pause()};video.onplay=video.onpause=()=>{$('speel').textContent=video.paused?'Speel af':'Pauze'};
$('tempo').onclick=()=>{const v=[1,.5,.25],q=v[(v.indexOf(video.playbackRate)+1)%3];video.playbackRate=q;$('tempo').textContent='Snelheid '+({1:'1×','0.5':'½×','0.25':'¼×'})[q]};
$('tijd').oninput=e=>{if(film?.af){video.pause();video.currentTime=e.target.value/1000*film.duur}};
$('vingers').onclick=()=>{metVingers=!metVingers;$('vingers').setAttribute('aria-pressed',metVingers)};
$('stop').onclick=stop;$('spiegel').onclick=()=>zetSpiegel(!spiegel);
$('wissel').onclick=async()=>{kant=kant==='user'?'environment':'user';zetSpiegel(kant==='user');try{await camera()}catch{kant='user';zetSpiegel(true);await camera().catch(()=>stop())}};
$('eigen').onchange=e=>{const f=e.target.files[0];e.target.value='';if(!f)return;const u=URL.createObjectURL(f);new GLTFLoader().loadAsync(u).then(x=>{plaats(x);if(soort){if(mixer)mixer.stopAllAction();pop.naarRust()}}).catch(q=>tip(q.message,'fout')).finally(()=>URL.revokeObjectURL(u))};
addEventListener('pagehide',sluit);
let vorig=performance.now();r.setAnimationLoop(()=>{const nu=performance.now(),dt=Math.min(.1,(nu-vorig)/1000);vorig=nu;if(pop){
    if(film?.af){const t=video.currentTime;if(t>=film.duur-.02&&!video.loop&&!video.paused)video.currentTime=0;nu_=opTijd(t);kijk(video,nu_.l);if(document.activeElement!==$('tijd')||!video.paused)$('tijd').value=t/film.duur*1000}
    if(soort&&nu_)pop.doe(nu_.p,spiegel,nu_.mid,dt,metVingers?nu_.h:null);else if(!soort&&mixer)mixer.update(dt)}
  const smal=innerWidth<innerHeight,a=Math.max(4.3,(smal?1.02:1.1)*1.05/Math.tan(c.fov*Math.PI/360)/Math.min(1,c.aspect*1.25));c.position.set(Math.sin(draai)*a*Math.cos(hoogte),.98+Math.sin(hoogte)*a,Math.cos(draai)*a*Math.cos(hoogte));c.lookAt(0,smal?(soort?.95:.8):.74,0);r.render(s,c)});
self.proef={get pop(){return pop},get punten(){return nu_},get bezig(){return !!soort},get film(){return film},get zwaar(){return zwaar}};
