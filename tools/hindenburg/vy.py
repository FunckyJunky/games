# voyage in the test browser: vy.py "name:phase:seconds[:js]" ...   js runs before the picture
from shot import *
import subprocess,time
def start(p,w=960,h=600):
    b,pg=open_page(p,w,h); t=time.time(); pg.evaluate("__h.voyage()",) ; print('voyage ready',round(time.time()-t,1)); return b,pg
STEP="""([s,k])=>{const h=__h,v=h.voy;v.speed=1;const n=Math.round(s/.05);for(let i=0;i<n;i++){h.tick(.05)}return [v.phase,v.t.toFixed(0),v.hour.toFixed(2),v.shotN,v.lines.map(l=>l.l.who+': '+l.text.slice(0,50)).join('|')]}"""
if __name__=='__main__':
    F=[]
    with sync_playwright() as p:
        b,pg=start(p)
        for a in sys.argv[1:]:
            n,ph,s,*js=a.split(':',3)
            if ph!='': pg.evaluate(f"__h.voy.jump({ph})"); pg.wait_for_timeout(200)
            left=float(s)
            while left>0:
                r=pg.evaluate(STEP,[min(left,2),0]); left-=2; pg.wait_for_timeout(5)
            if js: print(pg.evaluate(js[0]))
            pg.evaluate("__h.relight();for(const l of __h.pool)if(l.userData.l)l.intensity=l.userData.l.i*1.36;__h.sunFocus();__h.draw()"); print(n,r); pg.screenshot(path=f's/v_{n}.jpg',type='jpeg',quality=86); F.append(f's/v_{n}.jpg')
        b.close(); subprocess.run(['montage',*F,'-tile','2x','-geometry','960x600+3+3','-quality','86','sheet.jpg'])
