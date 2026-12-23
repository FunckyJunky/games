from shot import *
import subprocess,sys
V=[('gonS',204.5,3.8,0,206,2.5,9),('gonP',204.5,3.8,0,206,2.5,-9),('gonF',204.5,3.8,0,215,3,3),('gonB',204.5,3,0,204,.6,1),('finS',30,9,0,30,8,22),('finP',30,9,0,30,8,-22),('belly1',180.5,4,0,180.5,.6,.01),('sideS',180,9,12,180,8,30),('sideP',180,9,-12,180,8,-30),('mid',110,8,0,110,2,34),('midP',110,8,0,110,2,-34),('bow',225,14,0,232,4,24),('tailT',35,35,0,40,60,30),('top',130,40,0,130,95,1),('podS',141.5,12,19,144,12,27),('podP',93,6,-15,96,6,-23)]
with sync_playwright() as p:
    b,pg=open_page(p,960,600); pg.add_style_tag(content='#top,#tools,#dock,#hint{display:none!important}')
    pg.evaluate("""(()=>{const h=__h,T=h.THREE;h.jump(h.PLACES.findIndex(p=>p.id=='name'));const W=new T.MeshBasicMaterial({color:'#c8c8c8',side:2}),R=new T.MeshBasicMaterial({color:'#ff0000',side:2}),N={};const pal=['#ff0000','#ff00ff','#ff8800','#00a000','#0000ff','#00c8c8','#a05000','#ffff00'];let ship=h.P.skin.parent;h.scene.children.forEach(c=>{if(c!==ship&&!c.isLight)c.visible=false});
     h.scene.background=new T.Color('#fff');const okG=/^(skin|bands|hoods|fins|pod|strut|tail|letters|hinge|slide|luik|rope|prop|engine)/;const okCar=/^(gshell|podskin|carglass|glass|rubber|steel|timber|cast)$/;window.__cols={};
     ship.traverse(o=>{if(!o.isMesh)return;let g='',q=o;while(q&&q!==ship){g=q.name||g;q=q.parent}const pn=o.parent.name||g,m=o.material.name||'';let ok=okG.test(pn)||okG.test(g)&&g!='';if(pn=='car'||g=='car')ok=okCar.test(m);if(pn.startsWith('engine'))ok=false;if(pn=='carglass')ok=true;if(ok)o.material=W;else{const k=pn+':'+m;const c=N[pn]||(N[pn]=new T.MeshBasicMaterial({color:pal[Object.keys(N).length%8],side:2}));__cols[pn]=c.color.getHexString();o.material=c}o.visible=true});h.S.lock=1})()""")
    print(pg.evaluate("__cols")); f=[]
    for n,*v in V:
        t=','.join(map(str,v[:3]));c=','.join(map(str,v[3:])); pg.evaluate(f"(()=>{{const h=__h;h.camera.position.set({c});h.camera.lookAt({t});h.camera.near=.2;h.camera.updateProjectionMatrix();h.camera.updateMatrixWorld();h.renderer.setRenderTarget(null);h.renderer.toneMapping=0;h.renderer.render(h.scene,h.camera);window.__d=h.renderer.domElement.toDataURL('image/png')}})()")
        import base64; open(f's/p_{n}.png','wb').write(base64.b64decode(pg.evaluate('__d').split(',')[1])); f+=['-label',n,f's/p_{n}.png']
    import cv2,numpy as np
    for n,*v in V:
        if len(sys.argv)<2: break
        im=cv2.imread(f's/p_{n}.png').astype(int); sat=(im.max(2)-im.min(2)>60).astype(np.uint8); H,W=sat.shape; c,l,st,ce=cv2.connectedComponentsWithStats(cv2.dilate(sat,np.ones((5,5),np.uint8)))
        idx=sorted(range(1,c),key=lambda i:-st[i][4])[:14]; pts=[]
        for i in idx:
            ys,xs=np.where((l==i)&(sat>0)); 
            if len(xs): k=len(xs)//2; pts.append([int(xs[k])/W*2-1,1-int(ys[k])/H*2,int(len(xs))])
        t=','.join(map(str,v[:3]));q=','.join(map(str,v[3:]))
        r=pg.evaluate("(pts)=>{const h=__h,T=h.THREE,c=h.camera;c.position.set(%s);c.lookAt(%s);c.updateMatrixWorld();const R=new T.Raycaster();R.near=.2;return pts.map(p=>{R.setFromCamera(new T.Vector2(p[0],p[1]),c);const i=R.intersectObject(h.P.skin.parent,true).find(i=>i.object.isMesh);return i?[p[2],i.object.name||i.object.parent.name,i.point.x.toFixed(2),(i.point.y-22.9).toFixed(2),i.point.z.toFixed(2)].join(' '):'none'})}"%(q,t),pts); print(n,r)
    b.close(); subprocess.run(['montage',*f,'-tile','4x','-geometry','640x400+3+3','sheet.jpg'])
