/* ---------- on the ground with them (28 December 2026, their wish): when they stand still she lands next to them, gets out and walks along. They wear a yellow oilskin ----------
   GR.s: 0 she flies, 1 she comes down, 2 she gets out, 3 on her own feet, 4 back to the drone, 5 she gets in. GR.k: how far the picture has come down (0 from the air, 1 behind the two of them) */
const ME={x:0,z:0,on:false,go:false,dx:0,dz:-1,v:0},GR={s:0,k:0,t:0,still:0,fast:0,x:0,z:0,dx:1,dz:0,go:false,px:0,pz:0,ph:0,pg:false,pw:0,pick:0,quiet:0,want:0,goal:null,idle:22,wave:0,b:16,sit:0,rest:0,slot:null,slotT:0,jump:0,ff:0,house:null,floor:null,floorOf:null,park:null};
const cam_=()=>[Math.cos(A.yaw),Math.sin(A.yaw),Math.sin(A.yaw),-Math.cos(A.yaw)],smooth=k=>k*k*(3-2*k),afoot=()=>GR.s>=2,standing=()=>!HOME.on?false:T-HOME.t>12||HOME.v<.6;
/** they themselves: a place from a phone jumps about by metres, so the figure only walks when they really do */
function me(dt){if(!HOME.on){ME.on=false;return}const dx=HOME.x-ME.x,dz=HOME.z-ME.z,d=hyp(dx,dz);if(!ME.on||d>45||RIDE.how!='lopen'){ME.on=true;ME.x=HOME.x;ME.z=HOME.z;ME.go=false;ME.v=HOME.v;return}
  if(!ME.go&&d>(standing()?8:1.600))ME.go=true;if(!ME.go){ME.v=0;return}ME.v+=(Math.max(standing()?0:HOME.v,Math.min(d*.7,4))-ME.v)*Math.min(1,dt*3);const s=Math.min(d,ME.v*dt);if(d<.5){ME.go=!standing()&&HOME.v>.8;return}ME.dx=dx/d;ME.dz=dz/d;ME.x+=ME.dx*s;ME.z+=ME.dz*s}
