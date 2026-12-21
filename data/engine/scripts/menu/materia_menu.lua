if UiContainer == nil then UiContainer = {} end

local ROOT = "MateriaMenu.Container."

--- Rows visible in the materia list and in the abilities list.
local LIST_ROWS = 10

--- Number of commands in each column of the Check window.
local COMMAND_ROWS = 4

--- Rows of the header: the weapon (with Check) and the armor (with Order).
local PARTS = { "weapon", "armor" }

--- Options of the Order menu, in order.
local ORDER = { ARRANGE = 1, EXCHANGE = 2, REMOVE_ALL = 3, TRASH = 4 }

--- Descriptions of the options of the Order menu.
local ORDER_HELP = {
    "Sort the materia in the inventory",
    "Exchange materia between the characters and the inventory",
    "Remove all the materia equipped on the character",
    "Trash materia",
}

--- Cursors of the menu. Each one has a widget for the cursor that is being moved and, except the
-- abilities one, a blinking one that stays where a choice was made while the player is deeper in the
-- menu. Both widgets define the same "Position..." animations.
local CURSORS = {
    header = { active = "Character.Cursor", held = "Character.Held" },
    commands = { active = "Details.Commands.Box.Cursor", held = "Details.Commands.Box.Held" },
    order = { active = "OrderMenu.Cursor", held = "OrderMenu.Held" },
    list = { active = "List.Cursor", held = "List.Held" },
    abilities = { active = "Abilities.Cursor" },
}

--- Cursors and windows shown in each state of the menu. The cursors that are not listed are hidden.
local LAYOUT = {
    [""] = { header = "active" },
    commands = { header = "held", commands = "active" },
    abilities = { header = "held", commands = "held", abilities = "active", windows = { "Abilities" } },
    list = { header = "held", list = "active" },
    -- The Order window covers the header, so its cursor is not shown with it.
    order = { order = "active", windows = { "OrderMenu" } },
    trash = { order = "held", list = "active", windows = { "OrderMenu" } },
    trash_confirm = { order = "held", list = "held", windows = { "OrderMenu", "TrashWindow" } },
}

--- Windows that are only shown in some states.
local WINDOWS = { "Abilities", "OrderMenu", "TrashWindow" }

--- Effects of the materia on the stats, in the order they are shown.
local STATS = {
    { key = "str", name = "StatStr", suffix = "" },
    { key = "vit", name = "StatVit", suffix = "" },
    { key = "mag", name = "StatMag", suffix = "" },
    { key = "spr", name = "StatSpr", suffix = "" },
    { key = "dex", name = "StatDex", suffix = "" },
    { key = "lck", name = "StatLck", suffix = "" },
    { key = "hp", name = "StatHP", suffix = "%" },
    { key = "mp", name = "StatMP", suffix = "%" },
}

--- Rows for the effects in the details window.
local EFFECT_ROWS = 7

--- Gets a widget of the menu.
-- @param path Path of the widget, from the container of the menu.
local function widget(path)
    return ui_manager:get_widget(ROOT .. path)
end

--- Gets the level of a materia.
--
-- @param data Definition of the materia (an entry of Game.Materia).
-- @param ap AP of the materia.
-- @return Level, and maximum level.
local function materia_level(data, ap)
    local levels = data.levels_ap or {}
    local level = 0
    for _, level_ap in ipairs(levels) do
        if level_ap > ap then break end
        level = level + 1
    end
    return level, #levels
end

--- Shows the stars of the level of a materia.
--
-- @param prefix Path of the star widgets, without the number.
-- @param type Type of the materia.
local function populate_stars(prefix, type, level, max_level)
    for star = 1, 5 do
        local sprite = widget(prefix .. star)
        sprite:set_visible(star <= max_level)
        if star <= max_level then
            sprite:set_image((star <= level and "icons/materia_star_" or "icons/materia_star_empty_")
                .. tostring(type) .. ".png")
        end
    end
end

--- Gets the text for the ability of an independent materia.
local function independent_text(materia, level)
    local ability = materia.ability
    local bonus = 0
    for l = 1, level do
        bonus = ability.param[l] or bonus
    end
    local value = "<colour value=\"1 1 0\">" .. tostring(bonus) .. "</colour>%"
    local percent = {
        [Materia.ABILITY.MP_PLUS] = "StatMP",
        [Materia.ABILITY.HP_PLUS] = "StatHP",
        [Materia.ABILITY.STR_PLUS] = "StatStr",
        [Materia.ABILITY.VIT_PLUS] = "StatVit",
        [Materia.ABILITY.MAG_PLUS] = "StatMag",
        [Materia.ABILITY.DEX_PLUS] = "StatDex",
        [Materia.ABILITY.LCK_PLUS] = "StatLck",
    }
    local plain = {
        [Materia.ABILITY.EXP_PLUS] = "<include name=\"StatEXP\"/> +",
        [Materia.ABILITY.MONEY_PLUS] = "<include name=\"Currency\"/> +",
        [Materia.ABILITY.ENCOUNTER_DOWN] = "<include name=\"MateriaEncounters\"/> -",
        [Materia.ABILITY.ENCOUNTER_UP] = "<include name=\"MateriaEncountersChocobo\"/> -",
    }
    if percent[ability.id] ~= nil then
        return "<include name=\"" .. percent[ability.id] .. "\"/> +" .. value
    elseif plain[ability.id] ~= nil then
        return plain[ability.id]
    elseif ability.id == Materia.ABILITY.COVER then
        return materia.name .. " +" .. value
    end
    return materia.name
