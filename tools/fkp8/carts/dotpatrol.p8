pico-8 cartridge // http://www.pico-8.com
version 41
__lua__
-- dot patrol
-- mine + uxo safety drills on
-- a 32x32 led dot display
--
-- patrol: walk the track up to
-- the flag. ⬅️➡️⬆️⬇️ walk
--  ❎ look: spot signs, danger
--   zones, odd objects and
--   tripwires before you get
--   close. spotting = stop!
--  at a fork take the branch
--  without a warning marker.
-- drills: ⬆️⬇️ pick, 🅾️ answer
-- probe: ⬅️➡️⬆️⬇️ face a square
--  or step onto cleared ground
--  🅾️ = look, feel, probe it
-- learn: every rule as a card
--
-- engine: the scene is drawn
-- at 32x32 into the sprite
-- sheet in colours 0-5 =
-- brightness. render() pokes
-- one round led dot per pixel.

-- led look per level 0-5:
-- corner,edge,centre colours
lc=split("011122233344455556",1)
-- 4 tints x 6 screen colours
tints=split"128,132,4,9,10,135,129,131,3,139,11,138,128,130,136,8,142,15,129,1,131,140,12,7"

-->8
-- the lesson

-- markings + danger zones:
-- name;meaning;shape (rows,
-- digit = brightness)
hzd=split("mine sign;mined area - never go past it;..5../.5.5./55555/..3..|stone pile;improvised mine marking;.4./434|crater;craters and dug earth - mines may be near;.333./3...3/.333.|bright wire;bright wires or objects - never touch;5...5/.5.5./..5..|marked post;a post used as a marker - danger;5/3/3/3|odd shape;odd shapes in the ground - suspect them;.33./3333|wreck;abandoned vehicle - danger zone;..44.../.4444../4444444/.3.3.3.|ruin;abandoned house or plot - danger zone;3.33.3/3....3/3....3/333333|trench;trenches and old positions - danger zone;3.3.3.3/.3.3.3.|depot;military site or depot - danger zone;44.44/44.44","|")

-- objects: name;group;shape
itd=split("bomb;1;..3333.4./.33333344/.33333344/..3333.4.|bomblet;1;2.../.333/.333|mortar bomb;2;..333..4/.3333344/..333..4|shell;2;44333../4433333/44333..|rocket;2;4......../433333332/4........|hand grenade;3;.55./3333/3333/.33.|ap mine;4;.444./33333|at mine;4;..444../3333333/3333333|ied;4;5..5./.5.5./3333/3333","|")

grn=split"dropped,fired,thrown,placed"
gex=split("group 1, dropped: bombs, cluster bombs, bomblets|group 2, fired: shells, mortar bombs, rockets, missiles, launcher grenades|group 3, thrown: hand grenades|group 4, placed: mines, explosives, fuzes, detonators, ieds","|")

-- drills, one step each:
-- question;answer;wrong;why
-- @i ied step, @g which group,
-- @r report, @p probe game
dri={
"found something odd. now?;back off;go look,pick up,kick it,poke it;keep away from it - and mind traps on the way back|next?;mark it;move on,cover it,ignore;mark the place so nobody walks into it|next?;warn;go on,hide it,ignore;warn the squad and tell the commander|@i|look around you?;5m+20m;no need,later;check 5 m, then 20 m round you for more devices|4c step 1?;confirm;cordon,control,clear;confirm: from a safe spot - look, take a photo, assess the situation|@g|4c step 2?;clear;confirm,cordon,control;clear: all leave the zone, from the inside out. keep it in sight|how far away?;100m+;5m,10m,25m;stay at least 100 m away|4c step 3?;cordon;clear,control,confirm;cordon: close the zone - fragments fly 360 degrees|4c step 4?;control;cordon,clear,confirm;control: set up a control point, keep watch, ask about the safe radius|@r",
"tripwire! now?;freeze;jump it,cut it,pull it;mines! shout it. everyone stays where he is|is it alone?;never;yes,maybe;a mine never comes alone|next?;report;go on,check it,dig;assess the situation, then inform the commander|can you move now?;wait;yes,run back;don't move until the commander gives the order|order: get out. how?;probe;run,jump,walk;to a safe zone: look, feel, probe your way|then?;mark it;hide it,leave it;mark the mined spot and the way out",
"boom! buddy hit. now?;freeze;run in,shout,drive in;stop! everyone stays put - a mine never comes alone|no help yet. so?;probe;run in,crawl in,go back;probe a mine-free path to him|probe angle?;30 deg;90 deg,60 deg;probe at 30 degrees - never straight down|probe spacing?;2x4 cm;10x10cm,20x20cm;every 2 cm across, every 4 cm forward|@p|you reached him. now?;1st aid;drag him,walk out;self and buddy aid: give first aid now|then?;wait;walk out,drag him;wait for more help. stay calm and keep to the rules"
}
iedq="it's an ied. expect?;more ied;nothing,traffic,rain;more devices - and an ambush may be waiting"
rep="report: who?;callsign;coords,dtg,route;who: your callsign|report: what?;type;callsign,route,dtg;what: group, type, colour, size, writing on it|report: where?;coords;dtg,type,callsign;where: the place, with coordinates|report: when?;dtg;coords,route,type;when: date time group, like 200930b nov09|report: how?;route;type,callsign,coords;how: approach route, marking, contact person"

