# the whole voyage by itself, cruise at 180x: errors, order of parts, time in each, who is stuck, everybody aboard
from vy import *
import time
if __name__=='__main__':
  with sync_playwright() as p:
    b,pg=start(p,480,270); pg.evaluate("__h.SET.clock=180;__h.SET.small=0"); t0=time.time(); last=None; k=0; seen={}; n=0
    while time.time()-t0<890:
        r=pg.evaluate("""()=>{const h=__h,v=h.voy;for(let i=0;i<60;i++)h.tick(.05);const L=v.crew.list;return [v.phase,v.t|0,+(v.el||0).toFixed(2),v.scene||v.shotN,v.wx,v.pose.y|0,L.filter(a=>[a.p.x,a.p.y,a.p.z].some(q=>!isFinite(q))).length,L.filter(a=>a.op&&a.op.k=='go'&&a.op.t>150).map(a=>a.id+' '+a.p.toArray().map(q=>q.toFixed(1))+' '+a.way+(a.q?'Q':'')+(a.climb?'^s'+a.climb.s:'')+(a.retreat?'R':'')+' >'+(a.path?.[a.i+1]?.p.toArray().map(q=>q.toFixed(1))||'-')+' to '+a.op.to.toArray().map(q=>q.toFixed(1))+' h '+(a.held?.id||'')).join(' ; ')+(L.some(a=>a.op&&a.op.k=='go'&&a.op.t>150)?' LAD '+JSON.stringify(v.crew.ladder.map(l=>[l.dir,l.q.map(b=>b.id+(b.climb?b.climb.s:'x')),l.want])):''),!document.querySelector('#vfin').hidden]}"""); pg.wait_for_timeout(2); n+=1
        s=r[3]; 
        if r[0]!=last: print('part',r[0],'at',r[1],'s  hour',r[2],'height',r[5],flush=True); last=r[0]
        if r[0] in (8,9): seen[s]=seen.get(s,0)+1
        if r[6]: print('NaN',r); break
        if r[7] and n%20==0: print('  long walk',r[7],r[:3],flush=True)
        if n%40==0: pg.evaluate("__h.draw()")
        if r[8]: print('END card at',r[1],'s, hour',r[2]); break
    print('scenes',len(seen),list(seen)[:80]); b.close()
