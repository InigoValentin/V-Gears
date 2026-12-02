if UiContainer == nil then UiContainer = {} end

local ROOT = "ItemMenu.Container."

--- Rows visible in the item list and in the key items window.
local LIST_ROWS = 13

--- Number of key items, and how many are shown in each row.
local KEY_ITEMS = 51
local KEY_COLUMNS = 2

--- Options of the top bar, in order.
local BAR = { USE = 1, ORDER = 2, KEY_ITEMS = 3 }

--- Orders of the Order window, by position of the cursor.
local ORDERS = {
    Inventory.ORDER.CUSTOM, Inventory.ORDER.FIELD, Inventory.ORDER.BATTLE, Inventory.ORDER.THROW,
    Inventory.ORDER.TYPE, Inventory.ORDER.NAME, Inventory.ORDER.MOST, Inventory.ORDER.LEAST,
}

--- Widgets of the cursors: the one that is being moved and, for some, a blinking one that stays
-- where a choice was made. Both define the same "Position..." animations.
local CURSORS = {
    bar = { active = "ItemMenuTopBar.Cursor", held = "ItemMenuTopBar.Held" },
    items = { active = "ItemList.Cursor", held = "ItemList.Held" },
    order = { active = "ItemOrder.Cursor" },
    target = { active = "ItemMenuCharacters.Cursor" },
    targets = { active = "ItemMenuCharacters.CursorMultiple" },
    keys = { active = "KeyItems.Cursor" },
}

--- Cursors and windows shown in each state of the menu. The cursors that are not listed are hidden.
-- In the custom order, the blinking cursor of the list is shown over the picked item (see
-- update_picked), and the characters state shows one or all the cursors of the characters.
local LAYOUT = {
    [""] = { bar = "active" },
    items = { bar = "held", items = "active" },
    order = { bar = "held", order = "active", windows = { "ItemOrder" } },
    custom = { bar = "held", items = "active" },
    target = { bar = "held", items = "held" },
    message = { bar = "held", items = "held", windows = { "Message" } },
    keys = { bar = "held", keys = "active", windows = { "KeyItems" } },
}

--- Windows that are only shown in some states.
local WINDOWS = { "ItemOrder", "KeyItems", "Message" }

--- Gets a widget of the menu.
-- @param path Path of the widget, from the container of the menu.
local function widget(path)
    return ui_manager:get_widget(ROOT .. path)
end

--- Moves a scroll bar.
--
-- @param path Path of the scroll bar.
-- @param first First visible row.
-- @param count Rows of the list.
local function set_scroll(path, first, count)
    -- Between 3 pixels from the top and 21 from the bottom of the list.
    local fraction = (first - 1) / (count - LIST_ROWS)
    widget(path):set_y(fraction * 100, 3 - fraction * 24)
end

