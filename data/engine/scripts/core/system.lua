MAX_INVENTORY_SLOTS = 320
MAX_KEY_SLOTS = 50
MAX_MATERIA_SLOTS = 200
-- Materia that can be stolen (see Party.steal_materia).
MAX_STOLEN_MATERIA = 48

--- System related parameters and utilities
System = {

    --- Indicates if the game is paused.
    paused = false,

    --- Indicates if the menu was available when paused.
    paused_menu_settings_available = false,

    --- Pauses the game.
    pause = function(self)
        if MenuSettings.pause_available == false then
            do return end
        end
        if self.paused == false then
            self.paused = true
            entity_manager:set_paused(true)
            self.paused_menu_settings_available = MenuSettings.available
            MenuSettings.available = false
            audio_manager:play_sound("Cursor")
            UiContainer.PauseMenu:show()
        end
    end,

    --- Unpauses the game.
    unpause = function(self)
        if self.paused == true then
            self.paused = false
            entity_manager:set_paused(false)
            MenuSettings.available = self.paused_menu_settings_available
            audio_manager:play_sound("Cursor")
            UiContainer.PauseMenu:hide()
        end
    end,

    --- Checks if the game is paused.
    --
    -- @return True if the game is paused, false if not.
    is_paused = function(self)
        return self.paused
    end
}

--- Stands for the model of the script entities that have none: the opcodes that move or hide a
-- model are run by them in the original game and do nothing. Any method called on it is ignored.
NullEntity = setmetatable({}, {__index = function() return function() end end})

--- The time played. The engine counts it (timer:get_play_time()), and it is saved with the game.
PlayTime = {
    --- Copies the play time to the variables of the field scripts that have it (bank 1, addresses
    -- 16 to 19: hours, minutes, seconds and frames), and refreshes the main menu.
    update = function()
        local time = timer:get_play_time()
        local seconds = math.floor(time)
        Banks[1][16] = math.min(255, math.floor(seconds / 3600))
        Banks[1][17] = math.floor(seconds / 60) % 60
        Banks[1][18] = seconds % 60
        Banks[1][19] = math.floor((time - seconds) * 30)
        if UiContainer ~= nil and UiContainer.current_menu == "main" then
            UiContainer.MainMenu:update_time()
        end
        -- The text of the PHS changes with time when a field opens it.
        if UiContainer ~= nil and UiContainer.current_menu == "phs" then
            UiContainer.PhsMenu:update_help()
        end
    end,
}

--- The countdown of the scenes, that follows the same clock as the play time, as in ff7.exe: it
-- also goes on in the menus and in the battles. It follows the game speed (F3, F4 and F5).
--
-- The scripts read it in bank 1, addresses 20 to 23: hours, minutes, seconds and frames.
Timer = {
    --- Seconds left, or counted if it is counting up.
    time = 0,

    --- Part of the current second that has already passed.
    elapsed = 1,

    --- Play time at the last update.
    last = 0,

    --- Advances the countdown with the time that has passed.
    update = function()
        PlayTime.update()
        local now = timer:get_play_time()
        local passed = math.max(0, now - Timer.last)
        Timer.last = now
        -- A bit of the field variables makes it count up, as a stopwatch.
        local up = get_bank_bit(1, 95, 1) == 1
        local previous = Timer.time
        Timer.elapsed = Timer.elapsed + passed
        while Timer.elapsed >= 1 and (up or Timer.time > 0) do
            Timer.elapsed = Timer.elapsed - 1
            Timer.time = Timer.time + (up and 1 or -1)
        end
        -- A countdown that has ended doesn't keep time for later.
        Timer.elapsed = math.min(1, Timer.elapsed)
        if Timer.time ~= previous then dialog:update_timer(Timer.time) end
        Timer.write_banks()
    end,

    --- Sets the countdown.
    --
    -- @param time Seconds.
    set = function(time)
        Timer.time = tonumber(time)
        Timer.elapsed = 0
        Timer.last = timer:get_play_time()
        dialog:update_timer(Timer.time)
        Timer.write_banks()
    end,

    --- Copies the countdown to the variables of the field scripts.
    write_banks = function()
        Banks[1][20]--[[timer_hours]] = math.min(255, math.floor(Timer.time / 3600))
        Banks[1][21]--[[timer_minutes]] = math.floor(Timer.time / 60) % 60
        Banks[1][22]--[[timer_seconds]] = Timer.time % 60
        -- The frames left of the current second, from 30 to 0. They also run out after the last one.
        Banks[1][23]--[[timer_frames]] = math.max(0, math.min(30, math.floor((1 - Timer.elapsed) * 31)))
    end,
}

--- Gives the young Cloud of the flashbacks, who has no name in the data of the game, the one of Cloud.
-- He uses the slot of Cait Sith until that one joins.
name_young_cloud = function()
    local young_cloud = Characters[6]
    if young_cloud ~= nil and young_cloud.char_id == 9 and (young_cloud.name or "") == "" then
        young_cloud.name = Characters[0].name
    end
end

--- Export character names to the text manager.
--
-- Used to compose dialog with character names. Must be called on start and when a character is
-- renamed.
export_character_names = function()
    name_young_cloud()
    for c = 0, 8 do
        if Characters[c] ~= nil then
            text_manager:set_character_name(c, Characters[c].name)
        end
    end
end

--- Gets a text kept in the saved variables of the game, in its encoding (ASCII minus 32, ended with
-- 255), such as the name of a chocobo. The dialogs call it.
--
-- @param offset Place of the first character in the saved variables: 256 for each bank.
-- @param length Most characters the text has.
get_stored_text = function(offset, length)
    local banks = { [0] = 1, 3, 11, 13, 15 }
    local text = ""
    for position = offset, offset + length - 1 do
        local bank = banks[math.floor(position / 256)]
        if bank == nil then break end
        local byte = Banks[bank][position % 256]
        if byte == 255 then break end
        -- Only the characters that are in ASCII.
        if byte < 95 then text = text .. string.char(byte + 32) end
    end
    return text
end

--- Export party members to the text manager.
--
-- Used to compose dialog with party character names. Must be called when the party formation is
-- changed in any way.
export_party_members = function()
    if Party[1] == nil then
        c1 = -1
    else
        c1 = Party[1]
    end
    if Party[2] == nil then
        c2 = -1
    else
        c2 = Party[2]
    end
    if Party[3] == nil then
        c3 = -1
    else
        c3 = Party[3]
    end
    text_manager:set_party(c1, c2, c3)
    -- The field scripts read the party from the variables 9 to 11 of the bank 3, a mirror of the
    -- members in the savemap that ff7.exe writes (255 is an empty place).
    Banks[3][9] = c1 < 0 and 255 or c1
    Banks[3][10] = c2 < 0 and 255 or c2
    Banks[3][11] = c3 < 0 and 255 or c3
end

--- Checks if a character is one of the guests of the flashbacks, young Cloud and Sephiroth, whose
-- equipment and materia can't be changed. Their slots hold Cait Sith and Vincent once those join.
--
-- @param id Character ID.
Characters.is_guest = function(id)
    local character = Characters[id]
    return character ~= nil and (character.char_id == 9 or character.char_id == 10)
end

--- Restores the HP and MP of every character, also the ones that are not in the party, and clears
-- their status (MHMMX).
restore_all_characters = function()
    for id, character in pairs(Characters) do
        if type(id) == "number" and type(character) == "table" and character.stats ~= nil
          and character.stats.hp ~= nil and character.stats.mp ~= nil then
            Characters.recalculate_stats(id)
            character.stats.hp.current = character.stats.hp.max
            character.stats.mp.current = character.stats.mp.max
            character.status = {}
        end
    end
end

--- Checks if an ID is the one of a guest of the flashbacks. ff7.exe keeps the PHS flags (visible and
-- locked) by character ID, apart from the data of the slots, so the ones of the guests don't change
-- those of Cait Sith and Vincent.
local function is_guest_id(character)
    return character == 9 or character == 10
end

