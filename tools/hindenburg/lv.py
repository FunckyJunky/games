# game and second screen in one browser. lv.py [role] : pictures s/v_*.jpg
import sys
from srv import *
import shot
LAB=open('/home/claude/test/fakelab.js').read()
def rt(r):
    if r.request.url.split('?')[0].endswith('/lib/gamelab.js'): return r.fulfill(body=LAB,content_type='text/javascript')
    return route(r)
CLIP=r"""()=>{const o=[],T=[],vw=innerWidth,W=document.createTreeWalker(document.body,4);let n;
const vis=e=>{for(let p=e;p&&p!=document.body;p=p.parentElement){const c=getComputedStyle(p);if(c.display=='none'||c.visibility=='hidden'||p.hidden||(c.position=='fixed'&&p.tagName!='NAV')||p.id=='st'||p.tagName=='HEADER'||p.id=='who')return 0}return 1};
while(n=W.nextNode()){if(!n.data.trim())continue;const e=n.parentElement;if(/SCRIPT|STYLE/.test(e.tagName)||!vis(e))continue;const r=document.createRange();r.selectNodeContents(n);for(const b of r.getClientRects())if(b.width>1)T.push([n.data.trim().slice(0,28),b,e])}
for(const[t,b,e]of T){let scr=0;for(let p=e;p&&p!=document.body;p=p.parentElement){const c=getComputedStyle(p),q=p.getBoundingClientRect();if(/auto|scroll/.test(c.overflowX)&&p.scrollWidth>p.clientWidth+1){scr=1;if(p.className=='seg')o.push('SEG '+p.innerText.replace(/\n/g,'|'));break}if(c.overflowX=='hidden'&&(b.right>q.right+1||b.left<q.left-1)){o.push('CUT '+t);break}if(p.tagName=='BUTTON'&&(b.right>q.right+1||b.bottom>q.bottom+2)){o.push('OUT '+t);break}}if(!scr&&(b.right>vw+1||b.left<-1))o.push('OFF '+t)}
for(let i=0;i<T.length;i++)if(!T[i][2].closest('nav,#al'))for(let j=i+1;j<T.length;j++){const a=T[i],b=T[j];if(a[2]==b[2]||b[2].closest('nav,#al'))continue;const x=Math.min(a[1].right,b[1].right)-Math.max(a[1].left,b[1].left),y=Math.min(a[1].bottom,b[1].bottom)-Math.max(a[1].top,b[1].top);if(x>3&&y>7)o.push('OVER '+a[0]+' / '+b[0])}
return [...new Set(o)].slice(0,14)}"""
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
    def clip(tag):
        for w in (320,360,390,600,820,1100,1440):
            M.set_viewport_size({'width':w,'height':844}); M.wait_for_timeout(250)
            for t in (['crew'] if tag!='all' else ['me','crew','ship','tasks','story']):
                if tag=='all' and w>=1100 and t=='me': continue
                if tag=='all': M.click(f'nav [data-t={t}]')
                V={'crew':['[data-vw=now]','[data-vw=dep]','[data-vw=wat]','[data-vw=org]'],'ship':['[data-sv=sys]','[data-sv=wx]'],'tasks':['[data-tv=now]','[data-tv=next]','[data-tv=net]','[data-tv=eve]']}.get(t,[''])
                for v in V:
                    if v: M.click(v)
                    M.evaluate("()=>{for(let k=0;k<9;k++){const b=[...document.querySelectorAll('main .dh[aria-expanded=false],main .cr[aria-expanded=false]')].find(b=>b.offsetParent);if(!b)break;b.click()}}")
                    M.wait_for_timeout(200); r=M.evaluate(CLIP)
                    if r: print('CLIP',w,t,v,r)
        M.set_viewport_size({'width':320,'height':700}); M.click('nav [data-t=crew]'); M.click('[data-vw=org]'); M.wait_for_timeout(400); M.screenshot(path='s/v_320.jpg',type='jpeg'); print('clip done')
    if len(sys.argv)>2: M.evaluate("__live.S.od={}"); full('me'); clip('all'); b.close(); sys.exit()
    for t in ['crew','ship','tasks','story']:
        M.click(f'nav [data-t={t}]'); adv(4); M.wait_for_timeout(1500); full(t)
    M.click('nav [data-t=crew]'); M.click('[data-vw=wat]'); full('wat'); M.click('[data-vw=now]'); M.click('nav [data-t=ship]'); M.click('[data-sv=sys]'); full('sys'); M.click('[data-sv=wx]'); full('wx')
    M.click('nav [data-t=crew]'); M.click('[data-vw=dep]'); full('dep'); M.click('.cnt [data-f=chill]'); M.wait_for_timeout(500); full('chill'); M.click('#crew .m1 >> nth=2'); M.wait_for_timeout(1200); M.screenshot(path='s/v_who.jpg',type='jpeg',quality=82)
    G.evaluate("()=>{const s=__h.voy.serve;s.owe(['engines'],1.2,'Engine readings: your part')}"); G.evaluate("__h.voy.el+=.35"); adv(6); M.keyboard.press('Escape'); M.click('nav [data-t=tasks]'); M.wait_for_timeout(1500); M.screenshot(path='s/v_alarm.jpg',type='jpeg'); M.click('#al'); full('woe'); st()
    # change person from the phone, be a guest, choose an offer
    M.evaluate("document.querySelector('[data-be=\"\"]').click()"); adv(3); M.wait_for_timeout(1500); M.click('nav [data-t=crew]'); M.wait_for_timeout(600); print('take',M.evaluate("(()=>{const b=document.querySelectorAll('#crew .crw [data-be]')[1];b.click();return b.dataset.be})()")); adv(4); M.wait_for_timeout(1200); print(G.evaluate('__h.voy.serve.phone().id')); M.evaluate("document.querySelector('[data-be=\"\"]').click()"); adv(3); M.wait_for_timeout(1200); print('guest',G.evaluate("[__h.voy.serve.on,__h.voy.view]")); full('guest'); M.click('.tkp .go >> nth=6'); adv(4); M.wait_for_timeout(1500); print('be',G.evaluate("[__h.voy.serve.a?.id,__h.voy.serve.want?.id]"),M.evaluate("[__live.S.m.id,document.querySelector('#toast').textContent]"))
    M.evaluate("()=>{const f=(__live.P.find(a=>a.duty=='rest'&&a.f!=4)||__live.P.find(a=>a.duty!='on'));window.__f=f.id;document.body.insertAdjacentHTML('beforeend',`<button id=zz data-be=\"${f.id}\">x</button>`);document.querySelector('#zz').click()}"); adv(6); M.wait_for_timeout(1500); full('free'); print(M.evaluate("[__f,__live.S.m.of]")); 
    if M.query_selector('[data-pk]'): M.click('[data-pk] >> nth=0'); adv(3); M.wait_for_timeout(1200); print('picked',M.evaluate("[__live.S.m.t,__live.S.m.pk,__live.S.m.how]"))
    M.set_viewport_size({'width':1440,'height':900}); M.click('nav [data-t=crew]'); adv(4); M.wait_for_timeout(1800); M.screenshot(path='s/v_wide.jpg',type='jpeg',quality=84); M.click('nav [data-t=ship]'); M.wait_for_timeout(1200); M.screenshot(path='s/v_wide2.jpg',type='jpeg',quality=84); b.close()
