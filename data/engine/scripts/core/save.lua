--- Generates a control key for savegames.
--
-- It's a random character string, used to differenciate savegames.
generate_control_key = function()
    ControlKey = ""
    for i = 1, 8 do
        ControlKey = ControlKey .. string.char(math.random(97, 97 + 25))
    end
end

--- Gets the position of a key item in the savegame.
--
-- The key item 0 goes after the rest: they were already saved one position before their ID, and the
-- savegames made then have to keep working.
--
-- @param id ID of the key item (0 to MAX_KEY_SLOTS).
local function key_item_slot(id)
    return id == 0 and MAX_KEY_SLOTS or id - 1
end

--- Saves the game.
--
-- @param slot The slot to save at (0-15).
-- @param force If false, exisiting game data will not be overwritten if control keys are different.
save_game = function(slot, force)
    -- Only the slots that have something are written below, so what the savemap had before has to
    -- be removed: used items, unequipped materia...
    savemap_manager:clear_contents()
    savemap_manager:set_control_key(ControlKey)
    -- Settings of the config menu, and the colours of the windows.
    UiContainer.ConfigMenu:save_settings()
    savemap_manager:set_money(Inventory.money)
    savemap_manager:set_game_time(math.floor(timer:get_play_time()))
    savemap_manager:set_countdown_time(Timer.time)
    for id = 0, MAX_KEY_SLOTS do
        savemap_manager:set_key_item(key_item_slot(id), Inventory.key[id] == true)
    end
    savemap_manager:set_party(Party[1] or -1, Party[2] or -1, Party[3] or -1)
    -- The leader of the field is not always the first member of the party.
    savemap_manager:set_setting("field_leader", Party.get_leader() or -1)
    savemap_manager:set_setting("disk", Disk)
    for i = 1, MAX_INVENTORY_SLOTS do
        if Inventory[i] ~= nil then
            savemap_manager:set_item(i - 1, Inventory[i].item, Inventory[i].quantity)
        end
    end
    for i = 1, MAX_MATERIA_SLOTS do
        if Materia[i] ~= nil then
            savemap_manager:set_materia(i - 1, Materia[i].id, Materia[i].ap)
            if Materia[i].id == Materia.ENEMY_SKILL_ID then
                for s = 1, 24 do
                    if Materia[i].skills[s] == true then
                        savemap_manager:set_e_skill_materia(i - 1, s - 1, true)
                    end
                end
            end
        end
    end
    -- All the positions are written, to remove what the savemap had before.
    for i = 1, MAX_STOLEN_MATERIA do
        local materia = MateriaStash[i]
        savemap_manager:set_materia_stash(i - 1, materia ~= nil and materia.id or -1, materia ~= nil and materia.ap or 0)
        if materia ~= nil and materia.id == Materia.ENEMY_SKILL_ID then
            for s = 1, 24 do
                if materia.skills ~= nil and materia.skills[s] == true then
                    savemap_manager:set_e_skill_materia_stash(i - 1, s - 1, true)
                end
            end
        end
    end
    if world_map_module:is_active() then
        WorldSave.save()
    else
        WorldSave.write_kept()
        local player = entity_manager:get_player_entity()
        local x, y, z = player:get_position()
        savemap_manager:set_location(x, y, z, player:get_move_triangle_id(), player:get_rotation(), System["MapChanger"].current_map_name, System["MapChanger"].location_name) -- TODO Actual data
    end
    -- Only the characters 0 to 8: young Cloud (9) and Sephiroth (10) of the flashbacks are the slots of Cait Sith (6)
    -- and Vincent (7), and Characters[9] and Characters[10] are the same tables.
    for i = 0, 8 do
        if Characters[i] ~= nil and Characters[i].char_id ~= nil then
            local c = Characters[i]
            savemap_manager:set_character_info(i, c.char_id, c.name, c.enabled, c.locked, c.level, c.kills, c.back_row, c.exp, c.exp_to_next, c.limit.current, c.limit.bar, c.weapon.id, c.armor.id, c.accessory or -1)
            savemap_manager:set_character_stat(i, 0, c.stats.str.base, c.stats.str.bonus)
            savemap_manager:set_character_stat(i, 1, c.stats.vit.base, c.stats.vit.bonus)
            savemap_manager:set_character_stat(i, 2, c.stats.mag.base, c.stats.mag.bonus)
            savemap_manager:set_character_stat(i, 3, c.stats.spr.base, c.stats.spr.bonus)
            savemap_manager:set_character_stat(i, 4, c.stats.dex.base, c.stats.dex.bonus)
            savemap_manager:set_character_stat(i, 5, c.stats.lck.base, c.stats.lck.bonus)
            savemap_manager:set_character_stat(i, 6, c.stats.hp.base, c.stats.hp.current)
            savemap_manager:set_character_stat(i, 7, c.stats.mp.base, c.stats.mp.current)
            for l = 1, 4 do
                savemap_manager:set_character_limit_learned(i, l - 1, 0, c.limit.learned[l][1], c.limit.uses[l])
                savemap_manager:set_character_limit_learned(i, l - 1, 1, c.limit.learned[l][2], c.limit.uses[l])
            end
            for m = 0, 7 do
                for _, part in ipairs({"weapon", "armor"}) do
                    local is_weapon = (part == "weapon")
                    local materia = c[part].materia[m]
                    if materia ~= nil then
                        savemap_manager:set_character_materia(i, is_weapon, m, materia.id, materia.ap)
                        if materia.id == Materia.ENEMY_SKILL_ID then
                            for s = 1, 24 do
                                if materia.skills[s] == true then
                                    savemap_manager:set_character_e_skill_materia(i, is_weapon, m, s - 1, true)
                                end
                            end
                        end
                    end
                end
            end
            -- TODO: Character statuses
        end
    end
    for b = 0, Banks.COUNT do
        for a = 0, Banks.SIZE do
            if (Banks[b] ~= nil and Banks[b][a] ~= nil and Banks[b][a] ~= 0) then
                savemap_manager:set_data(b, a, tonumber(Banks[b][a]))
            end

        end
    end
    savemap_manager:save(slot, force or true)
