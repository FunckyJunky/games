# samp.py phase seconds every(s) out.jsonl : every man's bones over time
import sys,json,time; sys.path.insert(0,'/home/claude/six')
from b import *
JS="""([n,ev])=>{const h=__h,v=h.voy,C=v.crew;C.all=1;C.far=1e9;v.speed=1;const o=[];for(let i=0;i<n;i++){h.tick(.05);if((window.__k=(window.__k||0)+1)%ev)continue;for(const a of C.list){if(a.hide||a.you)continue;const b=[];for(const q of a.f.bones.slice(0,21)){const e=q.matrixWorld.elements;b.push(+e[12].toFixed(3),+e[13].toFixed(3),+e[14].toFixed(3))}
const hn=[9,13].map(k=>{const e=a.f.bones[k].matrixWorld.elements;return [-e[4],-e[5],-e[6]].map(x=>+x.toFixed(2))});const ft=[17,20].map(k=>{const e=a.f.bones[k].matrixWorld.elements;return [e[8],e[9],e[10]].map(x=>+x.toFixed(2))});
const fd=[17,20].map(k=>{const e=a.f.bones[k].matrixWorld.elements;return [-e[4],-e[5],-e[6]].map(x=>+x.toFixed(2))});o.push({fd,i:a.id,ph:v.phase,t:+v.t.toFixed(1),el:+(v.el||0).toFixed(1),w:a.way,op:a.op?.k||'',sp:a.op?.id||a.doing?.[0]||'',k:a.down?(a.down.lie?'lie':'seat:'+a.seatKey):a.climb?'climb':a.rail?'rail':'',v:+(a.v||0).toFixed(2),p:[a.p.x,a.p.y,a.p.z].map(x=>+x.toFixed(3)),y:+a.yaw.toFixed(2),tn:+(a.turn||0).toFixed(2),h:a.look.h,tk:a.talk?1:0,hd:a.hands?1:0,ho:a.hold,ev:a.eve?.k||a.eve?.n||(a.eve?1:0),tm:a.team?.n||0,b,hn,ft,gl:a.gl?1:0})}}return [o,v.phase]}"""
if __name__=='__main__':
  ph,sec,ev=int(sys.argv[1]),float(sys.argv[2]),float(sys.argv[3])
  with sync_playwright() as p:
    b,pg=boot(p,200,120); voy(pg,ph,1); pg.evaluate("__h.SET.clock=%s;__h.SET.small=0;__h.SET.crewFar=1e9;__h.voy.crew.seen=()=>true"%(sys.argv[5] if len(sys.argv)>5 else 180))
    if len(sys.argv)>6: pg.evaluate("e=>{}",0); at(pg,ph,float(sys.argv[6]),'land' if ph<9 else 'sea',sec=1)
    f=open(sys.argv[4],'w'); n=int(sec/.05); t0=time.time(); m=0
    while n>0:
        o,q=pg.evaluate(JS,[min(40,n),max(1,round(ev/.05))]); n-=40; m+=len(o)
        for x in o: f.write(json.dumps(x,ensure_ascii=False)+'\n')
        pg.wait_for_timeout(1)
    print(ph,'samples',m,'phase',q,'sec',round(time.time()-t0)); b.close()
