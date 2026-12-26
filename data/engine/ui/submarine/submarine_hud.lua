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

    --- The names of the images of the quarters of the textures: the one of the panels and the one of the texts.
    TEXTURES = {
        {
            "submarine/submarine_huda.png", "submarine/submarine_hudb.png", "submarine/submarine_hudc.png",
            "submarine/submarine_hudd.png"
        },
        {
            "submarine/submarine_texta.png", "submarine/submarine_textb.png", "submarine/submarine_textc.png",
            "submarine/submarine_textd.png"
        },
    },
    PAGES = {
        "submarine/submarine_huda.png", "submarine/submarine_hudb.png", "submarine/submarine_hudc.png",
        "submarine/submarine_hudd.png"
    },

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
    DYNAMIC_FIRST = 20,
    DYNAMIC_LAST = 31,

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
    dynamic = function(self, x, y, u, v, width, height)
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
                    sprite:set_image(self.PAGES[page])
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
    update = function(self, depth, speed, yaw)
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
        for number = self.dynamic_used + 1, 24 do
            local sprite = self:widget("Dyn" .. number)
            if sprite ~= nil then sprite:set_visible(false) end
        end
    end,

    --- Shows the pieces.
    --
    -- @param hud The data, SubmarineData.hud.
    show = function(self, hud)
        self.flagged = {}
        for number = 1, self.PIECES do
            local sprite = self:widget("Piece" .. number)
            local piece = hud[number]
            if sprite ~= nil then
                if piece == nil or (piece.index >= self.DYNAMIC_FIRST and piece.index <= self.DYNAMIC_LAST) then
                    sprite:set_visible(false)
                else
                    sprite:set_image(self.TEXTURES[piece.texture or 1][piece.page])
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
                end
            end
        end
        ui_manager:get_widget("SubmarineHud"):set_visible(true)
    end,

    --- Shows the pieces of the windows that the flags ask for (the bits of 0xe65d40 of ff7.exe: 1 and 4 are the help).
    --
    -- @param mask The flags that are on.
    set_flags = function(self, mask)
        for number, flag in pairs(self.flagged) do
            local sprite = self:widget("Piece" .. number)
            if sprite ~= nil then sprite:set_visible(math.floor(mask / flag) % 2 == 1) end
        end
    end,

    --- Hides the pieces.
    hide = function(self)
        ui_manager:get_widget("SubmarineHud"):set_visible(false)
    end,
}
