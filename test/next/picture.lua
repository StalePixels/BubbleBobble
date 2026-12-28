-- Starts a game in a round and saves what the picture is made of, a few times.
-- test/next/picture.py checks it. look.lua runs this file.
--   BUBBLE_PICTURE  the start of the files' names    BUBBLE_ROUND  the round
local name, ROUND = os.getenv("BUBBLE_PICTURE"), tonumber(os.getenv("BUBBLE_ROUND"))
local set, n, shot = false, 0, 0
local function save(what, a, size)
    local f = assert(io.open(name .. shot .. "-" .. what, "wb"))
    f:write(mem:read_range(a, a + size - 1, 8))
    f:close()
end
local calm = 0
each = function(t)
    if t < 21 then return end
    if not set and mem:read_u8(at.g) == 1 then
        set = true
        mem:write_u8(at.g, ROUND - 1)
        mem:write_u8(at.g + tonumber(os.getenv("BUBBLE_UMBRELLA")), 1)     -- to the next round at once
    end
    n = n + 1
    if n % 9 == 0 then press(({ "6", "7", "9", "0" })[math.random(4)], math.random(20)) end
    if set and t > 32 and n % 150 == 0 and shot < 4 and mem:read_u8(at.g) == ROUND then
        shot = shot + 1
        save("things", at.things, 63) save("bubbles", at.bubbles, 96) save("cells", at.cells, 768) save("items", at.items, 64)
        save("sprites", at.sprites, 280) save("players", at.players, 18)
        pinesy.layer2(name:match("[^/]*$") .. shot)
        m.video:snapshot()
    end
end
