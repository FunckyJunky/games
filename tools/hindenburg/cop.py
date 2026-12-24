# cop.py: signs that lie in the very plane of a wall (they flicker or are half swallowed): python3 cop.py
# from cut.py, which finds pictures, signs, maps and plates that a wall, frame or another thing cuts into: python3 cut.py [min%]
import sys,json; sys.path.insert(0,'/home/claude/test')
from shot import *
JS=r'''async(MIN)=>{const h=__h,T=h.THREE,V=T.Vector3,R=h.renderer,sc=h.scene,N=96,rt=new T.WebGLRenderTarget(N,N),mat=new T.MeshDepthMaterial({depthPacking:T.RGBADepthPacking,side:T.DoubleSide,blending:T.NoBlending}),px=new Uint8Array(N*N*4),cam=new T.OrthographicCamera(),out=[];
h.setMode('walk');h.P.decks.F.visible=h.P.props.visible=true;h.P.hall.HB.visible=false;const hid=[];sc.traverse(o=>{if(o.isMesh&&(o.material?.transparent||o.name=='plates')||o.isSprite||o.isInstancedMesh)hid.push(o)});for(const o of hid)o.visible=false;
const L=h.PICS.map(p=>({m:p.b.par?p.b.par.matrixWorld.clone().multiply(p.m):p.m,w:p.w,h:p.h,mat:p.mat,n:p.b.name,par:p.b.par}));
const PL=await(await fetch('js/labels.json')).json();for(const l of PL)L.push({m:new T.Matrix4().makeBasis(new V(...l.x),new V(...l.y),new V(...l.z)).setPosition(...l.p.map((v,i)=>v+l.z[i]*((l.d||.002)/2+.0006))),w:l.w,h:l.h,mat:'plate '+l.t,n:''});
const own=new Set(L.map(p=>h.M[p.mat]).filter(Boolean));sc.traverse(o=>{if(o.isMesh&&own.has(o.material)&&o.visible){o.visible=false;hid.push(o)}});
const shot=(c,x,y,n,w,hh,near)=>{cam.left=-w/2;cam.right=w/2;cam.top=hh/2;cam.bottom=-hh/2;cam.near=.0005;cam.far=near*3+.1;cam.position.copy(c).addScaledVector(n,near);cam.quaternion.setFromRotationMatrix(new T.Matrix4().makeBasis(x,y,n));cam.updateMatrixWorld(true);cam.updateProjectionMatrix();sc.overrideMaterial=mat;const bg=sc.background;sc.background=null;R.setRenderTarget(rt);R.setClearColor(0xffffff,1);R.clear();R.render(sc,cam);R.readRenderTargetPixels(rt,0,0,N,N,px);R.setRenderTarget(null);sc.overrideMaterial=null;sc.background=bg;return i=>{const r=px[i*4]/255,q=px[i*4+1]/255;return r>=.996?9:(r+q/256)*(cam.far-cam.near)+cam.near}};
for(const p of L){let g=p.par,vis=1;while(g){if(!g.visible)vis=0;g=g.parent}if(/36/.test(p.n)&&h.S.warm||p.n=='warm'&&!h.S.warm)vis=0;if(!vis)continue;const DEEP=MIN<0;if(DEEP&&p.w<.12)continue;
 const c=new V().setFromMatrixPosition(p.m),e=p.m.elements,x=new V(e[0],e[1],e[2]).normalize(),y=new V(e[4],e[5],e[6]).normalize(),n=new V(e[8],e[9],e[10]).normalize(),near=.03;
 cam.left=-p.w/2*.97;cam.right=p.w/2*.97;cam.top=p.h/2*.97;cam.bottom=-p.h/2*.97;cam.near=.0005;cam.far=near+.03;cam.position.copy(c).addScaledVector(n,near);cam.quaternion.setFromRotationMatrix(new T.Matrix4().makeBasis(x,y,n));cam.updateMatrixWorld(true);cam.updateProjectionMatrix();
 sc.overrideMaterial=mat;const bg=sc.background;sc.background=null;R.setRenderTarget(rt);R.setClearColor(0xffffff,1);R.clear();R.render(sc,cam);R.readRenderTargetPixels(rt,0,0,N,N,px);R.setRenderTarget(null);sc.overrideMaterial=null;sc.background=bg;
 let front=0,cov=0,all=0,edge=[0,0,0,0];for(let i=0;i<N*N;i++){const r=px[i*4]/255,q=px[i*4+1]/255,d=r>=.996?9:(r+q/256)*(cam.far-cam.near)+cam.near;all++;if(d<near-.00025)front++;if(d<near+.00025&&d>near-.00025){cov++;const a=i%N,b=i/N|0;if(a<2)edge[0]++;if(a>N-3)edge[1]++;if(b<2)edge[2]++;if(b>N-3)edge[3]++}}
 if(DEEP){const cv=(a,b)=>{const i=b*N+a,r=px[i*4]/255,q=px[i*4+1]/255;return (r>=.996?9:(r+q/256)*(cam.far-cam.near)+cam.near)<near-.004};let c0=[],r0=[];for(let a=0;a<N;a++){let f=1,g=1;for(let b=0;b<N;b++){if(!cv(a,b))f=0;if(!cv(b,a))g=0}if(f)c0.push(a);if(g)r0.push(a)}if(c0.length||r0.length)out.push([cov/all*100|0,p.n,p.mat,c.toArray().map(v=>+v.toFixed(2)),n.toArray().map(v=>+v.toFixed(1)),[p.w,p.h],'cols '+c0[0]+'-'+c0.at(-1)+' rows '+r0[0]+'-'+r0.at(-1)]);continue}const k=cov/all*100;if(k>MIN&&front/all<.9)out.push([+k.toFixed(0),p.n,p.mat,c.toArray().map(v=>+v.toFixed(2)),n.toArray().map(v=>+v.toFixed(1)),[p.w,p.h],+(front/all*100).toFixed(0)])}
for(const o of hid)o.visible=true;out.sort((a,b)=>b[0]-a[0]);return [L.length,out]}'''
with sync_playwright() as p:
    b,pg=open_page(p,400,300); pg.set_default_timeout(900000)
    for w in ('true','false'):
        pg.evaluate(f"__h.setStyle({w})"); n,o=pg.evaluate(JS,float(sys.argv[1]) if len(sys.argv)>1 else 5); print('warm look' if w=='true' else '1936 look',n,'flat things,',len(o),'in the plane of something'); [print(' ',*x) for x in o]
    b.close()
