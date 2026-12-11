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

--- Gives the UI a party of three, with made up stats and percents for Transform.
local function with_party(env, ui)
    env.Game.CaitSithSlots.merge = {str = 50, mag = 0, def = -10, mdef = 0, eva = 0, meva = 0, dex = -50, lck = 0}
    local present = {true, true, true}
    env.Characters = {}
    ui.party = {}
    for i = 1, 3 do
        env.Characters[i] = {level = 20, stats = {
            str = {base = 10 * i}, mag = {base = 200}, vit = {base = 15}, spr = {base = 30}, dex = {base = 41},
            lck = {base = 12}, hp = {current = 100 * i, base = 1000, max = 1000}, mp = {current = 10, base = 50, max = 50},
        }}
        ui.party[i] = {character = i, dead = false, status = {}}
    end
    ui.get_combat_stats = nil
    ui.set_party_present = function(_, index, value) present[index] = value end
    ui.set_merged_scale = function(_, _, factor) present.scale = factor end
    ui.update_near_death = function() end
    ui.update_party_bars = function() end
    ui.show_max_hp = function() end
    ui.remove_from_command_queue = function() end
    return present
end

test("Transform adds up the HP and MP, averages the stats and takes the others out", function()
    local env, ui = new_ui()
    local present = with_party(env, ui)
    local side = env.Battle.TargetGroup.PARTY
    ui:merge_party(2)
    local stats = ui:get_base_combat_stats(side, 2)
    eq(stats.str, 30)
    eq(stats.def, 14, "the percents round towards zero")
    eq(stats.dex, 21)
    eq(stats.mag, 200)
    eq(ui:get_luck(side, 2), 12)
    eq(stats.hp, 600)
    eq(stats.hp_max, 3000)
    eq(stats.mp, 30)
    eq(stats.mp_max, 150)
    falsy(present[1])
    truthy(present[2])
    truthy(ui.party[3].absent)
    falsy(ui:is_targetable(side, 1))
    ui:revive(side, 1)
    truthy(ui.party[1].dead, "an absent member can't be revived")
end)

test("the members that left with Transform come back with an even part of what is left", function()
    local env, ui = new_ui()
    local present = with_party(env, ui)
    ui:merge_party(2)
    env.Characters[2].stats.hp.current = 902
    ui:revert_forms()
    for i = 1, 3 do
        eq(env.Characters[i].stats.hp.current, 300)
        eq(env.Characters[i].stats.hp.max, 1000)
        eq(env.Characters[i].stats.mp.current, 10)
        eq(env.Characters[i].stats.mp.max, 50)
        falsy(ui.party[i].dead)
        truthy(present[i])
    end
    eq(ui:get_base_combat_stats(env.Battle.TargetGroup.PARTY, 2).str, 20)
end)

