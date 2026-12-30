-- a plain clock: hours above, minutes below, a dot for the seconds along the middle
local R, G, B = 0, 100, 255
function draw(t)
  cls()
  local h, m, s = time()
  if not h then px(4 + math.floor(t * 3) % 3 * 4, 8, R, G, B) return end
  big(string.format("%02d", h), 2, 0, R, G, B)
  big(string.format("%02d", m), 2, 9, R, G, B)
  px(s * 16 // 60, 7, 0, 40, 110)
end
