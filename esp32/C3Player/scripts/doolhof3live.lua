wiring(0)
local S = "@M@"                                     -- every move so far; a longer one comes through input()
local G = {[0] = "#############", "#C.M....#..g#", "######.###.##", "######.....##", "#####...#####", "#s....L.#####", "#####...#####", "######.######", "######D######", "######.######"}
local floor, sin, cos, max, min, abs, pi = math.floor, math.sin, math.cos, math.max, math.min, math.abs, math.pi
local DX, DY = {[0] = 0, 1, 0, -1}, {[0] = -1, 0, 1, 0}
local open, win, sw, gem, hp, HE, X, Y, A
local function cell(x, y) local r = G[y] return r and r:sub(x + 1, x + 1) or "#" end
-- replay every step; the last NEW ones are animated
local function reset() open, win, sw, gem, hp, HE, X, Y, A = false, false, false, false, 3, 3, 6, 9, 0 end
local P = {}
local function step(c)
  local d = floor(A / (pi / 2) + 0.5) % 4
  local o = {X, Y, A, open = open, sw = sw, gem = gem, hp = hp, HE = HE}
  if c == "L" then A = A - pi / 2 elseif c == "R" then A = A + pi / 2 elseif c == "O" then A = A + pi
  else
    local s = c == "B" and -1 or 1
    local nx, ny = X + DX[d] * s, Y + DY[d] * s
    local w = cell(nx, ny)
    if w == "M" and hp == 0 then w = "." end
    if c == "H" then
      if w == "M" and sw then hp = hp - 1 o.hit = true elseif w == "M" then o.fire = true HE = HE - 1 else o.miss = true end
    elseif w == "M" then o.fire = true HE = HE - 1
    elseif w == "#" or w == "L" then o.bump = w
    else X = nx Y = ny
      if w == "D" then open = true end if w == "s" then sw = true end if w == "g" then gem = true end if w == "C" then win = true end end
    if HE == 0 then HE = 3 X = 6 Y = 7 A = 0 end
  end
  o[4] = X o[5] = Y o[6] = A
  return o
