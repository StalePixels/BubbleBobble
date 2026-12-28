-- Runs the original in a +3 in MAME and writes its state at the start of each
-- pass of its main loop. test/rules/run.py starts it.
--   BUBBLE_LOG  the file to write    BUBBLE_ROUND  the first round
--   BUBBLE_TWO  1: two players       BUBBLE_PASSES how many passes
--   BUBBLE_ITEM  a special item, in hexadecimal, that comes to player 1 after a second
--   BUBBLE_POKES "ADDRESS=VALUE ..." in hexadecimal, at the start of the round
local env = os.getenv
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local out = assert(io.open(env("BUBBLE_LOG"), "wb"))
local ROUND, TWO, PASSES = tonumber(env("BUBBLE_ROUND")), env("BUBBLE_TWO") == "1", tonumber(env("BUBBLE_PASSES"))
local RANGES = { { 0x5800, 0x5B13 }, { 0x7300, 0x7480 }, { 0x7E00, 0x7EFF }, { 0x8300, 0x830F }, { 0x8600, 0x872F },
    { 0x8A62, 0x8A78 }, { 0x8B9F, 0x8BA2 }, { 0x8CAE, 0x8CB0 }, { 0x8DB0, 0x8DC0 }, { 0x8E38, 0x8F40 },
    { 0x9040, 0x925A }, { 0x9600, 0x9643 }, { 0x9AE7, 0x9AF8 }, { 0x9DD8, 0x9F70 }, { 0xA098, 0xA0A0 },
    { 0xA158, 0xA270 }, { 0xA37C, 0xA37C }, { 0xA82C, 0xA89A }, { 0xA8DB, 0xA8DC }, { 0xAA00, 0xAA66 }, { 0xB54B, 0xB572 },
    { 0xB600, 0xB614 }, { 0xB62C, 0xB660 }, { 0xF800, 0xFAFF }, { 0xFD80, 0xFDED }, { 0xFDEE, 0xFF4F }, { 0xFFE0, 0xFFFF } }

local seed = 0xACE1 + ROUND
local function lfsr()
    local bit = seed & 1
    seed = seed >> 1
    if bit == 1 then seed = seed ~ 0xB400 end
    return seed & 0xFF
end
-- The keys are chosen with another one, so that each run plays another game.
local kseed = 0x1234 + ROUND * 77 + (TWO and 1 or 0)
local function krnd(n)
    for _ = 1, 5 do
        local bit = kseed & 1
        kseed = kseed >> 1
        if bit == 1 then kseed = kseed ~ 0xB400 end
    end
    return kseed % n
end

local LINE = { { 4, 16 }, { 4, 8 }, { 4, 2 }, { 4, 1 }, { 3, 1 }, { 3, 2 }, { 3, 8 }, { 3, 16 } }
-- player 1: 6 7 9 0. Player 2: 1 2 4 5. Both: left, right, jump, bubble.
local function key(line, mask, down)
    for _, f in pairs(m.ioport.ports[":LINE" .. line].fields) do
        if f.mask == mask then if down then f:set_value(1) else f:clear_value() end end
    end
end
local held, left, mood = { 0, 0 }, { 0, 0 }, { 0, 0 }
-- The nearest monster in a bubble, or bubble, or monster: its place.
local function goal(x, y)
    local best, gx, gy = 1000, nil, nil
    local function see(a, bonus)
        local bx, by = mem:read_u8(a + 5), mem:read_u8(a + 6)
        local d = math.abs(bx - x) + 2 * math.abs(by - y) + bonus
        if d < best then best, gx, gy = d, bx, by end
    end
    for i = 0, 11 do
        local a = 0xFED8 + 10 * i
        if mem:read_u8(a + 7) & 0x84 == 0x84 then
            local kind = mem:read_u8(a + 9)
            if kind > 0 then see(a, -150) end
        end
    end
    for i = 0, 6 do
        local a = 0xFD94 + 10 * i
        if mem:read_u8(a + 7) & 0x88 == 0x80 then see(a, 0) end
    end
    return gx, gy
end
local function choose()
    for p = 1, TWO and 2 or 1 do       -- the keys of player 2 are also those to join
        if left[p] == 0 then
            mood[p] = krnd(4)           -- 0: by chance, else after something
            local k = krnd(10)
            left[p] = 4 + krnd(40)
            held[p] = k < 4 and 8 or k < 8 and 4 or 0
            if krnd(3) == 0 then held[p] = held[p] | 2 end
        end
        left[p] = left[p] - 1
        local a = 0xFD80 + 10 * (p - 1)
        local x, y = mem:read_u8(a + 5), mem:read_u8(a + 6)
        local gx, gy = goal(x, y)
        if mood[p] > 0 and gx then
            held[p] = held[p] & 1
            if gx + 4 < x then held[p] = held[p] | 8 elseif gx > x + 4 then held[p] = held[p] | 4 end
            if gy < y and krnd(3) > 0 then held[p] = held[p] | 2 end
        end
        if krnd(4) == 0 then held[p] = held[p] ~ 1 end
        if krnd(12) == 0 then held[p] = held[p] ~ 2 end
        for n, bit in ipairs { 8, 4, 2, 1 } do
            local l = LINE[(p - 1) * 4 + n]
            key(l[1], l[2], held[p] & bit ~= 0)
        end
    end
end

