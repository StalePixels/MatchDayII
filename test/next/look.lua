-- Prints the state of a match while the program runs on the emulated Next, once a second: how many passes and
-- how many pictures there were, and how many pictures came late. NEXT_SYMBOLS is a file with "name address section"
-- in each line, from the link map.
local cpu = manager.machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local at = {}
for l in io.lines(os.getenv("NEXT_SYMBOLS")) do
    local n, a = l:match("^_(%S+) (%x+)")
    if n then at[n] = tonumber(a, 16) & 0xFFFF end
end
local function b(n, k) return mem:read_u8(at[n] + (k or 0)) end
local function w(n) return b(n) | b(n, 1) << 8 end
local f, passes, late, turn, was = 0, 0, 0, -1, -1
look = emu.add_machine_frame_notifier(function()
    f = f + 1
    local r = b("rotate")
    if r ~= turn then passes = passes + 1 turn = r end
    local fr = b("frames")
    if fr ~= was and b("seen_frame") ~= fr then late = late + 1 end
    was = fr
    if f % 50 == 0 then
        print(string.format("look %d passes %d late %d frames %d clock %02X zone %d holder %02X cam %X meter %d score %02X %02X PC %04X", f // 50,
            passes, late, fr, b("clock"), b("zone"), b("holder"), w("cam"), b("meter"), b("score"), b("score", 1), cpu.state["PC"].value))
        passes, late = 0, 0
    end
end)
