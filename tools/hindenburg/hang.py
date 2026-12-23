# Finds the bare walls one can see while walking, and hangs the pictures of js/art.js there -> js/art.json. Run after moving walls, then cut.py to check.
import sys,json; sys.path.insert(0,'/home/claude/test')
from shot import *
JS=r'''async()=>{const h=__h,T=h.THREE,V=T.Vector3,R=h.renderer,sc=h.scene,W=128,H=96,rt=new T.WebGLRenderTarget(W,H),mat=new T.MeshDepthMaterial({depthPacking:T.RGBADepthPacking,side:T.DoubleSide,blending:T.NoBlending}),px=new Uint8Array(W*H*4),cam=new T.OrthographicCamera(),Y0=22.9;
h.setMode('walk');h.P.decks.F.visible=h.P.props.visible=true;h.P.hall.HB.visible=false;if(h.P.art)h.P.art.visible=false;const hid=[];sc.traverse(o=>{const m=o.material;if(o.isMesh&&(m?.transparent&&!/mural|arpke|map|poster/.test(m.name||'')||o.name=='plates')||o.isSprite||o.isInstancedMesh)hid.push(o)});for(const o of hid)o.visible=false;
const LW=h.P.decks.LW,L3=h.P.decks.L36,flat=[];for(const p of h.PICS){const e=(p.b.par?p.b.par.matrixWorld.clone().multiply(p.m):p.m).elements;flat.push([e[12],e[13],e[14],e[8],e[9],e[10],p.w,p.h])}
const vw=2.4,vh=1.8,near=.02,far=4.2,cand=[],seen=new Set();
const regions=[[173,188,6.8,12.5,'A'],[173,188,4.4,7,'B'],[155,172,null,3.2,'K'],[60,155,null,3.2,'K'],[189,222,null,3.2,'K']];
for(const [x0,x1,fy,zm,rg] of regions)for(let x=x0+.3;x<x1;x+=rg=='K'?.8:.5)for(let z=-zm;z<=zm;z+=.45){const y0=fy??h.keelY(x)+Y0,f=h.floorAt(x,z,y0+.1);if(Number.isNaN(f)||Math.abs(f-y0)>.5||h.hits(x,z,f))continue;
 for(let k=0;k<4;k++){const n=[[1,0],[0,1],[-1,0],[0,-1]][k];/* n: from wall to the eye */const N=new V(n[0],0,n[1]),X=new V(n[1],0,-n[0]);X.set(N.z,0,-N.x);cam.left=-vw/2;cam.right=vw/2;cam.top=vh/2;cam.bottom=-vh/2;cam.near=near;cam.far=far;cam.position.set(x,f+1.55,z);cam.quaternion.setFromRotationMatrix(new T.Matrix4().makeBasis(X,new V(0,1,0),N));cam.updateMatrixWorld(true);cam.updateProjectionMatrix();
  const D=[];for(const s of rg=='K'?[1]:[1,0]){LW.visible=!!s;L3.visible=!s;sc.overrideMaterial=mat;const bg=sc.background;sc.background=null;R.setRenderTarget(rt);R.setClearColor(0xffffff,1);R.clear();R.render(sc,cam);R.readRenderTargetPixels(rt,0,0,W,H,px);R.setRenderTarget(null);sc.overrideMaterial=null;sc.background=bg;const d=new Float32Array(W*H);for(let i=0;i<W*H;i++){const r=px[i*4]/255,g=px[i*4+1]/255;d[i]=r>=.996?99:(r+g/256)*(far-near)+near}D.push(d)}
  for(const [w,hh] of [[.9,.72],[.5,.72]])for(let v=-.12;v<=.3;v+=.06)for(let u=-.7;u<=.71;u+=.1){let lo=99,hi=0;for(const d of D){for(let a=0;a<=22;a++)for(let b=0;b<=14;b++){const i=Math.round((u+(a/22-.5)*w+vw/2)/vw*W),j=Math.round((v+(b/14-.5)*hh+vh/2)/vh*H);if(i<0||j<0||i>=W||j>=H){hi=98;continue}const q=d[j*W+i];if(q<lo)lo=q;if(q>hi)hi=q}}if(hi-lo>.011||lo<.55||lo>3.4)continue;const c=new V(x,f+1.55+v,z).addScaledVector(X,u).addScaledVector(N,-lo);let bad=0;for(const p of flat){if(Math.abs(p[3]*N.x+p[5]*N.z)<.7)continue;const q=new V(p[0],p[1],p[2]).sub(c);if(Math.abs(q.dot(N))<.12&&Math.abs(q.dot(X))<(p[6]+w)/2+.05&&Math.abs(q.y)<(p[7]+hh)/2+.02){bad=1;break}}if(bad)continue;cand.push({c,N:N.clone(),X:X.clone(),w,h:hh,rg,s:Math.abs(v-.05)*2+Math.abs(lo-1.5)*.4+(w<.6?.35:0),f})}}}
LW.visible=h.S.warm;L3.visible=!h.S.warm;
// free room to either side of a spot along the same wall, so that a picture hangs in the middle of its bare stretch
const key=c=>[c.rg,Math.round(c.N.x),Math.round(c.N.z),(c.c.dot(c.N)*4).toFixed(0),(c.f).toFixed(1)].join();const by={};for(const c of cand)(by[key(c)]||=[]).push(c);const out=[];
for(const k in by){const l=by[k];for(const c of l){let a=0,b=0;const u=c.c.dot(c.X);for(const q of l){if(Math.abs(q.c.y-c.c.y)>.07)continue;const d=q.c.dot(c.X)-u;if(d>a)a=d;if(d<b)b=d}c.s+=0}
 const us=l.map(c=>c.c.dot(c.X)).sort((a,b)=>a-b);let runs=[[us[0],us[0]]];for(const u of us){const r=runs.at(-1);if(u-r[1]>.32)runs.push([u,u]);else r[1]=u}for(const [a,b] of runs){const n=Math.max(1,Math.round((b-a)/1.7)+(b-a>1.2?1:0));for(let i=0;i<n;i++){const t=n==1?(a+b)/2:a+(b-a)*i/(n-1);let best=null,bs=9;for(const c of l){const s=c.s+Math.abs(c.c.dot(c.X)-t)*2.2;if(s<bs){bs=s;best=c}}if(best&&!out.some(o=>o.N.dot(best.N)>.7&&Math.abs(o.c.clone().sub(best.c).dot(best.N))<.3&&o.c.distanceTo(best.c)<(o.w+best.w)/2+.35))out.push(best)}}}
return [cand.length,out.map(o=>({c:o.c.toArray(),n:[o.N.x,o.N.z],w:o.w,rg:o.rg})),h.artNames()]}'''
import math
import os
if '--again' in sys.argv: spots,arts=json.load(open('/home/claude/test/spots.json')); n=0
else:
  with sync_playwright() as p:
    b,pg=open_page(p,400,300); pg.set_default_timeout(900000); n,spots,arts=pg.evaluate(JS); b.close()
