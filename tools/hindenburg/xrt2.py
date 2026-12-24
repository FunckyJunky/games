from srv import *
with sync_playwright() as p:
    b,pg=begin(p,'Teich','way',1280,720); go(pg,3,60,False)
    pg.evaluate("""()=>{const X=__h.xreal;__h.SET.xr=1;const H=X.head;H.open=true;H.cal={ex:[1,0,0],ey:[0,1,0],ez:[0,0,1],sg:1,bias:[0,0,0]};H.upFixed=true;window.feed=(w,s,g=[0,9.81,0])=>{const n=Math.round(s*1000);for(let i=0;i<n;i++)X.sample(.001,w,g);H.lastData=performance.now()};window.G=[0,9.81,0];setInterval(()=>feed([0,0,0],.05,G),50)}""")
    S="()=>{const h=__h,c=h.camera,e=new h.THREE.Euler().setFromQuaternion(c.quaternion,'YXZ');return 'yaw '+(h.me.yaw*57.3).toFixed(1)+' cam '+(e.y*57.3).toFixed(1)+' fov '+c.fov.toFixed(0)+' hang '+h.xreal.hang+' '+h.xreal.angles()}"
    T=lambda n:pg.evaluate("n=>{for(let i=0;i<n;i++){feed([0,0,0],.02);__h.tick(.05)}}",n)
    pg.evaluate("feed([0,0,0],1.6)"); T(5); print('vr',pg.evaluate(S)); pg.evaluate("feed([0,-.5,0],1)"); T(8); print('vr right 29',pg.evaluate(S))
    pg.keyboard.press('KeyU'); T(5); print('half',pg.evaluate(S)); pg.evaluate("feed([0,-.5,0],1)"); T(8); print('half right 29',pg.evaluate(S))
    pg.keyboard.press('KeyU'); pg.evaluate("__h.SET.xrMode;__h.setMode('walk')"); T(20); print('screen',pg.evaluate(S)); pg.evaluate("feed([0,-.5,0],1)"); T(8); print('screen right 29',pg.evaluate(S))
    pg.keyboard.press('KeyU'); T(5); print('vr again',pg.evaluate(S))
    pg.evaluate("__h.voy.book.open('ship')"); pg.wait_for_timeout(500); T(2); pg.wait_for_timeout(200); print('book',pg.evaluate(S)); pg.screenshot(path='s/xh1.jpg',type='jpeg',quality=85)
    pg.evaluate("()=>{const a=.168;G=[0,9.81*Math.cos(a),-9.81*Math.sin(a)];for(let i=0;i<1000;i++)__h.xreal.sample(.001,[a,0,0],[0,9.81*Math.cos(a*i/1000),-9.81*Math.sin(a*i/1000)])}"); pg.wait_for_timeout(500); print(pg.evaluate("document.querySelector('.xhot')?.textContent+' '+document.querySelector('#board>*').style.translate"))
    pg.evaluate("feed([0,-.04,0],1,G)"); pg.wait_for_timeout(300); print(pg.evaluate("document.querySelector('.xhot')?.textContent"));  pg.mouse.click(100,600); pg.wait_for_timeout(300); print('tab after mouse button',pg.evaluate("document.querySelector('#board nav .on')?.textContent"))
    pg.keyboard.press('Escape'); pg.wait_for_timeout(200); T(5); print('closed',pg.evaluate(S)); pg.evaluate("__h.voy.serve.choose()"); pg.wait_for_timeout(300); print('choose',pg.evaluate("__h.xreal.hang+' '+document.querySelector('#srv .sq').style.translate+' '+document.querySelector('.xhot')?.textContent"))
    pg.keyboard.press('KeyE'); pg.wait_for_timeout(400); T(5); print('now',pg.evaluate("JSON.stringify(__h.voy.serve.want||0)+' '+!!__h.voy.serve.menu+' '+document.querySelector('.sf')?.textContent+' '+__h.voy.serve.a.id+' '+__h.voy.crew.list.find(a=>a.id=='Teich').you"))
    pg.evaluate("__h.settings().open()"); pg.wait_for_timeout(300); pg.evaluate("document.querySelector('#set nav [data-g=\"4\"]').click()"); pg.wait_for_timeout(300); pg.screenshot(path='s/xh3.jpg',type='jpeg',quality=85); b.close()
