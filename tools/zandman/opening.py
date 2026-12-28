exec(open('/home/claude/book/real.py').read().split('W,HH,tag=')[0])
import subprocess
async def main():
  async with async_playwright() as p:
    b=await p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist'])
    c=await b.new_context(viewport={'width':300,'height':300},device_scale_factor=1.6);g=await c.new_page();g.on('pageerror',lambda e:print('ERR',e.stack[:400]))
    await g.goto(f'http://127.0.0.1:{P}/index.html');await g.add_style_tag(content='#h,#poster,#load,#scrollCue,#bMenu,#bSub,#hint,#cap{visibility:hidden!important}[data-m=poster] #card:not(.big){padding-top:62svh!important}')
    await g.wait_for_function('window.zm&&zm.get().ready',timeout=60000);await g.evaluate("window.TEST=1");LA,E=await g.evaluate('[zm.LA,zm.OPI]');n=int((E-LA)*24);print(LA,E,n)
    while await g.evaluate('zm.pt()')<LA:await g.evaluate(f"zm.step(Math.min(.05,{LA}-zm.pt()+1e-4))")
    f=subprocess.Popen(['ffmpeg','-v','error','-y','-f','image2pipe','-framerate','24','-c:v','mjpeg','-i','-','-vf','scale=240:240:flags=lanczos','-c:v','libx264','-crf','4','-preset','veryfast','-pix_fmt','yuv444p','/tmp/ofk/o.mp4'],stdin=subprocess.PIPE)
    for i in range(n):
        f.stdin.write(await g.screenshot(type='jpeg',quality=95,timeout=90000));await g.evaluate("zm.step(1/24)")
    f.stdin.close();f.wait();await b.close()
asyncio.run(main())
