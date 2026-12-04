-- Tests of the limits that transform (BattleUi in scripts/battle/battle_ui.lua). The forms, their attacks and
-- their AI script are made up.

-- action(20, global 0x2038 * 2 + 0x71): the second attack of the form.
local AI = "60140138206002326071309273"

local function new_ui()
    local env = sandbox({"core/config.lua", "core/data.lua", "core/character_effects.lua", "battle/battle.lua",
        "battle/battle_formulas.lua", "battle/battle_ai_vm.lua", "battle/battle_ui.lua"})
    local ui = env.UiContainer.BattleUi
    local models = {}
    env.print = function() end
    env.battle_manager = {set_party_model = function(_, index, model) models[index + 1] = model end}
    env.Game.Attacks = {
        [150] = {additional = {effect = 3, modifier = 1}},
        [151] = {additional = {effect = 0, modifier = 1}},
    }
    env.Game.Transformations = {
        [1] = {model = "beast", hp_multiply = 3, hp_divide = 2, mods = {def = 10}, attacks = {240, 241}},
    }
    env.Game.TransformationAi = AI
    env.Characters = {[7] = {stats = {hp = {current = 40, base = 100, max = 200}}}}
    ui.party = {{character = 7, dead = false, status = {}, stat_mods = {def = 5},
        effects = {status = {defense = {}}}}}
    ui.enemies = {{dead = false, targetable = true}}
    ui.get_combatant_name = function() return "someone" end
    ui.get_entity = function() return nil end
    ui.get_animation_name = function() return nil end
    ui.update_near_death = function() end
    ui.update_party_bars = function() end
    ui.show_max_hp = function() end
    ui.remove_from_command_queue = function() end
    ui.status_changed = function() end
    return env, ui, models
end

test("only the limits with the transformation effect transform", function()
    local env, ui = new_ui()
    eq(ui:get_limit_form(150), 1)
    eq(ui:get_limit_form(151), nil)
    eq(ui:get_special_limit(150).form, 1)
    env.Game.Transformations = nil
    eq(ui:get_limit_form(150), nil, "without the data")
end)

test("a form changes the model, the stats and the HP, which are restored afterwards", function()
    local env, ui, models = new_ui()
    local hp = env.Characters[7].stats.hp
    ui:transform(1, 1)
    eq(models[1], "beast")
    eq(hp.max, 300)
    eq(hp.current, 300)
    eq(ui.party[1].stat_mods.def, 15)
    ui:revert_form(1)
    eq(models[1], "")
    eq(hp.max, 200)
    eq(hp.current, 200)
    eq(ui.party[1].stat_mods.def, 5)
    eq(ui.party[1].form, nil)
end)

test("a transformed member acts by itself and some statuses don't affect it", function()
    local env, ui = new_ui()
    local side, status = env.Battle.TargetGroup.PARTY, env.BattleStatus
    ui.party[1].status = {[status.CONFUSION] = {}}
    ui:transform(1, 1)
    truthy(ui:acts_by_itself(side, 1))
    falsy(ui:has_status(side, 1, status.CONFUSION))
    truthy(ui:is_immune(side, 1, status.FROG))
    truthy(ui:is_immune(side, 1, status.BERSERK))
    falsy(ui:is_immune(side, 1, status.SLEEP))
end)

test("the AI of the forms chooses the attack", function()
    local _, ui = new_ui()
    ui:transform(1, 1)
    eq(ui:choose_form_attack(1), 2)
end)

test("the attacks of the forms aim at the enemies", function()
    local env, ui = new_ui()
    local action = {}
    ui.get_action_attack = function() return {target = {default_enemy = 1, default_multiple = 0}} end
    truthy(ui:aim_form_action(action))
    eq(action.target_group, env.Battle.TargetGroup.ENEMIES)
    eq(action.target_index, 1)
    ui.get_action_attack = function() return {target = {default_enemy = 1, default_multiple = 1}} end
    truthy(ui:aim_form_action(action))
    eq(action.target_type, env.Battle.TargetType.GROUP)
    eq(action.target_index, nil)
end)

test("the attacks with a second one queue it next, once", function()
    local env, ui = new_ui()
    env.Game.Attacks[242] = {additional = {effect = 24, modifier = 243}}
    env.Game.Attacks[243] = {name = "Second", dmg_formula = 2, dmg_modifier = 2, power = 9,
        target = {default_enemy = 1, default_multiple = 1}}
    ui.action_queue = {{actor = 1}}
    local action = {actor = 1, actor_side = env.Battle.TargetGroup.PARTY, command = ui.FORM_COMMAND, attack_id = 242}
    ui:queue_follow_up(action)
    eq(#ui.action_queue, 2)
    local follow = ui.action_queue[1]
    eq(follow.attack_id, 243)
    eq(follow.target_group, env.Battle.TargetGroup.ENEMIES)
    eq(ui:get_action_attack(follow).damage.power, 9)
    ui:queue_follow_up(follow)
    eq(#ui.action_queue, 2)
end)

test("the second attack is done by the second hit of the effect, once", function()
    local env, ui = new_ui()
    env.Game.Attacks[242] = {additional = {effect = 24, modifier = 243}}
    env.Game.Attacks[243] = {name = "Second", dmg_formula = 2, dmg_modifier = 2, power = 9,
        target = {default_enemy = 1, default_multiple = 1}}
    local passes = {}
    ui.apply_hit_pass = function(_, _, action, attack, pass) passes[#passes + 1] = {action.attack_id, attack.damage.power, pass} end
    local current = {hit_done = false, action = {actor = 1, actor_side = env.Battle.TargetGroup.PARTY,
        command = ui.FORM_COMMAND, attack_id = 242}}
    ui:apply_second_attack(current)
    eq(#passes, 0, "not before the first hit")
    current.hit_done = true
    ui:apply_second_attack(current)
    ui:apply_second_attack(current)
    eq(#passes, 1)
    eq(passes[1][1], 243)
    eq(passes[1][2], 9)
    eq(passes[1][3], 2)
    truthy(current.followed)
end)

test("the attacks of the forms have the effects of the limits", function()
    local env = sandbox({"core/config.lua", "battle/battle.lua", "battle/effect_recorded.lua"})
    local player = env.EffectPlayer
    env.Game = {Attacks = {[190] = {effect = 255}, [197] = {effect = 69}, [198] = {effect = 69}}}
    player.load = function(_, number, directory)
        if number == 255 then return nil end
        return {number = number, directory = directory}
    end
    eq(player:find_recording({id = 197}).directory, player.LIMIT_PATH)
    eq(player:find_recording({id = 190}), nil)
    eq(player:find_recording({id = 198}), nil)
end)
