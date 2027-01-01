import re
def build(part,data=None):
    out=[];sc=None
    S=open('jazzclip.lua').read().split('\n')
    for n,l in enumerate(S):
        if l.startswith('local PART'): l=f'PART = {part}'
        elif re.match(r'local (function|floor|X0|C|P|K|S|H|SAX|PAIR|SIT|Sc)\b',l): l=l[6:]
        m=re.match(r'function Sc\.(\w)\(t\)',l)
        if m:
            sc=[];k=m[1];only=None;continue
        if sc is not None:
            if k=='B':
                if l.startswith('-- keys'): only=0
                elif l.startswith('-- drums'): only=1
                elif l.startswith('-- sax'): only=2
            if l=='end' and S[n+1].startswith('function '):
                out.append(f'Sc.{k} = [==[return function(t)\n'+'\n'.join(sc)+'\nend]==]'); sc=None; continue
            l=re.sub(r'\s*-- .*$','',l)
            if l and only in(None,part): sc.append(l)
            continue
        if l!='--@beat': l=re.sub(r'\s*-- .*$','',l)
        if l: out.append(l)
    s='\n'.join(out).replace('(Sc[P.p] or Sc.A)(t)','if P.p ~= now_ then Fn = nil collectgarbage() now_ = P.p Fn = load(Sc[now_] or Sc.A)() collectgarbage() end\nFn(t)')
    if data: s=s.replace('--@beat',data)
    return s
if __name__=='__main__':
    for p in range(3): open(f'jazzclip_{p}.lua','w').write(build(p))
