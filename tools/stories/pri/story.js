// ==== The Happy Prince: gold, birds, reeds and flight
const OPEN=[[2,0,.8,4.6],[0,0,2.6,4.6],[1,0,27,4.2],[1,0,40,4],[2,1,84,4],[2,0,9.5,4.4]];
Object.assign(X_,{gild(a){actor(a[0]).gold=+a[1]},moth(a){BK.moth=+a[0]},still(a){actor(a[0]).still=+a[1]},leaves(a){BK.leaves=+a[0]},dream(a){BK.dreamy=+a[0]}});
const SOLID=[[-1.7,-99,-1.7,1.7,.05,1.7],[-8.4,-99,-32,8.4,7.9,-12.2],[-14.5,-99,-24,14.5,-5.6,-13],[-26,-99,-20,-12.6,-5.2,22],[12.6,-99,-20,26,-5.2,22],[-22,-99,13.2,22,-5.0,24]];
function flyStart(){const B=BK,w=B.wait,b=bd('sw');b.p=b.orb=null;b.fT=0;b.fold=0;b.ext=1;B.fl={x:b.x,y:b.y,z:b.z,yaw:b.yaw,pitch:0,roll:0,v:6,ca:null};w.d=99;const to=[+w.a[1],+w.a[2],+w.a[3]];B.fl.yaw=b.yaw=Math.atan2(to[0]-b.x,to[2]-b.z)+.5}
function flyStep(dt){const B=BK,w=B.wait,F=B.fl,b=bd('sw'),to=[+w.a[1],+w.a[2],+w.a[3]],J=joy.id!=null,sx=(key.right?1:0)-(key.left?1:0)+(key.r||0)-(key.l||0),sy=(key.up||0)-(key.down||0),act=sx||sy||J;w.t2=act?0:(w.t2||0)+dt;
 const dx=to[0]-F.x,dy=to[1]-F.y,dz=to[2]-F.z,H=Math.hypot(dx,dz);w.d=Math.hypot(dx,dy,dz);const near=w.d<7,help=w.auto||near?1:w.t2>4?.75:w.t2>1.5?.25:0;
 const Y=Math.atan2(dx,dz),e=wn(Y-F.yaw);let turn=-sx*1.9+clamp(e*1.6,-1.5,1.5)*help*(near&&act?.6:1);F.turn=mix(F.turn||0,turn,Math.min(1,dt*5));F.yaw+=F.turn*dt+-(dragX||0)*1.2;
 const pt=sy*.75+clamp(Math.atan2(dy+(H>9?1.5:0),H),-.8,.8)*help*(sy?.35:1);F.pitch+=(pt-F.pitch)*Math.min(1,dt*3);if(hit.a){F.v=Math.min(11,F.v+3.2);F.y+=.0;b.ph=0;bsfx('s_flap',.5);w.pop=1}F.v+=((near?mix(2.4,5,clamp(w.d/7,0,1)):5.6)-F.v)*Math.min(1,dt*.9);
 const c=Math.cos(F.pitch);let nx=F.x+Math.sin(F.yaw)*c*F.v*dt,ny=F.y+Math.sin(F.pitch)*F.v*dt,nz=F.z+Math.cos(F.yaw)*c*F.v*dt;ny=clamp(ny,-14.6,15);const R=Math.hypot(nx,nz);if(R>58){nx*=58/R;nz*=58/R;F.yaw+=wn(Y-F.yaw)*dt*2}
 for(const[a,b_,c_,d,e_,f]of SOLID)if(nx>a-.4&&nx<d+.4&&nz>c_-.4&&nz<f+.4&&ny<e_+.4&&ny>b_){const o=[[nx-a+.4,0],[d+.4-nx,1],[nz-c_+.4,2],[f+.4-nz,3],[e_+.4-ny,4]].sort((p,q)=>p[0]-q[0])[0][1];if(o==0)nx=a-.4;else if(o==1)nx=d+.4;else if(o==2)nz=c_-.4;else if(o==3)nz=f+.4;else ny=e_+.4;F.pitch=Math.max(F.pitch,.35)}
 if(R>24&&ny<-4.2){ny+=dt*4;F.pitch=Math.max(F.pitch,.2)}
 F.x=nx;F.y=ny;F.z=nz;Object.assign(b,{x:nx,y:ny,z:nz,yaw:F.yaw,pitch:F.pitch});b.roll+=(clamp(F.turn*.75,-1.05,1.05)-b.roll)*Math.min(1,dt*5);b.glide=clamp((F.v-6.5)/4,0,1)*0+(sy<-.2?.8:.15);
 const T_=F.ca||(F.ca=[F.x-Math.sin(F.yaw)*2,F.y+.6,F.z-Math.cos(F.yaw)*2]),D=LAND?1.55:1.85,g=[F.x-Math.sin(F.yaw)*c*D,F.y+.42-Math.sin(F.pitch)*D*.8,F.z-Math.cos(F.yaw)*c*D],k=Math.min(1,dt*6);for(let i=0;i<3;i++)T_[i]+=(g[i]-T_[i])*k;[cam.x,cam.y,cam.z]=T_;const lx=F.x+Math.sin(F.yaw)*1.6-T_[0],ly=F.y+.10+Math.sin(F.pitch)*1.2-T_[1],lz_=F.z+Math.cos(F.yaw)*1.6-T_[2];cam.yaw=Math.atan2(lx,lz_);cam.pitch=Math.atan2(ly,Math.hypot(lx,lz_));ZOOM=.92-.05*clamp((F.v-6)/5,0,1);basis();if(w.d<+w.a[4])b.ext=0}
