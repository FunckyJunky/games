# Bakes the light that bounces round the rooms -> js/gi.bin (warm look), js/gi36.bin (1936). Run after moving walls, furniture or lamps. About 5 minutes.
import sys,json,base64,struct,subprocess,os,gzip; sys.path.insert(0,'/home/claude/test')
from shot import *
import numpy as np
H='/home/claude/games/tools/hindenburg'
JS=r'''(warm)=>{const h=__h,T=h.THREE;h.setStyle(warm);h.setMode('walk');h.P.decks.F.visible=h.P.props.visible=true;h.tick(.05);h.scene.updateMatrixWorld(true);
const R=[[169.5,191.5,2.5,11.5,-14,14],[197.5,211.5,1,7.4,-3.2,3.2]],mats=[],ids=new Map(),tri=[];const c8=document.createElement('canvas');c8.width=c8.height=16;const g=c8.getContext('2d',{willReadFrequently:true}),lin=v=>{v/=255;return v<=.04045?v/12.92:((v+.055)/1.055)**2.4},mean=new Map();
const avg=t=>{if(mean.has(t))return mean.get(t);let r=[.5,.5,.5,1];try{g.clearRect(0,0,16,16);g.drawImage(t.image,0,0,16,16);const d=g.getImageData(0,0,16,16).data;let s=[0,0,0,0];for(let i=0;i<d.length;i+=4){for(let k=0;k<3;k++)s[k]+=lin(d[i+k]);s[3]+=d[i+3]/255}r=s.map(v=>v/256)}catch(e){}mean.set(t,r);return r};
const mid=m=>{if(ids.has(m))return ids.get(m);const c=m.color||{r:.6,g:.6,b:.6},a=m.map&&m.map.image?avg(m.map):[1,1,1,1];const big=/^(folk|art|shipmap)$/.test(m.name)||m.map===h.M.atlas.map;const k=big?[.42,.38,.31,1]:a;const met=m.metalness||0,f=1-met*.35;const p=[c.r,c.g,c.b].map((v,i)=>Math.min(.88,v*k[i]*f));const i=mats.length;mats.push([...p,m.alphaTest>0?1-a[3]:0,m.name||'']);ids.set(m,i);return i};
const v=[0,1,2].map(()=>new T.Vector3());h.scene.traverse(o=>{if(!o.isMesh||o.isInstancedMesh||!o.geometry?.attributes?.position)return;for(let p=o;p;p=p.parent)if(!p.visible)return;const m=o.material;if(!m||m.transparent||/lamp$|shade$/.test(o.name)||m===h.M.lamp||m===h.M.shade)return;let P=o;for(;P;P=P.parent)if(P===h.P.hall.HB||P===h.P.hall)return;
 const p=o.geometry.attributes.position,I=o.geometry.index,n=I?I.count:p.count;let id=-1;for(let i=0;i<n;i+=3){for(let q=0;q<3;q++)v[q].fromBufferAttribute(p,I?I.getX(i+q):i+q).applyMatrix4(o.matrixWorld);const x0=Math.min(v[0].x,v[1].x,v[2].x),x1=Math.max(v[0].x,v[1].x,v[2].x),y0=Math.min(v[0].y,v[1].y,v[2].y),y1=Math.max(v[0].y,v[1].y,v[2].y),z0=Math.min(v[0].z,v[1].z,v[2].z),z1=Math.max(v[0].z,v[1].z,v[2].z);if(y1<.6)continue;if(!R.some(b=>x1>b[0]&&x0<b[1]&&y1>b[2]&&y0<b[3]&&z1>b[4]&&z0<b[5]))continue;if(id<0)id=mid(m);tri.push(v[0].x,v[0].y,v[0].z,v[1].x,v[1].y,v[1].z,v[2].x,v[2].y,v[2].z,id)}});
const lamps=h.lamps.filter(l=>['cabin','ceil','dial','chart'].includes(l.k)).map(l=>[l.p.x,l.p.y,l.p.z,l.c.r*l.i,l.c.g*l.i,l.c.b*l.i,l.d]);const f=new Uint8Array(new Float32Array(tri).buffer);let s='';for(let i=0;i<f.length;i+=32768)s+=String.fromCharCode.apply(null,f.subarray(i,i+32768));return{mats,lamps,n:tri.length/10,b:btoa(s)}}'''
# x0,y0,z0, nx,ny,nz, dx,dy,dz
BOX=[[173.0,4.45,-12.0,51,20,81,.3,.25,.3],[199.6,2.95,-1.9,51,13,20,.2,.2,.2]]
rays=int(sys.argv[1]) if len(sys.argv)>1 else 256
with sync_playwright() as p:
    b,pg=open_page(p,400,300); pg.set_default_timeout(900000); S=[pg.evaluate(JS,w) for w in (True,False)]; b.close()
