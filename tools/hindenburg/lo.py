# the owner's orders from the phone: game and phone in one browser. pictures s/lo_*.jpg
import re
src=open('/home/claude/test/lv.py').read(); i=src.index("    M=page('live/#'+code"); j=src.index("    G=page('?test=1'")
exec(src[:src.index("with sync_playwright()")]); body=src[src.index("with sync_playwright()"):i]
body=re.sub(r"G\.evaluate\(f\"__h\.voyage\(null.*?\"\); ","G.evaluate('__h.voyage()'); G.wait_for_function('__h.voy&&__h.voy.owner'); G.wait_for_timeout(300); G.evaluate('__h.voy.jump(8)'); G.wait_for_timeout(200); G.evaluate(\"__h.voy.setView('walk')\"); ",body)
body=body.replace("G.evaluate(BOT)","G.evaluate(\"window.BT={n:0,log:[],mode:'idle'};window.botStep=()=>{}\")")
body+='''
    M=page('live/#'+code,390,844); M.wait_for_timeout(1500); adv(20); M.wait_for_timeout(2600)
    st=lambda t:print(t,G.evaluate("(()=>{const O=__h.voy.owner;return JSON.stringify([O.now(),O.reply,O.job&&O.job.k,__h.voy.altT])})()"),flush=True)
    full=lambda n:(M.wait_for_timeout(1300),M.screenshot(path=f's/lo_{n}.jpg',type='jpeg',quality=82,full_page=True))
    full('me'); M.click('[data-ow^="alt:3"]'); adv(4); M.wait_for_timeout(1500); st('higher'); full('job'); G.evaluate("__h.voy.owner.order('alt',900)"); adv(4); M.wait_for_timeout(1500); full('ask'); M.click('[data-ow="ans:0"]'); adv(4); M.wait_for_timeout(1000); st('answered')
    M.click('[data-map]'); M.wait_for_timeout(900); M.screenshot(path='s/lo_map.jpg',type='jpeg',quality=85); M.fill('#wm input','Rio de Janeiro'); M.press('#wm input','Enter'); M.wait_for_timeout(400); M.click('#wm [data-p=go]'); adv(4); M.wait_for_timeout(3600); M.screenshot(path='s/lo_plan.jpg',type='jpeg',quality=85); M.click('#wm [data-g]'); adv(36); M.wait_for_timeout(1500); st('rio'); full('way'); M.set_viewport_size({'width':1440,'height':900}); M.click('[data-map]'); M.wait_for_timeout(900); M.screenshot(path='s/lo_wide.jpg',type='jpeg',quality=85); b.close()
'''
exec(body)
