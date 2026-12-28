/* ---------- on the ground with them (28 December 2026, their wish): when they stand still she lands next to them, gets out and walks along. They wear a yellow oilskin ----------
   GR.s: 0 she flies, 1 she comes down, 2 she gets out, 3 on her own feet, 4 back to the drone, 5 she gets in. GR.k: how far the picture has come down (0 from the air, 1 behind the two of them) */
const ME={x:0,z:0,on:false,go:false,dx:0,dz:-1,v:0},GR={s:0,k:0,t:0,still:0,fast:0,x:0,z:0,dx:1,dz:0,go:false,px:0,pz:0,ph:0,pg:false,pw:0,pick:0,quiet:0,want:0,goal:null,idle:22,wave:0,b:16};
const cam_=()=>[Math.cos(A.yaw),Math.sin(A.yaw),Math.sin(A.yaw),-Math.cos(A.yaw)],smooth=k=>k*k*(3-2*k),afoot=()=>GR.s>=2,standing=()=>!HOME.on?false:T-HOME.t>12||HOME.v<.6;
/** they themselves: a place from a phone jumps about by metres, so the figure only walks when they really do */
function me(dt){if(!HOME.on){ME.on=false;return}const dx=HOME.x-ME.x,dz=HOME.z-ME.z,d=hyp(dx,dz);if(!ME.on||d>45||RIDE.how!='lopen'){ME.on=true;ME.x=HOME.x;ME.z=HOME.z;ME.go=false;ME.v=HOME.v;return}
  if(!ME.go&&d>(standing()?8:1.600))ME.go=true;if(!ME.go){ME.v=0;return}ME.v+=(Math.max(standing()?0:HOME.v,Math.min(d*.7,4))-ME.v)*Math.min(1,dt*3);const s=Math.min(d,ME.v*dt);if(d<.5){ME.go=!standing()&&HOME.v>.8;return}ME.dx=dx/d;ME.dz=dz/d;ME.x+=ME.dx*s;ME.z+=ME.dz*s}
