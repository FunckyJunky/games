# close views of every board: ins.py [names]
from shot import *
import subprocess,sys
V={'nav':(202.75,2.85,-.1,0,-2,55),'navL':(202.95,2.85,-.85,0,4,50),'stb':(206.55,2.85,.35,90,-14,55),'ele':(206.75,2.85,-.05,-90,-20,60),'gas':(206.3,2.85,-.95,180,-6,58),'gasT':(206.1,2.85,-.95,180,10,50),'phone':(206.25,2.85,.65,180,-8,58),'tele':(206.3,2.85,.45,90,-32,58),'bow':(207.3,2.85,0,0,-22,60)}
P={'pod1':(1,1.3,.1,0,-20,70),'pod1b':(1,1.0,None,None,-20,62),'pod0b':(0,1.0,None,None,-20,62),'tail':(37.7,4.35,-.05,0,-14,65),'tailE':(36.6,4.35,.3,-90,-14,65),'sw':(147.9,None,-2.65,-90,-10,72),'radio':(202.2,None,1.9,90,-12,72),'gyro':(145.6,None,-1.6,-110,-30,60),'sw2':(147.35,None,-2.6,-90,-32,62),'sw3':(148.5,None,-2.4,-90,-28,66),'bells':(206.72,2.85,.75,90,-52,50),'lights':(207.4,2.85,.6,90,-48,50),'low':(206.1,2.85,-.95,180,-24,52),'navlow':(203.05,2.85,-.05,0,-32,56),'gen':(148.3,None,-.8,-130,-14,75),'air':(180.7,4.4,2.9,-25,-8,50),'v16':(1,.2,None,None,-30,80),'smoke':(180.8,4.4,2.72,0,-3,45)}
with sync_playwright() as p:
    b,pg=open_page(p,1000,640); pg.add_style_tag(content='#top,#tools,#dock,#hint,#go,#tip,#do{display:none!important}'); pg.evaluate("__h.S.seen=true;__h.setMode('walk')"); f=[]
    a=sys.argv[1:]; js=''
    if a and a[0].startswith('js='): js=a.pop(0)[3:]; print(pg.evaluate(js)); pg.evaluate("(()=>{for(let i=0;i<40;i++)__h.tick(.05)})()")
    for n in a or [*V,*P]:
        v=V.get(n) or P[n]
        pg.evaluate(f"""(()=>{{const h=__h,m=h.me,PD=__pods;let [x,y,z,a,pt,fov]={json.dumps(v)};if('{n}'.startsWith('pod')){{const q=PD[x],s=q.s;const X=q.x+y;y=q.y-1+22.9;let Z=q.z;if(a==null)a=s*90;if(z==null)Z=q.z-s*.12;else Z=q.z+z;x=X;z=Z}}if(y==null)y=h.keelY(x)+22.9;m.p.set(x,y,z);m.eye=y;m.v.set(0,0);m.yaw=a*Math.PI/180;m.pitch=pt*Math.PI/180;h.camera.fov=fov;h.camera.updateProjectionMatrix();for(let i=0;i<3;i++){{h.relight();for(let k=0;k<12;k++){{m.p.set(x,y,z);m.eye=y;h.tick(.05)}}}}m.p.set(x,y,z);h.frame(1)}})()""")
        pg.screenshot(path=f's/i_{n}.jpg',type='jpeg',quality=88); f.append(f's/i_{n}.jpg')
    b.close(); subprocess.run(['montage',*f,'-tile','3x','-geometry','660x422+3+3','-quality','86','sheet.jpg'])
