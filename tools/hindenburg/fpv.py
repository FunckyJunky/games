from shot import *
with sync_playwright() as p:
    b,pg=open_page(p,1280,720); pg.set_default_timeout(400000)
    pg.click('#tFull'); pg.wait_for_timeout(2500)
    q="({fpv:__h.S.fpv,cls:document.body.className,lock:!!document.pointerLockElement,full:!!document.fullscreenElement,mode:__h.S.mode,p:__h.me.p.toArray().map(v=>+v.toFixed(2)),baked:__h.baked.size,vis:['top','tools','dock'].map(i=>getComputedStyle(document.getElementById(i)).display).join()})"
    print(pg.evaluate(q))
    print('lock', pg.evaluate("(async()=>{try{await document.getElementById('view').requestPointerLock();return !!document.pointerLockElement}catch(e){return e.name+' '+e.message}})()"))
    pg.mouse.click(600,300); pg.wait_for_timeout(700); print(pg.evaluate(q))
    print('move',pg.evaluate("(()=>{const h=__h;h.keys.KeyW=1;for(let i=0;i<40;i++)h.tick(.05);h.keys.KeyW=0;const a=h.me.p.toArray();h.hop();let m=0;for(let i=0;i<30;i++){h.tick(.03);m=Math.max(m,h.me.jy)}h.keys.KeyC=1;for(let i=0;i<20;i++)h.tick(.05);const c=h.camera.position.y-h.me.p.y;h.keys.KeyC=0;for(let i=0;i<20;i++)h.tick(.05);return [a,m,c,h.camera.position.y-h.me.p.y]})()"))
    y=pg.evaluate("__h.me.yaw"); pg.mouse.move(700,360); pg.mouse.move(800,360); print('mouse yaw',y,pg.evaluate("__h.me.yaw"))
    print(pg.evaluate("""(()=>{const h=__h,o=[];for(const l of h.links)for(const e of ['a','b']){const t=l[e],u=l[e=='a'?'b':'a'];h.me.p.set(t[0],t[1]+22.9,t[2]);const f=h.floorAt(t[0],t[2],t[1]+22.9);if(!Number.isNaN(f))h.me.p.y=f;let r='nolink';h.tick(.03);h.tick(.03);if(h.link.L){h.take();let n=0;while(h.climb&&n++<3000)h.tick(.05);r=h.climb?'stuck':Math.hypot(h.me.p.x-u[0],h.me.p.z-u[2])<.5&&!h.hits(h.me.p.x,h.me.p.z,h.me.p.y)?'ok':'miss '+h.me.p.toArray().map(v=>v.toFixed(1))}o.push(l.up.slice(0,28)+' '+e+' '+r)}return o})()"""))
    # walk from the ground up the boarding stairs to A deck and into an engine car with real key steps
    print('routes',pg.evaluate("""(()=>{const h=__h,go=(s,pts)=>{h.me.p.set(...s);h.me.v.set(0,0);h.keys.KeyW=1;for(const [x,z] of pts){let n=0,last=0;h.take&&0;while(Math.hypot(x-h.me.p.x,z-h.me.p.z)>.12&&n++<1500){h.me.yaw=Math.atan2(z-h.me.p.z,x-h.me.p.x);h.tick(.03)}if(n>1499){h.keys.KeyW=0;return ['stuck near',h.me.p.toArray().map(v=>+v.toFixed(2)),'to',x,z]}}h.keys.KeyW=0;return ['ok',h.me.p.toArray().map(v=>+v.toFixed(2))]};
     return [go([173.58,0,.2],[[173.58,3.95],[174.1,4.3],[174.55,3.3],[174.58,.3],[173.58,.2],[173.58,5],[173.6,9.4]]),go([140.5,3.5,0],[[141.52,0],[141.52,18],[141.55,19.9],[141.7,20.7]]),go([140.5,3.5,0],[[141.52,0],[141.52,-18],[141.55,-19.9]]),go([92.5,4,0],[[93.52,0],[93.52,13.5],[93.5,14.9]]),go([20.5,21.98,0],[[232.5,0]])]})()"""))
    pg.evaluate("__h.jump(__h.PLACES.findIndex(p=>p.id=='lounge'));__h.relight();__h.frame(25)"); pg.screenshot(path='s/fpv.jpg',type='jpeg'); 
    pg.keyboard.press('KeyF'); pg.wait_for_timeout(800); print(pg.evaluate(q)); b.close()
    b,pg=open_page(p,844,390,True); pg.tap('#tFull'); pg.wait_for_timeout(1500); print(pg.evaluate(q)); pg.evaluate("__h.jump(__h.PLACES.findIndex(p=>p.id=='shaft'));__h.relight();__h.frame(20)"); pg.screenshot(path='s/fpvm.jpg',type='jpeg'); pg.tap('#duck'); print(pg.evaluate("__h.me.duck")); pg.tap('#out'); print(pg.evaluate(q)); b.close()