--- The item menu.
--
-- It opens on the list of items. Cancel goes to the top bar, with its options:
--  * Use goes to the list. OK on an item that can be used from the menu goes to the characters, to
--    choose who receives it (some items are for all of them).
--  * Order opens a window to sort the items. Custom moves them by hand: OK picks an item and OK on
--    another one swaps them.
--  * Key Items shows the key items.
-- L1 and R1 move the lists by pages.
UiContainer.ItemMenu = UiContainer.Menu.new{

    id = "item",
    parent = "main",

    --- ID of the item being used.
    item_in_use = nil,

    --- Inventory position of the item picked in the custom order, or nil.
    picked = nil,

    --- Column of the cursor in the key items window.
    key_column = 1,

    --- Party slots with a character, by position of the target cursor.
    target_slots = {},

    --- Cursor over the top bar.
    bar_cursor = UiContainer.Cursor.new{
        total = 3,
        on_move = function() UiContainer.ItemMenu:on_bar_move() end,
    },

    --- Cursor over the items of the inventory.
    item_cursor = UiContainer.ListCursor.new{
        rows = LIST_ROWS,
        count = MAX_INVENTORY_SLOTS,
        on_scroll = function() UiContainer.ItemMenu:populate_items() end,
        on_move = function() UiContainer.ItemMenu:on_item_move() end,
    },

    --- Cursor over the options of the Order window.
    order_cursor = UiContainer.Cursor.new{
        total = #ORDERS,
        on_move = function(position) UiContainer.ItemMenu:set_cursor("order", "Position" .. position) end,
    },

    --- Cursor over the characters of the party, to choose who receives an item.
    target_cursor = UiContainer.Cursor.new{
        total = 1,
        on_move = function(position) UiContainer.ItemMenu:on_target_move(position) end,
    },

    --- Cursor over the rows of the key items.
    key_cursor = UiContainer.ListCursor.new{
        rows = LIST_ROWS,
        count = math.ceil(KEY_ITEMS / KEY_COLUMNS),
        on_scroll = function() UiContainer.ItemMenu:populate_key_items() end,
        on_move = function() UiContainer.ItemMenu:on_key_move() end,
    },

    states = {
        --- Choosing an option of the top bar.
        [""] = {
            cursor = function(self) return self.bar_cursor end,
            axis = "horizontal",
            confirm = function(self, cursor)
                if cursor:index() == BAR.USE then
                    self:enter("items")
                elseif cursor:index() == BAR.ORDER then
                    self.order_cursor.position = 1
                    self:enter("order")
                else
                    self:enter("keys")
                end
            end,
            cancel = function(self)
                script:request_end_sync(Script.UI, "ItemMenu", "hide", 0)
            end,
        },

        --- Choosing the item to use.
        items = {
            cursor = function(self) return self.item_cursor end,
            axis = "vertical",
            confirm_sound = false,
            confirm = function(self)
                local entry = Inventory[self.item_cursor:index()]
                if entry == nil or not Characters.can_use_menu_item(entry.item) then return false end
                if Characters.is_save_crystal(entry.item) then return self:use_save_crystal() end
                self.item_in_use = entry.item
                UiContainer.play_sound("Cursor")
                self:enter("target")
            end,
            cancel = function(self) self:enter("") end,
            buttons = {
                [Config.ACTIONS.L1] = function(self) self:move_page(self.item_cursor, -1) end,
                [Config.ACTIONS.R1] = function(self) self:move_page(self.item_cursor, 1) end,
            },
        },

        --- Choosing the character that receives the item.
        target = {
            -- The items of the whole party have no cursor to move.
            cursor = function(self)
                if Characters.is_party_item(self.item_in_use) then return nil end
                return self.target_cursor
            end,
            axis = "vertical",
            confirm_sound = false,
            confirm = function(self) return self:use_item() end,
            cancel = function(self) self:enter("items") end,
        },

        --- Showing what a character says about a limit manual. OK or Cancel close it.
        message = {
            confirm = function(self) self:close_message() end,
            cancel = function(self) self:close_message() end,
        },

        --- Choosing how to sort the items.
        order = {
            cursor = function(self) return self.order_cursor end,
            axis = "vertical",
            confirm = function(self, cursor)
                local order = ORDERS[cursor:index()]
                if order == Inventory.ORDER.CUSTOM then
                    self.picked = nil
                    self:enter("custom")
                else
                    Inventory.sort(order)
                    self:populate_items()
                    self:enter("")
                end
            end,
            cancel = function(self) self:enter("") end,
        },

        --- Sorting the items by hand.
        custom = {
            cursor = function(self) return self.item_cursor end,
            axis = "vertical",
            confirm_sound = false,
            confirm = function(self) self:swap_items() end,
            cancel = function(self)
                if self.picked ~= nil then
                    -- Drop the picked item.
                    self.picked = nil
                    self:update_picked()
                else
                    self:enter("order")
                end
            end,
            buttons = {
                [Config.ACTIONS.L1] = function(self) self:move_page(self.item_cursor, -1) end,
                [Config.ACTIONS.R1] = function(self) self:move_page(self.item_cursor, 1) end,
            },
        },

        --- Looking at the key items.
        keys = {
            cursor = function(self) return self.key_cursor end,
            axis = "vertical",
            cancel = function(self) self:enter("") end,
            buttons = {
                [Config.CONTROLS.LEFT] = function(self) self:move_key_column(-1) end,
                [Config.CONTROLS.RIGHT] = function(self) self:move_key_column(1) end,
                [Config.ACTIONS.L1] = function(self) self:move_page(self.key_cursor, -1) end,
                [Config.ACTIONS.R1] = function(self) self:move_page(self.key_cursor, 1) end,
            },
        },
    },

    -----------------------------------------------------------------------------------------------
    -- Opening, closing and states
    -----------------------------------------------------------------------------------------------

    --- Opens the item menu.
    show = function(self)
        self:activate()
        self.picked = nil
        -- The cursors start at the first position, or where they were left if the cursor memory is on.
        if not UiContainer.cursor_memory() then
            self.item_cursor.position, self.item_cursor.first = 1, 1
            self.key_cursor.position, self.key_cursor.first = 1, 1
            self.key_column = 1
            self.target_cursor.position = 1
        end
        self.bar_cursor.position = BAR.USE
        self:set_cursor("bar", "Position" .. BAR.USE)
        self:set_cursor("keys", "Position" .. self.key_cursor.position .. "-" .. self.key_column)
        self:populate_characters()
        self:populate_items()
        self:populate_key_items()
        self:enter("items")
        ui_manager:get_widget("ItemMenu"):set_visible(true)
        return 0
    end,

    --- Closes the item menu and goes back to the main menu.
    hide = function(self)
        ui_manager:get_widget("ItemMenu"):set_visible(false)
        self:deactivate()
        return 0
    end,

    --- Changes the state, showing the cursors and windows it has and the matching description.
    enter = function(self, state)
        self:set_state(state)
        local layout = LAYOUT[state]
        UiContainer.show_layout(ROOT, CURSORS, layout, WINDOWS)
        self:set_description("")

        if state == "" then
            self.bar_cursor:refresh()
        elseif state == "items" or state == "custom" then
            self.item_cursor:refresh()
        elseif state == "order" then
            self.order_cursor:refresh()
        elseif state == "keys" then
            self.key_cursor:refresh()
        elseif state == "target" then
            self:show_item_description(self.item_cursor:index())
            self:open_targets()
        end
    end,

    --- Moves the widgets of a cursor (the moving one and the blinking one) to a position.
    --
    -- @param name Key of CURSORS.
    -- @param animation Name of the animation of the position.
    set_cursor = function(self, name, animation)
        UiContainer.place_cursor(ROOT, CURSORS[name], animation)
    end,

    --- Shows a text in the bar of the description.
    set_description = function(self, text)
        widget("ItemMenuSecondBar.ItemText"):set_text(text)
    end,

    --- Puts the cursor of the top bar on its position. The key items are shown while their option is
    -- highlighted.
    on_bar_move = function(self)
        local position = self.bar_cursor:index()
        self:set_cursor("bar", "Position" .. position)
        widget("KeyItems"):set_visible(position == BAR.KEY_ITEMS)
    end,

    --- Moves a list by a page, keeping the row of the cursor.
    --
    -- @param cursor The cursor of the list (a ListCursor).
    -- @param delta -1 for the previous page, 1 for the next one.
    move_page = function(self, cursor, delta)
        local first = math.max(1, math.min(cursor.count - cursor.rows + 1, cursor.first + delta * cursor.rows))
        if first == cursor.first then
            UiContainer.play_sound("Error")
            return
        end
        UiContainer.play_sound("Cursor")
        cursor.first = first
        if cursor.on_scroll ~= nil then cursor.on_scroll(first) end
        cursor:refresh()
    end,

    -----------------------------------------------------------------------------------------------
    -- Items
    -----------------------------------------------------------------------------------------------

    --- Puts the list cursor on its position and shows the description of the item.
    on_item_move = function(self)
        self:set_cursor("items", "Position" .. self.item_cursor.position)
        self:show_item_description(self.item_cursor:index())
        if self:get_state() == "custom" then self:update_picked() end
    end,

    --- Shows the description of an item of the inventory, or clears it if the slot is empty.
    show_item_description = function(self, slot)
        local entry = Inventory[slot]
        self:set_description(entry ~= nil and Game.Items[entry.item].description or "")
    end,

    --- OK in the custom order: picks the highlighted item, or swaps it with the picked one.
    --
    -- Items can only be swapped with other items, so the list never gets empty places in the
    -- middle.
    swap_items = function(self)
        local index = self.item_cursor:index()
        if self.picked == index then
            UiContainer.play_sound("Back")
            self.picked = nil
        elseif Inventory[index] == nil then
            UiContainer.play_sound("Error")
            return
        elseif self.picked == nil then
            UiContainer.play_sound("Cursor")
            self.picked = index
        else
            UiContainer.play_sound("Cursor")
            Inventory[self.picked], Inventory[index] = Inventory[index], Inventory[self.picked]
            self.picked = nil
            self:populate_items()
            self:show_item_description(index)
        end
        self:update_picked()
    end,

    --- Shows the blinking cursor on the item picked in the custom order, if it is visible.
    update_picked = function(self)
        local held = widget(CURSORS.items.held)
        local row = self.picked ~= nil and self.picked - self.item_cursor.first + 1 or 0
        if row < 1 or row > LIST_ROWS then
            held:set_visible(false)
            return
        end
        UiContainer.place_cursor(ROOT, {held = CURSORS.items.held}, "Position" .. row)
        held:set_visible(true)
    end,

    --- Fills the rows of the item list and moves its scroll bar.
    populate_items = function(self)
        local first = self.item_cursor.first
        for row = 1, LIST_ROWS do
            local entry = Inventory[first + row - 1]
            local icon = widget("ItemList.Icon" .. row)
            local name = widget("ItemList.Name" .. row)
            local colon = widget("ItemList.Colon" .. row)
            local quantity = widget("ItemList.Qty" .. row)
            for _, part in ipairs({icon, name, colon, quantity}) do part:set_visible(entry ~= nil) end
            if entry ~= nil then
                local item = Game.Items[entry.item]
                -- The items that can't be used from the menu are gray. The colour has to be set
                -- before the text, as it applies to it when it's set.
                local shade = Characters.can_use_menu_item(entry.item) and 1 or 0.6
                for _, text in ipairs({name, colon, quantity}) do text:set_colour(shade, shade, shade) end
                name:set_text(item.name)
                colon:set_text(":")
                quantity:set_text(tostring(entry.quantity))
                local image = self:item_icon(item)
                if image ~= nil then icon:set_image(image) end
            end
        end
        set_scroll("ItemList.Scroll", first, MAX_INVENTORY_SLOTS)
    end,

    --- Gets the icon of an item.
    item_icon = function(self, item)
        if item.type == Inventory.ITEM_TYPE.ITEM then return "icons/item_item.png"
        elseif item.type == Inventory.ITEM_TYPE.ARMOR then return "icons/item_armor.png"
        elseif item.type == Inventory.ITEM_TYPE.ACCESSORY then return "icons/item_accessory.png"
        elseif item.type == Inventory.ITEM_TYPE.WEAPON then
            -- The icon of the kind of weapon of its user.
            for _, user in ipairs(item.users) do
                if user >= 0 and user <= 10 then return UiContainer.weapon_icon(user) end
            end
        end
        return nil
    end,

    --- Uses the Save Crystal and closes the whole menu, so the field can ask about it.
    --
    -- @return False if it can't be used.
    use_save_crystal = function(self)
        if not Characters.use_save_crystal() then return false end
        UiContainer.play_sound(UiContainer.Sound.ITEM)
        -- The main menu closes and takes the control from this one. Taking it before that would
        -- let it handle this same button press.
        script:request_end_sync(Script.UI, "MainMenu", "hide", 0)
        ui_manager:get_widget("ItemMenu"):set_visible(false)
    end,

    -----------------------------------------------------------------------------------------------
    -- Characters
    -----------------------------------------------------------------------------------------------

    --- Shows the data of the party.
    populate_characters = function(self)
        for slot = 1, Party.MAX do
            local path = "ItemMenuCharacters.Character" .. slot
            local id = Party[slot]
            if id ~= nil and Characters[id] ~= nil then
                UiContainer.populate_character_data(ROOT .. path, Characters[id])
                widget(path .. ".Portrait"):set_image("characters/" .. tostring(id) .. ".png")
            else
                UiContainer.populate_character_data(ROOT .. path, nil)
            end
        end
    end,

    --- Shows the cursor (or cursors) to choose who receives the item in use.
    open_targets = function(self)
        self.target_slots = {}
        for slot = 1, Party.MAX do
            local present = Party[slot] ~= nil and Characters[Party[slot]] ~= nil
            if present then self.target_slots[#self.target_slots + 1] = slot end
            widget(CURSORS.targets.active .. ".Cursor" .. slot):set_visible(present)
        end
        local party = Characters.is_party_item(self.item_in_use)
        widget(CURSORS.targets.active):set_visible(party)
        widget(CURSORS.target.active):set_visible(not party)
        self.target_cursor.total = #self.target_slots
        if self.target_cursor.position > #self.target_slots then self.target_cursor.position = 1 end
        self.target_cursor:refresh()
    end,

    --- Puts the cursor of the characters on one of them.
    --
    -- @param position Position in target_slots.
    on_target_move = function(self, position)
        local slot = self.target_slots[position]
        if slot ~= nil then self:set_cursor("target", "Position" .. slot) end
    end,

    --- Uses the item on the chosen character, or on the party.
    --
    -- @return False if it had no effect (Error sound).
    use_item = function(self)
        local target = Party[self.target_slots[self.target_cursor:index()]]
        local used = Characters.use_menu_item(self.item_in_use, target)
        if used then
            self:populate_characters()
            self:populate_items()
        end
        -- The character says something about the limit manuals.
        local message = Characters.get_limit_manual_message(self.item_in_use, target, used)
        if used then
            -- Only the manuals have a message.
            UiContainer.play_sound(message ~= nil and UiContainer.Sound.LIMIT_LEARNED or UiContainer.Sound.ITEM)
        end
        if message ~= nil then
            widget("Message.Text"):set_text(message)
            self:enter("message")
        elseif used then
            self:leave_empty_targets()
        end
        if not used then return false end
    end,

    --- Goes back to the list if there are no more of the item in use.
    leave_empty_targets = function(self)
        if Inventory.get_item_quantity(self.item_in_use) == 0 then self:enter("items") end
    end,

    --- Closes the message of a character.
    close_message = function(self)
        if Inventory.get_item_quantity(self.item_in_use) == 0 then self:enter("items")
        else self:enter("target")
        end
    end,

    -----------------------------------------------------------------------------------------------
    -- Key items
    -----------------------------------------------------------------------------------------------

    --- ID of the key item under the cursor.
    key_index = function(self)
        return (self.key_cursor:index() - 1) * KEY_COLUMNS + self.key_column - 1
    end,

    --- Puts the cursor of the key items on its position and shows the description.
    on_key_move = function(self)
        -- The last row is not complete.
        if self:key_index() >= KEY_ITEMS then self.key_column = 1 end
        self:set_cursor("keys", "Position" .. self.key_cursor.position .. "-" .. self.key_column)
        local id = self:key_index()
        self:set_description(Inventory.has_key_item(id) == true and Game.Key_Items[id].description or "")
    end,

    --- Moves the cursor of the key items left or right, going on to the previous or next row at the
    -- ends.
    --
    -- @param delta -1 for left, 1 for right.
    move_key_column = function(self, delta)
        local id = self:key_index() + delta
        if id < 0 or id >= KEY_ITEMS then
            UiContainer.play_sound("Error")
            return
        end
        local column = id % KEY_COLUMNS + 1
        local row = math.floor(id / KEY_COLUMNS) + 1
        local cursor = self.key_cursor
        self.key_column = column
        UiContainer.play_sound("Cursor")
        if row ~= cursor:index() then
            local sound = cursor.sound
            cursor.sound = false
            cursor:move(row - cursor:index())
            cursor.sound = sound
        else
            self:on_key_move()
        end
    end,

    --- Fills the key items window and moves its scroll bar.
    populate_key_items = function(self)
        local first = self.key_cursor.first
        for row = 1, LIST_ROWS do
            for column = 1, KEY_COLUMNS do
                local id = (first + row - 2) * KEY_COLUMNS + column - 1
                local owned = id < KEY_ITEMS and Inventory.has_key_item(id) == true
                widget("KeyItems.KeyItem" .. row .. "-" .. column):set_text(
                    owned and Game.Key_Items[id].name or "")
            end
        end
        set_scroll("KeyItems.Scroll", first, self.key_cursor.count)
    end,
}
