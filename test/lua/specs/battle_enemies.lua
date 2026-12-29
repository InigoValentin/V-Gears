-- Tests of the enemies that are hidden or not in the battle (BattleUi in scripts/battle/battle_ui.lua). The enemies
-- are made up.

local function new_ui()
    local env = sandbox({"core/config.lua", "core/data.lua", "core/character_effects.lua", "battle/battle.lua",
        "battle/battle_formulas.lua", "battle/battle_ai_vm.lua", "battle/battle_ui.lua"})
    local shown = {}
    env.battle_manager = {set_enemy_visible = function(_, index, visible) shown[index + 1] = visible end,
        get_enemy = function() return {is_front = function() return true end} end,
        get_enemy_entity_name = function() return "" end}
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

test("the scripts keep the values they write in their own fields (the phase of Bottomswell)", function()
    local env, ui = new_ui()
    ui.enemies = {enemy(true, true)}
    local actor = ui:ai_actor_of(env.Battle.TargetGroup.ENEMIES, 1)
    eq(ui:ai_read_actor(actor, 0x80, 1), 0)
    ui:ai_write_actor(actor, 0x80, 1, 12)
    eq(ui:ai_read_actor(actor, 0x80, 1), 12)
    ui:ai_write_actor(actor, 0x88, 1, 7)
    eq(ui:ai_read_actor(actor, 0x88, 1), 7)
    eq(ui:ai_read_actor(actor, 0x80, 1), 12)
end)

test("the scripts read the magic defence of an enemy", function()
    local env, ui = new_ui()
    ui.enemies = {enemy(true, true)}
    eq(ui:ai_read_actor(ui:ai_actor_of(env.Battle.TargetGroup.ENEMIES, 1), 0x110, 1), 7)
end)

test("the scripts copy the HP, MP and statuses of an enemy to another one", function()
    local env, ui = new_ui()
    ui.enemies = {enemy(true, true), enemy(false, false)}
    ui.enemies[1].stats = {hp = 40, hp_max = 100, mp = 5}
    ui.enemies[1].status = {[3] = true}
    ui.enemies[2].stats = {hp = 100, hp_max = 100, mp = 50}
    ui.update_near_death = function() end
    local first = ui:ai_actor_of(env.Battle.TargetGroup.ENEMIES, 1)
    ui:ai_copy_actor(first, first + 1)
    eq(ui.enemies[2].stats.hp, 40)
    eq(ui.enemies[2].stats.mp, 5)
    same(ui.enemies[2].status, {[3] = true})
end)

test("a script that clears the death status brings the enemy back with all its HP", function()
    local env, ui = new_ui()
    ui.enemies = {enemy(true, true)}
    ui.enemies[1].dead, ui.enemies[1].stats = true, {hp = 0, hp_max = 80}
    ui.update_near_death = function() end
    -- What revive does besides: the effects and the model.
    ui.revive = function(self, side, index) self.enemies[index].dead = false end
    ui:ai_write_actor(ui:ai_actor_of(env.Battle.TargetGroup.ENEMIES, 1), 0, 0, 0)
    falsy(ui.enemies[1].dead)
    eq(ui.enemies[1].stats.hp, 80)
end)

test("a script copies the first actor of a mask to the actors of another", function()
    local env = new_ui()
    local copies = {}
    local host = {copy_actor = function(_, source, destination) table.insert(copies, {source, destination}) end}
    -- Push the destinations (actors 6 and 7) and the sources (actors 4 and 5), copy and end.
    truthy(env.BattleAI.run(string.char(0x61, 0xC0, 0, 0x61, 0x30, 0, 0x94, 0x73), 4, host))
    same(copies, {{4, 6}, {4, 7}})
end)

test("the count of an actor field is its value, the count of anything else its bits", function()
    local env = new_ui()
    local written = {}
    local host = {
        read_actor = function() return 6 end,
        write_global = function(_, _, _, value) table.insert(written, value) end,
    }
    -- global 0x2000 = count(field 0x4060 of actor 4); global 0x2000 = count(7)
    local code = string.char(0x11, 0, 0x20, 0x61, 0x10, 0, 0x11, 0x60, 0x40, 0x80, 0x83, 0x90,
        0x11, 0, 0x20, 0x60, 7, 0x83, 0x90, 0x73)
    truthy(env.BattleAI.run(code, 4, host))
    same(written, {6, 3})
end)

test("an enemy flees with the additional effect 27, whatever the name of the attack", function()
    local env, ui, shown = new_ui()
    env.print = function() end
    ui.enemies = {enemy(true, true), enemy(true, true)}
    ui.enemies[1].name, ui.enemies[2].name = "A", "B"
    ui:leave_battle(1, {name = "Escape", animation = {}})
    falsy(ui.enemies[1].dead)
    ui:leave_battle(2, {name = "Run", animation = {}, additional = {effect = 27, modifier = 0}})
    truthy(ui.enemies[2].dead)
    truthy(ui.enemies[2].gone)
    eq(shown[2], false)
end)

test("the counter materia that cast also work with summon materia", function()
    local env, ui = new_ui()
    local c = {
        get_materia_level = function() return 1 end,
        get_linked_slots = function(_, slot) return {slot == 1 and 2 or 1} end,
        get_materia_summons = function() return {{id = 60, times = 1}, {id = 70, times = 1}} end,
    }
    env.Characters = c
    env.Game.Items = {[9] = {slots = {1, 1}}}
    env.Game.Materia = {
        [1] = {type = env.Materia.TYPE.SUPPORT, link = {id = env.Materia.LINK.MAGIC_COUNTER, param = {30}}},
        [2] = {type = env.Materia.TYPE.SUMMON},
    }
    local counters = ui:get_counters({weapon = {id = 9, materia = {[0] = {id = 1}, [1] = {id = 2}}},
        armor = {id = 0, materia = {}}})
    eq(#counters, 1)
    eq(counters[1].summon, true)
    same(counters[1].spells, {60, 70})
    eq(counters[1].chance, 0.3)
end)
