pico-8 cartridge // http://www.pico-8.com
version 41
__lua__
-- dot tolk 3d
-- you are the interpreter on a
-- training ground, seen in 3d
-- on a 32x32 led dot display.
--
-- your instructor and your
-- trainee are green. when one
-- talks, stay in hearing range
-- (the words fill in), then
-- hold ❎ near the other one to
-- pass it on (bar at the bottom
-- fills).
--
-- the right distance: 1 to 3
-- steps from both of them.
-- too far: they can't hear you.
-- too near: you are in the way.
-- green on the ground = the
-- right zone for both of them.
-- other groups talk too: their
-- noise stops you hearing.
-- on the range, never stand in
-- front of a trainee who shoots
-- (red on the ground).
--
-- ⬆️⬇️ walk   ⬅️➡️ turn
-- 🅾️+⬅️➡️ sidestep
-- hold ❎ talk (pass it on)
--
-- hud: i / t top-left = your
-- distance to instructor and
-- trainee (green ok, red too
-- far, blinking too near).
-- top middle: messages left
-- today. top-right: trust.
-- lose all trust: sent home.

-- led look per brightness 0-5:
-- corner,edge,centre colours.
-- canvas 7-11 = warn dots
-- (screen 7-12, second hue),
-- canvas 12-15 = your team
-- (screen 13-15, third hue).
lc=split("011122233344455556",1)
-- 4 tints x 6 screen colours
tints=split"128,132,4,9,10,135,129,131,3,139,11,138,128,130,136,8,142,15,129,1,131,140,12,7"
-- team hues: grn,blu,wht
gr=split"3,139,11,1,140,12,5,6,7"
fov=.66
ws=16/fov -- wall px at distance 1

-- the training ground 32x32:
-- h fence  # wall  w window
-- c container  t tree
-- x target  s sandbags
-- 1-6 posts (1 = the range)
-- p you
ground="hhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhh...tt.....................tt..hh......x...x....x....x...x.....hh..............................hh..............................hh.t..........................t.hh...........ss.....ss..........hh..............................hh..............................hh..............................hh...............1..............hhcc..........................cchhcc..........................cchh......2.................3.....hh..............................hh..............................hh..............................hh...............6..............hhcc..........................cchhcc..........................cchh..............................hh.......4...............5......hh..............................hh..............................hh.t..........................t.hh..............p...............hh..............................hh.#w##w###............##w##w##.hh.########............########.hh.########...t....t...########.hh..............t...............hhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhh"

-- what they say (8 letters)
say_i=split"watch me,safety!,cover!,aim low,breathe,stay low,again,good!,mag out,go left,go right,slowly"
say_t=split"how far?,like so?,again?,ready!,now?,ok now?,where?"

function _init()
 pal()
 cls()
 mksfx()
 cartdata"dottolk3d_v1"
 best=dget(0)
 items={
  {n="play",go=newgame},
  {n="-game-",h=2},
  {n="diff",v=2,o=split"easy,norm,hard"},
  -- green zone on the ground
  {n="zone",v=2,o=split"off,on"},
  {n="turn",v=2,o=split"slow,mid,fast"},
  {n="-look-",h=2},
  {n="dots",v=1,o=split"rnd,sqr,dia"},
  {n="tint",v=1,o=split"yel,grn,red,blu"},
  -- your pair's colour
  {n="team",v=2,o=split"off,grn,blu,wht"},
  -- warnings' colour
  {n="warn",v=4,o=split"off,yel,grn,red,blu"},
  {n="glow",v=2,o=split"off,on"},
  {n="brite",v=5,o=split("1,2,3,4,5",",",false)},
  {n="sfx",v=2,o=split"off,on"},
 }
 -- settings saved: slot 0 =
 -- best, 1.. = items
 byn={}
 for i=1,#items do
  local it=items[i]
  byn[it.n],it.i,it.d,it.vt=it,i,it.v,0
  local v=dget(i)
  if v>0 and v<=#(it.o or "") then it.v=v end
 end
 dl,zb={},{}
 for i=0,1023 do dl[i]=-1 end
 fc,sel,top,sc,bry,msgt,hurtf,b0,b1=0,1,0,0,15,0,0,1,3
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
 local t0,m,a=gv"tint"*6-6,gv"warn",gv"team"
 local m0=m>1 and m*6-12 or t0
 for k=1,6 do
  pal(k,tints[t0+k],1)
  pal(k+6,tints[m0+k],1)
 end
 -- team hue: 3 shades
 for k=1,3 do pal(12+k,a>1 and gr[a*3-6+k] or tints[t0+k*2],1) end
 r0,r1,r2={},{},{}
 for l=0,17 do
  -- level = brightness*3+kind
  -- kind 0 dots, 1 warn, 2 team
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
 local br=gv"brite"
 bt={}
 for c=0,15 do
  local v,o=min(c,5),0
  if c>6 then v,o=min(c-6,5),1 end
  if c>11 then v,o=c-10,2 end
  bt[c]=v>0 and max(1,flr(v*(br+3)/8+.5))*3+o or 0
 end
 tsp=split(".011,.016,.022")[gv"turn"]
 glow=gv"glow"==2
 snd=gv"sfx"==2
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
 if st=="boot" then upboot()
 elseif st=="menu" then upmenu()
 elseif st=="play" then upplay()
 elseif t>30 and btnp(4) then
  if st=="day" then
   trust=min(5,trust+2)
   nextday()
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
 elseif st=="play" then drplay()
 elseif st=="day" then drday()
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
-- the ground + people