end

--- Loads the characters from a saved game. Everything save_game saves of them.
--
-- The characters that already exist are updated in place, so the data that isn't saved stays.
--
-- @param slot The slot to load (0-15).
local function load_characters(slot)
    -- The savemap has room for 11 characters, but the entries 9 and 10 are not read: the guests of the flashbacks are in the
    -- slots of Cait Sith (6) and Vincent (7), and Characters[9] and Characters[10] are the same tables, so the entries that
    -- the games saved before kept for them (young Cloud and Sephiroth) overwrote the data of Cait Sith and Vincent.
    for c = 0, 8 do
        if savemap_manager:get_slot_character_char_id(slot, c) ~= -1 then
            local character = Characters[c] or {}
            Characters[c] = character
            character.char_id = savemap_manager:get_slot_character_char_id(slot, c)
            character.name = savemap_manager:get_slot_character_name(slot, c)
            character.level = savemap_manager:get_slot_character_level(slot, c)
            -- A slot that still holds a guest of the flashbacks isn't in the PHS: games saved
            -- before had Cait Sith and Vincent enabled after the flashback.
            character.enabled = character.char_id ~= 9 and character.char_id ~= 10
              and savemap_manager:is_slot_character_enabled(slot, c)
            character.locked = savemap_manager:is_slot_character_locked(slot, c)
            character.kills = savemap_manager:get_slot_character_kills(slot, c)
            character.back_row = savemap_manager:is_slot_character_back_row(slot, c)
            character.exp = savemap_manager:get_slot_character_exp(slot, c)
            character.exp_to_next = savemap_manager:get_slot_character_exp_to_next(slot, c)

            -- Stats: strength, vitality, magic, spirit, dexterity and luck, then HP and MP.
            character.stats = character.stats or {}
            local stat_names = { "str", "vit", "mag", "spr", "dex", "lck" }
            for index, name in ipairs(stat_names) do
                character.stats[name] = {
                    base = savemap_manager:get_slot_character_stat_base(slot, c, index - 1),
                    bonus = savemap_manager:get_slot_character_stat_extra(slot, c, index - 1),
                    total = 0,
                }
            end
            -- For HP and MP the "extra" value is the current one. The maximum is calculated.
            character.stats.hp = {
                current = savemap_manager:get_slot_character_stat_extra(slot, c, 6),
                base = savemap_manager:get_slot_character_stat_base(slot, c, 6),
                max = 65535,
            }
            character.stats.mp = {
                current = savemap_manager:get_slot_character_stat_extra(slot, c, 7),
                base = savemap_manager:get_slot_character_stat_base(slot, c, 7),
                max = 65535,
            }

            -- Limit breaks. Levels are 0-3 in the savemap, and 1-4 in the game.
            character.limit = {
                current = savemap_manager:get_slot_character_limit_level(slot, c),
                bar = savemap_manager:get_slot_character_limit_bar(slot, c),
                learned = {},
                uses = {},
            }
            for l = 1, 4 do
                character.limit.learned[l] = {
                    [1] = savemap_manager:is_slot_character_limit_learned(slot, c, l - 1, 0),
                    [2] = savemap_manager:is_slot_character_limit_learned(slot, c, l - 1, 1),
                }
                character.limit.uses[l] = savemap_manager:get_slot_character_limit_uses(slot, c, l - 1)
            end

            -- Equipment and its materia (slots 0-7).
            local accessory = savemap_manager:get_slot_character_accessory_id(slot, c)
            character.accessory = (accessory >= 0) and accessory or nil
            character.weapon = { id = savemap_manager:get_slot_character_weapon_id(slot, c), materia = {} }
            character.armor = { id = savemap_manager:get_slot_character_armor_id(slot, c), materia = {} }
            for _, part in ipairs({ "weapon", "armor" }) do
                local is_weapon = (part == "weapon")
                for m = 0, 7 do
                    local id = savemap_manager:get_slot_character_materia_id(slot, c, is_weapon, m)
                    if id >= 0 then
                        local materia = { id = id, ap = savemap_manager:get_slot_character_materia_ap(slot, c, is_weapon, m) }
                        if id == Materia.ENEMY_SKILL_ID then
                            materia.ap = 0
                            materia.skills = {}
                            for s = 1, 24 do
                                materia.skills[s] = savemap_manager:get_slot_character_materia_e_skill_learned(slot, c, is_weapon, m, s - 1)
                            end
                        end
                        character[part].materia[m] = materia
                    end
                end
            end

            -- TODO: Status
            character.status = {}
            Characters.recalculate_stats(c)
        end
    end
