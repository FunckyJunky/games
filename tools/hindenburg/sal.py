from shot import *
with sync_playwright() as p:
    b,pg=open_page(p,500,340); pg.evaluate("__h.S.seen=true;__h.setMode('walk')")
    for x in (168,192):
        pg.evaluate(f"(()=>{{const m=__h.me;m.p.set({x},__h.keelY({x})+22.9,0);__h.settle()}})()"); pg.evaluate("__h.setNext(__h.PLACES.find(p=>p.id=='lounge'))"); pg.wait_for_timeout(600)
        print(x,pg.evaluate("""(()=>{const h=__h,m=h.me;let k=0;for(;k<4000;k++){const R=h.mapRoute();if(!R)return (h.dest?'no route at ':'arrived, line gone, at ')+m.p.toArray();const q=R.find((p,i)=>i>0&&Math.hypot(p.x-m.p.x,p.z-m.p.z)>.35)||R.at(-1),d=Math.hypot(R.at(-1).x-m.p.x,R.at(-1).z-m.p.z);if(d<1.2&&m.p.y>6.5)return 'reached the lounge after '+(k*.03).toFixed(0)+' s, y '+m.p.y.toFixed(2);m.yaw=Math.atan2(q.z-m.p.z,q.x-m.p.x);h.keys.KeyW=true;h.tick(.03)}return 'stuck '+m.p.toArray().map(v=>v.toFixed(2))})()""")); pg.evaluate("__h.keys.KeyW=false")
    b.close()
