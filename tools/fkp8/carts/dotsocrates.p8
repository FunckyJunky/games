pico-8 cartridge // http://www.pico-8.com
version 41
__lua__
-- dot socrates
-- learn philosophy on a 32x32
-- led dot display. you only
-- ever answer yes or no:
--   🅾️ = yes     ❎ = no
-- (menu: ❎ next item, 🅾️ pick
--  or change it. arrows work
--  there too.)
--
-- 13 parts, socrates to camus.
-- each part: a short story,
-- questions for you (no wrong
-- answer: they show which
-- thinkers you side with) and
-- one quiz question.
-- you read at your own pace:
-- text stops when the screen
-- is full. tap 🅾️ = more (or
-- ok / yes), tap ❎ = back up
-- (or no). hold 🅾️/❎ to scroll
-- down/up (⬇️⬆️ work too).
-- menu "you": the thinker
-- closest to your answers.
--
-- text wraps at 8 letters. a
-- "~" inside a word marks where
-- it may break with a hyphen.
-- saved: answers in slots 1-32,
-- quiz 33-45, settings 48+.

-- led look per level 0-5:
-- corner,edge,centre colours
lc=split("011122233344455556",1)
-- 4 tints x 6 screen colours
tints=split"128,132,4,9,10,135,129,131,3,139,11,138,128,130,136,8,142,15,129,1,131,140,12,7"

