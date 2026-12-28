-- Measures the pictures of a busy round. test/next/pace.py reads what it writes.
--   BUBBLE_ROUND  the round     BUBBLE_UMBRELLA  the offset of g.umbrella
-- Two players blow all the time, and never die.
local ROUND = tonumber(os.getenv("BUBBLE_ROUND"))
local names = { "tick", "pass", "view_step", "view_sprites", "view_tiles" }
local calls, spent, longest, count = {}, {}, {}, {}
for l in io.lines(os.getenv("BUBBLE_MAP")) do
    for _, n in ipairs(names) do
        local a = l:match("^_" .. n .. "%s+= %$(%x+)")
        if a then calls[tonumber(a, 16) & 0xFFFF] = n spent[n] = 0 longest[n] = 0 count[n] = 0 end
    end
end
local on, was, since, new, missed, run, worst, clock0, time0 = false, nil, 0, 0, 0, 0, 0, 0, 0
local function now() return m.time:as_double() end
local function done()
    if not was then return end
    local d = now() - since
    spent[was] = spent[was] + d
    count[was] = count[was] + 1
    if d > longest[was] then longest[was] = d end
    was = nil
end
keep = {}
keep[1] = mem:install_read_tap(at.sp_far16, at.sp_far16, "far", function()
    if not on or cpu.state["PC"].value ~= at.sp_far16 then return end
    local sp = cpu.state["SP"].value
    done()
    was = calls[mem:read_u16(sp + 2)]
    since = now()
end)
keep[3] = mem:install_write_tap(at.sprites_ready, at.sprites_ready, "ready", function(a, v)
    if v == 0 then return end
    if was == "view_sprites" then done() end
end)
-- _frames goes up once in each interrupt, before the sprites go out.
keep[2] = mem:install_write_tap(at.frames, at.frames, "frame", function()
    if not on then return end
    if mem:read_u8(at.sprites_ready) == 1 then new = new + 1 run = 0
    else missed = missed + 1 run = run + 1 if run > worst then worst = run end end
end)
local set, n = false, 0
each = function(t)
    n = n + 1
    if not set and t > 21 and mem:read_u8(at.g) == 1 then
        set = true
        mem:write_u8(at.g, ROUND - 1)
        mem:write_u8(at.g + tonumber(os.getenv("BUBBLE_UMBRELLA")), 1)
    end
    if not set or t < 30 then return end
    for p = 0, 1 do mem:write_u8(at.players + 9 * p + 2, 9) mem:write_u8(at.players + 9 * p + 4, 3) end
    if n % 10 == 0 then
        press(({ "6", "7", "9" })[math.random(3)], math.random(30)) press("0", 4)
        press(({ "1", "2", "4" })[math.random(3)], math.random(30)) press("5", 4)
    end
    if not on and t > 32 and not over then on = true clock0 = mem:read_u8(at.g) time0 = t end
    if on and t > 50 then
        on = false over = true
        out:write(string.format("pace new %d missed %d longest gap %d\n", new, missed, worst))
        for _, k in ipairs(names) do
            out:write(string.format("pace %-13s mean %6.2f ms, longest %6.2f ms, %d times\n", k, spent[k] / count[k] * 1000, longest[k] * 1000, count[k]))
        end
    end
end