end
local function all() reset() P = {} for i = 1, #S do step(S:sub(i, i)) end end
all()
local qt = 0
local function take(t)                                      -- a new move: only what is added is walked
  local s = input and input()
  if not s or s == S then return end
  if s:sub(1, #S) == S then
    if #P == 0 then qt = t end
    for i = #S + 1, #s do P[#P + 1] = step(s:sub(i, i)) end
    S = s
  else S = s all() end
end
local T = {s = {" yr  ", " ry  ", "  b  ", "  b  ", "  b  "}, g = {"y y y", "yyyyy", "yryry", "yyyyy"},
M = {"...WWWWWW...", "..WWWWWWWW..", "..WrrWWrrW..", "..WrrWWrrW..", "..WWWWWWWW..", ".WWWkkkkWWW.", "WWWWkwwkWWWW", "WW.WWWWWW.WW", "WW.WWWWWW.WW", "...WW..WW...", "..WWW..WWW.."},
C = {" bbbb ", "bbbbbb", "yyyyyy", "bbYYbb", "bbbbbb"}, O = {" bbbb ", "bbbbbb", "yYwYwy", "bbbbbb", "bbbbbb"}}
local Q = {y = {255, 190, 20}, Y = {255, 240, 120}, b = {150, 70, 15}, w = {255, 255, 255}, W = {165, 200, 245}, k = {25, 30, 80}, r = {235, 20, 10}, o = {255, 110, 0}, c = {0, 210, 255}}
local Z = {}
function draw(t)
  if t > 1e6 then t = 0 end
  local D = 0.36
  take(t)
  while P[1] and t - qt >= D do table.remove(P, 1) qt = qt + D end
  local o = P[1]
  local x, y, a, ho, red, K, hs, hg, H, he = X, Y, A, open, 0, 0, sw, gem, hp, HE
  if o then
    local k = max(0, t - qt) / D k = k * k * (3 - 2 * k)
    if o.fire and (o[1] ~= o[4]) then k = k < 0.8 and 0 or 1 end x = o[1] + (o[4] - o[1]) * k y = o[2] + (o[5] - o[2]) * k a = o[3] + (o[6] - o[3]) * k
    K = k hs = o.sw hg = o.gem H = o.hp he = o.HE ho = o.open or (open and k > 0.05 and not o.open and cell(o[4], o[5]) == "D")
    if o.bump then local b = sin(k * pi) * 0.22 local d = floor(a / (pi / 2) + 0.5) % 4 x = x + DX[d] * b y = y + DY[d] * b red = o.bump == "L" and sin(k * pi) * 1.5 or 0 end
  end
  local done = win and not o
  local fx, fy = sin(a), -cos(a)
  local cx, cy = x + 0.5 - fx * 0.38, y + 0.5 - fy * 0.38
  local fl = 0.9 + 0.06 * sin(t * 9) + 0.05 * sin(t * 14.3)
  local bob = o and not o.bump and (o[1] ~= o[4] or o[2] ~= o[5]) and sin((t - qt) / D * pi * 2) * 0.35 or 0
  for sx = 0, 15 do
    local u = (sx - 7.5) / 8 * 0.8
    local rx, ry = fx - fy * u, fy + fx * u
    local mx, my = floor(cx), floor(cy)
    local ax, ay = rx == 0 and 1e9 or abs(1 / rx), ry == 0 and 1e9 or abs(1 / ry)
    local qx, qy = rx < 0 and -1 or 1, ry < 0 and -1 or 1
    local lx = (rx < 0 and cx - mx or mx + 1 - cx) * ax
    local ly = (ry < 0 and cy - my or my + 1 - cy) * ay
    local side, c, d
    for _ = 1, 16 do
      if lx < ly then d = lx lx = lx + ax mx = mx + qx side = 0 else d = ly ly = ly + ay my = my + qy side = 1 end
      c = cell(mx, my) if c == "#" or c == "D" and not ho then break end
    end
    Z[sx] = d
    local wu = side == 0 and cy + ry * d or cx + rx * d wu = wu - floor(wu)
    local h = 11.5 / max(d, 0.12)
    local top = 7.5 - h / 2 + bob
    local li = min(1, 1.25 / (0.55 + d * 0.55)) * fl
    for sy = 0, 15 do
      local v = (sy - top) / h
      local r, g, b
      if v >= 0 and v < 1 then
        if c == "D" then
          r, g, b = 150, 230, 255
          if abs(wu - 0.5) < 0.11 and v > 0.4 and v < 0.68 then r, g, b = 20, 40, 120 elseif wu < 0.12 or wu > 0.88 or v < 0.1 then r, g, b = 40, 120, 230 end
        else
          if side == 0 then r, g, b = 80, 190, 215 else r, g, b = 35, 75, 200 end
          local row = floor(v * 4)
          if d < 2.4 then
            local bu = (wu * 2 + row * 0.5) % 1
            if v * 4 - row < 0.9 * 4 / h or bu < 2 * 0.85 / h then r, g, b = r * 0.35, g * 0.35, b * 0.35 end
          end
          if (mx * 3 + my * 5) % 4 == 1 and abs(wu - 0.5) < 0.1 then
            if v > 0.24 + 0.05 * sin(t * 12) and v < 0.42 then r, g, b = 150, 400, 400 elseif v >= 0.42 and v < 0.58 then r, g, b = 130, 70, 20 end
          end
        end
        local hx, hy = cx + rx * d - 6.5, cy + ry * d - 5.5
        local lg = 190 / (1 + (hx * hx + hy * hy) * 0.55) * max(0, v) * fl
        r, g, b = r * li, g * li + lg * 0.5, b * li + lg * 0.6
      elseif v >= 1 then
        local e = (sy + 0.5 - 7.5 - bob) local fd = 5.75 / max(e, 0.4)
        local wx, wy = cx + rx * fd, cy + ry * fd
        local k = min(1, 1 / (0.5 + fd * 0.6)) * fl
        if cell(floor(wx), floor(wy)) == "L" then
          local q = sin(wx * 9 + t * 2) * sin(wy * 11 - t * 1.6) r, g, b = 0 + max(0, q) * 90, 130 + q * 90, 235
        elseif (floor(wx * 2) + floor(wy * 2)) % 2 == 0 then r, g, b = 75 * k, 85 * k, 100 * k else r, g, b = 26 * k, 34 * k, 52 * k end
      else r, g, b = 4, 6, 24 end
      px(sx, sy, min(255, r), min(255, g + red * 60), min(255, b + red * 120))
    end
  end
  local L = {{1.2, 1.5, done and "O" or "C", 0.62, 0}}
  if not hg then L[#L + 1] = {11.5, 1.5, "g", 0.4, 0.2, 1} end
  if not hs then L[#L + 1] = {1.5, 5.5, "s", 0.55, 0.15, 1} end
  local fly = o and o.hit and hp == 0 and H == 1 and K or 0
  if H > 0 then L[#L + 1] = {3.4, 1.5 + 0.06 * sin(t * 1.7), "M", 0.92 + 0.04 * sin(t * 2.5), fly * 1.2} end
  for _, s in ipairs(L) do
    local ex, ey = s[1] - cx, s[2] - cy
    local z = ex * fx + ey * fy
    if z > 0.25 then
      local u = (ex * -fy + ey * fx) / z
      local m, h = T[s[3]], 11.5 / z * s[4]
      local w = h * #m[1] / #m
      if s[6] then w = w * (0.35 + 0.65 * abs(cos(t * 2))) end
      local mid, bot = 7.5 + u * 10, 7.5 + 5.75 / z + bob - (s[5] + (s[6] and 0.06 * sin(t * 3) or 0)) * 11.5 / z
      for px_ = max(0, floor(mid - w / 2 + 0.5)), min(15, floor(mid + w / 2)) do
        if z < Z[px_] then for py = max(0, floor(bot - h + 0.5)), min(15, floor(bot)) do
          local c = Q[(m[floor((py - bot + h) / h * #m) + 1] or ""):sub(floor((px_ - mid + w / 2) / w * #m[1]) + 1, floor((px_ - mid + w / 2) / w * #m[1]) + 1)]
          if s[3] == "M" and c then
            if c == Q.r and t % 3.3 < 0.15 then c = Q.W end
            if o and o.hit and floor(t * 16) % 2 == 0 then c = Q.o end
          end
          if c then local k = min(1, (s[3] == "M" and 2.6 or 1.5) / (0.5 + z * 0.5)) px(px_, py, c[1] * k, c[2] * k, c[3] * k) end
        end end
      end
    end
  end
  if o and o.fire then for i = 0, 70 do local q = (t * 2.2 + i * 0.137) % 1 local an = i * 2.4 local R = q * 12
    local fx_, fy_ = floor(7.5 + cos(an) * R), floor(6.5 + sin(an) * R * 0.9) px(fx_, fy_, 255, 255, 255) px(fx_ + 1, fy_, 60, 170, 255) end end
  if o and (o.hit or o.miss) then for i = -3, 3 do local q = K * 20 - 2 + i * 0.6 px(floor(15 - q), floor(q - i * 0.3), 255, 220, 60) px(floor(14 - q), floor(q), 255, 80, 0) end end
  for i = 0, 6 do local q = (t * (0.16 + i % 3 * 0.05) + i * 0.37) % 1 px(floor(i * 5.3 + sin(t * 0.8 + i) * 1.5) % 16, floor(q * 16), 150, 180, 220) end
  for i = 1, he do px(i * 2 - 2, 0, 255, 0, 40) end
  if hs then px(15, 0, 255, 60, 0) px(14, 1, 255, 210, 40) px(13, 2, 150, 70, 15) end
  if hg then px(9, 0, 255, 190, 20) px(11, 0, 255, 190, 20) px(10, 1, 255, 60, 20) px(9, 1, 255, 190, 20) px(11, 1, 255, 190, 20) end
  if done then for i = 0, 19 do local q = (t * 0.7 + i * 0.137) % 1 local r, g, b = hsv(i * 0.17 % 1, i % 2 == 0 and 0.9 or 0.2, 1) px(floor(7.5 + sin(i * 2.4) * q * 10), floor(11 - sin(q * pi) * (8 + i % 4) + q * 4), r, g, b) end end
  for y = 0, 15 do for x = 0, 7 do local a, d, c = get(x, y) local e, f, k = get(15 - x, y) px(x, y, e, f, k) px(15 - x, y, a, d, c) end end
end
