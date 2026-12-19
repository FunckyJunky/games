pico-8 cartridge // http://www.pico-8.com
version 41
__lua__
-- dot fighter 3d
-- a voxel dogfight on a
-- 32x32 led dot display
--
-- enemy planes come in waves.
-- shoot them all down!
--  ⬅️➡️ bank   ⬆️⬇️ climb/dive
--  hold ❎ guns
--  hold 🅾️ boost
--  🅾️ once you have "lock":
--     fires a missile
--  land on the runway (bright
--  strip) to repair + rearm,
--  then 🅾️ + ⬆️ to take off
-- pause menu: toggle view
--
-- hud: kills top-left, health
-- + missiles top-right, [ ] =
-- enemy, diamond = aim there,
-- + = where your guns point,
-- left bar = height, right bar
-- = throttle + speed, bottom
-- dot = nearest enemy.
-- "check 6" = enemy behind you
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

fov=.7
ws=16/fov -- px per unit at distance 1
wl,hr=1.5,2 -- water level, runway height

-- enemy model: 7 points
-- (fwd,right,up) + 4 lines
mdl=split".9,0,0,-.8,0,0,0,-1.15,0,0,1.15,0,-.75,0,.5,-.75,-.4,0,-.75,.4,0"
mln=split"1,2,3,4,2,5,6,7"

