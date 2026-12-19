pico-8 cartridge // http://www.pico-8.com
version 41
__lua__
-- dot games
-- all the dot games in one, on
-- a 32x32 led dot display.
--
-- ⬆️⬇️ pick a game   🅾️ play
-- ⬅️➡️ colour of this menu
--
-- in a game, the pause menu
-- has "all dot games": back
-- to this list. the list
-- remembers the last game.
--
-- the games are carts next to
-- this one, started with
-- load(cart). each game in the
-- collection has a pause menu
-- item "all dot games" that
-- loads this cart again.

-- led look per level 0-5:
-- corner,edge,centre colours
lc=split("011122233344455556",1)
-- 4 tints x 6 screen colours
tints=split"128,132,4,9,10,135,129,131,3,139,11,138,128,130,136,8,142,15,129,1,131,140,12,7"

-- cart;name;what it is
games={}
for s in all(split("dotmaze3d;maze 3d;a first-person maze: grab every orb, then find the exit. from level 2 a ghost hunts you|dotflight3d;flight;a voxel flight sim: take off, fly the 8 rings in order, land on the runway|dotfighter3d;fighter;a voxel dogfight: shoot down the enemy planes, wave after wave|dotzoom3d;zoom 3d;every block is a world of 16 smaller blocks. dive down to the hidden gem|dotstrike3d;strike;capture the flag in a night town: grab the enemy flag, bring it home|dotsocrates;socrates;learn philosophy from socrates to camus, answering only yes or no|dottolk3d;tolk 3d;be the interpreter: stay the right distance from instructor and trainee|dotpatrol;patrol;mine and uxo safety drills: spot the signs, answer the drills, probe a safe way|dottolk;tolk;the mine safety lesson as word games in english, dutch and ukrainian|dotmatrix;matrix;the led panel test: boot, settings and test patterns","|")) do
 add(games,split(s,";",false))
end

-->8
-- setup + helpers

function _init()
 pal()
 cls()
 mksfx()
 cartdata"dotgames_v1"
 -- 0 = last game, 1 = back from
 -- a game, 2 = tint
 sel=mid(1,dget(0),#games)
 tn=mid(1,dget(2),4)
 dl={}
 for i=0,1023 do dl[i]=-1 end
 fc,qt=0,30
 top=mid(0,sel-3,#games-3)
 sc,bry=top*6,15+(sel-1)*6
 wl_,k0,k1,k2,k3=31,0,0,31,31
 apply()
 if dget(1)>0 then
  -- back from a game: no boot
  dset(1,0)
  go"menu"
 else
  go("boot",true)
 end
end

function bp(n) sfx(n) end

-- switch screen (with a wipe)
function go(s,now)
 st,t=s,0
 wp=now and 32 or 0
end

-- tint -> palette + dot rows
function apply()
 local t0=tn*6-6
 for k=1,6 do pal(k,tints[t0+k],1) end
 r0,r1,r2={},{},{}
 for l=0,5 do
  local k,e,c=lc[l*3+1],lc[l*3+2],lc[l*3+3]
  r0[l],r1[l],r2[l]=rw(k,e,k),rw(e,c,e),rw(k,e,k)
 end
 bt={}
 for c=0,15 do bt[c]=min(c,5) end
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

-->8
-- loop + led renderer

function _update()
 fc=(fc+1)%30000
 t=min(t+1,30000)
 if wp<32 then wp+=3 end
 if st=="boot" then upboot()
 elseif st=="menu" then upmenu()
 elseif t>14 then
  -- start the game (the last
  -- thing this cart does)
  load(games[sel][1]..".p8")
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
 else drstart() end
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
 local r0,r1,r2,dl,m=r0,r1,r2,dl,bt
 local rf=fc&7
 for y=0,31 do
  local src,a,i=y*64,0x6000+y*256,y*32
  local full=(y&7)==rf
  for xb=0,15 do
   local b=@(src+xb)
   local l,d=m[b&15],dl[i]
   if l~=d or full then
    dl[i]=l
    poke2(a,r0[l])
    poke2(a+64,r1[l])
    poke2(a+128,r2[l])
   end
   l,d=m[b\16],dl[i+1]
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
-- boot + menu

function upboot()
 local k=t-48
 if t==1 then bp(6) end
 if t==24 then bp(7) end
 if k>=15 and k<30 and k%3==0 then bp(4) end
 if k==60 then bp(5) end
 if k>=72 or t>20 and btnp()>0 then go"menu" end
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
  print(sub("games",1,max(0,k\3-4)),6,15,3)
  rectfill(2,24,29,25,1)
  rectfill(2,24,2+mid(0,k-30,27),25,5)
 end
end

function upmenu()
 local n,s=#games,sel
 if btnp(2) then sel=(sel-2)%n+1 end
 if btnp(3) then sel=sel%n+1 end
 if sel~=s then
  qt=30
  bp(0)
 end
 local d=(btnp(1) and 1 or 0)-(btnp(0) and 1 or 0)
 if d~=0 then
  tn=(tn-1+d)%4+1
  dset(2,tn)
  apply()
  bp(1)
 end
 if sel<=top then top=sel-1 end
 if sel>top+3 then top=sel-3 end
 sc=ease(sc,top*6)
 bry=ease(bry,15+(sel-1)*6)
 -- what it is rolls by on top
 qt+=1
 if qt>#games[sel][3]*4+32 then qt=0 end
 if btnp(4) and t>8 then
  dset(0,sel)
  dset(1,1)
  bp(2)
  go("start",true)
 end
end

function drmenu()
 clp(0,0,31,12)
 print("\^t"..games[sel][3],32-qt,2,4)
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
 local h=54\#games
 local ty=14+flr((18-h)*sc/((#games-3)*6)+.5)
 line(31,ty,31,ty+h-1,4)
end

function ditems(ys,c)
 for k=1,#games do
  local y=15+(k-1)*6-ys
  if y>8 and y<32 then print(games[k][2],0,y,c or 3) end
 end
end

-- the game's name zooms out of
-- a square of light
function drstart()
 local r=min(16,t*1.5)
 rectfill(16-r,16-r,15+r,15+r,t<6 and 5 or 1)
 local s=games[sel][2]
 rectfill(0,12,31,20,0)
 print(s,17-#s*2,14,t\2%2==0 and 5 or 4)
end

-->8
-- sounds, packed in a string:
-- "slot,speed,note,note,../.."
-- each note is the raw 16-bit
-- pico-8 note word in hex
function mksfx()
 for s in all(split("0,2,0730,0535/1,2,0869,0870,5675/2,3,0b64,0b68,0b6b,0b70,5770/4,1,053e,0339/5,5,0a24,0a2b,0a30,0a37,083c,563c/6,4,168a,168d,1690,1693,1696,1699,169c,169f,16a2,16a5,16a8,16ab,14ae,14b1,14b4,54b7/7,2,06f7,54fc","/")) do
  local p=split(s,",",false)
  local a=0x3200+tonum(p[1])*68
  memset(a,0,68)
  for k=3,#p do poke2(a+k*2-6,tonum("0x"..p[k])) end
  poke(a+65,tonum(p[2]),#p-2,0)
 end
end