--- Makes sure that the slot of Cait Sith or Vincent holds them, and not the guest of the flashbacks that uses it until
-- they join. Their data is loaded when the window to name them opens (see name_character), but a character that joins
-- without it (a game that came from before, or a field that doesn't name them) would be left as a guest, that the PHS and
-- the menus to change the equipment don't show.
--
-- @param character Character ID.
local function ensure_recruited(character)
    if (character == 6 or character == 7) and Characters[character] ~= nil and Characters[character].char_id ~= character
      and Characters.load_recruit_record ~= nil then
        Characters.load_recruit_record(character)
        -- The level too: it is set when the window to name them closes, that was skipped.
        Characters.join(character)
    end
end

--- Writes in the log that a script changed the party or the PHS flags, with the field it was in, to find out which
-- script does it when a character is not where it should be.
--
-- @param character ID of the character, or a text for a change of the whole party.
-- @param change What happened to it, like "shown", "removed from the party" or "set".
local function log_phs_change(character, change)
    local changer = System ~= nil and System["MapChanger"] or nil
    print("PHS: character " .. tostring(character) .. " " .. change .. " in field \""
      .. tostring(changer ~= nil and changer.current_map_name or "") .. "\"")
end

--- Sets the current party.
--
-- This is what the scripts do (PRTYE and the party selection), so the first character also becomes
-- the leader of the field: the character the player controls (see Party.get_leader). Changing the
-- order of the party in the menus does not change the leader, so they pass `keep_leader`.
--
-- @param character1 The first member character ID, the party leader.
-- @param character2 The second member character ID, can be nil.
-- @param character3 The third member character ID, can be nil.
-- @param keep_leader If true, the leader of the field is not changed.
set_party = function(character1, character2, character3, keep_leader)
    log_phs_change("party", "set to " .. tostring(character1) .. ", " .. tostring(character2) .. ", " .. tostring(character3))
    Party[1] = character1
    Party[2] = character2
    Party[3] = character3
    -- As in ff7.exe (PRTYE and SPTYE, 0x61c32d), the characters of the party show in the PHS.
    for slot = 1, 3 do
        local member = Party[slot]
        if member ~= nil and not is_guest_id(member) and Characters[member] ~= nil then
            Characters[member].enabled = true
        end
    end
    if not keep_leader then Party.leader = character1 end
    name_young_cloud()
    export_character_names()
    export_party_members()
end

--- Sets the party as the PRTYE opcode of the field scripts does (ff7.exe, 0x61c1da).
--
-- The characters that the opcode names are moved out of their old places, and the members of the party that it doesn't
-- name fill the places given as 255, in order. Only 254 is an empty place. So a script that sets the first two members
-- keeps the third.
--
-- @param character1 First member, or 255 to keep a member of the party there, or 254 for no one.
-- @param character2 Second member, with the same values.
-- @param character3 Third member, with the same values.
set_field_party = function(character1, character2, character3)
    local new = {character1 or 255, character2 or 255, character3 or 255}
    local old = {Party[1] or 255, Party[2] or 255, Party[3] or 255}
    for i = 1, 3 do
        if new[i] ~= 255 then
            for j = 1, 3 do
                if old[j] == new[i] then old[j] = 255 end
            end
        end
    end
    for i = 1, 3 do
        if old[i] ~= 255 then
            for j = 1, 3 do
                if new[j] == 255 then
                    new[j] = old[i]
                    break
                end
            end
        end
    end
    for i = 1, 3 do
        if new[i] == 254 or new[i] == 255 then new[i] = nil end
    end
    set_party(new[1], new[2], new[3])
end

--- Gets the leader of the party in the field: the character whose entity the player controls.
--
-- It is set by the scripts when they set the party, and it isn't changed by moving characters
-- around in the Order menu. If there is no leader, or the leader isn't in the party (a party made
-- by adding characters, or a game saved before the leader was saved), the first member of the party
-- becomes the leader, and stays so until a script changes it.
--
-- @return ID of the character, or nil if there is no party.
Party.get_leader = function()
    if Party.leader ~= nil then
        for slot = 1, 3 do
            if Party[slot] == Party.leader then return Party.leader end
        end
    end
    Party.leader = Party[1]
    return Party.leader
end

--- Sets the party from three values (SPTYE), the ones that GTPYE stored: 254 and 255 are an empty
-- place.
--
-- @param character1 The first member character ID, the party leader.
-- @param character2 The second member character ID.
-- @param character3 The third member character ID.
set_party_from_values = function(character1, character2, character3)
    local function id(value)
        if value == nil or value >= 254 then return nil end
        return value
    end
    set_party(id(character1), id(character2), id(character3))
end

--- Checks if a a character ID actually belongs to a character.
--
-- @param character The ID to check.
-- @return True if the ID is a valid character ID, false otherwise.
is_character = function(character)
    if Characters[character] == nil then
        return false
    end
    return true
end

--- Adds a character to the curent party.
--
-- @param character ID of the character to add.
add_party_character = function(character)
    if Characters[character] == nil then
        print("Tried add to party invalid character \"" .. character .. "\".");
        return
    end
    ensure_recruited(character)
    -- The lock (MMBLK) only stops the player from moving the character in the PHS: the opcodes of the scripts
    -- (PRTYP, 0x61be05) ignore it.
    -- Check if character already in party
    for i = 1, 3 do
        if Party[i] == character then
            print("Character \"" .. character .. "\" already in party.");
            return
        end
    end
    -- Try to add in first free slot.
    for i = 1, 3 do
        if Party[i] == nil then
            Party[i] = character
            -- As in ff7.exe (PRTYP, 0x61bef5), a character that joins the party shows in the PHS.
            if not is_guest_id(character) then Characters[character].enabled = true end
            export_party_members()
            return
        end
    end
    -- With the party full, ff7.exe (PRTYP, 0x61bf42) puts the character in the third place, instead of the one that was
    -- there, and shows it in the PHS too (Cait Sith joining a party of three in the Gold Saucer).
    local replaced = Party[3]
    if Party.leader == replaced then Party.leader = nil end
    Party[3] = character
    log_phs_change(character, "joined the party in the place of " .. tostring(replaced))
    if not is_guest_id(character) then Characters[character].enabled = true end
    export_party_members()
end

--- Removes a character from the curent party.
--
-- @param character ID of the character to remove.
remove_party_character = function(character)
    if Characters[character] == nil then
        print("Tried remove from party invalid character \"" .. character .. "\".");
        return
    end
    -- The lock does not stop the scripts either (PRTYM, 0x61bfb5).
    for i = 1, 3 do
        if Party[i] == character then
            log_phs_change(character, "removed from the party")
            Party[i] = nil
            if Party.leader == character then Party.leader = nil end
            export_party_members()
            return
        end
    end
end

--- Locks a character in the party.
--
-- Locked characters can't be manually  swapped in or out of the party.
--
-- @param character ID of the character to lock.
set_party_lock = function(character, lock)
    if Characters[character] == nil then
        print("Tried set/unset party lock to invalid character \"" .. character .. "\".");
        return
    end
    log_phs_change(character, lock and "locked" or "unlocked")
    if not is_guest_id(character) then Characters[character].locked = lock end
end

--- Checks if a character is locked in the party.
--
-- Locked characters can't be manually  swapped in or out of the party.
--
-- @param character ID of the character to check for locks.
get_party_lock = function(character)
    if Characters[character] == nil then
        print("Tried get party lock from invalid character \"" .. character .. "\".");
        return false
    end
    return Characters[character].locked
end

--- Enables or disables a character is the PHS.
--
-- Disabled characters don't appear in the PHS.
--
-- @param character ID of the character to enable or disable.
-- @param enable True to enable, false to disable.
set_character_enable = function(character, enable)
    if Characters[character] == nil then
        print("Tried enable/disable invalid character \"" .. character .. "\".");
        return
    end
    log_phs_change(character, enable and "shown" or "hidden")
    if enable then ensure_recruited(character) end
    if not is_guest_id(character) then Characters[character].enabled = enable end
    -- As in ff7.exe (0x61c782), a character that is hidden also leaves the party, locked or not.
    if not enable then
        for i = 1, 3 do
            if Party[i] == character then
                log_phs_change(character, "removed from the party by hiding it")
                Party[i] = nil
                export_party_members()
            end
        end
    end
end

--- Checks if a character is enabled in the PHS.
--
-- Disabled characters don't appear in the PHS.
--
-- @param character ID of the character to check.
-- @return True if enabled, false if disables.
get_character_enable = function(character)
    if Characters[character] == nil then
        print("Tried get enabled from invalid character \"" .. character .. "\".");
        return false
    end
    return Characters[character].enabled;
end

--- Checks if a character is in the current party (IFPRTYQ).
--
-- @param character ID of the character to check.
-- @return True if the character is in one of the party slots.
IFPRTYQ = function(character)
    for i = 1, 3 do
        if Party[i] == character then return true end
    end
    return false
end

--- Checks if a character is available as a party member (IFMEMBQ).
--
-- A character is available when it is enabled in the PHS, whether it is in the party or not.
--
-- @param character ID of the character to check.
-- @return True if the character is enabled.
IFMEMBQ = function(character)
    return Characters[character] ~= nil and Characters[character].enabled == true
