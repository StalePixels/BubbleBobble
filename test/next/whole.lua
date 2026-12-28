-- Writes the state twice in ten frames, for test/next/whole.py. look.lua runs this file.
local n = 0
each = function(t)
    n = n + 1
    if n % 5 > 0 or t < 12 then return end
    out:write(string.format("whole %.1f pc %04x sound_tune %02x round %02x x1 %02x p1 %02x p2 %02x over %02x menu %d\n", t, cpu.state["PC"].value,
        mem:read_u8(at.sound_tune), mem:read_u8(at.g), mem:read_u8(at.things + 2), mem:read_u8(at.things + 4), mem:read_u8(at.things + 11),
        mem:read_u8(at.g + tonumber(os.getenv("BUBBLE_OVER"))), mem:read_u16(at.text) == 0xF967 and 1 or 0))
end
