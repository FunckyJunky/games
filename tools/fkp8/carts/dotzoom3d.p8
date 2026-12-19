pico-8 cartridge // http://www.pico-8.com
version 41
__lua__
-- dot zoom 3d
-- an endless world seen from
-- above, on a 32x32 led dot
-- display.
--
-- every block is a world of 16
-- smaller blocks - forever.
-- somewhere deep down a gem is
-- hidden. blocks that glint
-- lead the way... but some
-- glints are decoys.
--
-- ⬅️➡️⬆️⬇️ move
-- hold 🅾️ zoom in
-- hold ❎ zoom out
--
-- the blinking outline is the
-- block you will dive into.
-- hud: gems found top-left,
-- top-right = how deep the gem
-- is (lit = right path so far),
-- bottom-left = your depth.
--
-- engine: the scene is drawn
-- at 32x32 into the sprite
-- sheet (top-left 4x4 sprites)
-- in colours 0-5 = brightness.
-- render() pokes one round led
-- dot per pixel to the screen.

-- led look per level 0-5:
-- corner,edge,centre colours
lc=split("011122233344455556",1)
-- 4 tints x 6 screen colours
tints=split"128,132,4,9,10,135,129,131,3,139,11,138,128,130,136,8,142,15,129,1,131,140,12,7"

function _init()
 pal()
 cls()
 mksfx()
 items={
  {n="play",go=newgame},
  {n="dots",v=1,o=split"rnd,sqr"},
  {n="tint",v=1,o=split"yel,grn,red,blu"},
  {n="glow",v=2,o=split"off,on"},
  {n="brite",v=5,o=split("1,2,3,4,5",",",false)},
  {n="sfx",v=2,o=split"off,on"},
 }
 byn={}
 for it in all(items) do
  byn[it.n]=it
  it.d=it.v
  it.vt=0
 end
 dl,ids,pn={},{},{}
 for i=0,1023 do dl[i]=-1 end
 fc,sel,top,sc,bry,msgt=0,1,0,0,15,0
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
 if not snd then hum() end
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
-- (xw: extra px for glyphs)
function ctext(s,y,c,xw)
 local w=#s*4+(xw or 0)
 local x=17-w\2
 rectfill(x-1,y-1,x+w-1,y+5,0)
 print(s,x,y,c)
end

