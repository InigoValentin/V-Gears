-- Tests of the Slots, Dice and Toy Box (BattleUi in scripts/battle/battle_ui.lua). The reels and the attacks are
-- made up.

local function new_ui()
    local env = sandbox({"core/config.lua", "core/data.lua", "core/character_effects.lua", "battle/battle.lua",
        "battle/battle_formulas.lua", "battle/battle_ai_vm.lua", "battle/battle_ui.lua"})
    local ui = env.UiContainer.BattleUi
    env.Game.CaitSithSlots = {
        strips = {{0, 1, 2, 3}, {3, 2, 1, 0}, {1, 0, 3, 2}},
        lines = {{symbols = {1, 1, 1}, summon = true}, {symbols = {2, 2, 2}, attack = 100}},
        other = 101, first_summon = 40, slip = 3, chances = {[0] = 1, [1] = 1, [2] = 1, [3] = 1},
    }
    env.Game.Attacks = {
        [150] = {name = "Reels", additional = {effect = 15, modifier = 255}, dmg_formula = 0, dmg_modifier = 0},
        [151] = {name = "Cubes", dmg_formula = 6, dmg_modifier = 8, power = 255, target = {}},
        [101] = {name = "\0'Box", dmg_formula = 1, dmg_modifier = 1, power = 255, additional = {effect = 8}, target = {}},
    }
    ui.get_combat_stats = function() return {level = 35} end
    return env, ui
end

--- Stops the reels one after the other, each once the one before is still.
local function stop(ui, reels)
    reels.wait = 0
    for _ = 1, 3 do
        truthy(ui:press_reels(reels))
        for _ = 1, 200 do ui:step_reels(reels) end
    end
    truthy(reels.done[1] and reels.done[2] and reels.done[3])
end

local function line(ui, reels)
    return {ui:get_reel_symbol(reels, 1, 1), ui:get_reel_symbol(reels, 2, 1), ui:get_reel_symbol(reels, 3, 1)}
end

test("only the limits with the effect of the slots stop reels", function()
    local env, ui = new_ui()
    truthy(ui:is_slots_limit(150))
    falsy(ui:is_slots_limit(151))
    env.Game.CaitSithSlots = nil
    falsy(ui:is_slots_limit(150), "without the data")
end)

test("a reel can't be stopped before it starts, and stops on a symbol", function()
    local _, ui = new_ui()
    local reels = ui:new_reels()
    falsy(ui:press_reels(reels))
    stop(ui, reels)
    for i = 1, 3 do eq(reels.positions[i] % 8, 0) end
end)

test("a lucky stop slips to complete the line", function()
    local _, ui = new_ui()
    for _ = 1, 20 do
        local reels = ui:new_reels()
        stop(ui, reels)
        local symbols = line(ui, reels)
        eq(symbols[2], symbols[1])
        eq(symbols[3], symbols[1])
    end
end)

test("an unlucky stop never completes three of a kind", function()
    local env, ui = new_ui()
    env.Game.CaitSithSlots.chances = {[0] = 1000000, [1] = 1000000, [2] = 1000000, [3] = 1000000}
    for _ = 1, 100 do
        local reels = ui:new_reels()
        stop(ui, reels)
        local symbols = line(ui, reels)
        falsy(symbols[1] == symbols[2] and symbols[2] == symbols[3])
    end
end)

test("the line gives its attack, a summon, or the one of the other lines", function()
    local _, ui = new_ui()
    local reels = ui:new_reels()
    local function show(a, b, c)
        -- Positions that show these symbols in the middle row.
        local wanted = {a, b, c}
        for i = 1, 3 do
            for step = 0, 3 do
                reels.positions[i] = step * 8
                if ui:get_reel_symbol(reels, i, 1) == wanted[i] then break end
            end
        end
        return ui:get_reels_result(reels, 35)
    end
    eq(show(2, 2, 2), 100)
    eq(show(0, 1, 2), 101)
    local summon = show(1, 1, 1)
    truthy(ui:is_slot_summon(summon))
end)

test("the dice are rolled once, one for each 10 levels", function()
    local _, ui = new_ui()
    local action = {actor = 1, actor_side = 0, attack_id = 151, limit = {level = 1, index = 1}}
    local data = ui:get_action_attack(action)
    eq(#action.dice, 3)
    action.dice = {5, 5, 2}
    data = ui:get_action_attack(action)
    eq(data.damage.fixed_damage, 2400)
    eq(data.name, "Cubes  5 5 2")
end)

test("Toy Box has one of seven powers", function()
    local _, ui = new_ui()
    local action = {actor = 1, actor_side = 0, attack_id = 101, slot = true}
    local data = ui:get_action_attack(action)
    eq(data.name, "Box")
    eq(data.damage.power, (action.toy + 4) * 8)
    truthy(action.toy >= 0 and action.toy <= 6)
end)
