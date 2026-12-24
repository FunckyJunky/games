from srv import *
with sync_playwright() as p:
    b,pg=open_page(p,1280,760); pg.wait_for_timeout(500)
    pg.evaluate("window.__r=null;void __h.ask().then(r=>{window.__r=r})"); pg.wait_for_timeout(1500); pg.screenshot(path='s/ui1.jpg',type='jpeg',quality=85)
    pg.click('#goR'); pg.wait_for_timeout(700); pg.click('#roleL button[data-r="Krenz"]'); pg.wait_for_timeout(300); pg.screenshot(path='s/ui2.jpg',type='jpeg',quality=85)
    print(pg.evaluate("document.querySelector('#roleC').innerText.slice(0,900)+' | H '+document.querySelector('#start').scrollHeight"))
    pg.set_viewport_size({'width':1024,'height':640}); pg.wait_for_timeout(300); pg.screenshot(path='s/ui3.jpg',type='jpeg',quality=85)
    pg.set_viewport_size({'width':1280,'height':760}); pg.click('#roleC button[data-from="way"]'); pg.wait_for_timeout(600); print('R',pg.evaluate("JSON.stringify(window.__r)"))
    pg.evaluate("r=>__h.voyage(null,r.role)",{'role':{'id':'Steffen','from':'way'}}); pg.wait_for_timeout(300); pg.evaluate(BOT); r=go(pg,75,200,False); print(r['task']); pic(pg,'ui4')
    pg.keyboard.press('KeyG'); pg.wait_for_timeout(700); pg.screenshot(path='s/ui5.jpg',type='jpeg',quality=85)
    b.close()
