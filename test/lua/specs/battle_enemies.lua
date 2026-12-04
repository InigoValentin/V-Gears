-- Tests of the enemies that are hidden or not in the battle (BattleUi in scripts/battle/battle_ui.lua). The enemies
-- are made up.

local function new_ui()
    local env = sandbox({"core/config.lua", "core/data.lua", "core/character_effects.lua", "battle/battle.lua",
        "battle/battle_formulas.lua", "battle/battle_ai_vm.lua", "battle/battle_ui.lua"})
    local shown = {}
    env.battle_manager = {set_enemy_visible = function(_, index, visible) shown[index + 1] = visible end,
        get_enemy = function() return {is_front = function() return true end} end}
    return env, env.UiContainer.BattleUi, shown
end

local function enemy(targetable, active)
    return {dead = false, targetable = targetable, active = active, was_targetable = targetable, stats = {spr = 7}}
end

test("only the targetable enemies are listed to be targeted", function()
    local _, ui = new_ui()
    ui.enemies = {enemy(true, true), enemy(false, false), enemy(true, true)}
    ui:refresh_target_enemies()
    same(ui.target_enemies, {1, 3})
end)

test("an enemy that is neither targetable nor active is not in the battle", function()
    local _, ui = new_ui()
    ui.enemies = {enemy(true, true), enemy(false, false)}
    truthy(ui:is_in_battle(1))
    falsy(ui:is_in_battle(2))
end)

test("an enemy that hides for a while is still in the battle", function()
    local _, ui = new_ui()
    ui.enemies = {enemy(true, true)}
    ui:set_enemy_targetable(ui.enemies[1], false)
    truthy(ui:is_in_battle(1))
end)

test("an active enemy that has never been targetable doesn't keep the battle going", function()
    local _, ui = new_ui()
    ui.enemies = {enemy(true, true), enemy(false, true)}
    ui.enemies[1].dead = true
    falsy(ui:is_in_battle(2))
    ui:set_enemy_targetable(ui.enemies[2], true)
    truthy(ui:is_in_battle(2))
end)

test("a battle where no enemy has been targetable yet goes on", function()
    local _, ui = new_ui()
    ui.enemies = {enemy(false, true)}
    truthy(ui:is_in_battle(1))
end)

test("the scripts show, hide and change the targeting of the enemies", function()
    local env, ui, shown = new_ui()
    ui.enemies = {enemy(false, false)}
    ui.enemies[1].shown = false
    local actor = ui:ai_actor_of(env.Battle.TargetGroup.ENEMIES, 1)
    ui:ai_write_actor(actor, 0x20, 0, 1)
    ui:ai_write_actor(actor, 0x23, 0, 1)
    ui:ai_write_actor(actor, 0x24, 0, 1)
    truthy(shown[1])
    truthy(ui.enemies[1].targetable)
    truthy(ui.enemies[1].active)
    truthy(ui.enemies[1].was_targetable)
    eq(ui:ai_read_actor(actor, 0x23, 0), 1)
    ui:ai_write_actor(actor, 0x2E, 0, 1)
    falsy(shown[1])
end)

test("the scripts read the magic defence of an enemy", function()
    local env, ui = new_ui()
    ui.enemies = {enemy(true, true)}
    eq(ui:ai_read_actor(ui:ai_actor_of(env.Battle.TargetGroup.ENEMIES, 1), 0x110, 1), 7)
end)
