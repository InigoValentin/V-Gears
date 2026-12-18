if UiContainer == nil then UiContainer = {} end

--- Entries of the main menu, by cursor position.
local ENTRY = {
    ITEM = 1, MAGIC = 2, MATERIA = 3, EQUIP = 4, STATUS = 5, ORDER = 6, LIMIT = 7,
    CONFIG = 8, PHS = 9, SAVE = 10, QUIT = 11,
}

--- Width in pixels of the inside of the level and limit bars.
local BAR_WIDTH = 62

--- Returned by a character action to keep the character selection open.
local STAY = "stay"

local CHARACTERS_CURSOR = "MainMenu.Container.Characters.Cursor"
local CHARACTERS_HELD = "MainMenu.Container.Characters.Held"

--- Text widget and text of each entry, by cursor position.
local ENTRY_TEXTS = {
    {"ItemText", "MainMenuItem"}, {"MagicText", "MainMenuMagic"},
    {"MateriaText", "MainMenuMateria"}, {"EquipText", "MainMenuEquip"},
    {"StatusText", "MainMenuStatus"}, {"OrderText", "MainMenuOrder"},
    {"LimitText", "MainMenuLimit"}, {"ConfigText", "MainMenuConfig"},
    {"PHSText", "MainMenuPHS"}, {"SaveText", "MainMenuSave"}, {"Quit", "MainMenuQuit"},
}

--- Can an entry be opened? It has to be shown and not locked (see MenuAccess, that counts the
-- entries from 0).
local function can_open(position)
    return MenuAccess.is_visible(position - 1) and not MenuAccess.is_locked(position - 1)
end

