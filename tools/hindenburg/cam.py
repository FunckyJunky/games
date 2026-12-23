# is the camera calm? speed, sudden steps and trembling of position and direction, for each view
from vy import *
JS="""async([n,ph])=>{const h=__h,v=h.voy,T=h.THREE,c=h.camera,o={cuts:0,steps:[],rev:0,maxTurn:0,frames:0,wall:0};let p=null,d=null,pv=null;const V=()=>new T.Vector3();for(let i=0;i<n;i++){const s0=v.shotN,w0=v.who;h.tick(1/30);if(i%6==0)await new Promise(r=>setTimeout(r,0));o.frames++;const q=c.position.clone(),e=c.getWorldDirection(V());if(p){const st=q.distanceTo(p),an=e.angleTo(d)*57.3;const mv=q.clone().sub(p);const isCut=st>.5||an>14;if(isCut){o.cuts++;if(o.steps.length<12)o.steps.push([+v.t.toFixed(1),v.shotN,+st.toFixed(2),+an.toFixed(0)]);pv=null}else{if(pv){const j=mv.clone().sub(pv).length();o.jit=(o.jit||0)+j;if(j>.03)o.rev++;}o.maxTurn=Math.max(o.maxTurn,an);pv=mv}}p=q;d=e}o.jit=+(o.jit/o.frames*1000).toFixed(2);o.maxTurn=+o.maxTurn.toFixed(1);return o}"""
if __name__=='__main__':
  with sync_playwright() as p:
    b,pg=start(p,300,200); pg.on('pageerror',lambda e:print('ERR',e.stack[:500]))
    if os.environ.get('HROOT') is None: pass
    for ph in (1,3,8):
        pg.evaluate(f"__h.voy.setView('story');__h.voy.jump({ph})"); pg.wait_for_timeout(300); print('story',ph,pg.evaluate(JS,[1800,ph]),flush=True)
    for w in ('Hellwig','Teich','Krull','Lessing'):
        pg.evaluate(f"__h.voy.setView('who',__h.voy.by.{w})"); print('follow',w,pg.evaluate(JS,[1800,0]),flush=True)
    b.close()
