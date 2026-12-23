# pictures of rooms by number: python3 pp.py 0 1 2 ...
from shot import *
import subprocess,sys
with sync_playwright() as p:
    b,pg=open_page(p,960,640); print(pg.evaluate("[__h.rooms.length,__h.rooms.reduce((a,r)=>a+r.who.length,0),__h.renderer.info.render.triangles]")); pg.add_style_tag(content='#top,#tools,#dock,#hint,#go{display:none!important}'); pg.evaluate("__h.S.seen=true;__h.setMode('walk')"); f=[]
    for i in map(int,sys.argv[1:]):
        r=pg.evaluate(f"(()=>{{const h=__h,m=h.me,r=h.rooms[{i}],w=r.w;m.p.set(w[0],w[1]+22.9,w[2]);h.settle();m.eye=null;m.v.set(0,0);m.yaw=w[3]*Math.PI/180;m.pitch=w[4]*Math.PI/180;h.camera.fov=78;h.camera.updateProjectionMatrix();h.relight();h.frame(25);return r.n+' '+r.who.map(p=>p.name).join(', ')+' '+[m.p.x-w[0],m.p.z-w[2]].map(v=>v.toFixed(2))}})()"); print(i,r)
        pg.screenshot(path=f's/r{i}.jpg',type='jpeg',quality=84); f+=['-label',f'{i} '+r[:60],f's/r{i}.jpg']
    b.close(); subprocess.run(['montage',*f,'-tile','2x','-geometry','900x600+3+3','-quality','84','sheet.jpg'])
