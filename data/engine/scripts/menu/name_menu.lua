if UiContainer == nil then UiContainer = {} end

local ROOT = "NameMenu.Container."

--- Characters that can be chosen, by rows, as in ff7.exe (table at 0x913430). The last two of the
-- sixth row are empty: they write spaces.
local GRID = {
    "ABCDEFGHIJ",
    "KLMNOPQRST",
    "UVWXYZ,.+-",
    "abcdefghij",
    "klmnopqrst",
    "uvwxyz:;  ",
    "0123456789",
}
local ROWS = #GRID
local COLUMNS = 10

--- Maximum length of the name of a character, and of a chocobo.
local MAX_LENGTH = 9
local CHOCOBO_LENGTH = 6

--- Name a chocobo has before it is given one, as in ff7.exe.
local CHOCOBO_NAME = "Choco"

--- Options at the right of the characters, in order.
local OPTION = { SPACE = 1, DELETE = 2, SELECT = 3, DEFAULT = 4 }
local OPTIONS = 4

--- Gets a widget of the menu.
-- @param path Path of the widget, from the container of the menu.
local function widget(path)
    return ui_manager:get_widget(ROOT .. path)
end

--- Places something on a point of the screen, given in the coordinates of the original game
-- (320 x 240).
--
-- @param path Path of the widget.
-- @param x Horizontal coordinate.
-- @param y Vertical coordinate.
-- @param offset_x Pixels added to the horizontal position.
-- @param offset_y Pixels added to the vertical position.
local function place(path, x, y, offset_x, offset_y)
    local target = widget(path)
    target:set_x(x / 3.2, offset_x)
    target:set_y(y / 2.4, offset_y)
end

