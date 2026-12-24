# pictures of the world outside: wo.py tag [real 0/1]
import sys
from srv import *
V={'land':(6.4,[330,40,120],[120,-20,-60],52),'down':(6.4,[212,-40,60],[300,-223,190],60),'wood':(6.4,[250,-120,140],[60,-160,-300],55),'eve':(6.9,[330,30,150],[60,10,-120],50),'low':(3.2,[300,-150,60],[-200,-165,-250],50)}
S={'sea':(30.5,[330,-20,150],[60,-60,-120],52),'seadown':(28.,[212,-60,60],[330,-223,150],58)}
def shot(pg,n,el,p,l,f,tag):
    pg.evaluate("""([el,p,l,f])=>{const h=__h,v=h.voy;v.el=el;for(let i=0;i<40;i++)h.tick(.05);const c=h.camera,Y=22.9;c.fov=f;c.updateProjectionMatrix();c.position.set(p[0],p[1]+Y,p[2]);c.lookAt(l[0],l[1]+Y,l[2]);c.updateMatrixWorld();}""",[el,p,l,f])
    pg.evaluate("__h.draw()"); pg.screenshot(path=f's/wo_{tag}_{n}.jpg',type='jpeg',quality=88)
if __name__=='__main__':
  tag=sys.argv[1]; real=int(sys.argv[2]) if len(sys.argv)>2 else 1; only=sys.argv[3].split(',') if len(sys.argv)>3 else None
  with sync_playwright() as p:
    b,pg=open_page(p,1100,620); pg.evaluate("void __h.voyage(null)")
    for i in range(80):
        if pg.evaluate("!!__h.voy"): break
        pg.wait_for_timeout(500)
    pg.evaluate("r=>{__h.SET.real=r;__h.voy.jump(8);__h.voy.wxHold=[.25,0,0,0]}",real); pg.wait_for_timeout(300); pg.add_style_tag(content='#voy,#vinfo,#srv,#wait,.vname,#keys{display:none!important}')
    for k,(el,a,l,f) in V.items():
        if not only or k in only: shot(pg,k,el,a,l,f,tag)
    if not only or set(only)&set(S):
        pg.evaluate("__h.voy.jump(9)"); pg.wait_for_timeout(300); pg.evaluate("()=>{for(let i=0;i<20;i++)__h.tick(.05)}")
        pg.evaluate("__h.voy.world.land({sea:2,real:0,nx:0,nz:0,d:0})")
        for k,(el,a,l,f) in S.items():
            if not only or k in only: shot(pg,k,el,a,l,f,tag)
    b.close()
