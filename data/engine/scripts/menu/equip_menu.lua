if UiContainer == nil then UiContainer = {} end

local ROOT = "EquipMenu.Container."

--- Rows visible in the item list.
local LIST_ROWS = 10

--- Positions of the header, in order.
local SLOTS = {
    { type = Inventory.ITEM_TYPE.WEAPON, label = "WpnLbl" },
    { type = Inventory.ITEM_TYPE.ARMOR, label = "ArmLbl" },
    { type = Inventory.ITEM_TYPE.ACCESSORY, label = "AccLbl" },
}

--- Stats of the stats window: key in the stats of the character, and prefix of the widgets.
local STATS = {
    { key = "atk", widget = "Atk" },
    { key = "acc", widget = "Acc" },
    { key = "def", widget = "Def" },
    { key = "eva", widget = "Eva" },
    { key = "matk", widget = "MAtk" },
    { key = "mdef", widget = "MDef" },
    { key = "meva", widget = "MEva" },
}

--- The cursor of the header, that blinks while the player is in the list.
local HEADER_CURSOR = { active = "Character.Cursor", held = "Character.Held" }

--- Gets a widget of the menu.
-- @param path Path of the widget, from the container of the menu.
local function widget(path)
    return ui_manager:get_widget(ROOT .. path)
end