-- tiles: 0 open, 2 wall,
-- 3 window, 4 fence,
-- 5 container, 6 tree (solid,
-- not a wall)
tt={h=4,["#"]=2,w=3,c=5,t=6}

function loadmap()
 tm,props,post={},{},{}
 for i=0,1023 do
  local ch=sub(ground,i+1,i+1)
  local x,y=i%32+.5,i\32+.5
  tm[i]=tt[ch] or 0
  if ch=="t" or ch=="x" or ch=="s" then add(props,{x=x,y=y,k=ch}) end
  if ch=="p" then sx0,sy0=x,y end
  if ch>="1" and ch<="6" then post[tonum(ch)]={x,y} end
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

-- r: "i" instructor, "t" trainee
-- m: yours (team colours)
function person(x,y,r,m)
 return add(ppl,{x=x,y=y,tx=x,ty=y,r=r,m=m,k="p",talk=0,wk=0,fl=0,nod=0,fa=0})
end

-- another group: instructor +
-- trainee near post k
function addgrp(k)
 local s=post[k%6+1]
 add(grp,{i=person(s[1]-1,s[2]+.5,"i"),t=person(s[1]+.5,s[2]+1.5,"t"),w=rnd(200)})
end

function pmove(p,vx,vy)
 if free(p.x+vx,p.y,.25) then p.x+=vx end
 if free(p.x,p.y+vy,.25) then p.y+=vy end
 p.wk=(p.wk+.08)%2
end

