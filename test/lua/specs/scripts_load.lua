-- Every Lua file of data/ must at least parse, and every script listed in _scripts.xml (the ones the engine loads at
-- start) must exist. Catches a typo that would only show when the game starts.

local function lines(path)
    local f = assert(io.open(path, "r"), "can't open " .. path)
    local result = {}
    for line in f:lines() do result[#result + 1] = line end
    f:close()
    return result
end

local function known_broken()
    local set = {}
    for _, line in ipairs(lines(ROOT .. "/test/lua/known_broken.txt")) do
        if line:match("%S") and not line:match("^%s*#") then set[line:match("^%s*(.-)%s*$")] = true end
    end
    return set
end

local function all_lua_files()
    local list = os.getenv("VGEARS_LUA_FILES")
    assert(list ~= nil and list ~= "", "VGEARS_LUA_FILES is not set (CTest sets it)")
    local files = {}
    for _, line in ipairs(lines(list)) do
        if line:match("%S") then files[#files + 1] = line end
    end
    return files
end

test("all the Lua files of data/ parse", function()
    local broken = known_broken()
    local files = all_lua_files()
    truthy(#files > 50, "found only " .. #files .. " Lua files, the list is probably wrong")
    local errors, listed_and_ok = {}, {}
    for _, relative in ipairs(files) do
        local chunk, err = loadfile(ROOT .. "/" .. relative)
        if chunk == nil and not broken[relative] then errors[#errors + 1] = err end
        if chunk ~= nil and broken[relative] then listed_and_ok[#listed_and_ok + 1] = relative end
    end
    same(errors, {}, "files that don't parse")
    same(listed_and_ok, {}, "files in known_broken.txt that parse now, remove them from it")
end)

test("known_broken.txt only lists files that exist", function()
    local existing = {}
    for _, relative in ipairs(all_lua_files()) do existing[relative] = true end
    for relative in pairs(known_broken()) do truthy(existing[relative], relative .. " doesn't exist") end
end)

test("the engine scripts of _scripts.xml exist", function()
    local f = assert(io.open(SCRIPTS .. "/_scripts.xml", "r"))
    local xml = f:read("*a")
    f:close()
    local checked = 0
    for file in xml:gsub("<!%-%-.-%-%->", ""):gmatch('<script file="([^"]+)"') do
        -- The ones of game/ are written by the installer, they don't exist in the repository.
        if file:sub(1, 7) == "engine/" then
            local h = io.open(ROOT .. "/data/" .. file, "r")
            truthy(h ~= nil, file .. " is in _scripts.xml but doesn't exist")
            if h then h:close() end
            checked = checked + 1
        end
    end
    truthy(checked > 10, "only " .. checked .. " scripts were found in _scripts.xml")
end)
