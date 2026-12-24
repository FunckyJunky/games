# the ladders: how long does each climb take, who stands stuck near one, who is inside somebody else there, and is the hatch open when a man is in it
from vy import *
import sys,json
JS="""secs=>{const h=__h,v=h.voy,C=v.crew,o=window.__o||=({});const add=(k,e,n=1)=>{const q=o[k]||=[0,''];q[0]+=n;q[1]=e};const LK=h.links.map((l,i)=>({i,x:(l.l||[l.a[0],l.a[2]])[0],z:(l.l||[l.a[0],l.a[2]])[1],y0:Math.min(l.a[1],l.b[1])+22.9,y1:Math.max(l.a[1],l.b[1])+22.9}));for(let i=0;i<secs*20;i++){h.tick(.05);const L=C.list.filter(a=>!a.hide&&!a.down?.lie);for(const a of L){const l=LK.find(l=>Math.hypot(a.p.x-l.x,a.p.z-l.z)<1.6&&a.p.y>l.y0-.4&&a.p.y<l.y1+.4);if(!l){a._l=null;continue}const go=a.op?.k=='go'||a.climb;
if(go){const q=a._l&&a._l.i==l.i?a._l:a._l={i:l.i,t:0,p:a.p.clone()};if(a.p.distanceTo(q.p)>.35){q.t=0;q.p.copy(a.p)}else{q.t+=.05;if(q.t>6){add('stands ladder '+l.i,a.id+' '+a.way+' q'+(a.q||0)+(a.climb?' climb s'+a.climb.s:'')+' by '+(a.held?.id||'')+' '+a.p.toArray().map(e=>e.toFixed(1)),.05)}if(q.t>(q.m||20)){q.m=q.t+15;add('LONG '+q.t.toFixed(0)+' ladder '+l.i+' '+a.id,a.way+' q'+(a.q||0)+(a.climb?' climb s'+a.climb.s:'')+' held '+(a.held?.id||'')+' at '+a.p.toArray().map(e=>e.toFixed(1)))}}}else a._l=null;
if(a.climb&&a.climb.s==1){add('climbing ladder '+l.i,'',.05);if(l.i==1){const k=h.luiks.find(q=>q.id==2);if(k&&a.p.y<l.y1&&a.p.y+1.75>l.y1&&k.t<.9)add('HATCH shut',a.id+' t'+k.t.toFixed(2)+' y'+a.p.y.toFixed(2),.05)}}
for(const b of L)if(b.n>a.n&&Math.hypot(b.p.x+(b.ox||0)-a.p.x-(a.ox||0),b.p.z+(b.oz||0)-a.p.z-(a.oz||0))<.27&&Math.abs(b.p.y-a.p.y)<1.65&&!(a.down&&b.down))add('INSIDE ladder '+l.i,a.id+(a.climb?'^'+a.climb.s:'')+' '+b.id+(b.climb?'^'+b.climb.s:'')+' '+a.p.toArray().map(e=>e.toFixed(1))+' / '+b.p.toArray().map(e=>e.toFixed(1)),.05)}}return o}"""
if __name__=='__main__':
  with sync_playwright() as p:
    b,pg=start(p,300,200); A=sys.argv[1:]; seen=1
    for ph,secs in zip(A[::2],A[1::2]):
        pg.evaluate(f"__h.voy.jump({ph})"); pg.wait_for_timeout(250); pg.evaluate("()=>{window.__o={};__h.voy.crew.space.n={}}")
        if ph in('8','9'): pg.evaluate("()=>{const v=__h.voy;v.crew.seen=()=>true}")
        for k in range(0,int(secs),10): R=pg.evaluate(JS,10); pg.wait_for_timeout(2)
        print('phase',ph,pg.evaluate("JSON.stringify(__h.voy.crew.space.n)"))
        for q,t in sorted(R.items()): print('  ',q,round(t[0],1),t[1],flush=True)
    b.close()
