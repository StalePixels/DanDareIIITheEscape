-- Runs in the Next, as a probe of pinesy-harness. next.py starts it.
--   DARE_MAP    the link map of the NEX
--   DARE_PLAN   a Lua file that returns { keys = {{from, to, "a"}, ...}, pokes = {{time, "name", offset, value}, ...},
--               snaps = {time, ...}, watch = {"name", ...} }. Times are seconds from the start of main's own code.
--   DARE_LOG    the file to write: one line a pass, and what is watched
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local plan = dofile(os.getenv("DARE_PLAN"))
local out = assert(io.open(os.getenv("DARE_LOG"), "w"))
out:setvbuf("no")
local at = {}
for l in io.lines(os.getenv("DARE_MAP")) do
    local n, a = l:match("^_(%w[%w_]*)%s+= %$(%x+)")
    if n then at[n] = tonumber(a, 16) end
end
-- main memory, or PAGE_WORLD at 0
local function get(n, o) return mem:read_u8((at[n] & 0xffff) + (o or 0)) end
local function word(n, o) return get(n, o) | get(n, (o or 0) + 1) << 8 end
-- With `play` in the plan, FIRE is tapped until the first pass, and times count from there.
local start, base
local function now() return m.time:as_double() - (plan.play and (base or 1e9) or start or 0) end

local K = { q = { 0xfb, 1 }, a = { 0xfd, 1 }, o = { 0xdf, 2 }, p = { 0xdf, 1 }, m = { 0x7f, 4 }, h = { 0xbf, 16 }, space = { 0x7f, 1 },
    caps = { 0xfe, 1 }, enter = { 0xbf, 1 }, f = { 0xfd, 8 }, d = { 0xfd, 4 }, c = { 0xfe, 8 }, b = { 0x7f, 16 }, e = { 0xfb, 4 },
    ["1"] = { 0xf7, 1 }, ["2"] = { 0xf7, 2 }, ["3"] = { 0xf7, 4 }, ["4"] = { 0xf7, 8 }, ["5"] = { 0xf7, 16 }, ["6"] = { 0xef, 16 },
    ["7"] = { 0xef, 8 }, ["8"] = { 0xef, 4 }, ["9"] = { 0xef, 2 }, ["0"] = { 0xef, 1 } }
port_tap = ports:install_read_tap(0x00fe, 0xfffe, "keys", function(a, v)
    if a & 0xff ~= 0xfe or not start then return end
    local t, bits, high = now(), 0, a >> 8
    if plan.title and get("tune_on") == 1 then return v | 0x1f end
    if (plan.play or plan.title) and not base then
        t = (m.time:as_double() - start) % 1.2
        if t < 0.15 and ~high & 0x80 ~= 0 then return (v | 0x1f) & ~4 end
        return v | 0x1f
    end
    for _, k in ipairs(plan.keys or {}) do
        if t >= k[1] and t < k[2] then
            local row = K[k[3]]
            if (~high & ~row[1] & 0xff) ~= 0 then bits = bits | row[2] end
        end
    end
    return (v | 0x1f) & ~bits
end)

-- the start: the first write to `facing` comes when everything is loaded
start_tap = mem:install_write_tap(at.facing & 0xffff, at.facing & 0xffff, "start", function(a, v)
    if not start and v == 1 and m.time:as_double() > 7.5 then
        start = m.time:as_double()
        print("harness: start " .. start)
    end
end)

