# the owner's orders: ow.py part. a: orders, objections, map. b: long route with a stop, landing, take-off. c: save and load, water, New York
import sys; from srv import *
RUN2="async([n,dt])=>{const h=__h;for(let i=0;i<n;i++){h.tick(dt);if(i%4==0)await null}return 1}"
def adv(pg,s,sp=8):
    pg.evaluate(f"__h.voy.setSpeed&&0;void 0"); 
    for k in range(max(1,int(s/2))): pg.evaluate(RUN2,[40,.05]); pg.wait_for_timeout(4)
Q="(()=>{const v=__h.voy,O=v.owner;return [O.now(),'| '+O.reply,'| el',+v.el.toFixed(2),'h',+v.hour.toFixed(2),'y',+v.pose.y.toFixed(0),'v',+(v.v*3.6).toFixed(0),'hd',+v.head.toFixed(0),'place',v.place,'G',O.G&&O.G.map(q=>+q.toFixed(2)),'L',O.L&&[O.L.st,O.L.d&&+O.L.d.toFixed(0),O.L.n],'job',O.job&&[O.job.k,O.job.J&&O.job.J.i,O.job.t|0],'ask',O.ask&&O.ask.map(q=>q[0]),'fuel',+(__h.ST.fuel/1000).toFixed(1)]})()"
def st(pg,t=''): print(t,json.dumps(pg.evaluate(Q),ensure_ascii=False)[:760],flush=True)
def snap(pg,n): pg.screenshot(path=f's/ow_{n}.jpg',type='jpeg',quality=85)
def start2(p,w=1280,h=760,ph=8):
    b,pg=open_page(p,w,h); pg.set_default_timeout(200000); pg.evaluate("window.addEventListener('unhandledrejection',e=>console.error('REJ '+(e.reason?.stack||e.reason).slice(0,600)))"); pg.evaluate("__h.voyage()"); pg.wait_for_function("__h.voy&&__h.voy.owner"); pg.wait_for_timeout(300)
    pg.evaluate(f"__h.voy.jump({ph})"); pg.wait_for_timeout(120); pg.evaluate("__h.voy.setView('walk')"); adv(pg,8); return b,pg