const dry=(x,z)=>!wet(x,z),bare=(x,z,r=2.500)=>dry(x,z)&&![[0,0],[r,0],[-r,0],[0,r],[0,-r]].some(q=>houseAt(x+q[0],z+q[1])),hoodUp=()=>{const w=WXR();return(w.rain>0||w.snow>0)&&!GR.house};
/** a place in the same house, not through its wall */
const within=(h,x,z,m=.8)=>{if(!pip(x,z,h.o))return false;for(let i=0,n=h.o.length;i<n;i+=2)if(segd(x,z,h.o[i],h.o[i+1],h.o[(i+2)%n],h.o[(i+3)%n])[0]<m)return false;return true};
/** where she stands beside them: on the left of the picture, else on the right; in their house when they are inside, else out of every house */
function beside(){const[rx,rz,fx,fz]=cam_(),h=GR.house;let b=null;for(const r of h?[4.600,3.600,2.700]:[4.600,5.500])for(const[a,c]of[[-1,0],[1,0],[-.8,-.6],[.8,-.6],[-.8,.6],[.8,.6]]){const x=ME.x+(rx*a+fx*c)*r,z=ME.z+(rz*a+fz*c)*r;if(h?within(h,x,z):dry(x,z)&&!houseAt(x,z))return[x,z]}return b||[ME.x-rx*4.600,ME.z-rz*4.600]}
/** where her drone may stand: behind them on the left, or else on the right */
function spot(){const[rx,rz,fx,fz]=cam_();for(const r of[10.500,13,17,22])for(const[a,b]of[[-1,.35],[1,.35],[-.9,-.4],[.9,-.4],[0,-1],[-.6,.8],[.6,.8]]){const x=ME.x+(rx*a+fx*b)*r,z=ME.z+(rz*a+fz*b)*r;if(bare(x,z))return[x,z]}const q=[ME.x-rx*10.500+fx*4,ME.z-rz*10.500+fz*4];return dry(...q)?q:null}
function land(){const p=spot();if(!p||!ready())return false;GR.s=1;GR.t=T;GR.want=0;GR.still=0;GR.px=p[0];GR.pz=p[1];GR.ph=0;A.orbit=0;A.act='';return true}
function lift(why=''){if(GR.s==0||GR.s>3){return}GR.goal=null;GR.sit=0;if(GR.s==1){GR.s=0;A.talt=Math.max(A.talt,46);return}GR.s=4;GR.t=T;GR.why=why}
/** true as long as she does not fly herself */
function ground(dt){me(dt);const now=T;GR.k=clamp(GR.k+(GR.s?1:-1)*dt/2.600,0,1);if(GR.wave>0)GR.wave-=dt;
  if(TR){if(GR.s){GR.s=0;A.x=GR.px;A.z=GR.pz}return false}
  if((hT-=dt)<0){hT=.4;GR.house=GR.s||GR.k>0?houseAt(ME.x,ME.z):null}GR.b+=((GR.s==6?25:16)-GR.b)*Math.min(1,dt*1.500);
  if(door(dt))return true;
  const calm=HOME.on&&RIDE.how=='lopen'&&A.follow&&!A.to&&ME.on;
  if(GR.s==0){GR.still=calm&&standing()&&!A.drag?GR.still+dt:0;if(A.talt<18)A.talt=46;
    if(calm&&(GR.want||OPT.land=='aan'&&GR.still>8&&now>GR.quiet)&&hyp(ME.x-A.x,ME.z-A.z)<30&&GR.k<=0&&!ONE?.ride?.near&&HOME.v<2.500)land();if(!GR.s)return false}
  const keys=KEY.w||KEY.a||KEY.s||KEY.d;GR.fast=HOME.v>2.800&&T-HOME.t<12?GR.fast+dt:0;
  if(GR.s<4&&(!calm||keys||GR.fast>4||RIDE.how!='lopen'))lift(keys?'keys':'');if(!GR.s)return false;if(keys)GR.quiet=now+60;
  const near=(x,z,k)=>{A.x+=(x-A.x)*(1-Math.exp(-dt*k));A.z+=(z-A.z)*(1-Math.exp(-dt*k))};A.vx=A.vz=0;
  if(GR.s==1){near(GR.px,GR.pz,1.300);A.talt=0;A.alt+=(0-A.alt)*(1-Math.exp(-dt*1.100));if(A.alt<9)A.alt=Math.max(0,A.alt-dt*5);if(A.alt<=.05&&hyp(A.x-GR.px,A.z-GR.pz)<1.200){A.alt=0;GR.s=2;GR.t=now;GR.x=GR.px;GR.z=GR.pz;GR.idle=22}return true}
  A.alt=A.talt=0;
  const walk=(x,z,v,stop)=>{const in0=houseAt(GR.x,GR.z),dx=x-GR.x,dz=z-GR.z,d=hyp(dx,dz);if(d<stop){GR.go=false;return true}GR.go=true;GR.dx=dx/d;GR.dz=dz/d;const s=Math.min(d,v*dt);GR.x+=GR.dx*s;GR.z+=GR.dz*s;if(houseAt(GR.x,GR.z)!=in0)GR.jump=.5;const f=Math.floor(T*10)%8;if(f!=GR.ff){GR.ff=f;if(f==2||f==6)step_(underfoot(GR.x,GR.z))}return false};if(GR.jump>0)GR.jump-=dt;
  if(GR.s==2){near((ME.x+GR.x)/2,(ME.z+GR.z)/2,1.500);if(now-GR.t>1.500){GR.s=3;GR.t=now;GR.wave=2.400;const[,,fx,fz]=cam_();GR.x=GR.px-fx*2.500;GR.z=GR.pz-fz*2.500;feel(.05,'ze loopt naast je');live.m?.log?.('(you landed next to them and got out of your drone)');
      if(!event('ground','You saw them stand still, landed your drone right next to them, got out, and you stand on your own two feet beside them now, in the street, small as you are. They wear their yellow raincoat. Say one short, glad thing about being down here with them.',1)&&!live.on)say('Zo. Ik loop even met je mee.',4)}return true}
  /* the phone finds itself somewhere else: she is simply there too */
  if(GR.s==3&&hyp(GR.x-ME.x,GR.z-ME.z)>34){GR.house=houseAt(ME.x,ME.z);[GR.x,GR.z]=GR.slot=beside();GR.slotT=T;GR.goal=GR.stroll=null;const p=spot();if(p){[GR.px,GR.pz]=p;GR.pg=false;GR.ph=0}}
  if(GR.s==3){if(!GR.slot||ME.go||T-GR.slotT>3){GR.slot=beside();GR.slotT=T}GR.rest=ME.go||GR.goal||GR.wave>0?0:GR.rest+dt;const seat=GR.rest>42;if(!seat||GR.go)GR.sit=0;
    if(GR.goal){if(walk(GR.goal[0],GR.goal[1],4.500,.6)){if(MK&&!MK.got)MK.got=T;GR.goal=null;GR.idle=9;GR.home=now+7}}
    else if(now<(GR.home||0)&&!ME.go)GR.go=false;
    else{const side=GR.stroll&&!ME.go&&!seat?GR.stroll:GR.slot,d=hyp(side[0]-GR.x,side[1]-GR.z);if(ME.go||seat)GR.stroll=null;if(GR.go||d>(ME.go?.8:GR.sit?3.500:seat?1:2.400))walk(side[0],side[1],clamp(d*.9,1.400,3)+(ME.go?ME.v:0),.35);if(seat&&!GR.go&&!GR.sit){GR.sit=1;event('sit','They have been standing here for a while, so you sat down on the ground beside them, legs crossed. You sit there small and quiet and look up at them now and then.',1)}}
    // she never stands still for long: a few steps, a look, and back to their side
    if(!GR.go&&!ME.go&&!seat&&(GR.idle-=dt)<0){GR.idle=11+Math.random()*14;if(GR.stroll){GR.stroll=null}else{const a=Math.random()*TAU,r=3+Math.random()*4,x=GR.slot[0]+Math.cos(a)*r,z=GR.slot[1]+Math.sin(a)*r;if((GR.house?within(GR.house,x,z):dry(x,z)&&!houseAt(x,z))&&hyp(x-ME.x,z-ME.z)>2.600)GR.stroll=[x,z]}}
    if(ME.go&&HOME.v>.5&&!A.drag&&A.tyaw==null){const h=Math.atan2(ME.dx,-ME.dz);if(Math.abs(((h-A.yaw+Math.PI)%TAU+TAU)%TAU-Math.PI)>.5)A.tyaw=h}
    drone_(dt);near((ME.x+GR.x)/2,(ME.z+GR.z)/2,2);return true}
  // back into the drone: it comes to meet her
  if(GR.s==4){const d=hyp(GR.px-GR.x,GR.pz-GR.z);if(d>9){const s=Math.min(d-8,16*dt);GR.px-=(GR.px-GR.x)/d*s;GR.pz-=(GR.pz-GR.z)/d*s}GR.ph=Math.max(0,GR.ph-dt*2);near(GR.px,GR.pz,2.500);if(walk(GR.px,GR.pz,9,2.600)||now-GR.t>4){GR.s=5;GR.t=now}return true}
  near(GR.px,GR.pz,5);if(now-GR.t>.7){GR.s=0;GR.still=0;GR.quiet=Math.max(GR.quiet,now+20);A.x=GR.px;A.z=GR.pz;if(!A.to||A.talt<30)A.talt=46;if(GR.why=='order')GR.quiet=now+300}return true}
