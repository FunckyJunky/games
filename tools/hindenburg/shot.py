import sys,re,os,json
from playwright.sync_api import sync_playwright
ROOT='/home/claude/games/public'; NM='/home/claude/test/node_modules/three/'
MT={'js':'text/javascript','html':'text/html','woff2':'font/woff2','png':'image/png','json':'application/json'}
def route(r):
    u=r.request.url.split('?')[0]
    if 'jsdelivr' in u: p=NM+u.split('three@0.187.0/')[1]
    elif u.startswith('http://local/'): p=ROOT+u[12:]; p=p+'index.html' if p.endswith('/') else p
    else: return r.abort()
    if not os.path.isfile(p): return r.fulfill(status=404,body='')
    r.fulfill(body=open(p,'rb').read(),content_type=MT.get(p.rsplit('.',1)[-1],'text/plain'))
def open_page(p,w=1280,h=720,mobile=False):
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist'])
    c=b.new_context(viewport={'width':w,'height':h},has_touch=mobile,is_mobile=mobile); pg=c.new_page(); pg.set_default_timeout(300000)
    pg.on('console',lambda m: print('LOG',m.type,m.text[:400]) if m.type in('error','warning') and 'GL Driver' not in m.text and 'Material' not in m.text else None); pg.on('pageerror',lambda e: print('ERR',str(e)[:600]))
    pg.route('**/*',route); pg.goto('http://local/hindenburg/?test=1'); pg.wait_for_function('document.body.dataset.ready||document.querySelector("#loadT")?.textContent.includes("could not")',timeout=60000); return b,pg
if __name__=='__main__':
    out='/home/claude/test/s'; os.makedirs(out,exist_ok=True)
    with sync_playwright() as p:
        b,pg=open_page(p)
        if not pg.evaluate('!!window.__h'): print(pg.inner_text('#loadT')); sys.exit(1)
        pg.evaluate("__h.S.seen=true"); pg.evaluate("document.body.classList.add('clean')")
        for a in sys.argv[1:]:
            n,_,js=a.partition('=')
            pg.evaluate("(async()=>{"+(js or f"__h.jump(__h.PLACES.findIndex(p=>p.id=='{n}'))")+";__h.relight();__h.frame(30)})()")
            pg.screenshot(path=f'{out}/{n}.jpg',type='jpeg',quality=82)
        print(pg.evaluate("({ms:__h.ms|0,tri:__h.renderer.info.render.triangles,calls:__h.renderer.info.render.calls,geo:__h.renderer.info.memory})"))
        b.close()