for s,out in zip(S,('gi','gi36')):
    print(out,s['n'],'triangles',len(s['mats']),'materials',len(s['lamps']),'lamps')
    with open('/home/claude/test/scene.bin','wb') as f:
        f.write(struct.pack('4i',s['n'],len(s['mats']),len(s['lamps']),len(BOX)))
        for m in s['mats']: f.write(struct.pack('4f',*m[:4]))
        for l in s['lamps']: f.write(struct.pack('7f',*l))
        for q in BOX: f.write(struct.pack('9f',*q))
        f.write(base64.b64decode(s['b']))
    subprocess.run(['/home/claude/test/gi','/home/claude/test/scene.bin','/home/claude/test/gi.raw',str(rays)],check=True)
    raw=np.fromfile('/home/claude/test/gi.raw',dtype=np.float32); W,Hh,D=102,20,202; T=np.zeros((D,Hh,W,4),np.uint8); o=0
    for bi,q in enumerate(BOX):
        nx,ny,nz=q[3:6]; n=nx*ny*nz; a=raw[o:o+n*14].reshape(nz,ny,nx,14).copy(); o+=n*14; ok=a[...,13]>0
        for _ in range(6): # points inside furniture take the light of the free ones beside them
            if ok.all(): break
            s_=np.zeros_like(a[...,:13]); c=np.zeros(ok.shape)
            for ax in range(3):
                for d in(1,-1):
                    r=np.roll(a[...,:13]*ok[...,None],d,ax); k=np.roll(ok,d,ax).astype(float); idx=[slice(None)]*3; idx[ax]=0 if d==1 else -1; r[tuple(idx)]=0; k[tuple(idx)]=0; s_+=r; c+=k
            f=(~ok)&(c>0); a[f,:13]=s_[f]/c[f][:,None]; ok=ok|f
        for j in range(2):
            A=a[...,j*6:j*6+3]; d=a[...,j*6+3:j*6+6]; L=A.mean(-1,keepdims=True)+1e-6
            c1=np.concatenate([np.sqrt(np.clip(A/4,0,1)),(a[...,12:13] if j==0 else np.ones_like(L))],-1); c2=np.concatenate([np.clip(d/L*.5+.5,0,1),np.ones_like(L)],-1)
            z0=(162 if bi else 0)
            T[z0+j*nz:z0+j*nz+nz,:ny,0:nx]=np.round(c1*255); T[z0+j*nz:z0+j*nz+nz,:ny,nx:2*nx]=np.round(c2*255)
        print(' box',bi,'lamp light mean',a[...,:3].mean((0,1,2)).round(3),'window',a[...,6:9].mean((0,1,2)).round(3),'visible',a[...,12].mean().round(2))
    raw_=T.transpose(3,0,1,2).tobytes(); open(ROOT+f'/hindenburg/js/{out}.bin','wb').write(gzip.compress(raw_,9)); print(out,'KB',os.path.getsize(ROOT+f'/hindenburg/js/{out}.bin')//1024)
