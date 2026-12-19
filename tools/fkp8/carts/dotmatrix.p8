pico-8 cartridge // http://www.pico-8.com
version 41
__lua__
-- dot matrix ui test
-- a 32x32 led panel with
-- yellow dots: boot anim,
-- animated settings menu
-- and test patterns
--
-- ⬆️⬇️ pick a setting
-- ⬅️➡️ change it (🅾️ = next)
-- 🅾️ run test / boot
-- ❎ reset setting / back
--
-- how it works: every frame
-- the scene is drawn at 32x32
-- into the sprite sheet
-- (sprites 0-3,16-19,32-35,
-- 48-51) using colours 0-5 as
-- led brightness. render()
-- reads it back and pokes one
-- round led dot per pixel
-- straight to the screen.
-- so for a game: use normal
-- draw calls (print, rectfill,
-- line, spr...) in colours
-- 0 (off) to 5 (max).

-- led look per level:
-- {corner,edge,centre} in
-- screen colours 1-6, which
-- are remapped to a tint ramp
lc={[0]={0,1,1},{1,2,2},{2,3,3},{3,4,4},{4,5,5},{5,5,6}}

-- dark -> bright ramps
tints={
 {128,132,4,9,10,135},   -- yellow
 {129,131,3,139,11,138}, -- green
 {128,130,136,8,142,15}, -- red
 {129,1,131,140,12,7},   -- blue
}

pats={"lamp","ramp","check","sweep","rain","plasma","life","text"}

function _init()
 pal()
 cls()
 mksfx()
 items={
  {n="brite",v=5,o={"1","2","3","4","5"}},
  {n="glow",v=2,o={"off","on"}},
  {n="dots",v=1,o={"rnd","sqr","pls","sml"}},
  {n="tint",v=1,o={"yel","grn","red","blu"}},
  {n="scan",v=1,o={"off","on"}},
  {n="speed",v=2,o={"1","2","3"}},
  {n="sfx",v=2,o={"off","on"}},
  {n="test",go=function()
   go("test")
   pn=1
   initpat()
  end},
  {n="boot",go=function() go("boot") end},
 }
 byn={}
 for it in all(items) do
  byn[it.n]=it
  it.d=it.v
  it.vt=0
 end
 -- what each dot currently shows
 dl={}
 for i=0,1023 do dl[i]=0 end
 fc,sel,top,sc,by=0,1,0,0,8
 wl,k0,k1,k2,k3=31,0,0,31,31
 apply()
 go("boot",true)
 menuitem(1,"replay boot",function() go("boot") end)
end

function gv(n) return byn[n].v end

function bp(n) if snd then sfx(n) end end

-- switch screen (with a wipe)
function go(s,now)
 st,t=s,0
 wp=now and 32 or 0
end

-- push settings into the
-- palette and lookup tables
function apply()
 local tp=tints[gv"tint"]
 for k=1,6 do pal(k,tp[k],1) end
 -- dot shape: 3 pixel rows
 local s=gv"dots"
 r0,r1,r2={},{},{}
 for l=0,5 do
  local k,e,c=unpack(lc[l])
  local a,b
  if s==1 then a,b=rw(k,e,k),rw(e,c,e)
  elseif s==2 then a,b=rw(e,e,e),rw(e,c,e)
  elseif s==3 then a,b=rw(0,e,0),rw(e,c,e)
  else a,b=rw(c,c,0),rw(c,c,0) end
  r0[l],r1[l],r2[l]=a,b,s==4 and 0 or a
 end
 -- canvas colour -> level
 -- bt normal, bb scan-boosted
 local br=gv"brite"
 bt,bb={},{}
 for c=0,15 do
  local v=min(c,5)
  v=v>0 and max(1,flr(v*(br+3)/8+.5)) or 0
  bt[c],bb[c]=v,min(v+1,5)
 end
 glow=gv"glow"==2
 scan=gv"scan"==2
 snd=gv"sfx"==2
 spd=({.5,1,2})[gv"speed"]
