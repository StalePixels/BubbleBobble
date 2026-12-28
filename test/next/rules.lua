-- Writes each call of the rules, with the state before it and the random numbers.
-- test/next/rules.py replays them on this computer. look.lua runs this file.
--   BUBBLE_CALLS  the file to write     BUBBLE_ROUND  the round to start with
local file = assert(io.open(os.getenv("BUBBLE_CALLS"), "wb"))
local ROUND = tonumber(os.getenv("BUBBLE_ROUND"))
local names = { "tick", "pass", "pass_end", "hurry_done", "letters_done", "join", "round_number", "round_start", "game_start" }
local calls = {}
for l in io.lines(os.getenv("BUBBLE_MAP")) do
    for i, n in ipairs(names) do
        local a = l:match("^_" .. n .. "%s+= %$(%x+)")
        if a then calls[tonumber(a, 16) & 0xFFFF] = i end
    end
end
local state = { { "things", 63 }, { "players", 18 }, { "bubbles", 96 }, { "shots", 14 }, { "bolts", 14 }, { "skull", 7 },
    { "items", 64 }, { "cells", 768 }, { "attr", 768 }, { "g", tonumber(os.getenv("BUBBLE_G")) }, { "keys", 2 } }
local randoms = {}
local started
keep = {}
keep[1] = mem:install_read_tap(at.sp_far16, at.sp_far16, "far", function()
    if cpu.state["PC"].value ~= at.sp_far16 then return end
    local sp = cpu.state["SP"].value
    local i = calls[mem:read_u16(sp + 2)]
    if not i or (mem:read_u8(sp + 4) ~= 32 and mem:read_u8(sp + 4) ~= 36) then return end
    if names[i] == "game_start" and not started then started = true end
    if not started then return end
    if names[i] == "round_number" and mem:read_u8(at.g) == 0 then mem:write_u8(at.g, ROUND - 1) end
    file:write(string.pack("<BB", i, #randoms))
    for _, v in ipairs(randoms) do file:write(string.char(v)) end
    randoms = {}
    for _, s in ipairs(state) do file:write(mem:read_range(at[s[1]], at[s[1]] + s[2] - 1, 8)) end
end)
-- The random numbers: L at the end of rnd_r. The code is there when a game starts.
local function watch_random()
    local last = at.rnd_r
    while mem:read_u8(last) ~= 0xC9 do last = last + 1 end
    keep[2] = mem:install_read_tap(last, last, "rnd", function()
        if cpu.state["PC"].value == last then randoms[#randoms + 1] = cpu.state["HL"].value & 255 end
    end)
end
-- Keys by chance, after the menus.
local n = 0
each = function(t)
    if t > 16 and not keep[2] then watch_random() end
    n = n + 1
    if not started or n % 7 > 0 then return end
    local k = { "6", "7", "9", "0", "1", "2", "4", "5" }
    for _ = 1, 3 do press(k[math.random(8)], math.random(30)) end
end
