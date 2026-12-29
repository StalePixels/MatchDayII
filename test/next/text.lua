-- Prints the text on the tilemap at the seconds in NEXT_TEXT, "20,24.5,30", with the state of the sprites.
local mem = manager.machine.devices[":maincpu"].spaces["program"]
local set = " !\"#$/0123456789:=?@ABCDEFGHIJKLMNOPQRSTUVWXYZ"
local chars = { [0] = " ", "a", "b", "v", "$", "/" }
for i = 0, 9 do chars[6 + i] = tostring(i) end
for i = 0, 25 do chars[16 + i] = string.char(65 + i) end
local times = {}
for t in os.getenv("NEXT_TEXT"):gmatch("[%d.]+") do times[#times + 1] = math.floor(tonumber(t) * 50) end
local n = 0
text = emu.add_machine_frame_notifier(function()
    n = n + 1
    for _, t in ipairs(times) do
        if t == n then
            print("text at " .. n / 50)
            for y = 0, 31 do
                local l = ""
                for x = 0, 39 do
                    local c = mem:read_u8(0x4000 + (y * 40 + x) * 2)
                    if c >= 42 and c < 126 then c = (c & 1) == 0 and (c - 42) // 2 or 0 end
                    l = l .. (chars[c] or "*")
                end
                if l:match("%S") then print(string.format("text %2d %s", y, l)) end
            end
        end
    end
end)
