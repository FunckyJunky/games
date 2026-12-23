# free camera views (world): v.py "name:cx,cy,cz,tx,ty,tz,fov" ...   ship floors A 6.8 B 4.4
from shot import *
import subprocess
with sync_playwright() as p:
    b,pg=open_page(p,960,620); pg.add_style_tag(content='#top,#tools,#dock,#hint,#go,#tip,#do{display:none!important}'); pg.evaluate("__h.S.seen=true;__h.setMode('walk');__h.setHour(11)"); f=[]
    a=sys.argv[1:]
    if a[0].startswith('js='): print(pg.evaluate(a.pop(0)[3:]))
    for s in a:
        shut=s[0]=='!'; opn=s[0]=='+'; s=s.lstrip('!+'); pg.evaluate(f"__h.luiks.forEach(o=>{{if(o.id=='gate'||o.id=='roll'||o.id=='bridge'){{o.N||=o.near;o.near={'()=>false' if shut else '()=>true' if opn else 'o.N'};}}}})")
        n,v=s.split(':'); n,_,at=n.partition('@'); v=[float(q) for q in v.split(',')]; fov=v[6] if len(v)>6 else 60
        if n[0]=='~': pg.evaluate('__h.half=1')
        pg.evaluate(f"""(()=>{{const h=__h,m=h.me,V=h.THREE.Vector3,c=new V({v[0]},{v[1]},{v[2]}),t=new V({v[3]},{v[4]},{v[5]}),d=t.clone().sub(c);h.camera.fov={fov};h.camera.updateProjectionMatrix();m.yaw=Math.atan2(d.z,d.x);m.pitch=Math.atan2(d.y,Math.hypot(d.x,d.z));for(let k=0;k<30;k++){{m.p.set(c.x,c.y-1.64,c.z);m.eye=c.y-1.64;m.v.set(0,0);m.low=0;if(k%8==0)h.relight();h.tick(.05)}}m.p.set(c.x,c.y-1.64,c.z);m.eye=c.y-1.64;if('{at}')h.luiks.forEach(o=>{{if(o.id=='bridge'){{o.near=()=>false;o.t={at or 0};o.set({at or 0})}}}});h.frame(1)}})()"""); pg.screenshot(path=f's/v_{n}.jpg',type='jpeg',quality=88); f.append(f's/v_{n}.jpg')
    b.close(); subprocess.run(['montage',*f,'-tile','3x' if len(f)>2 else '2x','-geometry','640x414+3+3','-quality','87','sheet.jpg'])
