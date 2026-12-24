# the first question: is it asked before loading, and does each answer lead where it should
import shot
from shot import *
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist'])
    c=b.new_context(viewport={'width':900,'height':600}); pg=c.new_page(); err=[]; pg.on('pageerror',lambda e:err.append(str(e)[:300])); pg.route('**/*',shot.route)
    U='http://local/hindenburg/?test=1&ask=1'
    for step in ('explore','new','saved'):
        pg.goto(U); pg.wait_for_selector('#goV',state='visible',timeout=30000); print(step,'asked; loaded yet?',pg.evaluate("!!document.body.dataset.ready"),pg.evaluate("localStorage['hindenburg.saves']?JSON.parse(localStorage['hindenburg.saves']).length:0"))
        if step=='explore': pg.click('#goE')
        else:
            pg.click('#goV'); pg.wait_for_timeout(300)
            if step=='saved': print(pg.evaluate("document.querySelector('#startL').innerText")[:120].replace('\n',' | ')); pg.click('#startL button')
        pg.wait_for_function('document.body.dataset.ready',timeout=60000)
        if step!='explore': pg.wait_for_function('window.__h.voy',timeout=30000); pg.wait_for_timeout(500)
        print('   ->',pg.evaluate("[!!__h.voy,__h.voy?.phase,__h.voy?.game?.name,__h.voy?.el,document.querySelector('#start').hidden]"))
        if step=='new': pg.evaluate("()=>{__h.voy.jump(9)}"); pg.wait_for_timeout(600); print('saved bytes',pg.evaluate("()=>{for(let i=0;i<160;i++)__h.tick(.05);__h.voy.keep(1);return localStorage['hindenburg.saves']?.length}"))
    print(err); b.close()
