wiring(0)
--@departures UT Utrecht Centraal
-- the next train: when it leaves (white), in how many minutes (amber), and is it on time: a green bar;
-- late: red, one light for each minute; cancelled: a red cross where the minutes were; blue: only the timetable is known
local function next_train()
  local h, m, s = time()
  if not h then return end
  local now, best, wait = h * 3600 + m * 60 + s, nil, 1e9
  for _, d in ipairs(D) do
    local w = (d[1] * 60 - now) % 86400
    if w > 85000 then w = w - 86400 end
    if w > -30 and w < wait then best, wait = d, w end
  end
  return best, wait
end
function draw(t)
  cls()
  local d, w = next_train()
  if not d then                              -- no news (yet): three grey dots
    for i = 0, 2 do local k = 60 + 50 * math.sin(t * 3 - i) px(5 + i * 3, 7, k, k, k) end
    oled("TRAINS", "NO NEWS", "")
    return
  end
  local at, late, off = d[1], d[2], d[3]
  text(string.format("%02d", at // 60), 0, 0, 210, 210, 220)
  text(string.format("%02d", at % 60), 9, 0, 210, 210, 220)
  local k = 0.6 + 0.4 * math.sin(t * 3.14)
  px(7, 1, 160 * k, 160 * k, 170 * k) px(7, 3, 160 * k, 160 * k, 170 * k)
  local mins = math.max(0, w // 60)
  if off then
    for i = 0, 4 do px(5 + i, 7 + i, 255, 0, 0) px(9 - i, 7 + i, 255, 0, 0) end
  else
    local str = tostring(math.min(mins, 999))
    text(str, (17 - #str * 4) // 2, 7, 255, 120, 0)
  end
  for x = 0, 15 do
    for y = 13, 14 do
      if off then px(x, y, 200 * k, 0, 0)
      elseif late < 0 then px(x, y, 0, 40, 130)
      elseif late == 0 then px(x, y, 0, 170, 30)
      elseif x < late then px(x, y, 255, 20, 0)
      else px(x, y, 22, 22, 24) end
    end
  end
  oled(d[4]:upper(), "TRACK " .. d[5], off and "CANCELLED" or late > 0 and "+" .. late .. " MIN" or late < 0 and "TIMETABLE" or "ON TIME")
end
