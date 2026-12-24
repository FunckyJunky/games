from vy import *
with sync_playwright() as p:
    b,pg=start(p,900,560); err=[]; pg.on('pageerror',lambda e:err.append(str(e)[:300])); J=pg.evaluate
    J("()=>{__h.voy.jump(9)}"); pg.wait_for_timeout(300)
    J("""()=>{const v=__h.voy;v.setView('walk');for(const a of v.crew.list)if(a.n%5!=2){v.crew.place(a,a.home);a.team={S:[],T:[]};a.bedN=a.n%3;a.snap=true;a.ops.push({k:'lie',s:1e9})}for(let i=0;i<10;i++)__h.tick(.05)}""")
    ids=J("__h.voy.crew.list.filter(a=>a.down?.lie).map(a=>a.id+' '+a.bed.up+' '+(a.n%6))"); print(len(ids),ids)
    F=[]
    for k in range(6):
        r=J("""k=>{const v=__h.voy,L=v.crew.list.filter(a=>a.down?.lie&&!a.bed.up),a=L[[0,3,6,9,12,14][k]%L.length],c=__h.camera,S=Math.sin(a.yaw),C=Math.cos(a.yaw);__h.me.p.copy(a.home);for(let i=0;i<120;i++)__h.tick(.05);const sx=Math.sign(a.home.x-a.p.x)||1;c.position.set(a.p.x+sx*1.05,a.p.y+1.0,a.p.z+S*0+C*.35);c.lookAt(a.p.x,a.p.y+.05,a.p.z-C*.15);c.fov=78;c.updateProjectionMatrix();c.updateMatrixWorld();__h.draw();return [a.id,a.lay,a.settled,a.inNight,a.d]}""",k); print(r); f=f's/sl{k}.jpg'; pg.screenshot(path=f,type='jpeg'); F.append(f)
    print(err); b.close(); subprocess.run(['montage',*F,'-tile','3x','-geometry','700x+2+2','sheet.jpg'])