-- the parts: title|beat|beat..
-- a beat is text, or
--  ?question;reply to yes;reply
--   to no;thinkers yes;thinkers no
--  !quiz question;answer y/n;why
L={
"socrates|hello. i am socra~tes of athens, 2400 years ago.|i will not lecture you. i only ask ques~tions. you answer yes or no.|tip: tap yes for more, tap no to go back up. or hold a button to scroll.|?shall we start?;good. saying yes to a ques~tion is the first step.;too late: you just answered a ques~tion!;;|?do you know any~thing for sure?;name it. can you prove it? most of what we 'know', we were told.;wise! i say: i know that i know nothing.;d;hb|i asked the experts of athens: what is justice? what is courage?|they thought they knew. a few ques~tions later, they did not.|this is the socra~tic method: ask, test the answer, find the gap, ask again.|?is a life without ques~tions worth living?;many happy people never ask. but i say: the unexa~mined life is not worth living.;we agree: the unexa~mined life is not worth living.;e;p|athens put me on trial for asking too much. i chose death over silence. that was 399 bc.|!did socra~tes write books?;n;he wrote nothing. we know him from his student plato.",
"the cave|my student plato told a story.|pri~soners sit chained in a cave all their lives, facing a wall.|behind them burns a fire. people carry objects past it. the pri~soners see only their shadows.|?would they think the shadows are real?;yes. it is all they have ever seen.;plato thinks they would. it is all they know.;;|one pri~soner is freed. the light hurts his eyes.|slowly he sees real things, and at last the sun.|?should he go back down to free the others?;plato says yes. but they may laugh at him, even kill him. like me.;it is safer. but plato says the wise must go back and lead.;pk;e|plato: the things we see are like shadows.|behind them are perfect 'forms': the idea of a circle, of justice, of beauty.|?is the idea of a perfect circle more real than a drawn one?;you think like plato: ideas are the true reality.;his student aristo~tle agreed with you: forms exist only in real things.;pd;ah|!did plato teach socra~tes?;n;it was the other way round: socra~tes taught plato, plato taught aristo~tle.",
"aristotle|aristo~tle studied with plato for 20 years, then went his own way.|he asked: what is a good life? his answer: eudai~monia. flouri~shing, living well.|virtue is a middle path. courage sits between coward~ice and rash~ness.|?is it best to be as brave as possi~ble?;too much courage is just rash~ness. aim for the golden mean.;right: the golden mean. not too little, not too much.;;a|we get virtues by prac~tice: we become just by doing just acts, brave by doing brave acts.|?can a person become good by prac~tice?;aristo~tle agrees: virtue is a habit.;then goodness is born, not made? aristo~tle would dis~agree.;a;|he also said: man is a poli~tical animal. we flourish toge~ther, in a commu~nity.|!did aristo~tle teach alexan~der the great?;y;he was the young alexan~der's tutor.",
"the stoics|epicte~tus was born a slave. he became a famous teacher.|he said: some things are up to us, some are not.|?is the weather up to you?;not really! you can bring an um~brella, but the rain is not yours.;right. the rain is not up to you.;;|up to us: our judg~ments, choices and efforts. not up to us: body, money, fame, other people.|he wrote: it is not things that upset us, but our judg~ments about things.|?should you get angry at a traffic jam?;the jam is not up to you. your anger is. a stoic lets it go.;a stoic answer. marcus aure~lius, emperor of rome, trained his mind the same way.;;t|?would you rather be calm than rich?;money can be lost. a calm mind is yours. a true stoic.;fair. money helps. but stoics say: it can be taken, your mind cannot.;tb;|!was marcus aurelius a roman emperor?;y;he ruled rome. his private notes became the book 'medi~ta~tions'.",
"pleasure|epicu~rus: pleasure is the goal of life. no pain in the body, no fear in the mind.|but he meant simple plea~sures: friends, bread, water, talk. luxury brings new pains.|?is pleasure the only thing good in itself?;that is hedo~nism. epicu~rus, and later mill, would agree.;then what else? truth, love, virtue? aristo~tle would agree.;em;ak|robert nozick, 1974: imagine an 'expe~rience ma~chine'.|it gives you any life you want, and feels totally real.|?would you plug in for the rest of your life?;then feeling good is what counts for you. a true hedo~nist.;most people say no. we want to really do things, not just feel them. so pleasure is not all.;e;asc|epicu~rus on death: where death is, i am not. where i am, death is not. so why fear it?|!did epicu~rus want a life of wild luxury?;n;he lived simply, in a garden with his friends.",
"descartes|1641. rene descar~tes wants know~ledge that is 100% certain.|his plan: doubt every~thing that could possibly be false.|?could you be dreaming right now?;honest! dreams feel real, so the senses can fool us.;how can you be sure? dreams feel real too.;;|even maths? maybe an evil demon fools me each time i add 2 and 3.|?is there any~thing the demon cannot fake?;right. if i am fooled, i must exist to be fooled.;there is one thing: if i am fooled, i must exist to be fooled.;;|i think, there~fore i am. 'cogito, ergo sum.'|?can reason alone, without the senses, give us know~ledge?;a ratio~nalist answer, like descar~tes and plato.;an empiri~cist answer, like locke and hume: know~ledge starts with expe~rience.;dp;ha|!did descar~tes say: i think, there~fore i am?;y;it was his first certain truth.",
"hume|david hume, scot~land, 1700s. an empiri~cist: all our ideas come from expe~rience.|?will the sun rise tomor~row?;why so sure? because it always did? hume says: that is habit, not proof.;a true skeptic! hume would smile.;;h|we see one thing follow another, again and again.|we never see the 'cause' itself. we just expect it.|this is the problem of induc~tion: the past cannot prove the future.|?is science still worth trus~ting?;most agree. karl popper said: science does not prove ideas, it tests them and keeps the survi~vors.;careful: medicine and bridges work. hume said we cannot live without such habits.;;|hume also said: you cannot get an 'ought' from an 'is'. facts alone don't tell you what to do.|!did hume think ideas come from expe~rience?;y;that makes him an empiri~cist.",
"the self|the ship of theseus stands in a harbour. each year one rotten plank is repla~ced.|?after 100 years every plank is new. is it the same ship?;then identity is form and history, not mate~rial.;then when did it stop being his ship? at plank 50? 51?;;|now someone builds a second ship from all the old planks.|?is that one the real ship of theseus?;philo~sophers have argued about this for 2000 years. no easy answer!;philo~sophers have argued about this for 2000 years. no easy answer!;;|your body keeps renewing its cells. your memories change. are you still the child you were?|?is there a fixed 'self' inside you?;descar~tes: yes, a thinking soul that stays the same.;the buddha taught 'anat~ta': no fixed self, only changing parts. hume: a bundle of percep~tions.;d;bh|!did the buddha teach a perma~nent self?;n;'anat~ta' means no self. clinging to a self brings suffe~ring.",
"right and wrong|a runaway trolley will kill 5 people on the track. you stand at a lever.|pull it, and the trolley turns to a side track. there it kills 1 person.|?do you pull the lever?;most people do. bentham and mill: choose the act with the best result for the most people.;you won't cause a death your~self. many feel killing is worse than letting die.;m;k|now you are on a bridge. the only way to stop the trolley: push a large man in front of it. 1 dies, 5 live.|?do you push him?;a consis~tent utili~tarian: 5 lives count more than 1.;most people refuse. kant: never use a person merely as a means.;m;k|kant: act only by a rule you could want every~one to follow. if all lied, no one would trust words.|?is lying always wrong, even to save a friend?;kant said yes, even to a murderer at the door.;then results matter to you. mill would agree.;k;m|!did kant judge actions only by their results?;n;for kant, duty and the rule behind an act matter, not its results.",
"justice|plato tells of the ring of gyges. it makes you invi~sible. no one will ever know what you do.|?would you still always act justly?;plato argues justice is good for your soul itself, not just for your name.;glaucon, in plato's book, argues: people are just only from fear of being caught.;pk;n|john rawls, 1971: design a fair society behind a 'veil of igno~rance'.|you don't know who you will be: rich or poor, healthy or sick, of any faith, man or woman.|?would you make sure the poorest are protec~ted?;rawls thought every~one would: the worst off should be as well off as possi~ble.;then you bet you will be lucky. rawls thought careful people would not take that bet.;km;n|!is the veil of igno~rance an idea of john rawls?;y;it comes from his book 'a theory of jus~tice', 1971.",
"free will|every event has causes. your choices come from your brain, genes, past and world.|?could you have chosen differ~ently this morning?;then you believe in free will: you are the true source of your acts.;deter~minism. spinoza: we think we are free only because we don't know the causes.;s;th|compati~bilists like hume say: you are free if you act on your own wishes, without force.|even if those wishes have causes, you can still be free.|?should people be blamed for acts that had causes?;a compati~bilist view: blame still makes sense for free acts.;some say blame makes no sense then, only help and preven~tion.;;|!did spinoza believe in free will?;n;he said every~thing follows from nature, by neces~sity.",
"nietzsche|1882. fried~rich nietz~sche writes: god is dead.|he meant: old beliefs no longer hold our values toge~ther. what now?|?do we need god for mora~lity?;dostoev~sky worried: without god, every~thing is permit~ted. kant also linked morality and god.;nietz~sche: then we must create our own values.;k;ns|a demon says: you will live your life again and again, exactly the same, forever.|?would that be good news?;nietz~sche's ideal: 'amor fati', love your fate.;then what would you change? nietz~sche: live so that you would want it again.;nc;b|!did nietz~sche write 'god is dead'?;y;it appears in 'the gay sci~ence', 1882.",
"the absurd|sartre: a knife is made for a purpose first. you were not. you exist first, then make your~self.|?were you born for a purpose?;aristo~tle thought all things have a purpose, a 'telos'.;sartre agrees: we are condem~ned to be free. no excuses.;ap;s|albert camus: we long for meaning, the universe stays silent. that clash is 'the absurd'.|the gods made sisyphus push a rock up a hill forever. at the top it always rolls down.|?can sisyphus be happy?;camus: one must imagine sisyphus happy. the struggle itself can fill a heart.;camus would say: revolt, keep pushing, and find joy in the struggle itself.;c;|!did camus think life has a built-in meaning?;n;the universe gives none. we can still live fully.",
}