cards=split("stop!;found something odd? stop at once. don't touch it, don't move it|k.m.w.;keep away (mind traps) - mark the place - warn the squad and the commander|4 c;confirm - clear - cordon - control|confirm;from a safe spot: look, take a photo, assess. think of: commander, wounded, help, enemy|clear;everyone not needed leaves the zone, from the inside out. keep it in sight|cordon;close the zone. at least 100 m - fragments fly 360 degrees|control;set up a control point (icp), keep it all under control, report by the sop, ask about the safe radius|report;who: callsign. what: group, type, colour, size, writing. where: coordinates. when: dtg. how: route, marking, contact|groups;1 dropped: bombs, bomblets. 2 fired: shells, mortar bombs, rockets. 3 thrown: hand grenades. 4 placed: mines, explosives, fuzes, ieds|zones;trenches and positions, empty houses and plots, wrecks, broken bridges and roads, military sites, depots|signs;mine signs, tripwires, stone piles, craters, dug earth, marker posts, odd shapes, bright wires and objects|mines!;shout mines! all stay put. a mine never comes alone. don't move till the commander orders|ied!;all stay put. expect more devices and an ambush. check 5 m, then 20 m. then get 100 m+ away|probe;look - feel - probe. probe at 30 degrees, every 2 cm across and every 4 cm forward|accident;probe a path to him, probe 50 cm round him, give first aid, wait for help. stay calm!","|")

-- missions: r road, f fork,
-- z danger zone, i object,
-- w tripwire, a accident
plans=split"rfrir,rzfwr,rfaizr"
dd=split"1,-1,0,0,0,0,1,-1"

-->8
-- setup + helpers

