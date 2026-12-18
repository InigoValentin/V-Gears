-- Tests of the results screen of a battle (UiContainer.BattleResults in ui/battle_results/battle_results.lua) and of
-- the results that the battle gives it (BattleUi.apply_rewards). The widgets only remember what they are told.

local function new_screen()
    local env = sandbox({"core/config.lua", "menu/menu_helpers.lua", "menu/menu_lib.lua",
        "../ui/battle_results/battle_results.lua"})
    local widgets = {}
    env.ui_manager = {get_widget = function(_, path)
        widgets[path] = widgets[path] or {
            set_text = function(self, text) self.text = text end,
            set_visible = function(self, visible) self.visible = visible end,
            set_colour = function(self, r, g, b) self.colour = {r, g, b} end,
            set_image = function(self, image) self.image = image end,
            set_width = function(self, width) self.width = width end,
            set_height = function(self, height) self.height = height end,
            set_y = function(self, percent, y) self.y = y end,
            set_x = function(self, percent, x) self.x = x end,
            play_animation_stop = function() end,
            animation_sync = function() end,
        }
        return widgets[path]
    end}
    local now = {0}
    env.timer = {get_game_time_total = function() return now[1] end}
    env.audio_manager = {play_sound = function() end}
    -- The fades are scripts that wait: here they end at once, and the requests run right away.
    local fades = {}
    env.fades = fades
    env.ui_manager:get_widget("Fade.Screen").play_animation_stop = function(_, name) table.insert(fades, name) end
    env.Script = {UI = 0}
    env.script = {request = function(_, _, name, call) env.UiContainer[name][call](env.UiContainer[name]) end}
    -- 100 EXP for each level.
    env.Characters = {MAX_LEVEL = 99, [0] = {name = "Cloud"}, [1] = {name = "Barret"},
        exp_threshold = function(_, level) return level * 100 end}
    local screen = env.UiContainer.BattleResults
    local function widget(path) return env.ui_manager:get_widget("BattleResults.Container." .. path) end
    local function confirm() screen:on_button(env.Config.ACTIONS.CONFIRM, "Press") end
    return env, screen, widget, now, confirm
end

local function results(done)
    return {
        exp = 150, ap = 7, gil = 10, total = 411, items = {{name = "Potion", count = 2}, {name = "Ether", count = 1}},
        rows = {
            {char_id = 0, exp_before = 250, exp_after = 400, level_before = 3,
                popups = {{text = "Braver gained!"}, {text = "Fire level up!", type = 2, level = 2, max_level = 4}}},
            {char_id = 1, exp_before = 120, exp_after = 120, level_before = 2, popups = {}},
        },
        on_done = done,
    }
end

test("the results screen shows the experience before the battle until it is confirmed", function()
    local env, screen, widget, now = new_screen()
    screen:set_results(results())
    screen:show()
    eq(screen.state, "ready")
    eq(table.concat(env.fades, " "), "FadeOut FadeIn")
    eq(widget("Exp.Value").text, "     150")
    eq(widget("Ap.Value").text, "       7")
    eq(widget("Row1.Character.Exp").text, "     250")
    eq(widget("Row1.Character.Level").text, " 3")
    eq(widget("Row1.Character.Next").text, "      50")
    eq(widget("Row1.Character.NextLevelLinePart1").width, 27)
    eq(widget("Row3.Character").visible, false)
    eq(widget("Row3").visible, true)
    now[1] = 10
    screen:update(now[1])
    eq(widget("Row1.Character.Exp").text, "     250")
end)

test("the experience counts up and the level goes up when the next one is reached", function()
    local _, screen, widget, now, confirm = new_screen()
    screen:set_results(results())
    screen:show()
    confirm()
    eq(screen.state, "counting")
    now[1] = screen.COUNT_TIME / 3
    screen:update(now[1])
    eq(widget("Row1.Character.Exp").text, "     300")
    eq(widget("Row1.Character.Level").text, " 4")
    eq(widget("Row1.Character.Next").text, "     100")
    eq(widget("Row1.Character.Level").colour[3], 0)
    eq(widget("Row2.Character.Level").colour[3], 1)
    now[1] = screen.COUNT_TIME
    screen:update(now[1])
    eq(widget("Row1.Character.Exp").text, "     400")
    eq(widget("Row1.Character.Level").text, " 5")
    eq(screen.state, "popups")
end)

test("confirming while counting ends it, and the popups of each row come one by one", function()
    local _, screen, widget, _, confirm = new_screen()
    screen:set_results(results())
    screen:show()
    confirm()
    confirm()
    eq(widget("Row1.Character.Exp").text, "     400")
    eq(widget("Row1.Popup").visible, true)
    eq(widget("Row1.Popup.Text").text, "Braver gained!")
    eq(widget("Row1.Popup.Icon").visible, false)
    eq(widget("Row2.Popup").visible, false)
    confirm()
    eq(widget("Row1.Popup.Text").text, "Fire level up!")
    eq(widget("Row1.Popup.Icon").image, "icons/materia_2.png")
    -- The icon and the stars are in a second line, under the text, that has a taller window.
    eq(widget("Row1.Popup").height, 46)
    eq(widget("Row1.Popup.Icon").y, 25)
    eq(widget("Row1.Popup.Stars").y, 25)
    eq(widget("Row1.Popup.Stars.Star2").image, "icons/materia_star_2.png")
    eq(widget("Row1.Popup.Stars.Star3").image, "icons/materia_star_empty_2.png")
    eq(widget("Row1.Popup.Stars.Star5").visible, false)
end)