function _init()
 pal()
 cls()
 mksfx()
 cartdata("dotfighter3d_v1")
 best=dget(0)
 items={
  {n="fight",go=newfight},
  {n="view",v=1,o=split"chs,cpt"},
  {n="stick",v=1,o=split"nrm,inv"},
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
 dl,ybf,kb={},{},{}
 for i=0,1023 do dl[i]=-1 end
 fc,sel,top,sc,bry=0,1,0,0,15
 wl_,k0,k1,k2,k3=31,0,0,31,31
 msgt,hitf,crt,pvx,pvy,pvz=0,0,0,0,0,0
 -- depth steps for the terrain
 zs,fz,fg,NZ={},{},{},37
 local z,dz=.5,.15
 for k=1,NZ do
  zs[k],fz[k],fg[k]=z,ws/z,z*.08
  z+=dz
  dz*=1.07
 end
 genworld()
 apply()
 go("boot",true)
 menuitem(1,"toggle view",function()
  local it=byn.view
  it.v=3-it.v
  apply()
 end)
 menuitem(2,"main menu",tomenu)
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
  local a=s==1 and rw(k,e,k) or rw(e,e,e)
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
 cock=gv"view"==2
 inv=gv"stick"==2
 if not snd then sfx(-1,3) end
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

function msg(s,xw) msgs,msgx,msgt=s,xw,50 end

-->8
-- loop + led renderer

function _update()
 fc=(fc+1)%30000
 t+=1
 if wp<32 then wp+=3 end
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
-- world + voxel renderer

-- 64x64 wrapping height map:
-- 3 octaves of value noise,
-- a flat strip for the airfield
-- and light from the slopes
function genworld()
 srand(42)
 local oc={}
 for k=1,3 do
  local n,g=2^(k+1),{}
  for i=0,n*n-1 do g[i]=rnd() end
  oc[k]={n,g}
 end
 H,L={},{}
 for y=0,63 do
  for x=0,63 do
   local h=0
   for k=1,3 do
    local n,g=unpack(oc[k])
    local fx,fy=x*n/64,y*n/64
    local ix,iy=flr(fx),flr(fy)
    local tx,ty=fx-ix,fy-iy
    tx,ty=tx*tx*(3-2*tx),ty*ty*(3-2*ty)
    local x1,y0,y1=(ix+1)%n,iy*n,(iy+1)%n*n
    local a,b,c,d=g[y0+ix],g[y0+x1],g[y1+ix],g[y1+x1]
    local v=a+(b-a)*tx
    h=h+(v+(c+(d-c)*tx-v)*ty)/2^(k-1)
   end
   h=max(0,h/1.75-.32)*17
   local ry=abs(y-31)
   if x>=6 and x<=54 and ry<=5 then
    h=min(h,hr+max(0,ry-2)*1.3)
   end
   if x>=22 and x<=42 and ry<=1 then h=hr end
   H[y*64+x]=h
  end
 end
 for y=0,63 do
  for x=0,63 do
   local i=y*64+x
   local h,l=H[i],0
   if h>wl then
    local d=h-H[y*64+(x+1)%64]+h-H[(y+1)%64*64+x]
    l=1.4+h*.35+mid(-1.6,d*1.1,1.6)
    if h>8 then l+=.8 end
   end
   if x>=22 and x<=42 and abs(y-31)<=1 then
    -- runway: dashed centre line
    l=y==31 and (x%3==0 and 5.6 or 2) or 3.6
   end
   L[i]=l
  end
 end
 stars={}
 for i=1,30 do
  add(stars,{rnd(),.01+rnd(.12),rnd()<.25 and 2 or 1})
 end
end

function ground(x,y)
 return H[(flr(y)&63)*64+(flr(x)&63)]
end

function onrw(x,y)
 return x>=22 and x<43 and y>=30 and y<33
end

-- shortest offset on the
-- wrapping 64x64 world
function wrap(d) return (d+32)%64-32 end

-- draw the world into rows
-- y0..y0+h-1. camera at
-- (cx,cy,cz), yaw ca, pitch cp,
-- roll cr; vs = vertical scale
function view(y0,h,cx,cy,cz,ca,cp,cr,vs)
 local W=ws*vs
 local dx,dy=cos(ca),sin(ca)
 local px,py=-dy*fov,dx*fov
 local hz=y0+h/2-sin(cp)*W
 local sl=-sin(cr)/cos(cr)
 local yb0=y0+h
 -- sky: stars + sun
 for s in all(stars) do
  local a=(s[1]-ca+.5)%1-.5
  if abs(a)<.13 then
   local x=16+16*sin(a)/cos(a)/fov
   pset(x,hz-(x-15.5)*sl+sin(s[2])*W,s[3])
  end
 end
 local a=(.07-ca+.5)%1-.5
 if abs(a)<.15 then
  local x=16+16*sin(a)/cos(a)/fov
  local y=hz-(x-15.5)*sl+sin(.035)*W
  circfill(x,y,3,1)
  circfill(x,y,2,5)
 end
 -- terrain: march each column
 -- front to back, draw only
 -- what pokes above so far
 local H,L,zs,fg,f=H,L,zs,fg,{}
 for k=1,NZ do f[k]=fz[k]*vs end
 for c=0,31 do
  local hc=hz-(c-15.5)*sl
  local cam=(c+.5)/16-1
  local rx,ry=dx+px*cam,dy+py*cam
  local yb,o=yb0,c*NZ
  kb[c]=NZ+1
  for k=1,NZ do
   local z=zs[k]
   -- &63 floors + wraps at once
   local i=(((cy+ry*z)&63)<<6)+((cx+rx*z)&63)
   local y=hc+(cz-H[i])*f[k]
   if y<yb then
    local l=L[i]
    if l==0 then
     -- water, with glints
     l=(i*13+fc\3)%37==0 and 3 or 1
    else
     l=(l-fg[k])\1
     if l<1 then l=1 end
    end
    line(c,y,c,yb-1,l)
    yb=y
    if yb<=y0 then kb[c]=k break end
   end
   ybf[o+k]=yb
  end
  -- haze out to the horizon
  local hy=flr(hc+.5)
  if yb>hy then line(c,hy,c,yb-1,1) end
 end
 -- remember the camera for p3()
 vcx,vcy,vcz,vdx,vdy,vhz,vsl,vW=cx,cy,cz,dx,dy,hz,sl,W
 -- remember the camera for p3()
 vcx,vcy,vcz,vdx,vdy,vhz,vsl,vW=cx,cy,cz,dx,dy,hz,sl,W
 return hz
end

-- project a world point with
-- the last view() camera:
-- returns screen x,y,depth
function p3(x,y,z)
 local ox,oy=wrap(x-vcx),wrap(y-vcy)
 local tz=vdx*ox+vdy*oy
 if tz<.25 then return end
 local sx=16+16*(vdx*oy-vdy*ox)/fov/tz
 return sx,vhz-(sx-15.5)*vsl+(vcz-z)*vW/tz,tz
end

-- is that point behind hills?
function hid(sx,sy,tz)
 local c=flr(sx)
 if c<0 or c>31 then return false end
 local k=0
 while k<NZ and zs[k+1]<tz do k+=1 end
 if k==0 then return false end
 if k>=kb[c] then return true end
 return sy>=ybf[c*NZ+k]
end

-- the camera: chase (behind
-- and above) or cockpit
function camera()
 if cock then return ax,ay,az+.05,yw,pt,rl end
 local d=2.2
 local cx,cy=ax-cos(yw)*d,ay-sin(yw)*d
 local cz=max(az+.85+sin(pt)*d,ground(cx,cy)+.4)
 return cx,cy,cz,yw,pt*.5,rl*.5
end

-- the plane from behind:
-- wings, fin, tail, lights
function drplane(x,y,r,s)
 local wx,wy=cos(r)*s,-sin(r)*s
 local ux,uy=wy*.45,-wx*.45
 -- dark halo so it stands out
 for o=-1,1,2 do
  line(x-wx,y-wy+o,x+wx,y+wy+o,0)
  line(x+o,y,x+ux+o,y+uy,0)
 end
 line(x-wx,y-wy,x+wx,y+wy,4)
 line(x,y,x+ux,y+uy,5)
 line(x+ux*.6-wx*.35,y+uy*.6-wy*.35,x+ux*.6+wx*.35,y+uy*.6+wy*.35,4)
 pset(x,y,5)
 if fc\8%2==0 then pset(x-wx,y-wy,5) else pset(x+wx,y+wy,5) end
 if th>.3 and fc%3>0 then pset(x,y+1,th>.7 and 5 or 3) end
end

-->8
-- flight model

-- ri: roll in, pi: pitch in,
-- ti: throttle in (-1,0,1)
-- returns "crash","lift","touch"
function fly(ri,pi,ti)
 th=mid(0,th+ti*.02,1)
 if gnd then
  rl=0
  yw=(yw-ri*.004)%1
 elseif ri~=0 then
  rl=mid(-.17,rl+ri*.01,.17)
 else
  rl*=.9
 end
 if pi~=0 then
  pt=mid(-.08,pt+pi*.004,.08)
 else
  pt*=.95
 end
 if gnd then pt=mid(0,pt,.04) end
 -- speed: throttle, climb/dive
 local tv=gnd and th*.2 or .05+th*.17
 sp=sp+(tv-sp)*.02
 if gnd then
  if th<.1 then sp*=.97 end
 else
  sp=sp+sin(pt)*.004
 end
 sp=mid(0,sp,.32)
 stall=not gnd and sp<.075
 local z0=az
 if not gnd then
  -- bank = turn
  yw=(yw-rl*.05)%1
  if stall then pt=max(-.08,pt-.005) end
  az=min(az-sin(pt)*sp-(stall and .02 or 0),22)
 end
 local v=cos(pt)*sp
 ax=(ax+cos(yw)*v)%64
 ay=(ay+sin(yw)*v)%64
 vz=az-z0
 local g=ground(ax,ay)
 if gnd then
  az=g+.3
  if not onrw(ax,ay) then return "crash" end
  if sp>.09 and pt>.02 then
   gnd=false
   return "lift"
  end
 elseif az<g+.3 then
  if onrw(ax,ay) and vz>-.05 and abs(rl)<.07 then
   gnd,az=true,g+.3
   return "touch"
  end
  return "crash"
 end
end

-- helpers: a facing as a 3d
-- unit vector; vector you ->
-- (x,y,z) plus its length;
-- move by velocity + age
function fw(a,p) return cos(a)*cos(p),sin(a)*cos(p),-sin(p) end

function dv(x,y,z)
 local dx,dy,dz=wrap(x-ax),wrap(y-ay),z-az
 return dx,dy,dz,sqrt(dx*dx+dy*dy+dz*dz)
end

function mv(o)
 o.x=(o.x+o.vx)%64
 o.y=(o.y+o.vy)%64
 o.z+=o.vz
 o.l-=1
end

-- a bullet (j = spread)
function fire(x,y,z,fx,fy,fz,v,o,j)
 add(shots,{x=x%64,y=y%64,z=z,vx=(fx+rnd(j)-j/2)*v,vy=(fy+rnd(j)-j/2)*v,vz=(fz+rnd(j)-j/2)*v,l=22,own=o})
end

function clearfx()
 foes,shots,fx,mis,fls={},{},{},{},{}
 ltg,lockt,lkd=nil,0,false
end

function newfight()
 md,kills,wave,wt,hp,nmis,gcool,crt="fight",0,0,0,10,4,0,0
 clearfx()
 ax,ay,yw=30,20,0
 az=max(9,ground(ax,ay)+5)
 gnd,sp,th,pt,rl,vz=false,.15,.55,0,0,0
 go("play")
 engon()
end

-- engine: a looping sfx whose
-- pitch follows the throttle
function engon() if snd then sfx(16,3) end end

function engine()
 local p=flr(8+th*14+sp*30)
 local a=0x3200+16*68
 poke2(a,p+2*64+2*512)
 poke2(a+2,p+1+2*64+2*512)
end

function upplay()
 msgt=max(0,msgt-1)
 hitf=max(0,hitf-1)
 upworld(crt==0)
 if crt>0 then
  crt-=1
  if crt==0 then
   newhi=kills>best
   if newhi then
    best=kills
    dset(0,best)
   end
   go("done")
  end
  return
 end
 local ri=(btn(1) and 1 or 0)-(btn(0) and 1 or 0)
 local pi=(btn(2) and 1 or 0)-(btn(3) and 1 or 0)
 if inv then pi=-pi end
 -- auto throttle, 🅾️ = boost
 local w=btn(4) and 1 or gnd and 0 or .55
 local x0,y0,z0=ax,ay,az
 local e=fly(ri,pi,w>th+.01 and 1 or w<th-.01 and -1 or 0)
 pvx,pvy,pvz=wrap(ax-x0),wrap(ay-y0),az-z0
 engine()
 if e=="crash" then crash() return end
 if e=="touch" then msg("repair") end
 upfight()
 if crt>0 then return end
 -- warnings
 warn=nil
 if stall then warn="stall!"
 elseif not gnd and az-ground(ax,ay)<1.4 and vz<-.015 and not (abs(ay-31.5)<4 and ax>6 and ax<44) then
  warn="pull up"
 else
  -- an enemy on your tail?
  local fx,fy,fz=fw(yw,pt)
  for e in all(foes) do
   local dx,dy,dz,d=dv(e.x,e.y,e.z)
   if e.mode=="hunt" and d<7 and fx*dx+fy*dy+fz*dz<0 then warn="check 6" end
  end
 end
 if warn and fc%(warn=="check 6" and 30 or 10)==0 then bp(12) end
end

function crash()
 crt=60
 bp(10)
 sfx(-1,3)
 msg("mayday!")
 boom(ax,ay,az,16)
end

-->8
-- dogfight

-- your guns, missile lock,
-- repairs, smoke
function upfight()
 local fx,fy,fz=fw(yw,pt)
 gcool=max(0,gcool-1)
 if btn(5) and gcool==0 and not gnd then
  gcool=3
  -- left and right wing guns
  local o=fc\3%2==0 and .25 or -.25
  fire(ax+fx*.6-sin(yw)*o,ay+fy*.6+cos(yw)*o,az+fz*.6,fx,fy,fz,sp+.75,1,0)
  bp(11)
 end
 -- lock on: the enemy nearest
 -- your nose, held for 1s
 local tg,bc=nil,.97
 for e in all(foes) do
  if e.mode~="fall" then
   local dx,dy,dz,d=dv(e.x,e.y,e.z)
   local c=(fx*dx+fy*dy+fz*dz)/d
   if d<16 and c>bc then tg,bc=e,c end
  end
 end
 if tg and tg==ltg then
  lockt=min(lockt+1,30)
  if lockt==30 and not lkd then
   lkd=true
   msg("lock")
   bp(18)
  end
 else
  ltg,lockt,lkd=tg,0,false
 end
 if ltg and lockt<30 and lockt%6==1 then bp(18) end
 -- fox 2!
 if btnp(4) and lkd and nmis>0 then
  nmis-=1
  local v=sp+.1
  add(mis,{x=ax,y=ay,z=az-.2,vx=fx*v,vy=fy*v,vz=fz*v,s=v,l=150,tg=ltg})
  evade(ltg)
  msg("fox 2")
  bp(17)
 end
 -- repair + rearm on the runway
 if gnd then
  if fc%15==0 and hp<10 then hp+=1 end
  nmis=4
  if msgt<10 then msg("🅾️⬆️ fly",8) end
 end
 if hp<=3 and fc%4==0 then puff(ax-fx*.5,ay-fy*.5,az,1) end
end

-- everything that flies:
-- debris, bullets, missiles,
-- enemies, waves. dmg = you
-- can be hit
function upworld(dmg)
 for p in all(fx) do
  mv(p)
  p.vz-=p.g
  if p.l<=0 then del(fx,p) end
 end
 for f in all(fls) do
  f.l-=1
  if f.l<=0 then del(fls,f) end
 end
 for s in all(shots) do
  mv(s)
  local dead=s.l<=0
  if s.z<ground(s.x,s.y) then
   dead=true
   puff(s.x,s.y,s.z,2)
  elseif s.own==1 then
   for e in all(foes) do
    if e.mode~="fall" and hitp(s,e.x,e.y,e.z,.9) then
     dead=true
     hurt(e,1)
     break
    end
   end
  elseif dmg and hitp(s,ax,ay,az,.5) then
   dead=true
   ouch(1)
  end
  if dead then del(shots,s) end
 end
 for m in all(mis) do
  local e=m.tg
  m.s=min(.45,m.s+.015)
  if not e.gone and e.mode~="fall" then
   local dx,dy,dz=wrap(e.x-m.x),wrap(e.y-m.y),e.z-m.z
   local d=sqrt(dx*dx+dy*dy+dz*dz)
   if d<.9 then
    hurt(e,6)
    m.l=0
   else
    -- steer toward the target
    local k=m.s/d
    m.vx=m.vx+(dx*k-m.vx)*.12
    m.vy=m.vy+(dy*k-m.vy)*.12
    m.vz=m.vz+(dz*k-m.vz)*.12
   end
  end
  mv(m)
  if fc%2==0 then puff(m.x,m.y,m.z,2) end
  if m.l<=0 or m.z<ground(m.x,m.y) then
   boom(m.x,m.y,m.z,6)
   del(mis,m)
  end
 end
 for e in all(foes) do upfoe(e,dmg) end
 if md=="fight" then
  if wt>0 then
   wt-=1
   if wt==0 then
    for i=1,min(wave,4) do spawn(i==1) end
   end
  elseif #foes==0 then
   wave+=1
   wt=75
   msg("wave "..wave)
   bp(9)
   if wave>1 then
    hp=min(10,hp+3)
    nmis=min(4,nmis+2)
   end
  end
 elseif #foes==0 then
  spawn(false,true)
 end
end

-- did bullet s pass within r?
function hitp(s,x,y,z,r)
 for k=0,1 do
  local q=k*.5
  local dx,dy,dz=wrap(x-s.x+s.vx*q),wrap(y-s.y+s.vy*q),z-s.z+s.vz*q
  if dx*dx+dy*dy+dz*dz<r*r then return true end
 end
end

-- new enemy: front = ahead of
-- you, demo = on your tail
function spawn(front,demo)
 local a,d=front and yw+rnd(.16)-.08 or rnd(),18+rnd(4)
 if demo then a,d=yw+.5,7 end
 local x,y=(ax+cos(a)*d)%64,(ay+sin(a)*d)%64
 local w=min(wave,6)
 add(foes,{x=x,y=y,z=max(az+rnd(3)-1,ground(x,y)+4),
  yw=demo and yw or atan2(wrap(ax-x),wrap(ay-y)),
  pt=0,rl=0,sp=.14,vx=0,vy=0,vz=0,l=0,hp=3+wave\3,
  mode="hunt",mt=0,cool=40,n=0,hit=0,
  tr=.0052+w*.0008,acc=.988-w*.003})
end

-- hard break turn
function evade(e)
 e.mode,e.mt="evd",40+rnd(40)
 e.ea=(e.yw+(rnd()<.5 and .3 or -.3))%1
 e.ep=rnd(.16)-.08
end

-- enemy brain + flight
function upfoe(e,dmg)
 e.hit=max(0,e.hit-1)
 e.cool=max(-1,e.cool-1)
 -- ex,ey,ez: from you to it
 local ex,ey,ez,d=dv(e.x,e.y,e.z)
 local fx,fy,fz=fw(e.yw,e.pt)
 local w=min(wave,6)
 if e.mode=="fall" then
  -- shot down: spin + smoke
  e.pt=max(-.12,e.pt-.004)
  e.rl+=.03
  e.mt-=1
  if fc%3==0 then puff(e.x,e.y,e.z,2) end
 else
  local ta,tp=e.yw,0
  if e.mode=="hunt" then
   -- aim where you will be
   local q=d/(.6+e.sp)*.6
   local tx,ty,tz=pvx*q-ex,pvy*q-ey,pvz*q-ez
   ta=atan2(tx,ty)
   tp=atan2(sqrt(tx*tx+ty*ty),-tz)
   if d<2.2 then e.mode,e.mt="ext",40 end
   -- you on its tail? break!
   local pf,pg,ph=fw(yw,pt)
   if d<10 and (pf*ex+pg*ey+ph*ez)/d>.95 and fx*ex+fy*ey+fz*ez>0 and rnd()<.04 then
    evade(e)
   end
  else
   e.mt-=1
   if e.mode=="ext" then tp=.03 else ta,tp=e.ea,e.ep end
   if e.mt<=0 then e.mode="hunt" end
  end
  tp=(tp+.5)%1-.5
  local dyw=(ta-e.yw+.5)%1-.5
  local tr=e.tr*(e.mode=="evd" and 1.4 or 1)
  e.yw=(e.yw+mid(-tr,dyw,tr))%1
  e.rl=e.rl+(mid(-.2,-dyw*4,.2)-e.rl)*.15
  e.pt=e.pt+mid(-.006,mid(-.12,tp,.12)-e.pt,.006)
  -- stay off hills, under 17
  if e.z<max(ground(e.x+fx*1.5,e.y+fy*1.5),ground(e.x+fx*3,e.y+fy*3))+2.2 then
   e.pt=min(.1,e.pt+.012)
  end
  if e.z>17 then e.pt=max(-.08,e.pt-.006) end
  -- speed up to close the gap
  local ts=e.mode=="evd" and .17 or e.mode=="hunt" and .14+mid(0,(d-5)*.01,.065) or .14
  e.sp=e.sp+(ts-e.sp)*.05
  -- guns: bursts of 3
  if e.mode=="hunt" and d<11 and -(fx*ex+fy*ey+fz*ez)/d>e.acc and e.cool<=0 then
   e.n+=1
   e.cool=e.n%3==0 and 60-w*4 or 5
   fire(e.x+fx*.6,e.y+fy*.6,e.z+fz*.6,fx,fy,fz,e.sp+.6,2,.05-w*.005)
   if d<12 then bp(14) end
  end
 end
 local c=cos(e.pt)*e.sp
 e.vx,e.vy,e.vz=cos(e.yw)*c,sin(e.yw)*c,-sin(e.pt)*e.sp
 mv(e)
 if e.z<ground(e.x,e.y)+.15 or e.mode=="fall" and e.mt<=0 then
  if e.mode~="fall" and md=="fight" then
   kills+=1
   msg("splash!")
  end
  boom(e.x,e.y,e.z,12)
  bp(10)
  e.gone=true
  del(foes,e)
 elseif dmg and e.mode~="fall" and d<.6 then
  -- mid-air collision
  ouch(4)
  hurt(e,9)
 end
end

-- enemy takes n damage
function hurt(e,n)
 e.hp-=n
 e.hit=4
 for i=1,3 do
  add(fx,{x=e.x,y=e.y,z=e.z,vx=rnd(.2)-.1,vy=rnd(.2)-.1,vz=rnd(.15),g=.01,l=8,c=5})
 end
 bp(15)
 if e.hp<=0 and e.mode~="fall" then
  e.mode,e.mt="fall",90
  boom(e.x,e.y,e.z,8)
  if md=="fight" then
   kills+=1
   msg("kill!")
   bp(19)
  end
 elseif e.mode=="hunt" and rnd()<.5 then
  evade(e)
 end
end

-- you take n damage
function ouch(n)
 hp-=n
 hitf=8
 bp(20)
 if hp<=0 then crash() end
end

-- smoke puff (c = brightness)
function puff(x,y,z,c)
 if #fx<90 then
  add(fx,{x=x,y=y,z=z,vx=0,vy=0,vz=.01,g=0,l=20,c=c})
 end
end

-- fireball + flying debris
function boom(x,y,z,n)
 add(fls,{x=x,y=y,z=z,l=10,r=.7})
 for i=1,n do
  if #fx<90 then
   local a,b,v=rnd(),rnd(.5)-.25,.05+rnd(.12)
   add(fx,{x=x,y=y,z=z,vx=cos(a)*cos(b)*v,vy=sin(a)*cos(b)*v,vz=-sin(b)*v+.05,g=.006,l=15+rnd(20),c=5})
  end
 end
end

-- draw everything that flies
function drobjs()
 for p in all(fx) do
  local x,y=p3(p.x,p.y,p.z)
  if x then pset(x,y,min(p.c,p.l\4+1)) end
 end
 for e in all(foes) do drfoe(e) end
 for m in all(mis) do
  local x,y=p3(m.x,m.y,m.z)
  if x then pset(x,y,5) end
 end
 for s in all(shots) do
  local x,y=p3(s.x,s.y,s.z)
  if x then
   local c=s.own==1 and 5 or 3
   local u,v=p3(s.x-s.vx,s.y-s.vy,s.z-s.vz)
   if u then line(x,y,u,v,c) else pset(x,y,c) end
  end
 end
 for f in all(fls) do
  local x,y,tz=p3(f.x,f.y,f.z)
  if x and not hid(x,y,tz) then
   circfill(x,y,f.r*vW/tz*(1-f.l/14),f.l>4 and 5 or 2)
  end
 end
end

-- enemy as a little 3d
-- wireframe plane (or a dot
-- when far away)
function drfoe(e)
 e.vis=false
 local sx,sy,tz=p3(e.x,e.y,e.z)
 if not sx or tz>zs[NZ] or hid(sx,sy,tz) then return end
 e.vis,e.sx,e.sy,e.tz=true,sx,sy,tz
 local lv=e.hit>0 and fc%2==0 and 1 or e.mode=="fall" and 3 or 5
 if vW/tz<1.6 then
  pset(sx,sy,lv)
  return
 end
 -- body axes from yaw/pitch/roll
 local cy,sy_,cp,sp_=cos(e.yw),sin(e.yw),cos(e.pt),-sin(e.pt)
 local fx,fy,fz=cy*cp,sy_*cp,sp_
 local ux,uy,uz=-cy*sp_,-sy_*sp_,cp
 local cr,sr=cos(e.rl),-sin(e.rl)
 local rx,ry,rz=-sy_*cr-ux*sr,cy*cr-uy*sr,-uz*sr
 ux,uy,uz=ux*cr-sy_*sr,uy*cr+cy*sr,uz*cr
 local X,Y={},{}
 for i=1,7 do
  local a,b,c=mdl[i*3-2],mdl[i*3-1],mdl[i*3]
  X[i],Y[i]=p3(e.x+fx*a+rx*b+ux*c,e.y+fy*a+ry*b+uy*c,e.z+fz*a+rz*b+uz*c)
 end
 -- dark halo above + below,
 -- then the bright lines
 for o in all{-1,1,0} do
  for k=1,7,2 do
   local i,j=mln[k],mln[k+1]
   if X[i] and X[j] then line(X[i],Y[i]+o,X[j],Y[j]+o,o==0 and lv or 0) end
  end
 end
end

function plus(x,y,c)
 pset(x-1,y,c)
 pset(x+1,y,c)
 pset(x,y-1,c)
 pset(x,y+1,c)
end

-- fight overlay: gun cross,
-- enemy boxes, lead diamond
function drsight()
 local fx,fy,fz=fw(yw,pt)
 if not cock then
  local x,y=p3(ax+fx*12,ay+fy*12,az+fz*12)
  if x then plus(x,y,3) end
 end
 for e in all(foes) do
  if e.vis and e.mode~="fall" then
   local b=max(2,flr(vW/e.tz*1.2))
   local c=e==ltg and lkd and (fc%4<2 and 5 or 2) or 3
   for i=-1,1,2 do
    for j=-1,1,2 do
     local x,y=e.sx+b*i,e.sy+b*j
     line(x-i,y,x,y,c)
     pset(x,y-j,c)
    end
   end
  end
 end
 -- where to aim to hit it
 local e=ltg
 if e and e.vis then
  local _,_,_,d=dv(e.x,e.y,e.z)
  local q=d/(sp+.75)
  local x,y=p3(e.x+e.vx*q,e.y+e.vy*q,e.z+e.vz*q)
  if x then plus(x,y,4) end
 end
end

function drplay()
 local cx,cy,cz,ca,cp,cr=camera()
 if hitf>0 then cr+=rnd(.03)-.015 end
 local hz=view(0,32,cx,cy,cz,ca,cp,cr,1)
 drobjs()
 if crt==0 then
  if cock then
   -- boresight -v-
   line(10,16,13,16,4)
   line(18,16,21,16,4)
   line(14,16,15,17,4)
   line(16,17,17,16,4)
  else
   drplane(16,hz+(cz-az)*ws/2.2,rl-cr,5)
  end
  drsight()
 elseif crt>55 then
  rectfill(0,0,31,31,crt-55)
 end
 if hitf>0 then
  local c=hitf%2==0 and 3 or 0
  rect(0,0,31,31,c)
  rect(1,1,30,30,c)
 end
 hud()
 if warn and crt==0 then
  if fc%10<6 then ctext(warn,8,5) end
 elseif msgt>0 and (msgt>15 or msgt%4<2) then
  ctext(msgs,8,5,msgx)
 end
end

function hud()
 -- kills
 local s=tostr(kills)
 rectfill(0,0,#s*4,6,0)
 print(s,1,1,4)
 -- health + missiles
 rectfill(21,0,31,2,0)
 for i=1,10 do
  pset(21+i,0,i<=hp and (hp<=3 and fc\4%2==0 and 1 or 5) or 1)
 end
 for i=1,nmis do pset(33-i*2,2,3) end
 -- height over ground / speed
 rectfill(0,9,0,28,0)
 rectfill(31,9,31,28,0)
 local h=flr(mid(0,(az-ground(ax,ay))/10,1)*19)
 line(0,28-h,0,28,1)
 pset(0,28-h,warn=="pull up" and fc%6<3 and 0 or 5)
 line(31,28-flr(th*19),31,28,1)
 pset(31,28-flr(mid(0,sp/.32,1)*19),5)
 -- nearest enemy, bottom row
 rectfill(0,31,31,31,0)
 local bd,tx,ty=999
 for e in all(foes) do
  local dx,dy,dz,d=dv(e.x,e.y,e.z)
  if e.mode~="fall" and d<bd then bd,tx,ty=d,dx,dy end
 end
 if tx and fc\4%2==0 then
  local a=(atan2(tx,ty)-yw+.5)%1-.5
  local x=a>0 and 1 or 30
  if abs(a)<.2 then
   x=mid(1,flr(16+16*sin(a)/cos(a)/fov),30)
  end
  line(x-1,31,x+1,31,3)
  pset(x,31,5)
 end
end

-->8
-- boot + menu + results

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
  print(sub("fighter",1,k\3-4),2,15,3)
  rectfill(2,24,29,25,1)
  rectfill(2,24,2+mid(0,k-30,27),25,5)
 end
end

-- menu: a demo plane circles
-- the island with an enemy on
-- its tail
function tomenu()
 sfx(-1,3)
 md,wave,kills,crt="demo",1,0,0
 clearfx()
 ax,ay,az,yw=32,18,9,.5
 gnd,sp,th,pt,rl,vz=false,.14,.5,0,0,0
 go("menu")
end

function demo()
 local la=0
 for d=1,4 do
  la=max(la,ground(ax+cos(yw)*d*1.5,ay+sin(yw)*d*1.5))
 end
 local tp=mid(-.05,(la+3.5-az)*.03,.07)
 local x0,y0,z0=ax,ay,az
 local e=fly(rl>-.06 and -1 or 0,pt<tp-.004 and 1 or pt>tp+.004 and -1 or 0,th<.55 and 1 or 0)
 if e=="crash" or gnd then
  gnd,az=false,ground(ax,ay)+3
 end
 pvx,pvy,pvz=wrap(ax-x0),wrap(ay-y0),az-z0
 upworld(false)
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
 -- live preview on top
 clp(0,0,31,12)
 local cx,cy,cz,ca,cp,cr=camera()
 local hz=view(0,13,cx,cy,cz,ca,cp,cr,.5)
 drobjs()
 if not cock then
  drplane(16,hz+(cz-az)*ws*.5/2.2,rl-cr,4)
 end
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

function drdone()
 zoom(.4,3)
 if t\6%2==0 then ctext("mayday!",1,5) end
 ctext("kills",8,3)
 cbig(tostr(kills),14,5)
 if t>30 and t\16%2==0 then
  rectfill(1,26,30,31,0)
  print("🅾️ menu",2,27,4)
 else
  ctext(newhi and "new hi!" or "hi "..best,27,newhi and 5 or 3)
 end
end

-->8
-- sounds, packed in a string:
-- "slot,speed,note,note,../.."
-- each note is the raw 16-bit
-- pico-8 note word in hex
function mksfx()
 for s in all(split("0,2,0730,0535/1,2,0869,0870,5675/2,3,0b64,0b68,0b6b,0b70,5770/3,3,08f0,06eb,56e4/4,1,053e,0339/5,5,0a24,0a2b,0a30,0a37,083c,563c/6,4,168a,168d,1690,1693,1696,1699,169c,169f,16a2,16a5,16a8,16ab,14ae,14b1,14b4,54b7/7,2,06f7,54fc/9,5,0b64,0b6b,0b70,096b,0b70,5b77/10,3,0f9e,0f9c,0d9a,0d98,0b96,0b94,0992,0990,078e,078c,058a,5588/11,1,0b9e,5798/12,2,0937,0937,0000,0937/14,1,0794,5590/15,1,087c,5674/16,2,048c,048d/17,2,0b94,0b97,099a,099d,07a0,07a3,05a6,55a9/18,2,073a/19,3,0b70,0b77,5b7c/20,2,3c98,5b8c","/")) do
  local p=split(s,",",false)
  local a=0x3200+tonum(p[1])*68
  memset(a,0,68)
  for k=3,#p do poke2(a+k*2-6,tonum("0x"..p[k])) end
  poke(a+65,tonum(p[2]),#p-2,0)
 end
 -- engine sfx 16 loops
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
