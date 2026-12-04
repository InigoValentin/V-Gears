-- A battle that the engine can't load is cancelled: the player must not stay locked, and what waits
-- for the end of the battle must go on.

local function new_env()
    local env = sandbox({"battle/battle.lua"})
    local calls = {}
    env.print = function() end
    env.player_lock = function(lock) calls.locked = lock end
    env.battle_manager = {
        start_battle = function() return false end,
        end_battle = function() calls.ended = true end,
        get_mode = function() return 0 end,
        set_mode = function() end,
    }
    env.Script = {UI = 0}
    env.script = {request = function() calls.requested = true end}
    env.WorldEvents = {battle_ended = function(won, escaped) calls.world = {won, escaped} end}
    return env, calls
end

test("a cancelled random encounter gives control back to the player", function()
    local env, calls = new_env()
    env.Encounter.start(5)
    calls.requested = nil
    eq(calls.locked, true)
    env.Battle.cancel()
    eq(calls.locked, false)
    falsy(env.Encounter.active)
    -- The engine has already left the battle.
    falsy(calls.ended)
    same(calls.world, {false, true})
    eq(env.Battle.result, 0)
end)

test("a cancelled scripted battle keeps the player locked if it already was", function()
    local env, calls = new_env()
    env.Battle.locked_by_transition = false
    env.Battle.cancel()
    eq(calls.locked, nil)
end)

test("a chained battle that can't start doesn't show the battle interface", function()
    local env, calls = new_env()
    env.Battle.chain(5)
    falsy(calls.requested)
end)

test("the escapes are counted in the game variables, 16 bits", function()
    local env = sandbox({"core/config.lua", "core/data.lua", "battle/battle.lua"})
    eq(env.Battle.get_escapes(), 0)
    env.Battle.count_escape()
    env.Battle.count_escape()
    eq(env.Battle.get_escapes(), 2)
    eq(env.Banks[2][26], 2, "where the field scripts read it")
    env.Banks[2][26] = 65535
    env.Battle.count_escape()
    eq(env.Battle.get_escapes(), 0)
end)

test("the battles are counted in the game variables, 16 bits", function()
    local env = sandbox({"core/config.lua", "core/data.lua", "battle/battle.lua"})
    env.Battle.count_battle()
    eq(env.Battle.get_battles(), 1)
    eq(env.Banks[2][24], 1, "where the field scripts read it")
    eq(env.Battle.get_escapes(), 0)
    env.Banks[2][24] = 65535
    env.Battle.count_battle()
    eq(env.Battle.get_battles(), 0)
end)

test("a random encounter remembers if it starts with a pre-emptive attack", function()
    local env = new_env()
    env.Encounter.start(5, true)
    eq(env.Encounter.preemptive, true)
    env.Encounter.start(5)
    eq(env.Encounter.preemptive, false)
end)
