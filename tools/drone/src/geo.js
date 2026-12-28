// geo.js: what the map says becomes a house, a street, a tree. Shared by the page (models) and the worker (the world, tile by tile).
import earcut from 'earcut';
export const hyp=Math.hypot,TAU=Math.PI*2,clamp=(x,a,b)=>x<a?a:x>b?b:x;
export const hash=(a,b=0)=>{let h=Math.imul((a|0)^0x9e3779b9,0x85ebca6b)^Math.imul((b|0)+0x632be5ab,0xc2b2ae35);h^=h>>>15;h=Math.imul(h,0x2c1b3c6d);h^=h>>>12;return(h>>>0)/4294967296};
export const abs_=d=>{const o=new Array(d.length);let x=0,y=0;for(let i=0;i<d.length;i+=2){x+=d[i];y+=d[i+1];o[i]=x/2;o[i+1]=y/2}return o};
export const pip=(x,z,r)=>{let c=false;for(let i=0,n=r.length,j=n-2;i<n;j=i,i+=2)if((r[i+1]>z)!==(r[j+1]>z)&&x<(r[j]-r[i])*(z-r[i+1])/(r[j+1]-r[i+1])+r[i])c=!c;return c};
export const segd=(px,pz,ax,az,bx,bz)=>{const dx=bx-ax,dz=bz-az,l=dx*dx+dz*dz,t=l?clamp(((px-ax)*dx+(pz-az)*dz)/l,0,1):0;return[hyp(ax+dx*t-px,az+dz*t-pz),ax+dx*t,az+dz*t]};
export const norm=s=>s.toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g,'').replace(/[^a-z0-9 ]+/g,' ').replace(/\s+/g,' ').trim();

export class Geo{constructor(){this.v=[];this.i=[];this.n=0}
  vert(x,y,z,m,u,v,s){this.v.push(x,y,z,m,u,v,s);return this.n++}
  quad(a,b,c,d,m,s,uv){const U=uv||[0,0,1,0,1,1,0,1],q=[a,b,c,d].map((p,k)=>this.vert(p[0],p[1],p[2],m,U[k*2],U[k*2+1],s));this.i.push(q[0],q[1],q[2],q[0],q[2],q[3])}
  tri(a,b,c,m,s,uv){const U=uv||[0,0,1,0,0,1];this.i.push(...[a,b,c].map((p,k)=>this.vert(p[0],p[1],p[2],m,U[k*2],U[k*2+1],s)))}
  poly(rings,y,m,s){const f=[],h=[];rings.forEach((r,k)=>{if(k)h.push(f.length/2);f.push(...r)});const b=this.n;for(let i=0;i<f.length;i+=2)this.vert(f[i],y,f[i+1],m,f[i],f[i+1],s);for(const t of earcut(f,h))this.i.push(b+t)}
  box(x,y,z,w,h,d,a,top,l,dk,s=0){const c=Math.cos(a),n=Math.sin(a),P=(i,j,Y)=>[x+i*w/2*c-j*d/2*n,Y,z+i*w/2*n+j*d/2*c],q=[[-1,-1],[1,-1],[1,1],[-1,1]];for(let k=0;k<4;k++){const A=q[k],E=q[(k+1)%4];this.quad(P(...A,y),P(...E,y),P(...E,y+h),P(...A,y+h),k&1?dk:l,s)}this.quad(P(-1,-1,y+h),P(1,-1,y+h),P(1,1,y+h),P(-1,1,y+h),top,s)}
  cyl(x,z,r0,r1,y0,y1,n,l,d,s,top){for(let k=0;k<n;k++){const a=k/n*TAU,b=(k+1)/n*TAU,m=Math.cos((a+b)/2-2.3)>.1?l:d;this.quad([x+Math.cos(a)*r0,y0,z+Math.sin(a)*r0],[x+Math.cos(b)*r0,y0,z+Math.sin(b)*r0],[x+Math.cos(b)*r1,y1,z+Math.sin(b)*r1],[x+Math.cos(a)*r1,y1,z+Math.sin(a)*r1],m,s);if(top!=null)this.tri([x,y1,z],[x+Math.cos(a)*r1,y1,z+Math.sin(a)*r1],[x+Math.cos(b)*r1,y1,z+Math.sin(b)*r1],top,s)}}
}