// points of light
function storyDots(B){const P=B.A.prince,cold=Math.max(...GC),gl_=GW[1]+GW[2];
 if(P&&P.K&&P.vis){for(const s of[-1,1]){const v=P.w(P.K.hd.at([s*.031,1.613,.080]));dot(v[0],v[1],v[2],.011,.05,.03,.8)}
  const h=RUBY(P);dot(h[0],h[1],h[2],.062,1.5+.4*Math.sin(T*2),.05,.1);dot(h[0]+.02,h[1]+.02,h[2]+.03,.018,1,.05,1.2);
  if(B.tears)for(const s of[-1,1])for(let i=0;i<7;i++){const q=(T*.16+i/7+(s>0?.07:0))%1,hd=P.K.hd,x=s*(.033+.012*Math.min(1,q*2.4)),y=1.600-.085*q,z=.083-.030*Math.max(0,q-.35);const v=P.w(hd.at([x,y,z]));dot(v[0],v[1],v[2],.0085*(1+.5*Math.sin(q*3.1)),.0,.03,1.2*B.tears*Math.min(1,q*8)*Math.min(1,(1-q)*6))}
  if(im>.3)for(let i=0;i<60;i++){const u=(rnd(i)+T*.05*(.5+rnd(i+5)))%1,a=i*2.4+T*.3;dot(P.x+(.6+.8*rnd(i+9))*Math.sin(a),P.yy+3.9*u,P.z+(.6+.8*rnd(i+9))*Math.cos(a),.014,.9*im*(1-u)*Math.min(1,u*5),.05,.05)}}
 for(const d of B.drops||[]){const q=d.t*d.t,x=mix(d.a[0],d.b[0],d.t),z=mix(d.a[2],d.b[2],d.t),y=mix(d.a[1],d.b[1],q);for(let i=0;i<4;i++)dot(x,y+i*.022*(1+d.t),z,.034-.007*i,.05,.03,1.5)}
 if(B.pn=='sans'&&BK){for(let i=0;i<120;i++){const u=(T*.75+rnd(i))%1,a=i*2.4,r=.75*u*(.5+.5*rnd(i+3));dot(3.8+r*Math.sin(a),1.7+1.5*u-2.0*u*u,1.5+r*Math.cos(a),.017,0,.02,.8*cold)}}
 if(B.pn=='river'){for(let i=0;i<70;i++){const x=(rnd(i)*24-12+T*.12*(.5+rnd(i+2)))%12,y=.25+1.8*rnd(i+7)+.15*Math.sin(T*.8+i),z=-6+15*rnd(i+13);dot(x,y,z,.010,.30*GW[1]*(.6+.4*Math.sin(T*2+i)),.05,.16*GC[0])}}
 if(B.leaves)for(let i=0;i<50;i++){const u=(rnd(i)+T*.07*(.6+rnd(i+4)))%1;dot(-9+18*((rnd(i+8)+T*.05)%1),3.6*(1-u),-4+11*rnd(i+15),.028,.35*GW[1]+.05,.05,.25*GC[0])}}