end

-- 4 pixels as one poke2 value
-- (4th pixel = gap = black)
function rw(a,b,c) return a+b*16+c*256 end

-- clip that also respects the
-- wipe edge. remembers rect
-- in k0-k3 for nesting
function clp(x0,y0,x1,y1)
 x1=min(x1,wl)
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

-->8
-- update + draw loop

function _update()
 fc=(fc+1)%30000
 t+=1
 if wp<32 then wp+=3 end
 if st=="boot" then upboot()
 elseif st=="menu" then upmenu()
 else uptest() end
end

function _draw()
 -- draw scene into sprite sheet
 poke(0x5f55,0x00)
 wl=min(wp,31)
 clp(0,0,31,31)
 rectfill(0,0,31,31,0)
 if st=="boot" then drboot()
 elseif st=="menu" then drmenu()
 else drtest() end
 clip()
 -- wipe edge: bright line
 if wp<32 then line(wp,0,wp,31,5) end
 -- back to screen, show leds
 poke(0x5f55,0x60)
 render()
end

-- canvas (sprite sheet 32x32)
-- -> led dots on screen
function render()
 local r0,r1,r2,dl,g=r0,r1,r2,dl,glow
 local sy=scan and fc*.6%56-12 or -99
 for y=0,31 do
  local src,a,i=y*64,0x6000+y*256,y*32
  local m=abs(y-sy)<1.5 and bb or bt
  for xb=0,15 do
   local b=@(src+xb)
   -- left dot (low nibble)
   local l=m[b&15]
   if g then
    local e=dl[i]-1
    if e>l then l=e end
   end
   dl[i]=l
   poke2(a,r0[l])
   poke2(a+64,r1[l])
   poke2(a+128,r2[l])
   -- right dot (high nibble)
   l=m[b\16]
   if g then
    local e=dl[i+1]-1
    if e>l then l=e end
   end
   dl[i+1]=l
   poke2(a+2,r0[l])
   poke2(a+66,r1[l])
   poke2(a+130,r2[l])
   a+=4
   i+=2
  end
  -- gap row (heals pause menu)
  memset(0x6000+y*256+192,0,64)
 end
end

-->8
-- boot

function upboot()
 if t==1 then bp(6) end
 if t==24 then bp(7) end
 local k=t-72
 if k==14 then bp(7) end
 if k>=20 and k<38 and (k-20)%3==0 then bp(4) end
 if k==100 then bp(5) end
 if k>=128 or (t>20 and btnp()>0) then
  go("menu")
 end
end

-- one diagonal line x+y=d
function diag(d,c)
 local x0,x1=max(0,d-31),min(d,31)
 line(x0,d-x0,x1,d-x1,c)
end

