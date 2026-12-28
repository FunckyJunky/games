# finds for every place of work the spot from which body, limbs and hands go through nothing -> js/stand.js
import sys,json,collections; sys.path.insert(0,'/home/claude/six')
from b import *
import run
JS="""async()=>{const h=__h,v=h.voy,C=v.crew,B=v.B,T=h.THREE,a=v.by.Hein,V=(x=0,y=0,z=0)=>new T.Vector3(x,y,z);const D=await import('./js/duties.js'),R=await import('./js/routine.js'),K=await import('./js/chief.js'),CR=await import('./js/crew.js');C.all=1;
 const W={},add=(s,w)=>(W[s]||=new Set).add(w);for(const o of[D.JOBS,D.CHECK,D.STATION])for(const k in o)for(const e of o[k].split(' ')){const[s,w]=e.split(':');add(s,w)}for(const w of R.WORK)for(const s of w.s.flat()){const[p,q]=s.split(' ')[1].split(':');add(p,q)}for(const c of K.CASES)for(const l of c.s){const m=/^[!&]@\\w+ ([^:]+):(\\w+)/.exec(l);if(m)add(m[1],m[2])}for(const s in CR.spots()){if(/^(win|wc|wash|bridge|gear)/.test(s))add(s,'look');add(s,'stand')}
 window.IDS=Object.keys(W).filter(s=>CR.spots()[s]&&!CR.spots()[s].seat);C.stop(a);a.down=null;a.climb=null;a.talk=null;a.gaze=null;a.turn=0;a.ox=a.oz=0;a.gdL=a.gdR=0;a.v=0;a.gl=null;a.tk=0;for(const b of C.list)if(b!=a){b.hide=1}
 const X=()=>{const b=[];for(const q of a.f.bones.slice(0,21)){const e=q.matrixWorld.elements;b.push(+e[12].toFixed(3),+e[13].toFixed(3),+e[14].toFixed(3))}const ax=(k,i,s)=>{const e=a.f.bones[k].matrixWorld.elements;return[s*e[i],s*e[i+1],s*e[i+2]].map(x=>+x.toFixed(2))};return{b,hn:[ax(9,4,-1),ax(13,4,-1)],ft:[ax(17,8,1),ax(20,8,1)],fd:[ax(17,4,-1),ax(20,4,-1)],h:a.look.h}};
 window.SP=(i)=>{const id=IDS[i];if(!id)return null;const S=C.spot(id),b=S.at.clone(),out=[];S.T||=V(...S.t);const cand=[];for(let r=0;r<=9;r++)for(let j=0;j<(r?16:1);j++){const x=b.x+Math.cos(j*.3927+r)*r*.06,z=b.z+Math.sin(j*.3927+r)*r*.06,y=h.floorAt(x,z,b.y+.1);if(Number.isNaN(y)||Math.abs(y-b.y)>.35||r&&C.solid(x,z,y)&&!C.solid(b.x,b.z,b.y))continue;cand.push([x,y,z,r*.06])}
  for(const[x,y,z,r]of cand){const yaw=Math.atan2(S.T.x-x,S.T.z-z);for(const w of W[id])for(const t of(w=='stand'?[1.3]:[1.3,3.4,5.7])){a.p.set(x,y,z);a.yaw=a.tyaw=yaw;a.way=S.low&&w=='wrench'?'low':w;a.t=t;a.hands=/feel|look|bino|chart|phone|sew|stand/.test(w)?null:S.H;a.lookAt=S.L||(w=='look'||w=='bino'?null:S.T);a.d=1;a.wt=0;a.nearG=9;a.nearO=null;a.offT=0;a.D=null;a.f.rL=a.f.rR=0;for(let k=0;k<2;k++){a.snap=true;C.pose(a,.02)}const q=X();q.w=w;q.c=[x,y,z,r];q.miss=a.hands&&a.hands.length?Math.max(...[['handL',10],['handR',14]].map(([n,k])=>{const p=a.f[n];return p?a.f.bones[k].getWorldPosition(V()).distanceTo(p):0})):0;q.lad=C.space.foot(x,z,y)?1:0;out.push(q)}}return{id,out,b:b.toArray(),T:S.T.toArray(),f:S.f||0}};return IDS.length}"""
with sync_playwright() as p:
    b,pg=boot(p,200,120); voy(pg,8,.3); n=pg.evaluate(JS); print(n); R={}; X=[]; K=[]
    for i in range(n):
        o=pg.evaluate("i=>SP(i)",i); K.append(o)
    b.close()
import pickle; pickle.dump(K,open('spots.pkl','wb'))
