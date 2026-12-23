from shot import *
import subprocess
# aim straight at every label from in front and see that it is the one shown
with sync_playwright() as p:
    b,pg=open_page(p,1100,620); print(pg.evaluate("""()=>{const h=__h,T=h.THREE,bad=[];let n=0;for(const q of h.TIPS){const m=q.m.clone().invert(),c=new T.Vector3(...q.c).applyMatrix4(m);let ok=0;for(const f of [[0,0,1],[1,0,0],[-1,0,0],[0,0,-1],[0,1,0]]){const d=new T.Vector3(...f).transformDirection(m),o=c.clone().addScaledVector(d,1.1);const r=h.tipAt(o,d.negate(),3);if(r&&r.q==q){ok=1;break}}ok?n++:bad.push(q.n)}return [n,bad]}"""))
    pg.add_style_tag(content='#keys{display:none!important}'); pg.evaluate("__h.S.seen=true;__h.enter()"); pg.wait_for_timeout(1500); f=[]
    for i,(x,z,yaw,pit) in enumerate([(206.0,-.75,180,-4),(206.0,-.75,180,-13),(206.6,-.3,-90,-14),(206.3,.4,85,-22),(206.0,.7,180,-8),(202.9,-.35,0,-3)]):
        print(pg.evaluate(f"(()=>{{const h=__h,m=h.me;m.p.set({x},2.85,{z});m.eye=null;m.v.set(0,0);m.yaw={yaw}*Math.PI/180;m.pitch={pit}*Math.PI/180;h.relight();h.frame(25);return h.aim.q&&h.aim.q.n}})()")); pg.screenshot(path=f's/t{i}.jpg',type='jpeg',quality=84); f.append(f's/t{i}.jpg')
    b.close(); subprocess.run(['montage',*f,'-tile','2x','-geometry','900x507+3+3','-quality','84','sheet.jpg'])