-- centred big (2x) text
function cbig(s,y,c)
 local x=17-#s*4
 rectfill(x-1,y-1,x+#s*8-2,y+10,0)
 print("\^w\^t"..s,x,y,c)
end

function msg(s) msgs,msgt=s,50 end

-->8
-- loop + led renderer

function _update()
 fc=(fc+1)%30000
 t+=1
 if wp<32 then wp+=3 end
 if st=="boot" then upboot()
 elseif st=="menu" then upmenu()
 else upplay() end
end

function _draw()
 -- draw scene into sprite sheet
 poke(0x5f55,0x00)
 wl_=min(wp,31)
 clp(0,0,31,31)
 rectfill(0,0,31,31,0)
 if st=="boot" then drboot()
 elseif st=="menu" then drmenu()
 else drplay() end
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
-- the endless world

-- a block's id gives its 16
-- children (4x4) their ids.
-- same id = same block, so the
-- world is the same every time
function kid(id,i,j)
 local x=(id*5+i*97+j*1013+211)&0x7fff
 x=(x^^(x<<5))&0x7fff
 x=x^^(x\8)
 return (x^^(x<<7))&0x7fff
end

-- tower height (0 = flat)
function hgt(id)
 local v=id\7%16
 return v<3 and 0 or (v-2)*.034
end

-- the camera sits over the
-- "root" block: its 4x4 cells
-- are 1 unit wide. cx,cy over
-- it, cz above its top.
-- ids[d]/pn[d] = the blocks /
-- cells you are inside of.
-- zooming in far enough over a
-- cell makes that cell the new
-- root (scale x4), zooming out
-- does the reverse. so numbers
-- stay small at any depth.
function down(n)
 local id=kid(ids[dep],n%4,n\4)
 cx,cy,cz=(cx-n%4)*4,(cy-n\4)*4,(cz-hgt(id))*4
 dep+=1
 ids[dep],pn[dep]=id,n
 -- were you on the gem's path?
 if md=="play" and mt==dep-1 then
  if n==tgt[dep] then
   mt=dep
   msg(dep==gd and "close!" or "warm!")
   bp(8)
  else
   msg("cold")
   bp(9)
  end
 end
end

function up()
 local n=pn[dep]
 cx,cy,cz=n%4+cx/4,n\4+cy/4,hgt(ids[dep])+cz/4
 dep-=1
 mt=min(mt,dep)
end

-- move (mx,my) and zoom (zf)
function cam(mx,my,zf)
 local k=cz*.05
 cx=mid(0,cx+mx*k,3.999)
 cy=mid(0,cy+my*k,3.999)
 cz*=zf
 while cz>4.5 and dep>0 do up() end
 if dep==0 then cz=min(cz,3) end
 local n=flr(cy)*4+flr(cx)
 while cz-hgt(kid(ids[dep],n%4,n\4))<.5 do
  down(n)
  n=flr(cy)*4+flr(cx)
 end
end

-- world point -> screen
function pj(x,y,z)
 local k=16/max(cz-z,.06)
 return 16+(x-cx)*k,cyc+(y-cy)*k
end

-- a wall between a base edge
-- (at pa) and a top edge (at
-- pb), filled line by line.
-- dir 0: columns, 1: rows
function wall(pa,qa0,qa1,pb,qb0,qb1,c,dir)
 local dp=pb-pa
 if abs(dp)<.5 then return end
 for p=max(dir*vt,flr(min(pa,pb))),min(dir==1 and vb or 31,max(pa,pb)) do
  local t=mid(0,(p+.5-pa)/dp,1)
  local q0,q1=mid(-2,qa0+(qb0-qa0)*t,34),mid(-2,qa1+(qb1-qa1)*t,34)
  if dir==0 then line(p,q0,p,q1,c) else line(q0,p,q1,p,c) end
 end
end

-- a tower seen from above:
-- 4 dark walls, lit top with
-- a black outline. returns the top
-- rect on screen
function box(x0,y0,x1,y1,z0,z1,lt,hl)
 if z0>cz-.06 then return end
 local zt=min(z1,cz-.06)
 local kb,kt=16/(cz-z0),16/(cz-zt)
 local a0,a1,b0,b1=16+(x0-cx)*kb,16+(x1-cx)*kb,cyc+(y0-cy)*kb,cyc+(y1-cy)*kb
 local c0,c1,d0,d1=16+(x0-cx)*kt,16+(x1-cx)*kt,cyc+(y0-cy)*kt,cyc+(y1-cy)*kt
 if max(a1,c1)<0 or min(a0,c0)>31 or max(b1,d1)<vt or min(b0,d0)>vb then return end
 -- only the walls facing you
 -- (the others hide under the
 -- top anyway)
 if c0>a0 then wall(a0,b0,b1,c0,d0,d1,1,0) end
 if c1<a1 then wall(a1,b0,b1,c1,d0,d1,1,0) end
 if d0>b0 then wall(b0,a0,a1,d0,c0,c1,1,1) end
 if d1<b1 then wall(b1,a0,a1,d1,c0,c1,1,1) end
 if zt==z1 then
  rectfill(max(c0,-1),max(d0,-1),min(c1,32),min(d1,32),lt)
  rect(c0,d0,c1,d1,hl or 0)
  return c0,c1,d0,d1
 end
end

-- draw block id: frame (x,y)
-- size s at height z, depth d.
-- on = on the gem's path,
-- fk = fake glints left (-1:
-- none). children low to high
function node(id,x,y,s,z,d,on,fk)
 local c,l=s/4,{}
 local t=on and tgt[d+1]
 for n=0,15 do
  local k=kid(id,n%4,n\4)
  local e={k,x+n%4*c,y+n\4*c,z+hgt(k)*c,n}
  local p=#l+1
  while p>1 and l[p-1][4]>e[4] do p-=1 end
  add(l,e,p)
 end
 for e in all(l) do
  local k,x0,y0,zt,n=unpack(e)
  local con=t==n
  -- decoys glint too (and may
  -- hide more fake glints)
  local cfk=t and (n==(t+3)%16 or n==(t+9)%16) and fkd or fk>0 and n==id%16 and fk-1 or -1
  local c0,c1,d0,d1=box(x0,y0,x0+c,y0+c,z,zt,zt>z and 2+flr((zt-z)/c*7) or 1,d==dep and n==flr(cy)*4+flr(cx) and (fc%20<10 and 5 or 3))
  if c0 then
   local px=c1-c0
   if px>20 and d<dep+3 then
    node(k,x0,y0,c,zt,d+1,con,cfk)
   elseif (con or cfk>=0) and (fc+n*7)%30<18 then
    -- glint on a dark patch
    local gx,gy=(c0+c1)/2,(d0+d1)/2
    if px>7 then
     rectfill(gx-2,gy-2,gx+2,gy+2,0)
     plus(gx,gy,4)
    else
     plus(gx,gy,0)
    end
    pset(gx,gy,5)
   end
   if con and d+1==gd then gem(x0+c/2,y0+c/2,zt+c*.25,c*.1) end
  end
 end
end

function plus(x,y,c)
 pset(x-1,y,c)
 pset(x+1,y,c)
 pset(x,y-1,c)
 pset(x,y+1,c)
end

-- the gem: a spinning diamond
function gem(x,y,z,r)
 local sx,sy=pj(x,y,z)
 local pr=r*16/max(cz-z,.06)
 if pr<1.5 then
  if fc%8<5 then
   plus(sx,sy,0)
   pset(sx,sy,5)
  end
  return
 end
 -- dark disc behind it
 circfill(sx,sy,pr*1.5+1,0)
 local a,p=fc/(ph=="found" and 12 or 50),{}
 for i=0,3 do
  p[i]={pj(x+cos(a+i/4)*r,y+sin(a+i/4)*r,z)}
 end
 local tx,ty=pj(x,y,z+r*1.4)
 local bx,by=pj(x,y,z-r*1.4)
 for i=0,3 do
  local q,w=p[i],p[(i+1)%4]
  line(q[1],q[2],bx,by,3)
  line(q[1],q[2],w[1],w[2],4)
  line(q[1],q[2],tx,ty,5)
 end
 -- big and centred = found
 if pr>6 and abs(sx-16)<7 and abs(sy-cyc)<7 then seen=true end
end

-- fake glints of the block at
-- depth k on your path
function fkat(k)
 local f=-1
 for q=mt+1,k do
  local n,t=pn[q],q==mt+1 and tgt[q]
  if t then
   f=(n==(t+3)%16 or n==(t+9)%16) and fkd or -1
  else
   f=f>0 and n==ids[q-1]%16 and f-1 or -1
  end
 end
 return f
end

-- draw the world, centred on
-- screen row yc, rows y0-y1.
-- starts 2 blocks up so the
-- edges show the outer world
function world(yc,y0,y1)
 cyc,vt,vb,seen=yc,y0,y1,false
 local a=max(0,dep-2)
 local x,y,s,z=0,0,4,0
 for k=dep,a+1,-1 do
  local n=pn[k]
  x-=n%4*s
  y-=n\4*s
  z-=hgt(ids[k])*s
  s*=4
 end
 node(ids[a],x,y,s,z,a,mt>=a,fkat(a))
end

-- zoom hum: a looping sound,
-- pitch climbs with depth
function hum(on)
 if on and snd then
  if not hm then sfx(16,3) hm=true end
  local p=16+flr(dep*6+(4.5-cz)*1.5)%28
  local a=0x3200+16*68
  poke2(a,p+5*64+2*512)
  poke2(a+2,p+7+5*64+512)
 elseif hm then
  sfx(-1,3)
  hm=false
 end
end

-->8
-- game

function newgame()
 md,round,found,dep="play",1,0,0
 ids[0],cx,cy,cz=1234,2,2,2.6
 newround()
 go("play")
end

-- hide a new gem, one deeper
function newround()
 gd,fkd,mt,tgt=2+round,min(round-1,2),0,{}
 for k=1,gd do tgt[k]=flr(rnd(16)) end
 ph,pt="hunt",0
 msg("depth "..gd)
end

function upplay()
 msgt=max(0,msgt-1)
 pt+=1
 if ph=="hunt" then
  local zi,zo=btn(4),btn(5)
  cam((btn(1) and 1 or 0)-(btn(0) and 1 or 0),(btn(3) and 1 or 0)-(btn(2) and 1 or 0),zi and .97 or zo and 1/.97 or 1)
  hum(zi or zo)
  if seen then
   ph,pt,found="found",0,found+1
   hum()
   msg("found!")
   bp(11)
  end
 elseif ph=="found" then
  if pt>70 then ph,pt="rise",0 end
 else
  -- fly back out to the top
  cx=cx+(2-cx)*.08
  cy=cy+(2-cy)*.08
  cam(0,0,1.1)
  hum(true)
  if dep==0 and cz>=2.6 then
   hum()
   round+=1
   newround()
  end
 end
end

function drplay()
 world(16,0,31)
 if ph=="found" then
  for k=0,2 do
   local r=(pt*.6+k*8)%24
   circ(16,16,r,max(1,5-flr(r/5)))
  end
 end
 -- gems found
 local s=tostr(found)
 rectfill(0,0,#s*4,6,0)
 print(s,1,1,4)
 -- how deep the gem is
 for k=1,gd do
  pset(32-k*2,0,k<=mt and 5 or k==mt+1 and mt==dep and fc%16<8 and 3 or 1)
 end
 -- your depth
 s=tostr(dep)
 rectfill(0,25,#s*4,31,0)
 print(s,1,26,2)
 if msgt>0 and (msgt>15 or msgt%4<2) then ctext(msgs,13,5) end
end

-->8
-- boot + menu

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
  print(sub("zoom 3d",1,k\3-4),2,15,3)
  rectfill(2,24,29,25,1)
  rectfill(2,24,2+mid(0,k-30,27),25,5)
 end
end

-- menu: an endless dive into
-- random blocks
function tomenu()
 hum()
 md,dep,mt,gd,round,fkd,tgt="demo",0,0,0,1,0,{}
 ids[0],cx,cy,cz,dn=1234,2,2,2.6,5
 go("menu")
end

function demo()
 local d0=dep
 cx=cx+(dn%4+.5-cx)*.04
 cy=cy+(dn\4+.5-cy)*.04
 cam(0,0,.985)
 if dep~=d0 then dn=flr(rnd(16)) end
 if dep>40 then dep,cx,cy,cz=0,2,2,2.6 end
end

function upmenu()
 demo()
 local n=#items
 if btnp(2) then sel=(sel-2)%n+1 bp(0) end
 if btnp(3) then sel=sel%n+1 bp(0) end
 if sel<=top then top=sel-1 end
 if sel>top+3 then top=sel-3 end
 sc=ease(sc,top*6)
 bry=ease(bry,15+(sel-1)*6)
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
 -- live endless dive on top
 clp(0,0,31,12)
 world(6.5,0,12)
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

function zoom(sp,cap)
 for k=0,3 do
  local s=(t*sp+k*8)%32
  rect(16-s/2,16-s/2,15+s/2,15+s/2,min(cap,1+flr(s/11)))
 end
end

-->8
-- sounds, packed in a string:
-- "slot,speed,note,note,../.."
-- each note is the raw 16-bit
-- pico-8 note word in hex
function mksfx()
 for s in all(split("0,2,0730,0535/1,2,0869,0870,5675/2,3,0b64,0b68,0b6b,0b70,5770/3,3,08f0,06eb,56e4/4,1,053e,0339/5,5,0a24,0a2b,0a30,0a37,083c,563c/6,4,168a,168d,1690,1693,1696,1699,169c,169f,16a2,16a5,16a8,16ab,14ae,14b1,14b4,54b7/7,2,06f7,54fc/8,3,0a30,0a34,0a37,583c/9,4,08e4,06df,56db/10,3,063c,0000,543f/11,5,0b64,0b6b,0b70,0b74,0b77,0b7c,597c/16,2,0558,035f","/")) do
  local p=split(s,",",false)
  local a=0x3200+tonum(p[1])*68
  memset(a,0,68)
  for k=3,#p do poke2(a+k*2-6,tonum("0x"..p[k])) end
  poke(a+65,tonum(p[2]),#p-2,0)
 end
 -- the hum (sfx 16) loops
 poke(0x3200+16*68+66,0,2)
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
