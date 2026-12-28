import asyncio,http.server,threading
from playwright.async_api import async_playwright
class Q(http.server.SimpleHTTPRequestHandler):
    def __init__(s,*a,**k):super().__init__(*a,directory='/home/claude/books/dist',**k)
    def log_message(s,*a):pass
s=http.server.ThreadingHTTPServer(('127.0.0.1',0),Q);P=s.server_port;threading.Thread(target=s.serve_forever,daemon=True).start()
async def main():
  async with async_playwright() as p:
    for gl in(1,0):
      b=await p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox']+(['--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist'] if gl else ['--disable-gpu','--disable-3d-apis']))
      c=await b.new_context(viewport={'width':390,'height':844},has_touch=True,is_mobile=True);g=await c.new_page();g.on('pageerror',lambda e:print('ERR',str(e)[:300]))
      await g.add_init_script('window.TEST=1');await g.goto(f'http://127.0.0.1:{P}/index.html')
      if not gl:
        await g.wait_for_timeout(1500);print('no gl:',await g.evaluate('[document.body.className,document.getElementById("list").innerText.replace(/\\n+/g," / ")]'));await g.screenshot(path='/tmp/plain.png');continue
      await g.wait_for_function('window.shelf',timeout=180000);S=lambda t:g.evaluate('t=>{for(let i=0;i<t*30;i++)shelf.step(1/30);shelf.draw()}',t);await S(4)
      sel=lambda:g.evaluate('shelf.books.filter(e=>e.pick>.5).map(e=>e.b.id)')
      for i in range(5):
        x,y=await g.evaluate('i=>shelf.xy(i)',i);await g.touchscreen.tap(x+(8 if i%2 else -7),y);await S(1.5);print(i,await sel());await g.touchscreen.tap(12,800);await S(1.2);print('  back',await sel())
      x,y=await g.evaluate('shelf.xy(2)');await g.touchscreen.tap(x,y);await S(1.5);await g.wait_for_timeout(700);await g.touchscreen.tap(195,790);await S(2.4);await g.wait_for_timeout(800);print(g.url);await b.close()
asyncio.run(main())
