local LOG_PATH = "tas_log.txt"
local FULL_SPEED = 1000

local out = assert(io.open(LOG_PATH, "w"))
local byte, word = mainmemory.read_u8, mainmemory.read_u16_le

local function pad()
  return byte(0x1F63) == 0 and word(0x00A8) or 0
end

local function on(address, run)
  event.onmemoryexecute(run, address)
end

on(0x008000, function() out:write("R\n") end)
on(0x7E2027, function()
  out:write(string.format("N %d\n", byte(0x09CE) + byte(0x09D0)))
end)
on(0x7E24D5, function() out:write(string.format("I %d\n", byte(0x09CE))) end)
on(0x7E2621, function() out:write(string.format("P %04X\n", pad())) end)
on(0x008108, function()
  out:write(string.format("S %04X %02X %02X%02X%02X%02X %04X %04X\n", word(0x09D6), byte(0x1FAE),
    byte(0x00D0), byte(0x00D1), byte(0x00D2), byte(0x00D3), word(0x09DD), word(0x09E0)))
end)
on(0x008189, function() out:write("C\n") end)
on(0x00818F, function() out:write("Y\n") end)

client.speedmode(FULL_SPEED)

while true do
  emu.frameadvance()
  out:write(string.format("F %d\n", emu.framecount()))
  out:flush()
end
