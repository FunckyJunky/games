import re,hashlib,json,sys
def runs(g):
    seg=None;R=[]
    for l in open(g+'/text.txt'):
        l=l.rstrip('\n')
        if not l:continue
        if l[0]=='@':seg=l[1:];continue
        s,t=l.split(' ',1);R.append((seg,s,t))
    return R
if __name__=='__main__':
    for g in('sig','pri'):
        T={}
        for seg,s,t in runs(g):T.setdefault(seg+'_n' if s=='n' else s,[]).append(t)
        for k,v in T.items():
            x=(' [short pause] ' if k.endswith('_n') else ' [long pause] ').join(v);f=f'/home/claude/st/{g}/raw/{k}.txt';open(f,'w').write(x)
            print(g,k,len(x),'sha256:%s:%s'%(hashlib.sha256(x.encode()).hexdigest(),f))
            if len(x)<1900:print('   ',x)