--- The name menu, as in the original game.
--
-- The cursor goes over a grid of characters, and OK adds the highlighted one to the name. Cancel
-- removes the last one. Moving right from the last column goes to the options: add a space, delete,
-- select the name (that closes the menu) and go back to the default name. Start goes to Select.
--
-- It also names the chocobos, with shorter names (see apply_name).
UiContainer.NameMenu = UiContainer.Menu.new{

    id = "name",

    --- Value of id_character to name a chocobo.
    CHOCOBO = 100,

    --- ID of the character being named, or CHOCOBO.
    id_character = -1,

    --- Name being written.
    name = "",

    --- Position of the cursor in the grid.
    row = 1,
    column = 1,

    --- Cursor over the options.
    option_cursor = UiContainer.Cursor.new{
        total = OPTIONS,
        on_move = function(position) UiContainer.NameMenu:on_option_move(position) end,
    },

    states = {
        --- Choosing a character of the grid.
        [""] = {
            confirm = function(self) self:add_character(GRID[self.row]:sub(self.column, self.column)) end,
            cancel = function(self) self:delete_character() end,
            buttons = {
                [Config.CONTROLS.UP] = function(self) self:move(-1, 0) end,
                [Config.CONTROLS.DOWN] = function(self) self:move(1, 0) end,
                [Config.CONTROLS.LEFT] = function(self) self:move(0, -1) end,
                [Config.CONTROLS.RIGHT] = function(self) self:move(0, 1) end,
                [Config.ACTIONS.START] = function(self, event)
                    if event == "Press" then self:go_to_select() end
                end,
            },
        },

        --- Choosing an option.
        options = {
            cursor = function(self) return self.option_cursor end,
            axis = "vertical",
            confirm = function(self, cursor) return self:run_option(cursor:index()) end,
            buttons = {
                [Config.CONTROLS.LEFT] = function(self)
                    UiContainer.play_sound("Cursor")
                    self:enter("")
                end,
                [Config.ACTIONS.START] = function(self, event)
                    if event == "Press" then self:go_to_select() end
                end,
            },
        },

        --- The name has been chosen and the menu is closing.
        closing = { blocked = true },
    },

    --- Opens the name menu for the character in `id_character`. It pauses the game.
    show = function(self)
        entity_manager:set_paused(true)
        MenuSettings.pause_available = false
        self.menu_was_available = MenuSettings.available
        MenuSettings.available = false
        script:request_end_sync(Script.UI, "Fade", "fade_out", 0)
        self:activate()
        for row = 1, ROWS do
            for column = 1, COLUMNS do
                widget("Keys.Key" .. ((row - 1) * COLUMNS + column)):set_text(GRID[row]:sub(column, column))
            end
        end
        widget("Character.Portrait"):set_image(self.id_character == self.CHOCOBO and "other/choco.png"
            or "characters/" .. tostring(self.id_character) .. ".png")
        -- Only the positions the name can have are shown.
        for i = 1, MAX_LENGTH do
            widget("Character.Name.Char" .. i):set_visible(i <= self:max_length())
            widget("Character.Name.Line" .. i):set_visible(i <= self:max_length())
        end
        self.row, self.column = 1, 1
        self.option_cursor.position = 1
        self:use_default_name()
        self:enter("")
        ui_manager:get_widget("NameMenu"):set_visible(true)
        script:request_end_sync(Script.UI, "Fade", "fade_in", 0)
        return 0
    end,

    --- Closes the menu and goes back to the game.
    hide = function(self)
        script:request_end_sync(Script.UI, "Fade", "fade_out", 0)
        ui_manager:get_widget("NameMenu"):set_visible(false)
        self:deactivate("")
        MenuSettings.available = self.menu_was_available
        MenuSettings.pause_available = true
        entity_manager:set_paused(false)
        script:request_end_sync(Script.UI, "Fade", "fade_in", 0)
        return 0
    end,

    --- Changes between the grid ("") and the options.
    enter = function(self, state)
        self:set_state(state)
        widget("Keys.Cursor"):set_visible(state == "")
        widget("Options.Cursor"):set_visible(state == "options")
        if state == "" then self:place_grid_cursor()
        else self.option_cursor:refresh()
        end
    end,

    --- Moves the cursor over the grid. It doesn't wrap around, and moving right from the last
    -- column goes to the options.
    --
    -- @param delta_row Rows to move.
    -- @param delta_column Columns to move.
    move = function(self, delta_row, delta_column)
        local row = self.row + delta_row
        local column = self.column + delta_column
        if column > COLUMNS then
            UiContainer.play_sound("Cursor")
            self:enter("options")
            return
        end
        if row < 1 or row > ROWS or column < 1 then return end
        self.row, self.column = row, column
        UiContainer.play_sound("Cursor")
        self:place_grid_cursor()
    end,

    --- Puts the cursor on the highlighted character.
    place_grid_cursor = function(self)
        place("Keys.Cursor", 40 + 17 * (self.column - 1), 105 + 17 * (self.row - 1), -22, -1)
    end,

    --- Puts the cursor of the options on one of them.
    on_option_move = function(self, position)
        place("Options.Cursor", 254, 165 + 17 * (position - 1), -24, -1)
    end,

    --- Moves the cursor to the Select option.
    go_to_select = function(self)
        UiContainer.play_sound("Cursor")
        self.option_cursor.position = OPTION.SELECT
        self:enter("options")
    end,

    --- Runs an option.
    --
    -- @param option One of OPTION.
    -- @return False if it can't be done (Error sound).
    run_option = function(self, option)
        if option == OPTION.SPACE then
            self:add_character(" ")
        elseif option == OPTION.DELETE then
            self:delete_character()
        elseif option == OPTION.DEFAULT then
            self:use_default_name()
        else
            -- A name is needed.
            if self.name:match("%S") == nil then return false end
            self:set_state("closing")
            self:apply_name()
            script:request_end_sync(Script.UI, "NameMenu", "hide", 0)
        end
    end,

    --- Adds a character at the end of the name. If it is already full, the last one is replaced.
    add_character = function(self, character)
        self.name = self.name:sub(1, self:max_length() - 1) .. character
        self:populate_name()
    end,

    --- Removes the last character of the name.
    delete_character = function(self)
        self.name = self.name:sub(1, -2)
        self:populate_name()
    end,

    --- Replaces the name with the default one of the character.
    use_default_name = function(self)
        self.name = self:get_default_name(self.id_character):sub(1, self:max_length())
        self:populate_name()
    end,

    --- Writes the name, and highlights the line of the position that is written next.
    populate_name = function(self)
        local current = math.min(#self.name + 1, self:max_length())
        for i = 1, MAX_LENGTH do
            widget("Character.Name.Char" .. i):set_text(self.name:sub(i, i))
            local line = widget("Character.Name.Line" .. i)
            if i == current then line:set_colour(1, 1, 0)
            else line:set_colour(0.8, 0.8, 0.8)
            end
        end
    end,

    --- Maximum length of the name being written.
    max_length = function(self)
        return self.id_character == self.CHOCOBO and CHOCOBO_LENGTH or MAX_LENGTH
    end,

    --- Gets the default name of a character.
    --
    -- @param id ID of the character, or CHOCOBO.
    get_default_name = function(self, id)
        if id == self.CHOCOBO then return CHOCOBO_NAME end
        local name = Characters[id].name
        -- HACK: Hack for Ex-Soldier default. Can this be extracted from menu.lgp?
        if string.lower(name) == "ex-soldier" then return "Cloud" end
        -- The initial data of the game only holds "Red" for him.
        if id == 4 and string.lower(name) == "red" then return "Red XIII" end
        -- The data of ff7.exe that he joins with spells his name wrong.
        if id == 6 and string.lower(name) == "cait seith" then return "Cait Sith" end
        return name
    end,

    --- Gives the name to the character.
    --
    -- The name of a chocobo is written to the field variables (bank 11, addresses 0 to 6) in the
    -- encoding of the game (ASCII minus 32, ended with 255), as in ff7.exe.
    apply_name = function(self)
        if self.id_character == self.CHOCOBO then
            for position = 0, CHOCOBO_LENGTH do
                local byte = self.name:byte(position + 1)
                Banks[11][position] = byte ~= nil and byte - 32 or 255
            end
            return
        end
        Characters[self.id_character].name = self.name
        export_character_names()
        -- The level of the character is set once it has a name.
        Characters.join(self.id_character)
    end,
}
