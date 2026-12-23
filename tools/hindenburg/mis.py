# plays the whole start-up by following the guide; python3 mis.py [x y z]
from shot import *
import subprocess,sys
with sync_playwright() as p:
    b,pg=open_page(p,1100,620); pg.set_default_timeout(500000); pg.evaluate("__h.S.seen=true;__h.S.knows=true;__h.enter()"); pg.wait_for_timeout(2500)
    st=sys.argv[1:4] or ['183','6.8','4.6']
    pg.evaluate(f"(()=>{{const m=__h.me;m.p.set({st[0]},{st[1]},{st[2]});__h.settle();m.eye=null}})()"); pg.screenshot(path='s/m_a.png'); pg.evaluate("__h.S.mi=0;__h.startUp(0)"); pg.wait_for_function("__h.mis.net"); f=['s/m_a.png']
    shots={0:.2,3:.5,9:.6,10:.97,13:.5,21:.5}
    JS='''(I)=>{const h=__h,m=h.mis,me=h.me,k=h.keys;let t=0,stuck=0,lp=me.p.clone(),L0=null,log=[];while(m.i==I&&!m.done&&t<9000){t++;h.tick(.03);if(m.wait>0||m.busy)  {k.KeyW=0;continue}if(h.climb)continue;const R=m.r;if(!R)continue;if(L0==null){L0=R.len}
      if(R.len<.9||m.near){k.KeyW=0;const c=h.camera.position,p=m.tg.p;me.yaw=Math.atan2(p.z-c.z,p.x-c.x);me.pitch=Math.atan2(p.y-c.y,Math.hypot(p.x-c.x,p.z-c.z));if(m.near)h.act();stuck++;if(stuck>200)return ['CANNOT ACT',I,me.p.toArray(),p.toArray(),R.len];continue}
      let i=1;while(i<R.pts.length-1&&R.pts[i].lad==null&&R.pts[i+1].lad==null&&Math.hypot(R.pts[i].p.x-me.p.x,R.pts[i].p.z-me.p.z)<.12)i++;const q=R.pts[i];if(q.lad!=null||R.pts[1].lad!=null){k.KeyW=0;if(h.link.L){h.act();continue}}const lad=R.pts.findIndex(p=>p.lad!=null);if(lad>0&&h.link.L&&lad<=2){k.KeyW=0;h.act();continue}
      me.yaw=Math.atan2(q.p.z-me.p.z,q.p.x-me.p.x);me.pitch=-.35;k.KeyW=1;k.ShiftLeft=1;if(t%60==0){if(me.p.distanceTo(lp)<.15)stuck++;else stuck=0;lp.copy(me.p);if(stuck>4)return ['STUCK',I,me.p.toArray().map(v=>+v.toFixed(2)),q.p.toArray().map(v=>+v.toFixed(2)),R.len]}
      if(SHOT&&R.len<L0*SHOT){return ['shot']}}k.KeyW=0;return [m.i!=I||m.done?'ok':'TIME',I,t*.03|0,(L0||0).toFixed(0)+' m',document.querySelector('#mis b').textContent]}'''
    for i in range(22):
        sh=shots.get(i)
        if sh:
            r=pg.evaluate(JS.replace('SHOT',str(1-sh)),i)
            if r[0]=='shot': pg.evaluate("__h.keys.KeyW=0;__h.relight();__h.frame(6)"); pg.screenshot(path=f's/m{i}.png'); f.append(f's/m{i}.png')
            elif r[0]!='ok': print(r); break
        r=pg.evaluate(JS.replace('SHOT','0'),i); print(*r)
        if r[0]!='ok': break
    pg.evaluate("__h.frame(5)"); pg.screenshot(path='s/m_z.png'); f.append('s/m_z.png'); print(pg.evaluate("[__h.mis.run,__h.mis.done,__h.P.pods.props.map(p=>+p.userData.w.toFixed(1))]"))
    b.close(); subprocess.run(['montage',*f,'-tile','3x','-geometry','640x361+3+3','-quality','84','sheet.jpg'])
