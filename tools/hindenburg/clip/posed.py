import sys; from seq import *
# posed.py out  man:spot:way:ang[:d] ...
with sync_playwright() as p:
    b,pg=start(p,420,420,8,4,'land'); R=[]; pg.evaluate("async()=>{const m=await import('./js/humans.js');m.people.on=true;await m.people.load(__h.renderer)}")
    for a in sys.argv[2:]:
        i,s,w,an,*d=a.split(':'); pg.evaluate("""([i,s,w])=>{const v=__h.voy,C=v.crew,a=v.by[i];a.team=a.meet=a.eve=null;const S=C.spot(s);for(const b of C.list)if(b!=a&&S.at&&b.p.distanceTo(S.at)<1.6){C.place(b,b.home);b.hide=1}C.place(a,S.at,S.yaw);C.do(a,s,w,99);v.setView('who',a)}""",[i,s,w])
        for k in range(75): pg.evaluate("__h.tick(.04)")
        R.append(look(pg,i,float(d[0]) if d else 1.6,float(an),float(__import__("os").environ.get("H","1.35")),float(__import__("os").environ.get("L",".85")),62)); print(pg.evaluate("i=>{const a=__h.voy.by[i];return [a.id,a.way,a.op?.k,a.p.toArray()]}",i))
    sheet(R,min(4,len(R)),sys.argv[1]); b.close()