-- thinkers: letter;name;idea
who="p;plato;ideas are more real than things|a;aristotle;live well: good habits, the middle way|d;descartes;trust reason, doubt the senses|h;hume;trust experience, doubt big claims|k;kant;do your duty, never use people|m;mill;do what brings the most happiness|e;epicurus;simple pleasures, no fear|t;epictetus;change what you can, accept the rest|b;the buddha;no fixed self, let go of craving|n;nietzsche;create your own values|s;sartre;you are free, and responsible|c;camus;life is absurd: live it fully"

-- menu ticker
qs=split("🅾️ = yes    ❎ = no|the unexamined life is not worth living. - socrates|i think, therefore i am. - descartes|it is not things that upset us, but our judgments about things. - epictetus|you cannot step twice into the same river. - heraclitus|god is dead. - nietzsche|man is condemned to be free. - sartre|one must imagine sisyphus happy. - camus","|",false)

-->8
-- setup + helpers

function _init()
 pal()
 cls()
 mksfx()
 cartdata"dotsocrates_v1"
 parse()
 local o={}
 for i=1,#ls do o[i]=tostr(i) end
 items={
  {n="play",go=play},
  {n="part",v=1,o=o},
  {n="you",go=result},
  {n="speed",v=3,o=split("1,2,3,4,5",",",false)},
  {n="dots",v=1,o=split"rnd,sqr"},
  {n="tint",v=1,o=split"yel,grn,red,blu"},
  {n="glow",v=2,o=split"off,on"},
  {n="brite",v=5,o=split("1,2,3,4,5",",",false)},
  {n="sfx",v=2,o=split"off,on"},
 }
 -- settings saved in slot 48+
 byn={}
 for i=1,#items do
  local it=items[i]
  byn[it.n],it.d,it.vt,it.i=it,it.v,0,47+i
  local v=dget(it.i)
  if v>0 and v<=#(it.o or "") then it.v=v end
 end
 dl={}
 for i=0,1023 do dl[i]=-1 end
 fc,sel,top,sc,bry,qi,qt,h4,h5,hd,tp=0,1,0,0,15,1,0,true,true,{[4]=0,[5]=0},{}
 wl_,k0,k1,k2,k3=31,0,0,31,31
 apply()
 go("boot",true)
 menuitem(1,"main menu",tomenu)
end

