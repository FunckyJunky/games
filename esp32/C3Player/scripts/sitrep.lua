wiring(0)
--@work
-- one column for each project Claude works on: amber moving up = busy, blue breathing = waits for you, green = done, grey = quiet
function draw(t)
  cls()
  local n, c = #W, {0, 0, 0}
  local x0 = (17 - n * 3) // 2
  for i, st in ipairs(W) do
    if st > 0 then c[st] = c[st] + 1 end
    for y = 0, 15 do
      local r, g, b = 0, 0, 0
      if st == 1 then
        local k = 0.25 + 0.75 * math.max(0, math.sin(y * 0.55 + t * 3 + i)) ^ 2
        r, g = 255 * k, 105 * k
      elseif st == 2 then
        local k = 0.2 + 0.8 * (0.5 + 0.5 * math.sin(t * 3.5)) ^ 2
        g, b = 60 * k, 255 * k
      elseif st == 3 then g, b = 150, 25
      elseif y > 11 then r, g, b = 50, 50, 54 end
      for x = 0, 1 do px(x0 + (i - 1) * 3 + x, y, r, g, b) end
    end
  end
  if n == 0 then for i = 0, 2 do px(5 + i * 3, 8, 50, 50, 54) end end
  oled(c[1] .. " BUSY", c[2] .. " WAITS FOR YOU", c[3] .. " DONE")
end
