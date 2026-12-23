# does anybody walk through a wall? each step of each person against the triangles, at .95 and 1.35 m
from wallc import PRE
from vy import *
import sys
JS="""secs=>{const h=__h,v=h.voy,C=v.crew,o={};const V=(x,y,z)=>new h.THREE.Vector3(x,y,z);let n=0;for(let i=0;i<secs*20;i++){h.tick(.05);for(const a of C.list){const p=V(a.p.x+(a.ox||0),a.p.y,a.p.z+(a.oz||0)),q=a._q;if(q&&!a.hide&&!a.climb&&p.y>2.5&&!a.down){const d=Math.hypot(p.x-q.x,p.z-q.z);if(d>.12){a._q=null;if(d<9&&Math.abs(p.y-q.y)<1.5){const m=__hitTri(V(q.x,q.y+1.35,q.z),V(p.x,p.y+1.35,p.z));if(m){const k='JUMP '+(d.toFixed(1))+' '+m+' '+a.way;(o[k]||=[0,'',''])[0]++;o[k][1]=q.toArray().map(e=>e.toFixed(2))+' > '+p.toArray().map(e=>e.toFixed(2));o[k][2]=a.id}}}else if(d<.004)continue;else{n++;for(const y of [.95,1.35]){const m=__hitTri(V(q.x,q.y+y,q.z),V(p.x,p.y+y,p.z));if(m){const pp=p.x.toFixed(0)+','+p.y.toFixed(0)+','+p.z.toFixed(0);const k=pp+' '+m;const e=o[k]||=[0,'',''];e[0]++;e[1]=p.toArray().map(e=>e.toFixed(2)).join();e[2]=a.id+' '+a.way+(a.path?' path':'')+((Math.abs(a.ox||0)+Math.abs(a.oz||0))>.05?' aside':'')+(a.ghost?' ghost':'')+' '+(a.doing||[]).join(':')}}}}a._q=p}}return [n,o]}"""
if __name__=='__main__':
  with sync_playwright() as p:
    b,pg=start(p,300,200); print('triangles',pg.evaluate(PRE)); A=sys.argv[1:]
    for ph,secs in zip(A[::2],A[1::2]):
        pg.evaluate(f"__h.voy.jump({ph})"); pg.wait_for_timeout(250); T={}; n=0
        for k in range(0,int(secs),10):
            N,R=pg.evaluate(JS,10); n+=N
            for q,e in R.items(): t=T.setdefault(q,[0,'','']); t[0]+=e[0]; t[1:]=e[1:]
            pg.wait_for_timeout(3)
        print('phase',ph,'steps',n,'through something',sum(t[0] for t in T.values()))
        for q,t in sorted(T.items(),key=lambda q:-q[1][0])[:40]: print('  ',q,t,flush=True)
    b.close()