function drboot()
 if t<24 then
  -- power-up crackle
  for i=1,t*5 do
   pset(flr(rnd(32)),flr(rnd(32)),flr(rnd(t/8+1)))
  end
 elseif t<48 then
  -- lamp test sweep
  local f=(t-24)*2.8
  for d=0,min(62,f) do
   diag(d,f-d<4 and 5 or 3)
  end
 elseif t<60 then
  rectfill(0,0,31,31,5)
 elseif t<72 then
  for d=flr((t-60)*5.5),62 do diag(d,5) end
 else
  local k=t-72
  -- big logo drops + bounces
  local y=2
  if k<14 then y=2-(14-k)^2/14
  elseif k<20 then y=2-flr(abs(sin((k-14)/12))*3) end
  print("\^w\^tdot",5,flr(y),5)
  -- subtitle types in
  local n=k>=20 and mid(1,(k-20)\3+1,6) or 0
  print(sub("matrix",1,n),4,15,3)
  if k>=20 and k<60 and (n<6 or k\4%2==0) then
   rectfill(4+n*4,15,6+n*4,19,5)
  end
  -- loading bar
  if k>=40 then
   local p=mid(0,(k-45)/55,1)
   rectfill(2,23,29,24,1)
   if p>0 then rectfill(2,23,2+flr(p*27),24,5) end
   local s=p<1 and flr(p*100).."%" or "ready"
   if p<1 or k\4%2==0 then
    print(s,16-#s*2,27,p<1 and 3 or 5)
   end
  end
 end
end

-->8
-- settings menu

function upmenu()
 local n=#items
 if btnp(2) then sel=(sel-2)%n+1 bp(0) end
 if btnp(3) then sel=sel%n+1 bp(0) end
 -- keep selection in view
 if sel<=top then top=sel-1 end
 if sel>top+4 then top=sel-4 end
 sc=ease(sc,top*6)
 by=ease(by,8+(sel-1)*6)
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

-- change a value: the old one
-- rolls out, new one rolls in
function setv(it,v,d)
 it.ov,it.v,it.dr,it.vt=it.o[it.v],v,d,6
 apply()
end

function drmenu()
 -- scrolling title
 local s="test settings   "
 local w=#s*4
 local x=-flr(fc*spd)%w
 print(s,x-w,0,5)
 print(s,x,0,5)
 -- marching dotted rule
 for i=0,31 do
  if (i+fc\3)%4<2 then pset(i,6,2) end
 end
 -- list (rows 7-31, col 31
 -- is kept for the scrollbar)
 local ys=flr(sc+.5)
 clp(0,7,30,31)
 ditems(ys)
 -- selection bar + glint
 local y=flr(by+.5)-ys
 rectfill(0,y-1,30,y+5,4)
 local gx=fc%48*2-16
 line(gx,y+5,gx+6,y-1,5)
 -- the list again in colour 0
 -- clipped to the bar, which
 -- gives inverted text
 if clp(0,max(7,y-1),30,min(31,y+5)) then
  ditems(ys,0)
 end
 -- scrollbar
 clp(0,0,31,31)
 line(31,8,31,31,1)
 local h=96\#items
 local ty=8+flr((24-h)*sc/((#items-4)*6)+.5)
 line(31,ty,31,ty+h-1,4)
end

-- c = colour override (0 for
-- the inverted pass)
function ditems(ys,c)
 local b0,b1,b2,b3=k0,k1,k2,k3
 for k=1,#items do
  local it=items[k]
  local y=8+(k-1)*6-ys
  if y>1 and y<32 then
   clp(b0,b1,b2,b3)
   print(it.n,0,y,c or 3)
   if it.o then
    -- value, right aligned,
    -- clipped to its own row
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
-- test patterns

function initpat()
 pt=0
 rd={}
 for x=0,31 do
  rd[x]={y=rnd(48)-48,v=.3+rnd(.8)}
 end
 lf={}
 for i=0,1023 do
  lf[i]=rnd()<.3 and 1 or 0
 end
end

function uptest()
 pt+=1
 local d=(btnp(0) and -1 or 0)+(btnp(1) and 1 or 0)
 if btnp(4) or pt>180 then d=1 end
 if d~=0 then
  pn=(pn-1+d)%#pats+1
  initpat()
  bp(7)
 end
 if btnp(5) then
  bp(3)
  go("menu")
 end
end

function drtest()
 local p=pats[pn]
 if p=="lamp" then
  rectfill(0,0,31,31,5)
 elseif p=="ramp" then
  -- brightness 1-5 bars grow
  for k=0,4 do
   local h=mid(0,(pt-k*4)*2,32)
   if h>0 then
    rectfill(1+k*6,32-h,5+k*6,31,k+1)
   end
  end
 elseif p=="check" then
  fillp(pt\8%2==0 and 0b0101101001011010 or 0b1010010110100101)
  rectfill(0,0,31,31,5)
  fillp()
 elseif p=="sweep" then
  local x,y=pt%40,pt*.7\1%40
  line(x,0,x,31,5)
  line(0,y,31,y,4)
 elseif p=="rain" then
  for x=0,31 do
   local d=rd[x]
   d.y+=d.v
   if d.y>40 then
    d.y,d.v=-rnd(16),.3+rnd(.8)
   end
   local hy=flr(d.y)
   for k=0,4 do pset(x,hy-k,5-k) end
  end
 elseif p=="plasma" then
  local a,b,c={},{},{}
  for i=0,31 do
   a[i]=sin(i/23+pt/70)
   b[i]=sin(i/17-pt/55)
  end
  for i=0,62 do c[i]=sin(i/31+pt/45) end
  for y=0,31 do
   local bv=b[y]
   for x=0,31 do
    pset(x,y,flr((a[x]+bv+c[x+y]+3)*.999))
   end
  end
 elseif p=="life" then
  if pt%3==0 then lifestep() end
  for i=0,1023 do
   if lf[i]==1 then pset(i%32,i\32,5) end
  end
 else
  -- marquee text
  local s="the quick brown fox jumps over the lazy dog 0123456789  "
  local w=#s*8
  local x=-flr(pt*spd*1.5)%w
  print("\^w\^t"..s,x-w,6,5)
  print("\^w\^t"..s,x,6,5)
  s="dot matrix test * "
  w=#s*4
  x=flr(pt*spd)%w
  print(s,x-w,20,3)
  print(s,x,20,3)
 end
 -- pattern name for a moment
 if pt<45 then
  rectfill(0,0,#p*4,6,0)
  print(p,1,1,5)
 end
end

-- game of life on a 32x32 torus
function lifestep()
 local a,h,n,pop=lf,{},{},0
 for y=0,31 do
  local r=y*32
  for x=0,31 do
   h[r+x]=a[r+(x-1)%32]+a[r+x]+a[r+(x+1)%32]
  end
 end
 for y=0,31 do
  local r,u,d=y*32,(y-1)%32*32,(y+1)%32*32
  for x=0,31 do
   local i=r+x
   local c=h[u+x]+h[i]+h[d+x]-a[i]
   local v=(c==3 or c==2 and a[i]==1) and 1 or 0
   n[i]=v
   pop+=v
  end
 end
 lf=n
 -- reseed if it dies out
 if pop<20 then
  for i=0,1023 do
   if rnd()<.15 then lf[i]=1 end
  end
 end
end

-->8
-- sounds (built at runtime)

-- n=slot, spd=speed,
-- nt={{pitch,wave,vol,fx},...}
function mk(n,spd,nt)
 local a=0x3200+n*68
 memset(a,0,68)
 for k=1,#nt do
  local v=nt[k]
  poke2(a+k*2-2,v[1]+v[2]*64+v[3]*512+(v[4] or 0)*4096)
 end
 -- speed, length (loop end 0)
 poke(a+65,spd,#nt,0)
end

function mksfx()
 mk(0,2,{{48,4,3},{53,4,2}})              -- move
 mk(1,2,{{41,1,4},{48,1,4},{53,1,3,5}})   -- change
 mk(2,3,{{36,5,5},{40,5,5},{43,5,5},{48,5,5},{48,5,3,5}}) -- ok
 mk(3,3,{{48,3,4},{43,3,3},{36,3,3,5}})   -- back
 mk(4,1,{{62,4,2},{57,4,1}})              -- type
 mk(5,5,{{36,0,5},{43,0,5},{48,0,5},{55,0,5},{60,0,4},{60,0,3,5}}) -- chime
 local h={}
 for k=0,15 do
  add(h,{10+k*3,2,k<12 and 3 or 2,k==15 and 5 or 1})
 end
 mk(6,4,h)                                -- power up
 mk(7,2,{{55,3,3},{60,3,2,5}})            -- switch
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
