from shot import *
import subprocess
with sync_playwright() as p:
    f=[]
    for w,h in [(1280,640),(390,780),(844,390)]:
        b,pg=open_page(p,w,h); pg.screenshot(path=f's/u{w}a.png'); pg.evaluate("document.querySelector('#tPeople').click()"); pg.wait_for_timeout(300); pg.screenshot(path=f's/u{w}b.png')
        pg.evaluate("document.querySelectorAll('[data-r]')[4].click();__h.frame(20)"); pg.wait_for_timeout(300); pg.screenshot(path=f's/u{w}c.png'); f+=[f's/u{w}{k}.png' for k in 'abc']
        if w==1280:
            pg.evaluate("__h.enter();__h.keys;window.dispatchEvent(new KeyboardEvent('keydown',{code:'KeyE'}));document.dispatchEvent(new KeyboardEvent('keydown',{code:'KeyE'}));__h.frame(3)"); pg.wait_for_timeout(500); pg.screenshot(path='s/ue.png'); f+=['s/ue.png']; print(pg.evaluate("[__h.renderer.info.memory.geometries,document.querySelector('#keys').hidden,document.querySelector('#keys').innerText]"))
        b.close()
    subprocess.run(['montage',*f,'-tile','4x','-geometry','620x420+4+4','sh3.jpg'])
