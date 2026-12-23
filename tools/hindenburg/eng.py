# are the engines in their cars, and are the wires dark where no lamp reaches
from shot import *
import subprocess
with sync_playwright() as p:
    b,pg=open_page(p,960,600); F=[]; pg.add_style_tag(content='#top,#tools,#dock,#hint,#go,#tip,#do,#start{display:none!important}')
    print(pg.evaluate("__pods.map(q=>{let n=0;q.engine.traverse(o=>{if(o.isMesh)n+=o.geometry.index?o.geometry.index.count/3:0});return n})"))
    pg.evaluate("__h.S.seen=true;__h.setMode('walk');__h.setHour(22)")
    for n,(x,y,z,yw,pi) in {'e1':(141.52,11.4,-18.6,-1.57,-.1),'e2':(141.52,11.4,18.6,1.57,-.1),'w1':(118,3.6,.2,1.2,.1),'w2':(118,3.6,.2,.3,.35)}.items():
        pg.evaluate(f"(()=>{{const h=__h,m=h.me;for(let i=0;i<30;i++){{m.p.set({x},{y},{z});m.eye={y};m.yaw={yw};m.pitch={pi};if(i%8==0)h.relight();h.tick(.05)}}m.p.set({x},{y},{z});m.eye={y};h.frame(1)}})()"); pg.screenshot(path=f's/g_{n}.jpg',type='jpeg'); F.append(f's/g_{n}.jpg')
    b.close(); subprocess.run(['montage',*F,'-tile','2x','-geometry','960x600+3+3','sheet.jpg'])
