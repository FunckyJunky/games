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
    await g.evaluate("zm.playGame()");await g.wait_for_function("zm.get().mode=='play'&&zm.BK().pl&&!zm.BK().load");await st(3)
    await g.evaluate("async()=>{await zm.chapter(1,0,20);zm.playMode()}");await st(1)
    await g.tap('#bMenu');await st(.2);await g.evaluate("[...document.querySelectorAll('#mlist button')].at(-1).click()");await st(3.5);print(await g.evaluate("[zm.get().mode,document.getElementById('pl').textContent]"))
    await g.reload();await g.wait_for_function('window.zm&&zm.get().ready');await g.evaluate("window.TEST=1");await g.tap('#bPlay');await g.wait_for_function("zm.get().mode=='play'&&zm.BK().pl&&!zm.BK().load");await st(2.5);await snap('verder');print(await g.evaluate("[zm.get().mode,zm.BK().ch,zm.BK().t]"))
def sheet():
    n=len(ims);c=1;R=(n+c-1)//c;k=.42 if L else .46;w,h=int(W*k*(1 if not L else 1)),int(Hh*k);S=Image.new('RGB',(c*w,R*h));[S.paste(m.resize((w,h),Image.LANCZOS),((i%c)*w,(i//c)*h)) for i,m in enumerate(ims)];S.save(f'/home/claude/st/{G}/co.jpg',quality=86);[m.save(f'/tmp/s_{G}{L}_{i}.jpg') for i,m in enumerate(ims)]
try:asyncio.run(main())
finally:sheet()