/* old Den Helder metres (origin 4.76 E 52.956 N, from the first preview) to a place on earth */
export const DH=(x,z)=>[4.76+x/(111320*Math.cos(52.956*Math.PI/180)),52.956-z/111320];
export const CH=256,LAG=14;
export function maker(rect,O){                              // one tile: chunks of 256 m, ground in layers, then what stands up
  const chunks=new Map(),WATER=[],SOFT=[],HOUSES=[];
  const chunk=(x,z)=>{const k=Math.floor(x/CH)+','+Math.floor(z/CH);let c=chunks.get(k);if(!c)chunks.set(k,c={k,x:(Math.floor(x/CH)+.5)*CH,z:(Math.floor(z/CH)+.5)*CH,g:Array.from({length:LAG},()=>null),up:new Geo,n:0});return c};
  const lay=(x,z,l)=>{const c=chunk(x,z);return c.g[l]||(c.g[l]=new Geo)};
  const wet=(x,z)=>{for(const[b,r]of WATER)if(x>b[0]&&x<b[2]&&z>b[1]&&z<b[3]&&pip(x,z,r[0])&&!r.slice(1).some(h=>pip(x,z,h)))return true;return false};
/* the rules: what the map says becomes a house, a street, a tree */
function house(b){const h0=b[0],r=b[2],o=r[0],n=o.length/2;let cx=0,cz=0,ar=0;for(let i=0;i<n;i++){const j=(i+1)%n;cx+=o[i*2];cz+=o[i*2+1];ar+=o[i*2]*o[j*2+1]-o[j*2]*o[i*2+1]}cx/=n;cz/=n;ar=Math.abs(ar/2);
  const gx=(O[0]+cx/O[2])*1e5,gz=(O[1]-cz/111320)*1e5,sd=Math.floor(hash(gx,gz)*250)+1,g=chunk(cx,cz).up,y0=b[1];if(J&&hyp(cx-J[0],cz-J[1])<9)return;chunk(cx,cz).n++;if(y0<1){const b=[1e9,1e9,-1e9,-1e9];for(let i=0;i<o.length;i+=2){b[0]=Math.min(b[0],o[i]);b[1]=Math.min(b[1],o[i+1]);b[2]=Math.max(b[2],o[i]);b[3]=Math.max(b[3],o[i+1])}HOUSES.push({b,o,id:sd})}                                        // the Lange Jaap is made apart
  // the longest wall says which way the house stands
  let L=0,a=0;for(let i=0;i<n;i++){const j=(i+1)%n,dx=o[j*2]-o[i*2],dz=o[j*2+1]-o[i*2+1],l=hyp(dx,dz);if(l>L){L=l;a=Math.atan2(dz,dx)}}
  const c=Math.cos(a),s=Math.sin(a);let u0=1e9,u1=-1e9,v0=1e9,v1=-1e9;for(let i=0;i<n;i++){const u=o[i*2]*c+o[i*2+1]*s,v=-o[i*2]*s+o[i*2+1]*c;u0=Math.min(u0,u);u1=Math.max(u1,u);v0=Math.min(v0,v);v1=Math.max(v1,v)}
  const lu=u1-u0,lv=v1-v0,fill=ar/(lu*lv),known=h0!==5,shed=ar<26&&!known;let h=known?h0:shed?2.6:ar>900?7.500:5.8,gable=!known&&!shed&&ar<230&&fill>.72&&n<=8;
  const street=Math.floor(hash(gx/80,gz/60)*4),wm=30+2*(hash(sd,3)<.8?street:Math.floor(hash(sd,5)*4)),rm=hash(gx/95+3,gz/70)<.68?50:52;
  for(const q of r){let u=0;const N=q.length/2;for(let i=0;i<N;i++){const j=(i+1)%N,x=q[i*2],z=q[i*2+1],X=q[j*2],Z=q[j*2+1],l=hyp(X-x,Z-z);if(l<.3)continue;const nx=(Z-z)/l,nz=-(X-x)/l,dark=nx*.55+nz*.84>-.1?0:1;g.quad([x,y0,z],[X,y0,Z],[X,h,Z],[x,h,z],(shed?36:ar>900?34:wm)+dark,sd,[u,y0,u+l,y0,u+l,h,u,h]);u+=l}}
  if(!gable){g.poly(r,h,shed?56:54,sd);if(ar>140&&!shed){const k=Math.min(5,Math.floor(ar/260)+1);for(let i=0;i<k;i++){const u=u0+lu*(.2+.6*hash(sd,i)),v=v0+lv*(.2+.6*hash(sd,i+9)),x=u*c-v*s,z=u*s+v*c;if(pip(x,z,o))g.box(x,h,z,2.4,1.3,1.8,a,55,55,53,sd)}}return}
  const row=lv<8.5&&lu<14.500,ax=row?1:0,rh=clamp((ax?lu:lv)*.42,2.200,4.200),P=(u,v,y)=>[u*c-v*s,y,u*s+v*c],e=.25;   // a house in a row: the ridge runs along the street
  const R=ax?[[u0-e,v0,u0-e,v1],[u1+e,v0,u1+e,v1],[(u0+u1)/2,v0,(u0+u1)/2,v1]]:[[u0,v0-e,u1,v0-e],[u0,v1+e,u1,v1+e],[u0,(v0+v1)/2,u1,(v0+v1)/2]],T=R[2],sl=hyp(rh,(ax?lu:lv)/2),wl=ax?lv:lu;
  R.slice(0,2).forEach((E,k)=>{const nx=(E[0]-T[0])*c-(E[1]-T[1])*s,nz=(E[0]-T[0])*s+(E[1]-T[1])*c,dk=nx*.55+nz*.84>0?1:0;g.quad(P(E[0],E[1],h-.15),P(E[2],E[3],h-.15),P(T[2],T[3],h+rh),P(T[0],T[1],h+rh),rm+dk,sd,[0,0,wl,0,wl,sl,0,sl])});
  for(const k of[0,2])g.tri(P(R[0][k],R[0][k+1],h),P(R[1][k],R[1][k+1],h),P(T[k],T[k+1],h+rh),wm+(k?1:0),sd,[0,0,.2,0,.1,.1]);
  if(hash(sd,7)<.6){const q=P(T[0]*.88+T[2]*.12,T[1]*.88+T[3]*.12,0);g.box(q[0],h+rh-.7,q[2],.9,1.7,.9,a,55,56,33,sd)}}
function strip(p,w,l,m,y=0){let s=0;for(let i=0;i+3<p.length;i+=2){let x=p[i],z=p[i+1],X=p[i+2],Z=p[i+3];const L=hyp(X-x,Z-z);if(L<.2)continue;const dx=(X-x)/L,dz=(Z-z)/L,e=Math.min(w*.32,1.500);x-=dx*e;z-=dz*e;X+=dx*e;Z+=dz*e;const nx=-dz*w/2,nz=dx*w/2,k=Math.max(1,Math.ceil(L/90));for(let q=0;q<k;q++){const a=q/k,b=(q+1)/k,ax=x+(X-x)*a,az=z+(Z-z)*a,bx=x+(X-x)*b,bz=z+(Z-z)*b;lay((ax+bx)/2,(az+bz)/2,l).quad([ax+nx,y,az+nz],[bx+nx,y,bz+nz],[bx-nx,y,bz-nz],[ax-nx,y,az-nz],m,0,[s+L*a,w,s+L*b,w,s+L*b,0,s+L*a,0])}s+=L}}
function tree(x,z,s,k){const g=chunk(x,z).up,sd=Math.floor(hash(x*9,z*9)*250)+1,y=1.300*s,h=(k?6.500:5)*s,r=(k?1.900:2.300)*s;g.quad([x-.25*s,0,z],[x+.25*s,0,z],[x+.25*s,y+1,z],[x-.25*s,y+1,z],63,sd);const n=6,a0=hash(sd,2);for(let i=0;i<n;i++){const a=(i+a0)/n*TAU,b=(i+1+a0)/n*TAU,m=Math.cos((a+b)/2-2.300)>.35?60:Math.cos((a+b)/2-2.300)>-.4?61:62,A=[x+Math.cos(a)*r,y+h*.38,z+Math.sin(a)*r],E=[x+Math.cos(b)*r,y+h*.38,z+Math.sin(b)*r];g.tri(A,E,[x,y+h,z],m,sd);g.tri(E,A,[x,y-.3,z],62,sd)}}
const pool=(x,z,r)=>{const g=lay(x,z,12);for(let k=0;k<7;k++){const a=k/7*TAU,b=(k+1)/7*TAU;g.tri([x,0,z],[x+Math.cos(a)*r,0,z+Math.sin(a)*r],[x+Math.cos(b)*r,0,z+Math.sin(b)*r],17,0)}};

function boat(x,z,a){const g=chunk(x,z).up,s=Math.floor(hash(x*5,z*5)*250)+1;g.box(x,0,z,7,1,2.300,a,29,hash(s,1)<.5?46:29,hash(s,1)<.5?46:35,s);g.box(x-Math.cos(a)*.6,1,z-Math.sin(a)*.6,2.400,.8,1.500,a,55,40,40,s);if(hash(s,2)<.7)g.box(x+Math.cos(a)*.8,1,z+Math.sin(a)*.8,.28,9,.28,a,71,71,71,s)}
function jaap(x,z){const g=chunk(x,z).up;for(let i=0;i<11;i++){const a=5.600-i*.29,y=i*4.700;g.cyl(x,z,a,a-.29,y,y+4.700,12,24,25,251);g.cyl(x,z,a-.05,a-.05,y+4.300,y+4.750,12,25,25,251)}for(const y of[43,51.700])g.cyl(x,z,4.500,4.500,y,y+1.100,12,29,35,252,55);for(let i=0;i<10;i++)for(const s of[0,2.100,4.200]){const a=s+i*.4,r=5.600-i*.29;g.box(x+Math.cos(a)*r,3+i*4.700,z+Math.sin(a)*r,.5,1.800,1.100,a,41,41,41,253)}
  g.cyl(x,z,2.400,2.400,52.800,54,12,24,25,251);g.cyl(x,z,1.900,1.900,54,57.600,10,26,26,254);g.cyl(x,z,2.800,.3,57.600,60.200,12,24,25,251);g.box(x,60,z,.3,3,.3,0,25,25,25,251)}
  const J=(()=>{const[lo,la]=DH(-2252,58),x=(lo-O[0])*O[2],z=(O[1]-la)*111320;return x>=rect[0]&&x<rect[1]&&z>=rect[2]&&z<rect[3]?[x,z]:null})();
  return{chunks,WATER,SOFT,HOUSES,chunk,lay,wet,house,strip,tree,pool,boat,jaap,J}}
export function ship(g,x,z,a,L,W,l,d,top){const c=Math.cos(a),s=Math.sin(a),P=(u,v,y)=>[x+u*c-v*s,y,z+u*s+v*c],o=[[-L/2,-W/2],[L*.25,-W/2],[L*.42,-W*.3],[L/2,0],[L*.42,W*.3],[L*.25,W/2],[-L/2,W/2]],H=5;for(let i=0;i<7;i++){const A=o[i],E=o[(i+1)%7],r=u=>H+Math.max(0,u/L)*4;g.quad(P(A[0]*.96,A[1]*.8,0),P(E[0]*.96,E[1]*.8,0),P(...E,r(E[0])),P(...A,r(A[0])),i<3?d:l,250)}const f=[];for(const q of o){const p=P(...q,0);f.push(p[0],p[2])}g.poly([f],H+.3,top,250);return(w,h,dd,u,y,v,A=l,E=d,T=top)=>{const p=P(u,v,0);g.box(p[0],y,p[2],w,h,dd,a,T,A,E,249)}}