end

--- Adds items to the inventory.
--
-- Inventory quantities will be capped at 99.
--
-- @param item Item ID.
-- @param quantity Quantity to add.
Inventory.add_item = function(item, quantity)
    -- TODO: Also check weapons, armors and accessories.
    if Game.Items[item] == nil then
        print("Tried add invalid item \"" .. item .. "\".");
        return
    end
    for i = 1, MAX_INVENTORY_SLOTS do
        if Inventory[i] ~= nil and Inventory[i].item == item then
            -- Item already in inventory, add quantity
            Inventory[i].quantity = Inventory[i].quantity + quantity
            if Inventory[i].quantity > 99 then
                Inventory[i].quantity = 99
            end
            return
        end
    end
    -- Item not in inventory, search for the first available position.
    for i = 1, MAX_INVENTORY_SLOTS do
        if Inventory[i] == nil then
            Inventory[i] = {item = item, quantity = quantity}
            if Inventory[i].quantity > 99 then
                Inventory[i].quantity = 99
            end
            return
        end
    end
    -- If reached this point, it means that the item is not in inventory, and all slots are full.
    -- TODO: The orignal game does nothing, but in here?
    return
end

--- Checks how many items of a type are in the inventory.
--
-- @param item The item ID.
-- @return Number of the items in the inventory.
Inventory.get_item_quantity = function(item)
    local qty = 0
    for i = 1, MAX_INVENTORY_SLOTS do
        if Inventory[i] ~= nil and Inventory[i].item == item then
            qty = qty + Inventory[i].quantity
        end
    end
    return qty
end

--- Removes items from the inventory.
--
-- Negative quantities can't remain in the inventory. If there are less than requested to remove,
-- all of them will be removed.
--
-- @param item Item ID.
-- @param quantity Quantity to remove.
Inventory.remove_item = function(item, quantity)
    for i = 1, MAX_INVENTORY_SLOTS do
        if Inventory[i] ~= nil and Inventory[i].item == item then
            -- Item already in inventory, add quantity
            Inventory[i].quantity = Inventory[i].quantity - quantity
            if Inventory[i].quantity <= 0 then
                Inventory[i] = nil
            end
            return
        end
    end
end

--- Adds a key item.
--
-- @param item ID of the key item (0-50).
Inventory.add_key_item = function(item)
    Inventory.key[item] = true
    return
end

--- Removes a key item.
--
-- @param item ID of the key item (0-50).
Inventory.remove_key_item = function(item)
    Inventory.key[item] = false
    return
end

--- Checks if the party has a key item.
--
-- @param item ID of the key item (0-50).
-- @return True if the party has the key item, false otherwise.
Inventory.has_key_item = function(item)
    return Inventory.key[item]
end

--- Disk of the game that is in, 1 to 3. The original plays the videos of the disk that is inserted, and a few of
-- them are different in each one: the fields change the disk with DSKCG, and the movies are the ones of the last
-- disk. It is saved with the game.
Disk = 1

--- Changes the disk of the game (DSKCG).
--
-- @param disk Number of the disk (1 to 3).
set_disk = function(disk)
    Disk = disk
    if movie_player ~= nil then movie_player:set_disk(disk) end
end

--- Adds money.
--
-- @param amount The money to add.
Inventory.add_money = function(amount)
    Inventory.money = Inventory.money + amount
    if Inventory.money > 99999999 then
        Inventory.money = 99999999
    end
end

--- Removes money.
--
-- Negative quantities can't remain as money. If there are less than requested to remove, all of
-- it will be removed.
--
-- @param amount Money to remove.
Inventory.remove_money = function(amount)
    Inventory.money = Inventory.money - amount
    if Inventory.money < 0 then
        Inventory.money = 0
    end
end

--- Copies the amount of gil the party has into data banks
--
-- As the gil amount is a four-byte value, in the original game the arguments require two
-- destination addresses to place two two-byte values into. Address 1 takes the lower two bytes of
-- the gil amount, while address 2 takes the higher two bytes.
--
-- @param b1 Bank of the first destination (lower two bytes).
-- @param b2 Bank of the second destination (higher two bytes).
-- @param a1 Address in the first bank.
-- @param a2 Address in the second bank.
Inventory.money_to_banks = function(b1, b2, a1, a2)
    Banks[b1][a1] = Inventory.money % 65536
    Banks[b2][a2] = math.floor(Inventory.money / 65536)
end

