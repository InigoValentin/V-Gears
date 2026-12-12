local function load()
    local env = sandbox({"minigame/highway.lua"})
    env.Banks = {[11] = {}, [12] = {[109] = 0}}
    return env
end

test("the story results scale the HP of the characters, keeping at least 1", function()
    local env = load()
    env.Characters = {}
    for id = 0, 4 do
        env.Characters[id] = {stats = {hp = {current = 1000}}}
    end
    env.Highway.apply_story_results({[0] = 800, [1] = 400, [2] = 0, [3] = 794, [4] = 800}, 800)
    eq(env.Characters[0].stats.hp.current, 1000)
    eq(env.Characters[1].stats.hp.current, 500)
    eq(env.Characters[2].stats.hp.current, 1)
    eq(env.Characters[3].stats.hp.current, 992)
end)

test("the arcade results store the score and keep the best one", function()
    local env = load()
    env.Highway.apply_arcade_results(5500)
    eq(env.Banks[12][107], 5500)
    eq(env.Banks[11][107], 124)
    eq(env.Banks[11][108], 21)
    env.Highway.apply_arcade_results(500)
    eq(env.Banks[12][107], 500)
    eq(env.Banks[12][109], 5500)
end)

-- The pictures drawn over the chase (UiContainer.HighwayHud in ui/highway/highway_hud.lua). The widgets only remember
-- what they are told.

local function sprite(texture, x, u)
    return {texture = texture, x = x, y = 10, width = 20, height = 8, u = u, v = 0, u_size = 40, v_size = 16}
end

local function new_hud()
    local env = sandbox({"../ui/highway/highway_hud.lua"})
    local widgets = {}
    env.ui_manager = {get_widget = function(_, path)
        widgets[path] = widgets[path] or {
            visible = true,
            set_visible = function(self, visible) self.visible = visible end,
            set_colour = function(self, r, g, b) self.colour = {r, g, b} end,
            set_image = function(self, image) self.image = image end,
            set_x = function(self, percent, x) self.x = x end,
            set_y = function(self, percent, y) self.y = y end,
            set_width = function(self, width) self.width = width end,
            set_height = function(self, height) self.height = height end,
            set_image_region = function(self, u1, v1, u2, v2) self.region = {u1, v1, u2, v2} end,
        }
        return widgets[path]
    end}
    local white, dark = {1, 1, 1}, {0.375, 0.375, 0.375}
    local gauges = {}
    for id = 0, 4 do
        gauges[id] = {
            faces = {sprite(2, id, 0), sprite(2, id, 40), sprite(2, id, 80)},
            colour = white, dead_colour = dark,
            frame = sprite(1, id, 0), frame_colour = white,
            bar = sprite(1, id + 20, 0), bar_colour = {0, 1, 0},
            flash_colours = {{1.5, 0.25, 0}, {1, 0.5, 0}},
        }
    end
    local digits = {}
    for d = 0, 9 do digits[d] = {d * 10, 0} end
    local function counter() return {banner = sprite(1, 0, 0), places = {sprite(2, 1, 0), sprite(2, 2, 0)}, digits = digits} end
    local hud = {
        story_textures = {{image = "highway/a.png", width = 200, height = 100}, {image = "highway/b.png", width = 400, height = 100}},
        arcade_textures = {{image = "highway/c.png", width = 100, height = 100}, {image = "highway/d.png", width = 100, height = 100}},
        bar_length = 64, blink_chance = 1, blink_health = 10, gauges = gauges, best = counter(), score = counter(),
    }
    local function widget(path) return env.ui_manager:get_widget("HighwayHud.Container." .. path) end
    return env, env.UiContainer.HighwayHud, hud, widget
end

test("the HUD places the gauges of the story from their textures", function()
    local env, screen, hud, widget = new_hud()
    screen:show(hud, false, 100, 0)
    eq(env.ui_manager:get_widget("HighwayHud").visible, true)
    eq(widget("Gauge3").visible, true)
    eq(widget("Best").visible, false)
    local portrait = widget("Gauge3.Portrait")
    eq(portrait.image, "highway/b.png")
    eq(portrait.x, 3)
    eq(portrait.region[1], 0)
    eq(portrait.region[3], 0.1)
    eq(portrait.region[4], 0.16)
    -- Full health is as long as the bar, less one.
    eq(widget("Gauge3.Bar").width, 63)
    eq(widget("Gauge3.Bar").colour[2], 1)
end)

test("the HUD blinks, flashes a bar that is hit and darkens a portrait without health", function()
    local env, screen, hud, widget = new_hud()
    screen:show(hud, false, 100, 0)
    local health = {[0] = 100, [1] = 100, [2] = 100, [3] = 100, [4] = 5}
    -- The blink starts at the last face and goes back to the first one, one face a frame.
    screen:update(1, function(id) return health[id] end, 0)
    eq(widget("Gauge0.Portrait").region[1], 0.1)
    -- With little health it doesn't blink.
    eq(widget("Gauge4.Portrait").region[1], 0)
    health[1] = 50
    health[4] = 0
    screen:update(2, function(id) return health[id] end, 0)
    eq(widget("Gauge0.Portrait").region[1], 0)
    eq(widget("Gauge1.Bar").width, 31)
    eq(widget("Gauge1.Bar").colour[1], 1.5)
    screen:update(3, function(id) return health[id] end, 0)
    eq(widget("Gauge1.Bar").colour[1], 1)
    screen:update(4, function(id) return health[id] end, 0)
    eq(widget("Gauge1.Bar").colour[1], 0)
    eq(widget("Gauge4.Bar").visible, false)
    eq(widget("Gauge4.Portrait").colour[1], 0.375)
end)

test("the HUD of the arcade version shows the scores with their zeros", function()
    local env, screen, hud, widget = new_hud()
    screen:show(hud, true, 100, 7)
    eq(widget("Gauge0").visible, false)
    eq(widget("Score").visible, true)
    eq(widget("Best.Digit1").region[1], 0)
    eq(widget("Best.Digit2").region[1], 0.7)
    screen:update(1, function() return 0 end, 45)
    eq(widget("Score.Digit1").region[1], 0.4)
    eq(widget("Score.Digit2").region[1], 0.5)
    eq(widget("Score.Banner").image, "highway/c.png")
    screen:hide()
    eq(env.ui_manager:get_widget("HighwayHud").visible, false)
end)
