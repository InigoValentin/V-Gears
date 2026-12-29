-- Tests of the windows of the battle (BattleUi in scripts/battle/battle_ui.lua): the messages, the help bar and the
-- list of targets. The widgets only remember what they are told.

local function new_ui()
    local env = sandbox({"core/config.lua", "core/data.lua", "core/character_effects.lua", "battle/battle.lua",
        "battle/battle_formulas.lua", "battle/battle_ui.lua"})
    local widgets = {}
    env.ui_manager = {get_widget = function(_, path)
        widgets[path] = widgets[path] or {
            set_text = function(self, text) self.text = text end,
            set_visible = function(self, visible) self.visible = visible end,
            set_default_animation = function(self, animation) self.animation = animation end,
            is_visible = function(self) return self.visible == true end,
        }
        return widgets[path]
    end}
    local now = {0}
    env.timer = {get_game_time_total = function() return now[1] end}
    local ui = env.UiContainer.BattleUi
    ui.set_window_pink = function() end
    return env, ui, function(path) return env.ui_manager:get_widget("BattleUi.Container." .. path) end, now
end

test("the message window is only shown while it has a message", function()
    local _, ui, widget = new_ui()
    ui:show_message("Braver")
    truthy(widget("Message").visible)
    truthy(ui.message_until ~= nil)
    ui:show_message("")
    falsy(widget("Message").visible)
    eq(ui.message_until, nil)
end)

test("a message can be left until it is replaced", function()
    local _, ui = new_ui()
    ui:show_message("Got 10 EXP", false, true)
    eq(ui.message_until, nil)
end)

test("SELECT shows and hides the help bar", function()
    local env, ui, widget = new_ui()
    ui.active, ui.window_state, ui.help_visible = true, "wait", nil
    ui:on_button(env.Config.ACTIONS.SELECT, "Press")
    eq(widget("Help").visible, false)
    ui:on_button(env.Config.ACTIONS.SELECT, "Repeat")
    eq(widget("Help").visible, false)
    ui:on_button(env.Config.ACTIONS.SELECT, "Press")
    eq(widget("Help").visible, true)
end)

local function targets(options, kind)
    local env, ui, widget = new_ui()
    env.Characters = {[0] = {name = "A"}, [1] = {name = "B"}}
    ui.party = {{character = 0}, {character = 1}}
    ui.enemies = {{name = "Foe"}}
    ui.target_enemies = {1}
    ui.target_options = options
    ui.target_type = kind or env.Battle.TargetType.SINGLE
    ui.first_target, ui.cursor_target_v = 1, 1
    ui.cursor_target_h = options.default_enemy == 1 and 1 or 2
    ui:populate_target_list_base()
    return function(path) return widget("Bottom.Target." .. path) end, env
end

test("the target window names the enemies and the party", function()
    local widget = targets({fixed_row = 0, default_enemy = 1})
    eq(widget("L1").text, "Foe")
    falsy(widget("L2").visible)
    eq(widget("R2").text, "B")
    falsy(widget("R3").visible)
    truthy(widget("Cursor").visible)
end)

test("an action for the enemies only names the enemies", function()
    local widget = targets({fixed_row = 1, default_enemy = 1})
    eq(widget("L1").text, "Foe")
    for i = 1, 4 do falsy(widget("R" .. i).visible) end
end)

test("an action for the party only names the party", function()
    local widget = targets({fixed_row = 1, default_enemy = 0})
    for i = 1, 4 do falsy(widget("L" .. i).visible) end
    eq(widget("R1").text, "A")
    eq(widget("Cursor").animation, "Position2_1")
end)

test("all the party is pointed at on its side", function()
    local _, env = targets({fixed_row = 0, default_enemy = 1})
    local widget = targets({fixed_row = 1, default_enemy = 0}, env.Battle.TargetType.GROUP)
    truthy(widget("CursorAllRight").visible)
    falsy(widget("CursorAllLeft").visible)
    falsy(widget("Cursor").visible)
end)

test("the help bar describes what the cursor is on", function()
    local env, ui, widget = new_ui()
    env.Game.Commands = {[2] = {description = "Cast spell"}}
    env.Game.Attacks = {[7] = {description = "\0'Hit <all> & more\0"}}
    env.Game.Items = {[3] = {description = "'Strength' +10"}}
    ui.get_command_list = function() return {2} end
    ui.window_state, ui.cursor_command = "command", 1
    ui:update_help()
    eq(widget("Help.Text").text, "Cast spell")
    ui.window_state = "target"
    ui:update_help()
    eq(widget("Help.Text").text, "Cast spell")
    ui.window_state = "list"
    ui.list_entries = {{entries = {{attack_id = 7}}}, {entries = {{item_id = 3}}}}
    ui.cursor_list, ui.first_list, ui.cursor_col = 1, 1, 1
    ui:update_help()
    eq(widget("Help.Text").text, "Hit &lt;all&gt; &amp; more")
    ui.cursor_list = 2
    ui:update_help()
    eq(widget("Help.Text").text, "'Strength' +10")
    ui.window_state = "wait"
    ui:update_help()
    eq(widget("Help.Text").text, "")
end)

