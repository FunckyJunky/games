from shot import *
JS='''(()=>{const h=__h,Y0=22.9,G=.14,seen=new Map(),q=[],key=(x,y,z)=>Math.round(x/G)+'|'+Math.round(y/.4)+'|'+Math.round(z/G);
const add=(x,y,z,via)=>{const k=key(x,y,z);if(seen.has(k))return;if(y<.3&&(x<165||x>216||Math.abs(z)>11))return;seen.set(k,via);q.push([x,y,z])};
add(212,0,3,'start');let n=0;const used=new Set();
while(q.length&&n++<900000){const [x,y,z]=q.pop();
 for(const [dx,dz] of [[G,0],[-G,0],[0,G],[0,-G]]){let X=x,Yy=y,Z=z,ok=1;for(let s=0;s<2;s++){const a=X+dx/2,b=Z+dz/2,f=h.floorAt(a,b,Yy);if(Number.isNaN(f)||h.hits(a,b,f)&&!h.hits(X,Z,Yy)){ok=0;break}X=a;Z=b;Yy=f}if(ok)add(X,Yy,Z,1)}
 h.links.forEach((l,i)=>{for(const [e,o,r] of [['a','b',l.ra],['b','a',l.rb]]){const t=l[e],u=l[o];if(Math.hypot(t[0]-x,t[2]-z)<Math.min(1.35,r||9)&&Math.abs(t[1]+Y0-y)<.7){used.add(i+e);const f=h.floorAt(u[0],u[2],u[1]+Y0);if(!Number.isNaN(f))add(u[0],f,u[2],'link')}}})}
const A=6.8,B=4.4,near=(x,y,z,r=.45)=>{for(let a=-r;a<=r;a+=G/2)for(let b=-r;b<=r;b+=G/2)for(const d of [0,.4,-.4])if(seen.has(key(x+a,y+d,z+b)))return true;return false},ky=x=>{for(const f of h.floors)if(x>=f.x0&&x<=f.x1&&f.z0>-.5&&f.z1<.5&&f.z0<0&&f.z1>0){const v=f.y(x,0);if(v<16&&v>1)return v}return NaN};
const T=[];const pO=(188-174.06)/7,pI=(188-176.2)/6;let c=0;for(const s of [-1,1]){for(let i=0;i<7;i++){if(s<0&&i==3){T.push(['pantry',181.15,A,-4.5]);continue}T.push(['cabin outer '+(s<0?'P':'S')+i,188-pO*(i+1)+(i==6?pO-.6:.6),A,s*4.3])}for(let i=0;i<6;i++)T.push(['cabin inner '+(s<0?'P':'S')+i,188-pI*(i+1)+.6,A,s*1.55])}
T.push(['dining fwd',186,A,-6.6],['prom port fwd',186.5,A,-9.85],['prom port aft',175,A,-10],['prom stbd fwd',186.5,A,9.85],['prom stbd aft',175,A,10],['lounge',180.2,A,7],['piano',181,A,6.5],['reading',185.7,A,8.8],['reading desk',185.8,A,6.8]);
T.push(['officers mess',186.6,B,-1.2],['kitchen',183.5,B,-3.2],['crew mess',179.2,B,-1.5],['shower',177.2,B,-2.6],['shower tray',177.3,B,-1.3],['port wc',176,B,-1.5],['lav1',175.9,B,1.3],['lav2',177,B,1.3],['lav3',178,B,1.3],['lav4',179.1,B,1.3],['wash1',176.3,B,2.6],['purser',181.3,B,1],['airlock',181,B,2.9],['bar',181.8,B,3.2],['behind bar',182.6,B,4.3],['smoking',185.5,B,2.6],['b port corr',177,B,-4.1],['b stbd corr',177,B,4]);
const K=(n,x,z)=>T.push([n,x,ky(x),z]);for(const x of [66,68.8,159,161.8,164.6,167.4])for(const s of [-1,1])K('bunk '+x+' '+s,x+1.3,s*1.6);for(const [x,s] of [[209.5,1],[212.4,1],[209.5,-1],[212.4,-1],[215.3,1]])K('officers '+x+' '+s,x+1.3,s*1.6);
K('commander',217,-1.6);K('radio',200.6,1.6);K('post',200.5,-1.6);K('electrical',148.3,-1.1);K('airlock el',145.4,-1.1);K('workshop',153.5,-1.6);K('car hold',145.2,1);K('hold P',142,-1);K('hold S',142,1);K('hold2',205.4,1);K('hold2P',205.4,-1);K('bow',228,0);K('tail keel',35.5,0);
T.push(['axial aft',22,21.98,0],['axial fwd',231,21.98,0],['tail station',38,4.35,.4],['gondola control',207.4,2.85,.4],['gondola shaft',204.6,2.85,.4],['nav',203,2.85,.75],['nav aft',201.4,2.85,.4]);
for(const [x,y,z,n] of [[140,-10.97,20.6,'fwd'],[92,-16.5,15,'aft']]){}
h.P.pods&&h.PLACES;const pods=window.__pods;pods.forEach((p,i)=>T.push(['engine car '+p.x+(p.s>0?' S':' P'),p.x+1.5,p.y-1+Y0,p.z]));
const bad=T.filter(t=>!near(t[1],t[2],t[3])).map(t=>[t[0],t[1],+(+t[2]).toFixed(2),t[3]]);
return {cells:seen.size,rooms:T.length,bad,links:h.links.length*2,usedLinks:used.size,floorY:h.PLACES.filter(p=>p.w).map(p=>{h.jump(h.PLACES.indexOf(p));return h.hits(h.me.p.x,h.me.p.z,h.me.p.y)||Number.isNaN(h.floorAt(h.me.p.x,h.me.p.z,h.me.p.y))?p.id:0}).filter(Boolean)}})()'''
with sync_playwright() as p:
    b,pg=open_page(p); r=pg.evaluate(JS); bad=r.pop('bad'); print(r); [print(x) for x in bad]; b.close()