--- The main menu.
UiContainer.MainMenu = UiContainer.Menu.new{

    id = "main",

    --- Cursor over the menu entries (1-11).
    cursor = UiContainer.Cursor.new{
        widget = "MainMenu.Container.Menu.Cursor",
        total = 11,
    },

    --- Cursor over the party slots (1-3). It skips the empty ones when choosing a character (see
    -- move_character_cursor).
    character_cursor = UiContainer.Cursor.new{
        widget = CHARACTERS_CURSOR,
        total = 3,
    },

    --- When selecting a character, the menu entry that will be opened.
    --
    -- If 0, not selecting character.
    select_character_for_menu = 0,

    --- Entries that don't need a character. Return false to signal they can't be opened.
    entry_actions = {
        [ENTRY.ITEM] = function(self)
            script:request_end_sync(Script.UI, "ItemMenu", "show", 0)
        end,
        [ENTRY.CONFIG] = function(self)
            script:request_end_sync(Script.UI, "ConfigMenu", "show", 0)
        end,
        [ENTRY.PHS] = function(self)
            script:request_end_sync(Script.UI, "PhsMenu", "show", 0)
        end,
        [ENTRY.SAVE] = function(self)
            UiContainer.SaveMenu.operation = "save"
            script:request_end_sync(Script.UI, "SaveMenu", "show", 0)
        end,
        [ENTRY.QUIT] = function(self)
            script:request_end_sync(Script.UI, "QuitMenu", "show", 0)
        end,
    },

    --- Entries that need a character. Receive the party slot (1-3).
    --
    -- Return false if the entry can't be opened (error sound), or STAY to keep the character
    -- selection open instead of handing the control to another menu.
    character_actions = {
        [ENTRY.MAGIC] = function(self, slot)
            UiContainer.current_character_id = Party[slot]
            script:request_end_sync(Script.UI, "MagicMenu", "show", 0)
        end,
        [ENTRY.MATERIA] = function(self, slot)
            UiContainer.current_character_id = Party[slot]
            script:request_end_sync(Script.UI, "MateriaMenu", "show", 0)
        end,
        [ENTRY.EQUIP] = function(self, slot)
            UiContainer.current_character_id = Party[slot]
            script:request_end_sync(Script.UI, "EquipMenu", "show", 0)
        end,
        [ENTRY.STATUS] = function(self, slot)
            UiContainer.current_character_id = Party[slot]
            script:request_end_sync(Script.UI, "StatusMenu", "show", 0)
        end,
        --- Picks the character to change its row or swap it with another party slot.
        -- A blinking cursor stays on it while the cursor moves (see the order_swap state).
        [ENTRY.ORDER] = function(self, slot)
            self.order_held = slot
            self:set_order_held(slot)
            self:set_state("order_swap")
            return STAY
        end,
        [ENTRY.LIMIT] = function(self, slot)
            UiContainer.current_character_id = Party[slot]
            script:request_end_sync(Script.UI, "LimitMenu", "show", 0)
        end,
    },

    --- Party slot of the character picked with Order.
    order_held = 0,

    states = {
        --- Choosing an entry of the menu.
        [""] = {
            cursor = function(self) return self.cursor end,
            axis = "vertical",
            cancel = function(self)
                script:request_end_sync(Script.UI, "MainMenu", "hide", 0)
            end,
            confirm = function(self, cursor)
                local position = cursor:index()
                if not can_open(position) then return false end
                local action = self.entry_actions[position]
                if action ~= nil then
                    return action(self)
                end
                -- Any other entry needs a character.
                self.select_character_for_menu = position
                self:enter_character_selection()
                ui_manager:get_widget(CHARACTERS_CURSOR):set_visible(true)
            end,
        },

        --- Choosing the character to open the entry for.
        main_character = {
            buttons = {
                [Config.CONTROLS.UP] = function(self) self:move_character_cursor(-1) end,
                [Config.CONTROLS.DOWN] = function(self) self:move_character_cursor(1) end,
            },
            cancel = function(self)
                self:set_state("")
                ui_manager:get_widget(CHARACTERS_CURSOR):set_visible(false)
            end,
            confirm = function(self)
                local slot = self.character_cursor:index()
                local action = self.character_actions[self.select_character_for_menu]
                if action == nil or not self:has_character(slot) then
                    return false
                end
                local result = action(self, slot)
                if result == false or result == STAY then
                    return result
                end
                -- The chosen menu takes over. When it closes, the main menu is back at the entry
                -- list, so the character cursor must not stay behind.
                self.select_character_for_menu = 0
                self:set_state("")
                ui_manager:get_widget(CHARACTERS_CURSOR):set_visible(false)
            end,
        },

        --- Order: a character is picked (blinking cursor) and the cursor moves over the three
        -- party slots, empty ones included. Confirm on the picked character toggles its row;
        -- confirm on another slot swaps the two.
        order_swap = {
            cursor = function(self) return self.character_cursor end,
            axis = "vertical",
            confirm_sound = false,
            cancel = function(self)
                self:set_order_held(nil)
                self:enter_character_selection()
            end,
            confirm = function(self, cursor)
                local held, slot = self.order_held, cursor:index()
                if slot == held then
                    local character = Characters[Party[held]]
                    character.back_row = not character.back_row
                    self:update_portrait(held)
                    UiContainer.play_sound("Cursor")
                else
                    -- The first slot can't be left empty.
                    if Party[slot] == nil and held == 1 then return false end
                    Party[held], Party[slot] = Party[slot], Party[held]
                    self:populate_character(held)
                    self:populate_character(slot)
                    UiContainer.play_sound("Cursor")
                end
                self:set_order_held(nil)
                self:enter_character_selection()
            end,
        },
    },

    --- Is there a character in a party slot?
    has_character = function(self, slot)
        return Party[slot] ~= nil and Characters[Party[slot]] ~= nil
    end,

    --- Goes to choose a character. If the cursor was left on an empty slot, it moves to the next
    -- one with a character.
    enter_character_selection = function(self)
        self:set_state("main_character")
        local cursor = self.character_cursor
        for offset = 0, cursor.total - 1 do
            local slot = (cursor:index() - 1 + offset) % cursor.total + 1
            if self:has_character(slot) then
                cursor:set(slot)
                break
            end
        end
        ui_manager:get_widget(CHARACTERS_CURSOR):set_visible(true)
    end,

    --- Moves the cursor to the previous or next character, skipping the empty slots and wrapping
    -- around.
    --
    -- @param delta -1 for the previous one, 1 for the next one.
    move_character_cursor = function(self, delta)
        local cursor = self.character_cursor
        for step = 1, cursor.total - 1 do
            local slot = (cursor:index() - 1 + delta * step) % cursor.total + 1
            if self:has_character(slot) then
                UiContainer.play_sound("Cursor")
                cursor:set(slot)
                return
            end
        end
    end,

    --- Time shown, in minutes.
    shown_minutes = -1,

    --- Shows the play time, in hours and minutes.
    update_time = function(self)
        local minutes = math.floor(timer:get_play_time() / 60)
        -- It is called every frame while the menu is open: the texts are only set when they change.
        if minutes == self.shown_minutes then return end
        self.shown_minutes = minutes
        ui_manager:get_widget("MainMenu.Container.TimeGil.TimeHours"):set_text(
            UiContainer.pad_value(math.floor(minutes / 60), 3))
        ui_manager:get_widget("MainMenu.Container.TimeGil.TimeMinutes"):set_text(
            UiContainer.zero_pad_value(minutes % 60, 2))
    end,

    --- Hides the entries that are not available in the game yet, and shows the locked ones gray.
    populate_entries = function(self)
        for position, entry in ipairs(ENTRY_TEXTS) do
            local text = ui_manager:get_widget("MainMenu.Container.Menu." .. entry[1])
            text:set_visible(MenuAccess.is_visible(position - 1))
            -- The colour has to be set before the text, as it applies to it when it's set.
            local shade = can_open(position) and 1 or 0.4
            text:set_colour(shade, shade, shade)
            text:set_text("<include name=\"" .. entry[2] .. "\"/>")
        end
    end,

    --- Shows (or hides, with nil) the blinking cursor that marks the character picked with Order.
    set_order_held = function(self, slot)
        local held = ui_manager:get_widget(CHARACTERS_HELD)
        held:set_visible(slot ~= nil)
        if slot ~= nil then
            local animation = "Blink" .. tostring(slot)
            held:set_default_animation(animation)
            held:play_animation(animation)
        else
            held:set_alpha(1.0)
        end
    end,

    --- Handles the menu button while the main menu is closed.
    on_inactive_button = function(self, button, event)
        if ui_manager:get_widget("MainMenu"):is_visible() == false
            and MenuSettings.available == true
            and button == Config.ACTIONS.MENU and event == "Press"
        then
            if WorldEvents and WorldEvents.menu_button() then return end
            UiContainer.play_sound("Back")
            script:request_end_sync(Script.UI, "MainMenu", "show", 0)
        end
    end,

    --- Moves the portrait of a party slot according to the row: back row is 20 px to the right.
    update_portrait = function(self, slot)
        local character = Characters[Party[slot]]
        local portrait = ui_manager:get_widget("MainMenu.Container.Characters.Character" .. tostring(slot) .. ".Portrait")
        portrait:set_default_animation(character.back_row and "RowBack" or "RowFront")
    end,

    --- Shows the data of one party slot.
    populate_character = function(self, slot)
        local path = "MainMenu.Container.Characters.Character" .. tostring(slot)
        local character = Party[slot] ~= nil and Characters[Party[slot]] or nil
        UiContainer.populate_character_data(path, character)
        if character == nil then return end
        ui_manager:get_widget(path .. ".Portrait"):set_image("characters/" .. tostring(Party[slot]) .. ".png")
        self:update_portrait(slot)
        ui_manager:get_widget(path .. ".LimitLevel"):set_text(tostring(character.limit.current))
        UiContainer.set_limit_bar(path .. ".LimitLinePart", character, BAR_WIDTH)
        UiContainer.set_bar(path .. ".NextLevelLinePart", UiContainer.exp_progress(character), BAR_WIDTH)
    end,

    --- Refreshes the data a submenu may have changed (level, HP/MP, limit, row, gil...).
    --
    -- Runs when a submenu closes and gives the control back to the main menu.
    on_resume = function(self)
        self:populate_entries()
        for slot = 1, 3 do
            self:populate_character(slot)
        end
        ui_manager:get_widget("MainMenu.Container.TimeGil.Gil"):set_text(UiContainer.format_money(Inventory.money))
    end,

    --- Opens the main menu.
    --
    -- Populates and updates displayed data before opening. It also pauses the game.
    show = function(self)
        self:activate()
        entity_manager:set_paused(true)
        MenuSettings.pause_available = false
        ui_manager:get_widget("MainMenu"):set_visible(true)

        for slot = 1, 3 do
            self:populate_character(slot)
        end

        -- TODO: Set portraits of the correct char

        self:populate_entries()
        self.shown_minutes = -1
        self:update_time()
        ui_manager:get_widget("MainMenu.Container.Location.Text"):set_text(
            world_map_module:is_active() and WorldSave.get_location_name() or System["MapChanger"].location_name
        )
        ui_manager:get_widget("MainMenu.Container.TimeGil.Gil"):set_text(UiContainer.format_money(Inventory.money))

        local location = ui_manager:get_widget("MainMenu.Container.Location")
        ui_manager:get_widget("MainMenu.Container.Characters"):play_animation_stop("Appear")
        ui_manager:get_widget("MainMenu.Container.Menu"):play_animation_stop("Appear")
        ui_manager:get_widget("MainMenu.Container.TimeGil"):play_animation_stop("Appear")
        location:play_animation_stop("Appear")
        -- The cursor starts at the first entry, or where it was left if the cursor memory is on.
        if not UiContainer.cursor_memory() then self.cursor:set(1) end
        self.cursor:refresh()
        location:animation_sync()
        return 0
    end,

    --- Plays the tutorial that the field script left in Tutorial.pending.
    play_tutorial = function(self)
        local steps = Tutorial.pending
        Tutorial.pending = nil
        if steps ~= nil then Tutorial.run(steps) end
        return 0
    end,

    --- Hides the main menu and goes back to the game.
    --
    -- It also unpauses the game.
    hide = function(self)
        self:deactivate("")
        local location = ui_manager:get_widget("MainMenu.Container.Location")

        ui_manager:get_widget("MainMenu.Container.Characters"):play_animation_stop("Disappear")
        ui_manager:get_widget("MainMenu.Container.Menu"):play_animation_stop("Disappear")
        ui_manager:get_widget("MainMenu.Container.TimeGil"):play_animation_stop("Disappear")
        location:play_animation_stop("Disappear")
        location:animation_sync()

        ui_manager:get_widget("MainMenu"):set_visible(false)

        MenuSettings.pause_available = true
        entity_manager:set_paused(false)

        return 0
    end,
}