test("holding EXTRA hides the windows with cursors, and releasing it shows the ones that were shown", function()
    local env, ui, widget = new_ui()
    local held = {false}
    env.input_manager = {is_game_event_pressed = function(_, event) return event == "EXTRA" and held[1] end}
    ui.active, ui.ending, ui.window_state = true, false, "command"
    widget("Bottom.Commands"):set_visible(true)
    widget("Bottom.List"):set_visible(false)
    widget("Bottom.Character1"):set_visible(true)
    widget("Help"):set_visible(true)
    held[1] = true
    ui:update_hidden_menus()
    eq(widget("Bottom.Commands").visible, false)
    eq(widget("Bottom.Character1").visible, true)
    eq(widget("Help").visible, true)
    -- The menus can't be used meanwhile.
    ui:on_button(env.Config.ACTIONS.SELECT, "Press")
    eq(widget("Help").visible, true)
    -- A window opened meanwhile is hidden too, and shown with the rest.
    widget("Bottom.List"):set_visible(true)
    ui:update_hidden_menus()
    eq(widget("Bottom.List").visible, false)
    held[1] = false
    ui:update_hidden_menus()
    eq(widget("Bottom.Commands").visible, true)
    eq(widget("Bottom.List").visible, true)
    eq(ui.menus_hidden, false)
end)

test("a spell widened with All takes one of the uses of the materia", function()
    local env, ui = new_ui()
    local member = {all_used = {}}
    ui.party = {member}
    local action = {actor = 1, attack_id = 0, target_type = env.Battle.TargetType.GROUP, links = {all = 2, all_group = "1:1"}}
    local cure = {target = {default_multiple = 1, toggle_multiple = 1}}
    truthy(ui:spend_all(action, cure))
    truthy(ui:spend_all(action, cure))
    falsy(ui:spend_all(action, cure))
    eq(member.all_used["1:1"], 2)
    -- Spells that always hit all the targets don't use it.
    truthy(ui:spend_all(action, {target = {default_multiple = 1, toggle_multiple = 0}}))
end)

test("the enemies of all the formations of a battle count for its results", function()
    local env, ui = new_ui()
    local function enemy(exp, dead) return {dead = dead, money = exp * 2, exp = exp, ap = 1, status = {}} end
    env.battle_manager = {get_enemy = function() return nil end, get_mode = function() return 0 end}
    ui.has_status = function() return false end
    ui.enemies = {enemy(10, true), enemy(5, false)}
    ui:collect_spoils()
    ui.enemies = {enemy(100, true)}
    same(ui:collect_spoils(), {exp = 110, gil = 220, ap = 2, items = {}})
end)

-- A battle with two enemies of the given rows and cover flags.
local function reach(first, second)
    local env, ui = new_ui()
    env.Game = {BattleRules = {far_row = 16, melee_elements = 2 ^ 10 + 2 ^ 11}}
    ui.has_status = function() return false end
    ui.party = {{character = 0, independent = {}}}
    ui.enemies = {
        {dead = false, status = {}, row = first[1], cover = first[2]},
        {dead = false, status = {}, row = second[1], cover = second[2]},
    }
    local side = env.Battle.TargetGroup.PARTY
    local function limit(targets, attack, action)
        local current = {side = side, targets = targets}
        action = action or {actor = 1}
        action.target_group = env.Battle.TargetGroup.ENEMIES
        return ui:limit_to_reach(current, action, attack), current.targets
    end
    return ui, limit
end

test("melee attacks and Steal don't reach the far rows without Long Range", function()
    local ui, limit = reach({16, "00000"}, {1, "00000"})
    local sword = {elements = {10}, target = {short_range = 1}}
    local gun = {elements = {13}, target = {short_range = 0}}
    falsy((limit({1}, sword)))
    truthy((limit({1}, gun)))
    truthy((limit({2}, sword)))
    falsy((limit({1}, gun, {actor = 1, command = ui.STEAL_COMMAND})))
    local ok, left = limit({1, 2}, sword)
    truthy(ok)
    same(left, {2})
    ui.party[1].independent.long_range = true
    truthy((limit({1}, sword)))
end)

test("short range attacks at a covered enemy go to one that isn't", function()
    local ui, limit = reach({1, "00100"}, {2, "00110"})
    local sword = {elements = {10}, target = {short_range = 1}}
    local ok, left = limit({2}, sword)
    truthy(ok)
    same(left, {1})
    same(select(2, limit({2}, {elements = {13}, target = {short_range = 0}})), {2})
    ui.enemies[1].dead = true
    same(select(2, limit({2}, sword)), {2})
end)
