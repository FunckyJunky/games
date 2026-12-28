# shot.py WxH out.jpg "js;..." seconds...  : pictures at moments, laid side by side
import sys,asyncio,http.server,threading,io
from playwright.async_api import async_playwright
from PIL import Image
W,H=map(int,sys.argv[1].split('x'));out=sys.argv[2];acts=sys.argv[3].split('|')
class Q(http.server.SimpleHTTPRequestHandler):
    def __init__(s,*a,**k):super().__init__(*a,directory='/home/claude/books/dist',**k)
    def log_message(s,*a):pass
s=http.server.ThreadingHTTPServer(('127.0.0.1',0),Q);P=s.server_port;threading.Thread(target=s.serve_forever,daemon=True).start()
async def main():
  async with async_playwright() as p:
    b=await p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist'])
    g=await b.new_page(viewport={'width':W,'height':H},device_scale_factor=1);g.on('pageerror',lambda e:print('ERR',(e.stack or str(e))[:600]));g.on('console',lambda m:print('C',m.text[:400]) if m.type in('error','warning') else 0)
    await g.add_init_script('window.TEST=1');await g.goto(f'http://127.0.0.1:{P}/index.html');await g.wait_for_function('window.shelf||document.body.className',timeout=180000);I=[]
    for a in acts:
        t,js=a.split(':',1);await g.evaluate("([t,js])=>{if(js)eval(js);for(let i=0;i<t*30;i++)shelf.step(1/30);shelf.draw();shelf.draw()}",[float(t),js]);I.append(Image.open(io.BytesIO(await g.screenshot(type='png',timeout=180000))).convert('RGB'))
    r=Image.new('RGB',(W*len(I),H));[r.paste(i,(k*W,0)) for k,i in enumerate(I)];r.save(out,quality=90);print(await g.evaluate('JSON.stringify([shelf.renderer.info.render.triangles,shelf.renderer.info.render.calls,shelf.books.map((_,i)=>shelf.xy(i).map(Math.round))])'));await b.close()
asyncio.run(main())