let hT=0;
/** their stop is close (the alarm of the one app, ONE.ride.near): she comes down, gets out by the door at the front of the bus and waves, until they are out */
function door(dt){const n=ONE?.ride?.near,in_=HOME.on&&/^(bus|tram|trein)$/.test(RIDE.how);if(GR.s!=6){if(!n||!in_||GR.s||A.to||!A.follow||hyp(HOME.x-A.x,HOME.z-A.z)>260)return false;GR.s=6;GR.t=T;GR.ph=1;A.orbit=0}
  const h=HOME.a,fx=Math.sin(h),fz=-Math.cos(h),rx=Math.cos(h),rz=Math.sin(h),L=RIDE.how=='bus'?6.300:11,k=1-Math.exp(-dt*5);A.x+=(HOME.x+fx*2-A.x)*k;A.z+=(HOME.z+fz*2-A.z)*k;A.vx=A.vz=0;A.talt=0;A.alt+=(0-A.alt)*(1-Math.exp(-dt*1.600));if(A.alt<4)A.alt=Math.max(0,A.alt-dt*5);if(!A.drag)A.tyaw=h-.75;
  GR.x=HOME.x+fx*L+rx*4;GR.z=HOME.z+fz*L+rz*4;GR.px=HOME.x-fx*3+rx*13;GR.pz=HOME.z-fz*3+rz*13;GR.go=false;GR.sit=0;GR.dx=fx;GR.dz=fz;GR.wave=1;if(!in_){ME.x=HOME.x;ME.z=HOME.z;GR.s=3;GR.t=T;GR.pg=true;GR.rest=0;GR.wave=2;A.alt=0;return true}if(n)GR.t=T;else if(!HOME.on||T-GR.t>2.500){GR.s=5;GR.t=T}return true}
