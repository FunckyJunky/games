# every point of the Systems view: how far is the nearest real thing, and what is it?
from shot import *
with sync_playwright() as p:
    b,pg=open_page(p,500,340)
    print(pg.evaluate("""(()=>{const h=__h,T=h.THREE,r=new T.Raycaster();h.setLayer('sys');const N=h.sys.N;h.setLayer('skin');h.scene.updateMatrixWorld();const D=[];for(const x of [-1,0,1])for(const y of [-1,0,1])for(const z of [-1,0,1])if(x||y||z)D.push(new T.Vector3(x,y,z).normalize());const out=[];
    for(const q of Object.values(N)){const o=new T.Vector3(q.p.x,q.p.y+22.9,q.p.z);let best=9,w='';for(const d of D){r.set(o,d);r.far=1.2;const k=r.intersectObject(h.scene,true).find(k=>k.object.visible&&!/^(skin|cells|hall)/.test(k.object.name));if(k&&k.distance<best){best=k.distance;w=k.object.name}}out.push([best,q.id+' | '+q.n+' | '+q.p.toArray().map(v=>v.toFixed(1))+' | '+best.toFixed(2)+' '+w])}return out.filter(a=>!/^(cell|gnd)/.test(a[1])).sort((a,b)=>b[0]-a[0]).map(a=>a[1]).join('\\n')})()""")); b.close()
