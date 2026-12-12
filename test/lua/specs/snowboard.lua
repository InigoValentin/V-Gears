-- The snowboard minigame (minigame/snowboard.lua). The module only records what it is given.

local function load(refuse_blocks)
    local env = sandbox({"minigame/snowboard.lua"})
    local calls = {blocks = 0, tracks = {}, cleared = 0}
    env.snowboard_module = {
        clear = function(self) calls.cleared = calls.cleared + 1 end,
        add_block = function(self, header, points, colours, triangles)
            calls.blocks = calls.blocks + 1
            return not refuse_blocks
        end,
        add_track = function(self, previous, next_1, next_2, blocks, positions, yaws, scenery)
            table.insert(calls.tracks, {previous, next_1, next_2, #blocks})
            return true
        end,
        set_poles = function(self, model, points) calls.poles = {model, #points} end,
    }
    env.SnowboardData = {pole_points = {7, 13, 21}}
    return env, calls
end

local COURSE = {
    pole = 231,
    blocks = {{header = {3, 48, 0, 0}, points = {}, colours = {}, triangles = {}}},
    tracks = {
        {previous = -1, next = {1, 2}, blocks = {0, 0}, positions = {}, yaws = {}, scenery = {}},
        {previous = 0, next = {0, 0}, blocks = {0}, positions = {}, yaws = {}, scenery = {}},
    },
}

test("a course is given to the module with its tracks, forks and poles", function()
    local env, calls = load(false)
    eq(env.Snowboard.set_up_course(COURSE), true)
    eq(calls.cleared, 1)
    eq(calls.blocks, 1)
    eq(#calls.tracks, 2)
    eq(calls.tracks[1][1], -1)
    eq(calls.tracks[1][2], 1)
    eq(calls.tracks[1][3], 2)
    eq(calls.tracks[1][4], 2)
    eq(calls.poles[1], 231)
    eq(calls.poles[2], 3)
end)

test("a course the module refuses is not set up", function()
    local env, calls = load(true)
    eq(env.Snowboard.set_up_course(COURSE), false)
    eq(#calls.tracks, 0)
end)

test("the ride data of the blocks and tracks is given when the data has it", function()
    local env, calls = load(false)
    local ride_blocks, ride_tracks = {}, {}
    env.snowboard_module.set_block_ride = function(self, block, measures, ground)
        table.insert(ride_blocks, {block, #measures, #ground})
        return true
    end
    env.snowboard_module.set_track_ride = function(self, track, flags, closed)
        table.insert(ride_tracks, {track, #flags, closed})
        return true
    end
    local course = {
        pole = 231,
        blocks = {{header = {0, 0, 0, 0}, points = {}, colours = {}, triangles = {}, measures = {1, 2}, ground = {3}}},
        tracks = {
            {previous = -1, next = {0, 0}, blocks = {0}, positions = {}, yaws = {}, scenery = {}, flags = {0x80}},
        },
    }
    eq(env.Snowboard.set_up_course(course), true)
    eq(#ride_blocks, 1)
    eq(ride_blocks[1][1], 0)
    eq(ride_blocks[1][2], 2)
    eq(ride_blocks[1][3], 1)
    eq(#ride_tracks, 1)
    eq(ride_tracks[1][1], 0)
    eq(ride_tracks[1][2], 1)
    eq(ride_tracks[1][3], false)
end)

test("the ride is set up only when the data has the rider", function()
    local env, calls = load(false)
    local constants, rider = {}, nil
    env.snowboard_module.set_ride_constant = function(self, name, value) constants[name] = value end
    env.snowboard_module.set_ride_tables = function(self, ride) end
    env.snowboard_module.set_rider = function(self, data, recorded)
        rider = {data, recorded}
        return true
    end
    -- Data installed by an older version has no ride.
    eq(env.Snowboard.set_up_ride(1), false)
    env.SnowboardData.ride = {constants = {gravity = 4096}, riders = {{name = "first"}}}
    env.SnowboardRiders = {{parts = 2}}
    eq(env.Snowboard.set_up_ride(2), false)
    eq(rider, nil)
    eq(env.Snowboard.set_up_ride(1), true)
    eq(constants.gravity, 4096)
    eq(rider[1].name, "first")
    eq(rider[2].parts, 2)
end)

test("the objects of the course of the version are given with their rules when they are installed", function()
    local env, calls = load(false)
    local given = nil
    env.snowboard_module.set_objects = function(self, course, rules) given = {course, rules} end
    -- Without snowboard_objects.lua (installed by an older version) there are none.
    env.loadfile = function() return nil end
    eq(env.Snowboard.set_up_objects(true), false)
    eq(given, nil)
    env.SnowboardObjects = {
        story = {track_starts = {0}, objects = {{block = 3}}},
        gold_saucer = {track_starts = {0, 9}, objects = {}},
        rules = {reach = 256},
    }
    eq(env.Snowboard.set_up_objects(false), true)
    eq(#given[1].track_starts, 2)
    eq(given[2].reach, 256)
    eq(env.Snowboard.set_up_objects(true), true)
    eq(given[1].objects[1].block, 3)
end)

-- The texts over the race (UiContainer.SnowboardHud in ui/snowboard/snowboard_hud.lua). The widgets only remember
-- what they are told; the font is made up.

local function new_snowboard_hud()
    local env = sandbox({"../ui/snowboard/snowboard_hud.lua"})
    local widgets = {}
    env.ui_manager = {get_widget = function(_, path)
        widgets[path] = widgets[path] or {
            visible = false,
            set_visible = function(self, visible) self.visible = visible end,
            set_image = function(self, image) self.image = image end,
            set_x = function(self, percent, x) self.x = x end,
            set_y = function(self, percent, y) self.y = y end,
            set_width = function(self, width) self.width = width end,
            set_height = function(self, height) self.height = height end,
            set_image_region = function(self, u1, v1, u2, v2) self.region = {u1, v1, u2, v2} end,
            set_colour = function(self, r, g, b) self.colour = {r, g, b} end,
        }
        return widgets[path]
    end}
    local glyphs = {}
    -- Digits 0x10 to 0x19, 10 wide; the marks 0x1a and 0x1b, 4 wide; a label 0x1c, 30 wide; Km/h 0x1d.
    for code = 0x10, 0x19 do glyphs[code] = {u = (code - 0x10) * 10, v = 0, width = 10, height = 12} end
    glyphs[0x1a] = {u = 100, v = 0, width = 4, height = 6}
    glyphs[0x1b] = {u = 104, v = 0, width = 4, height = 6}
    glyphs[0x1c] = {u = 0, v = 20, width = 30, height = 12}
    glyphs[0x1d] = {u = 30, v = 20, width = 30, height = 12}
    glyphs[0x24] = {u = 60, v = 20, width = 30, height = 12}
    local data = {
        texture = "cfont", screen_width = 640, screen_height = 480, glyphs = glyphs, space = 7, overlap = 2,
        mark_first = 0x28, mark_last = 0x2b, mark_x = 4, mark_y = 6,
        time_label = {0x1c}, time_x = 16, time_y = 48, time_digits_x = 72,
        time_text = {0x10, 0x10, 0x1a, 0x10, 0x10, 0x1b, 0x10, 0x10, 0x10}, no_time_text = {0x1a}, time_digit = 0x10,
        best_label = {0x1c}, best_y = 30, best_text = {0x10, 0x10, 0x1a, 0x10, 0x10, 0x1b, 0x10, 0x10, 0x10},
        no_best_text = {0x1b}, best_digit = 0x10,
        speed_text = {0x24, 32, 32, 32, 32, 32, 0x1d}, speed_x = 400, speed_y = 48, speed_digit = 0x10,
        speed_scale = 150, speed_shift = 11,
    }
    return env.UiContainer.SnowboardHud, widgets, data
end

local function glyph_u(widgets, text, glyph)
    local widget = widgets["SnowboardHud.Container." .. text .. ".Glyph" .. glyph]
    if widget == nil or not widget.visible then return nil end
    return widget.region[1] * 256
end

test("the time is written with its minutes, seconds and thousandths, without the last one in the story", function()
    local hud, widgets, data = new_snowboard_hud()
    hud:show(data, false)
    -- 1'23"456.
    hud:update(1, 83456, true, nil, 0)
    -- The digits are 10 apart in the texture, and the marks are at 100 and 104.
    local expected = {0, 10, 100, 20, 30, 104, 40, 50, 60}
    for glyph, u in ipairs(expected) do eq(glyph_u(widgets, "Time", glyph), u) end
    -- Each glyph goes after the one before, by its width less the overlap.
    eq(widgets["SnowboardHud.Container.Time.Glyph1"].x, 16 + 72)
    eq(widgets["SnowboardHud.Container.Time.Glyph2"].x, 16 + 72 + 8)
    eq(widgets["SnowboardHud.Container.Time.Glyph3"].x, 16 + 72 + 16)
    eq(widgets["SnowboardHud.Container.Time.Glyph4"].x, 16 + 72 + 18)
    eq(widgets["SnowboardHud.Container.Time.Glyph1"].image, "snowboard/cfont.png")
    hud:show(data, true)
    hud:update(1, 83456, true, nil, 0)
    eq(glyph_u(widgets, "Time", 8), 50)
    eq(glyph_u(widgets, "Time", 9), nil)
end)

test("the Gold Saucer shows dashes before the time starts and the best time below it", function()
    local hud, widgets, data = new_snowboard_hud()
    hud:show(data, false)
    hud:update(1, 0, false, nil, 0)
    eq(glyph_u(widgets, "Time", 1), 100)
    eq(glyph_u(widgets, "Time", 2), nil)
    eq(glyph_u(widgets, "Best", 1), 104)
    hud:update(1, 0, false, 61000, 0)
    eq(glyph_u(widgets, "Best", 2), 10)
    eq(widgets["SnowboardHud.Container.Best.Glyph1"].y, 48 + 30)
    hud:show(data, true)
    hud:update(1, 0, true, nil, 0)
    eq(widgets["SnowboardHud.Container.Best"].visible, false)
end)

test("the speed is written without zeros on the left, and changes every other frame", function()
    local hud, widgets, data = new_snowboard_hud()
    hud:show(data, true)
    -- 140 * 150 / 2048 is 10.
    hud:update(1, 0, true, nil, 140)
    eq(glyph_u(widgets, "Speed", 1), 60)
    eq(glyph_u(widgets, "Speed", 2), 10)
    eq(glyph_u(widgets, "Speed", 3), 0)
    eq(glyph_u(widgets, "Speed", 4), 30)
    -- The space before the digits moves them on.
    eq(widgets["SnowboardHud.Container.Speed.Glyph2"].x, 400 + 28 + 7 * 2)
    hud:update(2, 0, true, nil, 1500)
    eq(glyph_u(widgets, "Speed", 2), 10)
    -- 1500 * 150 / 2048 is 109.
    hud:update(3, 0, true, nil, 1500)
    eq(glyph_u(widgets, "Speed", 2), 10)
    eq(glyph_u(widgets, "Speed", 3), 0)
    eq(glyph_u(widgets, "Speed", 4), 90)
end)

-- Made-up rules: 10 points of form less one per 2 hits, 20 of time less one per 2 seconds over the course's
-- time, at most 15 for the balloons.
local RULES = {form_points = 10, hits_per_point = 2, time_points = 20, balloon_points = 15, par_times = {60, 80}}

test("the result of a race counts the form, the time and the balloons", function()
    local env = load(false)
    local form, timing, balloons, total = env.Snowboard.score(RULES, 5, 70999, 1, 9)
    eq(form, 8)
    -- 70 seconds is 10 over 60: 5 points less.
    eq(timing, 15)
    eq(balloons, 9)
    eq(total, 32)
end)

test("the points of the result stay in their bounds", function()
    local env = load(false)
    local form, timing, balloons = env.Snowboard.score(RULES, 100, 10000, 2, 99)
    eq(form, 0)
    -- Much faster than the time of the course is still the most points.
    eq(timing, 20)
    eq(balloons, 15)
    local _, slow = env.Snowboard.score(RULES, 0, 500000, 2, 0)
    eq(slow, 0)
    -- Below the time of the course, the difference is halved towards 0.
    local _, close = env.Snowboard.score(RULES, 0, 79000, 2, 0)
    eq(close, 20)
end)

test("the state and picture of a result go by the least total they need", function()
    local env = load(false)
    local list = {{least = 50, state = 3}, {least = 20, state = 2}, {least = nil, state = 1}}
    eq(env.Snowboard.by_total(list, 50, "state"), 3)
    eq(env.Snowboard.by_total(list, 49, "state"), 2)
    eq(env.Snowboard.by_total(list, 0, "state"), 1)
end)

-- A made-up result: a window that grows for 4 frames, five lines from frame 8, one each 4 frames.
local RESULTS = {
    goal_wait = 10, menu_wait = 20, window_texture = "waku", window_x = 300, window_y = 200, window_step_x = 10,
    window_step_y = 5, window_step_width = 20, window_step_height = 10, window_shift = 1, window_max = 8,
    line_start = 8, line_shift = 2, label_x = 100, number_x = 200, suffix_x = 300, digit = 0x10,
    line_y = {10, 20, 30, 40, 50}, labels = {{0x1c}, {0x1c}, {0x1c}, {0x1c}, {0x1c}},
    suffixes = {{0x1d}, {0x1d}, {0x1d}, {0x1d}, {0x1d}}, number_text = {32, 32, 32},
    blink_mask = 15, blink_half = 8, blink_top = 15, blink_shift = 4, blink_base = 0x8f,
    menu_items = {{0x1c}, {0x1d}}, menu_x = 250, menu_y = 300, menu_spacing = 32, cursor = {0x1a}, cursor_x = 232,
    menu_window = {220, 290, 200, 90},
    pictures = {{x = 1, y = 2, width = 3, height = 4, u0 = 0, v0 = 0.5, u1 = 0.25, v1 = 1, texture = "stamp"}},
}

test("the result grows its window, then shows its lines one after another", function()
    local hud, widgets, data = new_snowboard_hud()
    hud:show(data, false)
    hud:show_results(RESULTS, {12, 3, 40, 55, 60}, 1, 0)
    local window = widgets["SnowboardHud.Container.ResultWindow"]
    eq(window.visible, true)
    eq(window.width, 20)
    eq(window.x, 290)
    eq(window.image, "snowboard/waku.png")
    eq(widgets["SnowboardHud.Container.Line1Label"].visible, false)
    hud:show_results(RESULTS, {12, 3, 40, 55, 60}, 9, 0)
    -- The window has stopped growing.
    eq(window.width, 80)
    eq(widgets["SnowboardHud.Container.Line1Label"].visible, true)
    eq(widgets["SnowboardHud.Container.Line2Label"].visible, false)
    -- 12 has no zero on the left.
    eq(glyph_u(widgets, "Line1Number", 1), 10)
    eq(glyph_u(widgets, "Line1Number", 2), 20)
    hud:show_results(RESULTS, {12, 3, 40, 55, 60}, 100, 3)
    eq(widgets["SnowboardHud.Container.Line5Label"].visible, true)
    -- The total blinks: 3 << 4 + 0x8f.
    local grey = (3 * 16 + 0x8f) / 255
    eq(widgets["SnowboardHud.Container.Line4Label.Glyph1"].colour[1], grey)
    eq(widgets["SnowboardHud.Container.Line3Label.Glyph1"].colour[1], 1)
    hud:hide_results()
    eq(window.visible, false)
    eq(widgets["SnowboardHud.Container.Line5Label"].visible, false)
end)

test("the menu after the result has a cursor at the item chosen", function()
    local hud, widgets, data = new_snowboard_hud()
    hud:show(data, false)
    hud:show_menu(RESULTS, 2, 0)
    eq(widgets["SnowboardHud.Container.MenuWindow"].visible, true)
    eq(widgets["SnowboardHud.Container.MenuItem2.Glyph1"].y, 332)
    eq(widgets["SnowboardHud.Container.Cursor.Glyph1"].y, 332)
    eq(widgets["SnowboardHud.Container.Cursor.Glyph1"].x, 232)
    hud:show_stamp(RESULTS, 1)
    local stamp = widgets["SnowboardHud.Container.Stamp"]
    eq(stamp.image, "snowboard/stamp.png")
    eq(stamp.region[2], 0.5)
end)

-- Runs Snowboard.pause with the buttons of each frame; returns what it returned, the pages drawn and the environment.
local function run_pause(frames, story, time_attack)
    local env = load(false)
    local frame = 1
    local paused = {}
    env.Config = {CONTROLS = {UP = "UP", DOWN = "DOWN"}, ACTIONS = {CONFIRM = "CONFIRM", START = "START"}}
    env.input_manager = {is_game_event_pressed = function(self, event) return frames[frame] and frames[frame][event] or false end}
    env.script = {wait = function(self, n) frame = frame + 1 end}
    env.snowboard_module = {
        set_paused = function(self, value) table.insert(paused, value) end,
        is_finished = function(self) return frame > #frames + 2 end,
    }
    local shown = {}
    local hud = {
        show_menu = function(self, layout, choice, blink) table.insert(shown, {layout, choice}) end,
        hide_results = function(self) end,
    }
    local function page(x, count)
        local items = {}
        for i = 1, count do items[i] = {i} end
        return {x = x, y = 10, window = {1, 2, 3, 4}, items = items}
    end
    local results = {
        window_texture = "waku", menu_x = 248, cursor_x = 230, menu_spacing = 32, cursor = {5},
        pause_pages = {page(1, 3), page(2, 4), page(3, 2), page(4, 4), page(5, 2)},
    }
    local result = env.Snowboard.pause(hud, results, {}, story, time_attack)
    return result, shown, paused, env
end

test("the pause of the story stops the race until START is pressed again", function()
    local result, shown, paused = run_pause({{}, {}, {START = true}}, true, false)
    eq(result, 1)
    eq(paused[1], true)
    eq(paused[#paused], false)
    -- It has no menu.
    eq(#shown, 0)
end)

test("the pause of the Gold Saucer moves a cursor and returns the item chosen", function()
    local result, shown, paused = run_pause({{}, {DOWN = true}, {}, {DOWN = true}, {DOWN = true}, {}, {CONFIRM = true}}, false, false)
    -- The cursor stays at the last item: exit.
    eq(result, 3)
    eq(paused[1], true)
    eq(paused[#paused], false)
    eq(shown[1][1].menu_items, shown[2][1].menu_items)
    eq(shown[1][1].cursor_x, 1 - 18)
    eq(shown[#shown][2], 3)
end)

test("the time attack starts on the page with OPTION and the cursor on CONTINUE", function()
    local result, shown = run_pause({{}, {CONFIRM = true}}, false, true)
    eq(result, 1)
    eq(shown[1][2], 2)
    eq(#shown[1][1].menu_items, 4)
end)

test("RETRY of the page with OPTION returns the retry", function()
    local result = run_pause({{DOWN = true}, {}, {CONFIRM = true}}, false, true)
    eq(result, 2)
end)

test("OPTION leads to the ghost and the surface and keeps what was chosen", function()
    -- OPTION, then SURFACE, then the second item (checked is 1) and confirm.
    local result, shown, paused, env = run_pause({
        {UP = true}, {CONFIRM = true}, {DOWN = true}, {CONFIRM = true}, {UP = true}, {CONFIRM = true},
    }, false, true)
    eq(result, 1)
    eq(env.Snowboard.surface, 0)
    eq(env.Snowboard.ghost, 0)
    -- The ghost: OPTION, GHOST, the third item.
    local _, _, _, env2 = run_pause({
        {UP = true}, {CONFIRM = true}, {}, {CONFIRM = true}, {}, {DOWN = true}, {}, {DOWN = true}, {}, {CONFIRM = true},
    }, false, true)
    eq(env2.Snowboard.ghost, 2)
end)

test("a time of the time attack goes among the five best of its course", function()
    local env = load(false)
    local snowboard = env.Snowboard
    eq(snowboard.add_rank(1, 5000), 0)
    eq(snowboard.best_times[1], 5000)
    -- A longer one goes after, a shorter one before, and the others move down.
    eq(snowboard.add_rank(1, 7000), 1)
    eq(snowboard.add_rank(1, 4000), 0)
    eq(snowboard.ranks[1][1], 4000)
    eq(snowboard.ranks[1][2], 5000)
    eq(snowboard.ranks[1][3], 7000)
    eq(snowboard.best_times[1], 4000)
    -- With the five taken, a time slower than all of them is not among them.
    snowboard.add_rank(1, 8000)
    snowboard.add_rank(1, 9000)
    eq(snowboard.add_rank(1, 10000), 5)
    eq(#snowboard.ranks[1], 5)
    eq(snowboard.ranks[1][5], 9000)
    -- Another course has its own list.
    eq(snowboard.add_rank(2, 6000), 0)
    eq(snowboard.ranks[2][2], 0)
end)