test("the user of Transform grows, and goes back to its size", function()
    local env, ui = new_ui()
    local present = with_party(env, ui)
    env.Game.CaitSithSlots.grow = {frames = 4, step = 1024}
    env.timer = {get_game_time_total = function() return 10 end}
    ui.delayed_calls = {}
    ui:merge_party(2)
    eq(#ui.delayed_calls, 4)
    ui.delayed_calls[4].call()
    eq(present.scale, 2)
    ui:unmerge_party()
    eq(present.scale, 1)
    present.scale = nil
    ui.delayed_calls[3].call()
    eq(present.scale, nil, "not after the battle")
end)

--- Gives the battle UI widgets that remember where they are put.
local function with_widgets(env)
    local widgets = {}
    env.ui_manager = {get_widget = function(_, path)
        widgets[path] = widgets[path] or {
            set_visible = function(self, visible) self.visible = visible end,
            set_image = function(self, image) self.image = image end,
            set_y = function(self, percent, y) self.y = y end,
            set_height = function(self, height) self.height = height end,
            set_image_region = function(self, u1, v1, u2, v2) self.region = {u1, v1, u2, v2} end,
        }
        return widgets[path]
    end}
    return function(path) return env.ui_manager:get_widget("BattleUi.Container.Slots." .. path) end
end

test("a still reel shows the symbol of the line in its window, and Cait Sith is a part of his face", function()
    local env, ui = new_ui()
    local widget = with_widgets(env)
    ui.reels = {positions = {0, 0, 8}}
    ui:draw_reels()
    -- Row 1 is the line: the second symbol of the strip, moved down one symbol for each 8 positions.
    eq(widget("Reel1.Row1").image, "reels/slot_1.png")
    eq(widget("Reel1.Row1").y, 1)
    eq(widget("Reel1.Row1").height, 48)
    -- The window is a bit taller than a symbol (as in ff7.exe): the ones above and under show a line.
    eq(widget("Reel1.Row0").height, 1)
    eq(widget("Reel1.Row2").height, 1)
    eq(widget("Reel3.Row1").image, "reels/slot_1.png")
    eq(widget("Reel2.Row1").image, "reels/slot_2.png")
    ui.reels = {positions = {8, 0, 0}}
    ui:draw_reels()
    eq(widget("Reel1.Row1").image, "reels/cait_1.png")
end)

test("a spinning reel moves its symbols down, cut by its window", function()
    local env, ui = new_ui()
    local widget = with_widgets(env)
    ui.reels = {positions = {4, 0, 0}}
    ui:draw_reels()
    -- Half a symbol down: the one above shows its bottom half, the line its top half.
    eq(widget("Reel1.Row0").y, 0)
    eq(widget("Reel1.Row0").height, 25)
    eq(widget("Reel1.Row0").region[2], 23 / 48)
    eq(widget("Reel1.Row1").y, 25)
    eq(widget("Reel1.Row1").height, 25)
    eq(widget("Reel1.Row1").region[4], 25 / 48)
    eq(widget("Reel1.Row2").visible, false)
end)

test("the reels of Tifa are centred, one for each technique, and show three symbols", function()
    local env, ui = new_ui()
    local widgets = {}
    env.ui_manager = {get_widget = function(_, path)
        widgets[path] = widgets[path] or {
            set_visible = function(self, visible) self.visible = visible end,
            set_image = function(self, image) self.image = image end,
            set_x = function(self, percent, x) self.percent, self.x = percent, x end,
            set_y = function(self, percent, y) self.y = y end,
            set_width = function(self, width) self.width = width end,
            set_height = function(self, height) self.height = height end,
            set_image_region = function() end,
            get_width = function() return 320 end,
        }
        return widgets[path]
    end}
    local function widget(path) return env.ui_manager:get_widget("BattleUi.Container.TifaReels." .. path) end
    ui.get_tifa_techniques = function()
        return {{bit = 0, level = 1, index = 1}, {bit = 1, level = 1, index = 2}, {bit = 3, level = 2, index = 1}}
    end
    ui.party, ui.current_character_window = {{character = 2}}, 1
    ui:open_tifa_reels()
    eq(env.ui_manager:get_widget("BattleUi.Container.TifaReels").visible, true)
    eq(widget("Reel1").x, 112)
    eq(widget("Reel1").percent, 0)
    eq(widget("Reel3").x, 176)
    eq(widget("Reel3").visible, true)
    eq(widget("Reel4").visible, false)
    eq(widget("Shade").x, 112)
    eq(widget("Shade").width, 96)
    eq(widget("Frame").x, 104)
    eq(widget("Frame").width, 112)
    -- A still reel shows three whole symbols.
    ui.tifa_reels.positions[1] = 0
    ui:draw_tifa_reels()
    local shown = 0
    for row = 0, 4 do
        if widget("Reel1.Row" .. row).visible and widget("Reel1.Row" .. row).height == 16 then shown = shown + 1 end
    end
    eq(shown, 3)
end)
