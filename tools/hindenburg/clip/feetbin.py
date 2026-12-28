import json,numpy as np
J=json.load(open('tri.json')); A=np.fromfile('cells.bin',np.float32).reshape(-1,3); n=len(A); O=np.fromfile('top.bin',np.float32,n); W=np.fromfile('top.bin',np.int32)[n:]
OK={'plank','carpet','alu','gm','rubber','black','tread','perf','cast','ribs','lino','kfloor','podskin','gmd','batten','girder'}
d=O-A[:,2]; mat=np.array([J[w][1] if w>=0 else '' for w in W]); m=(O>-90)&(abs(d)>.008)&np.isin(mat,list(OK))&((d<.12)|np.isin(mat,['carpet','plank','black','alu']))
B=np.stack([np.round(A[m,0]),np.round(A[m,1]),np.round(A[m,2]/.4),np.round(d[m]*1000)],1).astype(np.int16); B=B[np.lexsort((B[:,2],B[:,1],B[:,0]))]; print(len(B)); B.tofile('/home/claude/games/public/hindenburg/js/feet.bin')
