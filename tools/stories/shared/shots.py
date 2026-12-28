import sys,os,asyncio,http.server,threading,io,json
from playwright.async_api import async_playwright
from PIL import Image,ImageDraw
G=os.environ['G'];L=int(os.environ.get('L',0));W,Hh=(844,390) if L else (390,844)
class H(http.server.SimpleHTTPRequestHandler):
    def __init__(s,*a,**k):super().__init__(*a,directory=f'/home/claude/st/{G}/dist',**k)
    def log_message(s,*a):pass
s=http.server.ThreadingHTTPServer(('127.0.0.1',0),H);P=s.server_port;threading.Thread(target=s.serve_forever,daemon=True).start()
ims=[]
async def main():
  async with async_playwright() as p:
    b=await p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist','--autoplay-policy=no-user-gesture-required'])
    c=await b.new_context(viewport={'width':W,'height':Hh},device_scale_factor=1,has_touch=True,is_mobile=True);g=await c.new_page()
    g.on('pageerror',lambda e:print('ERR',e.stack[:700]));g.on('console',lambda m:print('C',m.text[:500]) if m.type=='error' and '404' not in m.text else 0)
    async def snap(n):
        im=Image.open(io.BytesIO(await g.screenshot(type='jpeg',quality=85))).convert('RGB');ImageDraw.Draw(im).text((4,Hh-14),n,fill=(255,80,80));ims.append(im)
    st=lambda t,d=.05:g.evaluate("async([t,d])=>{for(let k=0;k<t/d;k++){zm.step(d);if(zm.BK()&&zm.BK().load)await new Promise(r=>setTimeout(r,60))}}",[t,d])
    await g.goto(f'http://127.0.0.1:{P}/index.html');await g.wait_for_function('window.zm&&zm.get().ready',timeout=60000)
    await g.evaluate("window.TEST=1");await g.wait_for_timeout(200);await g.evaluate('zm.pt(0)')
    opl=await g.evaluate('zm.OPL()')
    for t in(1.6,3.6,4.3,5.2,6.2):
        await g.evaluate('v=>zm.pt(v)',t-.5);await st(.5);await snap(f'opening {t}')
    await g.evaluate('v=>zm.pt(v)',opl-.6);await st(1.5);await snap('sluit');await st(1.2);await snap('logo in');await st(1.5);await snap('Play')
    await g.tap('#bPlay');await g.wait_for_function("zm.get().mode=='play'&&zm.BK().pl&&!zm.BK().load");await st(.8);await snap('door logo');await st(3);await snap('begin')
    print('eerste',await g.evaluate("[zm.get(),zm.BK().wait&&zm.BK().wait.k,zm.BK().t,store_=localStorage.length,document.getElementById('bAct').className]"))
    await g.tap('#bMenu');await st(.3);await snap('menu');await g.keyboard.press('Escape');await st(.2)
    # each play moment, as it looks when it starts and two seconds on
    ms=await g.evaluate("()=>{const o=[];zm.BOOK().ch.forEach((C,c)=>C.segs.forEach((S,s)=>S.ev.forEach((e,i)=>{if(e[1][0]=='wait')o.push([c,s,e[0],e[1].slice(1,3)])})));return o}")
    for c_,s_,t,k in ms:
        await g.evaluate("async a=>{await zm.chapter(a[0],a[1],Math.max(0,a[2]-.6));zm.playMode();}",[c_,s_,t]);await g.evaluate("window.FAST=1");await g.evaluate("async()=>{for(let i=0;i<60&&!zm.BK().wait;i++){zm.step(.04);if(zm.BK().load)await new Promise(r=>setTimeout(r,60))}window.FAST=0}");await st(1.6);w=await g.evaluate("zm.BK().wait&&[zm.BK().wait.k,zm.BK().wait.l]");await snap(f'{k} {w}')
        if w:
            if w[0]=='hold':await g.evaluate("zm.key.a=1")
            elif w[0]=='tap':await g.evaluate("zm.hit.a=1")
            elif w[0] in('go','fly'):await g.evaluate("zm.key.up=1")
            n=0
            while n<30 and await g.evaluate("!!zm.BK().wait"):
                if w[0] in('go','find'):await g.evaluate('''()=>{const w=zm.BK().wait,c=zm.cam;if(!w)return;const f=w.k=='find',x=+w.a[1]-c.x,z=f?+w.a[3]-c.z:+w.a[2]-c.z;c.yaw=Math.atan2(x,z);zm.key.up=1}''')
                await st(.5);n+=1
                if n==3:await snap('  +1.5 s')
                if w[0]=='tap':await g.evaluate("zm.hit.a=1")
                if w[0]=='fly' and n==4:await g.evaluate("zm.key.up=0")
            await g.evaluate("zm.key.a=0;zm.key.up=0;zm.hit.a=0");print(k,w,'klaar na',n*.5);await g.evaluate('window.FAST=1');await st(1.2);await g.evaluate('window.FAST=0');await snap('  daarna')
    await g.evaluate("async()=>{const c=zm.BOOK().ch.length-1,s=zm.BOOK().ch[c].segs.length-1;await zm.chapter(c,s,zm.BOOK().ch[c].segs[s].d-1);zm.playMode();zm.BK().wait=null;window.FAST=0;zm.BK().ei=1e9;zm.BK().t=zm.BOOK().ch[c].segs[s].d+.1}")
    await g.evaluate("async()=>{for(let i=0;i<200&&!(zm.BK()&&zm.BK().ask);i++){zm.step(.04);await new Promise(r=>setTimeout(r,40))}window.FAST=0}");await st(1);await snap('vraag');print('vraag',await g.evaluate("[!!(zm.BK()&&zm.BK().ask),zm.BK()&&zm.BK().t]"));await g.evaluate("window.FAST=0")
    await g.tap('#bcI',timeout=3000);await st(2.5);await snap('na keuze');await st(3);await snap('einde');await st(5);await snap('einde 2');print(await g.evaluate("[zm.get().mode,zm.snd()]"));await g.tap('#cI');await st(4);await snap('opnieuw');print(await g.evaluate("[zm.get().mode,zm.BK().ch]"))
def sheet():
    n=len(ims);c=5 if L else 10;R=(n+c-1)//c;k=.42 if L else .46;w,h=int(W*k*(1 if not L else 1)),int(Hh*k);S=Image.new('RGB',(c*w,R*h));[S.paste(m.resize((w,h),Image.LANCZOS),((i%c)*w,(i//c)*h)) for i,m in enumerate(ims)];S.save(f'/home/claude/st/{G}/s{L}.jpg',quality=86);[m.save(f'/tmp/s_{G}{L}_{i}.jpg') for i,m in enumerate(ims)]
try:asyncio.run(main())
finally:sheet()
