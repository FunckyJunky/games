from srv import *
import math
with sync_playwright() as p:
    b,pg=begin(p,'Teich','way',1280,720); go(pg,3,60,False)
    # a made-up pair of glasses: sensor axes as calibrated by guess, 1000 readings a second
    pg.evaluate("""()=>{const X=__h.xreal;__h.SET.xr=1;const H=X.head;H.open=true;H.cal={ex:[1,0,0],ey:[0,1,0],ez:[0,0,1],sg:1,bias:[0,0,0]};H.upFixed=true;window.feed=(w,s,g=[0,9.81,0])=>{const n=Math.round(s*1000);for(let i=0;i<n;i++)X.sample(.001,w,g);H.lastData=performance.now()}}""")
    S="()=>{const h=__h,c=h.camera,e=new h.THREE.Euler().setFromQuaternion(c.quaternion,'YXZ');return [h.me.yaw,h.me.pitch,e.x,e.y,e.z,c.fov,h.xreal.live].map(v=>typeof v=='number'?+(v*(Math.abs(v)<7?57.3:1)).toFixed(1):v)}"
    st=lambda t:(pg.evaluate("()=>{for(let i=0;i<12;i++){feed([0,0,0],.05);__h.tick(.05)}}"),print(t,pg.evaluate(S)))
    pg.evaluate("feed([0,0,0],1.6)"); st('still')
    pg.evaluate("feed([0,-Math.PI/4,0],1)"); st('right 45')   # turning right = negative about up
    pg.evaluate("()=>{const n=600;for(let i=0;i<n;i++){const a=(i/n)*.4;__h.xreal.sample(.001,[.4/.6,0,0],[0,9.81*Math.cos(a),-9.81*Math.sin(a)])}window.G=[0,9.81*Math.cos(.4),-9.81*Math.sin(.4)]}"); pg.evaluate("()=>{for(let i=0;i<12;i++){feed([0,0,0],.05,G);__h.tick(.05)}}"); print('up 23',pg.evaluate(S)); pic(pg,'xr1')
    pg.evaluate("__h.xreal.recenter()"); pg.evaluate("()=>{for(let i=0;i<6;i++){feed([0,0,0],.05,G);__h.tick(.05)}}"); print('recentred',pg.evaluate(S))
    pg.evaluate("()=>{__h.SET.xr3d=2;for(let i=0;i<4;i++){feed([0,0,0],.05,G);__h.tick(.05)}}"); pic(pg,'xr3d')
    pg.evaluate("()=>{__h.SET.xr3d=1}"); pg.set_viewport_size({'width':1920,'height':540}); pg.evaluate("()=>{for(let i=0;i<4;i++){feed([0,0,0],.05,G);__h.tick(.05)}}"); pic(pg,'xr3f')
    pg.set_viewport_size({'width':1280,'height':720}); pg.evaluate("()=>{__h.SET.xr3d=0;__h.tick(.05);__h.settings().open()}"); pg.wait_for_timeout(300); pg.evaluate("document.querySelector('#set nav [data-g=\"4\"]').click()"); pg.wait_for_timeout(200); pg.screenshot(path='s/xrset.jpg',type='jpeg',quality=85)
    b.close()
