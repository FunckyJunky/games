# seq.py out.jpg man "x,y,z>x,y,z" side t0 dt n [w h] : pictures of one man walking, from his side
import sys; sys.path.insert(0,'/home/claude/six')
from b import *
def start(p,w=300,h=400,ph=8,el=3,place='sea'):
    b,pg=boot(p,w,h); voy(pg,ph,1); at(pg,ph,el,place,sec=1); pg.evaluate("__h.SET.crewFar=1e9;__h.voy.crew.seen=()=>true;__h.voy.crew.all=1;document.body.classList.add('film')"); return b,pg
CAM="""([id,d,ang,h,lk,fov])=>{const a=__h.voy.by[id],g=a.f.g.position,y=a.yaw+ang;F.cam([g.x+Math.sin(y)*d,g.y+h,g.z+Math.cos(y)*d],[g.x,g.y+lk,g.z],fov)}"""
CLEAR="id=>{const v=__h.voy;for(const q of v.crew.list)if(q.id!=id&&q.p.distanceTo(v.by[id].p)<1.6){q.p.y-=0}}"
def look(pg,id,d=2.2,ang=1.57,h=1.0,lk=.85,fov=50):
    pg.evaluate(CAM,[id,d,ang,h,lk,fov]); pg.evaluate("__h.tick(1e-4)"); pg.evaluate(CAM,[id,d,ang,h,lk,fov]); return grab(pg)
def sheet(R,n,out):
    while len(R)%n: R.append(R[-1]*0)
    cv2.imwrite(out,np.vstack([np.hstack(R[i:i+n]) for i in range(0,len(R),n)]),[cv2.IMWRITE_JPEG_QUALITY,88])
if __name__=='__main__':
  out,id,way,ang,t0,dt,n=sys.argv[1],sys.argv[2],sys.argv[3],float(sys.argv[4]),float(sys.argv[5]),float(sys.argv[6]),int(sys.argv[7]); d=float(sys.argv[8]) if len(sys.argv)>8 else 2.2
  A,B=[[float(q) for q in s.split(',')] for s in way.split('>')]
  with sync_playwright() as p:
    b,pg=start(p); pg.evaluate("""([id,A,B])=>{const v=__h.voy,C=v.crew,a=v.by[id],V=a.p.constructor;const T=C.tick;C.place(a,new V(...A),0);a.duty='x';a.eve=null;a.team=null;C.go(a,new V(...B));C.way(a,'stand',9)}""",[id,A,B]); R=[]; pg.evaluate("async()=>{const m=await import(\"./js/humans.js\");m.people.on=true;await m.people.load(__h.renderer)}")
    n0=int(t0/.03333)
    for i in range(n0): pg.evaluate("__h.tick(.03333)")
    for i in range(n):
        R.append(look(pg,id,d,ang)); 
        for k in range(round(dt/.03333)): pg.evaluate("__h.tick(.03333)")
    print(pg.evaluate("id=>{const a=__h.voy.by[id];return [a.p.toArray(),a.way,a.v,!!a.f.leg,a.op?.k,a.f.leg?.drop]}",id)); sheet(R,min(6,n),out); b.close()
