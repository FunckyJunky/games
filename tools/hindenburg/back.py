# is there a wall right behind every telephone? then: free wall for the kitchen one
from shot import *
with sync_playwright() as p:
    b,pg=open_page(p,500,340)
    print(pg.evaluate("""(async()=>{const h=__h,T=h.THREE,u=performance.getEntriesByType('resource').map(e=>e.name).find(n=>/plant\\.js/.test(n)),{AT}=await import(u),V=T.Vector3,r=new T.Raycaster();h.scene.updateMatrixWorld();h.P.decks.F.visible=true;r.far=1.5;const vis=o=>{for(;o;o=o.parent)if(!o.visible)return false;return true};
    const D=(x,y,z,d)=>{r.set(new V(x,y+22.9,z),d);const k=r.intersectObject(h.scene,true).find(k=>vis(k.object)&&k.object.name!='skin');return k?+k.distance.toFixed(3):9};const out=[];
    const dir={tel1:[1,0],tel3:[1,0],ktel:[0,1],tel2:[0,1]};
    for(const k in dir){const p=AT[k],[a,c]=dir[k],d=new V(a,0,c),g=[];for(const v of [-.18,.22])for(const u of [-.16,.16])g.push(D(p[0]+a*.09+c*u,p[1]+v,p[2]+c*.09+a*u,d));out.push(k+' '+p.map(v=>v.toFixed(2))+' wall behind '+g)}
    const y=-18.5+1.45;for(let x=179.8;x<187.8;x+=.1)out.push('x '+x.toFixed(1)+' kitchen->corridor wall '+[-.25,0,.25].map(v=>D(x,y+v,-1.0,new V(0,0,1))));return out.join('\\n')})()""")); b.close()
