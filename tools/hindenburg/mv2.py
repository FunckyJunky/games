# how people get on with one another: phase seconds; asks, asides, detours, given up, longest walks
from vy import *
import sys
JS="""async n=>{const h=__h,v=h.voy,C=v.crew,L=C.list;C.space.log=C.space.log||{};for(let i=0;i<n;i++){for(let k=0;k<4;k++)h.tick(.05);if(i%4==0)await new Promise(r=>setTimeout(r,0));for(const a of L){if(a.op?.k=='go'){a._g=a._o==a.op?(a._g||0)+.2:0;a._o=a.op;if(a._g>(window.__m[a.id]?.[0]||0)&&a._g>45)window.__m[a.id]=[+a._g.toFixed(0),a.p.toArray().map(q=>q.toFixed(0)).join(),a.op.to.toArray().map(q=>q.toFixed(0)).join(),a.held?.id||'',a.q?'Q':'']}window.__w=(window.__w||0)+(a.op?.k=='go'?1:0);window.__h2=(window.__h2||0)+(a.op?.k=='go'&&a.v<.1?1:0)}}return 0}"""
if __name__=='__main__':
  A=sys.argv[1:]
  with sync_playwright() as p:
    b,pg=start(p,300,200); pg.on('pageerror',lambda e:print('ERR',e.stack[:500]))
    for ph,s in zip(A[::2],A[1::2]):
        pg.evaluate(f"window.__m={{}};window.__w=window.__h2=0;__h.voy.crew.space.n={{back:0,ghost:0,over:0}};__h.voy.crew.space.jl={{}};__h.voy.crew.space.ll=[];__h.voy.jump({ph})"); pg.wait_for_timeout(300)
        for i in range(int(s)//30): pg.evaluate(JS,150)
        print('phase',ph,s,'s',pg.evaluate("JSON.stringify([__h.voy.crew.space.n,'standing while on the way',+(__h2/__w).toFixed(3)])")); print('  long:',pg.evaluate("JSON.stringify(Object.entries(__m).sort((a,b)=>b[1][0]-a[1][0]).slice(0,10))")); print('  jams:',pg.evaluate("JSON.stringify(Object.entries(__h.voy.crew.space.jl||{}).sort((a,b)=>b[1]-a[1]).slice(0,14))")); print('  left:',pg.evaluate("JSON.stringify((__h.voy.crew.space.ll||[]).slice(0,14))"),flush=True)
    b.close()
