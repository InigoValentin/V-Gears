if UiContainer == nil then UiContainer = {} end

--- The board of prizes of the chocobo race, where who watches a race bets. Chocobo.bet drives it.
UiContainer.ChocoboBoard = {

    --- Shows the screen.
    show = function(self)
        ui_manager:get_widget("ChocoboBoard"):set_visible(true)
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
    end,

    --- Shows or hides the bet of a cell, and the cursor in it.
    --
    -- @param column Column of the cell, from 0.
    -- @param row Row of the cell, from 0.
    -- @param bet The number of the bet on the cell (1 to 3), nil if the player didn't bet on it.
    -- @param cursor True if the cursor is in it.
    set_state = function(self, column, row, bet, cursor)
        local root = "ChocoboBoard.Container.Cell" .. (column * 5 + row + 1) .. "."
        local hud = ChocoboData ~= nil and ChocoboData.hud or nil
        local marked = hud ~= nil and hud.board_marked or nil
        local tile = ui_manager:get_widget(root .. "Marked")
        local badge = ui_manager:get_widget(root .. "Badge")
        local mark = ui_manager:get_widget(root .. "Mark")
        if bet ~= nil and marked ~= nil and marked[bet + 1] ~= nil then
            self:place(tile, marked[1])
            self:place(badge, marked[bet + 1])
            mark:set_visible(false)
        elseif bet ~= nil then
            tile:set_visible(false)
            badge:set_visible(false)
            mark:set_text(tostring(bet))
            mark:set_visible(true)
        else
            tile:set_visible(false)
            badge:set_visible(false)
            mark:set_visible(false)
        end
        local hand = ui_manager:get_widget(root .. "Hand")
        hand:set_visible(cursor)
    end,

    --- Writes the texts of the screen.
    --
    -- @param title The text over the board.
    -- @param info The line of the money and the cost.
    -- @param help The line of the buttons.
    set_texts = function(self, title, info, help)
        ui_manager:get_widget("ChocoboBoard.Container.Title.Value"):set_text(title)
        ui_manager:get_widget("ChocoboBoard.Container.Info.Value"):set_text(info)
        ui_manager:get_widget("ChocoboBoard.Container.Help.Value"):set_text(help)
    end,
}