end

--- Loads a game.
--
-- It loads everything save_game saves, and then goes to the field or the world map where the game was
-- saved.
--
-- @param slot The slot to load (0-15).
load_game = function(slot)
    -- The game that was loaded keeps the control key of its slot, so it can be saved there again
    -- without being taken for another playthrough.
    ControlKey = savemap_manager:get_slot_control_key(slot)
    -- Where the vehicles of the world map were left.
    WorldSave.read_kept(slot)
    -- Populate banks
    for b = 0, Banks.COUNT do
        for a = 0, Banks.SIZE do
            Banks[b][a] = savemap_manager:get_slot_data(slot, b, a)
        end
    end
    -- Settings of the config menu, and the colours of the windows.
    UiContainer.ConfigMenu:load_settings(slot)
    Inventory.money = savemap_manager:get_slot_money(slot)
    timer:set_play_time(savemap_manager:get_slot_game_time(slot))
    Timer.set(savemap_manager:get_slot_countdown_time(slot))
    for p = 1, 3 do
        Party[p] = savemap_manager:get_slot_party_member(slot, p - 1)
        if Party[p] == -1 then
            Party[p] = nil
        end
    end
    -- Games saved before the leader was saved have the first member as leader.
    Party.leader = nil
    if savemap_manager:is_slot_setting_set(slot, "field_leader") then
        local leader = savemap_manager:get_slot_setting(slot, "field_leader")
        if leader >= 0 then Party.leader = leader end
    end
    -- The disk that the game was in, for the videos. The games saved before it was saved are in the first one.
    set_disk(savemap_manager:is_slot_setting_set(slot, "disk") and savemap_manager:get_slot_setting(slot, "disk") or 1)
    -- The battles and dialogs read the party from the text manager.
    export_party_members()
    -- The inventory and the materia are 1-based in the game, and 0-based in the savemap.
    for i = 1, MAX_INVENTORY_SLOTS do
        local quantity = savemap_manager:get_slot_item_at_pos_qty(slot, i - 1)
        if quantity > 0 then
            Inventory[i] = {
                item = savemap_manager:get_slot_item_at_pos_id(slot, i - 1),
                quantity = quantity,
            }
        else
            Inventory[i] = nil
        end
    end
    for i = 1, MAX_MATERIA_SLOTS do
        local id = savemap_manager:get_slot_materia_at_pos_id(slot, i - 1)
        if id >= 0 then
            Materia[i] = { id = id, ap = savemap_manager:get_slot_materia_at_pos_ap(slot, i - 1) }
            if id == Materia.ENEMY_SKILL_ID then
                Materia[i].ap = 0
                Materia[i].skills = {}
                for s = 1, 24 do
                    Materia[i].skills[s] = savemap_manager:is_slot_materia_at_pos_e_skill_learned(slot, i - 1, s - 1)
                end
            end
        else
            Materia[i] = nil
        end
    end
    MateriaStash = {}
    for i = 1, MAX_STOLEN_MATERIA do
        local id = savemap_manager:get_slot_stash_at_pos_id(slot, i - 1)
        if id >= 0 then
            local materia = {id = id, ap = savemap_manager:get_slot_stash_at_pos_ap(slot, i - 1)}
            if id == Materia.ENEMY_SKILL_ID then
                materia.ap = 0
                materia.skills = {}
                for s = 1, 24 do
                    materia.skills[s] = savemap_manager:is_slot_stash_at_pos_e_skill_learned(slot, i - 1, s - 1)
                end
            end
            MateriaStash[#MateriaStash + 1] = materia
        end
    end
    for id = 0, MAX_KEY_SLOTS do
        -- The banks, already loaded, hold the key items: the saved ones are only added to them
        -- (the savegames made before the key items were bits had them here).
        if savemap_manager:get_slot_key_item(slot, key_item_slot(id)) then Inventory.key[id] = true end
    end
    load_characters(slot)
    export_character_names()
    -- TODO: Location
    -- TODO: Update character stats

    if WorldSave.is_world_slot(slot) then
        System["MapChanger"].location_name = savemap_manager:get_slot_location_name(slot)
        System["MapChanger"].current_map_name = ""
        WorldSave.load(slot)
        return
    end

    console("camera_free false")
    System["MapChanger"].leaving = false -- a game that is loaded is not a field that goes away
    load_field_map_request(savemap_manager:get_slot_location_field(slot), "")
    System["MapChanger"].location_name = savemap_manager:get_slot_location_name(slot)
    System["MapChanger"].current_map_name = savemap_manager:get_slot_location_field(slot)
    -- TODO: For now, assume the PC is Cloub, but it must be saved.
    local player = nil
    while player == nil do
        entity_manager:set_player_entity("Cloud")
        player = entity_manager:get_player_entity()
        script:wait(0)
    end
    -- The scripts of the field give the control to another entity when the leader is not Cloud (the
    -- dressed Cloud of Wall Market) in the frames after it is loaded, so the player is the one it
    -- has now. With the first one, the position and the camera went to the hidden Cloud.
    script:wait(0.2)
    player = entity_manager:get_player_entity()
    --local player = entity_manager:get_entity("Cloud")
    if player ~= nil then
        -- The scripts the field started when it was loaded (the player climbing in, walking from the
        -- entrance) are for a player that comes from another field: they would take it away from the
        -- place where the game was saved as soon as it moves.
        script:stop_entity_scripts(player:get_name())
        player:stop_movement()
        player:set_default_animation("Idle")
        player:play_animation_keep("Idle")
        entity_manager:player_lock(false)
        menu_lock(false)
        player:set_position(savemap_manager:get_slot_location_x(slot), savemap_manager:get_slot_location_y(slot), savemap_manager:get_slot_location_z(slot))
        player:set_move_triangle_id(savemap_manager:get_slot_location_triangle(slot))
        player:set_rotation(savemap_manager:get_slot_location_angle(slot))
        background2d:autoscroll_to_entity(player)
        local x, y, z = player:get_position()
    end
    MenuSettings.pause_available = true
end
