from srv import *
I="""id=>{const v=__h.voy,a=v.crew.list.find(q=>q.id==id),s=v.serve;return id+' '+JSON.stringify({you:a.you,op:a.op&&[a.op.k,a.op.id,a.op.way,+(a.op.t||0).toFixed(1),+(a.op.s||0).toFixed(0)],n:a.ops.length,team:a.team?.n,doing:a.doing,p:a.p.toArray().map(e=>+e.toFixed(1)),duty:a.duty,on:s.on,view:v.view,hand:s.hand?.k,held:s.held,err:v.hour.toFixed(2)})}"""
with sync_playwright() as p:
    b,pg=open_page(p,1280,720); pg.evaluate("window.addEventListener('unhandledrejection',e=>console.error('REJ '+(e.reason?.stack||e.reason).slice(0,500)))")
    pg.evaluate("void __h.voyage(null)"); pg.wait_for_timeout(1500); pg.screenshot(path='s/sail.jpg',type='jpeg',quality=85)
    for i in range(60):
        if pg.evaluate("!!__h.voy"): break
        pg.wait_for_timeout(500)
    pg.evaluate(BOT); pg.evaluate("__h.voy.jump(8)"); pg.wait_for_timeout(200)
    T="async n=>{for(let i=0;i<n;i++){__h.tick(.05);for(let q=0;q<6;q++)await null}}"
    def adv(s):
        for k in range(int(s/5)): pg.evaluate(T,100)
    pg.evaluate("__h.voy.jump(8)"); adv(5); pg.evaluate("__h.voy.el=2.9"); adv(90); pic(pg,'hud_story')
    pg.evaluate("__h.voy.setView('who',__h.voy.crew.list.find(a=>a.id=='Harder'))"); adv(4); pic(pg,'hud_who')
    W=lambda *q:[print(pg.evaluate(I,i),flush=True) for i in q]
    J=pg.evaluate("__h.voy.crew.list.filter(a=>a.team&&!a.meet).map(a=>a.id)"); print('team',J)
    A=J[0] if J else 'Krenz'
    W(A); pg.evaluate("i=>__h.voy.serve.become(i)",A); W(A); adv(5); W(A); pic(pg,'hud_a')
    pg.evaluate("__h.voy.serve.become('')"); adv(1); W(A); adv(25); W(A); pic(pg,'hud_me')
    w=pg.evaluate("__h.voy.crew.list.find(a=>a.op?.way=='wheel'&&a.doing[0]=='helm')?.id"); print('helm',w); W(w)
    pg.evaluate("i=>__h.voy.serve.become(i)",w); adv(5); W(w); pic(pg,'hud_helm'); pg.evaluate("__h.voy.serve.become('Huber')"); adv(2); W(w,'Huber'); adv(20); W(w,'Huber')
    pg.evaluate("__h.voy.serve.choose()"); pic(pg,'hud_choose'); pg.evaluate("__h.voy.serve.digit(1)"); adv(15); W(w,'Huber')
    s=pg.evaluate("__h.voy.crew.list.find(a=>a.down&&!a.down.lie&&a.op?.k=='sit'&&!a.meet)?.id"); print('sit',s)
    if s: pg.evaluate("i=>__h.voy.serve.become(i)",s); adv(3); W(s); pic(pg,'hud_sit'); pg.evaluate("__h.voy.serve.become('')"); adv(3); W(s)
    pg.evaluate("__h.voy.keep(1)"); b.close()