const RUBY=P=>{const c=Math.cos(P.yaw),s=Math.sin(P.yaw),x=-.93,y=2.03,z=.98;return[P.x+x*c+z*s,P.yy+y,P.z-x*s+z*c]};
const REED=[];for(let i=0;i<34;i++){const near=i<22;REED.push([near?-11+1.05*i+.5*rnd(i):-9+1.6*(i-22),near?5.0+1.9*rnd(i+3)-(i%5==0?1.2:0):-6.4-1.3*rnd(i+4),i%2?'reeds':'reeds2',.8+.5*rnd(i+6),i*1.7])}
function storyDraw(thing,U,mir){const B=BK;if(!FG.princeh&&FG.prince)FG.princeh=FG.prince;
 if(B.pn=='river'){B.wnd=mix(B.wnd??.3,B.windT??.3,.02);const W=B.wnd,g=Math.sin(T*1.3)+.5*Math.sin(T*2.9+1);for(const[x,z,m,s,y]of REED){const a=W*(.10*Math.sin(T*1.5+x*.8)+.07)*1.3;thing(m,[x,-.02,z],Mm_(Rz_(-a),Ry_(y)),s)}
  const b=(B.Pm.bow||0)*.95,no=(B.Pm.no||0)*Math.sin(T*5.5)*.30,a=W*(.13*Math.sin(T*1.4)+.10);thing('lady',[0,-.04,2.2],Mm_(Ry_(no),Mm_(Rx_(-b+.10*W*g*.4),Rz_(-a))),1.0);
  if(B.moth){const k=T*1.7,x=3.2*Math.sin(k*.6)+.3*Math.sin(k*4),y=1.5+.35*Math.sin(k*1.9),z=1.2+2.2*Math.cos(k*.5);B.mp=[x,y,z];const f=Math.sin(T*26)*.7,X=Ry_(k);thing('moth',[x,y,z],[X[0].map((v,i)=>v*Math.cos(f)),X[1],X[2]],.42)}}
 const P=B.A.prince;if(P&&P.K&&!mir){const h=RUBY(P);thing('sword',[h[0],h[1]-1.075*1.86,h[2]],Mm_(Ry_(P.yaw),Rz_(0)),1.86)}}
function storyAir(U,w,h){const P=BK.A.prince;if(!P||!P.K||!P.vis)return;gl.enable(gl.BLEND);gl.blendFuncSeparate(gl.ONE,gl.ONE,gl.ZERO,gl.ONE);gl.depthMask(false);gl.bindVertexArray(VAO0);P_halo.set({...U,uFlat:0});const n=clamp(Math.max(GC[1],GW[2])*.6,0,1)*(1+im);P_halo.set({uP:[P.x,P.yy+2.4,P.z-.4,4.2],uL:[.16*n,0],uHard:0});gl.drawArrays(gl.TRIANGLE_STRIP,0,4);const r=RUBY(P);P_halo.set({uP:[r[0],r[1],r[2],.42],uL:[.35,0]});gl.drawArrays(gl.TRIANGLE_STRIP,0,4);gl.depthMask(true);gl.disable(gl.BLEND)}
