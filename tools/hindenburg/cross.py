# furniture, fittings and pipes that cross a wall: triangles with corners on both sides of a wall's middle plane, inside the wall's own rectangle
from shot import *
JS='''(()=>{const h=__h,T=h.THREE,W=h.solids.filter(s=>Math.min(s[1]-s[0],s[3]-s[2])<.12&&s[5]-s[4]>1.6&&Math.max(s[1]-s[0],s[3]-s[2])>.12&&s[4]>2);
const v=[0,1,2].map(()=>new T.Vector3()),out={};h.scene.updateMatrixWorld(true);
const wallM=/^(wallA|wallB|wallM|fabric|navy|pig|dado|ceil|carpet|ribs|lino|kfloor|white|greyW|canvas|canvasW|beigeW|batten|plank|girder|blue|alu|gm|gmd|cell|skin|podskin|wire|lamp|kit)$/;
h.scene.traverse(o=>{if(!o.isMesh||!o.geometry?.attributes?.position||o.isInstancedMesh)return;let g=o.parent?.name||'';if(!/furn|prop|deck|keel|look|glassw|car/.test(g))return;const m=o.material.name||'';const inFur=/furn|prop/.test(g);if(!inFur&&wallM.test(m))return;
const P=o.geometry.attributes.position,I=o.geometry.index,n=I?I.count:P.count;for(let i=0;i<n;i+=3){for(let q=0;q<3;q++)v[q].fromBufferAttribute(P,I?I.getX(i+q):i+q).applyMatrix4(o.matrixWorld);const x0=Math.min(v[0].x,v[1].x,v[2].x),x1=Math.max(v[0].x,v[1].x,v[2].x),y0=Math.min(v[0].y,v[1].y,v[2].y),y1=Math.max(v[0].y,v[1].y,v[2].y),z0=Math.min(v[0].z,v[1].z,v[2].z),z1=Math.max(v[0].z,v[1].z,v[2].z);
for(const s of W){if(x1<s[0]||x0>s[1]||z1<s[2]||z0>s[3]||y1<s[4]+.03||y0>s[5])continue;const ax=s[1]-s[0]<s[3]-s[2];const c=ax?(s[0]+s[1])/2:(s[2]+s[3])/2,a=ax?x0:z0,b=ax?x1:z1;if(a<c-.012&&b>c+.012){const k=g+':'+m+' wall '+(ax?'x':'z')+'='+c.toFixed(2)+' @'+(ax?((z0+z1)/2).toFixed(0):((x0+x1)/2).toFixed(0));const r=out[k]||(out[k]={n:0,lo:9,hi:-9,p:[(x0+x1)/2,(y0+y1)/2-22.9,(z0+z1)/2].map(v=>+v.toFixed(2))});r.n++;r.lo=Math.min(r.lo,a-c);r.hi=Math.max(r.hi,b-c)}}}});
return Object.entries(out).map(([k,r])=>[k,r.n,+r.lo.toFixed(2),+r.hi.toFixed(2),r.p.join(' ')]).sort((a,b)=>Math.min(-b[2],b[3])-Math.min(-a[2],a[3]))})()'''
with sync_playwright() as p:
    b,pg=open_page(p); pg.set_default_timeout(500000); r=pg.evaluate(JS); print(len(r)); [print(*x) for x in r[:110]]; b.close()
