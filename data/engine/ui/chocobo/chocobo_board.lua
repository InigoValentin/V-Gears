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

    --- Writes a cell.
    --
    -- @param column Column of the cell, from 0.
    -- @param row Row of the cell, from 0.
    -- @param pair What the cell is for (the racers).
    -- @param prize The name of its prize.
    set_cell = function(self, column, row, pair, prize)
        local root = "ChocoboBoard.Container.Cell" .. (column * 5 + row + 1) .. "."
        ui_manager:get_widget(root .. "Pair"):set_text(pair)
        ui_manager:get_widget(root .. "Prize"):set_text(prize)
    end,

    --- Shows or hides the mark of a cell, and the cursor in it.
    --
    -- @param column Column of the cell, from 0.
    -- @param row Row of the cell, from 0.
    -- @param marked True if the player bet on it.
    -- @param cursor True if the cursor is in it.
    set_state = function(self, column, row, marked, cursor)
        local root = "ChocoboBoard.Container.Cell" .. (column * 5 + row + 1) .. "."
        local mark = ui_manager:get_widget(root .. "Mark")
        mark:set_text("*")
        mark:set_visible(marked)
        local hand = ui_manager:get_widget(root .. "Hand")
        hand:set_text(">")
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
