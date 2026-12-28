-- When V-Gears is run, export character names.
export_character_names()

--- Helper function that changes field maps through fade in and fadeout
--
-- @param map_name The target map name.
-- @param point_name Spawn point name in the target map for the PC.
load_field_map_request = function(map_name, point_name)
    if type(map_name) == "string" and map_name ~= "" then
        -- While the field fades out its scripts go on running, as the original ones stop at the jump. A script that
        -- loops (the one that watches the triangle of the player in the hub of the Gold Saucer) would ask again with
        -- the state that the jump left, and its request would replace this one.
        if System["MapChanger"].leaving then return end
        System["MapChanger"].leaving = true
        System["MapChanger"].map_name = map_name
        System["MapChanger"].point_name = point_name
        script:request(Script.SYSTEM, "MapChanger", "ffvii_field", 0)
    end
end

--- Starts a minigame (the MINIGAME opcode), and goes on to a field when it ends.
--
-- The motorbike chase (0), the chocobo race (1) and the snowboard (2 in the story, 6 in the Gold Saucer) are implemented. The submarine (4) is implemented, and its level is Banks[13][93]. The
-- others are skipped: the game goes on as if they had been played. The scripts of the field it goes on to decide from the state of the game what
-- comes next.
--
-- @param game Number of the minigame.
-- @param map_name Field where the game goes on.
-- @param point_name Point of that field where the player is placed.
minigame = function(game, map_name, point_name)
    local played = false
    if game == 0 then
        played = Highway.play()
    elseif game == 1 then
        played = Chocobo ~= nil and Chocobo.play(Banks[2][0] == 467)
    elseif game == 2 or game == 6 then
        played = Snowboard ~= nil and Snowboard.play(game == 2)
    elseif game == 4 then
        played = Submarine ~= nil and Submarine.play(Banks[13][93])
    end
    if not played then
        print("The minigame " .. tostring(game) .. " is not available: skipping it.")
        -- Until the chocobo race exists: the one that the story requires (Banks[2][0] == 467, in the Gold
        -- Saucer) is won, so that the story goes on. The place of the player minus one is Banks[11][25].
        if game == 1 and Banks[2][0] == 467 then
            Banks[11][25] = 0
        end
    end
    load_field_map_request(map_name, point_name)
end

dispatch_menu = function(menu_id, parameter)
    menu_id = tonumber(menu_id)
    parameter = tonumber(parameter)
    if not menu_id or not parameter then
        return
    end

    if menu_id == 5 then
        ending_credits()
    elseif menu_id == 6 then
        -- It names a chocobo with the parameters from 100 on.
        name_character(parameter)
    elseif menu_id == 7 then
        Party.choose_party(parameter)
    elseif menu_id == 8 then
        open_shop(parameter)
    elseif menu_id == 9 then
        open_menu("party")
    elseif menu_id == 14 then
        open_menu("save")
    elseif menu_id == 15 then
        Party.steal_materia()
    elseif menu_id == 16 then
        Party.return_stolen_materia()
    elseif menu_id == 22 then
        Party.check_special_materia(parameter)
    elseif menu_id == 23 then
        Party.make_special_materia(parameter)
    elseif menu_id == 24 then
        Party.record_levels()
    elseif menu_id == 17 then
        Characters.unequip_materia(parameter)
    elseif menu_id == 18 then
        Characters.remove_materia(parameter)
    elseif menu_id == 19 then
        Characters.restore_materia(parameter)
    end
end

--- Makes an entity the player entity and places it where the previous map sent it to.
--
-- This is the entry point of the map (when it came from another field) or the field entry of the
-- world map. Fields that don't have a PC opcode for the player need it too, or the player would
-- stay at the origin of the field, out of its walkmesh.
--
-- @param entity_name The name of the entity that the player controls.
place_player_at_map_entry = function(entity_name)
    if System.MapChanger.point_name ~= "" then
        local point = entity_manager:get_entity_point(System.MapChanger.point_name)
        if point ~= nil then
            local x, y, z = point:get_position()
            local rotation = point:get_rotation()
            local player = entity_manager:get_entity(entity_name)
            if player ~= nil then
                player:set_position(x, y, z)
                player:set_rotation(rotation)
                player:set_solid(true)
                player:set_visible(true)
            else
                print("place_player_at_map_entry: there is no entity '" .. entity_name .. "'.")
            end
        end
    end

    entity_manager:set_player_entity(entity_name)
    local world_map_entry = System.MapChanger.world_map_entry
    if world_map_entry then
        entity_manager:place_player_at_field_entry(
            world_map_entry.x, world_map_entry.y,
            world_map_entry.triangle, world_map_entry.direction
        )
        System.MapChanger.world_map_entry = nil
    end
