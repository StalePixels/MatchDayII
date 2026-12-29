-- The computer plays both sides from the 27th second on, and look.lua prints the state.
local pinesy = ...
local ram = emu.item(manager.machine.devices[":ram"].items["0/m_pointer"])
local phys, main = {}, {}
for l in io.lines(os.getenv("NEXT_SYMBOLS")) do
    local v, w = l:match("^_(%S+) (%x+)")
    if v then main[v] = tonumber(w, 16) & 0xFFFF end
    local n, a, s = l:match("^_(%S+) (%x+) BANK_(%d+)$")
    if n then a = tonumber(a, 16) & 0x3FFF phys[n] = 0x40000 + (tonumber(s) * 2 + (a >> 13)) * 0x2000 + (a & 0x1FFF) end
end
local n = 0
play = emu.add_machine_frame_notifier(function()
    n = n + 1
    if n > 1350 and n < 1400 then
        local m = manager.machine.devices[":maincpu"].spaces["program"]
        m:write_u8(main.control, 255) m:write_u8(main.control + 1, 255)
    end
    if n > 1350 then ram:write(phys.mode_a, 0) ram:write(phys.mode_b, 0) end
end)
dofile((debug.getinfo(1, "S").source:sub(2):gsub("play.lua$", "look.lua")))
