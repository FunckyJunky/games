import * as T from 'three';
import {GLTFLoader} from './lib/GLTFLoader.js';
import {RoomEnvironment} from './lib/RoomEnvironment.js';
import {Pop,Rustig} from './nadoen.js';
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

let pop,mixer,bezig=false,spiegel=true,stroom=null,kant='user',mp=null,laatst=0,filter=new Rustig(),punten=null,midden=.5,gezien=0,laad=false,beurt=0;
const tip=(t,kl='')=>{$('tip').hidden=!t;$('tip').textContent=t;$('tip').className=kl};
function plaats(gltf){const o=gltf.scene;o.traverse(q=>{if(q.isMesh){q.castShadow=q.receiveShadow=true;q.frustumCulled=false}});
  const doos=new T.Box3().setFromObject(o),nw=new Pop(o);// eerst keuren, dan pas wisselen
  if(pop)s.remove(pop.s);const sc=1.7/(doos.max.y-doos.min.y);o.scale.multiplyScalar(sc);const mid=doos.getCenter(new T.Vector3());o.position.x-=mid.x*sc;o.position.z-=mid.z*sc;o.position.y-=doos.min.y*sc;s.add(o);nw.rust();pop=nw;
  mixer=null;const a=gltf.animations.find(q=>/stil/i.test(q.name));if(a){mixer=new T.AnimationMixer(o);mixer.clipAction(a).play()}}
const klaar=new GLTFLoader().loadAsync('robotpop.glb').then(plaats).catch(e=>tip('De pop kon niet laden: '+e.message,'fout'));

const LIJN=[[11,12],[11,13],[13,15],[12,14],[14,16],[11,23],[12,24],[23,24],[23,25],[25,27],[24,26],[26,28],[27,31],[28,32]];
function kijk(b,l){const w=b.videoWidth||b.width,h=b.videoHeight||b.height;if(!w)return;const kw=300;if(k.width!==kw||k.height!==Math.round(kw*h/w)){k.width=kw;k.height=Math.round(kw*h/w)}
  g.save();if(spiegel){g.translate(k.width,0);g.scale(-1,1)}g.drawImage(b,0,0,k.width,k.height);
  if(l){g.strokeStyle='#7fe3ee';g.lineWidth=4;g.lineCap='round';for(const[a,e]of LIJN)if(l[a].visibility>.5&&l[e].visibility>.5){g.beginPath();g.moveTo(l[a].x*k.width,l[a].y*k.height);g.lineTo(l[e].x*k.width,l[e].y*k.height);g.stroke()}}g.restore()}
function uitslag(u){const nu=performance.now(),l=u.poseLandmarks,w=u.poseWorldLandmarks;if(bezig)kijk(u.image||video,l);
  if(!l||!w){if(nu-gezien>700)tip('Ik zie nog niemand. Ga voor de camera staan.');return}
  const dt=Math.min(.2,Math.max(.008,(nu-laatst)/1000));laatst=nu;if(nu-gezien>1200)filter=new Rustig();gezien=nu;
  const f=filter.doe(w.flatMap(p=>[p.x,p.y,p.z]),dt);punten=w.map((p,i)=>({x:f[i*3],y:f[i*3+1],z:f[i*3+2],v:p.visibility??1}));midden=(l[23].x+l[24].x)/2;
  const z=i=>l[i].visibility>.5&&l[i].y<1.02;tip(z(27)&&z(28)?'Ze doet je na':z(25)&&z(26)?'Je voeten vallen buiten beeld. Ga iets verder weg.':'Ik zie alleen je bovenlijf. Ga verder weg voor de benen.',z(27)&&z(28)?'ok':'')}
async function herkenner(){if(mp)return mp;if(!self.Pose)await new Promise((j,n)=>{const q=document.createElement('script');q.src='pose/pose.js';q.onload=j;q.onerror=()=>n(new Error('pose.js laadt niet'));document.head.append(q)});
  const p=new self.Pose({locateFile:f=>new URL('pose/'+f,document.baseURI).href});p.setOptions({modelComplexity:1,smoothLandmarks:true,minDetectionConfidence:.5,minTrackingConfidence:.5});p.onResults(uitslag);await p.initialize();return mp=p}
