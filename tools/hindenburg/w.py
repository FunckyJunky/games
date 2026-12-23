from shot import *
import subprocess,sys
V=[l.split() for l in open(sys.argv[1]) if l.strip()]
with sync_playwright() as p:
    b,pg=open_page(p,960,600); pg.evaluate("__h.jump(__h.PLACES.findIndex(p=>p.id=='name'));__h.jump(__h.PLACES.findIndex(p=>p.id=='name'))"); pg.add_style_tag(content='#top,#tools,#dock,#hint{display:none!important}'); f=[]
    for n,*v in V:
        t=','.join(v[:3]);c=','.join(v[3:6]); pg.evaluate(f"__h.orbit.minDistance=0;__h.orbit.target.set({t});__h.camera.position.set({c});__h.relight();__h.frame(12)"); pg.screenshot(path=f's/w_{n}.jpg',type='jpeg',quality=82); f+=['-label',n,f's/w_{n}.jpg']
    b.close(); subprocess.run(['montage',*f,'-tile','2x','-geometry','900x562+3+3','-quality','84','sheet.jpg'])