-- script strings -> tables
function parse()
 ls,asks,ws={},{},{}
 for s in all(L) do
  local b=split(s,"|",false)
  local l={ti=deli(b,1)}
  for x in all(b) do
   local c,f=sub(x,1,1),split(sub(x,2),";",false)
   local e={k=0,t=x}
   if c=="?" then
    e={k=1,t=f[1],y=f[2],n=f[3],py=f[4],pn=f[5],id=#asks+1}
    add(asks,e)
   elseif c=="!" then
    e={k=2,t=f[1],a=f[2],x=f[3]}
   end
   add(l,e)
  end
  add(ls,l)
 end
 for s in all(split(who,"|",false)) do add(ws,split(s,";",false)) end
end

-- text -> lines of 8 letters.
-- "~" = may break here with "-"
function wrap(s)
 local o,l={},""
 for w in all(split(s," ",false)) do
  local p=split(w,"~",false)
  while #p>0 do
   -- as many parts as fit
   local g,k,a=#l>0 and 1 or 0,0,""
   for i=1,#p do
    local b=a..p[i]
    if #l+g+#b+(i<#p and 1 or 0)>8 then break end
    k,a=i,b
   end
   if k>0 then
    l=l..(g>0 and " " or "")..a..(k<#p and "-" or "")
    for i=1,k do deli(p,1) end
    if #p>0 then
     add(o,l)
     l=""
    end
   elseif #l>0 then
    add(o,l)
    l=""
   else
    -- longer than a line: cut
    add(o,sub(p[1],1,7).."-")
    p[1]=sub(p[1],8)
   end
  end
 end
 add(o,l)
 return o
end

function gv(n) return byn[n].v end

function bp(n) if snd then sfx(n) end end

-- switch screen (with a wipe)
function go(s,now)
 st,t=s,0
 wp=now and 32 or 0
end

-- settings -> palette + tables
function apply()
 local t0=gv"tint"*6-6
 for k=1,6 do pal(k,tints[t0+k],1) end
 r0,r1,r2={},{},{}
 for l=0,5 do
  local k,e,c=lc[l*3+1],lc[l*3+2],lc[l*3+3]
  local a=gv"dots"==1 and rw(k,e,k) or rw(e,e,e)
  r0[l],r1[l],r2[l]=a,rw(e,c,e),a
 end
 local br=gv"brite"
 bt={}
 for c=0,15 do
  local v=min(c,5)
  bt[c]=v>0 and max(1,flr(v*(br+3)/8+.5)) or 0
 end
 glow=gv"glow"==2
 snd=gv"sfx"==2
 -- letters per frame
 spd=gv"speed"*.13
end

function rw(a,b,c) return a+b*16+c*256 end

-- clip that respects the wipe
-- edge; remembers its rect
function clp(x0,y0,x1,y1)
 x1=min(x1,wl_)
 k0,k1,k2,k3=x0,y0,x1,y1
 if x1<x0 or y1<y0 then
  clip(0,0,0,0)
  return false
 end
 clip(x0,y0,x1-x0+1,y1-y0+1)
 return true
end

function ease(a,b)
 local v=a+(b-a)*.35
 return abs(b-v)<.2 and b or v
end

-- centred text on a black box
function ctext(s,y,c)
 local w=#s*4
 rectfill(16-w\2,y-1,16+w\2,y+5,0)
 print(s,17-w\2,y,c)
end

-- centred big (2x) text
function cbig(s,y,c)
 local x=17-#s*4
 rectfill(x-1,y-1,x+#s*8-2,y+10,0)
 print("\^w\^t"..s,x,y,c)
end

-- one line, scrolls if too wide
function tick(s,y,c)
 local w=#s*4
 rectfill(0,y-1,31,y+5,0)
 print(s,w<33 and 17-w\2 or 32-t%(w+32),y,c)
end

function zoom(sp,cap)
 for k=0,3 do
  local s=(t*sp+k*8)%32
  rect(16-s/2,16-s/2,15+s/2,15+s/2,min(cap,1+flr(s/11)))
 end
end

-->8
-- loop + led renderer

function _update()
 fc=(fc+1)%30000
 t=min(t+1,30000)
 if wp<32 then wp+=3 end
 -- fresh presses: yes / no
 local a,b=btn(4),btn(5)
 ky,kn=a and not h4,b and not h5
 h4,h5=a,b
 -- hd = frames held; a quick
 -- press + let go = a tap
 for b=4,5 do
  tp[b]=false
  if btn(b) then
   if hd[b]>=0 then hd[b]=hd[b]+1 end
  else
   tp[b]=hd[b]>0 and hd[b]<9
   hd[b]=0
  end
 end
 if st=="boot" then upboot()
 elseif st=="menu" then upmenu()
 elseif st=="talk" then uptalk()
 elseif t>20 and (ky or kn) then
  -- title card, part done,
  -- result
  bp(2)
  if st=="card" and ky then
   talk()
  elseif st=="done" and ky then
   if li<#ls then card(li+1) else result() end
  else
   tomenu()
  end
 end
end

function _draw()
 -- draw scene into sprite sheet
 poke(0x5f55,0x00)
 wl_=min(wp,31)
 clp(0,0,31,31)
 rectfill(0,0,31,31,0)
 if st=="boot" then drboot()
 elseif st=="menu" then drmenu()
 elseif st=="talk" then drtalk()
 elseif st=="card" then drcard()
 elseif st=="done" then drdone()
 else drres() end
 clip()
 if wp<32 then line(wp,0,wp,31,5) end
 -- back to screen, show leds
 poke(0x5f55,0x60)
 render()
end

-- canvas (sprite sheet 32x32)
-- -> one led dot per pixel
-- only dots that changed are
-- poked; 4 rows a frame are
-- always redrawn
function render()
 local r0,r1,r2,dl,g,m=r0,r1,r2,dl,glow,bt
 local rf=fc&7
 for y=0,31 do
  local src,a,i=y*64,0x6000+y*256,y*32
  local full=(y&7)==rf
  for xb=0,15 do
   local b=@(src+xb)
   local l,d=m[b&15],dl[i]
   if g and d-1>l then l=d-1 end
   if l~=d or full then
    dl[i]=l
    poke2(a,r0[l])
    poke2(a+64,r1[l])
    poke2(a+128,r2[l])
   end
   l,d=m[b\16],dl[i+1]
   if g and d-1>l then l=d-1 end
   if l~=d or full then
    dl[i+1]=l
    poke2(a+2,r0[l])
    poke2(a+66,r1[l])
    poke2(a+130,r2[l])
   end
   a+=4
   i+=2
  end
  if full then memset(0x6000+y*256+192,0,64) end
 end
end

-->8
-- the dialogue

function play() card(gv"part") end

-- title card of part n
function card(n)
 li=n
 go"card"
 bp(13)
end

function talk()
 q={}
 for b in all(ls[li]) do add(q,b) end
 go"talk"
 nextb()
 -- the 🅾️ that started this
 -- is not a tap
 for b=4,5 do hd[b]=btn(b) and -1 or 0 end
end

function nextb()
 if #q==0 then
  -- part done: menu points to
  -- the next one
  local p=byn.part
  p.v=min(li+1,#ls)
  dset(p.i,p.v)
  go"done"
  bp(14)
  return
 end
 beat(deli(q,1))
end

-- cu[i] = letters up to line i
function beat(b)
 cb,ln,tc,vy,vt,fl,cu=b,wrap(b.t),0,0,0,0,{[0]=0}
 for i=1,#ln do cu[i]=cu[i-1]+#ln[i] end
 tn,mx=cu[#ln],max(0,#ln-4)*6
end

-- you read at your own pace:
-- text types until the screen
-- is full, then waits for you.
-- tap 🅾️: more / ok / yes
-- tap ❎: up / again / no
-- hold 🅾️ or ⬇️: scroll down
-- hold ❎ or ⬆️: scroll up
function uptalk()
 if fl>0 then
  fl-=1
  return
 end
 -- letters up to the last line
 -- on screen; lines above it
 -- are always complete
 local lim=cu[min(#ln,(vy+23)\6+1)]
 tc=max(tc,cu[min(#ln,vy\6)])
 local d=(btn(3) or hd[4]>8) and 1 or (btn(2) or hd[5]>8) and -1 or 0
 if tc<lim then
  local o=tc
  tc=min(lim,tc+spd*(d>0 and 4 or 1))
  if tc\3>o\3 then bp(8) end
 end
 if d~=0 then
  if d<0 or tc>=lim then vy=mid(0,vy+d*1.5,mx) end
  -- let go: settle on a line
  vt=d>0 and -(-vy\6)*6 or vy\6*6
 else
  vy=ease(vy,vt)
 end
 local at=tc>=tn and vt>=mx
 if tp[4] then
  if tc<lim then
   -- show this screen now
   tc=lim
  elseif at then
   return answer(true)
  else
   -- 3 lines on
   vt=min(vt+18,mx)
  end
  bp(0)
 end
 if tp[5] then
  if at and cb.k>0 then
   return answer(false)
  elseif vt>0 then
   vt=max(vt-18,0)
  elseif at then
   -- again: type it once more
   beat(cb)
  end
  bp(0)
 end
end

function answer(y)
 local b=cb
 bp(y and 11 or 12)
 if b.k==0 then
  return nextb()
 end
 local r,s=y
 if b.k==1 then
  dset(b.id,y and 1 or 2)
  s,fs=y and b.y or b.n,y and "yes" or "no"
 else
  r=(b.a=="y")==y
  dset(32+li,r and 1 or 2)
  s,fs=(r and "right! " or "not quite. ")..b.x,r and "right" or "wrong"
  bp(r and 9 or 10)
 end
 add(q,{k=0,t=s},1)
 nextb()
 fl,fr=16,r
end

function drtalk()
 if fl>0 then
  -- your answer, big
  zoom(fr and .8 or -.8,3)
  local w=#fs*4
  rectfill(15-w\2,8,17+w\2,21,0)
  print("\^t"..fs,17-w\2,10,5)
  return
 end
 -- text, typed + scrolled;
 -- questions are brighter
 clp(0,0,30,23)
 local c=cb.k>0 and 5 or 4
 for i=1,#ln do
  local l,y,n=ln[i],i*6-5-flr(vy+.5),tc-cu[i-1]
  local k=mid(0,flr(n),#l)
  print(sub(l,1,k),0,y,c)
  if n>=0 and n<#l and fc\4%2==0 then rectfill(k*4,y,k*4+2,y+4,3) end
 end
 clp(0,0,31,31)
 -- scrollbar: how long, where
 if mx>0 then
  line(31,0,31,23,1)
  local h=96\#ln
  local y=flr((24-h)*vy/mx+.5)
  line(31,y,31,y+h-1,4)
 end
 -- what a tap does now
 local at=tc>=tn and vt>=mx
 bar(at and (cb.k>0 and "yes" or "ok") or "more",at and cb.k>0 and "no" or vt>0 and "up" or at and "again" or "",at)
end

-- the two answers at the bottom:
-- 🅾️ left, ❎ right
function bar(a,b,r)
 for i=0,31 do
  if (i+fc\3)%4<2 then pset(i,24,1) end
 end
 local c=r and (fc\8%2==0 and 5 or 4) or 3
 print(a,1,26,c)
 print(b,32-#b*4,26,c)
end

-- a dot per part: done, now
function prog()
 for i=1,#ls do
  pset(i*2+2,0,i==li and (fc\4%2==0 and 5 or 2) or dget(32+i)>0 and 4 or 1)
 end
end

function drcard()
 prog()
 scene(li)
 tick(ls[li].ti,18,5)
 bar("go","menu",t>20)
end

-- thinker with most points,
-- and the runner-up
function prof()
 local pt,a,b,an,bn={},nil,nil,0,0
 for e in all(asks) do
  local v=dget(e.id)
  if v>0 then
   local s=v==1 and e.py or e.pn
   for i=1,#s do
    local c=sub(s,i,i)
    pt[c]=(pt[c] or 0)+1
   end
  end
 end
 for w in all(ws) do
  local n=pt[w[1]] or 0
  if n>an then
   a,b,an,bn=w,a,n,an
  elseif n>bn then
   b,bn=w,n
  end
 end
 return a,b
end

function drdone()
 zoom(.4,3)
 prog()
 cbig("done",3,5)
 local a=prof()
 if a then tick("you lean to "..a[2],16,4) end
 bar(li<#ls and "go" or "you","menu",t>20)
end

function result() go"res" bp(15) end

function drres()
 zoom(.3,2)
 local a,b=prof()
 tick("you think like",1,3)
 if a then
  tick(a[2],8,5)
  tick(a[3],15,4)
 else
  tick("answer some questions first",8,4)
 end
 -- quiz score, runner-up
 local r,n=0,0
 for i=1,#ls do
  local d=dget(32+i)
  if d>0 then n+=1 end
  if d==1 then r+=1 end
 end
 tick(b and t\90%2==1 and "then: "..b[2] or "quiz "..r.."/"..n,22,3)
end

-->8
-- pictures for each part
-- (rows 2-16)

-- a stick figure
function fig(x,y,c)
 circfill(x,y,1,c)
 line(x,y+2,x,y+5,c)
 line(x-2,y+3,x+2,y+3,c)
 line(x,y+5,x-2,y+8,c)
 line(x,y+5,x+2,y+8,c)
end

function scene(k)
 local s=sin(t/90)
 if k==1 then
  -- socrates asks
  circfill(12,9,5,2)
  circfill(12,14,3,3)
  local e=t%50<3 and 2 or 5
  pset(10,8,e)
  pset(14,8,e)
  circ(24,7,5,1)
  pset(19,12,1)
  pset(18,14,1)
  print("?",23,5+flr(s*1.5+.5),5)
 elseif k==2 then
  -- the cave: fire, shadows
  rectfill(21,2,31,16,1)
  local x=19+t\3%16
  circfill(x+1,6,1,0)
  rectfill(x,8,x+2,14,0)
  for i=0,2 do circfill(11+i*3,15,1,3) end
  -- the fire
  circfill(5,15,2,3)
  for i=1,8 do
   local h=rnd(6)
   pset(3+rnd(5),14-h,h<2 and 5 or h<4 and 4 or 2)
  end
 elseif k==3 then
  -- the golden mean: a scale
  line(16,6,16,16,3)
  line(13,16,19,16,3)
  local a=s*.05
  local dx,dy=cos(a)*10,sin(a)*10
  line(16-dx,6-dy,16+dx,6+dy,4)
  for d=-1,1,2 do
   local x,y=16+dx*d,6+dy*d
   line(x,y,x,y+4,2)
   line(x-2,y+5,x+2,y+5,5)
  end
 elseif k==4 then
  -- calm under the rain
  for i=0,13 do
   local x,y=i*9%31,(t+i*7)%15+2
   if abs(x-16)>4 or y<6 then pset(x,y,2) end
  end
  line(12,6,20,6,5)
  line(13,5,19,5,5)
  line(16,6,16,8,3)
  fig(16,9,4)
 elseif k==5 then
  -- brain in a vat
  for i=0,2 do
   local x=12+i*4
   line(x,2,x,9,1)
   pset(x,2+(t\2+i*3)%8,5)
  end
  rect(9,7,23,16,2)
  circfill(14,12,3,4)
  circfill(18,12,3,4)
  line(16,9,16,15,2)
 elseif k==6 then
  -- dreaming
  circfill(12,10,5,2)
  line(9,9,11,9,4)
  line(13,9,15,9,4)
  line(11,12,13,12,3)
  for i=0,2 do
   local p=(t+i*20)%60
   print("z",18+p\8,14-p\4,max(1,5-p\12))
  end
 elseif k==7 then
  -- will the sun rise?
  local y=17-t%120/9
  circfill(16,y,3,5)
  if t%120>70 then
   for a=0,7 do pset(16+cos(a/8)*6,y+sin(a/8)*6,3) end
  end
  rectfill(0,15,31,16,0)
  line(0,14,31,14,2)
 elseif k==8 then
  -- the ship, plank by plank
  for x=0,31 do pset(x,15+sin(x/10+t/40),2) end
  for i=0,7 do
   local x=8+i*2
   rectfill(x,10,x+1,12+(i>0 and i<7 and 1 or 0),t\15%8==i and fc%4<2 and 5 or 3)
  end
  line(16,3,16,9,3)
  line(17,3,22,8,4)
  line(17,8,22,8,4)
 elseif k==9 then
  -- the trolley + lever
  line(0,10,14,10,2)
  line(14,10,31,5,2)
  line(14,10,31,15,2)
  for i=0,4 do pset(24+i,6-i\3,5) end
  pset(26,12,5)
  local x=t\2%18-4
  rectfill(x,7,x+4,9,4)
  line(10,16,10+s*2,13,3)
 elseif k==10 then
  -- the ring: you fade away
  circ(9,10,4,4)
  pset(9,6,fc%20<10 and 5 or 3)
  local v=flr(2.5+s*3)
  if v>0 then fig(22,6,min(v,5)) end
 elseif k==11 then
  -- a puppet on strings
  local x,f=16+s*4,16+sin(t/90-.1)*3
  line(x-4,2,x+4,2,4)
  line(x-4,2,f-2,8,1)
  line(x+4,2,f+2,8,1)
  line(x,2,f,5,1)
  fig(f,6,4)
 elseif k==12 then
  -- eternal return
  circ(16,9,6,1)
  for i=0,4 do
   local a=t/90-i*.03
   pset(16+cos(a)*6,9+sin(a)*6,5-i)
  end
  pset(14,7,4)
  pset(18,7,4)
  line(13,10,19,10,4)
  pset(12,11,4)
  pset(20,11,4)
 else
  -- sisyphus and his rock
  line(2,16,29,4,2)
  local p=t%150
  local f=p<120 and p/120 or 1-(p-120)/30
  local x=4+f*22
  local y=16-(x-2)*.444
  circfill(x+2,y-3,2,4)
  if p>=120 then x,y=26,5.8 end
  line(x-3,y,x-1,y-4,5)
  pset(x-1,y-6,5)
  line(x-1,y-4,x+1,y-3,5)
 end
end

-->8
-- boot + menu

function upboot()
 local k=t-48
 if t==1 then bp(6) end
 if t==24 then bp(7) end
 if k>=15 and k<39 and k%3==0 then bp(4) end
 if k==60 then bp(5) end
 if k>=72 or t>20 and btnp()>0 then tomenu() end
end

-- one diagonal line x+y=d
function diag(d,c)
 local x0,x1=max(0,d-31),min(d,31)
 line(x0,d-x0,x1,d-x1,c)
end

-- lamp test sweep, then logo
function drboot()
 if t<24 then
  local f=t*2.8
  for d=0,min(62,f) do diag(d,f-d<4 and 5 or 3) end
 elseif t<36 then
  rectfill(0,0,31,31,5)
 elseif t<48 then
  for d=flr((t-36)*5.5),62 do diag(d,5) end
 else
  local k=t-48
  print("\^w\^tdot",5,min(2,k-12),5)
  print(sub("socrates",1,max(0,k\3-4)),0,15,3)
  rectfill(2,24,29,25,1)
  rectfill(2,24,2+mid(0,k-30,27),25,5)
 end
end

function tomenu() go"menu" end

-- two buttons are enough:
-- ❎ next item, 🅾️ pick/change
function upmenu()
 -- quotes roll by on top
 qt+=1
 if qt>#qs[qi]*4+40 then qt,qi=0,qi%#qs+1 end
 local n=#items
 if btnp(2) then sel=(sel-2)%n+1 bp(0) end
 if btnp(3) or btnp(5) then sel=sel%n+1 bp(0) end
 if sel<=top then top=sel-1 end
 if sel>top+3 then top=sel-3 end
 sc=ease(sc,top*6)
 bry=ease(bry,15+(sel-1)*6)
 local it=items[sel]
 local d=(btnp(0) and -1 or 0)+(btnp(1) and 1 or 0)
 if btnp(4) then d=1 end
 if it.o then
  if d~=0 then
   setv(it,(it.v-1+d)%#it.o+1,d)
   bp(1)
  end
 elseif btnp(4) then
  bp(2)
  it.go()
 end
 for i in all(items) do i.vt=max(0,i.vt-1) end
end

-- old value rolls out, new in
function setv(it,v,d)
 it.ov,it.v,it.dr,it.vt=it.o[it.v],v,d,6
 dset(it.i,v)
 apply()
end

function drmenu()
 -- a quote rolls by on top
 clp(0,0,31,12)
 print("\^t"..qs[qi],32-qt,2,qi==1 and 5 or 4)
 clp(0,0,31,31)
 for i=0,31 do
  if (i+fc\3)%4<2 then pset(i,13,2) end
 end
 -- list (rows 14-31, col 31
 -- is the scrollbar)
 local ys=flr(sc+.5)
 clp(0,14,30,31)
 ditems(ys)
 local y=flr(bry+.5)-ys
 rectfill(0,y-1,30,y+5,4)
 local gx=fc%48*2-16
 line(gx,y+5,gx+6,y-1,5)
 if clp(0,max(14,y-1),30,min(31,y+5)) then
  ditems(ys,0)
 end
 clp(0,0,31,31)
 line(31,14,31,31,1)
 local h=54\#items
 local ty=14+flr((18-h)*sc/((#items-3)*6)+.5)
 line(31,ty,31,ty+h-1,4)
end

function ditems(ys,c)
 local b0,b1,b2,b3=k0,k1,k2,k3
 for k=1,#items do
  local it=items[k]
  local y=15+(k-1)*6-ys
  if y>8 and y<32 then
   clp(b0,b1,b2,b3)
   print(it.n,0,y,c or 3)
   if it.o then
    if clp(max(b0,20),max(b1,y),b2,min(b3,y+4)) then
     local o=it.vt*(it.dr or 0)
     local s=it.o[it.v]
     print(s,32-#s*4,y+o,c or 5)
     if o~=0 then
      s=it.ov
      print(s,32-#s*4,y+o-6*it.dr,c or 5)
     end
    end
   else
    print(">",k==sel and 27+fc\4%2 or 28,y,c or 5)
   end
  end
 end
 clp(b0,b1,b2,b3)
end

-->8
-- sounds, packed in a string:
-- "slot,speed,note,note,../.."
-- each note is the raw 16-bit
-- pico-8 note word in hex
function mksfx()
 for s in all(split("0,2,0730,0535/1,2,0869,0870,5675/2,3,0b64,0b68,0b6b,0b70,5770/3,3,08f0,06eb,56e4/4,1,053e,0339/5,5,0a24,0a2b,0a30,0a37,083c,563c/6,4,168a,168d,1690,1693,1696,1699,169c,169f,16a2,16a5,16a8,16ab,14ae,14b1,14b4,54b7/7,2,06f7,54fc/8,1,53bc/9,3,0af0,0af7,5afc/10,2,1a98,5a93/11,2,082b,5830/12,2,082b,5826/13,4,0964,096b,5970/14,5,0b64,0b6b,0b70,0b6b,0b70,5b77/15,6,0d64,0d68,0d6b,2d70,2d70,5b70","/")) do
  local p=split(s,",",false)
  local a=0x3200+tonum(p[1])*68
  memset(a,0,68)
  for k=3,#p do poke2(a+k*2-6,tonum("0x"..p[k])) end
  poke(a+65,tonum(p[2]),#p-2,0)
 end
end

-->8
-- dot games collection: back
-- to the list from the pause
-- menu (added when packed)
dg_init=_init
function _init()
 dg_init()
 menuitem(5,"all dot games",function() load"dotgames.p8" end)
end
