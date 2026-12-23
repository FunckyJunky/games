# uses every control once in FPV style and checks that the ship changes, a needle moves, and nothing breaks
from shot import *
import subprocess
with sync_playwright() as p:
    b,pg=open_page(p,1200,700); pg.evaluate("__h.S.seen=true;__h.S.knows=true;__h.enter()"); pg.wait_for_timeout(1500)
    print(pg.evaluate("""()=>{const h=__h,S=h.ST,bad=[],dead=[];let n=0;const snap=()=>JSON.stringify(S,(k,v)=>['t','sec','msgQ','volt','amp','temp','hum','gas','baro'].includes(k)?undefined:typeof v=='number'?+v.toFixed(2):v);for(const q of h.TIPS){if(!h.verb(q))continue;for(let i=0;i<3;i++)h.tick(.05);const a=snap(),r0=h.reading(q);try{h.use(q);n++;h.tick(.05);const r=h.reading(q);if(snap()==a&&r==r0)dead.push(q.n)}catch(e){bad.push(q.n+': '+e.message)}for(const i of [0,1])for(let k=0;k<10;k++)h.tick(.05)}const f=(function chk(o,p){let l=[];for(const k in o){const v=o[k];if(typeof v=='number'&&!Number.isFinite(v))l.push(p+k);else if(v&&typeof v=='object'&&k!='msgQ')l.push(...chk(v,p+k+'.'))}return l})(S,'');return {n,bad,dead,nan:f}}"""))
    # look at the elevator wheel and press E; and a valve; screenshots with the card
    f=[]
    for i,(x,y,z,a,pt,act) in enumerate([(206.75,2.85,-.05,-90,-20,1),(206.3,2.85,-.95,180,-14,1),(206.3,2.85,.45,90,-28,2),(202.9,2.85,-.1,0,-2,0)]):
        pg.evaluate(f"(()=>{{const h=__h,m=h.me;m.p.set({x},{y},{z});m.eye={y};m.v.set(0,0);m.yaw={a}*Math.PI/180;m.pitch={pt}*Math.PI/180;h.relight();h.frame(12);for(let i=0;i<{act};i++)h.act();h.frame(22)}})()"); pg.screenshot(path=f's/u{i}.jpg',type='jpeg',quality=86); f.append(f's/u{i}.jpg')
    b.close(); subprocess.run(['montage',*f,'-tile','2x','-geometry','900x525+3+3','-quality','86','sheet.jpg'])
