from vy import *
with sync_playwright() as p:
    b,pg=start(p,900,560); J=pg.evaluate
    J("()=>{__h.voy.jump(8)}"); pg.wait_for_timeout(300)
    J("""()=>{const v=__h.voy;v.setView('walk');for(const a of v.crew.list.slice(0,40)){a.team={S:[],T:[]}};['Huber','Pohl','Reich','Zahn','Kern','Voss','Mai','Graf'].forEach((n,i)=>{const a=v.crew.by[n];a.team={S:[],T:[]};v.crew.stop(a);v.crew.place(a,a.home);const q=v.crew.seatOf('mess',i);console.log(q);a.p.copy(q.stand);v.crew.sit(a,'mess',i,'eat',90)});['Hellwig','Tann','Weill','Albers'].forEach((n,i)=>{const a=v.crew.by[n];a.team={S:[],T:[]};v.crew.stop(a);const q=v.crew.seatOf('omess',i);v.crew.place(a,q.stand);v.crew.sit(a,'omess',i,'eat',90)});for(let i=0;i<240;i++)__h.tick(.05)}""")
    F=[]
    for k,(c,l) in enumerate([("179.2,6.15,-2.1","178.4,5.1,-2.1"),("179.2,6.1,-3.6","179.9,5.0,-3.6"),("186.95,6.2,-1.6","186.95,5.1,-3.1"),("187.0,5.9,-3.1","186.4,5.2,-3.1")]):
        J("()=>{const T=__h.THREE,c=__h.camera;__h.me.p.set(%s-1.6);__h.tick(.05);c.position.set(%s);c.lookAt(%s);c.fov=75;c.updateProjectionMatrix();c.updateMatrixWorld();__h.draw()}"%(c.rsplit(',',2)[0]+',4.4,'+c.rsplit(',',1)[1]+'+0*1' if 0 else c.split(',')[0]+','+'6.0'+'-0,'+c.split(',')[2]+'+1.6',c,l)); f=f's/tb{k}.jpg'; pg.screenshot(path=f,type='jpeg'); F.append(f)
    b.close(); subprocess.run(['montage',*F,'-tile','2x','-geometry','900x+2+2','sheet.jpg'])
