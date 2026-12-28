if UiContainer == nil then UiContainer = {} end

--- The panels, gauges and texts that ff7.exe draws over the submarine minigame.
--
-- The installer reads them from ff7.exe, in SubmarineData.hud: a list of pieces, each with the quarter of the
-- texture of the panels it is taken from (hud a, b, c and d), its place and size on a screen of 640 x 480, the part
-- of the quarter (in its pixels, which are the pixels of the screen) and the colour of its corners. For now they are
-- drawn as they are when the ship starts.
UiContainer.SubmarineHud = {

    --- The sprites that the screen has.
    PIECES = 160,

    --- The names of the images of the quarters of the textures (without the palette and the extension): the one of
    -- the panels and the one of the texts. The texture has 8 palettes (the colours of the pictures change with them):
    -- the installer saves the first with this name and the others with _p and their number.
    TEXTURES = {
        {
            "submarine/submarine_huda", "submarine/submarine_hudb", "submarine/submarine_hudc",
            "submarine/submarine_hudd"
        },
        {
            "submarine/submarine_texta", "submarine/submarine_textb", "submarine/submarine_textc",
            "submarine/submarine_textd"
        },
    },

    --- The pieces of the table of ff7.exe, by their order in it (SubmarineData.hud[].index), once shown.
    pieces = {},

    --- The name of the image of a quarter of a texture with a palette.
    --
    -- @param texture 1 for the panels, 2 for the texts.
    -- @param page The quarter, from 1 to 4.
    -- @param mode The palette, from 0 to 7 (the mode of the picture in ff7.exe).
    image = function(self, texture, page, mode)
        local name = self.TEXTURES[texture or 1][page]
        if (mode or 0) > 0 then name = name .. "_p" .. mode end
        return name .. ".png"
    end,

    --- The flags (bits) of the pieces that only show with them, by the number of the sprite.
    flagged = {},

    --- The widget at a path inside the screen.
    widget = function(self, path)
        return ui_manager:get_widget("SubmarineHud.Container." .. path)
    end,

    --- A part of a number of 32 bits: the byte that begins at the bit (0 to 24).
    byte = function(self, value, bit)
        return math.floor(value / 2 ^ bit) % 256
    end,

    --- The pictures that change with the ship, by their number in the order of ff7.exe (SubmarineData.hud[].index):
    -- the depth (a box and its four digits), the speed (a box, the sign and three digits) and the compass (two
    -- pieces of a strip). They are drawn by `update`. The way they move was measured by running the code of ff7.exe
    -- with different states (see doc/TODO.md); the exe has it in the functions 0x788e96 and the ones around.
    --- The first of the four lamps of the launchers (their pieces are the next four).
    LAMP_FIRST = 51,
    DYNAMIC_FIRST = 20,
    DYNAMIC_LAST = 31,
    --- The four digits of the clock.
    CLOCK_FIRST = 57,
    CLOCK_LAST = 60,

    --- The zeros of the panels of the target and of the score (the numbers of the pieces of the table of ff7.exe),
    -- that `update` draws with the digits of the font of the texts (0x789201 and 0x789485: a digit is 16 pixels of the
    -- table to the right of the one before, and 14 is a blank).
    TARGET_DIGITS = {122, 123, 125, 126},
    SCORE_DIGITS = {132, 133, 134, 135, 136},

    --- The flags that are on (see `set_flags`), and the numbers that the panels show (see `set_result`).
    mask = 0,
    result = nil,

    --- Tells if a piece of the table is a zero that the numbers replace.
    is_digit = function(self, index)
        for _, number in ipairs(self.TARGET_DIGITS) do if number == index then return true end end
        for _, number in ipairs(self.SCORE_DIGITS) do if number == index then return true end end
        return false
    end,

    --- The sprites of the changing pictures that are in use.
    dynamic_used = 0,

    --- Draws a part of the texture of the panels (512 x 512 as the four quarters) over the screen.
    --
    -- @param x Left, in the screen of 640 x 480.
    -- @param y Top.
    -- @param u Left of the part of the texture, in the pixels of the table of ff7.exe (half the pixels of the screen).
    -- @param v Top.
    -- @param width Width of the part, in the same pixels.
    -- @param height Height.
    -- @param mode The palette, 0 if it is not said.
    -- @param texture 1 for the panels (the default) or 2 for the texts.
    dynamic = function(self, x, y, u, v, width, height, mode, texture)
        -- The screen shows them at twice the size, and the texture has four quarters of 256 pixels.
        local u2, v2, w2, h2 = u * 2, v * 2, width * 2, height * 2
        local pieces_u = {{u2, w2}}
        if u2 < 256 and u2 + w2 > 256 then pieces_u = {{u2, 256 - u2}, {256, u2 + w2 - 256}} end
        local pieces_v = {{v2, h2}}
        if v2 < 256 and v2 + h2 > 256 then pieces_v = {{v2, 256 - v2}, {256, v2 + h2 - 256}} end
        for _, across in ipairs(pieces_u) do
            for _, down in ipairs(pieces_v) do
                self.dynamic_used = self.dynamic_used + 1
                local sprite = self:widget("Dyn" .. self.dynamic_used)
                if sprite ~= nil then
                    local page = (across[1] >= 256 and 1 or 0) + (down[1] >= 256 and 2 or 0) + 1
                    local left = across[1] % 256
                    local top = down[1] % 256
                    sprite:set_image(self:image(texture or 1, page, mode))
                    sprite:set_x(0, x + across[1] - u2)
                    sprite:set_y(0, y + down[1] - v2)
                    sprite:set_width(across[2])
                    sprite:set_height(down[2])
                    sprite:set_image_region(left / 256, top / 256, (left + across[2]) / 256, (top + down[2]) / 256)
                    sprite:set_colour(1, 1, 1)
                    sprite:set_visible(true)
                end
            end
        end
    end,

    --- A digit of the font of the texts, in the place of the piece of the table that has its zero.
    --
    -- @param index The number of the piece in the table of ff7.exe.
    -- @param digit From 0 to 9, or 14 for a blank.
    glyph = function(self, index, digit)
        local piece = self.pieces[index]
        if piece == nil then return end
        -- The pieces are in the pixels of the screen, the digits are 32 of them to the right of the one before.
        self:dynamic(piece.x, piece.y, piece.u / 2 + 16 * digit, piece.v / 2, piece.width / 2, piece.height / 2, piece.mode, piece.texture)
    end,

    --- Sets the numbers that the panels of the target and of the score show.
    --
    -- @param down The targets that are destroyed.
    -- @param total The targets of the stage.
    -- @param score The score, from 0 to 99999.
    set_result = function(self, down, total, score)
        self.result = {down = down, total = total, score = score}
    end,

    --- A number of digits (4 by 5 pixels, in the font of the gauges) from the left.
    digits = function(self, x, y, value, count)
        for place = count - 1, 0, -1 do
            local digit = math.floor(value / 10 ^ place) % 10
            self:dynamic(x, y, 200 + 4 * digit, 56, 4, 5)
            x = x + 8
        end
    end,

    --- Updates the pictures that change with the ship.
    --
    -- @param depth The depth, in units of the models (a cell of the map is 64).
    -- @param speed The speed, in raw units of ff7.exe (12288 is the top gear).
    -- @param yaw The heading, in 4096 to the turn.
    -- @param pitch The pitch, in 4096 to the turn (the nose up is positive).
    -- @param health The health of the ship (16384 is full).
    -- @param seconds The time that is left, in seconds.
    update = function(self, depth, speed, yaw, pitch, health, seconds)
        for number = self.DYNAMIC_LAST + 1, 24 do
            local sprite = self:widget("Dyn" .. number)
            if sprite ~= nil then sprite:set_visible(false) end
        end
        self.dynamic_used = 0
        -- The depth: the box goes down 7 rows of the table in 32 units, and shows the depth in units.
        local top = 26 + math.floor(depth * 7 / 32)
        self:dynamic(42, top, 182, 16, 30, 11)
        self:digits(50, top + 6, math.min(9999, math.max(0, depth)), 4)
        -- The speed: the box goes up from the middle by a fraction of the speed, and shows the percent of the top
        -- gear, with its sign.
        local percent = math.floor(math.abs(speed) * 100 / 12288)
        top = 154 - math.floor(speed * 64 / 12288)
        self:dynamic(540, top, 176, 16, 29, 11)
        self:dynamic(560, top + 6, speed == 0 and 248 or (speed > 0 and 240 or 244), 56, 4, 5)
        self:digits(568, top + 6, math.min(999, percent), 3)
        -- The compass: a window of 125 pixels of a strip of 256 that turns with the heading.
        local start = (139 + math.floor(yaw / 16)) % 256
        local first = math.min(125, 256 - start)
        self:dynamic(195, 1, start, 241, first, 9)
        if first < 125 then self:dynamic(195 + 2 * first + 1, 1, 0, 241, 125 - first, 9) end
        -- The clock: minutes and seconds in two digits each (8 by 8 pixels of the panels, in the green palette).
        if seconds ~= nil then
            seconds = math.max(0, math.min(5999, math.floor(seconds)))
            local minutes = math.floor(seconds / 60)
            seconds = seconds % 60
            local places = {
                {536, math.floor(minutes / 10)}, {554, minutes % 10}, {580, math.floor(seconds / 10)}, {598, seconds % 10}
            }
            for _, place in ipairs(places) do
                self:dynamic(place[1], 390, 120 + 8 * place[2], 192, 8, 8, 7)
            end
        end
        -- The pitch: the mark goes up 2 pixels for each 32 units of pitch, and the line at the middle is lit (in the
        -- green palette) when the ship is not level.
        if pitch ~= nil then
            -- (the sprite of the piece number n of the table, from 0, is Piece(n + 1))
            local mark = self:widget("Piece20")
            if mark ~= nil then
                local steps = pitch >= 0 and math.floor(pitch / 32) or -math.floor(-pitch / 32)
                mark:set_y(0, 160 - 2 * steps)
            end
            local level = self:widget("Piece17")
            local piece = self.pieces[16]
            if level ~= nil and piece ~= nil then level:set_image(self:image(piece.texture, piece.page, pitch ~= 0 and 7 or 0)) end
        end
        -- The health: a bar of up to 254 pixels that goes from red (at its left) to a colour that goes from red to
        -- green with the health (at its right).
        if health ~= nil then
            local bar = self:widget("Health")
            if bar ~= nil then
                health = math.max(0, math.min(16384, health))
                local width = math.floor(health * 127 / 16384)
                if width == 0 and health > 0 then width = 1 end
                local green = math.floor(health * 255 / 16384) / 255
                bar:set_width(width * 2)
                bar:set_colours(1, 0, 0, 1 - green, green, 0, 1 - green, green, 0, 1, 0, 0)
                bar:set_visible(width > 0)
            end
        end
        -- The numbers of the panels of the target and of the score, in the places of their zeros.
        if self.result ~= nil then
            if math.floor(self.mask / 0x40) % 2 == 1 then
                local down, total = self.result.down, self.result.total
                local values = {math.floor(down / 10) % 10, down % 10, math.floor(total / 10) % 10, total % 10}
                for place, index in ipairs(self.TARGET_DIGITS) do self:glyph(index, values[place]) end
            end
            if math.floor(self.mask / 0x80) % 2 == 1 then
                -- The zeros before the first digit are blank, but not the last digit.
                local value = self.result.score
                local leading = true
                for place, index in ipairs(self.SCORE_DIGITS) do
                    local digit = math.floor(value / 10 ^ (5 - place)) % 10
                    if digit ~= 0 or place == 5 then leading = false end
                    self:glyph(index, leading and 14 or digit)
                end
            end
        end
        for number = self.dynamic_used + 1, 36 do
            local sprite = self:widget("Dyn" .. number)
            if sprite ~= nil then sprite:set_visible(false) end
        end
    end,

    --- Shows the pieces.
    --
    -- @param hud The data, SubmarineData.hud.
    show = function(self, hud)
        self.flagged = {}
        self.answers = {}
        self.numbers = {}
        self.pieces = {}
        self.mask = 0
        self.result = nil
        for _, piece in ipairs(hud) do self.pieces[piece.index] = piece end
        for number = 1, self.PIECES do
            local sprite = self:widget("Piece" .. number)
            local piece = hud[number]
            if sprite ~= nil then
                if piece == nil or (piece.index >= self.DYNAMIC_FIRST and piece.index <= self.DYNAMIC_LAST)
                  or (piece.index >= self.CLOCK_FIRST and piece.index <= self.CLOCK_LAST) or self:is_digit(piece.index) then
                    sprite:set_visible(false)
                else
                    sprite:set_image(self:image(piece.texture, piece.page, piece.mode))
                    sprite:set_x(0, piece.x)
                    sprite:set_y(0, piece.y)
                    sprite:set_width(piece.width)
                    sprite:set_height(piece.height)
                    sprite:set_image_region(
                        piece.u / 256, piece.v / 256, (piece.u + piece.width) / 256, (piece.v + piece.height) / 256
                    )
                    -- 0x80 in a channel is the colour of the texture.
                    local colour = piece.colour[1]
                    sprite:set_colour(
                        math.min(1, self:byte(colour, 16) / 128), math.min(1, self:byte(colour, 8) / 128),
                        math.min(1, self:byte(colour, 0) / 128)
                    )
                    sprite:set_visible((piece.flag or 0) == 0)
                    if (piece.flag or 0) ~= 0 then self.flagged[number] = piece.flag end
                    if piece.mode_no ~= nil then self.answers[number] = piece end
                    if piece.flag == 0 then self.numbers[piece.index] = number end
                end
            end
        end
        ui_manager:get_widget("SubmarineHud"):set_visible(true)
    end,

    --- Shows the pieces of the windows that the flags ask for (the bits of 0xe65d40 of ff7.exe: 1 and 4 are the help).
    --
    -- @param mask The flags that are on.
    set_flags = function(self, mask)
        self.mask = mask
        local flash = ui_manager:get_widget("SubmarineHud.Flash")
        if flash ~= nil then flash:set_visible(math.floor(mask / 0x100) % 2 == 1) end
        for number, flag in pairs(self.flagged) do
            local sprite = self:widget("Piece" .. number)
            if sprite ~= nil then sprite:set_visible(math.floor(mask / flag) % 2 == 1) end
        end
    end,

    --- Lights the lamps of the four launchers: a launcher that is charged shows the lit lamp and one that is charging
    -- the half one (0x788a57 gives the row of the lamp: 16 charged, 24 charging and 32 neither, of the table).
    --
    -- @param states The state of each launcher: 2 charged, 1 charging.
    set_launchers = function(self, states)
        for launcher = 1, 4 do
            local number = self.numbers[self.LAMP_FIRST + launcher - 1]
            local piece = self.pieces[self.LAMP_FIRST + launcher - 1]
            local sprite = number ~= nil and self:widget("Piece" .. number) or nil
            if sprite ~= nil and piece ~= nil then
                -- The pieces have the rows doubled, and the first row of the lamps is the charged one.
                local row = piece.v + (states[launcher] == 2 and 0 or 16)
                sprite:set_image_region(piece.u / 256, row / 256, (piece.u + piece.width) / 256, (row + piece.height) / 256)
            end
        end
    end,

    --- Chooses the answer of the question to quit that is highlighted: the other one is drawn with the dark palette
    -- (0x7896d0 and the code that draws the question).
    --
    -- @param yes True for yes, false for no.
    set_choice = function(self, yes)
        for number, piece in pairs(self.answers) do
            local sprite = self:widget("Piece" .. number)
            if sprite ~= nil then
                sprite:set_image(self:image(piece.texture, piece.page, yes and piece.mode or piece.mode_no))
            end
        end
    end,

    --- Hides the pieces.
    hide = function(self)
        local flash = ui_manager:get_widget("SubmarineHud.Flash")
        if flash ~= nil then flash:set_visible(false) end
        ui_manager:get_widget("SubmarineHud"):set_visible(false)
    end,
}
