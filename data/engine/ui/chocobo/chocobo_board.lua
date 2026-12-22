if UiContainer == nil then UiContainer = {} end

--- The board of prizes of the chocobo race, where who watches a race bets. Chocobo.bet drives it.
UiContainer.ChocoboBoard = {

    --- Shows the screen.
    show = function(self)
        self:set_screen()
        for index = 1, 25 do ui_manager:get_widget("ChocoboBoard.Container.Result" .. index):set_visible(false) end
        for index = 1, 6 do
            ui_manager:get_widget("ChocoboBoard.Container.Order" .. index):set_visible(false)
            ui_manager:get_widget("ChocoboBoard.Container.OrderName" .. index):set_visible(false)
        end
        ui_manager:get_widget("ChocoboBoard"):set_visible(true)
    end,

    --- Places the background and the panels of the screen from the recorded data.
    set_screen = function(self)
        -- Black behind it all, as the screen does not cover the 3D track.
        local backdrop = ui_manager:get_widget("ChocoboBoard.Container.Backdrop")
        backdrop:set_colour(0, 0, 0)
        local hud = ChocoboData ~= nil and ChocoboData.hud or nil
        local screen = hud ~= nil and hud.board_screen or nil
        for index = 1, 23 do
            local widget = ui_manager:get_widget("ChocoboBoard.Container.Screen" .. index)
            local sprite = screen ~= nil and screen[index] or nil
            if sprite == nil then
                widget:set_visible(false)
            else
                self:place(widget, sprite)
                widget:set_x(0, sprite.x)
                widget:set_y(0, sprite.y)
            end
        end
    end,

    --- Changes the screen to the one of the results of the race: the order of the racers in a list at the right, the prizes at
    -- the bottom, and the board with the bets at the left. The panels of the racer and the money are taken away.
    -- @param low The lower of the two racers that came first, from 0.
    -- @param high The higher one.
    show_results = function(self, low, high)
        local hud = ChocoboData ~= nil and ChocoboData.hud or nil
        local results = hud ~= nil and hud.board_results or nil
        for index = 3, 23 do ui_manager:get_widget("ChocoboBoard.Container.Screen" .. index):set_visible(false) end
        -- The cursor of the bets is gone.
        for index = 1, 15 do ui_manager:get_widget("ChocoboBoard.Container.Cell" .. index .. ".Hand"):set_visible(false) end
        for index = 1, 25 do
            local widget = ui_manager:get_widget("ChocoboBoard.Container.Result" .. index)
            local sprite = results ~= nil and results[30 + index] or nil
            if sprite == nil then
                widget:set_visible(false)
            else
                self:place(widget, sprite)
                widget:set_x(0, sprite.x)
                widget:set_y(0, sprite.y)
            end
        end
        -- The numbers of the two racers in the title.
        local numbers = hud ~= nil and hud.board_pair_numbers or nil
        for slot, racer in ipairs({low or 0, high or 1}) do
            local widget = ui_manager:get_widget("ChocoboBoard.Container.Result" .. (20 + slot))
            local sprite = numbers ~= nil and numbers[racer + 1] or nil
            if sprite ~= nil then
                self:place(widget, sprite)
                widget:set_x(0, slot == 1 and 213 or 243)
                widget:set_y(0, sprite.y)
            end
        end
        -- The two hands the original draws at the left of the list of places are of no use here.
        for index = 11, 12 do ui_manager:get_widget("ChocoboBoard.Container.Result" .. index):set_visible(false) end
        -- The names of the prizes go in line with the icons of the screen (21 apart).
        for index = 1, 3 do
            ui_manager:get_widget("ChocoboBoard.Container.Gift" .. index .. ".Badge"):set_visible(false)
            ui_manager:get_widget("ChocoboBoard.Container.Gift" .. index):set_y(0, 143 + 21 * index)
        end
        for index = 1, 8 do ui_manager:get_widget("ChocoboBoard.Container.Money" .. index):set_visible(false) end
        for index = 1, 5 do
            ui_manager:get_widget("ChocoboBoard.Container.Speed" .. index):set_visible(false)
            ui_manager:get_widget("ChocoboBoard.Container.Stamina" .. index):set_visible(false)
        end
        ui_manager:get_widget("ChocoboBoard.Container.Racer"):set_visible(false)
        ui_manager:get_widget("ChocoboBoard.Container.RacerName"):set_visible(false)
        ui_manager:get_widget("ChocoboBoard.Container.Bets"):set_text("")
    end,

    --- Hides the screen.
    hide = function(self)
        ui_manager:get_widget("ChocoboBoard"):set_visible(false)
    end,

    --- Puts a recorded picture in a widget, at the place of the cell (the cell is already where the picture goes).
    --
    -- @param widget The sprite widget.
    -- @param sprite The picture, from ChocoboData.hud.
    place = function(self, widget, sprite)
        local texture = ChocoboData.hud.textures[sprite.slot]
        if texture == nil or texture.width == 0 or texture.height == 0 then
            widget:set_visible(false)
            return
        end
        local image = texture.image
        if sprite.palette ~= nil and sprite.palette > 0 then image = image:gsub("%.png$", "_" .. sprite.palette .. ".png") end
        widget:set_image(image)
        widget:set_x(0, 0)
        widget:set_y(0, 0)
        widget:set_width(sprite.width)
        widget:set_height(sprite.height)
        widget:set_image_region(sprite.u, sprite.v, sprite.u + sprite.u_size, sprite.v + sprite.v_size)
        local tint = sprite.tint or {1, 1, 1}
        widget:set_colour(tint[1], tint[2], tint[3])
        widget:set_visible(true)
    end,

    --- Writes a cell.
    --
    -- @param column Column of the cell, from 0.
    -- @param row Row of the cell, from 0.
    -- @param pair What the cell is for (the racers), as text for the cells that have no recorded picture.
    set_cell = function(self, column, row, pair)
        local index = column * 5 + row
        local root = "ChocoboBoard.Container.Cell" .. (index + 1) .. "."
        local hud = ChocoboData ~= nil and ChocoboData.hud or nil
        -- Each cell of the recording has its background and then the picture of the racers it is for.
        local background = hud ~= nil and hud.board ~= nil and hud.board[index * 2 + 1] or nil
        local label = hud ~= nil and hud.board ~= nil and hud.board[index * 2 + 2] or nil
        local text = ui_manager:get_widget(root .. "Pair")
        if background == nil or label == nil then
            text:set_text(pair)
            return
        end
        text:set_text("")
        self:place(ui_manager:get_widget(root .. "Background"), background)
        self:place(ui_manager:get_widget(root .. "Icon"), label)
        self.base_tints = self.base_tints or {}
        self.base_tints[index] = {background.tint or {1, 1, 1}, label.tint or {1, 1, 1}}
    end,

    --- Shows or hides the bet of a cell, and the cursor in it.
    --
    -- @param column Column of the cell, from 0.
    -- @param row Row of the cell, from 0.
    -- @param bet True if the player bet on it.
    -- @param cursor True if the cursor is in it.
    -- @param tier The place of its prize in the list (1 to 3), for the badge; 0 for none.
    set_state = function(self, column, row, bet, cursor, tier)
        local root = "ChocoboBoard.Container.Cell" .. (column * 5 + row + 1) .. "."
        local hud = ChocoboData ~= nil and ChocoboData.hud or nil
        local marked = hud ~= nil and hud.board_marked or nil
        local tile = ui_manager:get_widget(root .. "Marked")
        local badge = ui_manager:get_widget(root .. "Badge")
        local mark = ui_manager:get_widget(root .. "Mark")
        -- A cell with a bet is darker, with no icon over it.
        local base = self.base_tints ~= nil and self.base_tints[column * 5 + row] or nil
        local dark = bet and 0.45 or 1
        if base ~= nil then
            local background = ui_manager:get_widget(root .. "Background")
            local icon = ui_manager:get_widget(root .. "Icon")
            background:set_colour(base[1][1] * dark, base[1][2] * dark, base[1][3] * dark)
            icon:set_colour(base[2][1] * dark, base[2][2] * dark, base[2][3] * dark)
        end
        tile:set_visible(false)
        badge:set_visible(false)
        mark:set_visible(false)
        local hand = ui_manager:get_widget(root .. "Hand")
        hand:set_visible(cursor)
    end,

    --- Shows the order in which the racers came in, in the column at the right of the board.
    --
    -- @param order The racers from the first to come in, each a number from 0.
    -- @param names The names of the racers, from the first, or nil.
    set_order = function(self, order, names)
        local hud = ChocoboData ~= nil and ChocoboData.hud or nil
        for place = 1, 6 do
            local widget = ui_manager:get_widget("ChocoboBoard.Container.Order" .. place)
            local label = ui_manager:get_widget("ChocoboBoard.Container.OrderName" .. place)
            local row = hud ~= nil and hud.board_places ~= nil and hud.board_places[place] or nil
            local number = hud ~= nil and hud.board_numbers ~= nil and order[place] ~= nil and hud.board_numbers[order[place] + 1] or nil
            if row == nil or number == nil then
                widget:set_visible(false)
                label:set_visible(false)
            else
                -- The name goes at the left of the number, on the same line (x 220 in the original).
                label:set_text(names ~= nil and names[order[place] + 1] or "")
                label:set_y(0, row.y - 3)
                label:set_visible(true)
                local shown = {}
                for key, value in pairs(number) do shown[key] = value end
                shown.y = row.y
                self:place(widget, shown)
                -- The rows are placed on the screen, not in a cell.
                widget:set_x(0, row.x)
                widget:set_y(0, row.y)
            end
        end
    end,

    --- Shows the cell of the pair that came in first and second coming up: its tile and badge go from where they are
    -- in a cell with a bet to where the original puts them in the cell that won.
    --
    -- @param column Column of the cell, from 0.
    -- @param row Row of the cell, from 0.
    -- @param tier The place of its prize in the list (1 to 3), for the badge.
    -- @param progress How far the animation is, from 0 to 1 (1 if nil).
    set_winner = function(self, column, row, tier, progress)
        local root = "ChocoboBoard.Container.Cell" .. (column * 5 + row + 1) .. "."
        local hud = ChocoboData ~= nil and ChocoboData.hud or nil
        local marked = hud ~= nil and hud.board_marked or nil
        local won = hud ~= nil and hud.board_winner or nil
        if marked == nil then return end
        progress = progress or 1
        tier = tier or 1
        local tile = ui_manager:get_widget(root .. "Marked")
        local badge = ui_manager:get_widget(root .. "Badge")
        if won == nil or won[1] == nil or won[tier + 1] == nil then
            self:place(tile, marked[1])
            return
        end
        local from_tile, to_tile = marked[1], won[1]
        local from_badge, to_badge = marked[tier + 1], won[tier + 1]
        -- The tile of the winner replaces the one of the bet once it starts to move.
        self:place(tile, progress > 0 and to_tile or from_tile)
        -- The prizes are not shown yet: the cell that won is darker until reveal_prizes.
        badge:set_visible(false)
        tile:set_x(0, (to_tile.x - from_tile.x) * progress)
        tile:set_y(0, (to_tile.y - from_tile.y) * progress)
    end,

    --- Shows the icon of the prize over each cell, as the results screen does a couple of seconds after the winner is marked.
    -- The tile of the cell that won goes back to normal.
    --
    -- @param tiers A table of 3 columns of 5 rows (tiers[column + 1][row + 1]) with the place of the prize in the list, 1 to 3.
    reveal_prizes = function(self, tiers)
        local hud = ChocoboData ~= nil and ChocoboData.hud or nil
        local marked = hud ~= nil and hud.board_marked or nil
        if marked == nil then return end
        for column = 0, 2 do
            for row = 0, 4 do
                local root = "ChocoboBoard.Container.Cell" .. (column * 5 + row + 1) .. "."
                local tile = ui_manager:get_widget(root .. "Marked")
                local badge = ui_manager:get_widget(root .. "Badge")
                tile:set_visible(false)
                local sprite = marked[tiers[column + 1][row + 1] + 1]
                if sprite ~= nil then
                    self:place(badge, sprite)
                    badge:set_x(0, 0)
                    badge:set_y(0, 0)
                end
            end
        end
    end,

    --- Writes a number with the digits that the original draws, right aligned.
    --
    -- @param name The name of the sprites (Money, Speed or Stamina), numbered from the right.
    -- @param count How many sprites there are.
    -- @param value The number.
    -- @param x The place of the first digit from the right, on the screen.
    -- @param y The place of the digits.
    set_number = function(self, name, count, value, x, y)
        local hud = ChocoboData ~= nil and ChocoboData.hud or nil
        local font = hud ~= nil and hud.board_font or nil
        local text = tostring(math.max(math.floor(value), 0))
        for index = 1, count do
            local widget = ui_manager:get_widget("ChocoboBoard.Container." .. name .. index)
            local at = #text - index + 1
            local digit = at >= 1 and string.sub(text, at, at) or ""
            if font == nil or digit == "" then
                widget:set_visible(false)
            else
                local sprite = font[tonumber(digit) + 1]
                self:place(widget, sprite)
                widget:set_x(0, x - 12 * (index - 1) + sprite.x)
                widget:set_y(0, y + sprite.y)
            end
        end
    end,

    --- Writes the money, and the bets and what they cost.
    --
    -- @param money The money of the player.
    -- @param bets A text with the bets and their cost.
    set_info = function(self, money, bets)
        self:set_number("Money", 8, money, 276, 214)
        ui_manager:get_widget("ChocoboBoard.Container.Bets"):set_text(bets)
    end,

    --- Writes the stats of a racer in the panel at the right: the top speed, the stamina and its number.
    --
    -- @param racer The number of the racer, from 0.
    -- @param speed The top speed, as the original shows it.
    -- @param stamina The stamina, as the original shows it.
    -- @param name The name of the racer.
    set_racer = function(self, racer, speed, stamina, name)
        local hud = ChocoboData ~= nil and ChocoboData.hud or nil
        self:set_number("Speed", 5, speed, 284, 43)
        self:set_number("Stamina", 5, stamina, 284, 66)
        ui_manager:get_widget("ChocoboBoard.Container.RacerName"):set_text(name or "")
        local widget = ui_manager:get_widget("ChocoboBoard.Container.Racer")
        local sprite = hud ~= nil and hud.board_digits ~= nil and hud.board_digits[racer + 1] or nil
        if sprite == nil then
            widget:set_visible(false)
        else
            self:place(widget, sprite)
            widget:set_x(0, sprite.x)
            widget:set_y(0, sprite.y)
        end
    end,

    --- Writes the list of the prizes, with the badge of each.
    --
    -- @param names The names of the three prizes, in order.
    set_gifts = function(self, names)
        local hud = ChocoboData ~= nil and ChocoboData.hud or nil
        local marked = hud ~= nil and hud.board_marked or nil
        for index = 1, 3 do
            local root = "ChocoboBoard.Container.Gift" .. index .. "."
            ui_manager:get_widget("ChocoboBoard.Container.Gift" .. index):set_y(0, 142 + 18 * index)
            ui_manager:get_widget(root .. "Name"):set_text(names[index] or "")
            local badge = ui_manager:get_widget(root .. "Badge")
            if marked ~= nil and marked[index + 1] ~= nil then
                self:place(badge, marked[index + 1])
            else
                badge:set_visible(false)
            end
        end
    end,
}
