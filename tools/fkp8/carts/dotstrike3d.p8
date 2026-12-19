pico-8 cartridge // http://www.pico-8.com
version 41
__lua__
-- dot strike 3d
-- a first-person shooter in a
-- night-time town, on a 32x32
-- led dot display.
--
-- capture the flag: find the
-- enemy flag, grab it and
-- bring it back to your base
-- (the gate where you start).
-- soldiers come in waves and
-- guard it. ammo is endless.
--
-- ⬆️⬇️ walk   ⬅️➡️ turn
-- 🅾️+⬅️➡️ sidestep
-- hold ❎ shoot
-- 🅾️+❎ together: map + menu
--
-- hud: flags top-left, nav
-- arrow top-centre, health
-- top-right, soldiers left
-- bottom-right. edge marks
-- show soldiers you can't see,
-- a red edge where a shot
-- came from. boxes = health.
--
-- settings (saved):
-- game: goal (flags to win),
--  diff, aim (wider hit zone),
--  regen, radar, turn speed
-- look: dots, tint, mark
--  (enemy colour), guide (flag,
--  base, nav colour), glow,
--  brite, fov, fog, bob,
--  cross(hair), glitch, sfx
--
-- engine: the scene is drawn
-- at 32x32 into the sprite
-- sheet (top-left 4x4 sprites)
-- in colours 0-5 = brightness.
-- render() pokes one round led
-- dot per pixel to the screen.

-- led look per brightness 0-5:
-- corner,edge,centre colours.
-- canvas 7-11 = enemy dots
-- (screen colours 7-12, second
-- hue), canvas 12-15 = guide
-- dots: flag, base, nav (screen
-- 13-15, third hue).
lc=split("011122233344455556",1)
-- 4 tints x 6 screen colours
-- guide hues: grn,blu,wht
gr=split"3,139,11,1,140,12,5,6,7"
tints=split"128,132,4,9,10,135,129,131,3,139,11,138,128,130,136,8,142,15,129,1,131,140,12,7"


-- the town, 32x32 tiles:
-- h hedge  # brick  w window
-- c crate  , indoor floor
-- . outside  t tree  l lamp
-- p you/base  e/E soldier spawn
-- f/F flag spot  m/M health
-- (lower case = indoors)
town="hhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhh..........t..................thh.##w######......##w##w##w###..hh.#,,,,#,,#......#,,,,,,,c,,#..hh.w,e,,#,fw......w,,c,,e,,,mw..hh.#,,,,,,,#...t..,,,c,,,,,f,#..hh.#,,,,#,,#......#,,,,,,cc,e#..hh.w,m,,#,ew....l.w,,,,,,,,,,w..hh.#,,,,#,,#......##w##,##w###..hh.##w,#####...E...............Fhh..........................F...hh..E........l.....l.......t....hh..t.........##w##.............hh....F.......#m,,#.......E.....hh.......t....w,e,w..t........t.hh............#,,,#....E........hh...t.E......##,##..........E..hh........t..l.....l............hh................##w#,w##w##w#.hh.##w##w###......#,,,,,#,,,,,#.hh.#,,,,,,,#M.....w,,e,,#,,,,,w.hh.w,e,,,,,w....l.#,,,,,,,,,e,#.hh.#,,,,,,,#......,,,,,,#,,,,,#.hh.####,####.t....w,,,,,#,,,,,w.hh.w,,,,,,,w....p.#,,,,,###,###.hh.#,,,,,,,#......#,,,,,,,,,,,#.hh.#,,,,,,,,......w,,,,,#,,,,,w.hh.w,,,,e,,wE.....#,,,,,#,,e,f#.hh.#f,,,,,,#......#,m,,,#,,,,,#.hh.##w##w###..t...##w##w##w##w#.hht...................E........thhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhh"

