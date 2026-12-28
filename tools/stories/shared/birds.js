// ==== birds: a body, two wings that beat, and a path. Beak to +z
const BD=()=>BK.Bd||(BK.Bd={});const bd=n=>BD()[n]||(BD()[n]={x:0,y:0,z:0,yaw:0,pitch:0,roll:0,s:.34,fl:1,ph:Math.random()*6,fold:0,fT:0,vis:1});
Object.assign(X_,{
 bird(a){const b=bd(a[0]);Object.assign(b,{x:+a[1],y:+a[2],z:+a[3],yaw:+a[4]||0,p:null,orb:null,fT:0,fold:0,vis:1});if(a[5])b.s=+a[5]},
 bgo(a){const b=bd(a[0]);b.orb=null;b.fT=0;const e=[+a[1],+a[2],+a[3]];if(BK.inst){[b.x,b.y,b.z]=e;b.p=null;if(a[5]!=null){b.yaw=+a[5];b.fT=b.fold=1}}else b.p={a:[b.x,b.y,b.z],b:e,t:0,d:+a[4]||2,h:+a[6]||.4,end:a[5]!=null?+a[5]:null}},
 borb(a){const b=bd(a[0]);b.p=null;b.fT=0;b.orb={x:+a[1],y:+a[2],z:+a[3],r:+a[4],w:+a[5],h:+a[6]||.1,a:Math.atan2(b.x-+a[1],b.z-+a[3])}},
 bfold(a){bd(a[0]).fT=+a[1];if(BK.inst)bd(a[0]).fold=+a[1]},brm(a){for(const n of a)delete BD()[n]},blook(a){bd(a[0]).lk=a[1]=='-'?null:a.slice(1,4).map(Number)},btuck(a){bd(a[0]).tk=+a[1]},byaw(a){bd(a[0]).yT=+a[1];if(BK.inst)bd(a[0]).yaw=+a[1]},
 flock(a){const[n,x,y,z,vx,vy,vz]=a.map(Number);for(let i=0;i<n;i++){const u=i*2.4,r=.5+.55*Math.sqrt(i);Object.assign(bd('f'+i),{x:x+r*Math.sin(u),y:y+.4*Math.sin(i*1.9),z:z+r*Math.cos(u),v:[vx,vy,vz],yaw:Math.atan2(vx,vz),s:.32,fT:0,p:null,orb:null,out:0})}},
 flockin(a){for(let i=0;i<+a[0];i++){const u=i*2.4;const b=bd('f'+i);b.v=null;b.orb={x:+a[1],y:+a[2]+.35*Math.sin(i*1.7),z:+a[3],r:+a[4]*(.6+.12*i),w:(i%2?-1:1)*(.8+.1*(i%4)),h:.25,a:u}}},
 rip(a){ripple(+a[0],+a[1])},wind(a){BK.windT=+a[0]},drop(a){BK.drops=BK.drops||[];if(!BK.inst)BK.drops.push({a:a.slice(0,3).map(Number),b:a.slice(3,6).map(Number),t:0,d:+a[6]||1.1})},tears(a){BK.tears=+a[0]},danger(a){BK.danger=+a[0]},sunpos(a){BK.sunp=a.map(Number)},steam(a){BK.steam=+a[0]},ghost(a){BK.ghost=+a[0]},drip(a){BK.drip=+a[0]}
});
const RIP=[];function ripple(x,z){RIP.push({x,z,t:0});if(RIP.length>6)RIP.shift()}
function birdStep(dt){const B=BK;for(const n in B.Bd){const b=B.Bd[n];let vx=0,vy=0,vz=0;const o=[b.x,b.y,b.z];b.fold+=clamp(b.fT-b.fold,-dt*2.2,dt*2.2);
  if(b.v){for(let i=0;i<3;i++)b['xyz'[i]]+=b.v[i]*dt;b.y+=.12*Math.sin(T*3+b.ph)*dt}
  if(b.p){const p=b.p;p.t=Math.min(1,p.t+dt/p.d);const k=ease(p.t);[b.x,b.y,b.z]=[0,1,2].map(i=>mix(p.a[i],p.b[i],k)+(i==1?p.h*Math.sin(k*Math.PI):0));if(p.t>=1){b.p=null;if(p.end!=null){b.yT=p.end;b.fT=1}}}
  if(b.orb){const q=b.orb;q.a+=q.w*dt;const x=q.x+q.r*Math.sin(q.a),z=q.z+q.r*Math.cos(q.a),k=Math.min(1,dt*4);b.x+=(x-b.x)*k;b.z+=(z-b.z)*k;b.y+=(q.y+q.h*Math.sin(q.a*2+b.ph)-b.y)*k;if(B.pn=='river'&&b.y<.14&&(b.rt=(b.rt||0)-dt)<0){b.rt=.5;ripple(b.x,b.z)}}
  if(!b.ext){vx=(b.x-o[0])/dt;vy=(b.y-o[1])/dt;vz=(b.z-o[2])/dt;const s=Math.hypot(vx,vz);if(dt>0&&s>.12){const y=Math.atan2(vx,vz),d=wn(y-b.yaw);b.yaw+=d*Math.min(1,dt*7);b.roll+=(clamp(-d*2.2,-1,1)-b.roll)*Math.min(1,dt*4);b.pitch+=(clamp(Math.atan2(vy,s),-.9,.9)-b.pitch)*Math.min(1,dt*5);b.yT=null}else{b.roll*=1-Math.min(1,dt*5);b.pitch*=1-Math.min(1,dt*5);if(b.yT!=null)b.yaw+=wn(b.yT-b.yaw)*Math.min(1,dt*3.5)}
   b.glide=clamp((vy<-.5?.8:0)+(b.orb?.35:0),0,1)}
  b.ph+=dt*(b.fold>.5?1:mix(19,7,b.glide||0))}
 for(const r of RIP)r.t+=dt;for(const d of B.drops||[])d.t+=dt/d.d;if(B.drops)B.drops=B.drops.filter(d=>{if(d.t<1)return true;bsfx('s_drop',.7);X_.sp([...d.b,14,.55,'glass']);return false})}
function birdDraw(thing_,U,mir){const B=BK;for(const n in B.Bd){const b=B.Bd[n];if(!b.vis)continue;if(Math.hypot(b.x-cam.x,b.y-cam.y,b.z-cam.z)<.12)continue;const Y=Ry_(b.yaw+(b.lyaw||0)),X=Mm_(Y,Mm_(Rx_(b.pitch-(b.fold)*.42),Rz_(b.roll)));const O=[b.x,b.y+.115*b.s*b.fold*2.2,b.z],D=(m,R,o,s)=>thing_(m,o,R,s);
  D('swb',X,O,b.s);const w=Math.sin(b.ph)*(1-(b.glide||0)*.7)*.85+.12;for(const q of[-1,1]){if(b.fold>.6){const M=[X[0].map(v=>v*q),X[1],X[2]];thing_('swf',O,M,b.s,q<0)}else{const L=Mm_(X,Rz_(q*w));const M=[L[0].map(v=>v*q),L[1],Mm_(L,Ry_(0))[2]];thing_('swl',O,M,b.s,q<0)}}}}
