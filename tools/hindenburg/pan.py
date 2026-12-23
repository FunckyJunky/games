from shot import *
import sys
with sync_playwright() as p:
    b,pg=open_page(p); print(pg.evaluate("""([x0,x1,z0,z1,y])=>{const h=__h,o=[];for(let z=z0;z<=z1;z+=.1){let s=z.toFixed(1).padStart(5)+' ';for(let x=x0;x<=x1;x+=.1){const f=h.floorAt(x,z,y+22.9);s+=Number.isNaN(f)||f==null?' ':h.hits(x,z,f)?'#':'.'}o.push(s)}return o.join('\\n')}""",[float(v) for v in sys.argv[1:]])); b.close()
