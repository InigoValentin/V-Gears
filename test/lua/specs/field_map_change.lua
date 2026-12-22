-- The requests to change the field: while a field fades out its scripts go on running, and the ones that ask again must
-- not replace the request that is being served.

local function load()
    local requests = {}
    local env = setmetatable({}, {__index = _G})
    env._G = env
    env.System = {}
    env.Script = {SYSTEM = 1, UI = 2}
    env.script = {request = function(self, kind, name, func, priority) requests[#requests + 1] = name .. "." .. func end}
    env.export_character_names = function() end
    local chunk = assert(loadfile(SCRIPTS .. "/field/field.lua"))
    setfenv(chunk, env)
    local ok, err = pcall(chunk)
    return env, requests, ok, err
end

test("a second request while the field leaves does not replace the first", function()
    local env, requests, ok, err = load()
    truthy(ok, tostring(err))
    env.load_field_map_request("coloss", "a")
    env.load_field_map_request("bigwheel", "b")
    eq(env.System.MapChanger.map_name, "coloss")
    eq(env.System.MapChanger.point_name, "a")
    eq(#requests, 1)
end)

test("a request is accepted again when the field has faded out", function()
    local env, requests = load()
    env.load_field_map_request("coloss", "a")
    env.System.MapChanger.leaving = false
    env.load_field_map_request("bigwheel", "b")
    eq(env.System.MapChanger.map_name, "bigwheel")
    eq(#requests, 2)
end)