function _init()
 pal()
 cls()
 mksfx()
 cartdata"dotpatrol_v1"
 best=dget(0)
 items={
  {n="patrol",go=newgame},
  {n="learn",go=function()
   go"learn"
   cn=1
   card()
  end},
  {n="text",v=2,o=split"slo,mid,fst"},
  {n="dots",v=1,o=split"rnd,sqr,pls,sml"},
  {n="tint",v=1,o=split"yel,grn,red,blu"},
  {n="glow",v=1,o=split"off,on"},
  {n="brite",v=5,o=split("1,2,3,4,5",",",false)},
  {n="sfx",v=2,o=split"off,on"},
 }
 byn={}
 for it in all(items) do
  byn[it.n]=it
  it.d=it.v
  it.vt=0
 end
 hn,ht,hs,its={},{},{},{}
 for s in all(hzd) do
  local a=split(s,";",false)
  add(hn,a[1])
  add(ht,a[2])
  add(hs,shp(a[3]))
 end
 for s in all(itd) do
  local a=split(s,";",false)
  add(its,{n=a[1],g=tonum(a[2]),s=shp(a[3])})
 end
 fu={boot=upboot,menu=upmenu,learn=uplearn,play=upplay,drill=updrill,probe=upprobe,boom=upboom,done=updone,fail=upfail}
 fd={boot=drboot,menu=drmenu,learn=drlearn,play=drplay,drill=drdrill,probe=drprobe,boom=drboom,done=drdone,fail=drfail}
 dl={}
 for i=0,1023 do dl[i]=-1 end
 fc,tke,tks,bl,hz=0,0,"",{},{}
 wl_,k0,k1,k2,k3=31,0,0,31,31
 apply()
 go("boot",true)
 menuitem(1,"main menu",tomenu)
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
 local s=gv"dots"
 r0,r1,r2={},{},{}
 for l=0,5 do
  local k,e,c=lc[l*3+1],lc[l*3+2],lc[l*3+3]
  local a,b=rw(k,e,k),rw(e,c,e)
  if s==2 then a=rw(e,e,e)
  elseif s==3 then a=rw(0,e,0)
  elseif s==4 then a,b=rw(c,c,0),rw(c,c,0) end
  r0[l],r1[l],r2[l]=a,b,s==4 and 0 or a
 end
 local br=gv"brite"
 bt={}
 for c=0,15 do
  local v=min(c,5)
  bt[c]=v>0 and max(1,flr(v*(br+3)/8+.5)) or 0
 end
 glow=gv"glow"==2
 snd=gv"sfx"==2
 spd=({.6,1,1.5})[gv"text"]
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
 local x=17-#s*2
 rectfill(x-1,y-1,x+#s*4-1,y+5,0)
 print(s,x,y,c)
end

-- centred big (2x) text
function cbig(s,y,c)
 local x=17-#s*4
 rectfill(x-1,y-1,x+#s*8-2,y+10,0)
 print("\^w\^t"..s,x,y,c)
end

-- the ticker: one line that
-- scrolls when it doesn't fit
function say(s) tks,tke=s,0 end

-- still showing its message?
function ton() return tke<max(60,(#tks*4+32)/spd) end

-- e = frames since it started
-- tl = tall letters
function tick(s,y,c,e,tl)
 local w=#s*4
 local x=w<33 and 16-w\2 or 32-flr(e*spd)%(w+32)
 rectfill(0,y-1,31,y+(tl and 10 or 5),0)
 print((tl and "\^t" or "")..s,x,y,c)
end

-- "row/row/.." -> pixel list
function shp(s)
 local p,r={},split(s,"/",false)
 for j=1,#r do
  for i=1,#r[j] do
   local c=sub(r[j],i,i)
   if c~="." then add(p,{i-1,j-1,tonum(c)}) end
  end
 end
 p.w,p.h=#r[1],#r
 return p
end

-- f = draw all at that level
function dshp(p,x,y,f)
 for q in all(p) do pset(x+q[1],y+q[2],f or q[3]) end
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
 t=min(t+1,9999)
 tke=min(tke+1,9999)
 if wp<32 then wp+=3 end
 fu[st]()
end

function _draw()
 -- draw scene into sprite sheet
 poke(0x5f55,0x00)
 wl_=min(wp,31)
 clp(0,0,31,31)
 rectfill(0,0,31,31,0)
 fd[st]()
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
-- always redrawn (heals the
-- pause menu, new dot shapes)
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
-- boot, menu, list, cards

function upboot()
 local k=t-48
 if t==1 then bp(6) end
 if t==24 then bp(7) end
 if k>=15 and k<36 and k%3==0 then bp(4) end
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
  print(sub("patrol",1,max(0,k\3-4)),4,15,3)
  rectfill(2,24,29,25,1)
  rectfill(2,24,2+mid(0,k-30,27),25,5)
 end
end

-- menu: a demo map scrolls by
-- with a patrol walking it
function tomenu()
 gen"rfzrfzr"
 by=mh-14
 sel,top,sc,bry=1,0,0,15
 go"menu"
end

function upmenu()
 if fc%5==0 then
  by-=1
  if by<12 then by=mh-14 end
 end
 uplist(#items)
 local it=items[sel]
 local d=(btnp(0) and -1 or 0)+(btnp(1) and 1 or 0)
 if it.o then
  if btnp(4) then d=1 end
  if btnp(5) and it.v~=it.d then
   setv(it,it.d,sgn(it.d-it.v))
   bp(3)
  elseif d~=0 then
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
 apply()
end

function drmenu()
 clp(0,0,31,12)
 drmap(by-8,0,13)
 pset(rc[by],8,5)
 drlist(items)
end

-- list in rows 14-31 (menu and
-- drill answers share it)
function uplist(n)
 if btnp(2) then sel=(sel-2)%n+1 bp(0) end
 if btnp(3) then sel=sel%n+1 bp(0) end
 scr()
end

function scr()
 if sel<=top then top=sel-1 end
 if sel>top+3 then top=sel-3 end
 sc=ease(sc,top*6)
 bry=ease(bry,15+(sel-1)*6)
end

function drlist(l)
 clp(0,0,31,31)
 for i=0,31 do
  if (i+fc\3)%4<2 then pset(i,13,2) end
 end
 local ys=flr(sc+.5)
 clp(0,14,30,31)
 ditems(l,ys)
 -- selection bar + glint
 local y=flr(bry+.5)-ys
 rectfill(0,y-1,30,y+5,4)
 local gx=fc%48*2-16
 line(gx,y+5,gx+6,y-1,5)
 -- the list again in colour 0
 -- clipped to the bar
 if clp(0,max(14,y-1),30,min(31,y+5)) then
  ditems(l,ys,0)
 end
 clp(0,0,31,31)
 if #l>3 then
  line(31,14,31,31,1)
  local h=54\#l
  local ty=14+flr((18-h)*sc/((#l-3)*6)+.5)
  line(31,ty,31,ty+h-1,4)
 end
end

function ditems(l,ys,c)
 local b0,b1,b2,b3=k0,k1,k2,k3
 for k=1,#l do
  local it=l[k]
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
   elseif it.go then
    print(">",k==sel and 27+fc\4%2 or 28,y,c or 5)
   end
  end
 end
 clp(b0,b1,b2,b3)
end

-- learn: one card per rule
function uplearn()
 local d=(btnp(1) and 1 or 0)-(btnp(0) and 1 or 0)
 if btnp(4) then d=1 end
 if d~=0 then
  cn=(cn-1+d)%#cards+1
  card()
  bp(7)
 end
 if btnp(5) then
  bp(3)
  tomenu()
 end
end

function card()
 local a=split(cards[cn],";",false)
 cti=a[1]
 say(a[2])
end

function drlearn()
 ctext(cti,1,5)
 for x=0,31 do
  if (x+fc\3)%4<2 then pset(x,8,2) end
 end
 tick(tks,12,4,tke,1)
 local s=cn.."/"..#cards
 print(s,17-#s*2,26,2)
end

-->8
-- patrol

function newgame()
 ms,score=1,0
 startm()
end

function startm()
 sc0,mis,ns,nfol,acc,bl,pre=score,0,0,2,nil,{},""
 local p=plans[ms]
 if not p then
  local a,b=split"f,z,r",split"i,w,a"
  p="r"..rnd(a)..rnd(b)..rnd(a)..rnd(b).."r"
 end
 gen(p)
 nh=#hz
 uy=mh-8
 ux=rc[uy]
 ftrail()
 hc=0
 go"play"
 say("mission "..ms..": walk to the flag. ❎ = look")
end

-- map 32 wide. m[]: 0 field,
-- 1 track, 3 track with mine,
-- 4 object. rc[y] = safe x
function gen(p)
 mh=#p*14+24
 m,rc,hz,acy={},{},{},-99
 for i=0,mh*32-1 do m[i]=0 end
 local x,y=16,mh-1
 local function rd(c,v)
  for i=c-1,c+1 do m[y*32+i]=v or 1 end
 end
 for s=0,#p+1 do
  local c,y0,dg=sub(p,s,s),y,rnd{-1,1}
  if s==0 then c="" end
  if c=="z" then dg=x<16 and 1 or -1 end
  for r=0,c=="" and 11 or 13 do
   -- fork: two branches, the
   -- dg one mined
   local d=c=="f" and mid(0,min(r-1,12-r),3)*2 or 0
   if d>0 then
    rd(x-d)
    rd(x+d)
    if d==6 and r>4 and r<9 then rd(x+dg*6,3) end
   else
    if r>0 and c~="f" and c~="z" and rnd()<.25 then
     x=mid(9,x+rnd{-1,1},22)
    end
    rd(x)
    if r==7 then
     if c=="w" then
      rd(x,3)
      add(hz,{k=12,x=x-1,y=y,w=3,h=1,f=0})
     elseif c=="i" then
      add(hz,{k=11,x=x,y=y,w=1,h=1,f=0})
     elseif c=="a" then
      acy=y
     end
    end
    -- side path to a danger zone
    if c=="z" and r>5 and r<9 then
     for i=2,9 do m[y*32+x+dg*i]=i>5 and 3 or 1 end
    end
   end
   rc[y]=x-dg*d
   y-=1
  end
  local k
  if c=="f" then
   k=1+flr(rnd(6))
   place(k,dg<0 and x-4 or x+5-hs[k].w,y0-3-hs[k].h)
  elseif c=="z" then
   k=7+flr(rnd(4))
   place(k,dg>0 and x+10 or x-9-hs[k].w,y0-5-hs[k].h)
  end
  if c~="" then side(y0,c=="r" and 2 or 1) end
 end
end

function place(k,x,y)
 local s=hs[k]
 for j=0,s.h-1 do
  for i=0,s.w-1 do m[(y+j)*32+x+i]=4 end
 end
 add(hz,{k=k,x=x,y=y,w=s.w,h=s.h,f=0})
end

-- extra things to spot in the
-- fields of a segment
function side(y0,n)
 for q=1,n do
  local k=1+flr(rnd(10))
  local s=hs[k]
  for try=1,20 do
   local x,y,ok=flr(rnd(33-s.w)),y0-1-flr(rnd(12-s.h)),true
   for j=y-1,y+s.h do
    for i=max(0,x-1),min(31,x+s.w) do
     if m[j*32+i]~=0 then ok=false end
    end
   end
   if ok then
    place(k,x,y)
    break
   end
  end
 end
end

-- squad trail behind you
function ftrail()
 tr={}
 for k=1,9 do add(tr,{rc[uy+k] or ux,uy+k}) end
 cy=mid(0,uy-20,mh-32)
end

-- one step if it is track
function step(dx,dy)
 local x,y=ux+dx,uy+dy
 local v=m[y*32+x]
 if (dx~=0 or dy~=0) and x>=0 and x<32 and v and v%2==1 then
  add(tr,{ux,uy},1)
  tr[13]=nil
  ux,uy=x,y
  bp(13)
  if v==3 then
   why="you walked into a mined area. never pass a warning marker or enter a danger zone"
   for o in all(hz) do
    if o.k==12 and o.y==y then why="you walked into a tripwire. look for wires!" end
   end
   add(bl,{x=x,y=y,t=0})
   bp(10)
   go("boom",true)
  end
  return true
 end
end

function upplay()
 for b in all(bl) do
  b.t+=1
  if b.t>20 then del(bl,b) end
 end
 for o in all(hz) do o.f=max(0,o.f-1) end
 if acc then
  -- a buddy walks off the track
  acc.t+=1
  if acc.t==40 then
   add(bl,{x=acc.x+4*acc.d,y=acc.y,t=0})
   bp(10)
   say"boom! a mine!"
  end
  if acc.t>80 then drill(3) end
  return
 end
 -- walk (forward first)
 local dx=(btn(1) and 1 or 0)-(btn(0) and 1 or 0)
 local dy=(btn(3) and 1 or 0)-(btn(2) and 1 or 0)
 hc=(dx~=0 or dy~=0) and hc+1 or 0
 if hc==1 or hc>6 and hc%3==0 then
  if not step(0,dy) then step(dx,0) end
  if st~="play" then return end
 end
 cy=mid(0,uy-20,mh-32)
 -- ❎ look: the nearest thing
 -- on screen not seen yet
 if btnp(5) then
  local b,bd
  for o in all(hz) do
   local d=abs(o.y+o.h\2-uy)+abs(o.x+o.w\2-ux)\2
   if not o.s and o.y-cy<32 and o.y+o.h>cy and (not bd or d<bd) then b,bd=o,d end
  end
  if b then
   b.s,b.f=true,20
   score+=10
   ns+=1
   bp(18)
   if b.k>10 then
    ho,pre=b,"stop! "
    drill(b.k-10)
    return
   end
   say(hn[b.k]..": "..ht[b.k])
  else
   say"nothing new"
  end
 end
 for o in all(hz) do
  if not o.s then
   -- walked up to an object
   if o.k==11 and abs(o.x-ux)+abs(o.y-uy)<4 then
    o.s,ho,pre=true,o,"too close! "
    mis+=1
    bp(20)
    drill(1)
    return
   end
   if o.k<11 and o.y>uy+6 and not o.m then
    o.m=true
    mis+=1
    score-=5
    bp(12)
    say("missed: "..hn[o.k].." - "..ht[o.k])
   end
  end
 end
 -- a buddy leaves the track
 if uy<=acy then
  acy=-99
  if nfol>0 then
   local p=tr[3]
   acc={x=p[1],y=p[2],d=p[1]<16 and -1 or 1,t=0}
   say"your buddy steps off the track..."
  end
 end
 if uy<4 then
  score+=50
  if score>best then
   best=score
   dset(0,best)
  end
  bp(9)
  go"done"
  say("spotted "..ns.."/"..nh..", mistakes "..mis..", best "..best..". 🅾️ next")
 end
end

-- map rows cy.. into screen
-- rows y0..y0+h-1
function drmap(cy,y0,h)
 for r=0,h-1 do
  local y=cy+r
  for x=0,31 do
   local v=m[y*32+x]
   if v and v%2==1 then
    pset(x,y0+r,2)
   elseif (x*7+y*5)%29==0 then
    pset(x,y0+r,1)
   end
  end
 end
 for o in all(hz) do
  -- flashes when spotted,
  -- dim once checked
  local x,y,f=o.x,o.y-cy+y0,o.f>0 and fc%4<2 and 5 or (o.s or o.m) and 3
  if o.k<11 then
   dshp(hs[o.k],x,y,f or o.k==4 and fc%16<8 and 2)
  elseif o.k==11 then
   pset(x,y,f or fc%40<4 and 5 or 3)
  else
   -- tripwire between stakes
   line(x-1,y,x+3,y,f or 3)
   pset(x-1,y-1,4)
   pset(x+3,y-1,4)
   pset(x+fc\4%3,y,5)
  end
 end
 -- the flag
 local x,y=rc[2],2-cy+y0
 line(x,y,x,y+3,3)
 rectfill(x+1,y,x+2,y+1,fc%10<5 and 5 or 4)
end

function drplay()
 drmap(cy,0,32)
 for k=1,nfol do
  local p=tr[k*3]
  if acc and k==1 then
   local t=acc.t
   pset(acc.x+min(t\8,4)*acc.d,acc.y-cy,t<40 and 3 or fc%10<5 and 4 or 1)
  elseif p then
   pset(p[1],p[2]-cy,3)
  end
 end
 pset(ux,uy-cy,5)
 for b in all(bl) do
  circ(b.x,b.y-cy,b.t\3,max(1,5-b.t\5))
 end
 if ton() then tick(tks,0,5,tke) end
end

function upboom()
 for b in all(bl) do b.t+=1 end
 if t>45 then
  go"fail"
  say(why)
 end
end

function drboom()
 drplay()
 if t<5 then rectfill(0,0,31,31,5-t) end
end

function upfail()
 if t>30 then
  if btnp(4) then
   score=sc0
   startm()
  elseif btnp(5) then
   tomenu()
  end
 end
end

function drfail()
 zoom(-.3,2)
 if t\6%2==0 then cbig("boom",1,5) end
 tick(tks,14,4,tke)
 if t>30 and t\8%2==0 then
  rectfill(1,24,30,30,0)
  print("🅾️retry",2,25,4)
 end
end

function updone()
 if t>30 then
  if btnp(4) then
   ms+=1
   startm()
  elseif btnp(5) then
   tomenu()
  end
 end
end

function drdone()
 zoom(.4,3)
 ctext("m"..ms.." clear",1,5)
 cbig(tostr(score),8,5)
 -- stars: fewer mistakes
 local s=mis<1 and 3 or mis<3 and 2 or 1
 for k=1,3 do
  local x,c=k*8,k<=s and 5 or 1
  line(x-1,21,x+1,21,c)
  line(x,20,x,22,c)
 end
 tick(tks,25,3,tke)
end

-->8
-- drills

function drill(k)
 dk,ds,di,it=k,{},0,rnd(its)
 for s in all(split(dri[k],"|")) do
  if s=="@g" then
   add(ds,{"object: "..it.n..". which group?",grn[it.g],"",gex[it.g],f=1})
  elseif s=="@r" then
   for r in all(split(rep,"|")) do add(ds,split(r,";",false)) end
  elseif s=="@i" then
   if it.n=="ied" then add(ds,split(iedq,";",false)) end
  else
   add(ds,s=="@p" and s or split(s,";",false))
  end
 end
 pxt=({12,13,20})[k]
 px,sqo,wv,ph,mk,cdn,icp,aid,sqg=pxt,0,0,0
 go"drill"
 nextq()
end

function nextq()
 di+=1
 cq=ds[di]
 if not cq then return endrill() end
 if cq=="@p" then return startprobe() end
 dph,t,tm,ops=1,0,0,{}
 if cq.f then
  for g in all(grn) do add(ops,{n=g}) end
 else
  -- right answer + 2 wrong,
  -- shuffled
  local b=split(cq[3],",",false)
  add(ops,{n=cq[2]})
  for k=1,min(2,#b) do
   local w=rnd(b)
   del(b,w)
   add(ops,{n=w})
  end
  for i=#ops,2,-1 do
   local j=1+flr(rnd(i))
   ops[i],ops[j]=ops[j],ops[i]
  end
 end
 sel,top,sc,bry=1,0,0,15
 say(pre..cq[1])
 pre=""
end

function updrill()
 tm+=1
 px=ease(px,pxt)
 if sqg then sqo+=.4 end
 wv=max(0,wv-1)
 ph=max(0,ph-1)
 if dph==1 then
  uplist(#ops)
  if btnp(4) and t>8 then
   rok=ops[sel].n==cq[2]
   -- bar slides to the answer
   for i=1,#ops do
    if ops[i].n==cq[2] then sel=i end
   end
   if rok then
    score+=tm<150 and 15 or 10
    bp(19)
   else
    mis+=1
    bp(20)
   end
   act(cq[2])
   say((rok and "right! " or "no - "..cq[2].."! ")..cq[4])
   dph,t=2,0
  end
 else
  scr()
  if t>15 and btnp(4) then
   bp(2)
   nextq()
  end
 end
end

-- show the answer in the scene
function act(w)
 if w=="back off" then pxt=18
 elseif w=="mark it" then mk=pxt-4
 elseif w=="warn" or w=="report" then wv=45
 elseif w=="confirm" then ph=10
 elseif w=="clear" then sqg=1
 elseif w=="100m+" then pxt=25
 elseif w=="cordon" then cdn=1
 elseif w=="control" then icp=1
 elseif w=="probe" then pxt=dk==3 and 8 or 22
 elseif w=="1st aid" then aid=1 end
end

function endrill()
 if dk<3 then
  -- eod deals with it
  del(hz,ho)
  add(bl,{x=ho.x+1,y=ho.y,t=0})
  for i=0,31 do
   if m[ho.y*32+i]==3 then m[ho.y*32+i]=1 end
  end
  uy=ho.y+(dk==1 and 7 or 4)
  ux=rc[uy]
  ftrail()
  say(dk==1 and "eod blew it up. if asked: send a detailed report + sketch" or "eod cleared the wire. stay on the track!")
 else
  nfol-=1
  acc=nil
  say"buddy flown out. never leave the track!"
 end
 bp(10)
 go"play"
end

-- side view (rows 6-12): the
-- find, you + squad, markers
function fig(x,c)
 pset(x,7,c)
 line(x,8,x,10,c)
 pset(x-1,11,c)
 pset(x+1,11,c)
end

function scene()
 for x=0,31,2 do pset(x,12,1) end
 if dk==1 then
  dshp(it.s,1,12-it.s.h,ph>4 and 5)
 elseif dk==2 then
  line(1,10,10,10,4)
  line(1,9,1,11,3)
  line(10,9,10,11,3)
 else
  local c=aid and 3 or fc%20<10 and 5 or 2
  line(2,11,5,11,c)
  pset(1,10,c)
 end
 if mk then
  line(mk,8,mk,11,3)
  pset(mk+1,8,5)
  pset(mk+1,9,4)
 end
 if cdn then
  for x=12,31 do
   if x%5==2 then
    line(x,9,x,11,2)
   elseif (x+fc\4)%3>0 then
    pset(x,9,3)
   end
  end
 end
 if icp then
  pset(30,8,4)
  line(29,9,31,9,4)
  line(28,10,31,10,4)
 end
 local x=flr(px+.5)
 fig(x+4+sqo,2)
 fig(x+8+sqo,2)
 fig(x,5)
 if wv>0 and fc%8<4 then
  pset(x+2,7,5)
  pset(x+3,6,5)
  pset(x+3,8,5)
 end
end

function drdrill()
 line(0,6,30*di\#ds,6,1)
 scene()
 tick(tks,0,dph==1 and 5 or 4,tke)
 drlist(ops)
 if dph==2 and t<12 then
  rect(0,0,31,31,rok and 4 or t%4<2 and 5 or 0)
 end
end

-->8
-- probe: 8x6 squares of 4x4
-- dots. g[]: 0 ground, 1 mine,
-- 2 wire (hidden), 3 probed,
-- 4 mine found, 5 wire found

function startprobe()
 g={}
 for i=0,47 do
  g[i]=i>39 and 3 or rnd()<.28 and (rnd()<.3 and 2 or 1) or 0
 end
 vx,vy=1+flr(rnd(6)),flr(rnd(2))
 -- 3x3 round him is clear
 for j=-1,1 do
  for i=-1,1 do
   if vy+j>=0 then g[(vy+j)*8+vx+i]=0 end
  end
 end
 -- a clear way from the track
 local x,y=vx,vy+1
 while y<5 do
  g[y*8+x]=0
  if rnd()<.4 then
   x=mid(0,x+rnd{-1,1},7)
  else
   y+=1
  end
 end
 qx,qy,fx,fy,pa=x,5,x,4,-1
 go"probe"
 say"probe a safe way to him: 🅾️"
end

function in8(x,y) return x>=0 and x<8 and y>=0 and y<6 end

function found(s)
 score+=10
 bp(15)
 say(s.." found! marked - go round it")
end

function upprobe()
 if pa>=0 then
  -- look, feel, then 6 probes
  pa+=1
  local i=fy*8+fx
  local v=g[i]
  if pa==12 then say"feel" end
  if pa==24 then
   if v==2 then
    g[i],pa=5,-1
    found"wire"
    return
   end
   say"probe"
  end
  if pa>24 and pa%4==0 then
   bp(4)
   local k=(pa-24)\4
   if v==1 and k==ck then
    g[i],pa=4,-1
    found"mine"
   elseif k>5 then
    g[i],pa=3,-1
   end
  end
  return
 end
 local dx=(btnp(1) and 1 or 0)-(btnp(0) and 1 or 0)
 local dy=(btnp(3) and 1 or 0)-(btnp(2) and 1 or 0)
 if dy~=0 then dx=0 end
 local x,y=qx+dx,qy+dy
 if (dx~=0 or dy~=0) and in8(x,y) then
  fx,fy=x,y
  -- step only onto probed ground
  if g[y*8+x]==3 then
   qx,qy=x,y
   bp(13)
   if in8(x+dx,y+dy) then fx,fy=x+dx,y+dy end
  end
 end
 if btnp(4) then
  if fx==vx and fy==vy then
   say"probe 50 cm round him first"
  elseif g[fy*8+fx]<3 then
   pa,ck=0,1+flr(rnd(6))
   say"look"
   bp(2)
  end
 end
 -- next to him, all round him
 -- probed: done
 local ok=abs(qx-vx)+abs(qy-vy)==1
 for d=1,4 do
  local x,y=vx+dd[d],vy+dd[d+4]
  if in8(x,y) and g[y*8+x]~=3 then ok=false end
 end
 if ok then
  go"drill"
  nextq()
 end
end

function drprobe()
 for j=0,5 do
  for i=0,7 do
   local x,y,v=i*4,7+j*4,g[j*8+i]
   if j>4 then
    rectfill(x,y,x+2,y+2,2)
   elseif v==3 then
    -- the probe pattern
    line(x,y,x+2,y,2)
    line(x,y+2,x+2,y+2,2)
   elseif v==4 then
    pset(x+1,y,5)
    line(x,y+2,x+2,y+2,fc%8<4 and 5 or 3)
   elseif v==5 then
    line(x,y+1,x+2,y+1,4)
   else
    pset(x+1,y+1,1)
   end
  end
 end
 -- him
 local x,y,c=vx*4,7+vy*4,fc%20<10 and 5 or 3
 line(x,y+2,x+2,y+2,c)
 pset(x+2,y+1,c)
 -- the square you work on
 x,y=fx*4,7+fy*4
 if pa<0 then
  rect(x-1,y-1,x+3,y+3,fc%8<4 and 3 or 1)
 elseif pa<12 then
  rect(x-1,y-1,x+3,y+3,pa%4<2 and 5 or 2)
 elseif pa<24 then
  local h=y+2-(pa-12)\4
  line(x,h,x+2,h,4)
 else
  local k=(pa-24)\4
  for q=0,k do
   local u,w=x+q%3,y+2-q\3*2
   pset(u,w,q==k and 5 or 2)
   if q==k then line(qx*4+1,8+qy*4,u,w,3) end
  end
 end
 rectfill(qx*4,7+qy*4,qx*4+2,9+qy*4,5)
 tick(tks,0,4,tke)
end

-->8
-- sounds, packed in a string:
-- "slot,speed,note,note,../.."
-- each note is the raw 16-bit
-- pico-8 note word in hex
function mksfx()
 for s in all(split("0,2,0730,0535/1,2,0869,0870,5675/2,3,0b64,0b68,0b6b,0b70,5770/3,3,08f0,06eb,56e4/4,1,053e,0339/5,5,0a24,0a2b,0a30,0a37,083c,563c/6,4,168a,168d,1690,1693,1696,1699,169c,169f,16a2,16a5,16a8,16ab,14ae,14b1,14b4,54b7/7,2,06f7,54fc/9,5,0b64,0b6b,0b70,096b,0b70,5b77/10,3,0f9e,0f9c,0d9a,0d98,0b96,0b94,0992,0990,078e,078c,058a,5588/12,2,0937,0937,0000,0937/13,1,5394/15,1,087c,5674/18,2,073a/19,3,0b70,0b77,5b7c/20,2,3c98,5b8c","/")) do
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