-- everybody walks, others pick
-- new posts and chat
function upppl()
 for g in all(grp) do
  g.w-=1
  if g.w<=0 then
   -- any post but your pair's
   local n
   repeat n=flr(rnd(6))+1 until n~=pn
   local s=post[n]
   g.i.tx,g.i.ty=s[1]+rnd(3)-1.5,s[2]+rnd(3)-1.5
   g.t.tx,g.t.ty=g.i.tx+rnd(2)-1,g.i.ty+1.2
   g.w=240+rnd(360)
  end
  if rnd()<.005 then
   local p=rnd()<.7 and g.i or g.t
   p.talk=max(p.talk,50+rnd(70))
  end
 end
 for p in all(ppl) do
  if p~=spk or stg~=1 then p.talk=max(0,p.talk-1) end
  p.fl=max(0,p.fl-1)
  p.nod=max(0,p.nod-1)
  local dx,dy=p.tx-p.x,p.ty-p.y
  local l=sqrt(dx*dx+dy*dy)
  p.mv=l>.15
  if p.mv then
   local v=min(p.m and psp or .03,l)/l
   pmove(p,dx*v,dy*v)
  end
 end
 -- keep a little apart, and
 -- step round you
 for p in all(ppl) do
  local dx,dy=p.x-px,p.y-py
  local d=dx*dx+dy*dy
  if d<.36 and d>.0001 then
   local s=.03/sqrt(d)
   pmove(p,dx*s,dy*s)
  end
 end
 for i=1,#ppl do
  for j=i+1,#ppl do
   local a,b=ppl[i],ppl[j]
   local dx,dy=b.x-a.x,b.y-a.y
   local d=dx*dx+dy*dy
   if d<.3 and d>.0001 then
    local s=.02/sqrt(d)
    pmove(a,-dx*s,-dy*s)
    pmove(b,dx*s,dy*s)
   end
  end
 end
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
 -- sky: sun, clouds, hills
 local a=(.35-ca+.5)%1-.5
 if abs(a)<.12 then circfill(16+16*sin(a)/cos(a)/fov,hz-W*.45,2,5) end
 for k=0,5 do
  local a=(k*.17+t/9000-ca+.5)%1-.5
  if abs(a)<.15 then
   local x,y=16+16*sin(a)/cos(a)/fov,hz-W*(.25+k%3*.08)
   line(x-3,y,x+2+k%2,y,1)
   line(x-1,y-1,x+1,y-1,1)
  end
 end
 for c=0,31 do
  local a=ca+(15.5-c)*.0058
  line(c,hz-2-sin(a*3)*1.2,c,hz-1,1)
 end
 -- ground: grass tufts, the
 -- right zone for your pair
 -- (team colour), line of fire
 -- (warn colour)
 local zn,l0,l1,fi=I and gv"zone"==2,b0*b0,b1*b1,cs=="fire"
 for r=hz,yb do
  local p=r+.5-hz
  local d=W/(2*p)
  if d<14 then
   local fx,fy=cx+d*(dx-qx),cy+d*(dy-qy)
   local ux,uy=d*qx/16,d*qy/16
   for c=0,31 do
    local k=0
    if zn and d<10 and (c+r)%2==0 then
     local u,v=fx-I.x,fy-I.y
     local e=u*u+v*v
     u,v=fx-T.x,fy-T.y
     local f=u*u+v*v
     -- light dots where both are
     -- in the right distance
     if fi and incone(fx,fy) then
      k=8
     elseif r%2==0 and e>l0 and e<l1 and f>l0 and f<l1 then
      k=13
     end
    end
    if k==0 and ((fx*3)\1*7+(fy*3)\1*13)%7==0 then k=d<4 and 2 or 1 end
    if k>0 then pset(c,r,k) end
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
  wallcol(c,hz-W/d/2,hz+W/d/2,k,u,mid(1,flr(5.4-d*.4)-side,5))
 end
 -- sprites, far to near
 local vis={}
 for l in all({props,ppl}) do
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
function wallcol(c,t0,t1,k,u,l)
 local h=t1-t0
 if h<6 then
  line(c,t0,c,t1,k==4 and max(1,l-2) or l)
 elseif k==4 then
  -- fence: posts + wires
  if (u*2)%1<.15 then line(c,t0,c,t1,max(1,l-1)) end
  pset(c,t0+h*.2,max(1,l-2))
  pset(c,t0+h*.55,max(1,l-2))
 elseif k==5 then
  -- container: ribbed steel
  line(c,t0,c,t1,(u*6)\1%2==0 and l or max(1,l-1))
  pset(c,t0,l)
  pset(c,t1,l)
 else
  -- barracks: planks, windows
  for i=0,2 do
   local a=t0+h*i/3
   line(c,a,c,a+h/3,(u+i%2*.5)%1<.1 and max(1,l-2) or l)
   pset(c,a,max(1,l-2))
  end
  if k==3 and u>.2 and u<.8 then line(c,t0+h*.28,c,t0+h*.62,(u<.25 or u>.75) and 2 or 0) end
 end
end