-- With `force`, a file of keys, one byte a pass, and `seed`: the rules get these, and the state before each pass goes to
-- NAME.state. replay.c writes the same on a computer.
if plan.force then
    local f = assert(io.open(plan.force, "rb"))
    local forced, n = f:read("a"), 0
    f:close()
    local o = assert(io.open(os.getenv("DARE_LOG"):gsub("%.log$", ".state"), "wb"))
    local names = { { "seed", 2 }, { "px", 1 }, { "py", 1 }, { "pose", 1 }, { "clock", 1 }, { "dying", 1 }, { "safe", 1 }, { "lives", 1 },
        { "ammo", 1 }, { "energy", 1 }, { "fuel_tens", 1 }, { "fuel_units", 1 }, { "fuel_change", 2 }, { "score", 2 }, { "power", 2 },
        { "pending", 1 }, { "charge", 1 }, { "damage", 1 }, { "boom_time", 1 }, { "weapon", 1 }, { "here", 1 }, { "chance", 1 },
        { "bubbles", 18 }, { "puffs", 48 }, { "things", 352 } }
    local k = at.keys & 0xffff
    keys_tap = mem:install_write_tap(k, k, "forced", function(a, v)
        if not start or get("lives") == 0 then return end
        if n == 0 then
            mem:write_u8(at.seed & 0xffff, plan.seed & 255)
            mem:write_u8((at.seed & 0xffff) + 1, plan.seed >> 8)
        end
        if n >= #forced then m:exit() return end
        for _, x in ipairs(names) do
            for i = 0, x[2] - 1 do o:write(string.char(get(x[1], i))) end
        end
        n = n + 1
        return forced:byte(n)
    end)
end

local pass, worst, made, late, most, sent = 0, 0, 0, 0, 0, 0
local c = at.clock & 0xffff
clock_tap = mem:install_write_tap(c, c, "clock", function(a, v)
    if not start then return end
    if not base then
        if v ~= 1 then return end
        base = m.time:as_double()
        print("harness: play " .. base)
    end
    pass = pass + 1
    out:write(string.format("%.4f pass %d clock %d at %d,%d pose %d dying %d energy %d fuel %d,%d ammo %d weapon %d power %d score %d lives %d made %d late %d sprites %d sent %d",
        now(), pass, v, get("px"), get("py"), get("pose"), get("dying"), get("energy"), get("fuel_tens"), get("fuel_units"), get("ammo"),
        get("weapon"), word("power"), word("score"), get("lives"), word("pictures_made"), word("pictures_late"), most, sent))
    most, sent = 0, 0
    for _, n in ipairs(plan.watch or {}) do out:write(" " .. n .. " " .. get(n)) end
    out:write("\n")
end)
if at.sprites_used then
    local u = at.pictures_made & 0xffff
    made_tap = mem:install_write_tap(u, u, "made", function()
        if not base then return end
        most = math.max(most, get("sprites_used"))
        sent = math.max(sent, get("patterns_sent"))
    end)
end

-- With `parts`, the time of each request to a bank, in lines of 28 MHz: 1824 T-states.
if plan.parts then
    local sums, last, count, longest = {}, nil, {}, {}
    local function part(name)
        return function()
            if not base then return end
            local t = m.time:as_double()
            if last then
                local d = (t - last[2]) * 28e6 / 1824
                sums[last[1]] = (sums[last[1]] or 0) + d
                count[last[1]] = (count[last[1]] or 0) + 1
                longest[last[1]] = math.max(longest[last[1]] or 0, d)
            end
            local n = name
            if n ~= "frame_next" then
                -- the request is at SP + 2
                n = n .. " " .. mem:read_u8(cpu.state["SP"].value + 2)
            end
            last = { n, t }
        end
    end
    parts_tap = {}
    for _, n in ipairs { "rules", "view", "flow", "frame_next" } do
        local a = at[n] & 0xffff
        local f = part(n)
        parts_tap[n] = mem:install_read_tap(a, a, n, function() if cpu.state["PC"].value == a then f() end end)
    end
    -- functions in the bank of the view (plan.parts_in = {"cells_move", ...}): marks inside a request
    for _, n in ipairs(plan.parts_in or {}) do
        local a = at[n] & 0xffff
        parts_tap[n] = mem:install_read_tap(a, a, n, function()
            if cpu.state["PC"].value == a and base and last and last[1]:sub(1, 5) == "view " then
                local t = m.time:as_double()
                local k = last[1] .. " > " .. n
                local d = (t - last[2]) * 28e6 / 1824
                sums[k] = (sums[k] or 0) + d
                count[k] = (count[k] or 0) + 1
                longest[k] = math.max(longest[k] or 0, d)
            end
        end)
    end
    parts_print = function()
        for n, v in pairs(sums) do
            out:write(string.format("part %s: %.0f lines, longest %.0f, %d times\n", n, v / count[n], longest[n], count[n]))
        end
    end
