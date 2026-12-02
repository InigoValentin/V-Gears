-- Test runner for the Lua scripts of the game (data/engine). Run by CTest with LuaJIT, the same VM the engine uses:
--
--   luajit run.lua <repository root> <spec file>...
--
-- Each spec file is run with these functions available:
--   test(name, function() ... end)   Registers a test.
--   sandbox(scripts)                 Returns a fresh table of globals with the given scripts (paths relative to
--                                    data/engine/scripts) loaded in it, in order. Scripts define globals, so each test
--                                    should ask for its own sandbox to not depend on the others.
--   eq(actual, expected, message)    Values are equal (==).
--   same(actual, expected, message)  Tables are equal, compared by content, recursively.
--   truthy(value, message), falsy(value, message)
--   raises(function, pattern)        The function raises an error, whose message matches the pattern if one is given.
--   near(actual, expected, delta, message)
-- Specs can also read the paths in ROOT (the repository root) and SCRIPTS (the folder of the scripts).
--
-- Exits with a non-zero code if anything failed.

local root = arg[1]
if root == nil then
    io.stderr:write("usage: luajit run.lua <repository root> <spec file>...\n")
    os.exit(2)
end

local SCRIPTS = root .. "/data/engine/scripts"
local tests, failed, passed = {}, 0, 0

local function show(value)
    if type(value) == "string" then return string.format("%q", value) end
    if type(value) ~= "table" then return tostring(value) end
    local keys = {}
    for k in pairs(value) do keys[#keys + 1] = k end
    table.sort(keys, function(a, b) return tostring(a) < tostring(b) end)
    local parts = {}
    for _, k in ipairs(keys) do parts[#parts + 1] = "[" .. tostring(k) .. "]=" .. show(value[k]) end
    return "{" .. table.concat(parts, ", ") .. "}"
end

local function fail(message, detail)
    error((message and (message .. ": ") or "") .. detail, 3)
end

local function deep_equal(a, b)
    if type(a) ~= "table" or type(b) ~= "table" then return a == b end
    for k, v in pairs(a) do
        if not deep_equal(v, b[k]) then return false end
    end
    for k in pairs(b) do
        if a[k] == nil then return false end
    end
    return true
end

local api = {
    ROOT = root,
    SCRIPTS = SCRIPTS,
    eq = function(actual, expected, message)
        if actual ~= expected then fail(message, "expected " .. show(expected) .. ", got " .. show(actual)) end
    end,
    same = function(actual, expected, message)
        if not deep_equal(actual, expected) then
            fail(message, "expected " .. show(expected) .. ", got " .. show(actual))
        end
    end,
    near = function(actual, expected, delta, message)
        if type(actual) ~= "number" or math.abs(actual - expected) > delta then
            fail(message, "expected " .. show(expected) .. " (+-" .. delta .. "), got " .. show(actual))
        end
    end,
    truthy = function(value, message)
        if not value then fail(message, "expected a true value, got " .. show(value)) end
    end,
    falsy = function(value, message)
        if value then fail(message, "expected a false value, got " .. show(value)) end
    end,
    raises = function(f, pattern)
        local ok, err = pcall(f)
        if ok then fail(nil, "expected an error, but none was raised") end
        if pattern ~= nil and not tostring(err):find(pattern) then
            fail(nil, "the error " .. show(tostring(err)) .. " doesn't match " .. show(pattern))
        end
    end,
}

--- Loads a script in a table of globals.
local function load_in(env, path)
    local chunk, err = loadfile(path)
    if chunk == nil then error("can't load " .. path .. ": " .. tostring(err), 0) end
    setfenv(chunk, env)
    chunk()
end

api.sandbox = function(scripts)
    local env = setmetatable({}, {__index = _G})
    env._G = env
    for _, script in ipairs(scripts or {}) do load_in(env, SCRIPTS .. "/" .. script) end
    return env
end

local current_spec
api.test = function(name, f)
    tests[#tests + 1] = {spec = current_spec, name = name, f = f}
end

for i = 2, #arg do
    current_spec = arg[i]
    local chunk, err = loadfile(arg[i])
    if chunk == nil then
        io.stderr:write("can't load the spec " .. arg[i] .. ": " .. tostring(err) .. "\n")
        os.exit(2)
    end
    setfenv(chunk, setmetatable(api, {__index = _G}))
    chunk()
end

for _, t in ipairs(tests) do
    -- A fixed seed, so a test that uses random numbers can be repeated.
    math.randomseed(12345)
    local ok, err = xpcall(t.f, function(e) return tostring(e) .. "\n" .. debug.traceback("", 2) end)
    if ok then
        passed = passed + 1
    else
        failed = failed + 1
        print("FAILED " .. t.spec:match("[^/]*$") .. ": " .. t.name .. "\n    " .. tostring(err):gsub("\n", "\n    "))
    end
end

print(string.format("%d tests, %d passed, %d failed", #tests, passed, failed))
os.exit(failed == 0 and 0 or 1)
