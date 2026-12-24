# game and second screen in one browser. lv.py [role] : pictures s/v_*.jpg
import sys
from srv import *
import shot
LAB=open('/home/claude/test/fakelab.js').read()
def rt(r):
    if r.request.url.split('?')[0].endswith('/lib/gamelab.js'): return r.fulfill(body=LAB,content_type='text/javascript')
    return route(r)
role=sys.argv[1] if len(sys.argv)>1 else 'Krenz'
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist'])
    c=b.new_context(viewport={'width':900,'height':560})
    def page(u,w,h):
        g=c.new_page(); g.set_viewport_size({'width':w,'height':h}); g.set_default_timeout(200000); g.on('pageerror',lambda e:print('ERR',u[:5],str(e)[:500])); g.on('console',lambda m:print('LOG',m.type,m.text[:300]) if m.type in('error','warning') and 'GL Driver' not in m.text and 'KHR' not in m.text and '404' not in m.text else None); g.route('**/*',rt); g.goto('http://local/hindenburg/'+u); return g
    G=page('?test=1',900,560); G.wait_for_function('document.body.dataset.ready'); G.evaluate(f"__h.voyage(null,{{id:'{role}',from:'way'}})"); G.wait_for_timeout(300); G.evaluate(BOT)
    code=G.evaluate("(__h.voy.link.start(),__h.voy.link.code)"); print('code',code)
    def adv(s): 
        for k in range(int(s/2)): go(G,2,40,False); M.wait_for_timeout(20)
    M=page('live/#'+code,390,844); M.evaluate("localStorage.removeItem('hindenburg.live.tab')"); M.wait_for_timeout(1500); adv(30); M.wait_for_timeout(2600)
    st=lambda:print(M.evaluate("JSON.stringify([__live.S.live,__live.S.m,__live.S.y]).slice(0,1500)"),M.evaluate("window.__bytes"))
    st(); full=lambda n:(M.wait_for_timeout(900),M.screenshot(path=f's/v_{n}.jpg',type='jpeg',quality=82,full_page=True))
    full('me')
    for t in ['crew','ship','tasks','story']:
        M.click(f'nav [data-t={t}]'); adv(4); M.wait_for_timeout(1500); full(t)
    M.click('nav [data-t=crew]'); M.click('[data-vw=wat]'); full('wat'); M.click('[data-vw=now]'); M.click('nav [data-t=ship]'); M.click('[data-sv=sys]'); full('sys'); M.click('[data-sv=wx]'); full('wx')
    M.click('nav [data-t=crew]'); M.click('[data-vw=dep]'); full('dep'); M.click('.cnt [data-f=chill]'); M.wait_for_timeout(500); full('chill'); M.click('#crew .m1 >> nth=2'); M.wait_for_timeout(1200); M.screenshot(path='s/v_who.jpg',type='jpeg',quality=82)
    G.evaluate("()=>{const s=__h.voy.serve;s.owe(['engines'],1.2,'Engine readings: your part')}"); G.evaluate("__h.voy.el+=.35"); adv(6); M.keyboard.press('Escape'); M.click('nav [data-t=tasks]'); M.wait_for_timeout(1500); M.screenshot(path='s/v_alarm.jpg',type='jpeg'); M.click('#al'); full('woe'); st()
    # change person from the phone, be a guest, choose an offer
    M.evaluate("document.querySelector('[data-be=\"\"]').click()"); adv(3); M.wait_for_timeout(1500); M.click('nav [data-t=crew]'); M.wait_for_timeout(600); print('take',M.evaluate("(()=>{const b=document.querySelectorAll('#crew .mr [data-be]')[1];b.click();return b.dataset.be})()")); adv(4); M.wait_for_timeout(1200); print(G.evaluate('__h.voy.serve.phone().id')); M.evaluate("document.querySelector('[data-be=\"\"]').click()"); adv(3); M.wait_for_timeout(1200); print('guest',G.evaluate("[__h.voy.serve.on,__h.voy.view]")); full('guest'); M.click('.tkp .go >> nth=6'); adv(4); M.wait_for_timeout(1500); print('be',G.evaluate("[__h.voy.serve.a?.id,__h.voy.serve.want?.id]"),M.evaluate("[__live.S.m.id,document.querySelector('#toast').textContent]"))
    M.evaluate("()=>{const f=(__live.P.find(a=>a.duty=='rest'&&a.f!=4)||__live.P.find(a=>a.duty!='on'));window.__f=f.id;document.body.insertAdjacentHTML('beforeend',`<button id=zz data-be=\"${f.id}\">x</button>`);document.querySelector('#zz').click()}"); adv(6); M.wait_for_timeout(1500); full('free'); print(M.evaluate("[__f,__live.S.m.of]")); 
    if M.query_selector('[data-pk]'): M.click('[data-pk] >> nth=0'); adv(3); M.wait_for_timeout(1200); print('picked',M.evaluate("[__live.S.m.t,__live.S.m.pk,__live.S.m.how]"))
    M.set_viewport_size({'width':1440,'height':900}); M.click('nav [data-t=crew]'); adv(4); M.wait_for_timeout(1800); M.screenshot(path='s/v_wide.jpg',type='jpeg',quality=84); M.click('nav [data-t=ship]'); M.wait_for_timeout(1200); M.screenshot(path='s/v_wide2.jpg',type='jpeg',quality=84); b.close()
