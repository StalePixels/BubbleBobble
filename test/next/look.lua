-- A probe of pinesy-harness: presses keys, writes state, and logs variables.
--   BUBBLE_MAP    the link map
--   BUBBLE_LOG    the file to write
--   BUBBLE_KEYS   "TIME:KEY[:FRAMES] ..."
--   BUBBLE_POKES  "TIME:NAME+OFFSET=VALUE ...", hexadecimal but for TIME, or nothing
--   BUBBLE_WATCH  "NAME[:LENGTH] ...", variables in main memory to log twice a second
--   BUBBLE_LUA    a file with more code, which sees all that is here, or nothing
pinesy = ...
m = manager.machine
cpu = m.devices[":maincpu"]
mem = cpu.spaces["program"]
out = assert(io.open(os.getenv("BUBBLE_LOG"), "w"))
at = {}
for l in io.lines(os.getenv("BUBBLE_MAP")) do
    local n, a = l:match("^_(%w[%w_]*)%s+= %$(%x+)")
    if n then at[n] = tonumber(a, 16) & 0xFFFF end
end
local fields = {}
for _, port in pairs(m.ioport.ports) do
    for name, f in pairs(port.fields) do fields[name] = fields[name] or f end
end
local keys, held, pokes, watch = {}, {}, {}, {}
for t, k, n in (os.getenv("BUBBLE_KEYS") or ""):gmatch("([%d.]+):([^:%s]+):?(%d*)") do
    keys[#keys + 1] = { tonumber(t), k, tonumber(n) or 5 }
end
for t, n, o, v in (os.getenv("BUBBLE_POKES") or ""):gmatch("([%d.]+):([%w_]+)%+(%x+)=(%x+)") do
    pokes[#pokes + 1] = { tonumber(t), assert(at[n], n) + tonumber(o, 16), tonumber(v, 16) }
end
for n, l in (os.getenv("BUBBLE_WATCH") or ""):gmatch("([%w_]+):?(%d*)") do
    watch[#watch + 1] = { n, assert(at[n], n), tonumber(l) or 1 }
end
function press(k, frames)
    k = k:gsub("_", " ")
    for name, f in pairs(fields) do
        if name == k or name:sub(1, #k + 1) == k .. " " then f:set_value(1) held[#held + 1] = { f, frames } return end
    end
    out:write("no key ", k, "\n")
end
local last = 0
F = emu.add_machine_frame_notifier(function()
    local t = m.time:as_double()
    for _, p in ipairs(pokes) do
        if t >= p[1] and not p.done then p.done = true mem:write_u8(p[2], p[3]) end
    end
    for i = #held, 1, -1 do
        held[i][2] = held[i][2] - 1
        if held[i][2] < 0 then held[i][1]:clear_value() table.remove(held, i) end
    end
    for _, k in ipairs(keys) do
        if t >= k[1] and not k.done then k.done = true press(k[2], k[3]) end
    end
    if each then each(t) end
    if t - last >= 0.5 then
        last = t
        out:write(string.format("%.1f pc %04x", t, cpu.state["PC"].value))
        for _, w in ipairs(watch) do
            out:write(" ", w[1])
            for i = 0, w[3] - 1 do out:write(string.format(" %02x", mem:read_u8(w[2] + i))) end
        end
        out:write("\n") out:flush()
    end
end)
if os.getenv("BUBBLE_LUA") then assert(loadfile(os.getenv("BUBBLE_LUA"), "t", setmetatable({}, { __index = _ENV, __newindex = _ENV })))() end
