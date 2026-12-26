#!/usr/bin/env python3
"""newday.py YYYY-MM-DD : put the old day in art/old/DATE and lay out an empty day/day.json for the new one. Everything that has to be made new says TODO;
check.py does not let a day with TODO through. The art files in day/ still hold yesterday's pictures: rewrite each of them."""
import json,os,sys,random,datetime,shutil
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)));new=sys.argv[1];d=json.load(open(R+'/day/day.json'));old=d['date'];T='TODO'
dt=datetime.date.fromisoformat(new);gap=(dt-datetime.date.fromisoformat(old)).days
if gap<1:sys.exit(f'{old} is already made; the new day has to be later')
shutil.copytree(R+'/day',R+f'/art/old/{old}',dirs_exist_ok=True)
used=[json.load(open(R+f'/art/old/{x}/day.json'))['code'] for x in os.listdir(R+'/art/old') if os.path.exists(R+f'/art/old/{x}/day.json')];rnd=random.Random(new)
while True:
    code=''.join(str(rnd.randrange(10)) for _ in range(3))
    if code not in used and len(set(code))==3:break
t=d['treasure'];n=t['n']+1;st=t['set'];al=t['all']+[[T,T]]
if n>7:n=1;st+=1;al=[[T,T]]
bd=dt-datetime.timedelta(1);before=[[bd.isoformat(),[T,T,T]]]+d['diary']['before'][:4]
y=dt.replace(year=dt.year-100) if not(dt.month==2 and dt.day==29) else datetime.date(dt.year-100,2,28)
N={"date":new,"edition":d['edition']+1,"code":code,"notes":T,"weather":{T:[0,0,0,0]},"hello":[T,T],
"paper":[{"head":[T,T],"pic":0,"body":[T,T],"sources":[T]},{"head":[T],"pic":None,"body":[T]*4,"sources":[T]},{"head":[T],"pic":None,"body":[T]*4,"sources":[T]},{"head":[T],"pic":None,"body":[T]*5,"sources":[T]},{"head":["Honderd jaar geleden:",T],"pic":1,"body":[T,T],"sources":[T]}],
"star_tip":T,"letter":{"lines":[T]*8,"at":[0,0,.1,1.2,4,6,11,12.4]},"play":{"title":d['play']['title'],"sub":f"aflevering {d['edition']+1}, {T} {'-'.join(code)}"},
"riddle":{"lines":[T,T,T],"ask":T,"answers":[T,T,T],"good":rnd.randrange(3),"solution":T},"riddle_yesterday":{"solution":d['riddle']['solution'],"good":d['riddle']['good']} if gap==1 else None,
"puzzle":(d['puzzle']+1)%4,"slide_done":T,"levels":None,"treasure":{"set":st,"n":n,"all":al},"walk":{"place":T,"line":T},
"diary":{"today":[T,T],"before":before},"question":{"ask":[T,T],"tag":T,"answers":[T,T,T],"reply":[[T,T],[T,T],[T,T]]},
"tm":{"take":"tijd","music":"tijdmuziek","parts":[T]*6,"marks":{},"fx":[]},"dc":{"take":"docu","music":"documuziek","parts":[T]*8,"marks":{},"fx":[]},
"show":{"parts":["Goeiemorgen","Harmen en het weer","Nieuws: Den Helder","Nieuws: Nederland","Nieuws: de wereld","Honderd jaar geleden","Het ochtendlied","Tot morgen"],"tags":["DEN HELDER","NEDERLAND","DE WERELD",str(y.year)],"sources":[T,T,T,"tijdmachine"],
 "g":"showg","h":"showh","bed":"showbed","seq":[[T,0,0]],"starts":[],"marks":{}},
"song":{"name":T},"arrival":5,"way_in":{"g":"komg","h":"komh","hut":0,"outside":1,"landed":2,"answer":3,"wait":0,"dry":1,"live":2,"fx":"komgeluid","rush":"showbed","fx_at":0},
"takes":{k:({"voice":"harmen" if k in('showh','komh','hoorspel') else "glovia","paras":[T]} if k not in('storm','wandeling','showbed','tijdmuziek','documuziek','lied','komgeluid') else {"kind":"music" if k not in('storm','wandeling','komgeluid') else "sfx","prompt":T}) for k in('krant','klein','schat','brief','hoorspel','storm','tijd','docu','showg','showh','komg','komh','wandeling','showbed','tijdmuziek','documuziek','lied','komgeluid')},
"clips":{"question":["klein",0],"replies":[["klein",1],["klein",2],["klein",3]],"hello":["klein",4],"diary":["klein",5],"paper":[["krant",0],["krant",1],["krant",2],["krant",3],["krant",4]],"letter":["brief",0],"treasure":["schat",0],"play":{"take":"hoorspel","paras":[0,1,2,3,4,5,6,7],"bed":"storm","gap":0.9,"marks":{}},"walk":"wandeling","song":"lied"}}
N['takes']['lied']['lyrics']=[[T,T]]
for k in('middaglied','avondlied','nachtlied'):N['takes'][k]={'kind':'music','prompt':T,'name':T,'lyrics':[[T,T]]}   # for the phone only: pipe/songs.py
json.dump(N,open(R+'/day/day.json','w'),ensure_ascii=False,indent=1);print(f'{old} is kept in art/old/{old}. New day: {new}, number {N["edition"]}, code {code}, treasure {n} of set {st}, puzzle {N["puzzle"]}, a hundred years ago = {y} ({["ma","di","wo","do","vr","za","zo"][y.weekday()]})')
if n==1 and st>t['set']:print('A NEW SET OF FINDS STARTS: write art/treasure.h again (seven new things that tell one new story), keep the old one in art/old.')
