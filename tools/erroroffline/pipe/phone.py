#!/usr/bin/env python3
"""phone.py : public/funkey/a/vragen.json, the questions that the page behind the square on the FunKey needs: the hundred, and the question of the day of the last sixty days. pub.sh runs it."""
import json,os
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)));O=R+'/../../public/funkey/a/vragen.json';D=json.load(open(R+'/day/day.json'));V=json.load(open(R+'/assets/vragen.json'))
days=json.load(open(O))['days'] if os.path.exists(O) else {}
days[D['date']]={'q':' '.join(x for x in D['question']['ask'] if x),'a':D['question']['answers']};days={k:days[k] for k in sorted(days)[-60:]}
json.dump({'questions':[{'q':q['q'],'a':[a[1] for a in q['a']]} for q in V['questions']],'days':days},open(O,'w'),ensure_ascii=False,indent=0);print('phone page:',len(days),'days')