function _init()
 pal()
 cls()
 mksfx()
 cartdata("dotstrike3d_v3")
 best=dget(0)
 -- enemy mark colour (off =
 -- same as the dots), radar =
 -- edge marks for soldiers
 -- guide = flag, base, nav,
 -- route colour
 local mk,rd,gd={n="mark",v=4,o=split"off,yel,grn,red,blu"},{n="radar",v=2,o=split"off,on,all"},{n="guide",v=2,o=split"off,grn,blu,wht"}
 mitems={
  {n="play",go=newgame},
  {n="-game-",h=2},
  -- flags to win
  {n="goal",v=4,o=split("3,5,10,inf",",",false)},
  {n="diff",v=2,o=split"easy,norm,hard"},
  -- wider hit zone
  {n="aim",v=1,o=split"off,on"},
  -- slow health back
  {n="regen",v=1,o=split"off,on"},
  rd,
  {n="turn",v=2,o=split"slow,mid,fast"},
  {n="-look-",h=2},
  {n="dots",v=1,o=split"rnd,sqr,dia"},
  {n="tint",v=1,o=split"yel,grn,red,blu"},
  mk,
  gd,
  {n="glow",v=2,o=split"off,on"},
  {n="brite",v=5,o=split("1,2,3,4,5",",",false)},
  {n="fov",v=2,o=split"narw,norm,wide"},
  -- how fast light fades
  {n="fog",v=2,o=split"lo,mid,hi"},
  {n="bob",v=2,o=split"off,on"},
  {n="cross",v=1,o=split"on,dot,off"},
  -- torn rows + colour noise
  {n="glitch",v=2,o=split"no,lo,hi"},
  {n="sfx",v=2,o=split"off,on"},
 }
 -- the in-game menu (a+b)
 pitems={
  {n="resume",go=unmap},
  {n="nav",v=1,o=split"auto,flag,base,off"},
  mk,
  gd,
  rd,
  {n="quit",go=tomenu},
 }
 -- settings are saved: slot
 -- 0 = best, 1.. = items
 items,byn,n=mitems,{},0
 for l in all{mitems,pitems} do
  for it in all(l) do
   if not it.i then
    n+=1
    byn[it.n],it.i,it.d,it.vt=it,n,it.v,0
    local v=dget(n)
    if v>0 and v<=#(it.o or "") then it.v=v end
   end
  end
 end
 dl,zb,stars={},{},{}
 for i=0,1023 do dl[i]=-1 end
 for i=1,40 do
  add(stars,{rnd(),.01+rnd(.13),rnd()<.2 and 2 or 1})
 end
 fc,sel,top,sc,bry,msgt,hurtf,p4,p5,gl,rf=0,1,0,0,15,0,0,-9,-9,0,0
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
 local t0,m,a=gv"tint"*6-6,gv"mark",gv"guide"
 local m0=m>1 and m*6-12 or t0
 for k=1,6 do
  pal(k,tints[t0+k],1)
  pal(k+6,tints[m0+k],1)
 end
 -- guide hue: 3 shades
 for k=1,3 do pal(12+k,a>1 and gr[a*3-6+k] or tints[t0+k*2],1) end
 r0,r1,r2={},{},{}
 for l=0,17 do
  -- level = brightness*3+kind
  -- kind 0 dots, 1 enemy, 2 guide
  local b,o,q=l\3,l%3,{}
  for j=1,3 do
   local c=lc[b*3+j]
   q[j]=b<1 and c or o==1 and c+6 or o==2 and 12+(c+1)\2 or c
  end
  local k,e,c=unpack(q)
  local d=gv"dots"
  local a=d==1 and rw(k,e,k) or d==2 and rw(e,e,e) or rw(0,e,0)
  r0[l],r1[l],r2[l]=a,rw(e,c,e),a
 end
 fov=split(".5,.66,.85")[gv"fov"]
 ws=16/fov -- wall px at distance 1
 fo=split(".3,.45,.62")[gv"fog"]
 tsp=split(".011,.016,.022")[gv"turn"]
 aw=gv"aim"*.5+.5
 local br=gv"brite"
 bt={}
 for c=0,15 do
  local v,o=min(c,5),0
  if c>6 then v,o=min(c-6,5),1 end
  if c>11 then v,o=c-10,2 end
  bt[c]=v>0 and max(1,flr(v*(br+3)/8+.5))*3+o or 0
 end
 glow=gv"glow"==2
 snd=gv"sfx"==2
end

-- glitch: rows torn sideways
-- + dots of colour noise
function glitch(n)
 for k=1,n do
  local y,o=rnd(32)\1*64,rnd(3)\1+1
  if rnd()<.5 then memcpy(y+o,y,16-o) else memcpy(y,y+o,16-o) end
  pset(rnd(32),rnd(32),rnd{0,5,11,15})
 end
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

function msg(s) msgs,msgt=s,45 end

-->8
-- loop + led renderer

function _update()
 fc=(fc+1)%30000
 t+=1
 cho=chord()
 if wp<32 then wp+=3 end
 -- glitch fades; now and then
 -- a random one
 gl=max(0,gl-1)
 if rnd()<.004 then gl=max(gl,2) end
 if st=="boot" then upboot()
 elseif st=="menu" then upmenu()
 elseif st=="play" then upplay()
 elseif t>30 and btnp(4) then tomenu() end
end

function _draw()
 -- draw scene into sprite sheet
 poke(0x5f55,0x00)
 wl_=min(wp,31)
 clp(0,0,31,31)
 rectfill(0,0,31,31,0)
 if st=="boot" then drboot()
 elseif st=="menu" then drmenu()
 elseif st=="play" then drplay()
 else drdone() end
 glitch(gl*(gv"glitch"-1)\2)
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
   if g and d-3>l then l=d-3 end
   if l~=d or full then
    dl[i]=l
    poke2(a,r0[l])
    poke2(a+64,r1[l])
    poke2(a+128,r2[l])
   end
   l,d=m[b\16],dl[i+1]
   if g and d-3>l then l=d-3 end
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
-- the town

-- tiles: 0 outside, 1 indoor
-- floor, 2 brick, 3 window,
-- 4 hedge, 5 crate, 6 tree or
-- lamp (solid, not a wall)
tt={h=4,["#"]=2,w=3,c=5,[","]=1,e=1,f=1,m=1,t=6,l=6}

