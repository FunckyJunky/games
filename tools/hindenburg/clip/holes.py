import sys,json; sys.path.insert(0,'/home/claude/six')
from b import *
with sync_playwright() as p:
    b,pg=boot(p,200,120); print(json.dumps(pg.evaluate("({H:__h.HOLES,P:__pods.map(p=>[p.x,p.y,p.z,p.s]),D:__h.PDOOR,A:__h.HATCH,B:__h.HATCH2})"))); b.close()
