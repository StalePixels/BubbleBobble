-- Logs the sound of the test program. OUT is the log, MAP the link map, MEMORY
-- the original's 64K. A line for each frame: "time chip.reg=value ...", and a
-- line "case" before each case.
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, io_ = cpu.spaces["program"], cpu.spaces["io"]
local out = assert(io.open(os.getenv("OUT"), "w"))
local at = {}
for line in io.lines(os.getenv("MAP")) do
    local name, value = line:match("^(%S+)%s*=%s*%$(%x+) ; addr")
    if name then at[name] = tonumber(value, 16) & 0xFFFF end
end

local BEGIN, DONE, CASE, END, WAITS = 0x41, 0x42, 0x43, 0x45, 0x5A
local chip, reg, writes, start, on = 0xFF, 0, {}, 0, false

local function load()
    local f = assert(io.open(os.getenv("MEMORY"), "rb"))
    local data = f:read("a")
    f:close()
    local ram = emu.item(m.devices[":ram"].items["0/m_pointer"])
    for a = 0x6000, 0xFFFF do ram:write(0x40000 + 48 * 0x2000 + a - 0x6000, data:byte(a + 1)) end
end

local function watch()
    tap = io_:install_write_tap(0, 0xFFFF, "ports", function(o, d)
        if o == 0xFFFD then
            if d >= 0xFC then chip = d else reg = d end
        elseif o == 0xBFFD and on then
            writes[#writes + 1] = string.format("%d.%x=%02x", 0xFF - chip, reg, d)
        end
        if o & 1 ~= 0 then return end
        if d == BEGIN then
            start, writes, on = m.time, {}, true
        elseif d == DONE and on then
            on = false
            out:write(string.format("%.0f %s\n", (m.time - start):as_double() * 28e6, table.concat(writes, " ")))
        elseif d == CASE then
            out:write("case\n")
        elseif d == END then
            out:write("end\n")
            out:close()
            m:exit()
        end
    end)
end

-- The resets of the start-up take the taps away, so the log starts with the program.
local waiting = true
notifier = emu.add_machine_frame_notifier(function()
    local pc = cpu.state["PC"].value
    if waiting and pc >= 0x8000 and pc < 0xC000 and mem:read_u8(at._loaded) == WAITS then
        waiting = false
        load()
        watch()
        mem:write_u8(at._loaded, 1)
    end
end)
