-- Tests of the imprisoned status (BattleUi in scripts/battle/battle_ui.lua): what traps a party member. The
-- party and the attacks are made up.

local function new_ui()
    local env = sandbox({"core/config.lua", "core/data.lua", "core/character_effects.lua", "battle/battle.lua",
        "battle/battle_formulas.lua", "battle/battle_ai_vm.lua", "battle/battle_ui.lua"})
    local ui = env.UiContainer.BattleUi
    env.print = function() end
    env.timer = {get_game_time_total = function() return 100 end}
    env.UiContainer.BattleFx = {text = function() end}
    ui.get_combatant_name = function() return "someone" end
    ui.status_changed = function() end
    ui.is_immune = function() return false end
    ui.roll_status = function() return true end
    ui.trap_kind = env.BattleStatus.TRAP.PYRAMID
    ui.party = {{dead = false, status = {}}, {dead = false, status = {}}}
    return env, ui
end

local function inflict(...)
    local effects = {}
    for _, id in ipairs({...}) do table.insert(effects, {id = id, chance = 1, mode = "inflict"}) end
    return {effects = effects}
end

test("an attack that imprisons does nothing else: Death and Near-death give the kind", function()
    local env, ui = new_ui()
    local status, side = env.BattleStatus, env.Battle.TargetGroup.PARTY
    ui:apply_attack_effects(inflict(status.DEATH, status.IMPRISONED), side, 1)
    same(ui.party[1].status[status.DEATH], nil)
    truthy(ui:has_status(side, 1, status.IMPRISONED))
    falsy(ui.party[1].dead)
    eq(ui.trap_kind, status.TRAP.WATER)
    ui:apply_attack_effects(inflict(status.DEATH, status.NEAR_DEATH, status.IMPRISONED), side, 2)
    eq(ui.trap_kind, status.TRAP.ARM)
end)

test("an imprisoned member can't act", function()
    local env, ui = new_ui()
    local side = env.Battle.TargetGroup.PARTY
    ui:set_status(side, 1, env.BattleStatus.IMPRISONED)
    truthy(ui:is_frozen(side, 1))
    eq(ui:get_atb_rate(side, 1), 0)
end)

test("a member in a pyramid counts as down, one in a water bubble doesn't", function()
    local env, ui = new_ui()
    local status = env.BattleStatus
    ui:set_status(env.Battle.TargetGroup.PARTY, 1, status.IMPRISONED)
    truthy(ui:is_party_down(1))
    falsy(ui:is_party_down(2))
    ui.trap_kind = status.TRAP.WATER
    falsy(ui:is_party_down(1))
end)

test("the scripts take away the targeting of a party member, and give it back", function()
    local env, ui = new_ui()
    local side = env.Battle.TargetGroup.PARTY
    local actor = ui:ai_actor_of(side, 1)
    truthy(ui:is_targetable(side, 1))
    ui:ai_write_actor(actor, 0x23, 0, 0)
    falsy(ui:is_targetable(side, 1))
    eq(ui:random_living(side), 2)
    ui:ai_write_actor(actor, 0x23, 0, 1)
    truthy(ui:is_targetable(side, 1))
end)

test("the scripts free an imprisoned member", function()
    local env, ui = new_ui()
    local side = env.Battle.TargetGroup.PARTY
    ui:set_status(side, 1, env.BattleStatus.IMPRISONED)
    ui:ai_write_actor(ui:ai_actor_of(side, 1), env.BattleStatus.IMPRISONED, 0, 0)
    falsy(ui:has_status(side, 1, env.BattleStatus.IMPRISONED))
end)