end

-- With `hz60`, the video goes to 60 Hz before the program starts.
if plan.hz60 then
    local set = false
    hz_tap = emu.add_machine_frame_notifier(function()
        if set or m.time:as_double() < 7.2 then return end
        set = true
        local was = ports:read_u8(0x243b)
        ports:write_u8(0x243b, 5)
        ports:write_u8(0x253b, ports:read_u8(0x253b) | 4)
        ports:write_u8(0x243b, was)
    end)
end

-- With `ay`, each write to the registers of the three AYs, with its time.
if plan.ay then
    local f = assert(io.open(os.getenv("DARE_LOG"):gsub("%.log$", ".ay"), "w"))
    local chip, reg = 0, 0
    ay_tap = ports:install_write_tap(0x0000, 0xffff, "ay", function(a, v)
        if a == 0xfffd then
            if v >= 0x80 then chip = 3 - (v & 3) else reg = v end
        elseif a == 0xbffd then
            f:write(string.format("%.5f %d %d %d\n", m.time:as_double(), chip, reg, v))
        end
    end)
end

-- With `sprites`, sprite memory as the ports fill it: 16K of patterns and 128 x 5 attributes, written at each time in it.
if plan.sprites then
    local patterns, attributes, to, slot, byte = {}, {}, 0, 0, 0
    for i = 0, 16383 do patterns[i] = 0 end
    for i = 0, 639 do attributes[i] = 0 end
    sprite_tap = ports:install_write_tap(0x0000, 0xffff, "sprites", function(a, v)
        if a == 0x303b then
            to, slot, byte = (v & 0x3f) << 8 | (v & 0x80), v & 0x7f, 0
        elseif a & 0xff == 0x5b then
            patterns[to] = v
            to = (to + 1) & 0x3fff
        elseif a & 0xff == 0x57 then
            attributes[slot * 5 + byte] = v
            byte = byte + 1
            if byte == 5 or (byte == 4 and attributes[slot * 5 + 3] & 0x40 == 0) then
                byte, slot = 0, (slot + 1) & 0x7f
            end
        end
    end)
    local f = assert(io.open(os.getenv("DARE_LOG"):gsub("%.log$", ".sprites"), "wb"))
    sprites_write = function()
        local t = {}
        for i = 0, 16383 do t[#t + 1] = string.char(patterns[i]) end
        for i = 0, 639 do t[#t + 1] = string.char(attributes[i]) end
        f:write(table.concat(t))
        f:flush()
    end
end

local snaps, pokes = plan.snaps or {}, plan.pokes or {}
local frame = 0
frame_tap = emu.add_machine_frame_notifier(function()
    frame = frame + 1
    if frame % 250 == 0 then
        out:write(string.format("time %.1f pc %04x page %02x\n", m.time:as_double(), cpu.state["PC"].value, mem:read_u8(0xc000)))
    end
    if not start then return end
    local t = now()
    for i, s in ipairs(plan.sprites or {}) do
        if s and t >= s then
            plan.sprites[i] = false
            sprites_write()
        end
    end
    for i, s in ipairs(snaps) do
        if s and t >= s then
            snaps[i] = false
            m.video:snapshot()
        end
    end
    for i, p in ipairs(pokes) do
        if p and t >= p[1] then
            -- a poke again and again: { from, name, offset, value, to }
            if not p[5] or t >= p[5] then pokes[i] = false end
            mem:write_u8((at[p[2]] & 0xffff) + p[3], p[4])
        end
    end
    if plan.dump and t >= plan.dump then
        plan.dump = nil
        pinesy.layer2("dump")
    end
    if plan.stop and t >= plan.stop then
        if parts_print then parts_print() end
        m:exit()
    end
end)