function loadmap()
 tm,props,spawns,pk0,fspots={},{},{},{},{}
 for i=0,1023 do
  local ch=sub(town,i+1,i+1)
  local x,y=i%32+.5,i\32+.5
  tm[i]=tt[ch] or 0
  if ch=="t" or ch=="l" then add(props,{x=x,y=y,k=ch}) end
  if ch=="p" then
   sx0,sy0=x,y
   -- your base: a gate
   base=add(props,{x=x,y=y,k="b"})
  end
  if ch=="e" or ch=="E" then add(spawns,{x,y}) end
  if ch=="f" or ch=="F" then add(fspots,{x,y}) end
  if ch=="m" or ch=="M" then add(pk0,{x=x,y=y,k="m"}) end
 end
end

function tile(x,y)
 return tm[flr(y)*32+flr(x)] or 4
end

function solid(x,y) return tile(x,y)>=2 end

-- room for a body of radius r?
function free(x,y,r)
 return not (solid(x-r,y-r) or solid(x+r,y-r) or solid(x-r,y+r) or solid(x+r,y+r))
end

-- can a see b? (walls block,
-- trees don't)
function los(x0,y0,x1,y1)
 local dx,dy=x1-x0,y1-y0
 local n=flr(sqrt(dx*dx+dy*dy)*3)+1
 for k=1,n do
  local t=tile(x0+dx*k/n,y0+dy*k/n)
  if t>1 and t<6 then return false end
 end
 return true
end

-- step maps: steps from every
-- floor tile to a goal, so you
-- can walk through doors and
-- round walls. soldiers use one
-- to you (rebuilt all the time),
-- the navigator one to the flag
-- or base. built n tiles a call.
nb={1,-1,32,-32}
function newb(x,y)
 local i=flr(y)*32+flr(x)
 return {q={i},h=1,n=1,t={[i]=0}}
end

-- true when finished
function bstep(b,n)
 local q,t=b.q,b.t
 for k=1,n do
  if b.h>b.n then return true end
  local i=q[b.h]
  local d=t[i]+1
  b.h+=1
  for o=1,4 do
   local j=i+nb[o]
   if not t[j] and (tm[j] or 4)<2 then
    t[j]=d
    b.n+=1
    q[b.n]=j
   end
  end
 end
end

-- the next tile on the way
function nxt(f,i)
 local bj,bd=i,f[i] or 99
 for o in all(nb) do
  local d=f[i+o]
  if d and d<bd then bj,bd=i+o,d end
 end
 return bj
end

function flow()
 fb=fb or newb(px,py)
 if bstep(fb,120) then fl,fb=fb.t end
 -- navigator: rebuild when the
 -- goal moves
 local g=navgoal()
 if g~=ng then ng,nvb,nf=g end
 if ng and not nf then
  nvb=nvb or newb(ng.x,ng.y)
  if bstep(nvb,80) then nf=nvb.t end
 end
end

-- where the navigator points
function navgoal()
 local v=gv"nav"
 if v==3 or v==1 and hasf then return base end
 if v<3 and not hasf then return fg end
end

-->8
-- 3d view

-- draw rows y0..y0+h-1 from
-- (cx,cy) looking at ca.
-- bb = head bob, vs = vertical
-- scale (preview is squashed)
function view(y0,h,cx,cy,ca,bb,vs)
 local W=ws*vs
 local dx,dy=cos(ca),sin(ca)
 local qx,qy=-dy*fov,dx*fov
 local hz=y0+h\2+bb
 local yb=y0+h-1
 vcx,vcy,vdx,vdy,vhz,vW=cx,cy,dx,dy,hz,W
 -- sky: stars, moon, hills
 for s in all(stars) do
  local a=(s[1]-ca+.5)%1-.5
  if abs(a)<.1 then
   pset(16+16*sin(a)/cos(a)/fov,hz+sin(s[2])*W,s[3])
  end
 end
 local a=(.3-ca+.5)%1-.5
 if abs(a)<.12 then
  local x,y=16+16*sin(a)/cos(a)/fov,hz+sin(.07)*W
  circfill(x,y,3,4)
  pset(x-1,y,2)
  pset(x+1,y+1,3)
 end
 for c=0,31 do
  local a=ca+(15.5-c)*.0058
  line(c,hz-2.5-sin(a*3)*1.5-sin(a*7+.2)*.8,c,hz-1,1)
 end
 -- floor + indoor ceilings
 for r=y0,yb do
  local p=r+.5-hz
  local d=W/(2*abs(p))
  if d<12 then
   local fx,fy=cx+d*(dx-qx),cy+d*(dy-qy)
   local ux,uy=d*qx/16,d*qy/16
   local f=d>5 and 1 or 0
   for c=0,31 do
    local t=tm[flr(fy)*32+flr(fx)]
    if p>0 then
     if t==1 then
      -- indoor floor: tiles
      pset(c,r,((fx*2)\1+(fy*2)\1)%2==0 and 2-f or 1-f)
     elseif ((fx*3)\1*7+(fy*3)\1*13)%7==0 then
      -- grass tufts
      pset(c,r,d<4 and 2 or 1)
     end
    elseif t==1 then
     -- ceiling, some lamps
     local lx,ly=fx%1-.5,fy%1-.5
     pset(c,r,((fx\1+fy\1*3)%4==0 and lx*lx+ly*ly<.03) and 5 or 1-f)
    end
    fx+=ux
    fy+=uy
   end
  end
 end
 -- walls: one ray per column
 for c=0,31 do
  local cam=(c+.5)/16-1
  local rx,ry=dx+qx*cam,dy+qy*cam
  local mx,my=flr(cx),flr(cy)
  local ddx=abs(rx)<.001 and 999 or abs(1/rx)
  local ddy=abs(ry)<.001 and 999 or abs(1/ry)
  local sx,sy,tx,ty
  if rx<0 then sx,tx=-1,(cx-mx)*ddx else sx,tx=1,(mx+1-cx)*ddx end
  if ry<0 then sy,ty=-1,(cy-my)*ddy else sy,ty=1,(my+1-cy)*ddy end
  local side,k=0,0
  repeat
   if tx<ty then
    tx+=ddx
    mx+=sx
    side=0
   else
    ty+=ddy
    my+=sy
    side=1
   end
   k=tm[my*32+mx] or 4
  until k>1 and k<6
  local d=max(.05,side==0 and tx-ddx or ty-ddy)
  zb[c]=d
  local u=side==0 and cy+d*ry or cx+d*rx
  u-=flr(u)
  -- the tile the ray came from
  local ins=side==0 and tm[my*32+mx-sx]==1 or side==1 and tm[(my-sy)*32+mx]==1
  wallcol(c,hz-W/d/2,hz+W/d/2,k,u,mid(1,flr(5.4-d*fo)-side,5),ins)
 end
 -- sprites, far to near
 local vis={}
 for l in all({props,picks,foes}) do
  for o in all(l) do
   local ox,oy=o.x-cx,o.y-cy
   local tz=dx*ox+dy*oy
   o.vis=false
   if tz>.2 then
    o.tz,o.sx=tz,16+16*(dx*oy-dy*ox)/fov/tz
    local i=#vis+1
    while i>1 and vis[i-1].tz<tz do i-=1 end
    add(vis,o,i)
   end
  end
 end
 for o in all(vis) do drsprite(o,W/o.tz,hz+W*.5/o.tz) end
end

-- one wall column with texture
function wallcol(c,t0,t1,k,u,l,ins)
 local h=t1-t0
 if h<6 then
  line(c,t0,c,t1,k==4 and max(1,l-2) or l)
 elseif k==4 then
  -- hedge: dark leaves
  line(c,t0,c,t1,max(1,l-2))
  for i=1,3 do pset(c,t0+(u*7.3+i*.37)%1*h,l-1) end
 elseif k==5 then
  -- crate: frame + cross
  line(c,t0,c,t1,max(1,l-1))
  if u<.12 or u>.88 then
   line(c,t0,c,t1,l)
  else
   pset(c,t0+u*h,l)
   pset(c,t1-u*h,l)
   pset(c,t0,l)
   pset(c,t1,l)
  end
 else
  -- brick: 3 courses, mortar,
  -- staggered joints
  for i=0,2 do
   local a=t0+h*i/3
   line(c,a,c,a+h/3,(u+i%2*.5)%1<.1 and max(1,l-2) or l)
   pset(c,a,max(1,l-2))
  end
  if k==3 and u>.2 and u<.8 then
   -- window: lit from outside,
   -- dark night from inside
   line(c,t0+h*.28,c,t0+h*.62,ins and 0 or (u<.25 or u>.75) and 2 or 4)
  end
 end
end

-- trees, lamps, boxes, soldiers,
-- the flag and your base gate
-- s = px per unit, g = floor y
sw={t=.45,l=.16,m=.16,b=.42,f=.5}
function drsprite(o,s,g)
 local k=o.k
 local w=k=="e" and (o.dead and .4 or .27) or sw[k]
 local x0,x1=max(0,flr(o.sx-w*s)),min(31,flr(o.sx+w*s))
 o.s=s
 for x=x0,x1 do
  if o.tz<zb[x] then
   o.vis=true
   local u=(x+.5-o.sx)/s
   local a=abs(u)
   if k=="b" then
    -- gate posts, bar, a pad
    -- of running lights
    local c=hasf and fc\4%2==0 and 15 or 14
    if a>.32 then line(x,g-.9*s,x,g,c) end
    pset(x,g-.9*s,c)
    if a<.3 and (x+fc\3)%3==0 then pset(x,g,15) end
   elseif k=="f" then
    -- pole + waving cloth in
    -- the marked colour
    if x==flr(o.sx) then line(x,g-.88*s,x,g,3) end
    if u>.05 then
     local y=g-.88*s+sin(u*1.5-fc/24)*.05*s
     line(x,y,x,y+.38*s,15-(x+fc\4)%2)
    end
   elseif k=="t" then
    if a<.06 then line(x,g-.8*s,x,g,1) end
    local f=sqrt(max(0,.2-u*u))*s
    line(x,g-1.15*s-f,x,g-1.15*s+f,2)
    pset(x,g-1.15*s+((x*7)%5-2)/5*f,3)
   elseif k=="l" then
    if a<.04 then line(x,g-1.3*s,x,g,1) end
    if a<.12 then line(x,g-1.38*s,x,g-1.28*s,5) end
   elseif k=="m" then
    line(x,g-.24*s,x,g,4)
    if a<.04 then line(x,g-.21*s,x,g-.04*s,1) end
    if a<.1 then pset(x,g-.13*s,1) end
   elseif o.dead then
    line(x,g-.1*s,x,g,1)
    if u>.25 then pset(x,g-.1*s,2) end
    -- breaking up into sparks
    if o.dt<15 then pset(x,g-rnd(1-o.dt*.06)*s,rnd{0,9,11}) end
   else
    -- a soldier, on a dark
    -- silhouette so it stands out,
    -- in the marked colours 7-11
    local lv=o.hit>0 and fc%2==0 and 9 or 11
    line(x,g-.95*s,x,g,0)
    if a<.08 then line(x,g-.9*s,x,g-.74*s,lv) end
    if a<.16 then line(x,g-.72*s,x,g-.38*s,lv-1) end
    if a>.03 and a<.13 then
     line(x,g-.38*s,x,g-((u<0)==(o.wk<1) and o.mv and .07 or 0)*s,lv-2)
    end
    if u>.12 and u<.26 then pset(x,g-.6*s,lv) end
   end
  end
 end
 -- glow of lamps, enemy muzzle
 if o.vis then
  if k=="l" then circ(o.sx,g-1.33*s,max(1,.25*s),2) end
  if k=="f" then circ(o.sx+.25*s,g-.7*s,max(2,.45*s),12) end
  if k=="e" and o.fl>0 then
   local y=g-.6*s
   circfill(o.sx+.26*s,y,max(1,.06*s),5)
  end
 end
end

-->8
-- the game

function newgame()
 loadmap()
 px,py,pa,md,left,spark,hasf,fsp,won=sx0,sy0,.25,"play",0,0
 hp,kills,caps,wave,wt,gcd,gk,wph,bob,dt,hurtf,rf,gl=10,0,0,0,0,0,0,0,0,0,0,0,8
 foes,picks,fl,fb,ng={},{},{}
 newflag()
 go("play")
end

-- the enemy flag, at a new spot
function newflag()
 local s
 repeat s=rnd(fspots) until s~=fsp
 fsp,fg=s,add(props,{x=s[1],y=s[2],k="f"})
end

-- a wave of soldiers, away
-- from you. the first two
-- guard the flag.
function spawnwave()
 wave+=1
 local n=min(gv"diff"+wave*2,10)
 foes,picks,left={},{},n
 for p in all(pk0) do add(picks,{x=p.x,y=p.y,k=p.k}) end
 for i=1,n do
  local s,k=nil,0
  repeat
   s=rnd(spawns)
   k+=1
  until abs(s[1]-px)+abs(s[2]-py)>8 and (i>2 or hasf or k>40 or abs(s[1]-fg.x)+abs(s[2]-fg.y)<9)
  add(foes,{x=s[1],y=s[2],hx=s[1],hy=s[2],k="e",hp=1+gv"diff",hit=0,fl=0,cool=60,wk=0,a=rnd(),st=i>2 and i%2==0 and "hunt" or "idle"})
 end
 msg("wave "..wave)
 gl=10
 bp(19)
end

-- 🅾️ and ❎ pressed together?
-- (holding 🅾️ to sidestep and
-- then firing doesn't count)
function chord()
 local a,b=btn(4),btn(5)
 if a and not h4 then p4=fc end
 if b and not h5 then p5=fc end
 h4,h5=a,b
 return a and b and max(p4,p5)==fc and abs(p4-p5)<5
end

function unmap()
 md,items,sel,gl="play",mitems,1,5
 go("play")
 bp(2)
end

function upplay()
 msgt=max(0,msgt-1)
 hurtf=max(0,hurtf-1)
 rf=max(0,rf-1)
 gk=max(0,gk-1)
 gcd=max(0,gcd-1)
 if hp<=0 then
  -- you fell
  dt+=1
  gl=dt\5
  if dt>60 then fin() end
  return
 end
 -- health comes back slowly
 if gv"regen"==2 and hurtf==0 and fc%120==0 then hp=min(10,hp+1) end
 -- a+b: map + menu (paused)
 if cho then
  if md=="map" then return unmap() end
  md,items,sel,psc,mi,mh,gl="map",pitems,1,0,0,0,5
  go("play")
  bp(2)
  return
 end
 if md=="map" then return upmap() end
 -- turn / walk / sidestep
 local mv,sf=0,0
 if btn(2) then mv=.07 end
 if btn(3) then mv=-.05 end
 if btn(4) then
  if btn(0) then sf=-.06 end
  if btn(1) then sf=.06 end
 else
  if btn(0) then pa+=tsp end
  if btn(1) then pa-=tsp end
 end
 pa=pa%1
 local dx,dy=cos(pa),sin(pa)
 local vx,vy=dx*mv-dy*sf,dy*mv+dx*sf
 if free(px+vx,py,.22) then px+=vx end
 if free(px,py+vy,.22) then py+=vy end
 moving=mv~=0 or sf~=0
 if moving then
  wph=(wph+.05)%1
  if wph<.05 or abs(wph-.5)<.025 then bp(18) end
 end
 bob=moving and gv"bob"==2 and flr(sin(wph*2)*1.2+.5) or 0
 -- shoot (ammo never runs out)
 if btn(5) and gcd==0 then
  gcd,gk=7,4
  bp(11)
  -- hitscan down the middle
  local hit,bd=nil,99
  for e in all(foes) do
   if not e.dead and e.vis and abs(e.sx-16)<max(1.2,e.s*.2)*aw and e.tz<min(zb[15],zb[16]) and e.tz<bd then
    hit,bd=e,e.tz
   end
   -- the shot is loud
   if abs(e.x-px)+abs(e.y-py)<10 then e.st="hunt" end
  end
  if hit then hurt(hit) else spark=3 end
 end
 spark=max(0,spark-1)
 -- health boxes
 for p in all(picks) do
  if hp<10 and abs(p.x-px)+abs(p.y-py)<.7 then
   hp=min(10,hp+4)
   msg("+health")
   del(picks,p)
   bp(12)
  end
 end
 -- the flag: grab it, then
 -- take it home to the gate
 if not hasf then
  if abs(fg.x-px)+abs(fg.y-py)<.8 then
   hasf=true
   del(props,fg)
   msg("got flag")
   gl,rf=8,12
   bp(21)
   -- the alarm goes off
   for e in all(foes) do e.st="hunt" end
  end
 elseif abs(sx0-px)+abs(sy0-py)<1 then
  hasf=false
  caps+=1
  hp=min(10,hp+3)
  msg("captured")
  gl,rf=8,12
  bp(22)
  newflag()
  -- reached the goal: you win
  if caps==split"3,5,10"[gv"goal"] then
   won=true
   fin()
  end
 end
 -- soldiers + navigator
 flow()
 for i,e in pairs(foes) do upfoe(e,i) end
 -- next wave
 if left==0 or wave==0 then
  if wt==0 then
   wt=60
   if wave>0 then
    msg("clear!")
    hp=min(10,hp+3)
   end
  end
  wt-=1
  if wt==0 then spawnwave() end
 end
end

-- the map + menu: ⬆️⬇️ pick,
-- ⬅️➡️/🅾️ change. the bar
-- slides away when idle so the
-- whole map shows.
function upmap()
 mi+=1
 if btnp()>0 then mi=0 end
 mh=ease(mh,mi>75 and 8 or 0)
 flow()
 if btn(4) and btn(5) then return end
 mvsel()
 psc=ease(psc,sel*6-6)
 chg(items[sel])
 for i in all(items) do i.vt=max(0,i.vt-1) end
end

-- game over: save the best
function fin()
 newhi=caps>best
 if newhi then
  best=caps
  dset(0,best)
 end
 go("done")
end

-- a soldier thinks
function upfoe(e,i)
 if e.dead then
  e.dt+=1
  return
 end
 e.hit=max(0,e.hit-1)
 e.fl=max(0,e.fl-1)
 local dx,dy=px-e.x,py-e.y
 local d=sqrt(dx*dx+dy*dy)
 -- look for you now and then
 if (fc+i)%8==0 then e.see=d<14 and los(e.x,e.y,px,py) end
 -- seen you, or got restless
 if e.see or rnd()<.002 then e.st="hunt" end
 e.mv=false
 if e.st=="idle" then
  -- wander, near your post
  if (fc+i*13)%90==0 then
   e.a=abs(e.x-e.hx)+abs(e.y-e.hy)>2.5 and atan2(e.hx-e.x,e.hy-e.y) or rnd()
  end
  emove(e,cos(e.a)*.012,sin(e.a)*.012)
 elseif e.see and d<8 then
  -- stand and shoot
  e.cool-=1
  if e.cool<=0 then
   e.cool,e.fl=35+rnd(40),4
   bp(13)
   if rnd()<mid(.15,1-d*.1-(moving and .25 or 0),.85)*(.5+gv"diff"*.25) then
    hp-=1
    -- remember where from
    hurtf,hx,hy,gl=12,e.x,e.y,6
    bp(17)
   end
  end
 else
  -- follow the step map to you
  local j=nxt(fl,flr(e.y)*32+flr(e.x))
  local tx,ty=j%32+.5-e.x,j\32+.5-e.y
  local l=sqrt(tx*tx+ty*ty)
  if l>.05 then emove(e,tx/l*.035,ty/l*.035) end
 end
end

function emove(e,vx,vy)
 if free(e.x+vx,e.y,.25) then e.x+=vx end
 if free(e.x,e.y+vy,.25) then e.y+=vy end
 e.mv=true
 e.wk=(e.wk+.08)%2
end

function hurt(e)
 e.hp-=1
 e.hit,e.st=6,"hunt"
 bp(14)
 if e.hp<=0 then
  e.dead,e.dt,gl=true,0,3
  kills+=1
  left-=1
  msg("down!")
  bp(16)
 end
end

function plus(x,y,c)
 pset(x-1,y,c)
 pset(x+1,y,c)
 pset(x,y-1,c)
 pset(x,y+1,c)
end

-- (ox,oy) from you, turned to
-- your view: r right, f ahead
function rel(ox,oy)
 local dx,dy=cos(pa),sin(pa)
 return dx*oy-dy*ox,dx*ox+dy*oy
end

-- where the way to (ox,oy)
-- meets the screen edge;
-- v = on a side edge
function edge(ox,oy)
 local r,f=rel(ox,oy)
 local s=15.5/max(abs(r),abs(f))
 return 15.5+r*s,15.5-f*s,abs(r)>abs(f)
end

-- the navigator arrow
function arrow(ox,oy,c)
 local r,f=rel(ox,oy)
 local l=sqrt(r*r+f*f)
 if l>.1 then
  r,f=r/l,f/l
  circfill(16,3,3,0)
  local x,y=16+r*3,3-f*3
  line(16-r*2,3+f*2,x,y,c)
  line(x,y,16+r+f*1.5,3-f+r*1.5,c)
  line(x,y,16+r-f*1.5,3-f-r*1.5,c)
 end
end

function drplay()
 if md=="map" then return drmap() end
 -- when you die you sink
 view(0,32,px,py,pa,hp<=0 and min(dt\3,14) or bob,1)
 if hp>0 then
   -- crosshair: bright on a target
  local on=false
  for e in all(foes) do
   if not e.dead and e.vis and abs(e.sx-16)<max(1.2,e.s*.2)*aw then on=true end
  end
  local c,xh=on and 15 or 3,gv"cross"
  if xh==1 then plus(16,16,c) end
  if xh==2 then pset(16,16,c) end
  if spark>0 then pset(16+rnd(3)-1,16+rnd(3)-1,5) end
  -- the flag on your shoulder
  if hasf then
   line(3,17,3,31,3)
   for x=4,8 do
    local y=17+sin(x/8-fc/20)
    line(x,y,x,y+3,15-(x+fc\4)%2)
   end
  end
  -- your gun
  local x,y=16+flr(sin(wph)*1.5+.5),24+(gk>0 and 1 or 0)+abs(bob)
  if gk>2 then
   plus(x,y-5,5)
   pset(x,y-5,4)
  end
  rectfill(x-1,y-2,x+1,y+8,3)
  rectfill(x-3,y+3,x+3,y+8,2)
  line(x-2,y+3,x+2,y+3,4)
  pset(x,y-3,4)
  -- soldiers on to you that you
  -- can't see: edge marks
  local rv=gv"radar"
  for e in all(foes) do
   local ox,oy=e.x-px,e.y-py
   if rv>1 and not e.dead and not e.vis and (rv>2 or abs(ox)+abs(oy)<12 and (e.see or e.st=="hunt")) then
    local x,y,v=edge(ox,oy)
    local c=e.fl>0 and 11 or 10
    if v then line(x,y-1,x,y+1,c) else line(x-1,y,x+1,y,c) end
   end
  end
  -- navigator: 3 steps ahead
  -- on the way to the goal
  if ng then
   local tx,ty=ng.x,ng.y
   if nf then
    local i=flr(py)*32+flr(px)
    for k=1,3 do i=nxt(nf,i) end
    tx,ty=i%32+.5,i\32+.5
   end
   arrow(tx-px,ty-py,ng==base and 14 or 15)
  end
 end
 -- rings: flag grabbed or home
 if rf>0 then
  local r=(12-rf)*2.5
  circ(16,16,r,14)
  circ(16,16,r-7,13)
 end
 -- hit: a bar on the edge the
 -- shot came from
 if hurtf>0 then
  local x,y,v=edge(hx-px,hy-py)
  local c=hurtf%4<2 and 11 or 9
  for k=0,1 do
   if v then
    line(x,y-5,x,y+5,c)
    x+=sgn(16-x)
   else
    line(x-5,y,x+5,y,c)
    y+=sgn(16-y)
   end
  end
 end
 -- flags (blinks while you
 -- carry one)
 local s=tostr(caps)
 rectfill(0,0,4+#s*4,6,0)
 line(0,0,0,6,3)
 rectfill(1,0,2,2,hasf and fc\4%2*15 or 14)
 print(s,4,1,4)
 -- health
 rectfill(21,0,31,1,0)
 for i=1,10 do
  pset(21+i,0,i<=hp and (hp<=3 and fc\4%2==0 and 1 or 5) or 1)
 end
 -- soldiers left
 s=tostr(left)
 rectfill(31-#s*4,25,31,31,0)
 print(s,32-#s*4,26,10)
 if msgt>0 and (msgt>12 or msgt%4<2) then ctext(msgs,8,5) end
end

-- map colours per tile kind
mc=split"0,1,3,4,2,2,1"

-- the town, one dot per tile
function drmap()
 -- scans in, row by row
 for i=0,min(1023,t*48) do pset(i%32,i\32,mc[tm[i]+1]) end
 if t<22 then line(0,t*1.5,31,t*1.5,15) end
 -- the way: marching dots
 if nf then
  local i=flr(py)*32+flr(px)
  for k=1,80 do
   local j=nxt(nf,i)
   if j==i then break end
   i=j
   if (k-fc\3)%3==0 then pset(i%32,i\32,ng==base and 14 or 15) end
  end
 end
 -- base gate, the flag
 local b=fc\6%2==0
 rect(sx0-1.5,sy0-1.5,sx0+.5,sy0+.5,b and 15 or 13)
 if not hasf and b then pset(fg.x,fg.y,15) end
 -- soldiers
 for e in all(foes) do
  if not e.dead then pset(e.x,e.y,fc\3%2==0 and 11 or 9) end
 end
 -- you, + which way you face
 pset(px+cos(pa)*1.5,py+sin(pa)*1.5,3)
 pset(px,py,5)
 -- the menu bar
 local y=25+flr(mh+.5)
 if y<32 then
  rectfill(0,y,31,31,4)
  clp(0,y,31,31)
  ditems(psc-11-y+25,0)
  clp(0,0,31,31)
 end
end

function drdone()
 zoom(.4,3)
 if t\6%2==0 then ctext(won and "you won" or "you died",1,5) end
 ctext("flags",8,3)
 cbig(tostr(caps),14,5)
 local k=t\20%3
 if t>30 and k==0 then
  rectfill(1,26,30,31,0)
  print("🅾️ menu",2,27,4)
 elseif k==1 then
  ctext("kills "..kills,27,3)
 else
  ctext(newhi and "new hi!" or "hi "..best,27,newhi and 5 or 3)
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
  print(sub("strike",1,k\3-4),4,15,3)
  rectfill(2,24,29,25,1)
  rectfill(2,24,2+mid(0,k-30,27),25,5)
 end
end

-- menu: look around the plaza
-- while soldiers patrol
function tomenu()
 loadmap()
 items,sel=mitems,1
 md,px,py,pa,left,picks="demo",15.5,19.5,.25,0,{}
 foes={}
 for i=1,3 do
  add(foes,{x=13+i*1.5,y=10.5,k="e",hp=3,hit=0,fl=0,cool=60,wk=0,a=rnd(),st="idle"})
 end
 go("menu")
end

function demo()
 pa=(pa+.002)%1
 for e in all(foes) do
  e.mv=true
  e.wk=(e.wk+.08)%2
  if (fc+e.x*7)\1%90==0 then e.a=rnd() end
  emove(e,cos(e.a)*.012,sin(e.a)*.012)
 end
end

function upmenu()
 demo()
 mvsel()
 if sel<=top then top=sel-1 end
 if sel>top+3 then top=sel-3 end
 sc=ease(sc,top*6)
 bry=ease(bry,15+(sel-1)*6)
 chg(items[sel])
 for i in all(items) do i.vt=max(0,i.vt-1) end
end

-- ⬆️⬇️ move the bar, skipping
-- the -headers-
function mvsel()
 local d=(btnp(3) and 1 or 0)-(btnp(2) and 1 or 0)
 if d~=0 then
  repeat sel=(sel-1+d)%#items+1 until not items[sel].h
  bp(0)
 end
end

-- change an item: ⬅️➡️/🅾️ step
-- the value, ❎ back to default
function chg(it)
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
end

-- old value rolls out, new in
function setv(it,v,d)
 it.ov,it.v,it.dr,it.vt=it.o[it.v],v,d,6
 dset(it.i,v)
 apply()
end

function drmenu()
 -- live preview on top
 clp(0,0,31,12)
 view(0,13,px,py,pa,0,.55)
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
   print(it.n,0,y,c or it.h or 3)
   if it.o then
    if clp(max(b0,16),max(b1,y),b2,min(b3,y+4)) then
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
 for s in all(split("0,2,0730,0535/1,2,0869,0870,5675/2,3,0b64,0b68,0b6b,0b70,5770/3,3,08f0,06eb,56e4/4,1,053e,0339/5,5,0a24,0a2b,0a30,0a37,083c,563c/6,4,168a,168d,1690,1693,1696,1699,169c,169f,16a2,16a5,16a8,16ab,14ae,14b1,14b4,54b7/7,2,06f7,54fc/11,1,0fa6,0b9e,5798/12,3,0a30,0a37,583c/13,1,0b9e,5796/14,2,3c94,588e/15,1,053c/16,3,0aa4,0a9e,0898,5692/17,2,3d98,5990/18,1,538a/19,4,0b64,0b6b,0b70,5b77/20,8,0aa4,0aa1,0a9d,5a98/21,3,0adf,0ae4,0ae8,1aeb,58eb/22,5,0d64,0d68,0d6b,2d70,2d70,5b70","/")) do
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