--- The equip menu.
--
-- At first the cursor is in the header, over the weapon, armor and accessory of the character. The
-- windows below show the slots of the highlighted one and the stats. OK goes to the list of the
-- items of the inventory that can go there, where the stats show how they would change. OK equips
-- the highlighted item.
--
-- In the header, L1 and R1 change to another character of the party, the menu button (triangle)
-- removes the accessory, and the extra button (square) goes to the materia menu.
UiContainer.EquipMenu = UiContainer.Menu.new{

    id = "equip",
    parent = "main",

    --- ID of the character the menu is open for.
    char_id = -1,

    --- IDs of the items of the inventory that can be put in the highlighted position of the header.
    items = {},

    --- Cursor over the positions of the header (see SLOTS).
    header_cursor = UiContainer.Cursor.new{
        total = #SLOTS,
        on_move = function() UiContainer.EquipMenu:on_header_move() end,
    },

    --- Cursor over the item list.
    list_cursor = UiContainer.ListCursor.new{
        rows = LIST_ROWS,
        on_scroll = function() UiContainer.EquipMenu:populate_list() end,
        on_move = function() UiContainer.EquipMenu:on_list_move() end,
    },

    states = {
        --- Choosing what to change.
        [""] = {
            cursor = function(self) return self.header_cursor end,
            axis = "vertical",
            confirm = function(self) return self:open_list() end,
            cancel = function(self)
                script:request_end_sync(Script.UI, "EquipMenu", "hide", 0)
            end,
            buttons = {
                [Config.ACTIONS.L1] = function(self, event)
                    if event == "Press" then self:change_character(-1) end
                end,
                [Config.ACTIONS.R1] = function(self, event)
                    if event == "Press" then self:change_character(1) end
                end,
                -- Triangle.
                [Config.ACTIONS.MENU] = function(self, event)
                    if event == "Press" then self:remove_accessory() end
                end,
                -- Square.
                [Config.ACTIONS.EXTRA] = function(self, event)
                    if event == "Press" then self:open_materia_menu() end
                end,
            },
        },

        --- Choosing the item to equip.
        list = {
            cursor = function(self) return self.list_cursor end,
            axis = "vertical",
            confirm_sound = false,
            confirm = function(self)
                -- It fails if there is no room for the materia of the slots that would be lost.
                if not Characters.equip(self.char_id, self.items[self.list_cursor:index()]) then
                    return false
                end
                UiContainer.play_sound(UiContainer.Sound.EQUIP)
                self:populate_character()
                self:enter("")
            end,
            cancel = function(self) self:enter("") end,
            buttons = {
                [Config.ACTIONS.L1] = function(self) self:move_list_page(-1) end,
                [Config.ACTIONS.R1] = function(self) self:move_list_page(1) end,
            },
        },
    },

    -----------------------------------------------------------------------------------------------
    -- Opening, closing and states
    -----------------------------------------------------------------------------------------------

    --- Opens the equip menu for UiContainer.current_character_id.
    show = function(self)
        self.char_id = UiContainer.current_character_id
        self:activate()
        -- The cursor starts at the weapon, or where it was left if the cursor memory is on.
        if not UiContainer.cursor_memory() then self.header_cursor.position = 1 end
        self:populate_character()
        self:enter("")
        ui_manager:get_widget("EquipMenu"):set_visible(true)
        return 0
    end,

    --- Closes the equip menu and goes back to the main menu.
    hide = function(self)
        ui_manager:get_widget("EquipMenu"):set_visible(false)
        self:deactivate()
        return 0
    end,

    --- Goes to the materia menu of the same character.
    open_materia_menu = function(self)
        UiContainer.play_sound("Cursor")
        UiContainer.current_character_id = self.char_id
        -- The materia menu takes the control when it opens. Taking it from this one before that
        -- would let it handle this same button press, and come back here.
        script:request_end_sync(Script.UI, "MateriaMenu", "show", 0)
        ui_manager:get_widget("EquipMenu"):set_visible(false)
    end,

    --- Changes the state, showing its cursors and the matching details.
    --
    -- @param state "" (header) or "list".
    enter = function(self, state)
        self:set_state(state)
        local in_list = state == "list"
        UiContainer.show_layout(ROOT, {header = HEADER_CURSOR}, {header = in_list and "held" or "active"})
        widget("List.Cursor"):set_visible(in_list)
        if in_list then
            self.list_cursor:refresh()
        else
            self.items = {}
            self:populate_list()
            self.header_cursor:refresh()
        end
    end,

    -----------------------------------------------------------------------------------------------
    -- Header
    -----------------------------------------------------------------------------------------------

    --- ID of the item equipped in a position of the header (nil if there is no accessory).
    --
    -- @param position Index in SLOTS.
    equipped_id = function(self, position)
        local character = Characters[self.char_id]
        if SLOTS[position].type == Inventory.ITEM_TYPE.WEAPON then return character.weapon.id
        elseif SLOTS[position].type == Inventory.ITEM_TYPE.ARMOR then return character.armor.id
        end
        return character.accessory
    end,

    --- Puts the cursors of the header on their position and shows the highlighted item.
    on_header_move = function(self)
        UiContainer.place_cursor(ROOT, HEADER_CURSOR, "Position" .. self.header_cursor:index())
        self:populate_item(SLOTS[self.header_cursor:index()].type, self:equipped_id(self.header_cursor:index()))
        self:populate_stats(nil)
    end,

    --- Shows the previous or next character of the party.
    --
    -- @param delta -1 for the previous one, 1 for the next one.
    change_character = function(self, delta)
        local id = UiContainer.party_member(self.char_id, delta)
        if id == nil then
            UiContainer.play_sound("Error")
            return
        end
        UiContainer.play_sound("Cursor")
        self.char_id = id
        UiContainer.current_character_id = id
        self:populate_character()
        self:enter("")
    end,

    --- Moves the accessory to the inventory. Error sound if it is not highlighted or there is none.
    -- Weapons and armors can only be changed.
    remove_accessory = function(self)
        if SLOTS[self.header_cursor:index()].type ~= Inventory.ITEM_TYPE.ACCESSORY
            or Characters.is_guest(self.char_id)
            or not Characters.unequip_accessory(self.char_id)
        then
            UiContainer.play_sound("Error")
            return
        end
        UiContainer.play_sound(UiContainer.Sound.EQUIP)
        self:populate_character()
        self:enter("")
    end,

    -----------------------------------------------------------------------------------------------
    -- Item list
    -----------------------------------------------------------------------------------------------

    --- Gets the items of the inventory the character can put in a position of the header.
    --
    -- The item that is already equipped is not included, even if there are more in the inventory.
    --
    -- @param position Index in SLOTS.
    -- @return List of IDs of items, in the order of the inventory.
    available_items = function(self, position)
        local items = {}
        local equipped = self:equipped_id(position)
        -- The inventory can have empty slots in between, so ipairs() can't be used.
        for slot = 1, MAX_INVENTORY_SLOTS do
            local entry = Inventory[slot]
            if entry ~= nil and entry.item ~= nil and entry.item ~= equipped
                and Game.Items[entry.item].type == SLOTS[position].type
            then
                for _, user in ipairs(Game.Items[entry.item].users) do
                    if user == self.char_id then
                        items[#items + 1] = entry.item
                        break
                    end
                end
            end
        end
        return items
    end,

    --- Opens the list of items for the highlighted position of the header.
    --
    -- @return False if there is nothing to put there (Error sound).
    open_list = function(self)
        if Characters.is_guest(self.char_id) then return false end
        local items = self:available_items(self.header_cursor:index())
        if #items == 0 then return false end
        self.items = items
        self.list_cursor.count = #items
        self.list_cursor.position, self.list_cursor.first = 1, 1
        self:populate_list()
        self:enter("list")
    end,

    --- Puts the list cursor on its position, and shows the highlighted item and the stats with it.
    on_list_move = function(self)
        widget("List.Cursor"):set_default_animation("Position" .. self.list_cursor.position)
        local id = self.items[self.list_cursor:index()]
        self:populate_item(SLOTS[self.header_cursor:index()].type, id)
        self:populate_stats(Characters.preview_equip(self.char_id, id))
    end,

    --- Moves the list by a page, keeping the row of the cursor if possible.
    --
    -- @param delta -1 for the previous page, 1 for the next one.
    move_list_page = function(self, delta)
        local cursor = self.list_cursor
        local last_first = math.max(1, cursor.count - cursor.rows + 1)
        local first = math.max(1, math.min(last_first, cursor.first + delta * cursor.rows))
        if first == cursor.first then
            UiContainer.play_sound("Error")
            return
        end
        UiContainer.play_sound("Cursor")
        cursor.first = first
        self:populate_list()
        self:on_list_move()
    end,

    --- Fills the rows of the item list. The scroll bar is only shown if the items don't fit.
    populate_list = function(self)
        local first = #self.items > 0 and self.list_cursor.first or 1
        for row = 1, LIST_ROWS do
            local id = self.items[first + row - 1]
            widget("List.Item" .. row):set_text(id ~= nil and Game.Items[id].name or "")
        end
        local visible = #self.items > LIST_ROWS
        widget("List.ScrollBg"):set_visible(visible)
        widget("List.Scroll"):set_visible(visible)
        if visible then
            -- Between 3 pixels from the top and 21 from the bottom of the list.
            local fraction = (first - 1) / (#self.items - LIST_ROWS)
            widget("List.Scroll"):set_y(fraction * 100, 3 - fraction * 24)
        end
    end,

    -----------------------------------------------------------------------------------------------
    -- Widgets
    -----------------------------------------------------------------------------------------------

    --- Shows the data of the character and the names of what is equipped.
    populate_character = function(self)
        UiContainer.populate_character_data(ROOT .. "Character", Characters[self.char_id])
        widget("Character.Portrait"):set_image("characters/" .. tostring(self.char_id) .. ".png")
        widget("Character.WpnIcon"):set_image(UiContainer.weapon_icon(self.char_id))
        for position, slot in ipairs(SLOTS) do
            local id = self:equipped_id(position)
            widget("Character." .. slot.label):set_text(id ~= nil and Game.Items[id].name or "")
        end
    end,

    --- Shows the description of an item and, for weapons and armors, its materia slots.
    --
    -- @param item_type Type of the position. The slots window is empty for accessories.
    -- @param id ID of the item, or nil.
    populate_item = function(self, item_type, id)
        local item = id ~= nil and Game.Items[id] or nil
        widget("Help.Help"):set_text(item ~= nil and item.description or "")
        local has_slots = item ~= nil and item_type ~= Inventory.ITEM_TYPE.ACCESSORY
        widget("SlotsEmpty"):set_visible(not has_slots)
        widget("Slots"):set_visible(has_slots)
        if not has_slots then return end
        local growth = (item.growth >= 0 and item.growth <= 3) and item.growth or 1
        for g = 0, 3 do
            widget("Slots.Growth" .. g):set_visible(g == growth)
        end
        local image = growth == 0 and "icons/materia_slot_no_growth.png" or "icons/materia_slot.png"
        for s = 1, 8 do
            local slot = widget("Slots.Slot" .. s)
            slot:set_visible(#item.slots >= s)
            slot:set_image(image)
            -- A link joins an odd slot with the next one.
            if s % 2 ~= 0 then
                widget("Slots.Link" .. math.floor(s / 2) + 1):set_visible(
                    #item.slots > s and item.slots[s] == 1)
            end
        end
    end,

    --- Shows the stats of the character and, next to the ones that would change, the new values.
    --
    -- @param preview Stats with another item (see Characters.preview_equip), or nil.
    populate_stats = function(self, preview)
        local stats = Characters[self.char_id].stats
        for _, stat in ipairs(STATS) do
            local current = stats[stat.key]
            widget("Stats." .. stat.widget):set_text(UiContainer.pad_value(current, 4))
            local changes = preview ~= nil and preview[stat.key] ~= current
            local arrow = widget("Stats." .. stat.widget .. "Arw")
            local difference = widget("Stats." .. stat.widget .. "Dif")
            arrow:set_visible(changes)
            difference:set_visible(changes)
            if changes then
                -- Yellow if it goes up, red if it goes down. The colour has to be set before the
                -- text, as it applies to it when it's set.
                if preview[stat.key] > current then
                    difference:set_colour(1, 1, 0)
                else
                    difference:set_colour(1, 0, 0)
                end
                difference:set_text(UiContainer.pad_value(preview[stat.key], 4))
            end
        end
    end,
}
