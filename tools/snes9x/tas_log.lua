local LOG_PATH = "tas_log.txt"

local out = assert(io.open(LOG_PATH, "w"))
local byte, word = memory.readbyte, memory.readword

local function pad()
  return AND(word(0x7E1F63), 0xFF) == 0 and word(0x7E00A8) or 0
end

memory.registerexec(0x008000, function() out:write("R\n") end)
memory.registerexec(0x7E2027, function()
  out:write(string.format("N %d\n", byte(0x7E09CE) + byte(0x7E09D0)))
end)
memory.registerexec(0x7E24D5, function() out:write("I ", byte(0x7E09CE), "\n") end)
memory.registerexec(0x7E2621, function() out:write(string.format("P %04X\n", pad())) end)
memory.registerexec(0x008108, function()
  out:write(string.format("S %04X %02X %02X%02X%02X%02X %04X %04X\n", word(0x7E09D6), byte(0x7E1FAE),
    byte(0x7E00D0), byte(0x7E00D1), byte(0x7E00D2), byte(0x7E00D3), word(0x7E09DD), word(0x7E09E0)))
end)
memory.registerexec(0x008189, function() out:write("C\n") end)
memory.registerexec(0x00818F, function() out:write("Y\n") end)

emu.registerafter(function()
  out:write("F ", snes9x.framecount(), "\n")
  out:flush()
end)

snes9x.speedmode("maximum")
