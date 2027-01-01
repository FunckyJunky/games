local PART = 0
wiring(0)
--@beat
local floor, sin, cos, max, min, abs, exp = math.floor, math.sin, math.cos, math.max, math.min, math.abs, math.exp
local X0 = 16 * PART
local function wall() local h, m, s, _, _, _, _, k = time() if not h then return ms() / 1000 end return m * 60 + s + (k or 0) / 1000 end
local function put(x, y, r, g, b) x = floor(x + 0.5) - X0 y = floor(y + 0.5) if x >= 0 and x < 16 and y >= 0 and y < 16 then px(15 - x, y, min(255, r), min(255, g), min(255, b)) end end
local function add(x, y, r, g, b) x = floor(x + 0.5) - X0 y = floor(y + 0.5) if x >= 0 and x < 16 and y >= 0 and y < 16 then local a, c, d = get(15 - x, y) px(15 - x, y, min(255, a + r), min(255, c + g), min(255, d + b)) end end
local C = {W = {225, 230, 245}, f = {250, 165, 105}, h = {110, 55, 15}, b = {30, 75, 200}, r = {215, 15, 30}, n = {120, 62, 20}, k = {45, 35, 60}, B = {255, 165, 30}, L = {255, 215, 90}, y = {255, 190, 40}, v = {120, 35, 170}}
local function spr(s, x, y, flip)
x = floor(x + 0.5) y = floor(y + 0.5)
local n = #s[1]
if x > X0 + 15 or x + n < X0 then return end
for j = 1, #s do for i = 1, n do local c = C[s[j]:sub(i, i)] if c then put(flip and x + n - i or x + i - 1, y + j - 1, c[1], c[2], c[3]) end end end
end
local function row(x, y, n, r, g, b) for i = 0, n - 1 do put(x + i, y, r, g, b) end end
-- the song
local P = {} -- part, its data, bar in it, its bars, step (sixteenths, with the swing taken out)
local function where()
P.on = false
P.p, P.n, P.b, P.st, P.len = "A", N.A or {}, 0, 0, 4
if B.on ~= 1 then return end
local d = ((wall() - B.t0) % 3600) / B.bar
if B.loop > 0 then d = d % B.loop end
local q = floor(d) + 1
if q > #B.song then return end
local c = B.song:sub(q, q)
local a, z = q, q
while a > 1 and B.song:sub(a - 1, a - 1) == c do a = a - 1 end
while B.song:sub(z + 1, z + 1) == c do z = z + 1 end
local e = (d - (a - 1)) * 8
local i = floor(e) local u = e - i
local w = (1 + B.sw) / 2
P.on, P.p, P.n, P.b, P.len, P.st = true, c, N[c] or {}, q - a, z - a + 1, 2 * i + (u < w and u / w or 1 + (u - w) / (1 - w))
end
local function ch(s, i) if not s or i < 0 then return "." end i = i % #s + 1 return s:sub(i, i) end
local function env(s, k, big) if not P.on then return 0 end local i = floor(P.st) for j = 0, 5 do local c = ch(s, i - j) if c == "X" or (c == "x" and not big) then return exp(-(P.st - i + j) * k) * (c == "x" and 0.6 or 1) end end return 0 end
local function tone(s) if not P.on then return end local i = floor(P.st) for j = 0, 16 do local c = ch(s, i - j) if c == "." then if s == P.n.m or j > 5 then return end elseif c ~= "-" then return c:byte(), P.st - i + j end end end
local K, S = 0, 0
-- things
local function sky(l, r) r = r or 0 for y = 0, 15 do local k = y / 15 rect(0, y, 16, 1, (4 + (16 + r) * k) * l, (4 + 22 * k) * l, (36 + 72 * k) * l) end end
local function stars(t, n, h) for i = 0, n do local v = 0.3 + 0.7 * max(0, sin(t * (0.8 + i % 4 * 0.5) + i * 2.3)) put((i * 29 + i * i * 7) % 48, (i * 13 + i * i * 3) % h, 235 * v, 235 * v, 255 * v) end end
local function moon(cx, cy, R, l)
if cx + R * 2.2 < X0 or cx - R * 2.2 > X0 + 15 then return end
l = l or 1
local G = R * 2
for y = 0, 15 do for x = X0, X0 + 15 do
local dx, dy = x - cx, y - cy
local d = (dx * dx + dy * dy) ^ 0.5
if d < R then
local v = l * (1 - 0.16 * d / R)
if (dx + R * 0.35) ^ 2 + (dy + R * 0.2) ^ 2 < R * R * 0.07 or (dx - R * 0.3) ^ 2 + (dy - R * 0.35) ^ 2 < R * R * 0.05 then v = v * 0.78 end
put(x, y, 255 * v, 232 * v, 170 * v)
elseif d < G then local k = (1 - (d - R) / (G - R)) ^ 2 * l add(x, y, 90 * k, 85 * k, 70 * k) end
end end
end
local H = {5, 8, 4, 6, 9, 3, 5, 7, 4, 8, 5, 6}
local function city(t, up, lit, r, g, b) -- twelve houses; lit: how many windows burn (0 to 1)
for i = 0, 11 do if i * 4 + 3 >= X0 and i * 4 <= X0 + 15 then
local h = H[i + 1] + up * (i % 3 == 0 and 2.4 or i % 3 == 1 and 1 or 1.7)
for y = floor(15.5 - h), 15 do for x = i * 4, i * 4 + 3 do
local w = (x % 4 == 1 or x % 4 == 2) and y % 2 == 1 and y > 15 - h + 0.8
if w and (i * 7 + y * 5 + x * 3) % 11 / 11 < lit then put(x, y, 255, 175 + 40 * sin(i), 40) else local v = x % 4 == 3 and 0.6 or 1 put(x, y, r * v, g * v, b * v) end
end end
end end
end
local function note(x, y, r, g, b) put(x, y, r, g, b) put(x + 1, y, r, g, b) put(x + 1, y - 1, r, g, b) put(x + 1, y - 2, r, g, b) put(x + 2, y - 2, r, g, b) end
local SAX = {"...nnnn..", "..nnnnnn.", "...fff...", "..Lfff...", "..Lbbbb..", "..Bfbbbb.", "..BbfWbb.", "..BBfbb..", "B..Bbbb..", "BB.Bbbb..", ".BBBb.b..", "....k.kk."}
local PAIR = {{"..hh.ryr.", "..ff.ffh.", ".WWWfWWh.", ".WrWWrWh.", ".Wrrbbb..", "..bbbbbb.", "..b.bbbbb", "..k.k.f.."}, {"..hh.ryr.", "..ff.ffh.", ".WWWfWWh.", "fWrWWrWf.", "..rrbbb..", "..bbbbb..", ".b.bbbbb.", ".k..k.f.."}}
local SIT = {"hh..ryr", "ff..ffh", "WWWfWWh", "WrWWWrh", ".bbbbb.", ".kbbfb."}
local function saxman(x, y) -- he leans back while he plays
local p, a = tone(P.n.m)
local l = p and 1 or 0
for j = 1, 12 do local s = SAX[j] local d = j < 9 and floor(l * (9 - j) / 5 + 0.3) or 0 for i = 1, 9 do local c = C[s:sub(i, i)] if c then local v = s:sub(i, i) == "B" and p and 1.3 or 1 put(x + i - 1 + d, y + j - 1, c[1] * v, c[2] * v, c[3] * v) end end end
return p, a
end
local function puffs(x, y, dir, sp) -- the notes that left the horn
local i = floor(P.st)
for j = 0, 15 do local c = ch(P.n.m, i - j) if c ~= "." and c ~= "-" and P.on and i - j >= 0 then
local a = P.st - i + j
local r, g, b = hsv((c:byte() * 0.083) % 1, 0.75, 1)
local v = 1 - a / 16
if v > 0.35 then note(x + dir * a * sp, y - a * 0.5 + sin(a * 0.7), r * v, g * v, b * v) end
end end
end
-- scenes
local Sc = {}
function Sc.A(t)
local e = P.on and P.st / 16 or 0
sky(0.85) stars(t, 26, 11)
moon(27, 17 - 2.9 * e, 4.5)
local p, a = tone(P.n.h)
city(t, 0, P.on and 0.15 + e * 0.17 or 0.12, 30, 22, 62)
if p and a < 3 then local v = exp(-a) for i = 0, 5 do put((i * 17 + p * 5) % 48, 9 + (i * 5 + p) % 6, 255 * v, 190 * v, 60 * v) end end
if e > 1.5 then saxman(36, 15 - 12 - min(1, e - 1.5) * 1 + 1) puffs(33, 5, -1, 1.5) end
end
function Sc.B(t) -- the club: keys left, drums in the middle, sax right
local hu = (P.b * 0.17 + 0.8) % 1
for y = 0, 15 do for x = X0, X0 + 15 do local v = 0.6 + 0.4 * sin(x * 1.3) put(x, y, 44 * v, 4 * v, 26 * v + 8) end end
for i = 0, 2 do -- lamps
local r, g, b = hsv((hu + i * 0.12) % 1, 0.8, 0.28 + 0.3 * (i == 1 and K or i == 2 and (tone(P.n.m) and 1 or 0) or 0.5))
for y = 0, 14 do local w = 1 + y * 0.42 local sx = 8 + i * 16 + sin(t * 0.7 + i * 2) * y * 0.18 for x = floor(sx - w), floor(sx + w) do add(x, y, r * (1 - y / 22), g * (1 - y / 22), b * (1 - y / 22)) end end
end
for x = X0, X0 + 15 do put(x, 15, x % 5 == 0 and 70 or 120, 58, 12) end
-- keys
local p, a = tone(P.n.h)
local hit = p and exp(-a * 0.8) or 0
local bob = K > 0.5 and 1 or 0
spr({".hhh.", ".fff.", ".fff."}, 1, 3 + bob) spr({"vvvv.", "vvvv.", "vvvv.", "vvv..", "kkkk.", "k.k.."}, 1, 6 + (bob > 0 and 1 or 0)) 
row(5, 9, 11, 190, 20, 25) row(5, 10, 11, 120, 10, 15) put(6, 11, 130, 130, 150) put(6, 12, 130, 130, 150) put(14, 11, 130, 130, 150) put(14, 12, 130, 130, 150) put(6, 13, 130, 130, 150) put(14, 13, 130, 130, 150) put(6, 14, 130, 130, 150) put(14, 14, 130, 130, 150)
for i = 0, 9 do local w = i % 3 == 2 and 60 or 215 put(5 + i + 1, 8, w, w, w) end
if p then local x = 6 + (p - 60) * 0.5 local r, g, b = hsv((p * 0.083) % 1, 0.7, 1) for q = -3, 0 do put(x + q * 1.5, 8, r * hit + 30, g * hit + 30, b * hit + 30) end for q = 1, 3 do local v = hit * (1 - q / 4) add(x, 8 - q * 1.5 - a * 0.4, r * v, g * v, b * v) end end
local ax = p and min(13, 7 + (p - 60) * 0.4) or 7
for q = 0, 4 do put(4 + (ax - 4) * q / 4, 7 + (hit > 0.5 and q == 4 and 0.6 or 0), 250, 165, 105) end
-- drums
local bob = K > 0.5 and 1 or 0
local hh = P.on and floor(P.st) % 2 == 0 and 1 - (P.st % 1) or 0
spr({"nnn", "fff", "fff"}, 23, 2 + bob) for y = 5, 9 do row(22, y + bob, 5, 20, 120, 110) end
for y = -3, 3 do for x = -3, 3 do local d = x * x + y * y if d < 12.5 then if d > 7 then put(24 + x, 11.6 + y, 225, 225, 235) else put(24 + x, 11.6 + y, 150 + 105 * K, 20 + 120 * K, 25 + 30 * K) end end end end
row(17, 10, 4, 225, 225, 235) row(17, 11, 4, 190 + 60 * S, 30 + 200 * S, 35 + 190 * S) put(18, 12, 130, 130, 150) put(18, 13, 130, 130, 150) put(18, 14, 130, 130, 150)
row(28, 5 - (hh > 0.7 and 0 or 0), 4, 200 + 55 * hh, 140 + 70 * hh, 20 + 60 * hh) for y = 6, 14 do put(30, y, 110, 110, 130) end
local sy = S > 0.45 and 9 or 5 for q = 0, 3 do put(22 - q * 1.2, 7 + (sy - 7) * q / 3, 255, 200, 130) end
local cy = hh > 0.5 and 5 or 3 for q = 0, 2 do put(27 + q * 0.8, 7 + (cy - 7) * q / 2, 255, 200, 130) end
-- sax
saxman(37, 3) puffs(34, 7, -0.25, 1)
end
function Sc.C(t) -- the chorus: the town dances under a big moon, the tune hops over the roofs
sky(1, 30 + 30 * K) stars(t * 2, 24, 8)
moon(24, 7, 5.2 + 1.3 * K, 0.9 + 0.1 * K)
local r, g, b = hsv((0.62 + P.b * 0.09) % 1, 0.75, 0.42)
city(t, K, 0.35 + 0.6 * S, r, g, b)
local i = floor(P.st)
for j = 0, 6 do local c = ch(P.n.h, i - j) if P.on and i - j >= 0 and c ~= "." and c ~= "-" then
local a = P.st - i + j
local x = ((i - j) % 32) * 1.5 + 0.5
local y = 9 - (c:byte() - 64) * 0.5 - (a < 3 and 2.2 * sin(a / 3 * 3.14) or 0)
local R, G, Bl = hsv((c:byte() * 0.083 + 0.1) % 1, 0.55, max(0, 1 - a / 10))
put(x, y, R, G, Bl) put(x + 1, y, R, G, Bl) put(x, y + 1, R, G, Bl) put(x + 1, y + 1, R, G, Bl)
if a < 1 then add(x - 1, y, 160, 140, 90) add(x + 2, y, 160, 140, 90) add(x, y - 1, 160, 140, 90) add(x + 1, y + 2, 160, 140, 90) end
end end
if S > 0.2 then local q = (i * 13) % 40 for k = 0, 5 do local v = S * (1 - k / 6) put(q + 6 - k + (1 - S) * 8, 1 + (1 - S) * 4 - k * 0.5, 255 * v, 250 * v, 225 * v) end end
puffs(4, 12, 1, 2)
end
function Sc.D(t) -- the long solo: what the sax plays streams out over the sky
sky(0.55) stars(t, 30, 15)
moon(42, 3, 2.6)
for x = X0, X0 + 15 do put(x, 15, 60 + 60 * K, 25 + 20 * K, 70 + 50 * K) end
local i = floor(P.st)
for x = max(14, X0), X0 + 15 do
local s = P.st - (x - 14) / 1.7
if s >= 0 and P.on then
local c, j = ch(P.n.m, floor(s)), 0
while c == "-" and j < 12 do j = j + 1 c = ch(P.n.m, floor(s) - j) end
if c ~= "." and c ~= "-" then
local p = c:byte()
local v = 1 - 0.72 * (x - 14) / 34
local y = 13 - (p - 67) * 0.62 + sin(s * 0.9 + t * 2) * 0.5 * (x - 14) / 34
local r, g, b = hsv((p * 0.083) % 1, 0.8, v)
put(x, y, r, g, b) put(x, y + 1, r * 0.6, g * 0.6, b * 0.6)
if x < 17 then add(x, y - 1, 120, 100, 60) add(x, y + 2, 120, 100, 60) end
end
end
end
local p = tone(P.n.m)
for y = 0, 14 do local w = y * 0.45 for x = floor(7 - w), floor(7 + w) do local v = (p and 34 or 18) * (1 - y / 20) add(x, y, v * 1.3, v, v * 0.5) end end
spr(SAX, 3 + (p and 1 or 0), 3, true) 
end
function Sc.E(t) -- a pair dances on a turning record, each note of the fast solo goes off in the sky
sky(0.5, 20) stars(t, 20, 9)
local i = floor(P.st)
for j = 0, 7 do local c = ch(P.n.m, i - j) if P.on and i - j >= 0 and c ~= "." and c ~= "-" then
local a = P.st - i + j
local p = c:byte()
local x, y = ((i - j) * 11 + p * 3) % 44 + 2, 11 - (p - 68) * 0.55
local r, g, b = hsv((p * 0.083) % 1, 0.75, max(0, 1 - a / 8))
if a < 0.6 then for u = -1, 1 do for v = -1, 1 do put(x + u, y + v, 255, 245, 210) end end
else for q = 0, 7 do local R = min(4.5, a * 1.1) put(x + cos(q * 0.785 + 0.3) * R, y + sin(q * 0.785 + 0.3) * R + a * a * 0.04, r, g, b) end end
end end
for y = 11, 15 do for x = max(X0, 8), min(X0 + 15, 40) do
local dx, dy = (x - 24) / 15.5, (y - 13.2) / 2.7
local d = dx * dx + dy * dy
if d < 1 then
if d < 0.07 then put(x, y, 215, 30, 30) else
local an = math.atan(dy, dx) - P.st * 0.39
local v = max(0, cos(an)) ^ 8 + max(0, -cos(an)) ^ 8
put(x, y, 26 + 120 * v, 22 + 110 * v, 46 + 130 * v) end
end end end
local s = P.on and floor(P.st / 4) % 2 or 0
local hop = P.on and floor(1.6 * sin((P.st % 4) / 4 * 3.14)) or 0
spr(PAIR[s + 1], 20 + (s == 0 and -1 or 1), 5 - hop, floor(P.st / 16) % 2 == 1)
end
function Sc.F(t)
local e = P.st / 16
sky(0.85 - 0.1 * e) stars(t, 30, 12)
moon(21, 5 + e * e * 0.9, 4.4, 1 - e * 0.1)
city(t, 0.25 * K, max(0, 0.75 - e * 0.22), 30, 22, 62)
for y = 7, 15 do for x = 30, 39 do local w = y % 2 == 1 and y > 8 and (x % 3 == 1) if w and (x * 3 + y * 5) % 7 / 7 < 0.8 - e * 0.22 then put(x, y, 255, 170, 40) else put(x, y, y == 7 and 70 or 42, y == 7 and 48 or 28, y == 7 and 96 or 70) end end end
spr(SIT, 31, 1)
local c = e > 1 and e < 3.6 and (e - 1) % 1 or nil
if c then for j, w in ipairs({"1.1", "111", ".1."}) do for i = 1, 3 do if w:sub(i, i) == "1" then put(33 + i, 0 + j - c * 5, 255 * (1 - c), 20, 50 * (1 - c)) end end end end
puffs(8, 9, 1, 1.2)
end
function draw()
local t = wall()
where()
K, S = env(P.n.k, 0.55), env(P.n.s, 0.6)
local s = P.st;
(Sc[P.p] or Sc.A)(t)
if P.on then
local f = P.p ~= "A" and P.p ~= "F" and exp(-s * 1.6) * 0.8 or 0
if f > 0.05 then for y = 0, 15 do for x = 0, 15 do local r, g, b = get(x, y) px(x, y, min(255, r + 255 * f), min(255, g + 235 * f), min(255, b + 190 * f)) end end end
local z = P.p == "F" and min(1, (64 - s) / 10) or 1
if z < 1 then for y = 0, 15 do for x = 0, 15 do local r, g, b = get(x, y) px(x, y, r * z, g * z, b * z) end end end
end
end
