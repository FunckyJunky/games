pico-8 cartridge // http://www.pico-8.com
version 41
__lua__
-- dot maze 3d
-- a first-person maze on a
-- 32x32 led dot display
--
-- ⬅️➡️ turn    ⬆️⬇️ walk
-- 🅾️+⬅️➡️ strafe
-- hold ❎ map
--
-- grab every orb (+5s) and
-- the exit opens. from level 2
-- a ghost hunts you (-10s).
-- the clock never stops.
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

-- headings 0-3: right up left down
hx={[0]=1,0,-1,0}
hy={[0]=0,-1,0,1}

fov=.66
ws=16/fov -- wall px at distance 1

function _init()
 pal()
 cls()
 mksfx()
 cartdata("dotmaze3d_v1")
 best=dget(0)
 items={
  {n="play",go=newgame},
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
 dl,zb={},{}
 for i=0,1023 do dl[i]=0 end
 fc,sel,top,sc,bry=0,1,0,0,15
 wl,k0,k1,k2,k3=31,0,0,31,31
 gcd,hitf,pkf,msgt=0,0,0,0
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
end

-- 4 pixels as one poke2 value
function rw(a,b,c) return a+b*16+c*256 end

-- clip that respects the wipe
-- edge; remembers its rect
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

function msg(s) msgs,msgt=s,50 end

-->8
-- loop + led renderer

function _update()
 fc=(fc+1)%30000
 t+=1
 if wp<32 then wp+=3 end
 if st=="boot" then upboot()
 elseif st=="menu" then upmenu()
 elseif st=="play" then upplay()
 elseif st=="clear" then upclear()
 else upover() end
end

function _draw()
 -- draw scene into sprite sheet
 poke(0x5f55,0x00)
 wl=min(wp,31)
 clp(0,0,31,31)
 rectfill(0,0,31,31,0)
 if st=="boot" then drboot()
 elseif st=="menu" then drmenu()
 elseif st=="play" then drplay()
 elseif st=="clear" then drclear()
 else drover() end
 clip()
 if wp<32 then line(wp,0,wp,31,5) end
 -- back to screen, show leds
 poke(0x5f55,0x60)
 render()
end

-- canvas (sprite sheet 32x32)
-- -> one led dot per pixel
function render()
 local r0,r1,r2,dl,g,m=r0,r1,r2,dl,glow,bt
 for y=0,31 do
  local src,a,i=y*64,0x6000+y*256,y*32
  for xb=0,15 do
   local b=@(src+xb)
   local l=m[b&15]
   if g then
    local e=dl[i]-1
    if e>l then l=e end
   end
   dl[i]=l
   poke2(a,r0[l])
   poke2(a+64,r1[l])
   poke2(a+128,r2[l])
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
  memset(0x6000+y*256+192,0,64)
 end
end

-->8
-- maze + raycaster

-- perfect maze of r*r rooms
-- (backtracker) plus a few
-- extra holes for loops.
-- mp: 1 wall, 2 striped wall,
-- 0 floor. mw = map width
function mkmaze(r)
 local n=2*r+1
 mp,mw={},n
 for i=0,n*n-1 do mp[i]=1 end
 local seen={[0]=true}
 local stk={{0,0}}
 mp[n+1]=0
 while #stk>0 do
  local cur=stk[#stk]
  local cx,cy=cur[1],cur[2]
  local op={}
  for h=0,3 do
   local x,y=cx+hx[h],cy+hy[h]
   if x>=0 and y>=0 and x<r and y<r and not seen[y*r+x] then
    add(op,h)
   end
  end
  if #op>0 then
   local h=rnd(op)
   local x,y=cx+hx[h],cy+hy[h]
   seen[y*r+x]=true
   mp[(2*cy+1+hy[h])*n+2*cx+1+hx[h]]=0
   mp[(2*y+1)*n+2*x+1]=0
   add(stk,{x,y})
  else
   stk[#stk]=nil
  end
 end
 for k=1,r*r\4 do
  local x,y=1+flr(rnd(n-2)),1+flr(rnd(n-2))
  if (x+y)%2==1 then mp[y*n+x]=0 end
 end
 for i=0,n*n-1 do
  if mp[i]==1 and rnd()<.12 then mp[i]=2 end
 end
 nb={1,-1,n,-n}
end

-- steps from tile (x,y) to
-- every floor tile
function bfs(x,y)
 local ds,q,h={},{y*mw+x},1
 ds[q[1]]=0
 while h<=#q do
  local i=q[h]
  h+=1
  for k=1,4 do
   local j=i+nb[k]
   if mp[j]==0 and not ds[j] then
    ds[j]=ds[i]+1
    add(q,j)
   end
  end
 end
 return ds
end

-- room tiles except the start
function rooms()
 local rs={}
 for y=1,mw-2,2 do
  for x=1,mw-2,2 do
   if x+y>2 then add(rs,{x,y}) end
  end
 end
 return rs
end

function mkobj(k,rm)
 return {k=k,x=rm[1]+.5,y=rm[2]+.5,on=true}
end

-- draw the 3d view into rows
-- y0..y0+h-1 from camera
-- (cx,cy) facing angle ca
function view(y0,h,cx,cy,ca,bb)
 local m,n=mp,mw
 local dx,dy=cos(ca),sin(ca)
 local px,py=-dy*fov,dx*fov
 local hz=y0+h\2+bb
 -- floor + ceiling checker
 for r=y0,y0+h-1 do
  local p=r+.5-hz
  local d=ws/(2*abs(p))
  local hi,lo=0,0
  if p>0 then
   if d<5 then hi=1 end
  elseif d<1.6 then hi=1 end
  if hi>0 then
   local fx,fy=cx+d*(dx-px),cy+d*(dy-py)
   local sx,sy=d*px/16,d*py/16
   for c=0,31 do
    if (flr(fx*2)+flr(fy*2))%2==0 then pset(c,r,hi)
    elseif lo>0 then pset(c,r,lo) end
    fx+=sx
    fy+=sy
   end
  end
 end
 -- walls: one ray per column
 for c=0,31 do
  local cam=(c+.5)/16-1
  local rx,ry=dx+px*cam,dy+py*cam
  local mx,my=flr(cx),flr(cy)
  local ddx=abs(rx)<.001 and 999 or abs(1/rx)
  local ddy=abs(ry)<.001 and 999 or abs(1/ry)
  local sx,sy,tx,ty
  if rx<0 then sx,tx=-1,(cx-mx)*ddx else sx,tx=1,(mx+1-cx)*ddx end
  if ry<0 then sy,ty=-1,(cy-my)*ddy else sy,ty=1,(my+1-cy)*ddy end
  local side,w=0,0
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
   w=m[my*n+mx]
  until w>0
  local d=max(.05,side==0 and tx-ddx or ty-ddy)
  zb[c]=d
  -- where on the block we hit
  local u=side==0 and cy+d*ry or cx+d*rx
  u-=flr(u)
  -- outlined blocks: edges and
  -- seams bright, fill dimmer;
  -- near = bright, far = dim
  local l=mid(2,flr(6.2-d),5)
  local f=max(1,l-2-side)
  local lh=ws/d/2
  local t,b=flr(hz-lh+.5),flr(hz+lh-.5)
  line(c,t,c,b,(u<.08 or u>.92) and l or f)
  if w==2 and lh>2 then
   -- lit stripe (landmark)
   pset(c,hz,l)
  end
  pset(c,t,l)
  pset(c,b,l)
 end
 -- objects, far to near
 local vis={}
 for o in all(objs) do
  if o.on then
   local ox,oy=o.x-cx,o.y-cy
   local tz=dx*ox+dy*oy
   if tz>.15 then
    o.tz=tz
    o.sx=16+16*(dx*oy-dy*ox)/fov/tz
    local i=#vis+1
    while i>1 and vis[i-1].tz<tz do i-=1 end
    add(vis,o,i)
   end
  end
 end
 for o in all(vis) do
  local tz,sx=o.tz,o.sx
  local s=ws/tz
  local gy=hz+s/2
  if o.k=="orb" then
   -- glowing ball, bobbing
   local r=s*.21
   local cy=gy-s*.45+sin(fc/40+o.x)*s*.06
   if r<.7 then
    local c=flr(sx)
    if c>=0 and c<32 and tz<zb[c] then pset(c,cy,4) end
   else
    for c=max(0,flr(sx-r)),min(31,flr(sx+r)) do
     if tz<zb[c] then
      local q=c+.5-sx
      local hh=sqrt(max(0,r*r-q*q))
      line(c,cy-hh,c,cy+hh,abs(q)<r*.45 and 5 or 3)
     end
    end
   end
  elseif o.k=="exit" then
   -- door frame; shimmers open
   local hw,tp=s*.36,flr(gy-s*.95)
   local x0,x1=flr(sx-hw),flr(sx+hw)
   for c=max(0,x0),min(31,x1) do
    if tz<zb[c] then
     if c==x0 or c==x1 then
      line(c,tp,c,gy,o.open and 5 or 3)
     elseif o.open then
      for y=max(tp,y0),min(gy,y0+h-1) do
       pset(c,y,(y+fc\2)%3==0 and 5 or 2)
      end
     else
      pset(c,tp,3)
     end
    end
   end
  else
   -- ghost: round top, wavy hem
   local r=s*.3
   local cy=gy-s*.5+sin(fc/30)*s*.04
   local lv=gcd>0 and fc%4<2 and 1 or 4
   for c=max(0,flr(sx-r)),min(31,flr(sx+r)) do
    if tz<zb[c] then
     local q=c+.5-sx
     local hh=sqrt(max(0,r*r-q*q))
     line(c,cy-hh,c,cy+r*.9-(c+fc\4)%2*r*.25,lv)
     if r>1.5 and abs(abs(q)-r*.4)<.5 then
      pset(c,cy-r*.15,0)
     end
    end
   end
  end
 end
end

-->8
-- boot + menu

function upboot()
 if t==1 then bp(6) end
 if t==24 then bp(7) end
 local k=t-72
 if k==14 then bp(7) end
 if k>=20 and k<41 and (k-20)%3==0 then bp(4) end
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
  local n=k>=20 and mid(1,(k-20)\3+1,7) or 0
  print(sub("maze 3d",1,n),2,15,3)
  if k>=20 and k<60 and (n<7 or k\4%2==0) then
   rectfill(2+n*4,15,4+n*4,19,5)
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

function tomenu()
 botinit()
 go("menu")
end

-- demo maze for the menu, with
-- a bot walking it (left-hand
-- rule) so you see the 3d
function botinit()
 mkmaze(6)
 objs={}
 local rs=rooms()
 for i=1,5 do
  local rm=rnd(rs)
  del(rs,rm)
  add(objs,mkobj(i==1 and "exit" or "orb",rm))
 end
 objs[1].open=true
 gh=nil
 dmx,dmy,dma,dmh,dtx,dty=1.5,1.5,0,0,1,1
end

function botup()
 if abs(dmx-dtx-.5)<.01 and abs(dmy-dty-.5)<.01 then
  for k in all({1,0,-1,2}) do
   local h=(dmh+k)%4
   local x,y=dtx+hx[h],dty+hy[h]
   if mp[y*mw+x]==0 then
    dmh,dtx,dty=h,x,y
    break
   end
  end
 end
 local d=(dmh/4-dma+.5)%1-.5
 if abs(d)>.005 then
  dma+=mid(-.012,d,.012)
 else
  dma=dmh/4
  local vx,vy=dtx+.5-dmx,dty+.5-dmy
  local l=sqrt(vx*vx+vy*vy)
  if l<.04 then
   dmx,dmy=dtx+.5,dty+.5
  else
   dmx+=vx/l*.04
   dmy+=vy/l*.04
  end
 end
end

function upmenu()
 botup()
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
 -- live 3d preview on top
 clp(0,0,31,12)
 view(0,13,dmx,dmy,dma,0)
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
 -- same list in colour 0,
 -- clipped to the bar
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
-- game

function newgame()
 lvl,score=0,0
 nextlvl()
end

function nextlvl()
 lvl+=1
 local r=min(3+lvl,15)
 mkmaze(r)
 local ds=bfs(1,1)
 local rs=rooms()
 -- exit in the farthest room
 local far=rs[1]
 for q in all(rs) do
  if ds[q[2]*mw+q[1]]>ds[far[2]*mw+far[1]] then far=q end
 end
 del(rs,far)
 objs={}
 ex=mkobj("exit",far)
 add(objs,ex)
 left=min(2+lvl,9)
 for i=1,left do
  local rm=rnd(rs)
  del(rs,rm)
  add(objs,mkobj("orb",rm))
 end
 gh=nil
 if lvl>=2 then
  -- ghost starts far away
  local rm=rs[1]
  for q in all(rs) do
   if ds[q[2]*mw+q[1]]>ds[rm[2]*mw+rm[1]] then rm=q end
  end
  gh=mkobj("ghost",rm)
  gh.tx,gh.ty=rm[1],rm[2]
  gh.v=min(.025+lvl*.006,.07)
  add(objs,gh)
 end
 ux,uy=1.5,1.5
 ua=mp[mw+2]==0 and 0 or .75
 tl=flr(20+r*r*1.2)*30
 tmax=tl
 gcd,hitf,pkf,wph,bob,hbt,lpt=0,0,0,0,0,30,-1
 msg("level "..lvl)
 go("play")
end

-- room for a body of radius .22?
function free(x,y)
 local r,m,n=.22,mp,mw
 return m[flr(y-r)*n+flr(x-r)]==0 and m[flr(y-r)*n+flr(x+r)]==0
  and m[flr(y+r)*n+flr(x-r)]==0 and m[flr(y+r)*n+flr(x+r)]==0
end

function upplay()
 msgt=max(0,msgt-1)
 hitf=max(0,hitf-1)
 pkf=max(0,pkf-1)
 gcd=max(0,gcd-1)
 mapv=btn(5)
 -- turn / walk / strafe
 local mv,sf=0,0
 if btn(2) then mv=.09 end
 if btn(3) then mv=-.06 end
 if btn(4) then
  if btn(0) then sf=-.07 end
  if btn(1) then sf=.07 end
 else
  if btn(0) then ua+=.016 end
  if btn(1) then ua-=.016 end
 end
 ua=ua%1
 local dx,dy=cos(ua),sin(ua)
 local vx,vy=dx*mv-dy*sf,dy*mv+dx*sf
 if free(ux+vx,uy) then ux+=vx end
 if free(ux,uy+vy) then uy+=vy end
 -- head bob while walking
 if mv~=0 or sf~=0 then
  wph=(wph+.05)%1
  bob=flr(sin(wph)*1.4+.5)
 else
  bob=0
 end
 -- distance map from you
 local p=flr(uy)*mw+flr(ux)
 if p~=lpt then
  pdist=bfs(flr(ux),flr(uy))
  lpt=p
 end
 -- pick up orbs / use exit
 for o in all(objs) do
  if o.on and o.k~="ghost" and abs(o.x-ux)+abs(o.y-uy)<.6 then
   if o.k=="orb" then
    o.on=false
    left-=1
    score+=10
    tl+=150
    pkf=4
    bp(8)
    if left==0 then
     ex.open=true
     msg("go exit!")
     bp(9)
    else
     msg(left.." left")
    end
   elseif ex.open then
    bonus=tl\30+lvl*20
    bp(13)
    go("clear")
    return
   elseif msgt==0 then
    msg("locked")
   end
  end
 end
 if gh then upghost() end
 -- the clock
 tl-=1
 if tl<300 and tl%30==0 then bp(15) end
 if tl<=0 then
  newhi=score>best
  if newhi then
   best=score
   dset(0,best)
  end
  bp(14)
  go("over")
 end
end

-- ghost walks tile to tile,
-- mostly toward you
function upghost()
 local g=gh
 local cx,cy=g.tx+.5,g.ty+.5
 local vx,vy=cx-g.x,cy-g.y
 local l=sqrt(vx*vx+vy*vy)
 if l<=g.v then
  g.x,g.y=cx,cy
  local bh,bd
  for h=0,3 do
   local d=pdist[(g.ty+hy[h])*mw+g.tx+hx[h]]
   if d then
    d=d+(rnd()<.25 and rnd(4) or 0)
    if not bd or d<bd then bh,bd=h,d end
   end
  end
  if bh then
   g.tx=g.tx+hx[bh]
   g.ty=g.ty+hy[bh]
  end
 else
  g.x+=vx/l*g.v
  g.y+=vy/l*g.v
 end
 -- caught you
 if gcd==0 and abs(g.x-ux)+abs(g.y-uy)<.6 then
  tl=tl-300
  hitf,gcd=5,60
  msg("-10s")
  bp(10)
  local bi,bd=nil,-1
  for i,d in pairs(pdist) do
   if d>bd then bi,bd=i,d end
  end
  g.tx,g.ty=bi%mw,bi\mw
  g.x,g.y=g.tx+.5,g.ty+.5
 end
 -- heartbeat when it is close
 local d=pdist[flr(g.y)*mw+flr(g.x)] or 99
 hbt-=1
 if d<7 and hbt<=0 then
  bp(12)
  hbt=10+d*6
 end
end

function drplay()
 if mapv then drmap()
 else view(0,32,ux,uy,ua,bob) end
 if hitf>0 then rectfill(0,0,31,31,hitf) end
 if pkf>0 then rect(0,0,31,31,pkf+1) end
 drhud()
 if msgt>0 and (msgt>15 or msgt%4<2) then
  ctext(msgs,3,5)
 end
end

function drhud()
 -- top row: time bar + orb pips
 rectfill(0,0,31,0,0)
 local w=flr((31-left*2)*mid(0,tl/tmax,1)+.5)
 local c=tl<300 and (fc\4%2==0 and 5 or 1) or 3
 if w>0 then line(0,0,w-1,0,c) end
 for i=1,left do pset(32-i*2,0,5) end
 -- bottom row: exit compass
 if ex.open and not mapv then
  local a=(atan2(ex.x-ux,ex.y-uy)-ua+.5)%1-.5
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
end

-- top-down map (hold ❎)
function drmap()
 local n=mw
 local z=max(1,31\n)
 local o=(32-n*z)\2
 for y=0,n-1 do
  for x=0,n-1 do
   local w=mp[y*n+x]
   if w>0 then
    rectfill(o+x*z,o+y*z,o+x*z+z-1,o+y*z+z-1,w==2 and 2 or 1)
   end
  end
 end
 for ob in all(objs) do
  if ob.on then
   local c=3
   if ob.k=="orb" then c=fc\4%2==0 and 5 or 3
   elseif ob.k=="ghost" then c=fc\2%2==0 and 4 or 0
   elseif ex.open then c=fc\3%2==0 and 5 or 2 end
   local x,y=o+flr(ob.x)*z,o+flr(ob.y)*z
   rectfill(x,y,x+z-1,y+z-1,c)
  end
 end
 local x,y=o+ux*z,o+uy*z
 pset(x+cos(ua)*z,y+sin(ua)*z,3)
 if fc\3%2==0 then pset(x,y,5) end
end

-->8
-- clear + game over

function zoom(sp,cap)
 for k=0,3 do
  local s=(t*sp+k*8)%32
  rect(16-s/2,16-s/2,15+s/2,15+s/2,min(cap,1+flr(s/11)))
 end
end

function upclear()
 if t>20 and bonus>0 then
  local k=min(max(1,bonus\20),bonus)
  bonus-=k
  score+=k
  if t%2==0 then bp(15) end
 end
 if bonus==0 and t>45 and (btnp(4) or t>300) then
  nextlvl()
 end
end

function drclear()
 zoom(.4,3)
 ctext("clear!",1,5)
 cbig(tostr(score),10,5)
 if bonus>0 then
  ctext("+"..bonus,24,3)
 elseif t\8%2==0 then
  rectfill(1,24,30,30,0)
  print("🅾️ next",2,25,4)
 end
end

function upover()
 if t>30 and btnp(4) then tomenu() end
end

function drover()
 zoom(-.3,2)
 if t\6%2==0 then ctext("time up",1,5) end
 cbig(tostr(score),9,5)
 ctext(newhi and "new hi!" or "hi "..best,21,newhi and 5 or 3)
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
 mk(8,2,{{48,0,5},{52,0,5},{55,0,5},{60,0,4,5}}) -- orb
 mk(9,5,{{36,5,5},{43,5,5},{48,5,5},{43,5,4},{48,5,5},{55,5,5,5}}) -- exit open
 mk(10,4,{{40,6,6,3},{30,6,5,3},{20,6,4,5}}) -- ghost hit
 mk(12,3,{{20,0,6,3},{0,0,0},{18,0,5,3}})  -- heartbeat
 mk(13,6,{{48,1,5},{52,1,5},{55,1,5},{60,1,5},{55,1,4},{60,1,5,5}}) -- clear
 mk(14,10,{{36,2,5},{34,2,5},{31,2,5},{24,2,5,5}}) -- game over
 mk(15,1,{{60,4,3}})                      -- tick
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
