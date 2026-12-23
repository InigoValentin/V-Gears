if UiContainer == nil then UiContainer = {} end

--- The pictures over the chocobo race, as ff7.exe draws them.
--
-- The installer records them by running the code of ff7.exe that draws them, in ChocoboData.hud: each one is a part of
-- a texture, placed in a screen of 320 x 240. The heads of the racers go down the left side in the order of the race,
-- each with the number of its place, and the first two to finish wear a crown. On the right there is the map of the
-- track with a dot of the colour of each racer, and when the player steers there are also the tube of stamina on the
-- left (it flickers when the chocobo is tired) and a label that says if the chocobo goes on its own.
--
-- Chocobo.play shows it when the race starts and updates it every frame.
UiContainer.ChocoboHud = {

    --- ChocoboData.hud.
    hud = nil,

    --- The pictures of the scene being used, by kind, from the recorded ones.
    scene = nil,

    --- The racers from the one in the first place, each as {index, look, finished place or nil}.
    order = nil,

    --- True when the player steers: the tube of stamina and the label are drawn.
    manual = false,

    on_start = function(self)
        return 0
    end,

    on_button = function(self, button, event)
        return 0
    end,

    --- The widget at a path inside the screen.
    widget = function(self, path)
        return ui_manager:get_widget("ChocoboHud.Container." .. path)
    end,

    --- The name of the image of a picture, without folder and extension.
    image_name = function(self, sprite)
        local texture = self.hud.textures[sprite.slot]
        if texture == nil then return nil end
        return texture.image:match("([^/]+)%.png$")
    end,

    --- Sorts the pictures of a recorded scene by what they are, by the name of their textures: the heads, the numbers,
    -- the crowns, the map, the label and the tube. The rectangles of one colour are the dots, six of them, and the bar
    -- of the stamina, which is alone.
    classify = function(self, sprites)
        local kinds = {bubbles = {}, heads = {}, crowns = {}, dots = {}, other = {}}
        local plain = {}
        for _, sprite in ipairs(sprites) do
            if sprite.u == nil then
                plain[sprite.slot] = plain[sprite.slot] or {}
                table.insert(plain[sprite.slot], sprite)
            else
                local name = self:image_name(sprite)
                if name == "bu" then
                    table.insert(kinds.bubbles, sprite)
                elseif name == "bv" then
                    table.insert(kinds.heads, sprite)
                elseif name == "bs" or name == "bt" then
                    if kinds.crowns[name] == nil then kinds.crowns[name] = sprite end
                elseif name ~= nil and kinds.other[name] == nil then
                    kinds.other[name] = sprite
                end
            end
        end
        for _, group in pairs(plain) do
            if #group > 1 then kinds.dots = group else kinds.bar = group[1] end
        end
        return kinds
    end,

    --- Places a widget as a picture of the data.
    place = function(self, widget, sprite)
        local texture = self.hud.textures[sprite.slot]
        if sprite.u == nil then
            -- A rectangle of one colour.
            widget:set_image("chocobo/plain.png")
            widget:set_x(0, sprite.x)
            widget:set_y(0, sprite.y)
            widget:set_width(sprite.width)
            widget:set_height(sprite.height)
            widget:set_image_region(0, 0, 1, 1)
            widget:set_colour(sprite.colour[1], sprite.colour[2], sprite.colour[3])
            widget:set_visible(true)
            return
        end
        if texture == nil or texture.width == 0 or texture.height == 0 then
            widget:set_visible(false)
            return
        end
        -- The textures with more palettes have a file for each: the first has the name of the texture.
        local image = texture.image
        if sprite.palette ~= nil and sprite.palette > 0 then image = image:gsub("%.png$", "_" .. sprite.palette .. ".png") end
        widget:set_image(image)
        widget:set_x(0, sprite.x)
        widget:set_y(0, sprite.y)
        widget:set_width(sprite.width)
        widget:set_height(sprite.height)
        widget:set_image_region(sprite.u, sprite.v, sprite.u + sprite.u_size, sprite.v + sprite.v_size)
        widget:set_colour(1, 1, 1)
        widget:set_visible(true)
    end,

    --- Shows the pictures when the race starts.
    --
    -- @param manual True when the player steers the chocobo.
    show = function(self, manual)
        self.hud = ChocoboData ~= nil and ChocoboData.hud or nil
        self.manual = manual
        self.order = nil
        ui_manager:get_widget("ChocoboHud.Texts.Banner"):set_visible(false)
        ui_manager:get_widget("ChocoboHud"):set_visible(true)
        if self.hud == nil then return end
        local scenes = self.hud
        self.automatic = self:classify(scenes.automatic)
        self.manual_kinds = self:classify(scenes.manual)
        self.empty = self:classify(scenes.manual_empty)
        self.tired = self:classify(scenes.manual_tired)
        self.flash = self:classify(scenes.manual_flash)
        self.sequence = self:classify(scenes.manual_sequence)
        self.finished = self:classify(scenes.manual_finished)
        self.scene = manual and self.manual_kinds or self.automatic
        for _, name in ipairs({"Crown1", "Crown2", "Label", "Tube", "Bar"}) do self:widget(name):set_visible(false) end
        local map = nil
        for name, sprite in pairs(self.scene.other) do
            if name == "bx" or name == "by" then map = sprite end
        end
        if map ~= nil then self:place(self:widget("Map"), map) end
    end,

    --- Hides the screen.
    hide = function(self)
        ui_manager:get_widget("ChocoboHud"):set_visible(false)
    end,

    --- Writes a text in the middle, or nothing.
    --
    -- @param text The text, nil to hide it.
    banner = function(self, text)
        local widget = ui_manager:get_widget("ChocoboHud.Texts.Banner")
        widget:set_visible(text ~= nil)
        if text ~= nil then ui_manager:get_widget("ChocoboHud.Texts.Banner.Value"):set_text(text) end
    end,

    --- Sorts the racers as ff7.exe does, by the place they finished in or, while they run, by their place now.
    sort = function(self, racers)
        local order = {}
        for index, racer in ipairs(racers) do
            local key = racer.finished > 0 and racer.finished or racer.rank + 10
            table.insert(order, {index = index, racer = racer, key = key})
        end
        table.sort(order, function(a, b)
            if a.key ~= b.key then return a.key < b.key end
            return a.index < b.index
        end)
        self.order = order
    end,

    --- Draws the pictures.
    --
    -- @param racers The racers, chocobo_module:get_racers().
    -- @param clock The ticks of the race.
    update = function(self, racers, clock)
        if self.hud == nil or #racers == 0 then return end
        -- The order is the one of every 16 ticks, as in ff7.exe.
        if self.order == nil or clock % 16 == 0 then self:sort(racers) end
        local scene = self.scene
        local first_dot = scene.dots[1]
        local second_dot = scene.dots[2]
        local scale_x, scale_y = 0, 0
        if first_dot ~= nil and second_dot ~= nil then
            scale_x = (second_dot.x - first_dot.x) / self.hud.step_x
            scale_y = (second_dot.y - first_dot.y) / self.hud.step_z
        end
        for slot = 1, 6 do
            local entry = self.order[slot]
            local bubble = scene.bubbles[slot]
            local head = scene.heads[slot]
            if entry ~= nil and bubble ~= nil and head ~= nil then
                local racer = entry.racer
                local kind
                if racer.finished > 0 then
                    -- A racer that is in has its head from the places of the finish.
                    kind = self.finished.heads[racer.finished] or head
                else
                    -- The face of a racer shows how it is: tired, or with no breath left at all.
                    local face = 0
                    if racer.tired then face = racer.stamina <= 5 and 5 or 1 end
                    kind = scene.heads[face + 1] or head
                end
                -- Each racer has the colour of its chocobo; the player has the one it chose when it steers.
                local palette = self.hud.palettes[entry.index] or 0
                if entry.index == 1 and self.manual and racer.body >= 0 then
                    palette = self.hud.player_palettes[racer.body + 1] or palette
                end
                -- The bubble has the number of the racer, the one of its pair on the board of bets, not the one of
                -- the place: the pictures of the recording are in the order of the racers, the position is the one of
                -- the place.
                local digit = scene.bubbles[entry.index] or bubble
                local shown_bubble = {slot = digit.slot, x = bubble.x, y = bubble.y, width = digit.width,
                    height = digit.height, u = digit.u, v = digit.v, u_size = digit.u_size, v_size = digit.v_size,
                    palette = digit.palette, tint = digit.tint}
                self:place(self:widget("Bubble" .. slot), shown_bubble)
                local shown = {slot = kind.slot, x = head.x, y = head.y, width = head.width, height = head.height,
                    u = kind.u, v = kind.v, u_size = kind.u_size, v_size = kind.v_size, palette = palette}
                self:place(self:widget("Head" .. slot), shown)
            else
                self:widget("Bubble" .. slot):set_visible(false)
                self:widget("Head" .. slot):set_visible(false)
            end
        end
        -- The crowns are over the first two heads when they are in, the same racers that came first and second.
        for number, name in ipairs({"bs", "bt"}) do
            local crown = scene.crowns[name]
            local entry = self.order[number]
            local widget = self:widget("Crown" .. number)
            if crown ~= nil and entry ~= nil and entry.racer.finished == number then
                self:place(widget, crown)
            else
                widget:set_visible(false)
            end
        end
        -- The dots of the map, where the racers are; the one of the player flashes. The racers that are in have none.
        for index, racer in ipairs(racers) do
            local dot = scene.dots[index]
            local widget = self:widget("Dot" .. index)
            if dot ~= nil and racer.finished == 0 then
                -- The recorded dots are the ones of the racers at the beginning of the track.
                local shown = {slot = dot.slot, x = first_dot.x + math.floor(racer.x * scale_x),
                    y = first_dot.y + math.floor(racer.z * scale_y), width = dot.width, height = dot.height,
                    colour = dot.colour}
                if index == 1 and clock % 16 >= 8 and self.flash.dots[1] ~= nil then
                    shown.colour = self.flash.dots[1].colour
                end
                self:place(widget, shown)
            else
                widget:set_visible(false)
            end
        end
        if not self.manual then return end
        local player = racers[1]
        local tired = player.tired and clock % 8 >= 4
        local tube = nil
        local source = tired and self.tired or self.manual_kinds
        for name, sprite in pairs(source.other) do
            if name == "cb" or name == "cc" then tube = sprite end
        end
        if tube ~= nil then self:place(self:widget("Tube"), tube) end
        -- The label says if the chocobo goes on its own, which it does when the player is in.
        local labels = player.finished > 0 and self.sequence or self.manual_kinds
        for name, sprite in pairs(labels.other) do
            if name == "bz" or name == "ca" then self:place(self:widget("Label"), sprite) end
        end
        -- The bar of the stamina grows from its bottom.
        local full, empty = self.manual_kinds.bar, self.empty.bar
        if full ~= nil and empty ~= nil and player.max_stamina > 0 then
            local fraction = math.max(0, math.min(1, player.stamina / player.max_stamina))
            local height = empty.height + (full.height - empty.height) * fraction
            local bottom = full.y + full.height
            local bar = {slot = full.slot, x = full.x, y = bottom - height, width = full.width, height = height,
                colour = full.colour}
            self:place(self:widget("Bar"), bar)
        end
    end,
}
