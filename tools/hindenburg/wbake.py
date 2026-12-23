# wall.bin: which of the cells of walk.bin are real walls (something of a wall at breast height), so that people may brush past chairs but never go through a wall
from wallc import PRE
from vy import *
import struct,base64
with sync_playwright() as p:
    b,pg=start(p,300,200); pg.evaluate(PRE)
    r=pg.evaluate("""async()=>{const h=__h,c=h.voy.crew,V=(x,y,z)=>new h.THREE.Vector3(x,y,z),o=[],M={},S=new Set(),F=h.floors;const ok=/wall|grey|\\bgm|rib|skin|cvn|panel|linen|silk|alu|white|furniture|decks|ship|hull/i,no=/podskin|move:|seat|shade/;let N=0;for(const f of F){if((f.x1-f.x0)*(f.z1-f.z0)>9000||f.y((f.x0+f.x1)/2,(f.z0+f.z1)/2)<2)continue;for(let a=Math.floor(f.x0/.07);a<=f.x1/.07;a++)for(let k=Math.floor(f.z0/.07);k<=f.z1/.07;k++){const x=a*.07,z=k*.07,y=f.y(x,z);if(!(y>2))continue;const l=Math.round((y-.07)/.4),q=a+','+l+','+k;if(S.has(q))continue;S.add(q);N++;let n=0,m;for(const e of [1.3,1.5]){m=__hitTri(V(x-.036,y+e,z),V(x+.036,y+e,z))||__hitTri(V(x,y+e,z-.036),V(x,y+e,z+.036));if(m&&ok.test(m)&&!no.test(m))n++}if(n==2){o.push(a,l,k);M[m]=(M[m]||0)+1}}}const d={length:N*3};const u=new Uint8Array(new Int16Array(o).buffer);let s='';for(let i=0;i<u.length;i+=8192)s+=String.fromCharCode(...u.subarray(i,i+8192));return [d.length/3,o.length/3,Object.entries(M).sort((a,b)=>b[1]-a[1]).slice(0,30),btoa(s)]}""")
    print(r[:3]); open('/home/claude/games/public/hindenburg/js/wall.bin','wb').write(base64.b64decode(r[3])); b.close()
