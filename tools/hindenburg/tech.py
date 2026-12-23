from shot import *
import subprocess
with sync_playwright() as p:
    b,pg=open_page(p,1280,720); pg.evaluate("__h.S.seen=true;__h.setMode('walk');__h.setHour(11);document.querySelector('#hint').hidden=true"); f=[]
    pg.evaluate("__h.frame(1)"); pg.click('#tTech')
    def sh(n,x,y,z,tx,ty,tz,js=''):
        pg.evaluate(f"(()=>{{const h=__h,m=h.me;{js};const d=[{tx}-({x}),{ty}-({y}),{tz}-({z})];m.yaw=Math.atan2(d[2],d[0]);m.pitch=Math.atan2(d[1],Math.hypot(d[0],d[2]));for(let k=0;k<20;k++){{m.p.set({x},{y}-1.64,{z});m.eye={y}-1.64;m.v.set(0,0);if(k%8==0)h.relight();h.tick(.05)}}h.frame(1)}})()"); pg.screenshot(path=f's/t_{n}.jpg',type='jpeg',quality=88); f.append(f's/t_{n}.jpg')
    sh('keel',130,5.6,0,150,5.5,0); sh('din',176,8.4,-7,184,7.2,-3); pg.keyboard.press('Digit1'); sh('el',142,5.6,0,147.9,4.6,-3.1); pg.keyboard.press('Digit1'); sh('car',204.6,4.5,0,208,4.2,0); pg.evaluate("document.body.classList.add('fpv');__h.S.fpv=true"); sh('fpv',141.6,12.8,16.4,140,11.4,19.5,"__h.ST.eng[0].fuel=true;__h.ST.eng[0].on=true;__h.ST.eng[0].wheel=2"); sh('ax',112,23.6,0,125,22.4,0)
    b.close(); subprocess.run(['montage',*f,'-tile','2x','-geometry','960x540+3+3','-quality','86','sheet.jpg'])
