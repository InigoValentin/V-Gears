if UiContainer == nil then UiContainer = {} end

--- The materia exchange menu (Materia > Order > Exchange).
--
-- The left window lists every character enabled in the PHS, with the slots of their weapon and
-- armor. The right window is the materia of the inventory. The cursor goes through all the slots
-- and all the positions of the inventory. Left of the slots it selects the whole weapon or armor
-- (on its icon), and further left the whole character (on the portrait).
--
-- Confirm on a position with a materia picks it up: its cursor stays blinking while the real one
-- moves. Confirm on another position swaps the two (the destination can be empty). Whole weapons,
-- armors and characters are picked and swapped the same way, each with another of its kind. Confirm
-- on the picked position, or cancel, drops it. Cancel with nothing picked closes the menu.
--
-- The menu button unequips the materia of the cursor: one, or all the ones of a weapon, armor or
-- character.
--
-- A position is a table: {kind = "equip", char = index in `chars`, part = "weapon" or "armor",
-- slot = 0-7}, {kind = "row", char, part}, {kind = "char", char} or {kind = "inv",
-- index = slot of Materia}.
UiContainer.ExchangeMenu = UiContainer.Menu.new{

    id = "exchange",

    --- Menu that opened this one.
    parent = "materia",

    --- Character blocks shown at once in the left window.
    BLOCKS = 4,

    --- Rows shown at once in the inventory window.
    INV_ROWS = 14,

    --- Position and size of the elements of the left window.
    BLOCK_Y = 0,
    BLOCK_HEIGHT = 58,
    ROW_Y = {weapon = 22, armor = 39},
    SLOT_X = 70,
    SLOT_PITCH = 16,
    --- Position of the icons of the weapon and armor, and of the cursor on a portrait.
    ICON_X = 40,
    PORTRAIT_CURSOR_X = -4,
    PORTRAIT_CURSOR_Y = 18,

    --- Position of the rows of the inventory window.
    INV_Y = 6,
    INV_PITCH = 16,

    --- IDs of the characters in the list (enabled in the PHS).
    chars = {},

    --- First character shown in the left window.
    first = 1,

    --- First inventory slot shown in the right window.
    inv_first = 1,

    --- Position of the cursor.
    pos = nil,

    --- Position of the picked materia, or nil.
    held = nil,

    --- Last position of the left window and of the inventory the cursor was on, to come back to.
    last_equip = nil,
    last_inv = 1,

    states = {
        [""] = {
            confirm_sound = false,
            cancel_sound = false,
            confirm = function(self) return self:confirm() end,
            cancel = function(self) return self:cancel() end,
            buttons = {},
        },
    },

    -----------------------------------------------------------------------------------------------
    -- Opening and closing
    -----------------------------------------------------------------------------------------------

    --- Opens the menu.
    show = function(self)
        self.chars = {}
        for char_id = 0, 8 do
            local character = Characters[char_id]
            -- The equipment and materia of the guests of the flashbacks can't be changed.
            if type(character) == "table" and character.enabled == true and not Characters.is_guest(char_id) then
                self.chars[#self.chars + 1] = char_id
            end
        end
        self.first = 1
        self.inv_first = 1
        self.held = nil
        self.last_inv = 1
        self.last_equip = nil
        local rows = self:rows()
        if #rows > 0 then
            self.pos = {kind = "equip", char = rows[1].char, part = rows[1].part, slot = 0}
        else
            self.pos = {kind = "inv", index = 1}
        end
        self:activate()
        ui_manager:get_widget("MateriaMenu"):set_visible(false)
        ui_manager:get_widget("ExchangeMenu"):set_visible(true)
        self:refresh()
        return 0
    end,

    --- Closes the menu and goes back to the materia menu.
    hide = function(self)
        ui_manager:get_widget("ExchangeMenu"):set_visible(false)
        ui_manager:get_widget("MateriaMenu"):set_visible(true)
        UiContainer.current_menu = "materia"
        UiContainer.current_submenu = "order"
        -- The materia menu shows the equipment, so it has to know what changed.
        UiContainer.MateriaMenu:on_exchange_closed()
        return 0
    end,

    -----------------------------------------------------------------------------------------------
    -- Positions
    -----------------------------------------------------------------------------------------------

    --- Number of materia slots of the weapon or armor of a character of the list.
    slot_count = function(self, char, part)
        local equipment = Characters[self.chars[char]][part]
        return #(Game.Items[equipment.id].slots)
    end,

    --- Rows of the left window that have slots, in order.
    --
    -- @return List of {char = index in `chars`, part = "weapon" or "armor", slots = count}.
    rows = function(self)
        local rows = {}
        for char = 1, #self.chars do
            for _, part in ipairs({"weapon", "armor"}) do
                local count = self:slot_count(char, part)
                if count > 0 then rows[#rows + 1] = {char = char, part = part, slots = count} end
            end
        end
        return rows
    end,

    --- Gets the materia in a position (nil if empty, or if the position is not of one materia).
    get = function(self, pos)
        if pos.kind == "inv" then return Materia[pos.index] end
        if pos.kind ~= "equip" then return nil end
        return Characters[self.chars[pos.char]][pos.part].materia[pos.slot]
    end,

    --- Puts a materia (or nil) in a position.
    set = function(self, pos, materia)
        if pos.kind == "inv" then
            Materia[pos.index] = materia
        else
            Characters[self.chars[pos.char]][pos.part].materia[pos.slot] = materia
        end
    end,

    --- Are two positions the same?
    same = function(self, a, b)
        if a == nil or b == nil or a.kind ~= b.kind then return false end
        if a.kind == "inv" then return a.index == b.index end
        return a.char == b.char and a.part == b.part and a.slot == b.slot
    end,

    --- Moves the cursor up or down.
    --
    -- In the left window it goes through the rows that have slots (wrapping around), keeping the
    -- column or going to the last slot of a shorter row, or through the characters when a whole one
    -- is selected. In the inventory it goes through all the slots, without wrapping.
    move_vertical = function(self, delta)
        local pos = self.pos
        if pos.kind == "inv" then
            local index = pos.index + delta
            if index < 1 or index > MAX_MATERIA_SLOTS then
                UiContainer.play_sound("Error")
                return
            end
            pos.index = index
        elseif pos.kind == "char" then
            pos.char = (pos.char - 1 + delta) % #self.chars + 1
            pos.from = nil
        else
            local rows = self:rows()
            local current = 1
            for i, row in ipairs(rows) do
                if row.char == pos.char and row.part == pos.part then current = i end
            end
            local target = rows[(current - 1 + delta) % #rows + 1]
            pos.char, pos.part = target.char, target.part
            if pos.kind == "equip" then pos.slot = math.min(pos.slot, target.slots - 1) end
        end
        UiContainer.play_sound("Cursor")
        self:refresh()
    end,

    --- Moves the cursor left or right.
    --
    -- Left from the first slot selects the whole weapon or armor, and then the whole character.
    -- Right goes back, and from the last slot of a row goes to the inventory. Left from the
    -- inventory goes back to the position it came from.
    move_horizontal = function(self, delta)
        local pos = self.pos
        if pos.kind == "inv" then
            if delta > 0 then
                UiContainer.play_sound("Error")
                return
            end
            local rows = self:rows()
            local back = self.last_equip
            if back == nil then
                if #rows > 0 then
                    back = {kind = "equip", char = rows[1].char, part = rows[1].part, slot = 0}
                elseif #self.chars > 0 then
                    back = {kind = "char", char = 1}
                else
                    UiContainer.play_sound("Error")
                    return
                end
            end
            self.last_inv = pos.index
            self.pos = self:copy(back)
        elseif pos.kind == "char" then
            if delta < 0 then
                UiContainer.play_sound("Error")
                return
            end
            -- The row it came from, or the first one of the character that has slots.
            local target = nil
            for _, row in ipairs(self:rows()) do
                if row.char == pos.char and (target == nil or row.part == pos.from) then target = row end
            end
            if target == nil then
                self.last_equip = self:copy(pos)
                self.pos = {kind = "inv", index = self.last_inv}
            else
                self.pos = {kind = "row", char = pos.char, part = target.part}
            end
        elseif pos.kind == "row" then
            if delta < 0 then
                self.pos = {kind = "char", char = pos.char, from = pos.part}
            else
                self.pos = {kind = "equip", char = pos.char, part = pos.part, slot = 0}
            end
        else
            local slot = pos.slot + delta
            if slot < 0 then
                self.pos = {kind = "row", char = pos.char, part = pos.part}
            elseif slot >= self:slot_count(pos.char, pos.part) then
                self.last_equip = self:copy(pos)
                self.pos = {kind = "inv", index = self.last_inv}
            else
                pos.slot = slot
            end
        end
        UiContainer.play_sound("Cursor")
        self:refresh()
    end,

    --- Copy of a position.
    copy = function(self, pos)
        local result = {}
        for key, value in pairs(pos) do result[key] = value end
        return result
    end,

    --- Moves the cursor in the inventory by a page.
    move_page = function(self, delta)
        if self.pos.kind ~= "inv" then return end
        local index = math.max(1, math.min(MAX_MATERIA_SLOTS, self.pos.index + delta * self.INV_ROWS))
        if index == self.pos.index then
            UiContainer.play_sound("Error")
            return
        end
        UiContainer.play_sound("Cursor")
        self.pos.index = index
        self:refresh()
    end,

    -----------------------------------------------------------------------------------------------
    -- Actions
    -----------------------------------------------------------------------------------------------

    --- The weapons and armors that a position of a whole row or character stands for.
    --
    -- @return List of {char = index in `chars`, part = "weapon" or "armor"}.
    group = function(self, pos)
        if pos.kind == "row" then return {{char = pos.char, part = pos.part}} end
        return {{char = pos.char, part = "weapon"}, {char = pos.char, part = "armor"}}
    end,

    --- The first free positions of the inventory.
    --
    -- @param count Positions needed.
    -- @return List of positions, or nil if there are not that many free.
    free_slots = function(self, count)
        local free = {}
        for index = 1, MAX_MATERIA_SLOTS do
            if #free == count then break end
            if Materia[index] == nil then free[#free + 1] = index end
        end
        if #free < count then return nil end
        return free
    end,

    --- Swaps the materia of two rows or two characters (weapon with weapon, armor with armor).
    --
    -- Each materia keeps its slot. The ones that don't have it in the other weapon or armor go to
    -- the inventory.
    --
    -- @return False, with nothing changed, if the inventory has no room for them.
    swap_groups = function(self, from, to)
        local a, b = self:group(from), self:group(to)
        local writes, overflow = {}, {}
        for i = 1, #a do
            for _, pair in ipairs({{a[i], b[i]}, {b[i], a[i]}}) do
                local source = Characters[self.chars[pair[1].char]][pair[1].part].materia
                local target = pair[2]
                local count = self:slot_count(target.char, target.part)
                local result = {}
                for slot = 0, 7 do
                    if source[slot] ~= nil then
                        if slot < count then
                            result[slot] = source[slot]
                        else
                            overflow[#overflow + 1] = source[slot]
                        end
                    end
                end
                writes[#writes + 1] = {
                    materia = Characters[self.chars[target.char]][target.part].materia, result = result
                }
            end
        end
        local free = self:free_slots(#overflow)
        if free == nil then return false end
        for _, write in ipairs(writes) do
            for slot = 0, 7 do write.materia[slot] = write.result[slot] end
        end
        for i, materia in ipairs(overflow) do Materia[free[i]] = materia end
        return true
    end,

    --- Recalculates the stats of the characters of some positions: the materia change them, and the
    -- current HP and MP can't be over the new maximums.
    recalculate = function(self, positions)
        local done = {}
        for _, pos in ipairs(positions) do
            if pos.kind ~= "inv" and not done[pos.char] then
                done[pos.char] = true
                Characters.recalculate_stats(self.chars[pos.char])
            end
        end
    end,

    --- Confirm: picks up what the cursor is on, or swaps it with what was picked.
    confirm = function(self)
        local pos = self.pos
        if self.held == nil then
            if (pos.kind == "equip" or pos.kind == "inv") and self:get(pos) == nil then return false end
            UiContainer.play_sound("Cursor")
            self.held = self:copy(pos)
            self:refresh()
            return
        end
        if self:same(self.held, pos) then
            UiContainer.play_sound("Back")
            self.held = nil
            self:refresh()
            return
        end
        local from = self.held
        -- A materia swaps with a position, a whole row with a row and a character with a character.
        local single = {equip = true, inv = true}
        if single[from.kind] and single[pos.kind] then
            local moved, replaced = self:get(from), self:get(pos)
            self:set(from, replaced)
            self:set(pos, moved)
        elseif from.kind ~= pos.kind or not self:swap_groups(from, pos) then
            UiContainer.play_sound("Error")
            return
        end
        self.held = nil
        self:recalculate({from, pos})
        UiContainer.play_sound(UiContainer.Sound.EQUIP)
        self:refresh()
    end,

    --- Menu button: moves the materia of the cursor, or all the ones of its row or character, to
    -- the inventory.
    --
    -- Plays an Error sound if there is none, if the inventory has no room, or with something picked.
    unequip = function(self)
        local pos = self.pos
        local slots = {}
        if self.held == nil and pos.kind ~= "inv" then
            if pos.kind == "equip" then
                if self:get(pos) ~= nil then
                    slots[1] = {Characters[self.chars[pos.char]][pos.part].materia, pos.slot}
                end
            else
                for _, row in ipairs(self:group(pos)) do
                    local materia = Characters[self.chars[row.char]][row.part].materia
                    for slot = 0, 7 do
                        if materia[slot] ~= nil then slots[#slots + 1] = {materia, slot} end
                    end
                end
            end
        end
        local free = #slots > 0 and self:free_slots(#slots) or nil
        if free == nil then
            UiContainer.play_sound("Error")
            return
        end
        for i, place in ipairs(slots) do
            Materia[free[i]], place[1][place[2]] = place[1][place[2]], nil
        end
        self:recalculate({pos})
        UiContainer.play_sound(UiContainer.Sound.EQUIP)
        self:refresh()
    end,

    --- Cancel: drops the picked materia, or closes the menu.
    cancel = function(self)
        if self.held ~= nil then
            self.held = nil
            self:refresh()
            UiContainer.play_sound("Back")
            return
        end
        UiContainer.play_sound("Back")
        script:request_end_sync(Script.UI, "ExchangeMenu", "hide", 0)
    end,

    -----------------------------------------------------------------------------------------------
    -- Widgets
    -----------------------------------------------------------------------------------------------

    --- Scrolls the windows so that the cursor is in them, and redraws everything.
    refresh = function(self)
        local pos = self.pos
        if pos.kind ~= "inv" then
            if pos.char < self.first then
                self.first = pos.char
            elseif pos.char > self.first + self.BLOCKS - 1 then
                self.first = pos.char - self.BLOCKS + 1
            end
        else
            if pos.index < self.inv_first then
                self.inv_first = pos.index
            elseif pos.index > self.inv_first + self.INV_ROWS - 1 then
                self.inv_first = pos.index - self.INV_ROWS + 1
            end
        end
        self:populate_equip()
        self:populate_inventory()
        self:place_cursors()
        local materia = self:get(pos)
        self:populate_info(materia)
        ui_manager:get_widget("ExchangeMenu.Container.Help.Help"):set_text(
            materia ~= nil and Game.Materia[materia.id].description or "")
    end,

    --- Fills the top bar with the icon, name and stars of a materia (nothing if it is nil).
    populate_info = function(self, materia)
        local bar = "ExchangeMenu.Container.Info."
        ui_manager:get_widget(bar .. "Icon"):set_visible(materia ~= nil)
        ui_manager:get_widget(bar .. "Name"):set_visible(materia ~= nil)
        local data = materia ~= nil and Game.Materia[materia.id] or nil
        local levels = data ~= nil and data.levels_ap or {}
        local level = 0
        for _, level_ap in ipairs(levels) do
            if level_ap > (materia.ap or 0) then break end
            level = level + 1
        end
        if data ~= nil then
            ui_manager:get_widget(bar .. "Icon"):set_image("icons/materia_" .. tostring(data.type) .. ".png")
            ui_manager:get_widget(bar .. "Name"):set_text(data.name)
        end
        for star = 1, 5 do
            local widget = ui_manager:get_widget(bar .. "Stars.Star" .. star)
            if data == nil or star > #levels then
                widget:set_visible(false)
            else
                widget:set_image((star <= level and "icons/materia_star_" or "icons/materia_star_empty_")
                    .. tostring(data.type) .. ".png")
                widget:set_visible(true)
            end
        end
    end,

    --- Fills the blocks of the left window.
    populate_equip = function(self)
        local window = "ExchangeMenu.Container.Characters."
        for b = 1, self.BLOCKS do
            local block = window .. "Block" .. b
            local char_id = self.chars[self.first + b - 1]
            ui_manager:get_widget(block):set_visible(char_id ~= nil)
            if char_id ~= nil then
                local character = Characters[char_id]
                ui_manager:get_widget(block .. ".Portrait"):set_image("characters/" .. tostring(char_id) .. ".png")
                ui_manager:get_widget(block .. ".Name"):set_text(character.name)
                ui_manager:get_widget(block .. ".WIcon"):set_image(UiContainer.weapon_icon(char_id))
                self:populate_slots(block, "W", character.weapon)
                self:populate_slots(block, "A", character.armor)
            end
        end
        -- Scroll bar.
        local scroll = ui_manager:get_widget(window .. "Scroll")
        local hidden = math.max(0, #self.chars - self.BLOCKS)
        local fraction = hidden > 0 and (self.first - 1) / hidden or 0
        scroll:set_y(fraction * 100, 3 - fraction * 24)
        scroll:set_visible(hidden > 0)
        ui_manager:get_widget(window .. "ScrollBg"):set_visible(hidden > 0)
    end,

    --- Fills the slots of the weapon or armor of a block.
    --
    -- @param block Path of the block.
    -- @param prefix "W" or "A".
    -- @param equipment Weapon or armor of the character (an entry of Characters).
    populate_slots = function(self, block, prefix, equipment)
        local slots = Game.Items[equipment.id].slots
        for s = 1, 8 do
            local slot = ui_manager:get_widget(block .. "." .. prefix .. "Slot" .. s)
            local mat = ui_manager:get_widget(block .. "." .. prefix .. "Mat" .. s)
            slot:set_visible(#slots >= s)
            local materia = equipment.materia[s - 1]
            if #slots >= s and materia ~= nil then
                mat:set_image("icons/materia_" .. tostring(Game.Materia[materia.id].type) .. ".png")
                mat:set_visible(true)
            else
                mat:set_visible(false)
            end
            -- A link joins an odd slot with the next one.
            if s % 2 ~= 0 then
                ui_manager:get_widget(block .. "." .. prefix .. "Link" .. (math.floor(s / 2) + 1)):set_visible(
                    #slots > s and slots[s] == 1)
            end
        end
    end,

    --- Fills the rows of the inventory window.
    populate_inventory = function(self)
        local window = "ExchangeMenu.Container.Inventory."
        for r = 1, self.INV_ROWS do
            local materia = Materia[self.inv_first + r - 1]
            local icon = ui_manager:get_widget(window .. "Icon" .. r)
            local name = ui_manager:get_widget(window .. "Name" .. r)
            if materia ~= nil then
                local data = Game.Materia[materia.id]
                icon:set_image("icons/materia_" .. tostring(data.type) .. ".png")
                icon:set_visible(true)
                name:set_text(data.name)
                name:set_visible(true)
            else
                icon:set_visible(false)
                name:set_visible(false)
            end
        end
        local scroll = ui_manager:get_widget(window .. "Scroll")
        local fraction = (self.inv_first - 1) / (MAX_MATERIA_SLOTS - self.INV_ROWS)
        scroll:set_y(fraction * 100, 3 - fraction * 24)
    end,

    --- Coordinates of a position inside its window, and the window.
    --
    -- @return Window ("Characters" or "Inventory"), x, y, or nil if the position is not visible.
    cursor_place = function(self, pos)
        if pos.kind == "inv" then
            local row = pos.index - self.inv_first
            if row < 0 or row >= self.INV_ROWS then return nil end
            return "Inventory", -8, self.INV_Y + self.INV_PITCH * row - 1
        end
        local block = pos.char - self.first
        if block < 0 or block >= self.BLOCKS then return nil end
        local top = self.BLOCK_Y + self.BLOCK_HEIGHT * block
        if pos.kind == "char" then return "Characters", self.PORTRAIT_CURSOR_X, top + self.PORTRAIT_CURSOR_Y end
        local x = pos.kind == "row" and self.ICON_X or self.SLOT_X + self.SLOT_PITCH * pos.slot
        return "Characters", x - 22, top + self.ROW_Y[pos.part] - 1
    end,

    --- Places the cursor and the blinking cursor of the picked materia.
    place_cursors = function(self)
        local base = "ExchangeMenu.Container."
        for _, window in ipairs({"Characters", "Inventory"}) do
            ui_manager:get_widget(base .. window .. ".Cursor"):set_visible(false)
            ui_manager:get_widget(base .. window .. ".Held"):set_visible(false)
        end
        local function place(pos, name)
            if pos == nil then return end
            local window, x, y = self:cursor_place(pos)
            if window == nil then return end
            local cursor = ui_manager:get_widget(base .. window .. "." .. name)
            cursor:set_x(0, x)
            cursor:set_y(0, y)
            cursor:set_visible(true)
            if name == "Held" then cursor:set_default_animation("Blink") end
        end
        place(self.pos, "Cursor")
        place(self.held, "Held")
    end,
}

--- Directional buttons and pages.
local function direction(handler)
    return function(self, event)
        if event == "Press" or event == "Repeat" then handler(self) end
    end
end

local buttons = UiContainer.ExchangeMenu.states[""].buttons
buttons[Config.CONTROLS.UP] = direction(function(self) self:move_vertical(-1) end)
buttons[Config.CONTROLS.DOWN] = direction(function(self) self:move_vertical(1) end)
buttons[Config.CONTROLS.LEFT] = direction(function(self) self:move_horizontal(-1) end)
buttons[Config.CONTROLS.RIGHT] = direction(function(self) self:move_horizontal(1) end)
buttons[Config.ACTIONS.L1] = direction(function(self) self:move_page(-1) end)
buttons[Config.ACTIONS.R1] = direction(function(self) self:move_page(1) end)
buttons[Config.ACTIONS.MENU] = function(self, event)
    if event == "Press" then self:unequip() end
end
