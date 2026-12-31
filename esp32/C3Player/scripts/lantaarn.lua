wiring(0)
-- drawn by voice, 31 December: a lamp post in the rain, at night, a road to the horizon, bushes, fast clouds
local floor, min, max, sin, exp, abs = math.floor, math.min, math.max, math.sin, math.exp, math.abs
local bg, road = {}, {}                      -- the still part, one number a dot (red * 65536 + green * 256 + blue); 0: sky
do
  local top = {4, 3, 4, 3, 4, 5, 5, 6, 6, 7, 7, 6, 6, 5, 4, 3}
  for y = 0, 15 do
    local l, r = 10 - (y - 7.4) * 0.55, 10 + (y - 7.4) * 0.9
    for x = 0, 15 do
      local R, G, B = 0, 0, 0
      if y >= 8 and x >= l and x <= r then
        road[y * 16 + x] = true
        R, G, B = 40, 41, 48
        if x - l < 1 or r - x < 1 then R, G, B = 80, 82, 92 end           -- the kerb
        if abs(x - 10 - (y - 7.4) * 0.17) < 0.55 and (y == 9 or y == 11 or y >= 14) then R, G, B = 165, 165, 160 end
      elseif y >= 8 + (x < 10 and (9 - x) * 0.25 or (x - 10) * 0.35) then G, B = 48, 10          -- grass
      elseif y == top[x + 1] then R, G, B = 20, 128, 26                    -- bushes: round tops, light and dark leaves
      elseif y > top[x + 1] then local v = (x * 7 + y * 5 + x * y) % 5 G, B = 66 + v * 13, 14 + v * 3 end
      local k = 0.7 + 0.5 * exp(-((x - 9) ^ 2 + (y - 7) ^ 2) / 16)         -- night: lighter only round the lamp
      bg[y * 16 + x] = floor(R * k) * 65536 + floor(G * k) * 256 + floor(B * k)
    end
  end
end
local last, water, lt = {}, {}, 0
local function hit(id, n, x, y, puddle)
  if last[id] == n then return end
  last[id] = n
  if puddle then for i = -1, 1 do
    local j = y * 16 + x + i
    if x + i >= 0 and x + i < 16 and road[j] and (i == 0 or y > 10) then water[j] = min(1.6, (water[j] or 0) + (i == 0 and 1.2 or 0.75)) end
  end end
end
function draw(t)
  cls()
  for y = 0, 15 do for x = 0, 15 do
    local c = bg[y * 16 + x]
    if c > 0 then px(x, y, c // 65536, c // 256 % 256, c % 256)
    else                                     -- the night sky, clouds racing past
      local u = x + t * 7
      local d = sin(u * 0.42 + y * 0.9) + sin(u * 0.23 - y * 0.6 + 1) + 0.6 * sin(u * 0.91 + y * 1.7 + t * 0.4)
      local k = max(0, min(1, (d - 0.35) * 0.9))
      px(x, y, 84 * k, 92 * k, 42 - y * 2 + 78 * k)
    end
  end end
  local dt = min(max(t - lt, 0), 0.1) lt = t
  for j, w in pairs(water) do                -- puddles
    w = w - w * dt / 6
    if w < 0.5 then water[j] = nil else
      water[j] = w
      local k = min(1, 0.45 + (w - 0.5) * 0.7) * (0.88 + 0.12 * sin(t * 5 + j * 1.7))
      px(j % 16, j // 16, 50 * k, 125 * k, 245 * k)
    end
  end
  for i = 1, 9 do                            -- rain
    local d = t * (11 + i % 4 * 1.6) + i * 7.3
    local n, y = d // 21, floor(d % 21) - 1
    local x = floor((n * 5.7 + i * 3.1) % 16)
    local ground = floor(9 + (n * 3 + i * 5) % 7)       -- where it lands: far away or close by
    local k = 0.55 + (ground - 9) * 0.075
    if y < ground then
      px(x, y, 90 * k, 150 * k, 250 * k)
      if ground > 11 then px(x, y - 1, 50 * k, 95 * k, 170 * k) end
    else
      hit(i, n, x, ground, (n * 7 + i * 3) % 5 < 2)
      if y < ground + 2 then
        px(x, ground, 130 * k, 180 * k, 250 * k)
        if ground > 12 then px(x - 1, ground - 1, 70, 120, 200) px(x + 1, ground - 1, 70, 120, 200) end
      end
    end
  end
  local p = t % 2.6                          -- a drop lets go of the lamp
  local y = p < 1.3 and 5 or 5 + floor((p - 1.3) ^ 2 * 14)
  if y < 14 then px(10, y, 235, 190, 90) else hit(0, t // 2.6, 10, 14, true) end
  line(4, 3, 4, 14, 95, 100, 112)            -- the lamp post
  line(3, 15, 5, 15, 95, 100, 112)
  line(5, 2, 8, 2, 95, 100, 112)
  line(8, 3, 10, 3, 120, 125, 138)
  line(8, 4, 10, 4, 255, 200, 70)
--OPS
  oled("TEKENEN", "ZEG HET MAAR", "")
end
do                                           -- this panel is seen mirrored: turn the finished picture left to right
  local d0 = draw
  function draw(t)
    d0(t)
    for y = 0, 15 do for x = 0, 7 do
      local r, g, b = get(x, y)
      local r2, g2, b2 = get(15 - x, y)
      px(x, y, r2, g2, b2) px(15 - x, y, r, g, b)
    end end
  end
end