-- trees, targets, sandbags,
-- people. s = px per unit,
-- g = floor y
sw={t=.45,x=.2,s=.45,p=.3}
function drsprite(o,s,g)
 local k=o.k
 local w=sw[k]
 local x0,x1=max(0,flr(o.sx-w*s)),min(31,flr(o.sx+w*s))
 o.s=s
 for x=x0,x1 do
  if o.tz<zb[x] then
   o.vis=true
   local u=(x+.5-o.sx)/s
   local a=abs(u)
   if k=="t" then
    if a<.06 then line(x,g-.8*s,x,g,1) end
    local f=sqrt(max(0,.2-u*u))*s
    line(x,g-1.15*s-f,x,g-1.15*s+f,2)
    pset(x,g-1.15*s+((x*7)%5-2)/5*f,3)
   elseif k=="x" then
    -- a target on a post
    if a<.04 then line(x,g-.45*s,x,g,1) end
    local f=sqrt(max(0,.035-u*u))*s
    if f>0 then line(x,g-.65*s-f,x,g-.65*s+f,a<.06 and 4 or 2) end
   elseif k=="s" then
    -- sandbags
    line(x,g-(.24-a*.4)*s,x,g,2)
   else
    -- a person on a dark shape;
    -- yours in team colours
    local m=o.m and 10 or 0
    line(x,g-.95*s,x,g,0)
    if a<.08 then line(x,g-.88*s,x,g-.74*s,4+m) end
    if o.r=="i" then
     -- cap with a peak
     if a<.13 then pset(x,g-.92*s,3+m) end
     -- talks with his hands
     if o.talk>0 and u>.12 and u<.26 then pset(x,g-(.62+sin(t/8)*.12)*s,4+m) end
    elseif a<.1 then
     -- helmet
     line(x,g-.97*s,x,g-.86*s,3+m)
    end
    if a<.16 then line(x,g-.72*s,x,g-.38*s,3+m) end
    if a>.03 and a<.13 then
     line(x,g-.38*s,x,g-((u<0)==(o.wk<1) and o.mv and .07 or 0)*s,2+m)
    end
    -- trainee's rifle
    if o.r=="t" and a<.24 then pset(x,g-(.55+u*.6)*s,2+m) end
   end
  end
 end
 if o.vis and k=="p" then
  -- talking: dots over the head
  if o.talk>0 or o.nod>0 then
   for j=-1,1 do
    pset(o.sx+j*max(1,.12*s),g-1.08*s-(j==fc\4%3-1 and 1 or 0),o.m and 15 or 3)
   end
  end
  if o.fl>0 then circfill(o.sx+.24*s,g-.72*s,max(1,.06*s),5) end
 end
end

-->8
-- the game

function newgame()
 day,score,trust=0,0,5
 nextday()
end

function nextday()
 day+=1
 loadmap()
 ppl,grp,pq,pn,spk={},{},{}
 local dv=gv"diff"
 -- your pair, then the others
 I=person(sx0-1,sy0-2,"i",1)
 T=person(sx0+1,sy0-2,"t",1)
 for k=1,min(day+dv,7) do addgrp(k) end
 px,py,pa,md=sx0,sy0,.25,"play"
 -- the right distance shrinks,
 -- they walk faster, less time
 b0,b1=1,max(2.4,3.4-day*.15-dv*.1)
 psp=min(.05,.022+day*.004+dv*.003)
 tlim=max(150,330-day*20-dv*20)
 rel,goal,gp,pf,ft,ct,lf,dd,wph,bob=0,4+day,0,0,0,0,0,0,0,0
 msg("day "..day)
 nextstep()
 go("play")
end

-- the next step of your pair's
-- lesson at a post
function nextstep()
 if rel>=goal then
  go"day"
  bp(16)
  return
 end
 if #pq==0 then
  local n
  repeat n=flr(rnd(6))+1 until n~=pn
  pn=n
  pq=split("go,say,task,"..(n==1 and "fire" or "say")..",say,ask,back")
 end
 cs,stt,stg=deli(pq,1),0
 local s=post[pn]
 if cs=="go" then
  I.tx,I.ty,T.tx,T.ty=s[1],s[2],s[1]+.9,s[2]+.9
 elseif cs=="task" then
  if pn==1 then
   -- to the firing line,
   -- facing the targets
   T.tx,T.ty,T.fa=I.x,I.y-3.5,.25
  else
   -- 3 to 4.5 steps away
   for k=1,30 do
    local a,r=rnd(),3+rnd(1.5)
    local x,y=I.x+cos(a)*r,I.y+sin(a)*r
    if x>3 and x<29 and y>4 and y<26 and free(x,y,.4) then
     T.tx,T.ty=x,y
     break
    end
   end
  end
 elseif cs=="back" then
  T.tx,T.ty=I.x+.9,I.y+.9
 elseif cs=="say" then
  talkto(I,T)
 elseif cs=="ask" then
  talkto(T,I)
 end
end

function talkto(s,l)
 spk,lis,stg,hd,rl,tl,rp=s,l,1,0,0,tlim
 s.talk=90
 words=rnd(s==I and say_i or say_t)
end

function dist(p)
 local u,v=p.x-px,p.y-py
 return sqrt(u*u+v*v)
end

-- in the right distance?
function inb(p)
 local d=dist(p)
 return d>=b0 and d<=b1
end

-- in front of the trainee who
-- is shooting?
function incone(x,y)
 local ox,oy=x-T.x,y-T.y
 local c,s=cos(T.fa),sin(T.fa)
 local f=ox*c+oy*s
 return f>0 and abs(ox*s-oy*c)<f*.4+.3
end