print(n,'places tried,',len(spots),'free spots')
from collections import Counter; print(Counter(s['rg'] for s in spots))
json.dump([spots,arts],open('/home/claude/test/spots.json','w'))
def room(s):
    x,y,z=s['c']
    if s['rg']=='K': return 'K'
    if s['rg']=='B': return 'crewB' if z<-.5 and x>177.9 else 'B'
    if abs(z)<5.3: return 'Acor'
    return 'dining' if z<0 else 'lounge' if x<183.2 else 'write'
WANT={'dining':'a','lounge':'ar','write':'ra','Acor':'pr','B':'ps a','crewB':'tr','K':'tp'}
used=Counter(); out=[]
order=sorted(range(len(spots)),key=lambda i:(['Acor','lounge','write','dining','B','crewB','K'].index(room(spots[i])),spots[i]['c'][0]))
last={}
for i in order:
    s=spots[i]; r=room(s); x,y,z=s['c']
    if r in('K','crewB') and any(math.dist(o['p'],[x,y-22.9,z])<(4.2 if r=='K' else 1.6) for o in out): continue
    best=None; bs=1e9
    for a in arts:
        land=a['w']>=a['h']; k=a['k']; sc=used[a['id']]*5
        if (s['w']>.6)!=land and not land: sc+=1.2
        if s['w']<.6 and a['w']>a['h']: sc+=1.5
        sc+=0 if k in WANT[r] else 4
        for o in out:
            if o['id']==a['id'] and math.dist(o['p'],[x,y-22.9,z])<9: sc+=30
        if sc<bs: bs=sc; best=a
    if bs>=(14 if r!='K' else 40): continue
    used[best['id']]+=1; ar=best['w']/best['h']; mw,mh=s['w']-.1,.72-.1; w=min(mw,mh*ar,.78 if ar>1 else .5); nx,nz=s['n']
    out.append(dict(id=best['id'],p=[round(x+nx*.012,3),round(y-22.9,3),round(z+nz*.012,3)],a=round(math.atan2(nx,nz),4),w=round(w,3),f='alu' if r in('K','crewB') else 'wood'))
json.dump(out,open(ROOT+'/hindenburg/js/art.json','w'),separators=(',',':'))
print(len(out),'pictures hung;',Counter(room(dict(rg='K' if False else None,c=o['p'])) if False else o['id'] for o in out))
for o in out: print(o['id'],o['p'],o['w'],o['a'])
