if UiContainer == nil then UiContainer = {} end

--- The bits that two numbers (not negative) have both. The Lua of the engine has no operators for bits.
local function band(a, b)
    local result, bit = 0, 1
    while a > 0 and b > 0 do
        if a % 2 == 1 and b % 2 == 1 then result = result + bit end
        a, b, bit = math.floor(a / 2), math.floor(b / 2), bit * 2
    end
    return result
end

--- The time and the speed written over the snowboard race, as ff7.exe writes them.
--
-- The installer reads them from ff7.exe, in SnowboardData.hud: the font (a texture and, for each code, the part of
-- it that is its glyph), the texts as lists of codes, and where they go on a screen of 640 x 480. The time has
-- two digits of minutes, two of seconds and, in the Gold Saucer, three of thousandths (two in the story); the
-- Gold Saucer also shows the best time below it. The speed is shown in three digits, without the zeros on the left.
--
-- Snowboard.play shows them when the race starts, and updates them while it runs.
UiContainer.SnowboardHud = {

    --- The data of the texts, SnowboardData.hud.
    hud = nil,

    --- True in the story, false in the Gold Saucer.
    story = true,

    --- The speed shown, which ff7.exe changes every other frame.
    speed = 0,

    --- The sprites of each text in snowboard_hud.xml.
    GLYPHS = 12,

    --- The widget at a path inside the screen.
    widget = function(self, path)
        return ui_manager:get_widget("SnowboardHud.Container." .. path)
    end,

    --- Writes a text as 0x725bb4 does: a space moves the next glyph on, a glyph moves it on by its width less the
    -- overlap, and the marks are drawn over the glyph before them without moving it.
    --
    -- @param name Name of the widget of the text.
    -- @param codes The codes of the text.
    -- @param x Where it starts.
    -- @param y Its top.
    -- @param grey How bright it is, from 0 to 255; 255 if nil.
    write = function(self, name, codes, x, y, grey)
        local colour = (grey or 255) / 255
        local hud = self.hud
        local texture = "snowboard/" .. hud.texture .. ".png"
        local glyph_widget = 1
        local last = nil
        for _, code in ipairs(codes) do
            if code == 0 then break end
            local glyph = hud.glyphs[code]
            if code == 32 then
                x = x + hud.space
            elseif glyph ~= nil then
                local left, top = x, y
                if code >= hud.mark_first and code <= hud.mark_last then
                    local width = last ~= nil and last.width or 0
                    left = x - math.floor(width / 2) - hud.mark_x
                    top = y - hud.mark_y
                else
                    x = x + glyph.width - hud.overlap
                    last = glyph
                end
                local sprite = glyph_widget <= self.GLYPHS and self:widget(name .. ".Glyph" .. glyph_widget) or nil
                if sprite ~= nil then
                    sprite:set_image(texture)
                    sprite:set_x(0, left)
                    sprite:set_y(0, top)
                    sprite:set_width(glyph.width)
                    sprite:set_height(glyph.height)
                    sprite:set_image_region(
                        glyph.u / 256, glyph.v / 256, (glyph.u + glyph.width) / 256, (glyph.v + glyph.height) / 256
                    )
                    sprite:set_colour(colour, colour, colour)
                    sprite:set_visible(true)
                    glyph_widget = glyph_widget + 1
                end
            end
        end
        -- Some texts have fewer sprites.
        for unused = glyph_widget, self.GLYPHS do
            local sprite = self:widget(name .. ".Glyph" .. unused)
            if sprite ~= nil then sprite:set_visible(false) end
        end
        self:widget(name):set_visible(true)
    end,

    --- A time as a text, as 0x723645 and 0x7235aa make it: the digits of the minutes, seconds and thousandths go
    -- in the places of the zeros of the text, and the story leaves out the last one.
    --
    -- @param text The text with the places of the digits.
    -- @param digit The code of the digit 0.
    -- @param time The time, in thousandths of a second.
    time_text = function(self, text, digit, time)
        local minutes = math.floor(time / 60000)
        local seconds = math.floor((time - minutes * 60000) / 1000)
        local thousandths = time - minutes * 60000 - seconds * 1000
        local digits = {
            math.floor(minutes / 10) % 10, minutes % 10, math.floor(seconds / 10), seconds % 10,
            math.floor(thousandths / 100), math.floor(thousandths / 10) % 10, thousandths % 10
        }
        local places = {1, 2, 4, 5, 7, 8, 9}
        local codes = {}
        for i, code in ipairs(text) do codes[i] = code end
        for i, place in ipairs(places) do codes[place] = digit + digits[i] end
        if self.story then codes[9] = 0 end
        return codes
    end,

    --- Shows the texts.
    --
    -- @param hud The data, SnowboardData.hud.
    -- @param story True in the story, false in the Gold Saucer.
    show = function(self, hud, story)
        self.hud = hud
        self.story = story
        self.speed = 0
        self:widget("BestLabel"):set_visible(false)
        self:widget("Best"):set_visible(false)
        ui_manager:get_widget("SnowboardHud"):set_visible(true)
    end,

    --- Hides the texts.
    hide = function(self)
        self:hide_results()
        ui_manager:get_widget("SnowboardHud"):set_visible(false)
        self.hud = nil
    end,

    --- Hides the result of a race and its menu.
    hide_results = function(self)
        self:widget("ResultWindow"):set_visible(false)
        for line = 1, 5 do
            for _, part in ipairs({"Label", "Number", "Suffix"}) do self:widget("Line" .. line .. part):set_visible(false) end
        end
        self:widget("Stamp"):set_visible(false)
        self:widget("MenuWindow"):set_visible(false)
        for item = 1, 4 do self:widget("MenuItem" .. item):set_visible(false) end
        self:widget("Cursor"):set_visible(false)
    end,

    --- Places a sprite over a rectangle of the screen, with an image of the minigame.
    --
    -- @param name Name of the sprite.
    -- @param texture Name of the image.
    -- @param x Left.
    -- @param y Top.
    -- @param width Width.
    -- @param height Height.
    -- @param u0 Left of the image, from 0 to 1 (0 if nil).
    -- @param v0 Top of the image.
    -- @param u1 Right of the image (1 if nil).
    -- @param v1 Bottom of the image.
    picture = function(self, name, texture, x, y, width, height, u0, v0, u1, v1)
        local sprite = self:widget(name)
        sprite:set_image("snowboard/" .. texture .. ".png")
        sprite:set_x(0, x)
        sprite:set_y(0, y)
        sprite:set_width(width)
        sprite:set_height(height)
        sprite:set_image_region(u0 or 0, v0 or 0, u1 or 1, v1 or 1)
        sprite:set_visible(width > 0 and height > 0)
    end,

    --- The grey that blinks, as 0x7247ac makes it.
    --
    -- @param results The data of the result, SnowboardData.results.
    -- @param frame The frame of the race.
    -- @return The grey, from 0 to 255.
    blink = function(self, results, frame)
        local t = band(frame, results.blink_mask)
        if t >= results.blink_half then t = results.blink_top - t end
        return math.min(255, t * 2 ^ results.blink_shift + results.blink_base)
    end,

    --- A number of three digits, as 0x72578e writes it: without the zeros on the left.
    --
    -- @param results The data of the result, SnowboardData.results.
    -- @param value The number.
    -- @return The codes of the text.
    number = function(self, results, value)
        local codes = {}
        for i, code in ipairs(results.number_text) do codes[i] = code end
        local hundreds = math.floor(value / 100) % 10
        local tens = math.floor(value / 10) % 10
        if hundreds ~= 0 then codes[1] = results.digit + hundreds end
        if hundreds ~= 0 or tens ~= 0 then codes[2] = results.digit + tens end
        codes[3] = results.digit + value % 10
        return codes
    end,

    --- Shows the result of a race, as 0x72542c draws it: the window grows from its middle, then its lines come
    -- one after another. The line of the total blinks.
    --
    -- @param results The data of the result, SnowboardData.results.
    -- @param values The numbers of the lines: form, time, balloons, total and best.
    -- @param frames The frames since the result is shown.
    -- @param frame The frame of the race, for the blinking.
    show_results = function(self, results, values, frames, frame)
        if self.hud == nil then return end
        local k = math.floor(math.min(frames * 2 ^ results.window_shift, results.window_max) / 2 ^ results.window_shift)
        if k > 0 then
            self:picture(
              "ResultWindow", results.window_texture, results.window_x - results.window_step_x * k,
              results.window_y - results.window_step_y * k, results.window_step_width * k, results.window_step_height * k
            )
        end
        local lines = 0
        if frames >= results.line_start then
            lines = math.min(math.floor((frames - results.line_start) / 2 ^ results.line_shift) + 1, #results.labels)
        end
        -- The total, the fourth line, blinks.
        local total_line = 4
        for line = 1, #results.labels do
            if line <= lines then
                local grey = line == total_line and self:blink(results, frame) or nil
                local y = results.line_y[line]
                self:write("Line" .. line .. "Label", results.labels[line], results.label_x, y, grey)
                self:write("Line" .. line .. "Number", self:number(results, values[line] or 0), results.number_x, y, grey)
                self:write("Line" .. line .. "Suffix", results.suffixes[line], results.suffix_x, y, grey)
            else
                for _, part in ipairs({"Label", "Number", "Suffix"}) do self:widget("Line" .. line .. part):set_visible(false) end
            end
        end
    end,

    --- Shows the ranking of the time attack, as 0x725840 draws it: the window grows from its middle, and then the
    -- rows of the five best times of the course come one after another; the row of the time just made blinks.
    --
    -- @param results The data of the result, SnowboardData.results.
    -- @param course The course, from 1.
    -- @param times The five best times, 0 for none.
    -- @param rank The place of the time just made, from 0 (5 if it is not among them).
    -- @param frames The frames since the ranking is shown.
    -- @param frame The frame of the race, for the blinking.
    show_ranking = function(self, results, course, times, rank, frames, frame)
        if self.hud == nil then return end
        local k = math.floor(math.min(frames * 2 ^ results.rank_shift, results.rank_max) / 2 ^ results.rank_shift)
        if k > 0 then
            self:picture(
              "ResultWindow", results.window_texture, results.rank_x - k * 2 ^ results.rank_x_shift,
              results.rank_y - k * results.rank_y_step, k * 2 ^ results.rank_width_shift, k * results.rank_height_step
            )
        end
        local rows = math.min(math.floor((frames - results.rank_start) / 2 ^ results.rank_row_shift), results.rank_rows)
        if rows <= 0 then return end
        local header = {}
        for i, code in ipairs(results.rank_header) do header[i] = code end
        header[results.rank_letter] = results.rank_letter_base + course - 1
        self:write("Line1Suffix", header, results.rank_header_x, results.rank_header_y)
        local grey = rank <= 4 and self:blink(results, frame) or nil
        local hud = self.hud
        for row = 1, rows do
            local y = results.rank_row_y[row]
            local shown = row - 1 == rank and grey or nil
            self:write("Line" .. row .. "Label", results.rank_labels[row], results.rank_label_x, y, shown)
            local time = times[row] or 0
            local codes = time ~= 0 and self:time_text(hud.best_text, hud.best_digit, time) or hud.no_best_text
            self:write("Line" .. row .. "Number", codes, results.rank_time_x, y, shown)
        end
    end,

    --- Shows the picture of a result (0x725193).
    --
    -- @param results The data of the result, SnowboardData.results.
    -- @param number The number of the picture, from 1.
    show_stamp = function(self, results, number)
        local p = results.pictures[number]
        if p == nil then return end
        self:picture("Stamp", p.texture, p.x, p.y, p.width, p.height, p.u0, p.v0, p.u1, p.v1)
    end,

    --- Shows the menu after the result (0x723888): its window, its items and the cursor at the one chosen,
    -- which blinks.
    --
    -- @param results The data of the result, SnowboardData.results.
    -- @param choice The item chosen, from 1.
    -- @param frame The frame of the race, for the blinking.
    show_menu = function(self, results, choice, frame)
        if self.hud == nil then return end
        local w = results.menu_window
        self:picture("MenuWindow", results.window_texture, w[1], w[2], w[3], w[4])
        local grey = self:blink(results, frame)
        for item = 1, 4 do
            local codes = results.menu_items[item]
            if codes ~= nil then
                local y = results.menu_y + (item - 1) * results.menu_spacing
                self:write("MenuItem" .. item, codes, results.menu_x, y, item == choice and grey or nil)
            else
                self:widget("MenuItem" .. item):set_visible(false)
            end
        end
        self:write(
          "Cursor", results.cursor, results.cursor_x, results.menu_y + (choice - 1) * results.menu_spacing, grey
        )
    end,

    --- Updates the texts, as 0x723280 does.
    --
    -- @param frame The frame of the race.
    -- @param time The time of the race, in thousandths of a second.
    -- @param timed False when the Gold Saucer has no time to show yet, and dashes are shown.
    -- @param best The best time of the course in the Gold Saucer, nil for none.
    -- @param speed The speed of the rider.
    update = function(self, frame, time, timed, best, speed)
        local hud = self.hud
        if hud == nil then return end
        self:write("TimeLabel", hud.time_label, hud.time_x, hud.time_y)
        if self.story or timed then
            self:write("Time", self:time_text(hud.time_text, hud.time_digit, time), hud.time_x + hud.time_digits_x, hud.time_y)
        else
            self:write("Time", hud.no_time_text, hud.time_x + hud.time_digits_x, hud.time_y)
        end
        if not self.story then
            local y = hud.time_y + hud.best_y
            self:write("BestLabel", hud.best_label, hud.time_x, y)
            if best ~= nil and best > 0 then
                self:write("Best", self:time_text(hud.best_text, hud.best_digit, best), hud.time_x + hud.time_digits_x, y)
            else
                self:write("Best", hud.no_best_text, hud.time_x + hud.time_digits_x, y)
            end
        end
        if frame % 2 == 1 then self.speed = math.floor(speed * hud.speed_scale / 2 ^ hud.speed_shift) end
        local shown = self.speed % 1000
        local hundreds, tens, units = math.floor(shown / 100), math.floor(shown / 10) % 10, shown % 10
        local codes = {}
        for i, code in ipairs(hud.speed_text) do codes[i] = code end
        -- The digits go after the first code of the text.
        if hundreds ~= 0 then codes[3] = hud.speed_digit + hundreds end
        if hundreds ~= 0 or tens ~= 0 then codes[4] = hud.speed_digit + tens end
        codes[5] = hud.speed_digit + units
        self:write("Speed", codes, hud.speed_x, hud.speed_y)
    end,
}
