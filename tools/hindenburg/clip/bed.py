import sys; from seq import *
up=int(sys.argv[1])
with sync_playwright() as p:
    b,pg=start(p,360,360,8,14,'land'); pg.evaluate("async()=>{const m=await import('./js/humans.js');m.people.on=true;await m.people.load(__h.renderer)}"); 
    r=pg.evaluate("""up=>{const v=__h.voy,C=v.crew,a=C.list.find(a=>a.bed.x&&!!a.bed.up==!!up&&a.p.y>4&&a.bed.p.x<200);window.A=a;v.setView("who",a);for(const b of C.list)if(b!=a&&b.home.distanceTo(a.home)<2.2){C.place(b,new a.p.constructor(190,4.5,0));b.hide=1}C.place(a,a.home,a.bed.yaw+3.14);a.duty='sleep';a.eve=a.team=a.meet=null;C.sleep(a);return [a.id,a.home.toArray(),a.bed.p.toArray(),a.bed.x,a.bed.yaw]}""",up); print(r); h,q=r[1],r[2]; s=1 if h[2]>0 else -1; R=[]
    cam=[h[0]-r[3]*.1,h[1]+1.5,s*.75]; tg=[q[0]+(h[0]-q[0])*.4,h[1]+.8,s*2.4]
    def sh(n,dt):
        for i in range(n):
            for k in range(round(dt/.03333)): pg.evaluate("c=>{F.cam(...c);A.duty='sleep';__h.tick(.03333)}",[cam,tg,80])
            pg.evaluate("c=>F.cam(...c)",[cam,tg,80]); R.append(cv2.convertScaleAbs(grab(pg),alpha=1.1,beta=0))
    sh(1,2); sh(5,.55); sh(8,.3); sh(3,1.5)
    print(pg.evaluate("[A.way,A.op?.k,A.bk,A.down&&1,A.p.toArray()]"))
    sh(1,3); pg.evaluate("()=>{const C=__h.voy.crew;C.rise(A);C.stop(A);C.way(A,'stretch',3)}"); sh(7,.27); print(pg.evaluate("[A.way,A.op?.k,A.upT]"))
    sheet(R,6,sys.argv[2]); b.close()