local frame, passes, irqs, frozen, started = 0, 0, 0, 0, false
local taps = {}
local function at(a, f) taps[#taps + 1] = mem:install_read_tap(a, a, "t" .. a, f) end

local ITEM = tonumber(env("BUBBLE_ITEM") or "", 16)
local function record()
    if ITEM and mem:read_u16(0x8DB6) == 50 then
        mem:write_u8(0x9603, mem:read_u8(0xFD85) & 0xF0 | ITEM)
        mem:write_u8(0x9604, mem:read_u8(0xFD86) & 0xF8 | 1)
    end
    out:write(string.pack("<BBBBBB", irqs, frozen, held[1], held[2], seed & 0xFF, seed >> 8))
    for _, r in ipairs(RANGES) do out:write(mem:read_range(r[1], r[2], 8)) end
    irqs, frozen = 0, 0
    passes = passes + 1
    if passes >= PASSES then out:close() m:exit() passes = -1e9 end
    choose()
end

local function patch()
    -- The main loop waits for an interrupt at its start.
    for i, b in ipairs { 0xFB, 0x76, 0x3A, 0xC9, 0xFE, 0xB7, 0xC0, 0xC3, 0x12, 0x8D } do mem:write_u8(0x9650 + i - 1, b) end
    for i, b in ipairs { 0xC3, 0x50, 0x96 } do mem:write_u8(0x8D0C + i - 1, b) end
    mem:write_u8(0x8CB1, 0xC9)      -- no sounds that take time
    mem:write_u8(0x8FAE, 0xC9)
    -- "Hurry up" without its text: the skull's start only.
    for i, b in ipairs { 0xB7, 0xCA, 0x1A, 0x91, 0xC9 } do mem:write_u8(0x90DA + i - 1, b) end
    mem:write_u8(0x8E05, 0xC9)      -- no wait for the end of a tune
    -- A player above the screen gets its colours from the variables of BASIC.
    -- The new game has no such place.
    for a = 0x5C00, 0x5C70 do mem:write_u8(a, 0) end
    -- When player 1 stands in fire, the original looks for player 2's cell in the
    -- ROM. The new game looks in the right place.
    at(0x934D, function() cpu.state["BC2"].value = 0x5800 end)
    -- For a bubble that the flood or the earthquake bursts, the original looks for
    -- neighbours in the ROM, and gives them to one of the players. Here it finds
    -- none, as the new game does.
    at(0xB777, function()
        if cpu.state["PC"].value == 0xB777 and cpu.state["HL"].value < 0x4000 then cpu.state["HL"].value = 0x5C21 end
    end)
    -- The interrupt counts these two bytes of code down to 0 in the first 8
    -- seconds after the start. Until then the test for the boss is always true.
    mem:write_u16(0xA98F, 0)
    -- A halted Z80 reads the byte after the HALT again and again.
    local woken = false
    at(0x9651, function() woken = false end)
    at(0x9652, function() if started and woken then woken = false record() end end)
    at(0x8D72, function()
        irqs = irqs + 1
        woken = true
        if mem:read_u8(0xFEC4) == 0 and mem:read_u8(0xFEC5) == 0 then frozen = frozen + 1 end
    end)
    -- The numbers from the refresh register.
    for a = 0x7E00, 0xBFFF do
        if mem:read_u8(a) == 0xED and mem:read_u8(a + 1) == 0x5F then
            at(a + 2, function() if cpu.state["PC"].value == a + 2 then cpu.state["A"].value = lfsr() end end)
        end
    end
    -- A pass can be longer than a frame. Its interrupts are off, but for where
    -- it waits for one, so that nothing moves in the middle of it.
    local function on(v) cpu.state["IFF1"].value = v cpu.state["IFF2"].value = v end
    for _, a in ipairs { 0x8DA0, 0x7EC2, 0x881C, 0x8880, 0x891D, 0x8974, 0x899C, 0x8C4C, 0x8CCA, 0x8E28, 0x8E74, 0x8F19, 0x8F77, 0x9009, 0x9035, 0x917A, 0x91D9, 0x92B9, 0x93D3, 0x94D8, 0x970E, 0x9F0D, 0xA10E, 0xA119, 0xA11F, 0xA125, 0xA9D6 } do
        mem:write_u8(a, 0)          -- EI
    end
    for _, a in ipairs { 0x7EC3, 0x8CFB, 0x91D4, 0x9887, 0xA11A, 0xA120, 0x9651 } do
        at(a, function() if cpu.state["PC"].value == a then on(1) end end)
    end
end

sub = emu.add_machine_frame_notifier(function()
    frame = frame + 1
    if frame == 120 then key(6, 1, true) elseif frame == 128 then key(6, 1, false) end
    for _, f in ipairs { 1000, 1060 } do
        if frame == f then key(3, 2, true) elseif frame == f + 8 then key(3, 2, false) end
    end
    if frame == 1490 then
        patch()
        at(0x97F8, function()
            if started then return end
            started = true
            mem:write_u8(0x8609, ROUND - 1)
            for p = 0, 1 do mem:write_u8(0xFDDC + 10 * p, 9) end
            for a, v in (env("BUBBLE_POKES") or ""):gmatch("(%x+)=(%x+)") do mem:write_u8(tonumber(a, 16), tonumber(v, 16)) end
        end)
        key(3, TWO and 2 or 1, true)
    elseif frame == 1498 then key(3, TWO and 2 or 1, false) end
end)