-- another group talking near?
function noise()
 for p in all(ppl) do
  if not p.m and p.talk>0 and dist(p)<2.5 then return true end
 end
end

function lose(s)
 trust-=1
 msg(s)
 hurtf=10
 bp(15)
end

-- free of walls, and not
-- walking into someone
function open(x,y)
 if not free(x,y,.22) then return end
 for p in all(ppl) do
  local u,v,w,z=p.x-x,p.y-y,p.x-px,p.y-py
  if u*u+v*v<.16 and u*u+v*v<w*w+z*z then return end
 end
 return true
end

function upplay()
 msgt=max(0,msgt-1)
 hurtf=max(0,hurtf-1)
 if trust<=0 then
  -- sent home
  dd+=1
  if dd==1 then bp(17) end
  if dd>50 then
   newhi=score>best
   if newhi then
    best=score
    dset(0,best)
   end
   go"done"
  end
  return
 end
 -- walk / turn / sidestep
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
 if open(px+vx,py) then px+=vx end
 if open(px,py+vy) then py+=vy end
 moving=mv~=0 or sf~=0
 if moving then
  wph=(wph+.05)%1
  if wph<.05 or abs(wph-.5)<.025 then bp(8) end
 end
 bob=moving and flr(sin(wph*2)*1.2+.5) or 0
 upppl()
 -- the lesson goes on
 stt+=1
 local done
 if cs=="say" or cs=="ask" then
  done=speech()
 elseif cs=="fire" then
  if stt%24==0 then
   T.fl=4
   bp(14)
  end
  done=stt>150
 else
  done=abs(I.tx-I.x)+abs(I.ty-I.y)+abs(T.tx-T.x)+abs(T.ty-T.y)<.6 or stt>360
 end
 if done then nextstep() end
 rules()
end

-- hear it, then pass it on
function speech()
 if stg==1 then
  spk.talk-=1
  if spk.talk%6==0 then bp(spk==I and 9 or 10) end
  if dist(spk)<b1+.3 then
   -- noise: you hear half
   if noise() then
    hd+=.5
    if msgt==0 then msg"noise!" end
   else
    hd+=1
   end
  end
  if spk.talk<=0 then
   if hd>=50 then
    stg=2
    msg("❎ tell")
   else
    -- heard too little: they
    -- say it again; twice costs
    if rp then lose"missed!" else msg"pardon?" end
    spk.talk,hd,rp=90,0,1
   end
  end
 else
  tl-=1
  if btn(5) then
   if inb(lis) then
    rl+=1
    if rl%6==1 then bp(11) end
   elseif msgt==0 then
    msg(dist(lis)>b1 and "too far!" or "too near")
   end
  end
  if rl>=40 then
   rel+=1
   score+=10
   lis.nod=40
   msg"got it!"
   bp(12)
   return true
  end
  if tl<=0 then
   lose"too slow"
   bp(13)
   return true
  end
 end
end

-- the right distance, always
function rules()
 pf+=1
 local di,dj=dist(I),dist(T)
 -- (too near your pair only
 -- counts once they stand)
 local far,cl=di>b1 or dj>b1,di<b0 and not I.mv or dj<b0 and not T.mv
 for p in all(ppl) do
  if not p.m and dist(p)<.55 then cl=true end
 end
 if not far and not cl then
  gp+=1
  if gp%30==0 then score+=1 end
 end
 ft=far and ft+1 or 0
 if ft>(cs=="go" and 210 or 120) then
  lose"keep up!"
  ft=0
 end
 ct=cl and ct+1 or min(ct+1,0)
 if ct>45 then
  lose"too near"
  ct=-45
 end
 if cs=="fire" and incone(px,py) then
  lf+=1
  if lf>6 then
   lose"danger!"
   lf=-60
  end
 else
  lf=min(lf+1,0)
 end
end

-- (ox,oy) from you meets the
-- screen edge here; v = side
function edge(ox,oy)
 local dx,dy=cos(pa),sin(pa)
 local r,f=dx*oy-dy*ox,dx*ox+dy*oy
 local s=15.5/max(abs(r),abs(f))
 return 15.5+r*s,15.5-f*s,abs(r)>abs(f)
end

-- distance colour for i / t:
-- green ok, red far, blink near
function dc(p)
 local d=dist(p)
 return d>b1 and (fc\4%2==0 and 11 or 9) or d<b0 and fc\2%2*11 or 15
end

