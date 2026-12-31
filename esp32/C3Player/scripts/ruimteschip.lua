wiring(0)
-- a cyberpunk spaceship logo: a neon ship swaying in 3D inside a ring that turns round it,
-- flying through warp, with now and then a glitch
local floor, sin, cos, max, min = math.floor, math.sin, math.cos, math.max, math.min
local A = {
  "......c......", "......c......", ".....cmc.....", ".....mwm.....", ".....mwm.....", "....cmwmc....", "....vmmmv....",
  "..c.vmmmv.c..", "..cvvmmmvvc..", ".cvvvmmmvvvc.", "cvvvv.m.vvvvc", "cc..y...y..cc"}
local PAL = {c = {0, 235, 255}, m = {255, 20, 150}, v = {120, 30, 255}, w = {235, 255, 255}, y = {255, 190, 40}, f = {0, 255, 190}}
local VX, VY, VZ, VC, n = {}, {}, {}, {}, 0    -- the dots (four flat lists: small in memory)
for y = 1, #A do for x = 1, 13 do
  local c = A[y]:sub(x, x)
  if c ~= "." then
    local X = x - 7
    for z = 0, (X >= -1 and X <= 1 and y > 2) and 2 or 0, 2 do n = n + 1 VX[n], VY[n], VZ[n], VC[n] = X, y, z, PAL[c] end
  end
end end
local function ring(t, front)                -- twelve lights circling the ship, half of them behind it
  for i = 0, 11 do
    local a = i * 0.5236 + t * 1.6
    local Z = sin(a)
    if (Z > 0) == front then
      local x, y = floor(7.5 + 7 * cos(a)), floor(8.6 + 2.6 * Z + 1.2 * sin(t * 0.7) * cos(a))
      local k = front and 1 or 0.45
      if i % 3 == 0 then px(x, y, 255 * k, 40 * k, 170 * k) else px(x, y, 20 * k, 200 * k, 255 * k) end
    end
  end
end
local cov, zb, col = {}, {}, {}
local S = {}
for i = 1, 11 do S[i] = {x = math.random(0, 15), y = math.random() * 16, v = 9 + math.random() * 16, c = i % 3} end
local lt = 0
function draw(t)
  cls()
  local dt = min(max(t - lt, 0), 0.1) lt = t
  for _, s in ipairs(S) do                   -- warp
    s.y = s.y + s.v * dt
    if s.y > 18 then s.y = -math.random() * 6 s.x = math.random(0, 15) s.v = 9 + math.random() * 16 end
    local k = s.v / 25
    local r, g, b = 60, 70, 190
    if s.c == 1 then r, g, b = 150, 30, 170 elseif s.c == 2 then r, g, b = 20, 120, 170 end
    for j = 0, floor(s.v / 9) do local q = k * (1 - j * 0.3) px(s.x, floor(s.y) - j, r * q, g * q, b * q) end
  end
  for i = 0, 255 do cov[i] = 0 zb[i] = -99 end
  ring(t, false)
  local a = 0.85 * sin(t * 1.1)              -- it sways, left and right
  local c, s = cos(a), sin(a)
  local bob = 0.5 * sin(t * 1.9)
  local sweep = t * 9 % 34 - 6                -- a band of light running over it
  for i = 1, n do
    local X, Z = VX[i] * c + VZ[i] * s + 7, VZ[i] * c - VX[i] * s
    local y = floor(VY[i] + bob + Z * 0.13 + 0.3)
    local x0 = floor(X)
    local f = X - x0
    if y >= 0 and y < 16 then for k = 0, 1 do
      local x, w = x0 + k, k == 0 and 1 - f or f
      if x >= 0 and x < 16 and w > 0.04 then
        local j = y * 16 + x
        cov[j] = min(1, cov[j] + w)
        if w > 0.3 and Z > zb[j] or zb[j] == -99 then zb[j] = Z col[j] = i end
      end
    end end
  end
  for _, e in ipairs({-2, 2}) do             -- two engines
    local x = floor(e * c + 7 + 0.5)
    local len = 2 + floor(1.4 + 1.4 * sin(t * 23 + e))
    for j = 0, len do
      local q = 1 - j / (len + 1)
      px(x, 13 + j + floor(bob + 0.3), 255 * q, (j == 0 and 230 or 70) * q, (j == 0 and 160 or 190) * q)
    end
  end
  for j = 0, 255 do if cov[j] > 0.08 then
    local v = col[j]
    local C = VC[v]
    local k = cov[j] * min(1, max(0.35, 0.72 + zb[j] * 0.06))
    local h = max(0, 1 - math.abs(VY[v] + VX[v] * 0.6 - sweep) / 1.6) * cov[j]
    px(j % 16, j // 16, min(255, C[1] * k + 200 * h), min(255, C[2] * k + 200 * h), min(255, C[3] * k + 200 * h))
  end end
  ring(t, true)
  local g = t % 5.3
  if g < 0.28 then                           -- glitch: strips jump aside, red and blue come apart
    local seed = floor(t * 14)
    for y = 0, 15 do
      local d = ((y // 3) * 7 + seed * 5) % 5 - 2
      if d ~= 0 then
        local R, G, B = {}, {}, {}
        for x = 0, 15 do R[x], G[x], B[x] = get(x, y) end
        for x = 0, 15 do px(x, y, R[(x + d) % 16], G[x], B[(x - d) % 16]) end
      end
    end
  end
  oled("RUIMTESCHIP", "NEON", "")
end
