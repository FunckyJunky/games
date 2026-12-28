# cam.py out.jpg "px,py,pz>tx,ty,tz,fov" ...
import sys; from seq import *
with sync_playwright() as p:
    b,pg=start(p,480,480); R=[]
    for a in sys.argv[2:]:
        c,t=a.split('>'); c=[float(q) for q in c.split(',')]; t=[float(q) for q in t.split(',')]
        for k in range(3): pg.evaluate("c=>{__h.tick(.03);F.cam(...c)}",[c,t[:3],t[3] if len(t)>3 else 60])
        R.append(grab(pg))
    sheet(R,min(4,len(R)),sys.argv[1]); b.close()