function drplay()
 view(0,32,px,py,pa,trust<=0 and min(dd\3,12) or bob,1)
 -- your pair, off screen:
 -- marks on the edge
 for p in all{I,T} do
  if not p.vis then
   local x,y,v=edge(p.x-px,p.y-py)
   local c=p.talk>0 and fc%4<2 and 15 or 13
   if v then line(x,y-1,x,y+1,c) else line(x-1,y,x+1,y,c) end
  end
 end
 -- warning frame
 if hurtf>0 or lf>0 then rect(0,0,31,31,fc%4<2 and 11 or 9) end
 -- i / t, messages left, trust
 rectfill(0,0,8,6,0)
 print("i",1,1,dc(I))
 print("t",5,1,dc(T))
 local s=tostr(goal-rel)
 rectfill(14,0,16+#s*4,6,0)
 print(s,16,1,3)
 rectfill(21,0,31,1,0)
 for i=1,5 do pset(20+i*2,0,i<=trust and 5 or 1) end
 -- the words: heard so far,
 -- then passed on
 if stg then
  rectfill(0,24,31,31,0)
  if stg==1 then
   print(sub(words,1,flr(#words*min(1,hd/50))),0,25,spk==I and 14 or 13)
   line(0,31,31*min(1,hd/50),31,15)
  else
   print(words,0,25,fc\8%2==0 and 15 or 14)
   line(0,30,31*tl/tlim,30,tl<60 and 11 or 2)
   line(0,31,31*rl/40,31,15)
  end
 end
 if msgt>0 and (msgt>12 or msgt%4<2) then ctext(msgs,9,5,sub(msgs,1,1)=="❎" and 4) end
end

-->8
-- day end, sent home

function drday()
 zoom(.4,3)
 ctext("day "..day,1,5)
 cbig(tostr(score),9,5)
 -- time in the right spot
 ctext("ok "..flr(gp*100/max(1,pf)).."%",21,15)
 if t>30 and t\8%2==0 then
  rectfill(1,26,30,31,0)
  print("🅾️ next",2,27,4)
 end
end

function drdone()
 zoom(.4,3)
 if t\6%2==0 then ctext("no trust",1,11) end
 ctext("day "..day,8,3)
 cbig(tostr(score),14,5)
 if t>30 and t\16%2==0 then
  rectfill(1,26,30,31,0)
  print("🅾️ menu",2,27,4)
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
  print(sub("tolk 3d",1,max(0,k\3-4)),2,15,3)
  rectfill(2,24,29,25,1)
  rectfill(2,24,2+mid(0,k-30,27),25,5)
 end
end

-- menu: the ground, groups at
-- work
function tomenu()
 loadmap()
 I,cs,stg,spk,ppl,grp=nil
 ppl,grp={},{}
 for k=1,4 do addgrp(k) end
 px,py,pa,md=16.5,24.5,.25,"demo"
 go"menu"
end

function upmenu()
 pa=(pa+.0015)%1
 upppl()
 local d=(btnp(3) and 1 or 0)-(btnp(2) and 1 or 0)
 if d~=0 then
  repeat sel=(sel-1+d)%#items+1 until not items[sel].h
  bp(0)
 end
 if sel<=top then top=sel-1 end
 if sel>top+3 then top=sel-3 end
 sc=ease(sc,top*6)
 bry=ease(bry,15+(sel-1)*6)
 local it=items[sel]
 d=(btnp(0) and -1 or 0)+(btnp(1) and 1 or 0)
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

-->8
-- sounds, packed in a string:
-- "slot,speed,note,note,../.."
-- each note is the raw 16-bit
-- pico-8 note word in hex
function mksfx()
 for s in all(split("0,2,0730,0535/1,2,0869,0870,5675/2,3,0b64,0b68,0b6b,0b70,5770/3,3,08f0,06eb,56e4/4,1,053e,0339/5,5,0a24,0a2b,0a30,0a37,083c,563c/6,4,168a,168d,1690,1693,1696,1699,169c,169f,16a2,16a5,16a8,16ab,14ae,14b1,14b4,54b7/7,2,06f7,54fc/8,1,558a/9,2,075f,0762,075d,0761,575e/10,2,0728,072b,0726,072c,5729/11,2,0664,0667,0663,5665/12,3,0af0,0af7,5afc/13,2,1a98,5a93/14,1,0dbc,0bb2,57a8/15,2,1a9e,1a98,5892/16,5,0b64,0b6b,0b70,0b6b,0b70,5b77/17,8,0aa4,0aa1,0a9d,5a98","/")) do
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
