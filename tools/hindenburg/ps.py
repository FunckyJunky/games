# pictures of seats and posts: ps.py seat|post n n n
from shot import *
import subprocess,sys
with sync_playwright() as p:
    b,pg=open_page(p,960,640); pg.add_style_tag(content='#top,#tools,#dock,#hint,#go,#tip{display:none!important}'); pg.evaluate("__h.S.seen=true;__h.setMode('walk')"); f=[]; K=sys.argv[1]
    for i in map(int,sys.argv[2:]):
        r=pg.evaluate(f"(()=>{{const h=__h,m=h.me,p=h.rooms.flatMap(r=>r.who).filter(p=>p.{K})[{i}],w=p.{K}.w;m.p.set(w[0],w[1]+22.9,w[2]);const q=h.floorAt(w[0],w[2],w[1]+22.9);if(!Number.isNaN(q))m.p.y=q;h.settle();m.eye=null;m.v.set(0,0);m.yaw=w[3]*Math.PI/180;m.pitch=w[4]*Math.PI/180;h.camera.fov=74;h.camera.updateProjectionMatrix();h.relight();h.frame(30);return p.name+' '+p.{K}.say+' '+[m.p.x-w[0],m.p.z-w[2]].map(v=>v.toFixed(2))+(Number.isNaN(q)?' NOFLOOR':'')}})()"); print(i,r)
        pg.screenshot(path=f's/p{i}.jpg',type='jpeg',quality=84); f+=['-label',f'{i} '+r[:70],f's/p{i}.jpg']
    b.close(); subprocess.run(['montage',*f,'-tile','3x','-geometry','640x427+3+3','-quality','84','sheet.jpg'])