const dry=(x,z)=>!wet(x,z);
/** where her drone may stand: behind them on the left, or else on the right */
function spot(){const[rx,rz,fx,fz]=cam_();for(const[a,b]of[[-10.500,4],[10.500,4],[-9,-1],[9,9]]){const x=ME.x+rx*a+fx*b,z=ME.z+rz*a+fz*b;if(dry(x,z))return[x,z]}return null}
function land(){const p=spot();if(!p||!ready())return false;GR.s=1;GR.t=T;GR.want=0;GR.still=0;GR.px=p[0];GR.pz=p[1];GR.ph=0;A.orbit=0;A.act='';return true}
function lift(why=''){if(GR.s==0||GR.s>3){return}GR.goal=null;if(GR.s==1){GR.s=0;A.talt=Math.max(A.talt,46);return}GR.s=4;GR.t=T;GR.why=why}
/** true as long as she does not fly herself */
function ground(dt){me(dt);const now=T;GR.k=clamp(GR.k+(GR.s?1:-1)*dt/2.600,0,1);if(GR.wave>0)GR.wave-=dt;
  if(TR){if(GR.s){GR.s=0;A.x=GR.px;A.z=GR.pz}return false}
  const calm=HOME.on&&RIDE.how=='lopen'&&A.follow&&!A.to&&ME.on;
  if(GR.s==0){GR.still=calm&&standing()&&!A.drag?GR.still+dt:0;if(A.talt<18)A.talt=46;
    if(calm&&(GR.want||OPT.land=='aan'&&GR.still>8&&now>GR.quiet)&&hyp(ME.x-A.x,ME.z-A.z)<30&&GR.k<=0&&HOME.v<2.500)land();if(!GR.s)return false}
  const keys=KEY.w||KEY.a||KEY.s||KEY.d;GR.fast=HOME.v>2.800&&T-HOME.t<12?GR.fast+dt:0;
  if(GR.s<4&&(!calm||keys||GR.fast>4||RIDE.how!='lopen'))lift(keys?'keys':'');if(!GR.s)return false;if(keys)GR.quiet=now+60;
  const near=(x,z,k)=>{A.x+=(x-A.x)*(1-Math.exp(-dt*k));A.z+=(z-A.z)*(1-Math.exp(-dt*k))};A.vx=A.vz=0;
  if(GR.s==1){near(GR.px,GR.pz,1.300);A.talt=0;A.alt+=(0-A.alt)*(1-Math.exp(-dt*1.100));if(A.alt<9)A.alt=Math.max(0,A.alt-dt*5);if(A.alt<=.05&&hyp(A.x-GR.px,A.z-GR.pz)<1.200){A.alt=0;GR.s=2;GR.t=now;GR.x=GR.px;GR.z=GR.pz;GR.idle=22}return true}
  A.alt=A.talt=0;
  const walk=(x,z,v,stop)=>{const dx=x-GR.x,dz=z-GR.z,d=hyp(dx,dz);if(d<stop){GR.go=false;return true}GR.go=true;GR.dx=dx/d;GR.dz=dz/d;const s=Math.min(d,v*dt);GR.x+=GR.dx*s;GR.z+=GR.dz*s;return false};
  if(GR.s==2){near((ME.x+GR.x)/2,(ME.z+GR.z)/2,1.500);if(now-GR.t>1.500){GR.s=3;GR.t=now;GR.wave=2.400;const[,,fx,fz]=cam_();GR.x=GR.px-fx*2.500;GR.z=GR.pz-fz*2.500;feel(.05,'ze loopt naast je');live.m?.log?.('(you landed next to them and got out of your drone)');
      if(!event('ground','You saw them stand still, landed your drone right next to them, got out, and you stand on your own two feet beside them now, in the street, small as you are. They wear their yellow raincoat. Say one short, glad thing about being down here with them.',1)&&!live.on)say('Zo. Ik loop even met je mee.',4)}return true}
  if(GR.s==3){const[rx,rz]=cam_(),dm=hyp(GR.x-ME.x,GR.z-ME.z);
    if(GR.goal){if(walk(GR.goal[0],GR.goal[1],4.500,.6)){if(MK&&!MK.got)MK.got=T;GR.goal=null;GR.idle=9;GR.home=now+7}}
    else if(now<(GR.home||0)&&!ME.go)GR.go=false;
    else{const side=GR.stroll&&!ME.go?GR.stroll:[ME.x-rx*4.600,ME.z-rz*4.600],d=hyp(side[0]-GR.x,side[1]-GR.z);if(ME.go)GR.stroll=null;if(GR.go||d>(ME.go?.8:2.400))walk(side[0],side[1],clamp(d*.9,1.400,3)+(ME.go?ME.v:0),.35)}
    // she never stands still for long: a few steps, a look, and back to their side
    if(!GR.go&&!ME.go&&(GR.idle-=dt)<0){GR.idle=11+Math.random()*14;if(GR.stroll){GR.stroll=null}else{const a=Math.random()*TAU,r=3+Math.random()*4,x=ME.x-rx*4+Math.cos(a)*r,z=ME.z-rz*4+Math.sin(a)*r;if(dry(x,z)&&hyp(x-ME.x,z-ME.z)>3)GR.stroll=[x,z]}}
    if(ME.go&&HOME.v>.5&&!A.drag&&A.tyaw==null){const h=Math.atan2(ME.dx,-ME.dz);if(Math.abs(((h-A.yaw+Math.PI)%TAU+TAU)%TAU-Math.PI)>.5)A.tyaw=h}
    drone_(dt);near((ME.x+GR.x)/2,(ME.z+GR.z)/2,2);return true}
  // back into the drone: it comes to meet her
  if(GR.s==4){const d=hyp(GR.px-GR.x,GR.pz-GR.z);if(d>9){const s=Math.min(d-8,16*dt);GR.px-=(GR.px-GR.x)/d*s;GR.pz-=(GR.pz-GR.z)/d*s}GR.ph=Math.max(0,GR.ph-dt*2);near(GR.px,GR.pz,2.500);if(walk(GR.px,GR.pz,9,2.600)||now-GR.t>4){GR.s=5;GR.t=now}return true}
  near(GR.px,GR.pz,5);if(now-GR.t>.7){GR.s=0;GR.still=0;GR.quiet=Math.max(GR.quiet,now+20);A.x=GR.px;A.z=GR.pz;if(!A.to||A.talt<30)A.talt=46;if(GR.why=='order')GR.quiet=now+300}return true}