end

--- Assigns an entity to a playable character.
--
-- @param entity_name The entity name.
-- @param character_id Id of the character to assign.
set_entity_to_character = function(entity_name, character_id)
    if character_id == Party.get_leader() and entity_name ~= "" then
        place_player_at_map_entry(entity_name)
    end
    entity_manager:set_entity_to_character(entity_name, character_id)
    -- The model of a playable character is shown only if it is the leader of the party (the one the
    -- scripts set, see Party.get_leader). The other members are not drawn following the leader (join_party hides them too), and the scenes show
    -- their models when they need them. Models are visible by default, so the ones of the
    -- characters that are not the leader, such as Cid in mds6_1 or Aerith in mrkt2 after the
    -- first scene, have to be hidden here. With no party at all (a new game that has not set it
    -- yet) all of them are hidden, as ff7.exe does with the PC opcode (Barret in the opening of the game).
    if character_id ~= Party.get_leader() and entity_name ~= "" then
        local entity = entity_manager:get_entity(entity_name)
        if entity ~= nil then
            entity:set_visible(false)
            entity:set_solid(false)
            entity:set_talkable(false)
        end
    end
end

--- Joins the party members in the field.
--
-- @param speed Speed at which the characters join
join_party = function(speed)
    local player = entity_manager:get_player_entity()
    if (player  == nil) then
        do return end
    end
    local x, y, z = player:get_position()
    -- All the members move at the same time, and the script goes on when the last one arrives.
    local members = {}
    for c = 2, 3 do
        if Party[c] ~= nil then
            local character = entity_manager:get_entity_from_character_id(Party[c])
            --print("    Name: " .. character:get_name())
            if character ~= nil then
                members[#members + 1] = { character = character, speed = character:get_move_auto_speed() }
                character:set_solid(false)
                -- Approximated speed, good enough for now.
                -- TODO: Calculate speed based on time, as the orignal opcode.
                character:set_move_auto_speed(speed / 16)
                character:move_to_position(x, y)
            end
        end
    end
    for _, member in ipairs(members) do
        member.character:move_sync()
    end
    for _, member in ipairs(members) do
        member.character:set_move_auto_speed(member.speed)
        member.character:set_visible(false)
        member.character:set_talkable(false)
    end
end

--- Splits the party members in the field.
--
-- @param ax_addr Bank for ax, or zero if ax is specified as a literal value.
-- @param ay_addr Bank for ay, or zero if ay is specified as a literal value.
-- @param ar_addr Bank for ar, or zero if ar is specified as a literal value.
-- @param bx_addr Bank for bx, or zero if bx is specified as a literal value.
-- @param by_addr Bank for by, or zero if by is specified as a literal value.
-- @param br_addr Bank for br, or zero if by is specified as a literal value.
-- @param ax X-coordinate of the second character in the party after the split, or address for the value if ax_addr is non-zero.
-- @param ay Y-coordinate of the second character in the party after the split, or address for the value if ax_addr is non-zero.
-- @param ar Direction the second character faces after the split, or address for the value if ar_addr is non-zero.
-- @param bx X-coordinate of the third character in the party after the split, or address for the value if bx_addr is non-zero.
-- @param by Y-coordinate of the third character in the party after the split, or address for the value if bx_addr is non-zero.
-- @param br Direction the third character faces after the split, or address for the value if br_addr is non-zero.
-- @param speed Speed at which the characters split.
split_party = function(ax, ay, ar, bx, by, br, speed)
    local player = entity_manager:get_player_entity()
    local x, y, z = player:get_position()
    -- Both members come out at the same time, and the script goes on when the last one arrives.
    local members = {}
    for c = 2, 3 do
        if Party[c] ~= nil then
            local character = entity_manager:get_entity_from_character_id(Party[c])
            if character ~= nil then
                members[#members + 1] = {
                    character = character,
                    speed = character:get_move_auto_speed(),
                    rotation = (c == 2) and ar or br,
                }
                -- Approximated speed, good enough for now.
                -- TODO: Calculate speed based on time, as the orignal opcode.
                character:set_move_auto_speed(speed / 16)
                -- In theory, a member is never visible before a split, but some maps
                -- are wrong. In these cases, don't change position and move the entity
                -- from it's current position.
                character:set_position(x, y, z)
                character:set_visible(true)
                character:set_solid(false)
                if c == 2 then
                    character:move_to_position(ax, ay)
                else
                    character:move_to_position(bx, by)
                end
            end
        end
    end
    for _, member in ipairs(members) do
        member.character:move_sync()
    end
    for _, member in ipairs(members) do
        member.character:set_rotation(member.rotation)
        member.character:set_move_auto_speed(member.speed)
        member.character:set_solid(true)
        member.character:set_talkable(true)
    end
end

--- Locks or unlocks player movement and menu access.
-- @param lock True to lock, false to unlock.
player_lock = function(lock)
    entity_manager:player_lock(lock)
    MenuSettings.available = (lock == false)
end

--- Locks or unlocks the menu button (MENU2), with no effect on the player.
-- @param lock True to lock, false to unlock.
menu_lock = function(lock)
    MenuSettings.available = (lock == false)
end

--- Sets a bit variable on (1).
--
-- @param bank Memory bank (0-index, as in game).
-- @param variable Bank address (0-index, as in game).
-- @param bit Address bit (0-index, as in game).
bit_on = function(bank, variable, bit)
    BitBanks[bank][variable][bit] = 1
end

--- Sets a bit variable off (0).
--
-- @param bank Memory bank (0-index, as in game).
-- @param variable Bank address (0-index, as in game).
-- @param bit Address bit (0-index, as in game).
bit_off = function(bank, variable, bit)
    BitBanks[bank][variable][bit] = 0
end

--- Retrieves a bit variable.
--
-- @param bank Memory bank (0-index, as in game).
-- @param variable Bank address (0-index, as in game).
-- @param bit Address bit (0-index, as in game).
-- @return 1 or 0
bit = function(bank, variable, bit)
    return BitBanks[bank][variable][bit]
end

--- Stores the coordinates and walkmesh triangle in memory.
--
-- Stores the values as in the original game, without scaling.
-- @param bx Bank at which to store the X coordinate.
-- @param by Bank at which to store the Y coordinate.
-- @param bz Bank at which to store the Z coordinate.
-- @param bt Bank at which to store the triangle.
-- @param id The entity ID.
-- @param ax Address at which to store the X coordinate.
-- @param ay Address at which to store the Y coordinate.
-- @param az Address at which to store the Z coordinate.
-- @param at Address at which to store the triangle.
-- @param scale Map scale to multiply values
-- The coordinates are rounded: the walkmesh is saved with six digits, so a height of 193 units comes
-- as 192.9997 once scaled, and the scripts compare it with the exact value (blin68_1 asks for it to
-- talk to a character).
axyzi = function(bx, by, bz, bt, id, ax, ay, az, at, scale)
    store_position(entity_manager:get_entity_from_index(id), bx, by, bz, bt, ax, ay, az, at, scale)
    return 0
end

--- Stores the coordinates and walkmesh triangle of a member of the party in memory (PXYZI), as
-- axyzi does.
--
-- @param slot Slot of the party (0 is the first one).
pxyzi = function(bx, by, bz, bt, slot, ax, ay, az, at, scale)
    store_position(get_party_entity(slot), bx, by, bz, bt, ax, ay, az, at, scale)
    return 0
end

--- Stores the coordinates and walkmesh triangle of an entity, see axyzi. Nothing is stored if there
-- is no entity.
store_position = function(entity, bx, by, bz, bt, ax, ay, az, at, scale)
    if entity == nil then return end
    local x, y, z = entity:get_position()
    local t = entity:get_move_triangle_id()
    Banks[bx][ax] = math.floor(x * scale + 0.5)
    Banks[by][ay] = math.floor(y * scale + 0.5)
    Banks[bz][az] = math.floor(z * scale + 0.5)
    Banks[bt][at] = t
end

--- Gets the entity of the character in a slot of the party.
--
-- @param slot Slot of the party (0 is the first one).
-- @return The entity, nil if the slot is empty or its character has none in the field.
get_party_entity = function(slot)
    local id = Party[slot + 1]
    if id == nil then return nil end
    return entity_manager:get_entity_from_character_id(id)
end

--- Gets the entity of a member of the party for another one to move or turn towards it.
--
-- @return The entity, nil if there is none or if it is the one that asks.
local function get_other_party_entity(entity, slot)
    local target = get_party_entity(slot)
    if target == nil or target:get_name() == entity:get_name() then return nil end
    return target
end

--- Turns an entity towards a member of the party, and waits for the turn (PTURA).
--
-- @param entity Entity that turns.
-- @param slot Slot of the party (0 is the first one).
-- @param way Entity.CLOCKWISE, Entity.ANTICLOCKWISE or Entity.CLOSEST.
-- @param seconds Time the turn lasts.
turn_to_party_member = function(entity, slot, way, seconds)
    local target = get_other_party_entity(entity, slot)
    if target == nil then return end
    entity:turn_to_entity(target, way, seconds)
    entity:turn_sync()
end

--- Turns an entity towards a member of the party at once (PDIRA).
--
-- @param entity Entity that turns.
-- @param slot Slot of the party (0 is the first one).
face_party_member = function(entity, slot)
    local target = get_other_party_entity(entity, slot)
    if target ~= nil then entity:face_entity(target) end
end

--- Walks to a member of the party, and waits until the entity is there (PMOVA).
--
-- @param entity Entity that walks.
-- @param slot Slot of the party (0 is the first one).
move_to_party_member = function(entity, slot)
    local target = get_other_party_entity(entity, slot)
    if target == nil then return end
    entity:move_to_entity(target)
    entity:move_sync()
end

--- Stores the direction of an entity (GETDIR), from 0 to 255 as in the original game.
--
-- @param bank Bank of the destination.
-- @param address Address of the destination.
-- @param id Index of the entity in the field.
getdir = function(bank, address, id)
    store_direction(entity_manager:get_entity_from_index(id), bank, address)
end

--- Stores the direction of a member of the party (PGTDR), as getdir does.
--
-- @param slot Slot of the party (0 is the first one).
pgtdr = function(bank, address, slot)
    store_direction(get_party_entity(slot), bank, address)
end

--- Stores the direction of an entity, see getdir. Nothing is stored if there is no entity.
store_direction = function(entity, bank, address)
    if entity == nil then return end
    Banks[bank][address] = math.floor(entity:get_rotation() * 256 / 360 + 0.5) % 256
end

--- Gets the character in a slot of the party (GETPC).
--
-- @param slot Slot of the party. From 3 on, the same number is returned, as ff7.exe does.
-- @return ID of the character, 255 if the slot is empty.
get_party_character = function(slot)
    if slot >= 3 then return slot end
    return Party[slot + 1] or 255
end

--- Adds HP or MP to a member of the party, up to the maximum and down to 0.
local function change_party_points(slot, points, amount)
    local id = Party[slot + 1]
    if id == nil or Characters[id] == nil then return end
    local value = Characters[id].stats[points]
    value.current = math.max(0, math.min(value.max or value.base, value.current + amount))
end

--- Adds HP to a member of the party (HPU, and HPD with a negative amount).
--
-- @param slot Slot of the party (0 is the first one).
-- @param amount HP to add.
change_party_hp = function(slot, amount)
    change_party_points(slot, "hp", amount)
end

--- Adds MP to a member of the party (MPU, and MPD with a negative amount).
--
-- @param slot Slot of the party (0 is the first one).
-- @param amount MP to add.
change_party_mp = function(slot, amount)
    change_party_points(slot, "mp", amount)
end

--- Gives all their HP and MP to the members of the party (HMPMAX).
restore_party = function()
    for slot = 0, 2 do
        change_party_hp(slot, 65535)
        change_party_mp(slot, 65535)
    end
end

--- Reads a word of the variables as a signed number, as the field opcodes do with the positions
-- and the offsets: 65504 is -32.
--
-- @param value The value of the variable.
-- @return The value, from -32768 to 32767.
signed_word = function(value)
    value = value % 65536
    if value >= 32768 then return value - 65536 end
    return value
end

--- Calculates SIN or COS as the field opcodes do: (value * multiplier + addition) / 4096, with the
-- value from -4096 to 4096 and 4096 units in a turn. The operands are signed words.
local function field_trigonometry(trigonometry, angle, multiplier, addition)
    local function signed(value)
        value = value % 65536
        if value >= 32768 then return value - 65536 end
        return value
    end
    local value = trigonometry(math.rad(signed(angle) * 360 / 4096)) * 4096
    -- Truncated towards zero, as ff7.exe does.
    if value < 0 then value = math.ceil(value) else value = math.floor(value) end
    return math.floor((value * signed(multiplier) + signed(addition)) / 4096)
end

--- Sine of an angle (SIN), see field_trigonometry.
field_sin = function(angle, multiplier, addition)
    return field_trigonometry(math.sin, angle, multiplier, addition)
end

--- Cosine of an angle (COS), see field_trigonometry.
field_cos = function(angle, multiplier, addition)
    return field_trigonometry(math.cos, angle, multiplier, addition)
end

--- Ends the game (GAMEOVER). The script that calls it doesn't go on: the game over screen
-- unloads the field once the screen is black, which ends it.
game_over = function()
    player_lock(true)
    UiContainer.GameOver.from_field = true
    script:request(Script.UI, "GameOver", "show", 0)
    while true do script:wait(1) end
end

--- Stores the X and Y position of an entity in two variables.
--
-- @param bx Bank for X.
-- @param by Bank for Y.
-- @param id Index of the entity in the field.
-- @param ax Address at which to store the X coordinate.
-- @param ay Address at which to store the Y coordinate.
-- @param scale Map scale to multiply values
getaxy = function(bx, by, id, ax, ay, scale)
    local entity = entity_manager:get_entity_from_index(id)
    if entity == nil then
        do return end
    end
    local x, y = entity:get_position()
    Banks[bx][ax] = math.floor(x * scale + 0.5)
    Banks[by][ay] = math.floor(y * scale + 0.5)
    return 0
end

--- Shows the ending credits.
ending_credits = function()
    -- TODO: Implement. Probably in a looooong loooong time.
end

--- Displays a window where a name can be assigned to a character.
--
-- @param id ID of the character to name. 100 or more to name a chocobo, as the field menu does.
name_character = function(id)
    local chocobo = id >= UiContainer.NameMenu.CHOCOBO
    if not chocobo and Characters[id] == nil then
        print("Tried to rename invalid character with ID " .. tostring(id))
        return 0
    end
    -- Cait Sith and Vincent get their data before they are named.
    if not chocobo then Characters.load_recruit_record(id) end
    -- The button that talked to the character is down: wait for it, or it would act in the menu.
    while entity_manager:is_key_on(32 + 64) do script:wait(0) end
    UiContainer.NameMenu.id_character = chocobo and UiContainer.NameMenu.CHOCOBO or id
    script:request_end_sync(Script.UI, "NameMenu", "show", 0)
    while UiContainer.current_menu == "name" do script:wait(0) end
    while entity_manager:is_key_on(32 + 64) do script:wait(0) end
end

--- Displays a window where a name can be assigned to a chocobo. The name is left in the field
-- variables (bank 11, addresses 0 to 6), from where the scripts copy it.
name_chocobo = function()
    name_character(UiContainer.NameMenu.CHOCOBO)
end

--- Automatically opens a menu.
--
-- @param menu The name of the menu.
open_menu = function(menu)
    if menu == "party" then
        -- The button that asked for the menu is still down: wait for it, or it would close the menu.
        while entity_manager:is_key_on(16 + 64) do script:wait(0) end
        script:request_end_sync(Script.UI, "MainMenu", "show", 0)
        while ui_manager:get_widget("MainMenu"):is_visible() do script:wait(0) end
        -- The same with the button that closed it: the script would see it as a new request.
        while entity_manager:is_key_on(16 + 64) do script:wait(0) end
    elseif menu == "save" then
        -- The button that asked for the menu (a script may read it) is down: wait for it.
        while entity_manager:is_key_on(32 + 64) do script:wait(0) end
        UiContainer.SaveMenu.operation = "save"
        UiContainer.SaveMenu.standalone = true
        script:request_end_sync(Script.UI, "SaveMenu", "show", 0)
        while UiContainer.current_menu == "save" do script:wait(0) end
        while entity_manager:is_key_on(32 + 64) do script:wait(0) end
    end
end

--- Opens a shop.
--
-- @param id Shop ID.
open_shop = function(id)
    -- The button that talked to the shop (a script may read it) is down: wait for it, or it would
    -- act in the menu.
    while entity_manager:is_key_on(32 + 64) do script:wait(0) end
    UiContainer.ShopMenu.shop_id = tonumber(id)
    script:request_end_sync(Script.UI, "ShopMenu", "show", 0)
    while UiContainer.current_menu == "shop" do script:wait(0) end
    while entity_manager:is_key_on(32 + 64) do script:wait(0) end
end

--- Plays one of the tracks assigned to the field.
--
-- @param id ID of the track in the field.
play_map_music = function(id)
    if music_locked then return end
    local track_id = audio_manager:get_track_id(id)
    -- A track of the field with no music (-1, an empty AKAO frame of the field file) is silence: the
    -- scenes use it between two tracks, and some fields (trackin) have no music at all.
    if track_id ~= -1 then
        audio_manager:play_music(tostring(track_id))
    else
        audio_manager:stop_music()
    end
end

--- Changes the music of the field to one of its tracks (CMUSC).
--
-- ff7.exe passes the track to the AKAO operation the script gives (0x613b13), with a time. The
-- fields use two: 0x14 plays the track at once (the jingle of the inns, which here is played once,
-- so the script that waits for the music to end, CHMST, goes on), and 0x18 changes the music with a
-- fade that lasts the time, in frames (see AudioManager::ScriptChangeMusic).
--
-- @param id ID of the track in the field.
-- @param operation AKAO operation: 0x10 or 0x14 play, 0x18 or 0x19 change with a fade.
-- @param time Frames the fade lasts, at 60 per second.
change_map_music = function(id, operation, time)
    if music_locked then return end
    local track_id = audio_manager:get_track_id(id)
    -- A track with no music is silence (see play_map_music).
    if track_id == -1 then
        audio_manager:stop_music()
        return
    end
    if operation == 0x18 or operation == 0x19 then
        audio_manager:change_music(tostring(track_id), time / 60)
    else
        audio_manager:play_music_once(tostring(track_id))
    end
end

--- Changes the animation the player's entity stands, walks or runs with (CCANM).
--
-- ff7.exe gives it to the entity the player controls, whichever one runs the opcode.
--
-- @param kind "stand", "walk" or "run".
-- @param animation Name of the animation.
set_player_move_animation = function(kind, animation)
    local player = entity_manager:get_player_entity()
    if player == nil then return end
    if kind == "stand" then player:set_stand_animation(animation)
    elseif kind == "walk" then player:set_walk_animation(animation)
    else player:set_run_animation(animation) end
end

--- Plays a sound of the field in a channel.
--
-- @param channel Channel, from 1 to 5.
-- @param pan Side it comes from, from 0 (left) to 127 (right).
-- @param sound Number of the sound as the scripts give it, 0 to stop the channel.
field_sound = function(channel, pan, sound)
    if sound == 0 then
        audio_manager:stop_channel(channel)
    else
        -- ff7.exe plays the sound before the number that it is given (0x73b320), and the
        -- sounds are named from 0.
        audio_manager:play_channel_sound(tostring(sound - 1), channel, pan)
    end
end

--- Plays up to four sounds of the field at once, in the channels 1 to 4 (SOUND and AKAO).
--
-- @param pan Side they come from, see field_sound.
field_sounds = function(pan, first, second, third, fourth)
    field_sound(1, pan, first)
    if second ~= nil then field_sound(2, pan, second) end
    -- ff7.exe leaves the last two channels alone when they have no sound.
    if third ~= nil and third ~= 0 then field_sound(3, pan, third) end
    if fourth ~= nil and fourth ~= 0 then field_sound(4, pan, fourth) end
end

--- Reads a number from 0 to 255 as a signed byte.
signed_byte = function(value)
    value = value % 256
    if value >= 128 then return value - 256 end
    return value
end

--- Indicates that a script has locked the music of the field (MULCK).
music_locked = false

--- Locks or unlocks the changes of music of the field. Loading a field unlocks them.
--
-- @param lock True to lock them.
music_lock = function(lock)
    music_locked = lock
end

--- Sets the music the field goes on with after the next battle (FMUSC).
--
-- @param id ID of the track in the field.
set_resume_music = function(id)
    if music_locked then return end
    local track_id = audio_manager:get_track_id(id)
    if track_id ~= -1 then audio_manager:set_resume_music(tostring(track_id)) end
end

--- Scrolls the camera to a member of the party (SCRLP).
--
-- @param slot Slot of the party (0 is the first one).
-- @param mode Type of the scroll, see Background2D.
-- @param seconds Time the scroll lasts.
scroll_to_party_member = function(slot, mode, seconds)
    local entity = get_party_entity(slot)
    if entity ~= nil then background2d:scroll_to_entity(entity, mode, seconds) end
end

--- Changes the colour of a corner of the windows (SWCOL).
--
-- @param corner Corner as ff7.exe counts them: top left, top right, bottom left and bottom right.
set_window_colour = function(corner, red, green, blue)
    -- The settings have the bottom corners the other way round.
    local index = ({1, 2, 4, 3})[corner + 1]
    if index == nil then return end
    MenuSettings.config.window_colours[index] = {red, green, blue}
    UiContainer.ConfigMenu:apply_window_colours()
end

--- Sets the map name
--
-- It's not set from a literal text, but from a dialog identifier.
--
-- @param text_id ID of the dialog text that holds the map name.
set_map_name = function(text_id)
    dialog:set_map_name(text_id)
    System["MapChanger"].location_name = dialog:get_map_name()
end

--- Sets the speed of the messages of the fields (SMSPD).
--
-- @param speed The value of the opcode, from 0 to 255. The higher, the faster.
set_field_message_speed = function(speed)
    MenuSettings.config.field_message = math.floor((255 - speed) * 10 / 255 + 0.5)
    dialog:set_message_speed(255 - speed)
end

--- Gets the speed of the messages of the fields (GMSPD), as set_field_message_speed takes it.
--
-- @return A value from 0 to 255.
get_field_message_speed = function()
    return 255 - math.floor(MenuSettings.config.field_message * 255 / 10)
end

--- Gives the party one of each materia (FLMAT).
fill_materia = function()
    for id = 0, 79 do
        if Game.Materia[id] ~= nil then Materia.add(id) end
    end
end

--- Gives the party 99 of each item, weapon, armor and accessory (FLITM).
fill_items = function()
    for id = 0, MAX_INVENTORY_SLOTS - 1 do
        if Game.Items[id] ~= nil then Inventory.add_item(id, 99) end
    end
end

--- Removes all the items, weapons, armors and accessories of the party (CLITM).
clear_items = function()
    for slot = 1, MAX_INVENTORY_SLOTS do Inventory[slot] = nil end
end

--- Sets the name of a character to a text of the field (SPCNM).
--
-- @param id ID of the character.
-- @param text_id ID of the text.
set_character_name = function(id, text_id)
    if Characters[id] == nil then
        print("Tried to rename invalid character with ID " .. tostring(id))
        return
    end
    Characters[id].name = text_manager:get_dialog_text(text_id)
    export_character_names()
end

--- Resets the variables of the game, as RSGLB does: the saved banks, the party, which is left with
-- Cloud alone, the entries of the menu and the clocks.
reset_game_variables = function()
    for _, bank in ipairs({1, 2, 3, 4, 7, 11, 12, 13, 14, 15}) do
        for address = 0, Banks.SIZE do
            Banks[bank][address] = 0
            if BitBanks[bank] ~= nil and BitBanks[bank][address] ~= nil then
                for bit = 0, 7 do BitBanks[bank][address][bit] = 0 end
            end
        end
    end
    set_party(0, nil, nil)
    for id = 0, 8 do
        if Characters[id] ~= nil then set_character_enable(id, id == 0) end
    end
    -- All the entries of the menu are shown. The other value is set by ff7.exe too, and what it is
    -- for is not known.
    Banks[2][28] = 65535
    Banks[13][104] = 255
    timer:set_play_time(0)
    timer:set_timer(0)
    Battle.set_lock(false)
    movie_player:set_lock(false)
    music_lock(false)
end

--- Shows a choice dialog and stores the result in the selected bank address.
--
-- @param window_id ID of the window to show the dialog in.
-- @param message_id ID of the text to show in the window.
-- @param first First selectable line.
-- @param last Last selectable line.
-- @param bank Data bank to store the selected line in.
-- @param address Addres of the bank at which to store the selected line in.

dialog_ask = function(window_id, message_id, first, last, bank, address)
    dialog:set_clickable(window_id, true)
    dialog:set_cursor(window_id, first, last)
    dialog:dialog_set_text(window_id, message_id)
    -- A dialog with no text is not shown, and nothing is chosen.
    if dialog:is_closed(window_id) then return end
    dialog:dialog_wait_for_close(window_id)
    -- If the script closes the window before the player chooses (the timed choices of the soldiers of
    -- the bridge of sector 8), the variable keeps the value that the script set before the question,
    -- which is the line of the option that is taken by default.
    local selected = dialog:get_cursor(window_id)
    if selected >= 0 then Banks[bank][address] = selected end
end

--- Utility to change fields and enter battles.
System["MapChanger"] = {

    --- ID of the map to change to.
    map_name = "",

    --- Point of the map to change to.
    point_name = "",

    world_map_entry = nil,

    --- True from the request of a change until the field has faded out: the requests of the field that goes away are ignored.
    leaving = false,

    --- ID of the current field.
    current_map_name = "",

    --- Location name, to display in the main menu and in save slots.
    location_name = "",

    --- Jumps to a new map.
    ffvii_field = function(self)
        -- A field can ask for another change while this one is still in the fade in (Cosmo Canyon's first visit:
        -- its entrance field sends the player to the village and back); the request is made while this script
        -- runs, so it has to go on here until nothing is asked for.
        while self.map_name ~= "" do
            local target = self.map_name
            player_lock(true) -- disable menu and pc movement while load map
            script:request_end_sync(Script.UI, "Fade", "fade_out", 0)
            self.leaving = false
            -- The fields go to the world map as "wm<n>", n being the FIELD.TBL record of the exit.
            local world_record = tonumber(string.match(target, "^wm(%d+)$"))
            if world_record then
                enter_world_map(world_record, self.point_name)
            else
                MenuAccess.lock_for_field()
                Battle.set_lock(false)
                music_lock(false)
                -- The map jumps (MPJPO) are on in every field until its script turns them off. The jail
                -- fields of Corel turn them off at start and the next field must not inherit it.
                Data.DisableGateways = false
                map(target)
            end
            player_lock(false) -- enable menu and pc movement after load map
            self.current_map_name = target
            -- A field can ask for another change as soon as it starts (blin60_1 goes on to
            -- blin60_2 at once). That request must not be erased here.
            if self.map_name == target then self.map_name = "" end
            script:request_end_sync(Script.UI, "Fade", "fade_in", 0)
        end
        self.leaving = false
        return 0
    end,
    
    

    --- Starts a battle.
    --
    -- @todo Implement.
    ffvii_battle = function(self)
        if self.map_name ~= "" then
            player_lock(true) -- disable menu and pc movement while load map
            script:request_end_sync(Script.UI, "Fade", "fade_out", 0)
            map(self.map_name)
            -- load battle ui
            -- load player entity
            --self.map_name = ""
            script:request_end_sync(Script.UI, "Fade", "fade_in", 0)
        end

        return 0
    end,
}


--- Runs a script of the entity of a character (the PREQ, PRQSW and PRQEW opcodes).
--
-- @param character Slot of the party (0 is the leader), not the ID of a character: the scripts of a
-- scene with another party (Aerith leading the party, for example) ask for the slot, and the
-- request goes to the entity of the character that is in it (the one given with the PC opcode).
-- @param script_name Name of the script function.
-- @param priority Priority of the script.
-- @param mode "request" does not wait, "start_sync" waits for the script to start and "end_sync" for
-- it to end.
party_request = function(character, script_name, priority, mode)
    local character_id = Party[character + 1]
    local entity = character_id ~= nil and entity_manager:get_entity_from_character_id(character_id) or nil
    if entity == nil then
        print("party_request: there is no entity for the party slot " .. tostring(character) .. ".")
        return
    end
    local name = entity:get_name()
    if mode == "start_sync" then
        script:request_start_sync(Script.ENTITY, name, script_name, priority)
    elseif mode == "end_sync" then
        script:request_end_sync(Script.ENTITY, name, script_name, priority)
    else
        script:request(Script.ENTITY, name, script_name, priority)
    end
end