--- Sorts the items in the inventory.
--
-- @param criteria {@see Inventory.ORDER.CUSTOM} (unimplemented), {@see Inventory.ORDER.FIELD.},
-- {@see Inventory.ORDER.BATTLE}, {@see Inventory.ORDER.THROW}, {@see Inventory.ORDER.TYPE},
-- {@see Inventory.ORDER.NAME}, {@see Inventory.ORDER.MOST} or {@see Inventory.ORDER.LEAST}. Any
-- othe rvalue and the items will not be sorted.
Inventory.sort = function(criteria)
    -- Descending by a flag of the item (usable in the menu, in battle, can be thrown).
    local function by_flag(flag)
        return function(left, right)
            local l, r = Game.Items[left.item][flag], Game.Items[right.item][flag]
            if l ~= r then return l > r end
            return left.item < right.item
        end
    end
    local function by_id(left, right) return left.item < right.item end
    local comparators = {
        [Inventory.ORDER.FIELD] = by_flag("menu"),
        [Inventory.ORDER.BATTLE] = by_flag("battle"),
        [Inventory.ORDER.THROW] = by_flag("throw"),
        [Inventory.ORDER.TYPE] = by_id,
        [Inventory.ORDER.NAME] = function(left, right)
            local l, r = Game.Items[left.item].name, Game.Items[right.item].name
            if l ~= r then return l < r end
            return by_id(left, right)
        end,
        [Inventory.ORDER.MOST] = function(left, right)
            if left.quantity ~= right.quantity then return left.quantity > right.quantity end
            return by_id(left, right)
        end,
        [Inventory.ORDER.LEAST] = function(left, right)
            if left.quantity ~= right.quantity then return left.quantity < right.quantity end
            return by_id(left, right)
        end,
    }
    local comparator = comparators[criteria]
    -- The custom order is done by hand in the item menu.
    if comparator == nil then return end
    -- The inventory can have empty slots in between, which table.sort() can't handle: the items are
    -- sorted apart, and put back together at the beginning.
    local items = {}
    for slot = 1, MAX_INVENTORY_SLOTS do
        local entry = Inventory[slot]
        if entry ~= nil and entry.item ~= nil then items[#items + 1] = entry end
    end
    table.sort(items, comparator)
    for slot = 1, MAX_INVENTORY_SLOTS do
        Inventory[slot] = items[slot]
    end
end

-- Leveling up, as in ff7.exe (1998 build, functions 0x5c76d9 to 0x5c7bb1).

Characters.MAX_LEVEL = 99
Characters.MAX_EXP = 999999999
--- Caps of the base stats that level ups give. Sources go to the stat bonus, not to the base.
Characters.MAX_BASE_STAT = 100
Characters.MAX_BASE_HP = 9999
Characters.MAX_BASE_MP = 999

--- Divides truncating toward zero, like the integer divisions of the original.
local function divide(a, b)
    local quotient = a / b
    if quotient < 0 then return math.ceil(quotient) end
    return math.floor(quotient)
end

--- Gets the segment of the growth curves used for a level: one every 10 levels up to 60, then one
-- every 20.
local function curve_segment(level)
    if level <= 60 then return math.max(0, math.floor((level - 1) / 10)) end
    return math.min(7, math.floor((level - 61) / 20) + 6)
end

--- Picks one of the 12 bonuses: a random number from 1 to 8 plus how far the character is behind.
local function bonus_index(difference)
    return math.max(0, math.min(11, math.random(1, 8) + difference))
end

--- Gets the total experience a character needs to go from a level to the next one.
--
-- It's the sum of gradient * n^2 / 10 for n from 1 to the level, all of them with the gradient of
-- the segment of that level.
--
-- @param id Character ID.
-- @param level The level.
-- @return The total experience, 0 for level 0.
Characters.exp_threshold = function(id, level)
    local gradient = Game.Growth.curves[Game.Characters[id].curves.exp][curve_segment(level)].gradient
    local total = 0
    for n = 1, level do total = total + math.floor(gradient * n * n / 10) end
    return total
end

--- Raises the base stats of a character for one level.
--
-- Each stat has a curve that gives the value expected at the new level; the further the character
-- is below it, the better the bonus is likely to be.
local function level_up(id)
    local character = Characters[id]
    local stats = character.stats
    local level = character.level
    local segment = curve_segment(level)
    local curves = Game.Characters[id].curves
    local function curve(name) return Game.Growth.curves[curves[name]][segment] end

    for _, name in ipairs({"str", "vit", "mag", "spr", "dex", "lck"}) do
        local stat = stats[name]
        local value = math.max(1, stat.base)
        local data = curve(name)
        local expected = math.floor(data.gradient * (level + 1) / 100) + data.base
        local gain = Game.Growth.bonus.primary[bonus_index(expected - value)]
        stat.base = math.min(Characters.MAX_BASE_STAT, value + gain)
    end

    local hp = curve("hp")
    local function expected_hp(n) return hp.gradient * n + hp.base * 40 end
    local value = math.max(1, stats.hp.base)
    local index = bonus_index(divide(expected_hp(level) * 100, value) - 100)
    local gain = divide((expected_hp(level + 1) - expected_hp(level)) * Game.Growth.bonus.hp[index], 100)
    stats.hp.base = math.min(Characters.MAX_BASE_HP, value + gain)

    local mp = curve("mp")
    local function expected_mp(n) return math.floor(mp.gradient * n / 10) + mp.base * 2 end
    value = math.max(1, stats.mp.base)
    index = bonus_index(divide(expected_mp(level) * 100, value) - 100)
    gain = divide((expected_mp(level + 1) - expected_mp(level)) * Game.Growth.bonus.mp[index], 100)
    stats.mp.base = math.min(Characters.MAX_BASE_MP, value + gain)

    character.level = level + 1
end

--- Gives experience to a character, and levels it up as many times as it reaches.
--
-- The current HP and MP don't change, only the base values and the maximums.
--
-- @param id Character ID.
-- @param exp Experience gained.
-- @return The number of levels gained.
Characters.add_exp = function(id, exp)
    local character = Characters[id]
    local definition = Game.Characters[id]
    if character == nil or definition == nil or definition.curves == nil then return 0 end
    -- The characters of the flashbacks have curves that the growth data doesn't have: they don't level up.
    if Game.Growth.curves[definition.curves.str] == nil then return 0 end
    character.exp = math.min(Characters.MAX_EXP, (character.exp or 0) + exp)
    local first_level = character.level
    while character.level < Characters.MAX_LEVEL
      and character.exp >= Characters.exp_threshold(id, character.level) do
        level_up(id)
    end
    if character.level < Characters.MAX_LEVEL then
        character.exp_to_next = Characters.exp_threshold(id, character.level) - character.exp
    else
        character.exp_to_next = 0
    end
    if character.level > first_level then Characters.recalculate_stats(id) end
    return character.level - first_level
end

--- Variable of the field scripts with the level of the characters whose level doesn't depend on
-- the one of the party (Yuffie): bank 1, address 2.
Characters.JOIN_LEVEL_BANK = 1
Characters.JOIN_LEVEL_ADDRESS = 2

--- Gets the average level of the available characters (in the party or enabled in the PHS), without
-- counting one of them.
--
-- @param excluded ID of the character that isn't counted.
-- @return The average, or the level of the excluded character if there is nobody else.
Characters.average_level = function(excluded)
    local sum, count = 0, 0
    for id = 0, 8 do
        if id ~= excluded and Characters[id] ~= nil and (IFMEMBQ(id) or IFPRTYQ(id)) then
            sum = sum + Characters[id].level
            count = count + 1
        end
    end
    if count == 0 then return Characters[excluded].level end
    return math.floor(sum / count)
end

--- Copies a table and the tables in it.
local function copy_table(source)
    if type(source) ~= "table" then return source end
    local result = {}
    for key, value in pairs(source) do result[key] = copy_table(value) end
    return result
end

--- Gives a character the data it joins with. The slots of Cait Sith and Vincent hold young Cloud and
-- Sephiroth at the start: ff7.exe replaces the whole slot with data of its own when the window to
-- name them opens (0x70ec9a). Nothing happens for the other characters.
--
-- The availability and the lock in the party are not part of that data, and are kept.
--
-- @param id Character ID.
Characters.load_recruit_record = function(id)
    local record = Game.RecruitRecords ~= nil and Game.RecruitRecords[id] or nil
    if record == nil or Characters[id] == nil then return end
    local character = copy_table(record)
    character.enabled = Characters[id].enabled
    character.locked = Characters[id].locked
    Characters[id] = character
    Characters.recalculate_stats(id)
    -- The dialogs have their own copy of the names, that still has the one of young Cloud in the slot of Cait Sith.
    export_character_names()
end

--- Sets the level of a character that joins, as in ff7.exe (0x5c72a6). The original does it when the
-- window to name the character is closed (for everybody but Cloud).
--
-- The level is the average of the other available characters plus half of the level offset of the
-- character. With an odd offset (Yuffie) it comes from a variable of the field scripts instead, and
-- the character is built again from level 1. The experience of the previous level is added to the
-- one the character has, and it levels up as usual, so it never goes down. HP and MP end up filled.
--
-- @param id Character ID.
Characters.join = function(id)
    local character = Characters[id]
    local definition = Game.Characters[id]
    if id == 0 or character == nil or definition == nil or definition.curves == nil then return end
    -- The offset is a signed byte.
    local offset = tonumber(definition.initial_level) or 0
    if offset > 127 then offset = offset - 256 end
    local stats = character.stats
    local level
    if offset % 2 == 0 then
        level = Characters.average_level(id) + divide(offset, 2)
    else
        level = Banks[Characters.JOIN_LEVEL_BANK][Characters.JOIN_LEVEL_ADDRESS] or 0
        -- It is unknown what writes the variable in a normal game: without it, the character would
        -- be left at level 1, so the average of the party is used.
        if level == 0 then level = Characters.average_level(id) end
        character.level = 1
        character.exp = 0
        for _, name in ipairs({"str", "vit", "mag", "spr", "dex", "lck", "hp", "mp"}) do
            stats[name].base = 1
        end
    end
    level = math.max(1, math.min(Characters.MAX_LEVEL, level))
    Characters.add_exp(id, Characters.exp_threshold(id, level - 1))
    stats.hp.current = stats.hp.base
    stats.mp.current = stats.mp.base
    Characters.recalculate_stats(id)
    print(character.name .. " joins at level " .. tostring(character.level))
end

--- Names of the primary stats.
Characters.PRIMARY_STATS = {"str", "vit", "mag", "spr", "dex", "lck"}

--- Cap of the primary stats and of the bonus that the sources give, as in ff7.exe.
Characters.MAX_STAT = 255

--- Primary stat or maximum raised by each of the Plus materia, by the ID of its ability.
Characters.PLUS_MATERIA = {
    [0] = "str", [1] = "vit", [2] = "mag", [3] = "spr", [4] = "dex", [5] = "lck", [8] = "hp", [9] = "mp",
}

--- Item ID of the Curse Ring, and what it adds to the stats on top of the bonuses of its data.
Characters.CURSE_RING = 313
Characters.CURSE_RING_BONUS = {str = 15, vit = 15, mag = 15, spr = 15, dex = 15, lck = 10}

--- Uses a source on a character: one more point of bonus for a primary stat.
--
-- @param id Character ID.
-- @param name Name of the stat, one of {@see Characters.PRIMARY_STATS}.
-- @return False if the bonus is already at its cap, and nothing happens.
Characters.add_stat_bonus = function(id, name)
    local stat = Characters[id].stats[name]
    if (stat.bonus or 0) >= Characters.MAX_STAT then return false end
    stat.bonus = (stat.bonus or 0) + 1
    Characters.recalculate_stats(id)
    return true
end

Characters.recalculate_stats = function(id)
    -- Initialize
    local stats = Characters[id].stats
    -- The primary stats start with the base value, that grows with the levels, plus the bonus that the
    -- sources give.
    for _, name in ipairs(Characters.PRIMARY_STATS) do
        stats[name].total = stats[name].base + (stats[name].bonus or 0)
    end
    stats.hp.max = stats.hp.base
    stats.mp.max = stats.mp.base
    local weapon = Game.Items[Characters[id].weapon.id]
    local armor = Game.Items[Characters[id].armor.id]
    -- Bonuses of the equipment: points added to the primary stats. They are keyed by name, so they are
    -- walked with pairs (ipairs only walks the array part and found nothing).
    for _, item in pairs({weapon, armor, Game.Items[Characters[id].accessory]}) do
        for name, value in pairs(item.stats or {}) do
            if stats[name] ~= nil and stats[name].total ~= nil then
                stats[name].total = stats[name].total + value
            end
        end
    end
    -- The Curse Ring has more bonuses than its data can hold, ff7.exe adds them (0x6bbb04).
    if Characters[id].accessory == Characters.CURSE_RING then
        for name, value in pairs(Characters.CURSE_RING_BONUS) do stats[name].total = stats[name].total + value end
    end
    -- Get a list of materias
    local materias, equipped_materias = {}, {}
    for _, part in ipairs({Characters[id].weapon, Characters[id].armor}) do
        for m = 0, 7 do
            local equipped = part.materia[m]
            if equipped ~= nil and Game.Materia[equipped.id] ~= nil then
                table.insert(materias, Game.Materia[equipped.id])
                table.insert(equipped_materias, equipped)
            end
        end
    end
    -- Materia changes, as in ff7.exe (0x5cd1e8 and 0x5ce487): points for the primary stats and percents
    -- for HP and MP, that every equipped materia adds up, and the percents of the Plus materia (HP,
    -- MP, Speed, Magic and Luck Plus).
    local points, percents = {}, {}
    local function add(list, name, value) list[name] = (list[name] or 0) + value end
    for index, materia in ipairs(materias) do
        for name, value in pairs(materia.stats or {}) do
            if name == "hp" or name == "mp" then add(percents, name, value)
            else add(points, name, value)
            end
        end
        local name = materia.type == Materia.TYPE.INDEPENDENT and materia.ability ~= nil
          and Characters.PLUS_MATERIA[materia.ability.id] or nil
        if name ~= nil then
            local level = math.max(1, Characters.get_materia_level(materia, equipped_materias[index].ap or 0))
            local param = materia.ability.param
            add(percents, name, param[level] or param[#param])
        end
    end
    local function percent_of(value, name)
        local result = value * math.min(100, percents[name] or 0) / 100
        -- Truncated toward zero, like the integer division of the original.
        if result < 0 then return math.ceil(result) end
        return math.floor(result)
    end
    -- The percent of a Plus materia applies to the stat with the equipment, without the materia points.
    for _, name in ipairs(Characters.PRIMARY_STATS) do
        local value = math.min(Characters.MAX_STAT, stats[name].total)
        value = value + percent_of(value, name) + (points[name] or 0)
        stats[name].total = math.max(0, math.min(Characters.MAX_STAT, math.floor(value)))
    end
    stats.hp.max = math.min(Characters.MAX_BASE_HP, stats.hp.max + percent_of(stats.hp.max, "hp"))
    stats.mp.max = math.min(Characters.MAX_BASE_MP, stats.mp.max + percent_of(stats.mp.max, "mp"))

    -- HP<->MP materia swap the maximum HP and MP. TODO: Unverified: its levels (it is done at any level).
    for _, materia in ipairs(materias) do
        if materia ~= nil and materia.type == Materia.TYPE.INDEPENDENT and materia.ability ~= nil
          and materia.ability.id == Materia.ABILITY.HP_MP then
            stats.hp.max, stats.mp.max = stats.mp.max, stats.hp.max
            break
        end
    end
    -- The current values can't be over the maximums.
    if stats.hp.current ~= nil then stats.hp.current = math.min(stats.hp.current, math.max(1, stats.hp.max)) end
    if stats.mp.current ~= nil then stats.mp.current = math.min(stats.mp.current, math.max(0, stats.mp.max)) end

    if stats.hp.max < 1 then
        stats.hp.max = 1
    end
    if stats.mp.max < 1 then
        stats.mp.max = 1
    end

    -- Calculate composed stats.
    stats.atk = stats.str.total + weapon.power
    stats.acc = weapon.accuracy
    stats.def = stats.vit.total + armor.defense.physical
    stats.eva = armor.evasion.physical
    stats.matk = stats.mag.total
    stats.mdef = stats.spr.total + armor.defense.magical
    stats.meva = armor.evasion.magical

    -- Cap composed stats. TODO: Max caps?
    if stats.atk < 1 then
        stats.atk = 1
    end
    if stats.acc < 1 then
        stats.acc = 1
    end
    if stats.def < 1 then
        stats.def = 1
    end
    if stats.eva < 0 then
        stats.eva = 0
    end
    if stats.matk < 1 then
        stats.matk = 1
    end
    if stats.mdef < 1 then
        stats.mdef = 1
    end
    if stats.meva < 0 then
        stats.meva = 0
    end

    -- Cap current HP/MP
    if stats.hp.current > stats.hp.max then
        stats.hp.current = stats.hp.max
    end
    if stats.mp.current > stats.mp.max then
        stats.mp.current = stats.mp.max
    end

    -- Assign
    Characters[id].stats = stats
end

--- Moves the materia of the slots a new weapon or armor doesn't have to the materia inventory.
--
-- The materia themselves are moved, so they keep their AP and learned enemy skills.
--
-- @param char_id ID of the character.
-- @param part "weapon" or "armor".
-- @param slots Number of slots of the new equipment.
-- @return False, without moving any, if the materia inventory has not room for all of them.
Characters.remove_excess_materia = function(char_id, part, slots)
    local materia = Characters[char_id][part].materia
    local excess, free = {}, {}
    for slot = slots, 7 do
        if materia[slot] ~= nil then excess[#excess + 1] = slot end
    end
    for index = 1, MAX_MATERIA_SLOTS do
        if #free == #excess then break end
        if Materia[index] == nil then free[#free + 1] = index end
    end
    if #free < #excess then return false end
    for i, slot in ipairs(excess) do
        Materia[free[i]] = materia[slot]
        materia[slot] = nil
    end
    return true
end

--- Equips an item on a character.
--
-- Works for weapons, armors and accessories. If there is a previously equiped item, it
-- will be unequiped and added to the inventory. The equiped item will be removed form the
-- inventory. For armors and weapons, if the newly equiped item has less materia slots than
-- the previuos one, remainig materia will be unequiped and added to the materia inventory.
--
-- @param char_id ID of the character to equip the item to.
-- @param item_id ID of the item to equip.
-- @return True if the item was equipped. False if the character or item don't exist, if
-- the item is not in the inventory, or if the item is not equippable or not equippable by
-- the selected character. In any of those cases, an error message will be printed.
Characters.equip = function(char_id, item_id)

    -- Error checks
    if Characters[char_id] == nil then
        print("Tried to equip item on wrong character: " .. tostring(char_id))
        return false
    elseif Game.Items[item_id] == nil then
        print("Tried to equip invalid item: " .. tostring(item_id))
        return false
    elseif Inventory.get_item_quantity(item_id) < 1 then
        print("Tried to equip item not in inventory: " .. item_id .. " (" .. Game.Items[item_id].name .. ")")
        return false
    end
    local type = Game.Items[item_id].type
    if type ~= Inventory.ITEM_TYPE.WEAPON and type ~= Inventory.ITEM_TYPE.ARMOR and type ~= Inventory.ITEM_TYPE.ACCESSORY then
        print("Tried to equip non-equipable item: " .. item_id .. " (" .. Game.Items[item_id].name .. ")")
        return false
    end
    local equipable = false
    for _, u in ipairs(Game.Items[item_id].users) do
        if u == char_id then
            equipable = true
            break
        end
    end
    if equipable == false then
        print("Tried to equip item " .. tostring(item_id) .. " (" .. Game.Items[item_id].name .. ") on a non valid character: " .. tostring(char_id) .. " (" .. Characters[char_id].name .. ")")
        return false
    end

    -- All is good, equip.
    if type == Inventory.ITEM_TYPE.ACCESSORY then
        -- Equip accessory. If any was equipped, send it to the inventory.
        if Characters[char_id].accessory ~= nil then
            Inventory.add_item(Characters[char_id].accessory, 1)
        end
        Characters[char_id].accessory = item_id
        Inventory.remove_item(item_id, 1)
    elseif type == Inventory.ITEM_TYPE.WEAPON then
        -- Weapon. Remove excess materia, send previuos one to the inventory.
        if not Characters.remove_excess_materia(char_id, "weapon", #(Game.Items[item_id].slots)) then
            return false
        end
        Inventory.add_item(Characters[char_id].weapon.id, 1)
        Characters[char_id].weapon.id = item_id
        Inventory.remove_item(item_id, 1)
    elseif type == Inventory.ITEM_TYPE.ARMOR then
        -- Armor. Remove excess materia, send previuos one to the inventory.
        if not Characters.remove_excess_materia(char_id, "armor", #(Game.Items[item_id].slots)) then
            return false
        end
        Inventory.add_item(Characters[char_id].armor.id, 1)
        Characters[char_id].armor.id = item_id
        Inventory.remove_item(item_id, 1)
    else
        return false
    end
    -- The stats change with the equipment (and the maximum HP and MP, so the current ones may have to be capped).
    Characters.recalculate_stats(char_id)
    return true
end

--- Takes the accessory off a character and puts it in the inventory.
--
-- @param char_id ID of the character.
-- @return False if the character has no accessory.
Characters.unequip_accessory = function(char_id)
    local character = Characters[char_id]
    if character == nil or character.accessory == nil then return false end
    Inventory.add_item(character.accessory, 1)
    character.accessory = nil
    Characters.recalculate_stats(char_id)
    return true
end

--- Gets the stats a character would have with another weapon, armor or accessory.
--
-- Nothing is changed. The materia of the slots the new item doesn't have are not counted.
--
-- @param char_id ID of the character.
-- @param item_id ID of the weapon, armor or accessory.
-- @return Table with atk, acc, def, eva, matk, mdef and meva.
Characters.preview_equip = function(char_id, item_id)
    local character = Characters[char_id]
    local item = Game.Items[item_id]
    local stats = character.stats
    local hp, mp, accessory = stats.hp.current, stats.mp.current, character.accessory
    local part = nil
    if item.type == Inventory.ITEM_TYPE.WEAPON then part = character.weapon
    elseif item.type == Inventory.ITEM_TYPE.ARMOR then part = character.armor
    end
    local old_id, old_materia
    if part == nil then
        character.accessory = item_id
    else
        old_id, old_materia = part.id, part.materia
        part.id, part.materia = item_id, {}
        for slot = 0, #item.slots - 1 do part.materia[slot] = old_materia[slot] end
    end
    Characters.recalculate_stats(char_id)
    local result = {}
    for _, name in ipairs({"atk", "acc", "def", "eva", "matk", "mdef", "meva"}) do
        result[name] = stats[name]
    end
    if part == nil then character.accessory = accessory
    else part.id, part.materia = old_id, old_materia
    end
    Characters.recalculate_stats(char_id)
    -- A lower maximum may have capped the current HP and MP.
    stats.hp.current, stats.mp.current = hp, mp
    return result
end

--- Takes the materia and the accessory off a character and puts them in the inventories (menu 17 of
--- the field scripts: the scenes with a fixed party), as ff7.exe does (0x70e076).
---
--- If the materia inventory is full, the materia that don't fit stay equipped.
---
--- @param id ID of the character.
Characters.unequip_materia = function(id)
    local character = Characters[id]
    if character == nil then return end
    local free = 1
    for _, equipment in ipairs({character.weapon, character.armor}) do
        for slot = 0, 7 do
            local materia = equipment.materia[slot]
            if materia ~= nil then
                while free <= MAX_MATERIA_SLOTS and Materia[free] ~= nil do free = free + 1 end
                if free <= MAX_MATERIA_SLOTS then
                    Materia[free] = materia
                    equipment.materia[slot] = nil
                end
            end
        end
    end
    Characters.unequip_accessory(id)
    Characters.recalculate_stats(id)
end

--- Weapon a character is left with by remove_materia: the first one (the Buster Sword).
local FIRST_WEAPON = 128

--- Positions of the materia inventory that remove_materia empties.
local REMOVED_POSITIONS = 3

--- What remove_materia took away, for restore_materia.
local removed = nil

--- Gives a character a clean equipment for a tutorial, keeping what it had to restore it later
--- (menu 18 of the field scripts), as ff7.exe does (0x70e196).
---
--- The character is left without materia and with the first weapon, and the first three positions of
--- the materia inventory are emptied, so the tutorial can put its own materia there. The party is
--- kept too.
---
--- @param id ID of the character.
Characters.remove_materia = function(id)
    local character = Characters[id]
    if character == nil then return end
    removed = {
        party = {Party[1], Party[2], Party[3]},
        weapon = character.weapon.id,
        armor = character.armor.id,
        weapon_materia = character.weapon.materia,
        armor_materia = character.armor.materia,
        inventory = {},
    }
    for position = 1, REMOVED_POSITIONS do
        removed.inventory[position] = Materia[position]
        Materia[position] = nil
    end
    character.weapon.materia = {}
    character.armor.materia = {}
    character.weapon.id = FIRST_WEAPON
    Characters.recalculate_stats(id)
end

--- Gives back what remove_materia took (menu 19 of the field scripts), as ff7.exe does
--- (0x70e2cc). What was put in those places meanwhile disappears.
---
--- @param id ID of the character.
Characters.restore_materia = function(id)
    local character = Characters[id]
    if character == nil or removed == nil then return end
    for position = 1, REMOVED_POSITIONS do
        Materia[position] = removed.inventory[position]
    end
    character.weapon.id = removed.weapon
    character.armor.id = removed.armor
    character.weapon.materia = removed.weapon_materia
    character.armor.materia = removed.armor_materia
    for slot = 1, 3 do Party[slot] = removed.party[slot] end
    removed = nil
    Characters.recalculate_stats(id)
    export_party_members()
end

Materia.add = function(id, ap)
    local ap = ap or 0
    if Game.Materia[id] == nil then
        print("Tried to add invalid materia \"" .. tostring(id) .. "\".");
        return
    end
    -- TODO Cap AP?
    for i = 1, MAX_MATERIA_SLOTS do
        if Materia[i] == nil then
            Materia[i] = {id = id, ap = ap}
            if Materia[i].id == Materia.ENEMY_SKILL_ID then
                Materia[i].ap = 0
                Materia[i].skills = {}
                for s = 1, 24 do
                    Materia[i].skills[s] = false
                end
            end
            return
        end
    end
    -- If reached this point, it means that the materia wasn't added because all slots are full.
    -- TODO: Do something.
    return
end

--- Displays a menu to choose a party.
--
-- The script that asks for it waits until the menu is closed.
--
-- @param mode Parameter of the field menu, as in ff7.exe: nil or 0 for a party of three, 1 to 3 for
-- a party of that size, and for the teams of the last dungeon, 4 and 5 (the first and the second
-- of two teams), 6 and 7 (the first and the second of three) and 8 (the third one, of two
-- characters).
Party.choose_party = function(mode)
    -- The button that asked for the menu (Cancel) is still down: it would close the menu at once.
    while entity_manager:is_key_on(64) do script:wait(0) end
    UiContainer.PhsMenu.standalone = true
    UiContainer.PhsMenu:set_mode(mode)
    script:request_end_sync(Script.UI, "PhsMenu", "show", 0)
    while UiContainer.current_menu == "phs" do script:wait(0) end
    -- The button that closed the menu is still down: the script that asked for the menu would
    -- read it as a new request (Cancel opens the menu).
    while entity_manager:is_key_on(32 + 64) do script:wait(0) end
end

--- Number of characters that have materia.
local MATERIA_CHARACTERS = 9

--- Checks if two materia are the same: they have the same ID, AP and learned enemy skills.
local function same_materia(a, b)
    if a == nil or a.id ~= b.id or (a.ap or 0) ~= (b.ap or 0) then return false end
    for skill = 1, 24 do
        if ((a.skills or {})[skill] == true) ~= ((b.skills or {})[skill] == true) then return false end
    end
    return true
end

--- Checks if a character is in the party.
local function in_party(id)
    for slot = 1, 3 do
        if Party[slot] == id then return true end
    end
    return false
end

--- Gets the places of the materia of the available characters (and the ones in the party, that
-- are available in the original game, but may not be marked so here), the ones of the weapon of each one
-- first, followed by the places of the inventory.
--
-- @return List of {table, index} where the materia is (it may be empty), and of the character ID
-- (nil for the inventory).
local function materia_places()
    local places = {}
    for id = 0, MATERIA_CHARACTERS - 1 do
        local character = Characters[id]
        if character ~= nil and (character.enabled == true or in_party(id)) then
            for _, equipment in ipairs({character.weapon, character.armor}) do
                for slot = 0, 7 do places[#places + 1] = {equipment.materia, slot, id} end
            end
        end
    end
    for index = 1, MAX_MATERIA_SLOTS do places[#places + 1] = {Materia, index} end
    return places
end

--- Special event: Yuffie steals materia (menu 15 of the field scripts), as ff7.exe does (0x70db21).
--
-- She takes the 48 most valuable materia (see Game.MateriaStealValues) of the characters available
-- in the PHS and of the inventory. They are kept in MateriaStash until return_stolen_materia().
Party.steal_materia = function()
    local values = Game.MateriaStealValues or {}
    local function value(materia) return values[materia.id] or 0 end
    local places = materia_places()
    local stolen = {}
    for _, place in ipairs(places) do
        local materia = place[1][place[2]]
        if materia ~= nil then
            if #stolen < MAX_STOLEN_MATERIA then
                stolen[#stolen + 1] = materia
            else
                -- It takes the place of the first of the least valuable ones, if it is worth as
                -- much or more.
                local lowest = 1
                for i = 2, #stolen do
                    if value(stolen[i]) < value(stolen[lowest]) then lowest = i end
                end
                if value(materia) >= value(stolen[lowest]) then stolen[lowest] = materia end
            end
        end
    end
    local changed = {}
    for _, materia in ipairs(stolen) do
        -- Of identical materia, the equipped ones are taken first.
        for _, place in ipairs(places) do
            if same_materia(place[1][place[2]], materia) then
                place[1][place[2]] = nil
                if place[3] ~= nil then changed[place[3]] = true end
                break
            end
        end
    end
    MateriaStash = stolen
    for id, _ in pairs(changed) do Characters.recalculate_stats(id) end
end

--- Special event: the stolen materia are returned (menu 16 of the field scripts), as ff7.exe does
-- (0x70def2).
--
-- Each one is equipped on the first empty slot of an available character, from the last character to
-- the first, the weapon before the armor. Without empty slots it goes to the inventory.
Party.return_stolen_materia = function()
    local function equip(materia)
        for id = MATERIA_CHARACTERS - 1, 0, -1 do
            local character = Characters[id]
            if character ~= nil and (character.enabled == true or in_party(id)) then
                for _, equipment in ipairs({character.weapon, character.armor}) do
                    for slot = 0, #Game.Items[equipment.id].slots - 1 do
                        if equipment.materia[slot] == nil then
                            equipment.materia[slot] = materia
                            Characters.recalculate_stats(id)
                            return true
                        end
                    end
                end
            end
        end
        for index = 1, MAX_MATERIA_SLOTS do
            if Materia[index] == nil then
                Materia[index] = materia
                return true
            end
        end
        return false
    end
    -- The ones that don't fit anywhere stay stolen.
    local left = {}
    for slot = 1, MAX_STOLEN_MATERIA do
        local materia = MateriaStash[slot]
        if materia ~= nil and not equip(materia) then left[#left + 1] = materia end
    end
    MateriaStash = left
end

--- The materia that can be made at the observatory of Cosmo Canyon, by recipe number, as in
-- ff7.exe (lists at 0x910738): what is needed and what is made.
--  * mastered: a mastered copy of each is needed, and it is used up.
--  * owned: a copy of each is needed, at any level, and it is kept.
local SPECIAL_MATERIA = {
    -- Master Magic.
    [0] = {gives = 73, mastered = {
        49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 64, 65, 68, 69, 70, 71, 72,
    }},
    -- Master Summon.
    [1] = {gives = 90, mastered = {
        74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89,
    }},
    -- Master Command.
    [2] = {gives = 48, mastered = {36, 37, 39, 40, 41, 42, 43}},
    -- Bahamut ZERO, from Bahamut and Neo Bahamut.
    [3] = {gives = 88, owned = {81, 85}},
}

--- Address of the field variables (bank 15) where the scripts read if a recipe can be made.
local SPECIAL_MATERIA_FLAG = 111

--- Checks if a materia has all its levels.
local function is_mastered(materia)
    local levels = Game.Materia[materia.id].levels_ap
    return (materia.ap or 0) >= levels[#levels]
end

--- Finds a materia of the characters available in the PHS or of the inventory.
--
-- @param id Materia ID.
-- @param mastered True to find only a mastered one.
-- @return The place of the first one (see materia_places), or nil.
local function find_materia(id, mastered)
    for _, place in ipairs(materia_places()) do
        local materia = place[1][place[2]]
        if materia ~= nil and materia.id == id and (not mastered or is_mastered(materia)) then
            return place
        end
    end
    return nil
end

--- Checks if a special materia can be made (menu 22 of the field scripts), and tells the script in
--- bank 15, address 111 (1 if it can).
--
-- @param recipe 0: Master Magic, 1: Master Summon, 2: Master Command, 3: Bahamut ZERO.
Party.check_special_materia = function(recipe)
    local needs = SPECIAL_MATERIA[recipe]
    local possible = needs ~= nil
    if possible then
        for _, id in ipairs(needs.mastered or {}) do
            if find_materia(id, true) == nil then possible = false end
        end
        for _, id in ipairs(needs.owned or {}) do
            if find_materia(id, false) == nil then possible = false end
        end
    end
    Banks[15][SPECIAL_MATERIA_FLAG] = possible and 1 or 0
end

--- Makes a special materia (menu 23 of the field scripts), as ff7.exe does (0x6f4a9a): the
--- mastered materia it needs are used up, and the new one goes to the inventory without AP.
--
-- The scripts check that it can be made first (see check_special_materia).
--
-- @param recipe 0: Master Magic, 1: Master Summon, 2: Master Command, 3: Bahamut ZERO.
Party.make_special_materia = function(recipe)
    local needs = SPECIAL_MATERIA[recipe]
    if needs == nil then return end
    local changed = {}
    for _, id in ipairs(needs.mastered or {}) do
        local place = find_materia(id, true)
        if place ~= nil then
            place[1][place[2]] = nil
            if place[3] ~= nil then changed[place[3]] = true end
        end
    end
    for id, _ in pairs(changed) do Characters.recalculate_stats(id) end
    Materia.add(needs.gives, 0)
end

--- Characters whose levels are recorded by record_levels, in order: all of them but Aerith.
local RECORDED_LEVELS = {0, 1, 2, 4, 5, 6, 7, 8}

--- Address of the field variables (bank 3) of the first recorded level.
local RECORDED_LEVELS_ADDRESS = 196

--- Copies the levels of the characters to the field variables (menu 24 of the field scripts), as
--- ff7.exe does (0x6c1f8e): bank 3, addresses 196 to 203. The ones of the characters that are not
--- available in the PHS don't change.
Party.record_levels = function()
    for index, id in ipairs(RECORDED_LEVELS) do
        local character = Characters[id]
        if character ~= nil and character.enabled == true then
            Banks[3][RECORDED_LEVELS_ADDRESS + index - 1] = character.level
        end
    end
end

--- Integer division of the field scripts (DIV, DIV2).
--
-- @param a Dividend.
-- @param b Divisor. The result is the dividend if it is zero.
-- @return The integer part of a / b.
function math_div(a, b)
    if b == 0 then return a end
    return math.floor(a / b)
end

--- Implementation of OR bit operation.
--
-- @param a First operand.
-- @param b Second operand.
-- @return a | b.
function bit_or(a, b)
    local r, m, s = 0, 2 ^ 31
    repeat
        s, a, b = a + b + m, a % m, b % m
        r, m = r + m * 1 % (s - a - b), m / 2
    until m < 1
    return r
end

--- Implementation of XOR bit operation.
--
-- @param a First operand.
-- @param b Second operand.
-- @return a ^^ b.
function bit_xor(a, b)
    local r, m, s = 0, 2 ^ 31
    repeat
        s, a, b = a + b + m, a % m, b % m
        r, m = r + m * 3 % (s - a - b), m / 2
    until m < 1
    return r
end

--- Implementation of AND bit operation.
--
-- @param a First operand.
-- @param b Second operand.
-- @return a & b.
function bit_and(a, b)
    local r, m, s = 0, 2 ^ 31
    repeat
        s, a, b = a + b + m, a % m, b % m
        r, m = r + m * 4 % (s - a - b), m / 2
    until m < 1
    return r
end

--- Obtains a bit from an address in a data bank
--
-- @param bank The bank (0-14)
-- @param address The bank address (0-254)
-- @param bit The bit to get (0-7)
-- @return The bit value (1-0)
function get_bank_bit(bank, address, bit)
    if bank < 0 or bank > Banks.COUNT or address < 0 or address > Banks.SIZE or bit < 0 or bit > 7 then
        print("ERROR: Tried to check invalid bit " .. tostring(bit) .. " from bank " .. tostring(bank) .. " at address " .. tostring(address) .. ".")
        return 0
    end
    local val = Banks[bank][address]
    return get_byte_nth_bit(val, bit)
end

--- Sets a bit in an address in a data bank
--
-- @param bank The bank (0-14)
-- @param address The bank address (0-254)
-- @param bit The bit to set (0-7)
-- @param value The bit value (1-0)
function set_bank_bit(bank, address, bit, value)
    if bank < 0 or bank > Banks.COUNT or address < 0 or address > Banks.SIZE or bit < 0 or bit > 7 then
        print("ERROR: Tried to set invalid bit " .. tostring(bit) .. " from bank " .. tostring(bank) .. " at address " .. tostring(address) .. ".")
        return
    end
    if value ~= 1 and value ~= 0  then
        print("ERROR: Tried to set bit to invalid value " .. tostring(value) .. " from bank " .. tostring(bank) .. " at address " .. tostring(address) .. ".")
        return
    end
    local val = Banks[bank][address]
    Banks[bank][address] =  set_byte_nth_bit(val, bit, value)
end

--- Obtains a bit from an unsigned byte
--
-- @param value The value (0-255)
-- @param bit The bit to get (0-7)
-- @return The bit value (1-0)
function get_byte_nth_bit(value, n)
    if n < 0 or n > 7 then
        print("ERROR: Tried to get invalid bit " .. tostring(bit) .. " from value " .. tostring(value) .. ".")
        return 0
    end
    if value < 0 then
        print("ERROR: Tried to get bit " .. tostring(bit) .. " from negative value " .. tostring(value) .. ".")
        return 0
    end
    if value > 255 then
        print("ERROR: Tried to get bit " .. tostring(bit) .. " from value " .. tostring(value) .. " that exceeds byte size.")
        return 0
    end
    -- Convert to binary string
    local s = ""
    local temp = value
    for i = 1, 8 do
        s = s .. tostring(temp % 2)
        temp = math.floor(temp / 2)
    end
    return tonumber(string.sub(s, n + 1, n + 1))
end

--- Obtains a bit from an unsigned byte
--
-- @param value The value (0-255)
-- @param bit The bit to get (0-7)
-- @return The bit value (1-0)
function set_byte_nth_bit(value, n, bit)
    if bit ~= 0 and bit ~= 1 then
        print("ERROR: Tried to set bit " .. tostring(bit) .. " to an invalid value " .. tostring(bit) .. " from value " .. tostring(value) .. ".")
        return value
    end
    if n < 0 or n > 7 then
        print("ERROR: Tried to set invalid bit " .. tostring(bit) .. " to " .. tostring(bit) .. " from value " .. tostring(value) .. ".")
        return value
    end
    if value < 0 then
        print("ERROR: Tried to set bit " .. tostring(bit) .. " to " .. tostring(bit) .. "from negative value " .. tostring(value) .. ".")
        return value
    end
    if value > 255 then
        print("ERROR: Tried to set bit " .. tostring(bit) .. " to " .. tostring(bit) .. "from value " .. tostring(value) .. " that exceeds byte size.")
        return value
    end
    -- Convert to binary string.
    local s = ""
    local temp = value
    for i = 1, 8 do
        s = s .. tostring(temp % 2)
        temp = math.floor(temp / 2)
    end
    -- Replace the requested bit.
    s = string.sub(s, 1, n) .. tostring(bit) .. string.sub(s, n + 2)
    -- Convert back to a number.
    val = 0
    for i = 1, 8 do
        val = val + (tonumber(string.sub(s, i, i )) * 2 ^ (i - 1))
    end
    return math.floor(val)
end
set_byte_nth_bit(25, 2, 1)

--- Access to the entries of the main menu, as in ff7.exe.
--
-- The game keeps two masks in the memory of the field scripts, with a bit for each entry of the menu:
-- the entries that are shown (bank 2, address 28) and the ones that are locked (bank 2, address
-- 30). The scripts write them to hide Materia and PHS at the beginning of the game, or to unlock
-- Save and PHS at the save points.
MenuAccess = {
    --- Bits of the entries.
    ENTRY = {
        ITEM = 0, MAGIC = 1, MATERIA = 2, EQUIP = 3, STATUS = 4, ORDER = 5, LIMIT = 6,
        CONFIG = 7, PHS = 8, SAVE = 9, QUIT = 10,
    },
}

--- Map of the world map module where PHS and Save stay locked: the Great Glacier.
local GLACIER_MAP = 2

--- Checks a bit of a mask.
local function mask_bit(mask, bit)
    return math.floor(mask / 2 ^ bit) % 2 == 1
end

--- Checks if an entry of the main menu is shown.
--
-- @param entry One of MenuAccess.ENTRY.
MenuAccess.is_visible = function(entry)
    local mask = Banks[2][28]
    -- The game never hides all of them: an empty mask was never set (a game started for debug).
    if entry == MenuAccess.ENTRY.QUIT or mask == 0 then return true end
    return mask_bit(mask, entry)
end

--- Checks if an entry of the main menu is locked: it is shown, but it can't be opened.
--
-- @param entry One of MenuAccess.ENTRY.
MenuAccess.is_locked = function(entry)
    local ENTRY = MenuAccess.ENTRY
    if entry == ENTRY.QUIT then return false end
    -- A bit of the story locks Item and Limit.
    if (entry == ENTRY.ITEM or entry == ENTRY.LIMIT) and get_bank_bit(11, 111, 0) == 1 then
        return true
    end
    -- The world map unlocks PHS and Save, except in the Great Glacier.
    if (entry == ENTRY.PHS or entry == ENTRY.SAVE) and world_map_module:is_active() then
        if world_map_module:get_map_id() == GLACIER_MAP then return true end
        -- Not during a dive or a scripted scene.
        return entry == ENTRY.SAVE and not world_map_module:can_save()
    end
    return mask_bit(Banks[2][30], entry)
end

--- Unlocks or locks PHS or Save. It is what the console commands enable_phs, disable_phs,
-- enable_save and disable_save run.
--
-- It lasts until a field is loaded, or a script of the field (a save point...) locks or unlocks
-- them. It has no effect on the world map, that decides it by itself. An entry the story hasn't
-- shown yet is shown when it is unlocked.
--
-- @param name "PHS" or "SAVE".
-- @param enabled True to unlock it.
-- @return Message for the console.
MenuAccess.set_enabled = function(name, enabled)
    local bit = MenuAccess.ENTRY[name]
    if mask_bit(Banks[2][30], bit) == enabled then
        Banks[2][30] = Banks[2][30] + (enabled and -1 or 1) * 2 ^ bit
    end
    if enabled and not MenuAccess.is_visible(bit) then Banks[2][28] = Banks[2][28] + 2 ^ bit end
    local message = (name == "SAVE" and "Save " or "PHS ") .. (enabled and "enabled" or "disabled") .. "."
    if world_map_module:is_active() then
        message = message .. " Not on the world map, that decides it by itself."
    end
    return message
end

--- Locks PHS and Save, as the game does when a field is loaded. The scripts of the field unlock
-- them where they can be used.
MenuAccess.lock_for_field = function()
    for _, entry in ipairs({MenuAccess.ENTRY.PHS, MenuAccess.ENTRY.SAVE}) do
        if not mask_bit(Banks[2][30], entry) then Banks[2][30] = Banks[2][30] + 2 ^ entry end
    end
end

--- Tools of the debug keys (see DebugKeys.cpp). They return the notice to show on the screen.
DebugTools = {
    --- Unlocks or locks Save, like the console commands enable_save and disable_save.
    toggle_save = function()
        return MenuAccess.set_enabled("SAVE", MenuAccess.is_locked(MenuAccess.ENTRY.SAVE))
    end,

    --- Unlocks or locks PHS, like the console commands enable_phs and disable_phs.
    toggle_phs = function()
        return MenuAccess.set_enabled("PHS", MenuAccess.is_locked(MenuAccess.ENTRY.PHS))
    end,

    --- Gives 1000 gil.
    add_gil = function()
        Inventory.add_money(1000)
        return "Gil: " .. tostring(Inventory.money)
    end,

    --- Raises one level the members of the party, with the experience they are missing for it.
    level_up_party = function()
        local levels = {}
        for slot = 1, Party.MAX do
            local id = Party[slot]
            local character = id ~= nil and Characters[id] or nil
            if character ~= nil and character.level < Characters.MAX_LEVEL then
                Characters.add_exp(id, math.max(0, Characters.exp_threshold(id, character.level) - (character.exp or 0)))
            end
            if character ~= nil then table.insert(levels, character.name .. " " .. tostring(character.level)) end
        end
        if #levels == 0 then return "No party" end
        -- The maximum HP and MP on the screen of a battle changed.
        local battle = UiContainer.BattleUi
        if battle ~= nil and battle.active == true then
            for i = 1, #battle.party do
                battle:update_near_death(Battle.TargetGroup.PARTY, i)
                battle:update_party_bars(i)
            end
        end
        return "Level: " .. table.concat(levels, ", ")
    end,
}
