wiring(0)
-- northern lights over pine trees: Claude's own picture, 31 December 2026
local sin, exp, max, min, floor = math.sin, math.exp, math.max, math.min, math.floor
local tree = {}                              -- the black pines: {middle, top}
for _, p in ipairs({{1, 8}, {5, 11}, {12, 7}, {15, 11}}) do
  for y = p[2], 15 do
    local h = y - p[2]
    local w = floor(h * 0.36 + 0.3)
    for x = p[1] - w, p[1] + w do if x >= 0 and x < 16 then tree[y * 16 + x] = true end end
  end
end
local STARS = {{2, 1}, {6, 3}, {9, 0}, {14, 2}, {11, 5}, {4, 6}}
function draw(t)
  local sum = {}
  for x = 0, 15 do
    local e1 = 7.6 + 1.7 * sin(x * 0.36 + t * 0.21) + 0.9 * sin(x * 0.81 - t * 0.34)
    local e2 = 4.2 + 1.3 * sin(x * 0.29 - t * 0.17 + 2) + 0.7 * sin(x * 0.7 + t * 0.29)
    local ray1 = 0.62 + 0.38 * sin(x * 1.45 + 1.6 * sin(t * 0.23 + x * 0.2) + t * 0.7)
    local ray2 = 0.6 + 0.4 * sin(x * 1.1 - 1.8 * sin(t * 0.19) - t * 0.5)
    ray1 = ray1 * (0.72 + 0.28 * sin(x * 0.31 - t * 0.43))
    ray2 = ray2 * (0.55 + 0.45 * sin(x * 0.27 + t * 0.31 + 1))
    local glow = 0
    for y = 0, 13 do
      local d1, d2 = e1 - y, e2 - y
      local k1 = ray1 * (d1 < 0 and max(0, 1 + d1 * 0.8) or exp(-d1 * 0.24))
      local k2 = 0.8 * ray2 * (d2 < 0 and max(0, 1 + d2 * 0.7) or exp(-d2 * 0.3))
      local m1, m2 = min(1, max(0, d1 / 5.5)), min(1, max(0, 0.45 + d2 / 6))
      local r = k1 * (20 + 170 * m1) + k2 * (35 + 185 * m2)
      local g = k1 * (255 - 215 * m1) + k2 * (190 - 160 * m2)
      local b = k1 * (85 + 155 * m1) + k2 * (150 + 95 * m2)
      g, b = g + y * 2.6, b + 26 + y * 2.2     -- the night itself, a little lighter near the ground
      glow = glow + k1 + k2
      if tree[y * 16 + x] then r, g, b = 0, 0, 0 end
      px(15 - x, y, min(255, r), min(255, g), min(255, b))
    end
    sum[x] = min(1, glow / 7)
  end
  for i, s in ipairs(STARS) do               -- stars, where the sky is dark enough
    local r, g, b = get(15 - s[1], s[2])
    local k = 90 + 90 * sin(t * (0.9 + i * 0.17) + i * 2) ^ 2
    if g < k then px(15 - s[1], s[2], max(r, k * 0.85), max(g, k * 0.9), max(b, k)) end
  end
  for x = 0, 15 do                           -- snow, catching the light
    local k = sum[x]
    for y = 14, 15 do
      if tree[y * 16 + x] and y == 14 then px(15 - x, y, 0, 0, 0)
      else px(15 - x, y, 26 + 10 * k, 52 + 70 * k, 66 + 40 * k) end
    end
  end
  oled("NOORDERLICHT", "VAN CLAUDE", "")
end
