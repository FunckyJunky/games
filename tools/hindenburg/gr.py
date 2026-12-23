from shot import *
with sync_playwright() as p:
    b,pg=open_page(p,400,300)
    print(pg.evaluate("""(async()=>{const h=__h,u=performance.getEntriesByType('resource').map(e=>e.name).find(n=>/car\\.js/.test(n)),{drives}=await import(u),{PARTS}=await import(u.replace('car.js','core.js'));const o=[];for(const v of [0,8,-15]){h.ST.ruT=h.ST.ru=v;h.ST.elT=h.ST.el=v;for(let i=0;i<60;i++)h.tick(.05);o.push(drives.map(d=>d.id+' wheel '+PARTS[d.id].g.rotation.x.toFixed(2)+' gear '+PARTS[d.gear].g.rotation.x.toFixed(2)).join(', ')+' shackles '+PARTS.chS0.g.position.x.toFixed(2)+' '+PARTS.chS1.g.position.x.toFixed(2))}return o})()""")); b.close()
