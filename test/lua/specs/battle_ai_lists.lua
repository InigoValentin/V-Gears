-- Tests of the lists of actors that the AI scripts of the enemies read (BattleUi in scripts/battle/battle_ui.lua).

local function new_ui()
    local env = sandbox({"core/config.lua", "core/data.lua", "core/character_effects.lua", "battle/battle.lua",
        "battle/battle_formulas.lua", "battle/battle_ai_vm.lua", "battle/battle_ui.lua"})
    local ui = env.UiContainer.BattleUi
    env.print = function() end
    -- Party actors are 0 to 2, enemy actors from 4.
    ui.party = {{dead = false}, {dead = true}, {dead = false, status = {[14] = {}}}}
    ui.enemies = {{dead = true}, {dead = false}, {dead = false, targetable = false}, {dead = true, gone = true}}
    return env, ui
end

test("the lists of a script have the alive and the dead of each side", function()
    local env, ui = new_ui()
    -- Asked by the second enemy, the actor 5.
    eq(ui:ai_read_global(5, 0x2080), 2 ^ 5, "own side, alive and targetable")
    eq(ui:ai_read_global(5, 0x2090), 2 ^ 4, "own side, dead, without the ones that fled")
    eq(ui:ai_read_global(5, 0x20A0), 1, "opponents, alive and not petrified")
    eq(ui:ai_read_global(5, 0x20B0), 2, "opponents, dead")
end)

test("the lists don't change while a script runs", function()
    local env, ui = new_ui()
    local seen = {}
    env.battle_manager = {get_enemy = function() return {get_ai_script = function() return "code" end} end}
    env.BattleAI.run_safe = function()
        table.insert(seen, ui:ai_read_global(5, 0x2080))
        ui.enemies[2].targetable = false
        table.insert(seen, ui:ai_read_global(5, 0x2080))
    end
    ui.get_ai_host = function() return {} end
    ui:ai_run(5, 1)
    eq(seen[1], 2 ^ 5)
    eq(seen[2], 2 ^ 5)
    eq(ui:ai_read_global(5, 0x2080), 0, "after the script")
end)
