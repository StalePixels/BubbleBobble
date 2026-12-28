-- Runs the original's player, one call after the other, and logs what it writes.
--
-- OUT      the log. A line for each frame: "ended reg=value reg=value ...", in hexadecimal.
-- TUNES    "number:frames ..." one after the other
-- FAST     1: the speed of HURRY UP
-- EFFECTS  1: logs the beeper's edges in place of the tunes: "name time level"
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, io_ = cpu.spaces["program"], cpu.spaces["io"]
local out = assert(io.open(os.getenv("OUT"), "w"))
local STUB, SP, MARK, ASK = 0x4000, 0x57F0, 0x5000, 0x5001

local plan = {}
for n, f in (os.getenv("TUNES") or ""):gmatch("(%d+):(%d+)") do plan[#plan + 1] = {tonumber(n), tonumber(f)} end

local function key(line, mask, down)
    for _, f in pairs(m.ioport.ports[":LINE" .. line].fields) do
        if f.mask == mask then f:set_value(down and 1 or 0) end
    end
end

local function finish(text)
    if text then out:write("ERROR " .. text .. "\n") end
    out:write("end\n")
    out:close()
    out = nil
    m:exit()
end

local ready
local running, reg, writes, left = false, 0, {}, 0
local name, start

local function put(a, bytes) for i, b in ipairs(bytes) do mem:write_u8(a + i - 1, b) end end
local function go()
    cpu.state["IFF1"].value = 0
    cpu.state["IFF2"].value = 0
    cpu.state["SP"].value = SP
    cpu.state["PC"].value = STUB
    running = true
end

-- Tunes: page the music in, clear what an earlier tune left in the player, then for ever: start a
-- tune when ASK has one, call the interrupt's own routine, and mark the frame with its result.
local function tunes()
    put(STUB + 0x80, {0x3A, 0xE7, 0x9A, 0xF6, 0x01, 0x01, 0xFD, 0x7F, 0xED, 0x79, 0xC9})     -- bank 1 in
    put(STUB + 0x90, {0x3A, 0xE7, 0x9A, 0x01, 0xFD, 0x7F, 0xED, 0x79, 0xC9})                 -- bank 1 out
    put(STUB, {
        0xF3, 0xCD, 0x80, 0x40, 0xAF,
        0x32, 0xA9, 0xCF, 0x32, 0x49, 0xD0, 0x32, 0xE9, 0xD0, 0x32, 0xFF, 0xCF, 0x32, 0x9F, 0xD0, 0x32, 0x3F, 0xD1,
        0xCD, 0x90, 0x40,
        0x3A, 0x01, 0x50, 0xB7, 0x28, 0x13, 0x32, 0xD4, 0xFE,           -- a tune that ASK has
        0xCD, 0x80, 0x40, 0x3A, 0x01, 0x50, 0xCD, 0x67, 0xD1, 0xCD, 0x90, 0x40,
        0xAF, 0x32, 0x01, 0x50,
        0xCD, 0xC4, 0x8D, 0x32, 0x00, 0x50, 0x18, 0xDF,                 -- a frame
    })
    mem:write_u8(0x8DE0, 2)
    mem:write_u8(0x8DB7, 0)
    mem:write_u8(0x904D, os.getenv("FAST") == "1" and 1 or 0)
    mem:write_u8(ASK, plan[1][1])
    left = plan[1][2]
    go()
end

-- Effects: each routine is called once, and the stub waits in a loop after it.
local calls = {}
local function call(what, address, setup) calls[#calls + 1] = {what, address, setup} end
local function next_call()
    local c = table.remove(calls, 1)
    if not c then return finish() end
    name = c[1]
    if c[3] then c[3]() end
    put(STUB, {0xF3, 0xCD, c[2] & 255, c[2] >> 8, 0x32, 0x00, 0x50, 0x18, 0xFE})
    go()
end

local function effects()
    call("item", 0x8CB1, function() cpu.state["BC"].value = 0x28; cpu.state["IX"].value = 0x9000 end)
    for phase = 1, 32 do
        call(string.format("jump%02d", phase), 0x8FAE, function()
            mem:write_u8(0xFDDA, 0)
            mem:write_u8(0xFD87, 0x80)
            mem:write_u8(0xFD89, phase)
            cpu.state["HL"].value = 0xFDDA
        end)
    end
    next_call()
end

keep = {}
keep[1] = io_:install_write_tap(0, 0xFFFF, "ports", function(o, d)
    if not running or not out then return end
    if name then
        if o & 1 == 0 then out:write(string.format("%s %.0f %d\n", name, m.time:as_double() * 3546900, d >> 4 & 1)) end
    elseif o == 0xFFFD then reg = d
    elseif o == 0xBFFD then writes[#writes + 1] = string.format("%x=%02x", reg, d) end
end)
keep[2] = mem:install_write_tap(MARK, MARK, "frame", function(o, d)
    if not running or not out then return end
    if name then ready = true return end
    out:write(d, #writes > 0 and " " or "", table.concat(writes, " "), "\n")
    writes = {}
    left = left - 1
    if left == 0 then
        table.remove(plan, 1)
        if not plan[1] then return finish() end
        mem:write_u8(ASK, plan[1][1])
        left = plan[1][2]
    end
end)

-- The title's tune starts when the start-up is over. Then the test takes the machine.
local titled = false
keep[3] = mem:install_write_tap(0xFED4, 0xFED4, "title", function(o, d)
    if d == 5 and cpu.state["CURPC"].value == 0x8E0E then titled = true end
end)

local n = 0
keep[4] = emu.add_machine_frame_notifier(function()
    if not out then return end
    n = n + 1
    -- ENTER starts the disk. The two questions of the original's start-up get the answer 2.
    if n == 120 then key(6, 1, true) elseif n == 130 then key(6, 1, false) end
    if n == 1000 or n == 1060 then key(3, 2, true) elseif n == 1008 or n == 1068 then key(3, 2, false) end
    if titled then
        titled = false
        if os.getenv("EFFECTS") == "1" then effects() else tunes() end
    elseif ready then
        ready = false
        next_call()
    elseif n == 3000 and not running then
        finish("the original did not start")
    end
end)
