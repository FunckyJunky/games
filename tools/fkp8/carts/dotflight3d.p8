pico-8 cartridge // http://www.pico-8.com
version 41
__lua__
-- dot flight 3d
-- a voxel flight sim on a
-- 32x32 led dot display
--
-- ⬅️➡️ bank (steer on ground)
-- ⬆️⬇️ pitch: climb / dive
-- hold 🅾️ throttle up
-- hold ❎ throttle down
-- pause menu: toggle view
--
-- take off, fly through the 8
-- rings in order, then land on
-- the runway. your crashes are
-- counted.
--
-- hud: rings top-right, left
-- bar = height over ground,
-- right bar = throttle (dim) +
-- speed (dot), bottom dot =
-- where to go.
--
-- engine: the scene is drawn
-- at 32x32 into the sprite
-- sheet (top-left 4x4 sprites)
-- in colours 0-5 = brightness.
-- render() pokes one round
-- led dot per pixel to screen.

-- led look per level:
-- {corner,edge,centre} in
-- screen colours 1-6, which
-- are remapped to a tint ramp
lc={[0]={0,1,1},{1,2,2},{2,3,3},{3,4,4},{4,5,5},{5,5,6}}

tints={
 {128,132,4,9,10,135},   -- yellow
 {129,131,3,139,11,138}, -- green
 {128,130,136,8,142,15}, -- red
 {129,1,131,140,12,7},   -- blue
}

fov=.7
ws=16/fov -- px per unit at distance 1
wl,hr=1.5,2 -- water level, runway height

-- ring course {x,y,[height over runway]}
course={{46,31,2.6},{56,22},{52,9},{36,5},{18,7},{6,15},{4,25},{13,31,1.4}}

