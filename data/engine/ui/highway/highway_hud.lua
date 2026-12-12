if UiContainer == nil then UiContainer = {} end

--- The pictures drawn over the motorbike chase, as ff7.exe draws them.
--
-- The installer records them by running the code of ff7.exe that draws them, in HighwayData.hud: each one is a part
-- of a texture, placed in a screen of 320 x 240. In the story, each character has a portrait, which blinks now and
-- then while it has enough health and goes dark without it, in a frame with a health bar, which flashes when the
-- character is hit. In the arcade version, the best score and the score are drawn after their banners.
--
-- Highway.play shows the pictures when the chase starts, and updates them while it runs.
UiContainer.HighwayHud = {

    --- The gauges, by the number of the character in the chase.
    gauges = {},

    --- The data of the pictures, HighwayData.hud.
    hud = nil,

    --- The textures of the version being played.
    textures = nil,

    --- The frame of the chase that the pictures were last updated in.
    frame = 0,

    on_start = function(self)
        return 0
    end,

    on_button = function(self, button, event)
        return 0
    end,

    --- The widget at a path inside the screen.
    widget = function(self, path)
        return ui_manager:get_widget("HighwayHud.Container." .. path)
    end,

    --- Places a widget as a picture of the data.
    --
    -- @param widget The widget, a sprite.
    -- @param sprite The picture.
    -- @param width Width to draw it with, the one of the picture if nil.
    place = function(self, widget, sprite, width)
        local texture = self.textures[sprite.texture]
        if texture == nil or texture.width == 0 or texture.height == 0 then
            widget:set_visible(false)
            return
        end
        widget:set_image(texture.image)
        widget:set_x(0, sprite.x)
        widget:set_y(0, sprite.y)
        widget:set_width(width or sprite.width)
        widget:set_height(sprite.height)
        widget:set_image_region(
            sprite.u / texture.width, sprite.v / texture.height,
            (sprite.u + sprite.u_size) / texture.width, (sprite.v + sprite.v_size) / texture.height
        )
    end,

    --- Shows the pictures of a version of the chase.
    --
    -- @param hud The pictures, HighwayData.hud.
    -- @param arcade True for the arcade version.
    -- @param health_full The health that the characters start with.
    -- @param best The best score, shown in the arcade version.
    show = function(self, hud, arcade, health_full, best)
        self.hud = hud
        self.arcade = arcade
        self.health_full = health_full
        self.textures = arcade and hud.arcade_textures or hud.story_textures
        self.frame = 0
        self.gauges = {}
        for id = 0, 4 do
            local gauge = hud.gauges[id]
            local widget = self:widget("Gauge" .. id)
            if gauge ~= nil and not arcade then
                self.gauges[id] = {face = 1, flash = 0, health = health_full}
                self:place(self:widget("Gauge" .. id .. ".Frame"), gauge.frame)
                local frame = gauge.frame_colour
                self:widget("Gauge" .. id .. ".Frame"):set_colour(frame[1], frame[2], frame[3])
                self:draw_gauge(id, health_full)
            end
            widget:set_visible(gauge ~= nil and not arcade)
        end
        for _, name in ipairs({"Best", "Score"}) do
            self:widget(name):set_visible(arcade)
            if arcade then
                local counter = name == "Best" and hud.best or hud.score
                self:place(self:widget(name .. ".Banner"), counter.banner)
            end
        end
        if arcade then
            self:draw_counter("Best", hud.best, best)
            self:draw_counter("Score", hud.score, 0)
        end
        ui_manager:get_widget("HighwayHud"):set_visible(true)
    end,

    --- Hides the pictures.
    hide = function(self)
        ui_manager:get_widget("HighwayHud"):set_visible(false)
        self.hud = nil
    end,

    --- Draws the digits of a number after a banner, with its zeros on the left.
    --
    -- @param name Name of the widget of the counter.
    -- @param counter Its pictures.
    -- @param number The number.
    draw_counter = function(self, name, counter, number)
        local places = #counter.places
        number = math.max(0, math.min(math.floor(number), 10 ^ places - 1))
        for place = 1, places do
            local digit = math.floor(number / 10 ^ (places - place)) % 10
            local sprite = {}
            for key, value in pairs(counter.places[place]) do sprite[key] = value end
            sprite.u = counter.digits[digit][1]
            sprite.v = counter.digits[digit][2]
            self:place(self:widget(name .. ".Digit" .. place), sprite)
        end
    end,

    --- Draws a gauge as ff7.exe does: the portrait with its face, dark without health, and the bar, as long as the
    -- health and in the colour of the flash, if any.
    --
    -- @param id Number of the character in the chase.
    -- @param health The health it has.
    draw_gauge = function(self, id, health)
        local gauge = self.hud.gauges[id]
        local state = self.gauges[id]
        local portrait = self:widget("Gauge" .. id .. ".Portrait")
        self:place(portrait, gauge.faces[state.face])
        local colour = health > 0 and gauge.colour or gauge.dead_colour
        portrait:set_colour(colour[1], colour[2], colour[3])
        local bar = self:widget("Gauge" .. id .. ".Bar")
        local length = 0
        if health > 0 and self.health_full > 0 then
            length = math.floor(health * self.hud.bar_length / self.health_full) - 1
        end
        bar:set_visible(length > 0)
        if length > 0 then
            self:place(bar, gauge.bar, length)
            colour = state.flash > 0 and gauge.flash_colours[state.flash] or gauge.bar_colour
            bar:set_colour(colour[1], colour[2], colour[3])
        end
    end,

    --- Updates the pictures to a frame of the chase.
    --
    -- Each frame, as ff7.exe does: a character who is hit has the flash of its bar start, one with its eyes open
    -- and enough health may start blinking, and the faces of the blink go by.
    --
    -- @param frame The frame of the chase.
    -- @param health A function that gives the health of a character by its number.
    -- @param score The score.
    update = function(self, frame, health, score)
        if self.hud == nil then return end
        if self.arcade then
            self:draw_counter("Score", self.hud.score, score)
            return
        end
        local frames = frame - self.frame
        if frames <= 0 then return end
        self.frame = frame
        for id, state in pairs(self.gauges) do
            local gauge = self.hud.gauges[id]
            local now = health(id)
            if now < state.health then state.flash = 1
            elseif state.flash > 0 then state.flash = state.flash + frames - 1 end
            state.health = now
            for _ = 1, frames do
                if math.random(0, self.hud.blink_chance - 1) == 0 and state.face == 1
                  and now > self.hud.blink_health then
                    state.face = #gauge.faces
                end
                if state.face > 1 then state.face = state.face - 1 end
            end
            if state.flash > #gauge.flash_colours then state.flash = 0 end
            self:draw_gauge(id, now)
            if state.flash > 0 then state.flash = state.flash + 1 end
        end
    end,
}
