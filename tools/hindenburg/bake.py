from shot import *
import sys
src=open('/home/claude/test/reach.py').read(); js=src.split("JS='''")[1].split("'''")[0]; rooms=js.split("const A=6.8")[1].split("const bad=")[0]
JS='''(()=>{const h=__h,Y0=22.9,G=.07,T3=h.THREE;h.baked.clear();
const bk=(a,l,c)=>(a*8192+c+4096)*128+l,key=(x,y,z)=>bk(Math.round(x/G),Math.round(y/.4),Math.round(z/G));
function flood(){const seen=new Map(),q=[];const add=(x,y,z)=>{x=Math.round(x/G)*G;z=Math.round(z/G)*G;const k=key(x,y,z);if(seen.has(k))return;if(y<.3&&(x<172||x>214||Math.abs(z)>9))return;seen.set(k,y);q.push([x,y,z])};
 const ok=(X,Z,y,X0,Z0)=>{const f=h.floorAt(X,Z,y);return Number.isNaN(f)||h.hits(X,Z,f)?NaN:f};const free=(x,y,z)=>{if(!h.hits(x,z,y))return add(x,y,z);for(let d=.07;d<1.3;d+=.07)for(let i=0;i<16;i++){const X=x+Math.cos(i*.3927)*d,Z=z+Math.sin(i*.3927)*d,g=h.floorAt(X,Z,y);if(!Number.isNaN(g)&&!h.hits(X,Z,g))return add(X,g,Z)}};add(212,0,3);
 while(q.length){const [x,y,z]=q.pop();for(const [dx,dz] of [[G,0],[-G,0],[0,G],[0,-G]]){const f=ok(x+dx,z+dz,y,x,z);if(!Number.isNaN(f))add(x+dx,f,z+dz)}
  for(const l of h.links)for(const [e,o,r] of [['a','b',l.ra],['b','a',l.rb]]){const t=l[e],u=l[o];if(Math.abs(t[0]-x)<1.4&&Math.hypot(t[0]-x,t[2]-z)<Math.min(1.35,r||9)&&Math.abs(t[1]+Y0-y)<.7){const f=h.floorAt(u[0],u[2],u[1]+Y0);if(!Number.isNaN(f))free(u[0],f,u[2])}}}
 return seen}
const s1=flood();const cols=new Map();for(const [k,y] of s1){if(y<.3)continue;const c=Math.floor(k/128);(cols.get(c)||cols.set(c,[]).get(c)).push(y)}
const out=new Map(),gnd=new Set(),v=[0,1,2].map(()=>new T3.Vector3()),L=new T3.Vector3(),RR=.125,who={};
h.scene.updateMatrixWorld(true);const D=h.PDOOR,podL=__pods;
h.scene.traverse(o=>{if(!o.isMesh||(()=>{for(let q=o;q;q=q.parent)if(q.name=='look36')return 1})()||!o.geometry?.attributes?.position||o.isInstancedMesh)return;const m=o.material;if(o.parent===h.scene&&o.geometry.type=='SphereGeometry')return;let p=o,dd=0;while(p){if(p.name=='slide'||p.name=='pod-prop')dd=1;p=p.parent}if(dd)return;const pod=podL.find(q=>q.shellMesh===o);
 const P=o.geometry.attributes.position,I=o.geometry.index,n=I?I.count:P.count,nm=(o.parent?.name||'')+':'+(o.name||m.name||'');
 for(let i=0;i<n;i+=3){for(let q=0;q<3;q++)v[q].fromBufferAttribute(P,I?I.getX(i+q):i+q).applyMatrix4(o.matrixWorld);const [a,b,c]=v;const lo=Math.min(a.y,b.y,c.y);const ab=a.distanceTo(b),ac=a.distanceTo(c),bc=b.distanceTo(c);if(ab>90||ac>90)continue;const na=Math.max(1,Math.ceil(Math.max(ab,bc)/.055)),nb=Math.max(1,Math.ceil(Math.max(ac,bc)/.055));const groundish=lo<1.72;if(Math.max(a.x,b.x,c.x)<10||Math.min(a.x,b.x,c.x)>260&&lo>2)continue;
  if(na*nb>4e5&&!groundish)continue;
  for(let s=0;s<=na;s++){const u=s/na;for(let t=0;t<=nb;t++){const w=t/nb;if(u+w>1.0001)break;const x=a.x+(b.x-a.x)*u+(c.x-a.x)*w,y=a.y+(b.y-a.y)*u+(c.y-a.y)*w,z=a.z+(b.z-a.z)*u+(c.z-a.z)*w;
   if(y<1.72){if(y>.45)gnd.add(bk(Math.floor(x/.2),0,Math.floor(z/.2)));if(y<1)continue}
   if(o.name?.startsWith('skin')||o.material.name?.startsWith('skin')||nm.includes('skin')){const H=h.HATCH;if(y<4&&x>H[0]&&x<H[1]&&Math.abs(z)>H[2]&&Math.abs(z)<H[3])continue;const Q=h.HATCH2;if(y<16&&x>Q[0]&&x<Q[1]&&Math.abs(z)<Q[2])continue}if(h.HOLES.some(q=>q[0].some(k=>nm.includes(k))&&x>q[1]&&x<q[2]&&y>q[3]&&y<q[4]&&Math.abs(z-(q[6]||0))<q[5]))continue;if(pod){o.worldToLocal(L.set(x,y,z));if(L.x>2.7||L.z*pod.s<0&&Math.abs(L.x-D[0])<D[2]&&Math.abs(L.y-D[1])<D[3])continue}
   const ci=Math.round(x/G),cj=Math.round(z/G);for(let e=-2;e<=2;e++)for(let f=-2;f<=2;f++){const ys=cols.get((ci+e)*8192+cj+f+4096);if(!ys)continue;const ex=(ci+e)*G-x,ez=(cj+f)*G-z;if(ex*ex+ez*ez>RR*RR)continue;for(const fy of ys)if(y>fy+.42&&y<fy+1.7){const k=bk(ci+e,Math.round(fy/.4),cj+f);if(!out.has(k))out.set(k,nm)}}}}}});
for(const k of out.keys())h.baked.add(k);
const s2=flood(),G2=G;const seen={has:k=>s2.has(k)};
const A=6.8,B=4.4,near=(x,y,z,r=.3)=>{for(let a=-r;a<=r;a+=G)for(let b=-r;b<=r;b+=G)for(const d of [0,.4,-.4])if(s2.has(key(x+a,y+d,z+b)))return true;return false},'''+rooms[rooms.index('ky=x'):]+'''
const pl=h.PLACES.filter(p=>p.w).filter(p=>{h.jump(h.PLACES.indexOf(p));return h.hits(h.me.p.x,h.me.p.z,h.me.p.y)}).map(p=>{const m=h.me.p;return [p.id,m.x.toFixed(2),m.z.toFixed(2),out.get(key(m.x,m.y,m.z))]});
const bad=T.filter(t=>!near(t[1],t[2],t[3])).map(t=>{const c={};for(let a=-.8;a<=.8;a+=G)for(let b=-.8;b<=.8;b+=G){const w=out.get(key(t[1]+a,t[2],t[3]+b));if(w)c[w]=(c[w]||0)+1}return [t[0],t[1],+(+t[2]).toFixed(2),t[3],Object.entries(c).sort((a,b)=>b[1]-a[1]).slice(0,5).join(' ')]});
for(const R of h.rooms)if(!near(R.w[0],R.w[1]+Y0,R.w[2],.15))bad.push(['berth',R.n]);for(const p of h.PLACES){if(!p.w||p.mode=='orbit')continue;h.jump(h.PLACES.indexOf(p));const m=h.me.p;if(!near(m.x,m.y,m.z,.15))bad.push(['place',p.id])}const lk=[];for(const l of h.links)for(const e of ['a','b']){const t=l[e];if(h.hits(t[0],t[2],t[1]+Y0))lk.push([l.up,e,t,out.get(key(t[0],h.floorAt(t[0],t[2],t[1]+Y0),t[2]))])}
const data=[];for(const k of [...out.keys(),...gnd]){const l=k%128,r=(k-l)/128,a=Math.floor(r/8192);data.push(a,l,r-a*8192-4096)}
return {s1:s1.size,s2:s2.size,blocked:out.size,gnd:gnd.size,rooms:T.length,bad,pl,lk,data,S1:[...s1.keys()],S2:[...s2.keys()],O:[...out]}})()'''
open('/home/claude/test/_b.js','w').write(JS)
with sync_playwright() as p:
    b,pg=open_page(p); pg.set_default_timeout(900000); r=pg.evaluate(JS); d=r.pop('data'); json.dump([r.pop('S1'),r.pop('S2'),r.pop('O')],open('/home/claude/test/map.json','w'))
    import array; a=array.array('h',[int(v) for v in d]); open('/home/claude/games/public/hindenburg/js/walk.bin','wb').write(a.tobytes()); print('KB',len(d)*2//1024)
    for k in('bad','pl','lk'):
        print(k); [print('  ',*x) for x in r.pop(k)]
    print(r); b.close()
