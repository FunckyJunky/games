import sys; sys.path.insert(0,'/home/claude/six')
from b import *
import base64
JS="""async()=>{const h=__h,v=h.voy,C=v.crew,S=new Map(),q=.05;const CR=await import('./js/crew.js');const add=(x,y,z,r)=>{for(let i=Math.ceil((x-r)/q);i*q<=x+r;i++)for(let k=Math.ceil((z-r)/q);k*q<=z+r;k++){if(Math.hypot(i*q-x,k*q-z)>r)continue;const f=h.floorAt(i*q,k*q,y+.05);if(Number.isNaN(f)||Math.abs(f-y)>.6||f<.5&&f>-.1)continue;S.set(i+','+k+','+Math.round(f/.4),[i,k,f])}};
const N=C.net,P=N.P;P.forEach((p,i)=>{add(p.x,p.y,p.z,.6);for(const[m,,l]of N.adj[i]){if(m<i||l!=null)continue;const u=P[m],d=p.distanceTo(u),n=Math.ceil(d/.25);for(let k=1;k<n;k++){const e=p.clone().lerp(u,k/n),f=h.floorAt(e.x,e.z,e.y);if(!Number.isNaN(f))add(e.x,f,e.z,.55)}}});
for(const id in CR.spots()){const s=C.spot(id);if(s?.at)add(s.at.x,s.at.y,s.at.z,.7)}for(const a of C.list){add(a.home.x,a.home.y,a.home.z,.7);if(a.post)add(a.post.x,a.post.y,a.post.z,.6)}for(const k in CR.SEATS)CR.SEATS[k].forEach((_,i)=>{const s=C.seatOf(k,i);add(s.stand.x,s.stand.y,s.stand.z,.6);add(s.p.x+Math.sin(s.yaw)*.45,s.stand.y,s.p.z+Math.cos(s.yaw)*.45,.4)});
const A=new Float32Array(S.size*3);let c=0;for(const e of S.values())A.set(e,c++*3);let s='';const u=new Uint8Array(A.buffer);for(let i=0;i<u.length;i+=32768)s+=String.fromCharCode(...u.subarray(i,i+32768));return btoa(s)}"""
with sync_playwright() as p:
    b,pg=boot(p,200,120); voy(pg,8,.2); d=base64.b64decode(pg.evaluate(JS)); open('cells.bin','wb').write(d); print(len(d)//12); b.close()
