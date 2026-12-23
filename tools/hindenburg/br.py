# walk over each bridge from the keel into the engine car, holding W, and into the map and Systems and back
from shot import *
with sync_playwright() as p:
    b,pg=open_page(p,500,340); print(pg.evaluate("""(()=>{const h=__h,m=h.me,out=[];h.S.seen=true;h.setMode('walk');window.__pods.forEach((q,i)=>{const s=q.s;m.p.set(q.gx,h.keelY(q.gx)+22.9,s*.2);h.settle();m.v.set(0,0);m.yaw=s>0?Math.PI/2:-Math.PI/2;h.keys.KeyW=true;let worst=1,first=null;for(let k=0;k<700;k++){h.tick(.03);const L=h.luiks.filter(o=>o.id=='bridge')[i];const on=m.p.z*s>q.dz*s+.1&&m.p.z*s<q.z*s-.8;if(on)worst=Math.min(worst,L.t);if(m.p.z*s>q.z*s-.4)break}h.keys.KeyW=false;out.push([i,'end z',+(m.p.z*s-q.z*s).toFixed(2),'y above car floor',+(m.p.y-(q.y-1+22.9)).toFixed(2),'bridge open while on it',+worst.toFixed(2)].join(' '));});
    h.S.seen=true;return out})()"""))
    pg.evaluate("__h.setLayer('sys');__h.frame(1);__h.jump(12);__h.frame(1)"); print(pg.evaluate("[__h.S.layer,__h.S.mode,__h.scene.overrideMaterial,document.body.className]"))
    pg.evaluate("__h.setLayer('sys');__h.frame(1);__h.openMap()"); pg.wait_for_timeout(800); print(pg.evaluate("[__h.S.layer,__h.S.map,__h.scene.overrideMaterial]")); pg.keyboard.press('Escape'); print(pg.evaluate("[__h.S.map,__h.S.mode]")); b.close()