function _init()
 pal()
 cls()
 mksfx()
 items={
  {n="fly",go=newflight},
  {n="view",v=1,o={"chs","cpt"}},
  {n="stick",v=1,o={"nrm","inv"}},
  {n="dots",v=1,o={"rnd","sqr","pls","sml"}},
  {n="tint",v=1,o={"yel","grn","red","blu"}},
  {n="glow",v=2,o={"off","on"}},
  {n="brite",v=5,o={"1","2","3","4","5"}},
  {n="sfx",v=2,o={"off","on"}},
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
 msgt,pkf,crt,fin,nr=0,0,0,0,0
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
 local tp=tints[gv"tint"]
 for k=1,6 do pal(k,tp[k],1) end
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
 rings={}
 for p in all(course) do
  local x,y,g=p[1],p[2],0
  for j=-2,2 do
   for k=-2,2 do g=max(g,ground(x+j,y+k)) end
  end
  add(rings,{x=x+.5,y=y+.5,z=p[3] and hr+p[3] or g+2.6})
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
 -- rings (round, face you)
 for k=max(1,nr),#rings do
  local r=rings[k]
  local ox,oy=wrap(r.x-cx),wrap(r.y-cy)
  local tz=dx*ox+dy*oy
  if tz>.4 and tz<zs[NZ] then
   local sx=16+16*(dx*oy-dy*ox)/fov/tz
   local sy=hz-(sx-15.5)*sl+(cz-r.z)*W/tz
   local rp=1.6*W/tz
   local ki=0
   while ki<NZ and zs[ki+1]<tz do ki+=1 end
   local lv=k==nr and (fc\3%2==0 and 5 or 4) or 2
   for q=0,rp>4 and 1 or 0 do
    local rr=rp-q
    local m=max(8,flr(rr*5))
    for j=0,m-1 do
     local x=sx+cos(j/m)*rr
     local y=sy+sin(j/m)*rr-(x-sx)*sl
     local c=flr(x)
     if c>=0 and c<32 then
      local oc=yb0
      if ki>0 then oc=ki>=kb[c] and -99 or ybf[c*NZ+ki] end
      if y<oc then pset(c,y,lv) end
     end
    end
   end
  end
 end
 return hz
end

-- the camera: chase (behind
-- and above) or cockpit
function camera()
 if cock then return ax,ay,az+.05,yw,pt,rl end
 local d=2.2
 local cx,cy=ax-cos(yw)*d,ay-sin(yw)*d
 local cz=max(az+.55+sin(pt)*d,ground(cx,cy)+.4)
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

-- where to fly next (race)
function target()
 if nr<=#rings then
  local r=rings[nr]
  return r.x,r.y
 end
 return 32,31.5
end

function startpos()
 ax,ay,az,yw=23,31.5,hr+.3,0
 gnd,sp,th,pt,rl,vz=true,0,0,0,0,0
end

function newflight()
 nr,ncr,fin,crt,run=1,0,0,0,false
 startpos()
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
 pkf=max(0,pkf-1)
 if crt>0 then
  crt-=1
  if crt==0 then respawn() end
  return
 end
 local ri=(btn(1) and 1 or 0)-(btn(0) and 1 or 0)
 local pi=(btn(2) and 1 or 0)-(btn(3) and 1 or 0)
 if inv then pi=-pi end
 local ti=(btn(4) and 1 or 0)-(btn(5) and 1 or 0)
 if fin>0 then ti=-1 end
 local e=fly(ri,pi,ti)
 engine()
 if e=="crash" then
  if fin>0 then
   sp=0
  else
   crash()
   return
  end
 elseif e=="lift" then
  run=true
  msg("go!")
 elseif e=="touch" then
  if nr>#rings then
   fin=45
   msg("landed!")
   bp(13)
  else
   msg("touch")
  end
 end
 if uprace() then return end
 -- warnings
 local ra=az-ground(ax,ay)
 local near=abs(ay-31.5)<4 and ax>6 and ax<44
 warn=nil
 if stall then warn="stall!"
 elseif not gnd and ra<1.4 and vz<-.015 and not near then
  warn="pull up"
 end
 if warn and fc%10==0 then bp(12) end
end

-- race: hints, rings, landing
-- (true = stop this frame)
function uprace()
 if gnd and not run and msgt<10 then
  if sp<.06 then msg("🅾️ gas",4)
  else msg(inv and "⬇️ lift" or "⬆️ lift",4) end
 end
 if fin>0 then
  fin-=1
  if fin==0 then
   sfx(-1,3)
   go("done")
  end
  return true
 end
 if nr<=#rings then
  local r=rings[nr]
  local ox,oy,oz=wrap(r.x-ax),wrap(r.y-ay),r.z-az
  if ox*ox+oy*oy+oz*oz<3.3 then
   nr+=1
   pkf=4
   if nr>#rings then
    msg("go land")
    bp(9)
   else
    msg((nr-1).."/"..#rings)
    bp(8)
   end
  end
 end
end

function crash()
 crt=60
 bp(10)
 sfx(-1,3)
 msg("crashed")
end

-- back in the air at the last
-- ring (or on the runway)
function respawn()
 ncr+=1
 if nr>1 then
  local r=rings[nr-1]
  ax,ay,az=r.x,r.y,r.z
  local tx,ty=target()
  yw=atan2(wrap(tx-ax),wrap(ty-ay))
  gnd,sp,th,pt,rl,vz=false,.14,.5,0,0,0
 else
  startpos()
 end
 engon()
end

function drplay()
 local cx,cy,cz,ca,cp,cr=camera()
 local hz=view(0,32,cx,cy,cz,ca,cp,cr,1)
 local py=cock and 16 or hz+(cz-az)*ws/2.2
 if crt==0 then
  if cock then
   -- boresight -v-
   line(10,16,13,16,4)
   line(18,16,21,16,4)
   line(14,16,15,17,4)
   line(16,17,17,16,4)
  else
   drplane(16,py,rl-cr,6)
  end
 else
  -- explosion
  local k=60-crt
  if k<4 then rectfill(0,0,31,31,5-k) end
  for j=1,3 do
   local r=k*.35*j
   if r<24 then circ(16,py,r,max(1,5-flr(r/5))) end
  end
  for j=1,10 do
   local a,d=rnd(),rnd(k*.8)
   pset(16+cos(a)*d,py+sin(a)*d,flr(rnd(5)))
  end
 end
 if pkf>0 then rect(0,0,31,31,pkf+1) end
 hud()
 if warn and crt==0 then
  if fc%10<6 then ctext(warn,8,5) end
 elseif msgt>0 and (msgt>15 or msgt%4<2) then
  ctext(msgs,8,5,msgx)
 end
end

function hud()
 -- ring pips
 for k=1,#rings do
  pset(33-(#rings-k+1)*2,0,k<nr and 1 or k==nr and (fc\4%2==0 and 5 or 2) or 3)
 end
 -- height over ground / speed
 rectfill(0,9,0,28,0)
 rectfill(31,9,31,28,0)
 local h=flr(mid(0,(az-ground(ax,ay))/10,1)*19)
 line(0,28-h,0,28,1)
 pset(0,28-h,warn=="pull up" and fc%6<3 and 0 or 5)
 line(31,28-flr(th*19),31,28,1)
 pset(31,28-flr(mid(0,sp/.32,1)*19),5)
 -- where to go
 local tx,ty=target()
 local a=(atan2(wrap(tx-ax),wrap(ty-ay))-yw+.5)%1-.5
 local x=a>0 and 1 or 30
 if abs(a)<.2 then
  x=mid(1,flr(16+16*sin(a)/cos(a)/fov),30)
 end
 rectfill(0,31,31,31,0)
 if fc\4%2==0 then
  pset(x-1,31,3)
  pset(x,31,5)
  pset(x+1,31,3)
 end
end

-->8
-- boot + menu + results

function upboot()
 if t==1 then bp(6) end
 if t==24 then bp(7) end
 local k=t-72
 if k==14 then bp(7) end
 if k>=20 and k<38 and (k-20)%3==0 then bp(4) end
 if k==100 then bp(5) end
 if k>=128 or (t>20 and btnp()>0) then tomenu() end
end

-- one diagonal line x+y=d
function diag(d,c)
 local x0,x1=max(0,d-31),min(d,31)
 line(x0,d-x0,x1,d-x1,c)
end

function drboot()
 if t<24 then
  for i=1,t*5 do
   pset(flr(rnd(32)),flr(rnd(32)),flr(rnd(t/8+1)))
  end
 elseif t<48 then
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
  local y=2
  if k<14 then y=2-(14-k)^2/14
  elseif k<20 then y=2-flr(abs(sin((k-14)/12))*3) end
  print("\^w\^tdot",5,flr(y),5)
  local n=k>=20 and mid(1,(k-20)\3+1,6) or 0
  print(sub("flight",1,n),4,15,3)
  if k>=20 and k<60 and (n<6 or k\4%2==0) then
   rectfill(4+n*4,15,6+n*4,19,5)
  end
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

-- menu: a demo plane circles
-- the island on autopilot
function tomenu()
 sfx(-1,3)
 ax,ay,az,yw=32,18,9,.5
 gnd,sp,th,pt,rl,vz=false,.14,.5,0,0,0
 nr,crt=0,0
 go("menu")
end

function demo()
 local la=0
 for d=1,4 do
  la=max(la,ground(ax+cos(yw)*d*1.5,ay+sin(yw)*d*1.5))
 end
 local tp=mid(-.05,(la+3.5-az)*.03,.07)
 local pi=pt<tp-.004 and 1 or pt>tp+.004 and -1 or 0
 local e=fly(rl>-.06 and -1 or 0,pi,th<.55 and 1 or 0)
 if e=="crash" or gnd then
  gnd,az=false,ground(ax,ay)+3
 end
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
 ctext("landed!",1,5)
 ctext("crashes",8,3)
 cbig(tostr(ncr),14,5)
 if t>30 and t\8%2==0 then
  rectfill(1,26,30,31,0)
  print("🅾️ menu",2,27,4)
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
 mk(7,2,{{55,3,3},{60,3,2,5}})            -- thunk
 mk(8,2,{{48,0,5},{52,0,5},{55,0,5},{60,0,4,5}}) -- ring
 mk(9,5,{{36,5,5},{43,5,5},{48,5,5},{43,5,4},{48,5,5},{55,5,5,5}}) -- all rings
 local x={}
 for k=0,11 do add(x,{30-k*2,6,7-k\2,k==11 and 5 or 0}) end
 mk(10,3,x)                               -- crash
 mk(12,2,{{55,4,4},{55,4,4},{0,0,0},{55,4,4}}) -- warning
 mk(13,6,{{48,1,5},{52,1,5},{55,1,5},{60,1,5},{55,1,4},{60,1,5,5}}) -- landed
 -- engine: 2 notes, looping
 mk(16,2,{{12,2,2},{13,2,2}})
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