async function begin(bron){if(laad)return;laad=true;const b=++beurt;$('start').hidden=true;$('balk').hidden=false;tip('Herkenning laden, de eerste keer duurt dat even');
  try{await Promise.all([klaar,bron(),herkenner()]);if(b!==beurt)return sluit();bezig=true;$('kijk').hidden=false;gezien=performance.now();punten=null;filter=new Rustig();if(mixer)mixer.stopAllAction();pop.naarRust();lus(b)}
  catch(e){if(b===beurt){stop();tip(e.name==='NotAllowedError'?'De camera mag of kan hier niet. Open deze pagina in Safari of Chrome, of kies een filmpje.':e.name==='NotFoundError'?'Dit apparaat heeft geen camera. Kies een filmpje, of open de pagina op je telefoon.':'Het lukte niet: '+(e.message||e),'fout')}}
  finally{laad=false}}
let zwaar=true;
async function lus(b){let oud=-1,tijd=[];while(bezig&&b===beurt){if(video.readyState>=2&&video.currentTime!==oud){oud=video.currentTime;const q=performance.now();try{await mp.send({image:video});tijd.push(performance.now()-q);
    // te traag voor dit apparaat: lichtere herkenning (eerste beelden tellen niet, dan warmt hij op)
    if(zwaar&&tijd.length>=26){const m=tijd.slice(-14).sort((a,b)=>a-b)[7];tijd.length=12;if(m>70){zwaar=false;mp.setOptions({modelComplexity:0})}}}catch(e){tip('De herkenning stopte: '+(e.message||e),'fout');break}}await new Promise(requestAnimationFrame)}}
const sluit=()=>{stroom?.getTracks().forEach(t=>t.stop());stroom=null;video.pause();video.srcObject=null;if(video.src){URL.revokeObjectURL(video.src);video.removeAttribute('src')}};
function stop(){beurt++;bezig=false;sluit();punten=null;$('kijk').hidden=$('balk').hidden=true;$('start').hidden=false;tip('');if(pop){pop.naarRust();if(mixer)mixer.clipAction(mixer._actions[0].getClip()).reset().play()}}
const camera=async()=>{if(!navigator.mediaDevices?.getUserMedia)throw Object.assign(new Error('geen camera'),{name:'NotAllowedError'});sluit();stroom=await navigator.mediaDevices.getUserMedia({audio:false,video:{facingMode:kant,width:{ideal:640},height:{ideal:480}}});video.loop=false;video.srcObject=stroom;await video.play()};
const zetSpiegel=x=>{spiegel=x;$('spiegel').setAttribute('aria-pressed',x)};
$('cam').onclick=()=>{$('wissel').hidden=false;zetSpiegel(true);begin(camera)};
$('film').onchange=e=>{const f=e.target.files[0];e.target.value='';if(!f)return;$('wissel').hidden=true;zetSpiegel(false);begin(async()=>{sluit();video.src=URL.createObjectURL(f);video.loop=true;await video.play()})};
$('stop').onclick=stop;$('spiegel').onclick=()=>zetSpiegel(!spiegel);
$('wissel').onclick=async()=>{kant=kant==='user'?'environment':'user';zetSpiegel(kant==='user');try{await camera()}catch{kant='user';zetSpiegel(true);await camera().catch(()=>stop())}};
$('eigen').onchange=e=>{const f=e.target.files[0];e.target.value='';if(!f)return;const u=URL.createObjectURL(f);new GLTFLoader().loadAsync(u).then(x=>{plaats(x);if(bezig){if(mixer)mixer.stopAllAction();pop.naarRust()}}).catch(q=>tip(q.message,'fout')).finally(()=>URL.revokeObjectURL(u))};
addEventListener('pagehide',sluit);
let vorig=performance.now();r.setAnimationLoop(()=>{const nu=performance.now(),dt=Math.min(.1,(nu-vorig)/1000);vorig=nu;if(pop){if(bezig&&punten)pop.doe(punten,spiegel,midden,dt);else if(!bezig&&mixer)mixer.update(dt)}
  const smal=innerWidth<innerHeight,a=Math.max(4.3,(smal?1.02:1.1)*1.05/Math.tan(c.fov*Math.PI/360)/Math.min(1,c.aspect*1.25));c.position.set(Math.sin(draai)*a*Math.cos(hoogte),.98+Math.sin(hoogte)*a,Math.cos(draai)*a*Math.cos(hoogte));c.lookAt(0,smal?(bezig?.95:.8):.74,0);r.render(s,c)});
self.proef={get pop(){return pop},get punten(){return punten},get bezig(){return bezig},get zwaar(){return zwaar}};