def place(pg,x,y,z,yaw,pit=0): pg.evaluate(f"(()=>{{const m=__h.me;m.p.set({x},{y},{z});const f=__h.floorAt({x},{z},{y});if(f===f)m.p.y=f;m.yaw={yaw};m.pitch={pit};m.eye=null;__h.tick(.03)}})()")
def draw(pg): pg.evaluate("__h.relight();__h.draw()")
if __name__=='__main__':
  part=sys.argv[1] if len(sys.argv)>1 else 'a'
  with sync_playwright() as p:
    if part=='a':
        b,pg=start2(p); st(pg,'start')
        pg.evaluate("__h.voy.owner.toggle()"); pg.wait_for_timeout(300); draw(pg); snap(pg,'panel')
        pg.evaluate("__h.voy.owner.order('alt',900)"); adv(pg,1); st(pg,'alt900'); pg.wait_for_timeout(200); snap(pg,'ask')
        pg.click('#ow [data-a="1"]'); adv(pg,3); snap(pg,'job'); st(pg,'insist'); adv(pg,110); st(pg,'later'); pg.evaluate("__h.voy.owner.order('alt',70)"); adv(pg,1); st(pg,'low'); pg.evaluate("__h.voy.owner.ask[0][1]()"); adv(pg,2); st(pg,'right')
        pg.evaluate("__h.voy.owner.order('spd',80)"); adv(pg,60); st(pg,'80'); pg.evaluate("__h.voy.owner.order('course',90)"); adv(pg,90); st(pg,'course'); pg.evaluate("__h.voy.owner.order('cancel')"); adv(pg,60); st(pg,'cancel')
        pg.evaluate("__h.voy.owner.order('hold')"); adv(pg,120); st(pg,'hold')
        pg.evaluate("__h.voy.owner.shut()"); place(pg,202.0,3,.25,-1.1,-.75); draw(pg); snap(pg,'chart'); print('atChart',pg.evaluate("[__h.voy.owner.atChart(),__h.me.p.toArray().map(v=>+v.toFixed(2)),document.querySelector('#do').textContent]"))
        pg.evaluate("__h.voy.owner.openMap()"); pg.wait_for_timeout(500); snap(pg,'map1')
        pg.evaluate("__h.voy.owner.mapUI.aim({...__h.voy.owner.F.find(f=>f.c=='Sydney')})"); adv(pg,4); pg.wait_for_timeout(300); snap(pg,'map2'); adv(pg,60); pg.wait_for_timeout(1500); snap(pg,'map3'); st(pg,'plan'); print(pg.evaluate("__h.voy.owner.plan&&__h.voy.owner.plan.legs.map(l=>[l.b.c,l.km|0,l.auto])"))
        pg.set_viewport_size({'width':760,'height':900}); pg.wait_for_timeout(600); snap(pg,'mapn'); b.close()
    if part=='b':
        b,pg=start2(p); pg.evaluate("(()=>{const O=__h.voy.owner;O.sum({...O.F.find(f=>f.c=='Amsterdam'),field:1},[]);O.order('route')})()"); adv(pg,40); st(pg,'on'); pg.evaluate("__h.voy.owner.skip()"); pg.wait_for_timeout(900); adv(pg,4); st(pg,'skipped'); n=0
        while n<60:
            adv(pg,14); n+=1; s=pg.evaluate("__h.voy.owner.L&&__h.voy.owner.L.st")
            if n%3==0 or s=='in': st(pg,str(n))
            if s=='in' and not globals().get('A'):
                globals()['A']=1; pg.evaluate("__h.voy.setView('outside')"); adv(pg,2); draw(pg); snap(pg,'in')
            if s=='moored': break
        pg.evaluate("__h.voy.setView('walk')"); adv(pg,14); st(pg,'moored'); place(pg,199,0,14,2.4,.12); adv(pg,2); draw(pg); snap(pg,'field'); place(pg,215,0,20,.25,.12); draw(pg); snap(pg,'mast'); pg.evaluate("__h.voy.setView('outside')"); adv(pg,2); pg.evaluate("(()=>{const D=__h.voy.drone;D.p&&0})()"); draw(pg); snap(pg,'out')
        pg.evaluate("__h.voy.owner.skip()"); pg.wait_for_timeout(900); adv(pg,6); st(pg,'full'); print('off:',pg.evaluate("__h.voy.owner.order('off')")); pg.evaluate("__h.voy.setView('walk')"); 
        for k in range(12): adv(pg,12); (k%2==1) and st(pg,'up')
        draw(pg); snap(pg,'up'); b.close()
    if part=='c':
        b,pg=start2(p); pg.on('response',lambda r:r.status==404 and print('404',r.url[-70:],flush=True))
        ex=lambda s:pg.evaluate("(()=>{const v=__h.voy,O=v.owner;"+s+"})()")
        ex("O.sum({p:[-30,45],n:''});O.order('route')"); adv(pg,40); ex("O.skip()"); pg.wait_for_timeout(900); adv(pg,6); st(pg,'over sea'); adv(pg,260); st(pg,'there')
        print(ex("return O.order('land')")); st(pg,'water?'); i=ex("return O.ask.findIndex(q=>/water/.test(q[0]))"); ex(f"O.ask[{i}][1]()"); adv(pg,150); st(pg,'on water'); draw(pg); pg.evaluate("__h.voy.setView('outside')"); adv(pg,2); draw(pg); snap(pg,'water'); pg.evaluate("__h.voy.setView('walk')")
        ex("v.keep(1)"); g=ex("return JSON.stringify([v.game.owner,v.game.el,v.game.phase])"); print('saved',g[:300])
        ex("window.GG=JSON.parse(JSON.stringify(v.game));v.load(GG)"); pg.wait_for_timeout(200); adv(pg,20); st(pg,'loaded')
        ex("O.sum({...O.F.find(f=>f.c=='Recife'),field:1},[{...O.F.find(f=>f.c=='Dakar'),field:1}]);O.order('route')"); adv(pg,40); st(pg,'recife'); ex("O.skip()"); pg.wait_for_timeout(900); adv(pg,4); st(pg,'near dakar')
        for n in range(26):
            adv(pg,16)
            if n%6==0: st(pg,str(n))
            if ex("return O.L&&O.L.st=='moored'"): break
        ex("O.skip()"); pg.wait_for_timeout(900)
        for n in range(16):
            adv(pg,14)
            if not ex("return O.L"): break
        st(pg,'left dakar'); adv(pg,30); st(pg,'on'); ex("O.skip()"); pg.wait_for_timeout(900); adv(pg,3); st(pg,'near recife')
        ex("O.order('hold')"); adv(pg,50); ex("O.sum({...O.NYF});O.order('route')"); adv(pg,40); st(pg,'to ny'); ex("O.skip()"); pg.wait_for_timeout(900)
        for n in range(20):
            adv(pg,14)
            if not ex("return O.free"): break
        st(pg,'ny?'); adv(pg,40); print(ex("return [v.phase,v.el,v.hour,v.place]")); adv(pg,60); print(ex("return [v.phase,v.el,v.hour,v.place]")); b.close()
    if part=='d':
        b,pg=start2(p); ex=lambda s:pg.evaluate("(()=>{const v=__h.voy,O=v.owner;"+s+"})()")
        ex("O.openMap()"); pg.wait_for_timeout(400); pg.click('[data-z=all]'); pg.wait_for_timeout(400); snap(pg,'world'); ex("const m=O.mapUI.view;m.lo=-30;m.m=80;m.s=9"); pg.click('[data-z=in]'); pg.wait_for_timeout(300); snap(pg,'green'); ex("const m=O.mapUI.view;m.lo=180;m.m=60;m.s=7"); pg.click('[data-z=out]'); pg.wait_for_timeout(300); snap(pg,'date')
        ex("O.mapUI.aim(O.F.find(f=>f.c=='Sydney'))"); adv(pg,3); pg.click('[data-q]'); pg.wait_for_timeout(1300); print(ex("return O.plan.legs.map(l=>[l.b.c,l.km|0,l.auto])"))
        x,y=ex("return O.mapUI.px(O.F.find(f=>f.c=='Colombo').p)"); pg.mouse.click(x,y); pg.wait_for_timeout(200); snap(pg,'pop'); pg.click('[data-p=add]'); pg.wait_for_timeout(1300); print(ex("return O.plan.legs.map(l=>[l.b.c,l.km|0,l.auto])"))
        q=ex("const W=O.plan.legs.at(-1).W;return O.mapUI.px(O.G0()).concat(O.mapUI.px(O.plan.legs[0].W[1]))"); L=ex("const l=O.plan.legs.at(-1),a=O.mapUI.px(l.W.at(-2)),b=O.mapUI.px(l.W.at(-1));return [a,b]"); 
        # drag the middle of the last piece
        import math
        mid=ex("const E=O.mapUI;const l=O.plan.legs.at(-1).W,a=l.at(-2),b=l.at(-1);return O.mid(a,b).map(p=>E.px(p))")
        pg.mouse.move(*mid[0]); pg.mouse.down(); pg.mouse.move(mid[0][0]-30,mid[0][1]+50,steps=6); pg.mouse.up(); pg.wait_for_timeout(1300); print(ex("return O.plan.legs.map(l=>[l.b.c||l.b.n,l.km|0,l.auto])")); snap(pg,'drag'); pg.click('[data-g]'); adv(pg,40); st(pg,'ordered'); draw(pg); snap(pg,'hud')
        ex("O.order('hold')"); adv(pg,40); ex("O.order('cancel')"); adv(pg,40); st(pg,'cancelled')
        ex("O.sum(O.NYF);O.order('route')"); adv(pg,40); ex("O.skip()"); pg.wait_for_timeout(900); st(pg,'close to ny')
        for n in range(12):
            adv(pg,14)
            if not ex("return O.free"): break
        st(pg,'ny?'); adv(pg,60); print(ex("return [v.phase,v.el,v.hour,v.place,v.scene]")); adv(pg,60); print(ex("return [v.phase,v.el,v.hour,v.place]")); draw(pg); snap(pg,'ny'); b.close()