end

--- Gets the abilities a materia gives, as shown in its details.
--
-- @return List of {text = text to show, enabled = false if the level is not reached yet}.
local function materia_abilities(materia, level)
    local list = {}
    local function add(text, enabled) list[#list + 1] = {text = text, enabled = enabled ~= false} end
    if materia.type == Materia.TYPE.MAGIC then
        local levels = {}
        for attack_level in pairs(materia.magic) do levels[#levels + 1] = attack_level end
        table.sort(levels)
        for _, attack_level in ipairs(levels) do
            add(Game.Attacks[materia.magic[attack_level]].name, level >= attack_level)
        end
    -- Master Summon has too many to show them: its description says what it does.
    elseif materia.type == Materia.TYPE.SUMMON and Game.Attacks[materia.summon] ~= nil then
        add(Game.Attacks[materia.summon].name)
    elseif materia.type == Materia.TYPE.COMMAND then
        for attack_level, command in ipairs(materia.command) do
            add(Game.Commands[command].name, level >= attack_level)
        end
    elseif materia.type == Materia.TYPE.INDEPENDENT and materia.ability ~= nil then
        add(independent_text(materia, level))
    elseif materia.type == Materia.TYPE.SUPPORT then
        add(materia.name)
    end
    return list
end

--- The materia menu.
--
-- At first the cursor is in the header: Check and the slots of the weapon, and Order and the slots
-- of the armor. The window at the bottom left shows the details of what is highlighted.
--
--  * Check goes over the commands of the character. OK on one with a list (magic, summons or enemy
--    skills) shows it.
--  * Order opens a window to arrange the inventory, exchange materia between characters, remove all
--    the materia of the character or trash materia (choosing one in the list and confirming).
--  * A slot goes to the materia list, to put the chosen materia in it (swapping it with the one it
--    had, or removing it if an empty position is chosen).
--
-- In the header, L1 and R1 change to another character of the party, the menu button (triangle)
-- removes the materia of the highlighted slot, and the extra button (square) goes to the equip menu.
--
-- While the player is in one of those, a blinking cursor stays where the choice was made.
UiContainer.MateriaMenu = UiContainer.Menu.new{

    id = "materia",
    parent = "main",

    --- ID of the character the menu is open for.
    char_id = -1,

    --- Position of the cursor in the header: row (see PARTS) and column. Column 1 is Check or
    -- Order, the rest are the slots.
    header_row = 1,
    header_column = 2,

    --- Commands of the character, shown in the Check window.
    commands = {},

    --- Entries of the list of spells, summons or enemy skills of a command.
    abilities = {},

    --- Cursor over the materia of the inventory.
    list_cursor = UiContainer.ListCursor.new{
        rows = LIST_ROWS,
        count = MAX_MATERIA_SLOTS,
        on_scroll = function() UiContainer.MateriaMenu:populate_list() end,
        on_move = function() UiContainer.MateriaMenu:on_list_move() end,
    },

    --- Cursor over the commands of the Check window (columns of four, filled top to bottom).
    command_cursor = UiContainer.Cursor.new{
        total = 1,
        on_move = function() UiContainer.MateriaMenu:on_command_move() end,
    },

    --- Cursor over the options of the Order menu.
    order_cursor = UiContainer.Cursor.new{
        total = #ORDER_HELP,
        on_move = function() UiContainer.MateriaMenu:on_order_move() end,
    },

    --- Cursor over the abilities list.
    ability_cursor = UiContainer.ListCursor.new{
        rows = LIST_ROWS,
        on_scroll = function() UiContainer.MateriaMenu:populate_abilities() end,
        on_move = function() UiContainer.MateriaMenu:on_ability_move() end,
    },

    states = {
        --- Moving over the header.
        [""] = {
            confirm = function(self) return self:confirm_header() end,
            cancel = function(self)
                script:request_end_sync(Script.UI, "MateriaMenu", "hide", 0)
            end,
            buttons = {
                [Config.CONTROLS.UP] = function(self) self:move_header(-1, 0) end,
                [Config.CONTROLS.DOWN] = function(self) self:move_header(1, 0) end,
                [Config.CONTROLS.LEFT] = function(self) self:move_header(0, -1) end,
                [Config.CONTROLS.RIGHT] = function(self) self:move_header(0, 1) end,
                [Config.ACTIONS.L1] = function(self, event)
                    if event == "Press" then self:change_character(-1) end
                end,
                [Config.ACTIONS.R1] = function(self, event)
                    if event == "Press" then self:change_character(1) end
                end,
                -- Square.
                [Config.ACTIONS.EXTRA] = function(self, event)
                    if event == "Press" then self:open_equip_menu() end
                end,
                -- Triangle.
                [Config.ACTIONS.MENU] = function(self, event)
                    if event == "Press" then self:remove_materia() end
                end,
            },
        },

        --- Choosing the materia to put in a slot.
        list = {
            cursor = function(self) return self.list_cursor end,
            axis = "vertical",
            confirm_sound = false,
            confirm = function(self)
                UiContainer.play_sound(UiContainer.Sound.EQUIP)
                self:equip_materia()
                self:enter("")
            end,
            cancel = function(self) self:enter("") end,
            buttons = {
                [Config.ACTIONS.L1] = function(self) self:move_list_page(-1) end,
                [Config.ACTIONS.R1] = function(self) self:move_list_page(1) end,
            },
        },

        --- Choosing an option of the Order menu.
        order = {
            cursor = function(self) return self.order_cursor end,
            axis = "vertical",
            confirm_sound = false,
            confirm = function(self, cursor) return self:run_order(cursor:index()) end,
            cancel = function(self) self:enter("") end,
        },

        --- Choosing the materia to trash.
        trash = {
            cursor = function(self) return self.list_cursor end,
            axis = "vertical",
            confirm = function(self)
                if Materia[self.list_cursor:index()] == nil then return false end
                self:enter("trash_confirm")
            end,
            cancel = function(self) self:enter("order") end,
            buttons = {
                [Config.ACTIONS.L1] = function(self) self:move_list_page(-1) end,
                [Config.ACTIONS.R1] = function(self) self:move_list_page(1) end,
            },
        },

        --- Confirming that a materia is trashed.
        trash_confirm = {
            confirm_sound = false,
            confirm = function(self)
                UiContainer.play_sound(UiContainer.Sound.EQUIP)
                Materia[self.list_cursor:index()] = nil
                self:populate_list()
                self:enter("trash")
            end,
            cancel = function(self) self:enter("trash") end,
        },

        --- Moving over the commands of the Check window.
        commands = {
            confirm = function(self) return self:open_command() end,
            cancel = function(self) self:enter("") end,
            buttons = {
                [Config.CONTROLS.UP] = function(self) self:move_command_cursor(-1, 0) end,
                [Config.CONTROLS.DOWN] = function(self) self:move_command_cursor(1, 0) end,
                [Config.CONTROLS.LEFT] = function(self) self:move_command_cursor(0, -1) end,
                [Config.CONTROLS.RIGHT] = function(self) self:move_command_cursor(0, 1) end,
            },
        },

        --- Looking at the list of a command.
        abilities = {
            cursor = function(self) return self.ability_cursor end,
            axis = "vertical",
            cancel = function(self) self:enter("commands") end,
        },
    },

    -----------------------------------------------------------------------------------------------
    -- Opening, closing and states
    -----------------------------------------------------------------------------------------------

    --- Opens the materia menu for UiContainer.current_character_id.
    show = function(self)
        self.char_id = UiContainer.current_character_id
        self:activate()
        -- The cursors start at the first position, or where they were left if the cursor memory is on.
        if not UiContainer.cursor_memory() then
            -- The first slot of the weapon (Check is column 1). It goes back to Check if there are none.
            self.header_row, self.header_column = 1, 2
            self.command_cursor.position = 1
            self.list_cursor.position, self.list_cursor.first = 1, 1
        end
        self:refresh_character()
        -- Put all the cursor widgets on their positions, even the ones that are not visible yet.
        self:set_cursor("list", "Position" .. self.list_cursor.position)
        self:set_cursor("commands", "Position" .. self.command_cursor.position)
        self:enter("")
        ui_manager:get_widget("MateriaMenu"):set_visible(true)
        return 0
    end,

    --- Closes the materia menu and goes back to the main menu.
    hide = function(self)
        ui_manager:get_widget("MateriaMenu"):set_visible(false)
        self:deactivate()
        return 0
    end,

    --- Goes to the equip menu of the same character.
    open_equip_menu = function(self)
        UiContainer.play_sound("Cursor")
        UiContainer.current_character_id = self.char_id
        -- The equip menu takes the control when it opens. Taking it from this one before that would
        -- let it handle this same button press, and come back here.
        script:request_end_sync(Script.UI, "EquipMenu", "show", 0)
        ui_manager:get_widget("MateriaMenu"):set_visible(false)
    end,

    --- Refreshes the menu after the exchange menu closed (the equipment and stats may have changed).
    on_exchange_closed = function(self)
        self:refresh_character()
        self:enter("order")
    end,

    --- Shows everything about the current character: data, equipment, commands and the inventory.
    --
    -- The cursors are moved if their position doesn't exist for the character.
    refresh_character = function(self)
        self.commands = Characters.get_commands(self.char_id)
        self.command_cursor.total = #self.commands
        if self.command_cursor.position > #self.commands then self.command_cursor.position = 1 end
        self.header_column = math.min(self.header_column, self:header_columns(self.header_row))
        self:set_cursor("header", self:header_position())
        self:populate_character()
        self:populate_equip()
        self:populate_list()
    end,

    --- Updates the character after its materia changed.
    on_materia_changed = function(self)
        -- The materia change the stats, and the current HP and MP can't be over the new maximums.
        Characters.recalculate_stats(self.char_id)
        self:refresh_character()
    end,

    --- Shows the previous or next character of the party.
    --
    -- @param delta -1 for the previous one, 1 for the next one.
    -- @return False if there is no other character.
    change_character = function(self, delta)
        local id = UiContainer.party_member(self.char_id, delta)
        if id == nil then
            UiContainer.play_sound("Error")
            return false
        end
        UiContainer.play_sound("Cursor")
        self.char_id = id
        UiContainer.current_character_id = id
        self:refresh_character()
        self:enter("")
        return true
    end,

    --- Changes the state, showing the cursors and windows it has and the matching details.
    enter = function(self, state)
        self:set_state(state)
        local layout = LAYOUT[state]
        UiContainer.show_layout(ROOT, CURSORS, layout, WINDOWS)

        if state == "" then
            self:populate_header_details()
        elseif state == "list" or state == "trash" then
            self:on_list_move()
        elseif state == "order" then
            self:populate_header_details()
            self.order_cursor:refresh()
        elseif state == "trash_confirm" then
            self:populate_trash_window()
        elseif state == "commands" then
            self:populate_commands()
            self.command_cursor:refresh()
        elseif state == "abilities" then
            self.ability_cursor:refresh()
        end
    end,

    --- Moves the widgets of a cursor (the moving one and the blinking one) to a position.
    --
    -- @param name Key of CURSORS.
    -- @param animation Name of the animation of the position.
    set_cursor = function(self, name, animation)
        UiContainer.place_cursor(ROOT, CURSORS[name], animation)
    end,

    -----------------------------------------------------------------------------------------------
    -- Header
    -----------------------------------------------------------------------------------------------

    --- Equipment shown in a row of the header (the weapon or the armor of the character).
    equipment = function(self, row)
        return Characters[self.char_id][PARTS[row]]
    end,

    --- Number of positions of a row of the header: Check or Order, and the slots.
    header_columns = function(self, row)
        return 1 + #(Game.Items[self:equipment(row).id].slots)
    end,

    --- Name of the animation of the header cursor for its position.
    header_position = function(self)
        return "Position" .. self.header_row .. "-" .. self.header_column
    end,

    --- Moves the materia of the highlighted slot to the first empty position of the inventory.
    --
    -- Plays an Error sound if there is no materia in the slot (or the cursor is not on one), or
    -- the inventory is full.
    remove_materia = function(self)
        if Characters.is_guest(self.char_id) then
            UiContainer.play_sound("Error")
            return
        end
        local equipment = self:equipment(self.header_row)
        local slot = self.header_column - 2
        if slot >= 0 and equipment.materia[slot] ~= nil then
            for index = 1, MAX_MATERIA_SLOTS do
                if Materia[index] == nil then
                    UiContainer.play_sound(UiContainer.Sound.EQUIP)
                    Materia[index], equipment.materia[slot] = equipment.materia[slot], nil
                    self:on_materia_changed()
                    self:enter("")
                    return
                end
            end
        end
        UiContainer.play_sound("Error")
    end,

    --- Moves the cursor over the header.
    --
    -- Both directions wrap around. Changing the row keeps the column, or goes to the last slot if
    -- the row has fewer.
    --
    -- @param delta_row Rows to move.
    -- @param delta_column Columns to move.
    move_header = function(self, delta_row, delta_column)
        if delta_row ~= 0 then
            self.header_row = (self.header_row - 1 + delta_row) % #PARTS + 1
            self.header_column = math.min(self.header_column, self:header_columns(self.header_row))
        else
            local columns = self:header_columns(self.header_row)
            self.header_column = (self.header_column - 1 + delta_column) % columns + 1
        end
        UiContainer.play_sound("Cursor")
        self:set_cursor("header", self:header_position())
        self:populate_header_details()
    end,

    --- OK on the header: opens Check, Order or the list for a slot.
    confirm_header = function(self)
        if self.header_column > 1 then
            -- The materia of the guests can be looked at, but not changed.
            if Characters.is_guest(self.char_id) then return false end
            self:enter("list")
        elseif self.header_row == 1 then
            if #self.commands == 0 then return false end
            self:enter("commands")
        else
            self.order_cursor.position = 1
            self:enter("order")
        end
    end,

    --- Shows the details of what is highlighted in the header: the commands, a materia or nothing.
    populate_header_details = function(self)
        if self.header_column == 1 then
            if self.header_row == 1 then
                self:populate_commands()
            else
                self:hide_details()
            end
        else
            self:populate_materia_details(self:equipment(self.header_row).materia[self.header_column - 2])
        end
    end,

    -----------------------------------------------------------------------------------------------
    -- Materia list
    -----------------------------------------------------------------------------------------------

    --- Puts the cursors of the list on their position and shows the highlighted materia.
    on_list_move = function(self)
        self:set_cursor("list", "Position" .. self.list_cursor.position)
        self:populate_materia_details(Materia[self.list_cursor:index()])
    end,

    --- Moves the list by a page, keeping the row of the cursor.
    --
    -- @param delta -1 for the previous page, 1 for the next one.
    move_list_page = function(self, delta)
        local cursor = self.list_cursor
        local first = math.max(1, math.min(cursor.count - cursor.rows + 1, cursor.first + delta * cursor.rows))
        if first == cursor.first then
            UiContainer.play_sound("Error")
            return
        end
        UiContainer.play_sound("Cursor")
        cursor.first = first
        self:populate_list()
        self:on_list_move()
    end,

    --- Fills the rows of the materia list and moves its scroll bar.
    populate_list = function(self)
        local first = self.list_cursor.first
        for row = 1, LIST_ROWS do
            local materia = Materia[first + row - 1]
            local icon = widget("List.Icon" .. row)
            local name = widget("List.Name" .. row)
            icon:set_visible(materia ~= nil)
            name:set_visible(materia ~= nil)
            if materia ~= nil then
                local data = Game.Materia[materia.id]
                icon:set_image("icons/materia_" .. tostring(data.type) .. ".png")
                name:set_text(data.name)
            end
        end
        -- Between 3 pixels from the top and 21 from the bottom of the list.
        local fraction = (first - 1) / (MAX_MATERIA_SLOTS - LIST_ROWS)
        widget("List.Scroll"):set_y(fraction * 100, 3 - fraction * 24)
    end,

    --- Puts the highlighted materia of the list in the slot of the header cursor. The materia that
    -- was in the slot goes to the list. Any of the two can be empty.
    equip_materia = function(self)
        local equipment = self:equipment(self.header_row)
        local slot = self.header_column - 2
        local index = self.list_cursor:index()
        equipment.materia[slot], Materia[index] = Materia[index], equipment.materia[slot]
        self:on_materia_changed()
    end,

    --- Fills the window that shows the highlighted materia before it is trashed.
    populate_trash_window = function(self)
        local materia = Materia[self.list_cursor:index()]
        local data = Game.Materia[materia.id]
        widget("TrashWindow.Icon"):set_image("icons/materia_" .. tostring(data.type) .. ".png")
        widget("TrashWindow.Name"):set_text(data.name)
        populate_stars("TrashWindow.Star", data.type, materia_level(data, materia.ap or 0))
        widget("TrashWindow.AP"):set_text(UiContainer.pad_value(materia.ap or 0, 8))
    end,

    -----------------------------------------------------------------------------------------------
    -- Order menu
    -----------------------------------------------------------------------------------------------

    --- Puts the cursors of the Order menu on their position and shows the help of the option.
    on_order_move = function(self)
        self:set_cursor("order", "Position" .. self.order_cursor:index())
        widget("Help.Help"):set_text(ORDER_HELP[self.order_cursor:index()])
    end,

    --- Runs an option of the Order menu.
    --
    -- @param option One of ORDER.
    -- @return False if it can't be run (Error sound).
    run_order = function(self, option)
        -- Arrange and Trash only change the inventory; the other two, what the characters wear.
        if (option == ORDER.REMOVE_ALL or option == ORDER.EXCHANGE) and Characters.is_guest(self.char_id) then
            return false
        end
        if option == ORDER.REMOVE_ALL then
            if not self:remove_all_materia() then return false end
            UiContainer.play_sound(UiContainer.Sound.EQUIP)
            self:enter("")
            return
        end
        UiContainer.play_sound("Cursor")
        if option == ORDER.ARRANGE then
            self:arrange_materia()
        elseif option == ORDER.EXCHANGE then
            script:request_end_sync(Script.UI, "ExchangeMenu", "show", 0)
        elseif option == ORDER.TRASH then
            self:enter("trash")
        end
    end,

    --- IDs of the master materia (Master Command, Master Magic and Master Summon).
    MASTER_MATERIA = {[48] = true, [73] = true, [90] = true},

    --- Sorts the materia of the inventory, as the original game does.
    --
    -- By type (the order of Materia.TYPE: magic, support, command, independent, summon); in each
    -- type the master materia go first, then by ID ascending and by AP descending. The empty slots
    -- go at the end.
    arrange_materia = function(self)
        local sorted = {}
        for slot = 1, MAX_MATERIA_SLOTS do
            if Materia[slot] ~= nil then sorted[#sorted + 1] = {materia = Materia[slot], order = #sorted} end
        end
        local master = self.MASTER_MATERIA
        table.sort(sorted, function(l, r)
            local l_id, r_id = l.materia.id, r.materia.id
            local l_type, r_type = Game.Materia[l_id].type, Game.Materia[r_id].type
            if l_type ~= r_type then return l_type < r_type end
            if (master[l_id] == true) ~= (master[r_id] == true) then return master[l_id] == true end
            if l_id ~= r_id then return l_id < r_id end
            if (l.materia.ap or 0) ~= (r.materia.ap or 0) then return (l.materia.ap or 0) > (r.materia.ap or 0) end
            return l.order < r.order
        end)
        for slot = 1, MAX_MATERIA_SLOTS do
            Materia[slot] = sorted[slot] ~= nil and sorted[slot].materia or nil
        end
        self.list_cursor.position, self.list_cursor.first = 1, 1
        self:set_cursor("list", "Position1")
        self:populate_list()
    end,

    --- Moves all the materia equipped on the character to the inventory.
    --
    -- If the inventory has not room for all of it, as many as fit are removed (the ones of the weapon
    -- first, in slot order).
    -- @return False if nothing was removed.
    remove_all_materia = function(self)
        local equipped = {}
        for row = 1, #PARTS do
            local equipment = self:equipment(row)
            for slot = 0, 7 do
                if equipment.materia[slot] ~= nil then equipped[#equipped + 1] = {equipment, slot} end
            end
        end
        local free = {}
        for slot = 1, MAX_MATERIA_SLOTS do
            if Materia[slot] == nil then free[#free + 1] = slot end
        end
        local count = math.min(#equipped, #free)
        if count == 0 then return false end
        for i = 1, count do
            local place = equipped[i]
            Materia[free[i]] = place[1].materia[place[2]]
            place[1].materia[place[2]] = nil
        end
        self:on_materia_changed()
        return true
    end,

    -----------------------------------------------------------------------------------------------
    -- Commands and abilities
    -----------------------------------------------------------------------------------------------

    --- Moves the command cursor. The commands fill the columns from top to bottom.
    --
    -- Up and down wrap inside the column, left and right wrap around the columns keeping the row
    -- (or going to the last command of a shorter column).
    --
    -- @param delta_row Rows to move.
    -- @param delta_column Columns to move.
    move_command_cursor = function(self, delta_row, delta_column)
        local index = self.command_cursor:index() - 1
        local column, row = math.floor(index / COMMAND_ROWS), index % COMMAND_ROWS
        local columns = math.ceil(#self.commands / COMMAND_ROWS)
        local function length(c) return math.min(COMMAND_ROWS, #self.commands - c * COMMAND_ROWS) end
        if delta_row ~= 0 then
            row = (row + delta_row) % length(column)
        else
            column = (column + delta_column) % columns
            row = math.min(row, length(column) - 1)
        end
        UiContainer.play_sound("Cursor")
        self.command_cursor:set(column * COMMAND_ROWS + row + 1)
    end,

    --- Puts the cursors of the commands on their position and shows the help of the command.
    on_command_move = function(self)
        self:set_cursor("commands", "Position" .. self.command_cursor:index())
        local command = Game.Commands[self.commands[self.command_cursor:index()]]
        widget("Help.Help"):set_text(command ~= nil and command.description or "")
    end,

    --- Gets the kind of list a command opens.
    --
    -- @param command Definition of the command (an entry of Game.Commands).
    -- @return "magic", "summon" or "eskill", or nil if the command has no list.
    command_list_kind = function(self, command)
        local menu = command ~= nil and command.menu or nil
        if menu == Battle.Menu.MAGIC or menu == Battle.Menu.W_MAGIC then return "magic"
        elseif menu == Battle.Menu.SUMMON or menu == Battle.Menu.W_SUMMON then return "summon"
        elseif menu == Battle.Menu.E_SKILL then return "eskill"
        end
        return nil
    end,

    --- Opens the list of a command (spells, summons or enemy skills).
    --
    -- @return False if the command has no list, or it is empty.
    open_command = function(self)
        local command = Game.Commands[self.commands[self.command_cursor:index()]]
        local kind = self:command_list_kind(command)
        local entries = kind ~= nil and self:build_abilities(kind) or {}
        if #entries == 0 then return false end
        self.abilities = entries
        self.ability_cursor.count = #entries
        self.ability_cursor.position, self.ability_cursor.first = 1, 1
        self:populate_abilities()
        self:enter("abilities")
    end,

    --- Gets the spells, summons or enemy skills the character can use in battle.
    --
    -- @param kind "magic", "summon" or "eskill".
    -- @return List of {attack = ID of the attack, times = uses per battle of a summon}.
    build_abilities = function(self, kind)
        local abilities = Characters.get_abilities(self.char_id)
        local entries = {}
        if kind == "magic" then
            -- The spells of a materia go together.
            for _, group in ipairs(abilities.magic_groups) do
                for _, spell in ipairs(group) do entries[#entries + 1] = {attack = spell} end
            end
        elseif kind == "summon" then
            for _, summon in ipairs(abilities.summon) do
                entries[#entries + 1] = {attack = summon.id, times = summon.times}
            end
        else
            for _, skill in ipairs(abilities.e_skill) do entries[#entries + 1] = {attack = skill} end
        end
        return entries
    end,

    --- Fills the rows of the abilities list.
    populate_abilities = function(self)
        local window = "MateriaMenu.Container.Abilities."
        for row = 1, 10 do
            local entry = self.abilities[self.ability_cursor.first + row - 1]
            local data = entry ~= nil and Game.Attacks[entry.attack] or nil
            if data == nil then
                ui_manager:get_widget(window .. "Name" .. row):set_text("")
                ui_manager:get_widget(window .. "Mp" .. row):set_text("")
            else
                local name = data.name
                if entry.times ~= nil and entry.times < 255 then name = name .. " x" .. tostring(entry.times) end
                ui_manager:get_widget(window .. "Name" .. row):set_text(name)
                ui_manager:get_widget(window .. "Mp" .. row):set_text(UiContainer.pad_value(data.mp or 0, 3))
            end
        end
        self:populate_ability_help()
    end,

    --- Shows the description of the highlighted ability.
    populate_ability_help = function(self)
        local entry = self.abilities[self.ability_cursor:index()]
        local data = entry ~= nil and Game.Attacks[entry.attack] or nil
        ui_manager:get_widget("MateriaMenu.Container.Help.Help"):set_text(data ~= nil and data.description or "")
    end,

    --- Fills the rows of the abilities list.
    populate_abilities = function(self)
        for row = 1, LIST_ROWS do
            local entry = self.abilities[self.ability_cursor.first + row - 1]
            local data = entry ~= nil and Game.Attacks[entry.attack] or nil
            local name, mp = "", ""
            if data ~= nil then
                name = data.name
                if entry.times ~= nil and entry.times < 255 then name = name .. " x" .. tostring(entry.times) end
                mp = UiContainer.pad_value(data.mp or 0, 3)
            end
            widget("Abilities.Name" .. row):set_text(name)
            widget("Abilities.Mp" .. row):set_text(mp)
        end
    end,

    --- Puts the abilities cursor on its position and shows the description of the ability.
    on_ability_move = function(self)
        self:set_cursor("abilities", "Position" .. self.ability_cursor.position)
        local entry = self.abilities[self.ability_cursor:index()]
        local data = entry ~= nil and Game.Attacks[entry.attack] or nil
        widget("Help.Help"):set_text(data ~= nil and data.description or "")
    end,

    -----------------------------------------------------------------------------------------------
    -- Widgets
    -----------------------------------------------------------------------------------------------

    --- Shows the data of the character.
    populate_character = function(self)
        UiContainer.populate_character_data(ROOT .. "Character", Characters[self.char_id])
        widget("Character.Portrait"):set_image("characters/" .. tostring(self.char_id) .. ".png")
        widget("Character.WpnIcon"):set_image(UiContainer.weapon_icon(self.char_id))
    end,

    --- Fills the header with the weapon and armor names, slots, and equipped materia.
    populate_equip = function(self)
        for row, prefix in ipairs({"Wpn", "Arm"}) do
            local equipment = self:equipment(row)
            local item = Game.Items[equipment.id]
            local slots = "Character." .. (row == 1 and "WeaponSlots." or "ArmorSlots.")
            widget("Character." .. prefix .. "Lbl"):set_text(item.name)
            for i = 1, 8 do
                -- TODO: Change image for no-growth slots?
                widget(slots .. "Slot" .. i):set_visible(#item.slots >= i)
                -- A link joins an odd slot with the next one.
                if i % 2 ~= 0 then
                    widget(slots .. "Link" .. math.floor(i / 2) + 1):set_visible(
                        #item.slots > i and item.slots[i] == 1)
                end
                local materia = equipment.materia[i - 1]
                local icon = widget(slots .. "Mat" .. i)
                icon:set_visible(materia ~= nil)
                if materia ~= nil then
                    icon:set_image("icons/materia_" .. tostring(Game.Materia[materia.id].type) .. ".png")
                end
            end
        end
    end,

    --- Shows one of the panels of the details window.
    --
    -- @param panel "Empty", "Commands", "EnemySkill" or "Materia".
    show_panel = function(self, panel)
        for _, name in ipairs({"Empty", "Commands", "EnemySkill", "Materia"}) do
            widget("Details." .. name):set_visible(name == panel)
        end
    end,

    --- Empties the details window and the help.
    hide_details = function(self)
        self:show_panel("Empty")
        widget("Help.Help"):set_text("")
    end,

    --- Shows the commands the character has in battle in the details window.
    populate_commands = function(self)
        self:show_panel("Commands")
        widget("Help.Help"):set_text("")
        for i = 1, 12 do
            local text = widget("Details.Commands.Box.Command" .. i)
            local command = Game.Commands[self.commands[i]]
            text:set_visible(command ~= nil)
            if command ~= nil then
                -- Commands with a list but nothing in it (no enemy skill learned...) are dimmed.
                local kind = self:command_list_kind(command)
                local shade = (kind ~= nil and #self:build_abilities(kind) == 0) and 0.6 or 1
                -- The colour has to be set before the text, as it applies to it when it's set.
                text:set_colour(shade, shade, shade)
                text:set_text(command.name)
            end
        end
    end,

    --- Shows the skills learned by an enemy skill materia.
    --
    -- @param materia Enemy Skill materia (an entry of Materia, or equipped).
    populate_e_skill_details = function(self, materia)
        local data = Game.Materia[materia.id]
        local skills = materia.skills or {}
        self:show_panel("EnemySkill")
        widget("Help.Help"):set_text(data.description)
        widget("Details.EnemySkill.Name"):set_text(data.name)
        for s = 1, 24 do
            local learned = skills[s] == true
            widget("Details.EnemySkill.Stars.Star" .. s):set_image(
                learned and "icons/materia_star_3.png" or "icons/materia_star_empty_3.png")
            local name = widget("Details.EnemySkill.Skills.Skill" .. s)
            name:set_visible(learned)
            if learned then name:set_text(Game.Attacks[Characters.FIRST_E_SKILL_ATTACK + s - 1].name) end
        end
    end,

    --- Shows the details of a materia.
    --
    -- @param instance Materia (an entry of Materia, or equipped), or nil to empty the window.
    populate_materia_details = function(self, instance)
        local materia = instance ~= nil and Game.Materia[instance.id] or nil
        if materia == nil then
            self:hide_details()
            return
        end
        if instance.id == Materia.ENEMY_SKILL_ID then
            self:populate_e_skill_details(instance)
            return
        end

        self:show_panel("Materia")
        widget("Help.Help"):set_text(materia.description)
        local ap = instance.ap or 0
        local level, max_level = materia_level(materia, ap)
        local ap_next = level < max_level and materia.levels_ap[level + 1] - ap or 0

        local panel = "Details.Materia."
        widget(panel .. "Icon"):set_image("icons/materia_" .. tostring(materia.type) .. ".png")
        widget(panel .. "Name"):set_text(materia.name)
        populate_stars(panel .. "Stars.Star", materia.type, level, max_level)
        widget(panel .. "AP"):set_text(UiContainer.pad_value(ap, 6))
        widget(panel .. "APNext"):set_text(UiContainer.pad_value(ap_next, 6))

        local abilities = materia_abilities(materia, level)
        for a = 1, 5 do
            local text = widget(panel .. "Abilities.Ability" .. a)
            local ability = abilities[a]
            text:set_visible(ability ~= nil)
            if ability ~= nil then
                local shade = ability.enabled and 1 or 0.6
                text:set_colour(shade, shade, shade)
                text:set_text(ability.text)
            end
        end

        -- Effects on the stats, if any.
        local effects = {}
        for _, stat in ipairs(STATS) do
            local value = materia.stats[stat.key]
            if value ~= nil and value ~= 0 then
                local colour = value < 0 and "1 0 0" or "1 1 0"
                local sign = value < 0 and "-" or "+"
                effects[#effects + 1] = {
                    name = "<include name=\"" .. stat.name .. "\" />",
                    value = "<colour value=\"" .. colour .. "\">" .. sign
                        .. UiContainer.pad_value(math.abs(value), 2) .. stat.suffix .. "</colour>",
                }
            end
        end
        for row = 1, EFFECT_ROWS do
            local name = widget(panel .. "Effects.Stat" .. row)
            local value = widget(panel .. "Effects.Val" .. row)
            local effect = effects[row]
            name:set_visible(effect ~= nil)
            value:set_visible(effect ~= nil)
            if effect ~= nil then
                name:set_text(effect.name)
                value:set_text(effect.value)
            end
        end
    end,
}
