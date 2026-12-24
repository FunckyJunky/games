from vy import *
import shot
with sync_playwright() as p:
    b,pg=start(p,1280,860); err=[]; pg.on('pageerror',lambda e:err.append(str(e)[:300])); J=pg.evaluate
    J("()=>{__h.ask()}"); pg.wait_for_timeout(700); pg.screenshot(path='s/j1.jpg',type='jpeg',quality=88)
    J("()=>{const g=__h.voy.game;__h.voy.jump(8)}"); pg.wait_for_timeout(300)
    J("()=>{const v=__h.voy;for(let i=0;i<60;i++)__h.tick(.05);const g=v.game;for(const k of ['brief','board','check','out'])if(!g.begun.includes(k))g.begun.push(k);for(let i=0;i<4;i++)for(const k of ['brief','board','check'])g.beats.push(k+i);g.far=8;v.setView('outside');__h.tick(.05);__h.draw();const S=['The mountain','The plate','Lunch for the watch','Secrets'];S.forEach((n,i)=>g.seen[n]={ph:8,t:i,h:12+i,el:i,n:1,who:['Maurer','Kern']});for(let i=0;i<4;i++){__h.tick(.05);__h.draw();v.after(document.querySelector('canvas'))}v.keep(1);__h.ask(2)}"); pg.wait_for_timeout(900); pg.screenshot(path='s/j2.jpg',type='jpeg',quality=88); J("document.querySelector('#goB').click()")
    for i,t in enumerate(['ship','story','crew','places','saves']): J("t=>__h.voy.book.open(t)",t); pg.wait_for_timeout(600); pg.screenshot(path=f's/j{i+3}.jpg',type='jpeg',quality=88)
    pg.click('#board [data-t="set"]'); pg.wait_for_timeout(300); pg.screenshot(path='s/j8.jpg',type='jpeg',quality=88)
    pg.set_viewport_size({'width':390,'height':800}); pg.wait_for_timeout(200); pg.screenshot(path='s/k4.jpg',type='jpeg'); pg.click('#set [data-t="ship"]'); pg.wait_for_timeout(500); pg.screenshot(path='s/k2.jpg',type='jpeg'); J("()=>__h.voy.book.open('story')"); pg.wait_for_timeout(400); pg.screenshot(path='s/k3.jpg',type='jpeg'); J("()=>{__h.voy.book.close();__h.ask()}"); pg.wait_for_timeout(400); pg.screenshot(path='s/k1.jpg',type='jpeg')
    print(err); b.close(); subprocess.run('montage s/j1.jpg s/j2.jpg s/j3.jpg s/j4.jpg -tile 2x -geometry 1000x+4+4 sheet.jpg; montage s/j5.jpg s/j6.jpg s/j7.jpg s/j8.jpg -tile 2x -geometry 1000x+4+4 sheet2.jpg; montage s/k?.jpg -tile 4x -geometry +4+4 sheet3.jpg',shell=True)