/* her footsteps: soft and short, made here, another sound on grass, sand, stone or a wooden floor */
let stepB=null,stepN=0;function step_(on){if(OPT.stap!='aan'||!ac||ac.state!='running'||EYE)return;try{if(!stepB){stepB=ac.createBuffer(1,ac.sampleRate*.2,ac.sampleRate);const d=stepB.getChannelData(0);for(let i=0;i<d.length;i++)d[i]=(Math.random()*2-1)*Math.min(1,i/90)}const t=ac.currentTime,l=stepN++&1,[f,q,len,v]={straat:[1500,1.300,.055,.10],hout:[420,2.200,.08,.20],gras:[2600,.5,.15,.055],zand:[1100,.5,.16,.07]}[on],s=ac.createBufferSource(),b=ac.createBiquadFilter(),g=ac.createGain(),vol=v*(live.on?.35:1)*(.85+.3*Math.random());s.buffer=stepB;b.type='bandpass';b.frequency.value=f*(l?1:.86);b.Q.value=q;g.gain.setValueAtTime(vol,t);g.gain.exponentialRampToValueAtTime(.0004,t+len);s.connect(b).connect(g).connect(ac.destination);s.start(t);s.stop(t+len+.02);
  if(WXR().rain>.2&&on!='hout'){const s2=ac.createBufferSource(),b2=ac.createBiquadFilter(),g2=ac.createGain();s2.buffer=stepB;b2.type='highpass';b2.frequency.value=3800;g2.gain.setValueAtTime(vol*.35,t);g2.gain.exponentialRampToValueAtTime(.0004,t+.13);s2.connect(b2).connect(g2).connect(ac.destination);s2.start(t);s2.stop(t+.15)}}catch{}app.steps=(app.steps||0)+1;app.on=on}
/* Harmen sees them standing by his dike: he walks up, grumbles about her parking, and goes on. At most once in a quarter of an hour */
const PARK=['Meid. Je staat op mijn dijk geparkeerd.','Dat ding van jou staat scheef. Een boot leg je ook niet zo neer.','Admiraal heeft er al op gezeten. Zegt genoeg.','Vroeger had je hier een vergunning voor nodig.','Mooi weer om te staan. Beter weer om te lopen.'];let park_=Math.floor(Math.random()*5);
async function grumble(){const x=PARK[park_++%PARK.length];if(live.on){put_(x,5,'h');live.m.app(`Harmen came walking up to the two of you. He looks at your parked drone and grumbles: "${x}" Answer him in one short sentence, in Dutch, out loud: you two love to bicker. Then go on with the person.`);return}const d=await voice('h',x);if(!live.on)put_(x,Math.max(4,d+.6),'h')}
/** true as long as he is on his way to them, with them, or on his way back */
function drops(dt){const V=HM.v;if(!HM.p||OPT.harmen!='aan'){HM.v=null;return false}
  if(!V){if(GR.s!=3||ME.go||GR.rest<14||T<(HM.next||0)||who=='h'&&sayT>0)return false;let b=1e9,s=0,at=0;for(let i=0,p=HM.p;i+3<p.length;i+=2){const l=hyp(p[i+2]-p[i],p[i+3]-p[i+1]),q=segd(ME.x,ME.z,p[i],p[i+1],p[i+2],p[i+3]);if(q[0]<b){b=q[0];at=s+hyp(q[1]-p[i],q[2]-p[i+1])}s+=l}if(b>150){HM.next=T+20;return false}
    const to=drops.spot();if(!to){HM.next=T+60;return false}HM.v={s:1,to,t:T};if(hyp(HM.x-ME.x,HM.z-ME.z)>75){HM.s=clamp(at+(at>s-60?-55:55),0,HM.p.L);return false}return true}
  const go=(x,z)=>{const dx=x-HM.x,dz=z-HM.z,d=hyp(dx,dz);if(d<.5){HM.go=false;return true}HM.go=true;const s=Math.min(d,2.400*dt),[rx,rz]=cam_();HM.x+=dx/d*s;HM.z+=dz/d*s;HM.fl=dx*rx+dz*rz<0;return false};
  if(V.s<3&&(GR.s!=3||ME.go&&hyp(HM.x-ME.x,HM.z-ME.z)>16)){V.s=3;V.t=T}
  if(V.s==1){if(go(...V.to)){V.s=2;V.t=T;grumble()}else if(T-V.t>90)V.s=3;return true}
  if(V.s==2){HM.go=false;if(!V.two&&T-V.t>17&&!live.talking&&!live.on){V.two=1;grumble()}if(T-V.t>34){V.s=3;V.t=T;if(live.on)live.m.note('Harmen has had his say and walks on along the dike.')}return true}
  const q=onPath(HM.s);if(go(...q)||T-V.t>90){HM.v=null;HM.next=T+900}return true}
