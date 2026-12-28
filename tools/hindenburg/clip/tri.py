# all triangles of the ship -> tri.bin (9 floats each) + tri.json (which mesh, which material, from where)
import sys,base64,json; sys.path.insert(0,'/home/claude/six')
from b import *
JS="""()=>{const h=__h,T=h.THREE,out=[],nm=[];h.scene.updateMatrixWorld(true);const B=new T.Box3(new T.Vector3(25,-1,-24),new T.Vector3(238,48,24)),v=new T.Vector3(),M=new T.Matrix4(),bb=new T.Box3();let tot=0;
const vis=o=>{for(let q=o;q;q=q.parent){if(!q.visible)return 0;if(q.name=='slide'&&q!==o)return 2}return 1};
h.scene.traverse(m=>{if(!m.isMesh||m.isSkinnedMesh||!m.geometry?.attributes?.position||m.name=='things'||m.name=='crew')return;const s=vis(m);if(!s)return;const g=m.geometry,P=g.attributes.position,I=g.index,n=I?I.count:P.count;if(!g.boundingBox)g.computeBoundingBox();const N=m.isInstancedMesh?m.count:1;for(let k=0;k<N;k++){M.copy(m.matrixWorld);if(m.isInstancedMesh){const Q=new T.Matrix4();m.getMatrixAt(k,Q);M.multiply(Q)}bb.copy(g.boundingBox).applyMatrix4(M);if(!bb.intersectsBox(B))continue;
 const W=new Float32Array(P.count*3);for(let i=0;i<P.count;i++){v.fromBufferAttribute(P,i).applyMatrix4(M);W[i*3]=v.x;W[i*3+1]=v.y;W[i*3+2]=v.z}
 const gr=Array.isArray(m.material)?g.groups:[{start:0,count:n,materialIndex:0}],ma=Array.isArray(m.material)?m.material:[m.material];for(const q of gr){const e=Math.min(n,q.start+q.count),A=new Float32Array((e-q.start)*3);let c=0;for(let i=q.start;i+2<e;i+=3){const T3=[0,1,2].map(j=>I?I.getX(i+j):i+j);let x0=1e9,x1=-1e9,z0=1e9,z1=-1e9,y0=1e9,y1=-1e9;for(const t of T3){x0=Math.min(x0,W[t*3]);x1=Math.max(x1,W[t*3]);y0=Math.min(y0,W[t*3+1]);y1=Math.max(y1,W[t*3+1]);z0=Math.min(z0,W[t*3+2]);z1=Math.max(z1,W[t*3+2])}if(x1<25||x0>238||z1<-24||z0>24||y1<-1||y0>48)continue;for(const t of T3){A[c++]=W[t*3];A[c++]=W[t*3+1];A[c++]=W[t*3+2]}}
 if(c){out.push(A.slice(0,c));nm.push([m.name||m.parent?.name||'',ma[q.materialIndex]?.name||'',c/9,s,ma[q.materialIndex]?.transparent?1:0]);tot+=c/9}}}});
window.__T=out;return [tot,nm]}"""
with sync_playwright() as p:
    b,pg=boot(p,480,270); voy(pg,8); r=pg.evaluate(JS); print(r[0],len(r[1])); f=open('tri.bin','wb')
    for i in range(len(r[1])):
        f.write(base64.b64decode(pg.evaluate("i=>{const u=new Uint8Array(__T[i].buffer);let s='';for(let k=0;k<u.length;k+=32768)s+=String.fromCharCode(...u.subarray(k,k+32768));return btoa(s)}",i)))
    json.dump(r[1],open('tri.json','w')); b.close()
sys.exit()
import collections; c=collections.Counter()
for q in r[1]: c[(q[0],q[1])]+=q[2]
print(len(c)); print(c.most_common(40))