/** the empty drone waits, and when they walk on it comes along by itself, low above the street */
function drone_(dt){const[rx,rz,fx,fz]=cam_(),d=hyp(GR.px-ME.x,GR.pz-ME.z);if(!GR.pg&&d>21)GR.pg=true;if(GR.pg){const x=ME.x-rx*10.500+fx*3,z=ME.z-rz*10.500+fz*3,e=hyp(x-GR.px,z-GR.pz);GR.ph=Math.min(1,GR.ph+dt*1.200);const s=Math.min(e,(Math.min(e*.8,14)+ME.v)*dt);if(e>.01){GR.px+=(x-GR.px)/e*s;GR.pz+=(z-GR.pz)/e*s}if(e<2&&!ME.go&&(GR.pw+=dt)>2&&dry(GR.px,GR.pz)){GR.pg=false;GR.pw=0}else if(ME.go)GR.pw=0}else GR.ph=Math.max(0,GR.ph-dt*.9)}
/** a tap on the ground close by: she walks there. false = too far, she flies */
function stepTo(x,z){if(GR.s!=3||hyp(x-GR.x,z-GR.z)>17||!dry(x,z))return false;GR.goal=[x,z];GR.stroll=null;MK={x,z,t:T,got:0};return true}
/* the three of them in the picture: he, she, and her drone. Drawn over the world, in the same pixels, the far one first */
let foot,him,leeg;const pic=(im,sx,sy,w,h,x,y,fl)=>{ox.save();if(fl){ox.translate(2*x+w,0);ox.scale(-1,1)}ox.drawImage(im,sx,sy,w,h,x,y,w,h);ox.restore()};
const shade_=(x,y,w)=>{ox.fillStyle=css(K);for(let j=-2;j<=2;j++)for(let i=-Math.round(w*Math.sqrt(1-j*j/7));i<=w*Math.sqrt(1-j*j/7);i++)if((x+i+y+j)&1)ox.fillRect(x+i,y+j,1,1)};
/** which way somebody walks on the screen: 1 sideways, 2 to us, 3 away. And if it is to the left */
const facing=(dx,dz)=>{const[rx,rz,fx,fz]=cam_(),s=dx*rx+dz*rz,f=dx*fx+dz*fz;return Math.abs(s)>Math.abs(f)*.75?[1,s<0]:[f>0?3:2,false]};
function people(){const L=[],k=Math.floor(T*8)%8;GR.sx=null;
  if(HOME.on&&RIDE.how=='lopen'&&ME.on){const q=proj(ME.x,0,ME.z);if(q&&q[2]<420)L.push([q[2],()=>{const x=Math.round(q[0]),y=Math.round(q[1]),[r,fl]=ME.go?facing(ME.dx,ME.dz):[0,false],f=ME.go?Math.floor(T*9)%8:Math.floor(T*2.500)%8;if(q[2]<56){shade_(x,y,15);pic(him,f*48,r*64,48,64,x-24,y-61,fl)}else pic(him,f*24,320+r*32,24,32,x-12,y-31,fl)}])}
  if(GR.s>=2){const d=proj(GR.px,0,GR.pz);if(d)L.push([d[2]+.5,()=>{const x=Math.round(d[0]),y=Math.round(d[1]),up=GR.ph,run=up>0||GR.s==5||GR.s==4;shade_(x,y,24);const lift_=Math.round(20*up+(up>0?2*Math.sin(T*4):0));if(GR.s==2&&T-GR.t<.9||GR.s==5)ox.drawImage(atlas,(GR.s==5?k:0)*112,0,112,104,x-56,y-100,112,104);else ox.drawImage(leeg,(run?1+(k&1):0)*112,0,112,64,x-56,y-64-lift_,112,64)}])}
  const hop=GR.s==2&&T-GR.t>=.9?clamp((T-GR.t-.9)/.6,0,1):-1;if(GR.s==3||GR.s==4||hop>=0){const[,,fx,fz]=cam_(),o=hop>=0?hop*2.500:0,q=proj(GR.x-fx*o,0,GR.z-fz*o);if(q)L.push([q[2]-(hop>=0?1:0),()=>{const x=Math.round(q[0]),y=Math.round(q[1]-(hop>=0?26*(1-hop)+12*Math.sin(hop*Math.PI):0)),tk=talkT>0&&who!='h';let r=0,fl=false,f=k;
      if(GR.go){const[a,b]=facing(GR.dx,GR.dz);r=a==1?(tk?4:3):a==2?5:6;fl=b;f=Math.floor(T*10)%8}else{const s=proj(ME.x,0,ME.z),left=s&&s[0]<q[0],look=(T%9)>5.500;if(GR.wave>0||hop>=0)r=2;else if(look||tk&&T%4>2){r=tk?8:7;fl=left}else r=tk?1:0;if(!tk&&r!=2)f=Math.floor(T*4)%8}
      if(hop<0)shade_(x,y,10);pic(foot,f*72,r*72,72,72,x-36,y-67,fl);GR.sx=x;GR.sy=y}])}
  L.sort((a,b)=>b[0]-a[0]);for(const q of L)q[1]()}
