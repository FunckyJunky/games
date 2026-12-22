# free-camera tour: name x y(ship floor or NaN=auto) z yaw pitch
from shot import *
import subprocess,sys
T=[l.split() for l in open(sys.argv[1]) if l.strip()]
with sync_playwright() as p:
    b,pg=open_page(p,960,600); pg.evaluate("__h.S.seen=true;document.body.classList.add('clean');__h.jump(__h.PLACES.findIndex(p=>p.id=='nav'));__h.S.fpv=true;__h.setMode('walk')")
    f=[]
    for t in T:
        n,x,y,z,yaw,pit=t[0],*map(float,t[1:6])
        r=pg.evaluate(f"(()=>{{const h=__h,m=h.me;m.p.set({x},{y},{z});const f=h.floorAt({x},{z},{y});m.p.y=Number.isNaN(f)?{y}:f;m.eye=null;m.v.set(0,0);m.yaw={yaw}*Math.PI/180;m.pitch={pit}*Math.PI/180;const hit=h.hits(m.p.x,m.p.z,m.p.y);h.relight();h.frame(22);return [Number.isNaN(f),hit,m.p.toArray().map(v=>+v.toFixed(2))]}})()")
        if r[0] or r[1]: print(n,r)
        pg.screenshot(path=f's/t_{n}.jpg',type='jpeg',quality=80); f+=['-label',n,f's/t_{n}.jpg']
    b.close(); subprocess.run(['montage',*f,'-tile','3x','-geometry','640x400+3+3','-quality','82','sheet.jpg'])