test("after the popups comes the screen of the gil and the items, and confirming leaves", function()
    local done = false
    local env, screen, widget, _, confirm = new_screen()
    screen:set_results(results(function() done = true end))
    screen:show()
    confirm() confirm() confirm()
    confirm()
    eq(screen.state, "spoils")
    eq(widget("Title.Text").text, "<include name=\"BattleResultsSpoilsTitle\"/>")
    eq(widget("Row1").visible, false)
    eq(widget("Gil").visible, true)
    eq(widget("Gil.Gained").text, "      10")
    eq(widget("Gil.Total").text, "     411")
    eq(widget("Items.Name1").text, "Potion")
    eq(widget("Items.Count1").text, "  2")
    eq(widget("Items.Name2").text, "Ether")
    eq(widget("Items.Name3").text, "")
    falsy(done)
    confirm()
    truthy(done)
    eq(screen.active, false)
    eq(table.concat(env.fades, " "), "FadeOut FadeIn FadeOut FadeIn")
end)

test("a materia gains a level when its AP reach the next one", function()
    local env = sandbox({"core/config.lua", "core/data.lua", "core/character_effects.lua", "battle/battle.lua",
        "battle/battle_formulas.lua", "battle/battle_ui.lua"})
    local ui = env.UiContainer.BattleUi
    eq(ui:materia_level({0, 100, 300}, 0), 1)
    eq(ui:materia_level({0, 100, 300}, 299), 2)
    eq(ui:materia_level({0, 100, 300}, 300), 3)
    eq(ui:escape_text("HP<->MP"), "HP&lt;-&gt;MP")
end)

test("a materia that gets mastered leaves a new one without AP in the inventory, a one level materia doesn't", function()
    local env = sandbox({"core/config.lua", "core/data.lua", "core/character_effects.lua", "battle/battle.lua",
        "battle/battle_formulas.lua", "battle/battle_ui.lua"})
    local ui = env.UiContainer.BattleUi
    env.Game.Materia[900] = {name = "Grows", type = 2, levels_ap = {0, 100, 300}}
    env.Game.Materia[901] = {name = "Single", type = 2, levels_ap = {0}}
    ui.collect_spoils = function() return {gil = 0, exp = 0, ap = 50, items = {}} end
    ui.has_status = function() return false end
    ui.update_limit_levels = function() end
    ui.party = {{character = 0, dead = false}}
    env.Game.Items[1] = {growth = 1}
    local char = {name = "Cloud", level = 1, exp = 0, weapon = {id = 1, materia = {
        [0] = {id = 900, ap = 250}, [1] = {id = 900, ap = 300}, [2] = {id = 901, ap = 0}, [3] = {id = 900, ap = 0}}}}
    env.Characters[0] = char
    env.Characters.add_exp = function() return 0 end
    env.Characters.recalculate_stats = function() end
    env.IFMEMBQ = function() return false end
    env.Inventory = {add_money = function() end, add_item = function() end, money = 0}
    local added = {}
    env.Materia = {add = function(id, ap) table.insert(added, {id, ap}) end}
    ui:apply_rewards()
    -- Only the first one is mastered now: the second was already, the third has one level, the fourth is at 50 AP.
    eq(#added, 1)
    eq(added[1][1], 900)
    eq(added[1][2], 0)
end)

test("the growth rate of the weapon and the armor multiplies the AP of its materia", function()
    local env = sandbox({"core/config.lua", "core/data.lua", "core/character_effects.lua", "battle/battle.lua",
        "battle/battle_formulas.lua", "battle/battle_ui.lua"})
    local ui = env.UiContainer.BattleUi
    env.Game.Materia[900] = {name = "Grows", type = 2, levels_ap = {0, 1000, 3000}}
    env.Game.Items[1] = {growth = 0}
    env.Game.Items[2] = {growth = 2}
    env.Game.Items[3] = {growth = 3}
    env.Game.Items[4] = {growth = 1}
    ui.collect_spoils = function() return {gil = 0, exp = 0, ap = 10, items = {}} end
    ui.has_status = function() return false end
    ui.update_limit_levels = function() end
    ui.party = {{character = 0, dead = false}, {character = 1, dead = false}}
    local function equip(id) return {id = id, materia = {[0] = {id = 900, ap = 0}, [1] = {id = env.Materia.ENEMY_SKILL_ID, ap = 0}}} end
    env.Characters[0] = {name = "Cloud", level = 1, exp = 0, weapon = equip(1), armor = equip(2)}
    env.Characters[1] = {name = "Barret", level = 1, exp = 0, weapon = equip(3), armor = equip(4)}
    env.Characters.add_exp = function() return 0 end
    env.Characters.recalculate_stats = function() end
    env.IFMEMBQ = function() return false end
    env.Inventory = {add_money = function() end, add_item = function() end, money = 0}
    env.Materia.add = function() end
    ui:apply_rewards()
    eq(env.Characters[0].weapon.materia[0].ap, 0)
    eq(env.Characters[0].armor.materia[0].ap, 20)
    eq(env.Characters[1].weapon.materia[0].ap, 30)
    eq(env.Characters[1].armor.materia[0].ap, 10)
    eq(env.Characters[1].armor.materia[1].ap, 0)
end)
