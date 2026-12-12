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