const onPath=s=>{const p=HM.p;let i=0;while(i+4<p.length){const l=hyp(p[i+2]-p[i],p[i+3]-p[i+1]);if(s<=l)break;s-=l;i+=2}const l=hyp(p[i+2]-p[i],p[i+3]-p[i+1])||1;return[p[i]+(p[i+2]-p[i])*s/l,p[i+1]+(p[i+3]-p[i+1])*s/l]};
drops.spot=()=>{const[rx,rz,fx,fz]=cam_();for(const[a,b]of[[5.500,.5],[6.500,-2],[-9,-3],[6,4]]){const x=ME.x+rx*a+fx*b,z=ME.z+rz*a+fz*b;if(dry(x,z)&&!houseAt(x,z)&&hyp(x-GR.x,z-GR.z)>3.500)return[x,z]}return null};
/** the numbers for the opening of the houses (look.js), and a wooden floor for the one they stand in */
function opening(){const u=P1.u,on=GR.k>.3&&!EYE&&(GR.s!=6),y=on?.9+22*(1-smooth(clamp((GR.k-.3)/.6,0,1))):99;gl.uniform1f(u.cy,y);if(!on){gl.uniform1i(u.hn,0);return null}gl.uniform4f(u.ct,(ME.x+GR.x)/2||A.x,(ME.z+GR.z)/2||A.z,-Math.sin(A.yaw),Math.cos(A.yaw));const h=GR.house;if(!h){gl.uniform1i(u.hn,0);return null}
  let o=h.o;if(o.length>64)o=[h.b[0],h.b[1],h.b[2],h.b[1],h.b[2],h.b[3],h.b[0],h.b[3]];gl.uniform1i(u.hn,o.length/2);gl.uniform2fv(u['hp[0]'],new Float32Array(o));gl.uniform1f(u.hid,h.id);if(GR.floorOf!=h){drop(GR.floor);const g=new Geo;g.poly([h.o],.05,21,0);GR.floor=buf(g);GR.floorOf=h}return GR.floor}
