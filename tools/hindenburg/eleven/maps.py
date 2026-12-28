# which recording belongs to whom: the text of every started recording against the prepared texts
import json,glob
J={open(j['file']).read():(j['who'],j['k']) for j in json.load(open('jobs.json'))}
have={l.split()[2] for l in open('gens.txt')}; new=[]
for f in glob.glob('/tmp/claude-tool-results/*/*.json'):
    try: d=json.loads(json.load(open(f))[0]['text'])
    except Exception: continue
    for p in d.get('pending',[]):
        g=p['generation_id']
        if g in have: continue
        w=J.get(p['prompt']); have.add(g)
        if w: new.append((*w,g))
        else: print('unknown',p['prompt'][:50])
with open('gens.txt','a') as o: [o.write(f'{w} {k} {g}\n') for w,k,g in new]
import os; L=[l.split() for l in open('gens.txt')]; m=[g for w,k,g in L if not os.path.exists(f'raw/{g}.mp3')]
print('new',len(new),'to fetch:'); [print(json.dumps(m[i:i+4])) for i in range(0,len(m),4)]
