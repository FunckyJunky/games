# who trembles while standing? frame-to-frame changes that turn round at once: place, body turn, and every bone
from vy import *
import sys
JS="""secs=>{const h=__h,v=h.voy,C=v.crew,o={};C.all=1;const T=h.THREE;let n=0;const BN=Object.entries(v.B||{}).filter(([k])=>/hips|chest|head|hL|hR|nL|nR/.test(k));for(let i=0;i<secs*60;i++){h.tick(1/60);for(const a of C.list){if(a.hide||a.climb||a.v>.1||a.op?.k=='go'&&a.path&&!a.q){a._j=null;continue}n++;const g=a.f.g;g.updateMatrixWorld();const now={};for(const [k,b] of BN){now[k]=new T.Vector3().setFromMatrixPosition(a.f.bones[b].matrixWorld)}now.yaw=new T.Vector3(a.yaw*.3,0,0);now.eye=new T.Vector3(0,0,.14).applyQuaternion(a.f.bones[v.B.head].getWorldQuaternion(new T.Quaternion()));const j=a._j;a._j={l:now,d:{}};if(j)for(const k in now){const d=now[k].clone().sub(j.l[k]);a._j.d[k]=d;const e=j.d[k];if(e&&d.length()>.0012&&e.length()>.0012&&d.dot(e)<-.3*d.length()*e.length()){const key=k+' '+a.way+(a.down?'*':'')+' '+(a.doing||[])[0]+(a.gaze?' gaze':'')+(a.talk?' talk':'')+(a.nearG<.03?' near':'');const q=o[key]||=[0,0,''];q[0]++;q[1]=Math.max(q[1],+(d.length()*1000).toFixed(1));q[2]=a.id+' '+(a.nearO?.id||'')+' '+(a.nearG||0).toFixed(3)}}}}return [n,o]}"""
if __name__=='__main__':
  with sync_playwright() as p:
    b,pg=start(p,300,200); pg.evaluate("async()=>{__h.voy.B=(await import('./js/folk.js')).B;__h.SET.crewFar=1e9}"); A=sys.argv[1:]
    for ph,secs in zip(A[::2],A[1::2]):
        pg.evaluate(f"__h.voy.jump({ph})"); pg.wait_for_timeout(250); T={}; n=0
        for k in range(0,int(secs),5):
            N,R=pg.evaluate(JS,5); n+=N
            for q,e in R.items(): t=T.setdefault(q,[0,0,'']); t[0]+=e[0]; t[1]=max(t[1],e[1]); t[2]=e[2]
            pg.wait_for_timeout(3)
        print('phase',ph,'standing frames',n,'trembles',sum(t[0] for t in T.values()))
        for q,t in sorted(T.items(),key=lambda q:-q[1][0])[:26]: print('  ',q,t,flush=True)
    b.close()