/** the empty drone waits, and when they walk on it comes along by itself, low above the street */
function drone_(dt){const[rx,rz,fx,fz]=cam_(),d=hyp(GR.px-ME.x,GR.pz-ME.z);if(!GR.pg&&d>25)GR.pg=true;if(ME.go)GR.park=null;else if(GR.pg&&!GR.park)GR.park=spot();if(GR.pg){const x=GR.park?GR.park[0]:ME.x-rx*10.500+fx*3,z=GR.park?GR.park[1]:ME.z-rz*10.500+fz*3,e=hyp(x-GR.px,z-GR.pz);GR.ph=Math.min(1,GR.ph+dt*1.200);const s=Math.min(e,(Math.min(e*.8,14)+ME.v)*dt);if(e>.01){GR.px+=(x-GR.px)/e*s;GR.pz+=(z-GR.pz)/e*s}if(e<2&&!ME.go&&(GR.pw+=dt)>2&&bare(GR.px,GR.pz)){GR.pg=false;GR.pw=0}else if(ME.go)GR.pw=0}else GR.ph=Math.max(0,GR.ph-dt*.9)}
/** a tap on the ground close by: she walks there. false = too far, she flies */
function stepTo(x,z){if(GR.s!=3||hyp(x-GR.x,z-GR.z)>17||!dry(x,z))return false;GR.goal=[x,z];GR.stroll=null;MK={x,z,t:T,got:0};return true}
/* the three of them in the picture: he, she, and her drone. Drawn over the world, in the same pixels, the far one first */
let foot,him,leeg;const pic=(im,sx,sy,w,h,x,y,fl)=>{ox.save();if(fl){ox.translate(2*x+w,0);ox.scale(-1,1)}ox.drawImage(im,sx,sy,w,h,x,y,w,h);ox.restore()};
const shade_=(x,y,w)=>{ox.fillStyle=css(K);for(let j=-2;j<=2;j++)for(let i=-Math.round(w*Math.sqrt(1-j*j/7));i<=w*Math.sqrt(1-j*j/7);i++)if((x+i+y+j)&1)ox.fillRect(x+i,y+j,1,1)};
/** which way somebody walks on the screen: 1 sideways, 2 to us, 3 away. And if it is to the left */
const facing=(dx,dz)=>{const[rx,rz,fx,fz]=cam_(),s=dx*rx+dz*rz,f=dx*fx+dz*fz;return Math.abs(s)>Math.abs(f)*.75?[1,s<0]:[f>0?3:2,false]};
function people(){const cap=hoodUp()?0:5;const L=[],k=Math.floor(T*8)%8;GR.sx=null;
  if(HOME.on&&RIDE.how=='lopen'&&ME.on){const q=proj(ME.x,0,ME.z);if(q&&q[2]<420)L.push([q[2],()=>{const x=Math.round(q[0]),y=Math.round(q[1]),[r,fl]=ME.go?facing(ME.dx,ME.dz):[0,false],f=ME.go?Math.floor(T*9)%8:Math.floor(T*2.500)%8;if(q[2]<56){shade_(x,y,15);pic(him,f*48,(r+cap)*64,48,64,x-24,y-61,fl)}else pic(him,f*24,640+(r+cap)*32,24,32,x-12,y-31,fl)}])}
  const dr_=GR.s==6&&A.alt>.05;if(GR.s>=2&&!dr_){const d=proj(GR.px,0,GR.pz);if(d)L.push([d[2]+.5,()=>{const x=Math.round(d[0]),y=Math.round(d[1]),up=GR.ph,run=up>0||GR.s>3;shade_(x,y,24);const lift_=Math.round(20*up+(up>0?2*Math.sin(T*4):0));if(GR.s==2&&T-GR.t<.9||GR.s==5)ox.drawImage(atlas,(GR.s==5?k:0)*112,0,112,104,x-56,y-100,112,104);else ox.drawImage(leeg,(run?1+(k&1):0)*112,0,112,64,x-56,y-64-lift_,112,64)}])}
  const hop=GR.s==2&&T-GR.t>=.9?clamp((T-GR.t-.9)/.6,0,1):-1;if(GR.s==3||GR.s==4||GR.s==6&&!dr_||hop>=0){const[,,fx,fz]=cam_(),o=hop>=0?hop*2.500:0,q=proj(GR.x-fx*o,0,GR.z-fz*o);if(q)L.push([q[2]-(hop>=0?1:0),()=>{const x=Math.round(q[0]),y=Math.round(q[1]-(hop>=0?26*(1-hop)+12*Math.sin(hop*Math.PI):0)-(GR.jump>0?9*Math.sin(GR.jump/.5*Math.PI):0)),tk=talkT>0&&who!='h';let r=0,fl=false,f=k;
      if(GR.go){const[a,b]=facing(GR.dx,GR.dz);r=a==1?(tk?4:3):a==2?5:6;fl=b;f=Math.floor(T*10)%8}else{const s=proj(ME.x,0,ME.z),left=s&&s[0]<q[0],look=(T%9)>5.500;if(GR.wave>0||hop>=0)r=2;else if(GR.sit){r=tk?10:look?11:9;fl=r==11&&left}else if(look||tk&&T%4>2){r=tk?8:7;fl=left}else r=tk?1:0;if(!tk&&r!=2)f=Math.floor(T*4)%8}
      if(hop<0)shade_(x,y,10);pic(foot,f*72,r*72,72,72,x-36,y-67,fl);if(live.think&&!live.talking)ponder(x,y-(GR.sit?52:66));GR.sx=x;GR.sy=y}])}
  L.sort((a,b)=>b[0]-a[0]);for(const q of L)q[1]()}
