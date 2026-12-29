--[[
Events of the world map: runs the functions of the decompiled scripts (wm0.lua, wm2.lua and wm3.lua)
that wait, show windows and move entities, the way the script machine of ff7.exe does it:

  - There is a "thread" for the system and one for each entity that the init of the map creates.
  - A thread runs one function at a time. Another one interrupts it if its priority is higher (or if
    both are the highest), and the interrupted one goes on when that one ends. Functions 0 to 2 of an
    entity have priority 0, 3 has 1, 4 has 2 and the rest 3 (0x759FE1 and 0x75A1C4 of ff7.exe).
  - Scripts run functions of other entities (CallFunction) and wait for them (WaitForFunction).
  - A frame of the scripts is a Wait (see WorldMapSettings.scene_fps).

The functions of an entity that the game starts: 0 when it is created, 2 all the time, 3 when
another one touches it, 4 when the player presses the button next to it (the scripts of the vehicles
board them there, with EnterVehicle) and 5 after the player gets off. Not all of them are started:
see WorldEvents.init_types, WorldEvents.loop_types and WorldEvents.entity_loops, and 3 never is.

A script that starts a battle (TriggerBattle) ends all the events, like in the original, which loads the
world map again after the battle. WorldEvents.battle_ended starts them again.

The placement of the entities when the map starts is not done here, but in world_vm.lua.
]]

WorldEvents = WorldEvents or {}

--- Types of entity whose init (function 0) is run: Cloud, Tifa and Cid, the Chocobo, the Tiny Bronco,
-- the Buggy and the submarine, which show the instructions the first time, and the weapons, which choose
-- where they are, how high and what they show. The one of the Highwind has the scenes of the Diamond
-- Weapon and of the death of the Ultimate Weapon. The ones of other types are scenes that can't run yet.
WorldEvents.init_types = {
    [0] = true, [1] = true, [2] = true, [3] = true, [4] = true, [5] = true, [6] = true, [13] = true,
    [10] = true, [11] = true, [29] = true, [30] = true,
}

--- Types of entity that their init places (the other ones are placed by world_vm.lua).
local PLACED_BY_INIT = {[10] = true, [11] = true, [29] = true, [30] = true}

--- If the init of a type places it. The one of the Highwind does it in its scenes only: otherwise it
-- stays where it was left.
local function placed_by_init(model_type)
    if model_type ~= 3 then return PLACED_BY_INIT[model_type] end
    if ReadSpecial(5) == 0 then return ReadSpecial(6) == 51 end
    return ReadBit(984) ~= 0 and ReadBit(7220) == 0 and ReadBit(7224) ~= 0
end

--- Types of entity whose function 2 runs all the time while the player controls them, by map: the
-- Highwind (the places of the story that it goes to) and the submarine of WM2.
WorldEvents.loop_types = {[0] = {[3] = true}, [1] = {[13] = true}}

--- Types of entity whose function 2 runs all the time, by map: the weapons, which move or wait for the
-- player, and in WM2 the Gelnika and the other submarine, which let the player in when the submarine is near.
-- They start when all the inits have run.
WorldEvents.entity_loops = {[0] = {[10] = true, [11] = true, [29] = true}, [1] = {[17] = true, [28] = true, [30] = true}}

--- Types of entity that run their function 3 when the player walks into them, the Diamond Weapon and the
-- rock, which are the only ones whose scripts have it, with the shape that they collide with: for each of
-- 8 rows of 256 units of the game around the entity, how many cells it covers to each side (the masks at
-- 0x95F470 of ff7.exe, read by 0x758B43).
WorldEvents.touch_types = {
    [10] = {2, 3, 4, 4, 4, 4, 3, 2},
    [25] = {0, 0, 1, 2, 2, 1, 0, 0},
}
--- The shape of the player on foot.
local PLAYER_SHAPE = {0, 0, 0, 1, 1, 0, 0, 0}
--- The side of a cell of the shapes, in units of the game, and the cells at each side of the centre.
local SHAPE_CELL, SHAPE_HALF = 256, 4

--- The sounds that make the screen flash white when a fade starts (0x754807), and for how many frames of
-- the events: two of the 30 that ff7.exe draws in a second.
local FLASH_SOUNDS = {[11] = true, [433] = true}
local FLASH_FRAMES = 2

--- After a battle, the entity that started it waits until the player is this far (in 16 units of the game).
WorldEvents.rearm_distance = 400

--- Frames of the scripts in a second, when the settings don't say.
local DEFAULT_FPS = 30
--- The camera of the scripts: distance (4096 is a world unit) and tilt (4096 is a turn) of the four views
-- of ff7.exe (tables at 0x95b128 and 0x95b118), and the limits that it keeps them in.
local CAMERA_DISTANCES = {[0] = 10000, 7000, 7000, 4000}
local CAMERA_TILTS = {[0] = 1500, 1800, 1800, 1800}
local CAMERA_DISTANCE_LIMITS = {1000, 15000}
local CAMERA_TILT_LIMITS = {1152, 1920}
--- The name of the sound of a number of the world map scripts: ff7.exe plays the entry of audio.fmt one
-- before the number (0x73B9DE), and the installed sounds are named by their entry.
local function sound_name(number)
    return tostring(number - 1)
end

--- The sounds of the engines of the vehicles, which repeat: the one of the Buggy is heard while the player
-- is in it (ff7.exe 0x75c820) and the one of the Tiny Bronco while it moves (0x7458ba).
local ENGINE_SOUNDS = {
    WorldMapBuggy = {sound = 492, moving_only = false},
    WorldMapTinyBronco = {sound = 493, moving_only = true},
}

--- The entities that go away when a battle changes what exists: the weapons.
local WEAPON_TYPES = {10, 11, 29, 30}

--- If a type is one of the weapons.
local function is_weapon(model_type)
    for _, weapon in ipairs(WEAPON_TYPES) do
        if weapon == model_type then return true end
    end
    return false
end

--- Names of the entities of the player and the vehicles, by type.
local ENTITY_NAMES = {
    [0] = "WorldMapCloud", [1] = "WorldMapCloud", [2] = "WorldMapCloud",
    [3] = "WorldMapHighwind", [4] = "WorldMapChocobo", [5] = "WorldMapTinyBronco",
    [6] = "WorldMapBuggy", [13] = "WorldMapSubmarine", [19] = "WorldMapChocobo",
}
--- The types of the vehicles, in the order in which they are looked for by the name of the entity.
local VEHICLE_TYPES = {3, 4, 19, 5, 6, 13}

--- The types of the Chocobos of the player.
local CHOCOBO_TYPES = {[4] = true, [19] = true}

--- How fast a Chocobo that has been let go runs (the speed of the one that runs away from the player, in the function 15
-- of its scripts), and how far from the player it is left in the world: from there it can't be seen.
local LOOSE_CHOCOBO_SPEED = 40
local LOOSE_CHOCOBO_DISTANCE = 2 * 8192

--- The window of the texts.
local WINDOW = "0"
--- The model types go up to this one: a call to a bigger one is a function of the system.
local MAX_MODEL_TYPE = 63
--- Value of the distances while they are not implemented, so nothing is near.
local FAR = 2147483647

WorldEvents.running = false
--- The thread that is running a function now.
WorldEvents.current = nil

local function new_thread(model_type)
    return {type = model_type, stack = {}, speed = 0, direction = nil}
end

--- Priority of a function, by its number.
local function priority_of(func)
    return math.max(0, math.min(func - 2, 3))
end

--- Type of a vehicle by the name of its entity, nil if it isn't one. The map has one of the types of
-- the same entity.
local function vehicle_type(name)
    local found = nil
    for _, model_type in ipairs(VEHICLE_TYPES) do
        if ENTITY_NAMES[model_type] == name then
            if WorldEvents.threads and WorldEvents.threads[model_type] then return model_type end
            found = found or model_type
        end
    end
    return found
end

local function priority(thread)
    local top = thread.stack[#thread.stack]
    return top and top.priority or 0
end

--- Starts a function in a thread, if its priority lets it.
local function start_function(thread, script_function, new_priority, is_init)
    if not script_function then return false end
    local current = priority(thread)
    if #thread.stack > 0
        and not (new_priority > current or (new_priority == current and new_priority == 3)) then
        return false
    end
    if #thread.stack > 4 then return false end
    thread.stack[#thread.stack + 1] = {
        co = coroutine.create(function() script_function(System.WorldMap) end),
        priority = new_priority,
        is_init = is_init,
    }
    return true
end

--- The function of an entity for an event.
local function entity_function(model_type, func)
    local functions = System.WorldMap.entity_functions
    local index = functions and functions[model_type] and functions[model_type][func]
    return index and System.WorldMap["world_function_" .. index]
end

local function system_function(func)
    local functions = System.WorldMap.system_functions
    local index = functions and functions[func]
    return index and System.WorldMap["world_function_" .. index]
end

--- The entity that the functions of the thread that runs act on.
local function active()
    local thread = WorldEvents.current
    if not thread then return nil end
    return thread.active or thread
end

local function entity_of(thread)
    local name = thread and ENTITY_NAMES[thread.type]
    if not name and thread and thread.type ~= "system" then
        local set = WorldMapModels.situations[WorldEvents.situation]
        local model = set and WorldMapModels.models[set[thread.type]]
        if model then name = "WorldMap" .. model.name .. "_" .. thread.type end
    end
    -- The system acts on the player. A type whose model the map doesn't have, like a weapon that the
    -- story variables still load in a situation without it, has no entity: it must not move the player.
    if not name then
        if thread and thread.type ~= "system" then return nil, nil end
        local player = entity_manager:get_player_entity()
        if player == nil then return nil, nil end
        return player, player:get_name()
    end
    return entity_manager:get_entity(name), name
end

--- Type of what the player controls: the one of the vehicle, or the leader of the party.
local function player_type()
    local player = entity_manager:get_player_entity()
    local name = player ~= nil and player:get_name()
    if name and name ~= "WorldMapCloud" then
        local model_type = vehicle_type(name)
        if model_type then return model_type end
    end
    return WorldEvents.leader or 0
end

local function set_control(allowed)
    WorldEvents.control_locked = not allowed
    player_lock(not allowed)
    MenuSettings.pause_available = allowed
end

--- Ends what the scripts do to the screen and the sound.
local function reset_effects()
    world_map_module:reset_effects()
    audio_manager:set_music_scale(1)
    if WorldEvents.engine_sound then audio_manager:stop_loop_sound() end
    WorldEvents.engine_sound = false
    WorldEvents.camera = {view = 0, mode = 0, turn = 0, tilt_speed = 0, zoom = 0}
    WorldEvents.fade = nil
    WorldEvents.flash = nil
end

--- Stops all the events.
-- @param left True if the world map is not the module that runs any more (the field handles the
-- control of the player).
WorldEvents.stop = function(left)
    if WorldEvents.control_locked then
        if not left then player_lock(false) end
        MenuSettings.pause_available = true
        WorldEvents.control_locked = false
    end
    if WorldEvents.battle_locked then
        world_map_module:set_encounters_locked(false)
        WorldEvents.battle_locked = false
    end
    if WorldEvents.window_used and not dialog:is_closed(WINDOW) then dialog:dialog_close(WINDOW) end
    WorldEvents.window_used = false
    reset_effects()
    WorldEvents.running = false
    WorldEvents.threads = nil
    WorldEvents.system = nil
end

--- Starts the events of a map, once its entities are created.
-- @param map_id Map of the module (0 WM0, 1 WM2, 2 WM3).
-- @param situation Situation of the models (WorldVM.get_situation).
-- @param types The types of the entities that exist (WorldVM.scan_init).
WorldEvents.start = function(map_id, situation, types)
    WorldEvents.stop()
    if not types then return end
    text_manager:load_world_texts()
    WorldEvents.situation = situation
    WorldEvents.system = new_thread("system")
    WorldEvents.threads = {}
    WorldEvents.window = {x = 8, y = 160, width = 304, height = 73, mode = 0, permanent = 0}
    WorldEvents.prompt_result = -1
    WorldEvents.leader = (types[0] and 0) or (types[1] and 1) or (types[2] and 2) or 0
    -- The inits show their instructions in the same window: one after the other, so that they don't
    -- close each other's when several are new at once.
    WorldEvents.map_id = map_id
    WorldEvents.previous = nil
    WorldEvents.pending_inits = {}
    for model_type in pairs(types) do
        WorldEvents.threads[model_type] = new_thread(model_type)
        if WorldEvents.init_types[model_type] then
            table.insert(WorldEvents.pending_inits, model_type)
        end
    end
    -- The weapons first: their inits don't wait, and the ones of the others, which show windows and run
    -- scenes, can call them (the scene in which the Diamond Weapon comes out of the sea).
    table.sort(WorldEvents.pending_inits, function(first, second)
        local weapon_first, weapon_second = is_weapon(first), is_weapon(second)
        if weapon_first ~= weapon_second then return weapon_first end
        return first < second
    end)
    WorldEvents.init_running = nil
    WorldEvents.pending_battle = nil
    WorldEvents.pending_reload = nil
    WorldEvents.time_limit = nil
    WorldEvents.dismount_position = nil
    WorldEvents.battle = nil
    if WorldZolom then WorldZolom.reset() end
    -- The loops that don't run until the player moves away.
    WorldEvents.held_loops = {}
    WorldEvents.touching = {}
    WorldEvents.running = true
end

--- Adds the events of an entity that didn't exist when the map started, and runs its init.
-- @param model_type Type of the entity.
WorldEvents.add_entity = function(model_type)
    if WorldVM.loaded_types then WorldVM.loaded_types[model_type] = true end
    if not WorldEvents.running or WorldEvents.threads[model_type] then return end
    WorldEvents.threads[model_type] = new_thread(model_type)
    if WorldEvents.init_types[model_type] then table.insert(WorldEvents.pending_inits, model_type) end
end

--- A battle has ended. If a script of the world map started it, the entities that the story doesn't
-- have any more (a defeated weapon) are removed, and the events start again.
-- @param won True if the enemies were defeated.
-- @param escaped True if the party escaped.
WorldEvents.battle_ended = function(won, escaped)
    local battle = WorldEvents.battle
    if not battle then
        -- A random battle: it can have caught a Chocobo, or have been with Yuffie.
        if WorldChocobo then WorldChocobo.after_battle() end
        if WorldYuffie then WorldYuffie.after_battle(won) end
        return
    end
    WorldEvents.battle = nil
    local before = WorldVM.loaded_types or {}
    local types = WorldVM.scan_after_battle(escaped) or before
    local set = WorldMapModels.situations[battle.situation]
    for _, model_type in ipairs(WEAPON_TYPES) do
        local model = set and WorldMapModels.models[set[model_type]]
        if before[model_type] and not types[model_type] and model then
            local entity = entity_manager:get_entity("WorldMap" .. model.name .. "_" .. model_type)
            if entity ~= nil then
                entity:set_visible(false)
                entity:set_solid(false)
                entity:set_talkable(false)
            end
        end
    end
    WorldVM.loaded_types = types
    -- The scripts know that the map comes back from a battle, as when ff7.exe loads it again.
    System.WorldMap.specials[5] = 1
    System.WorldMap.specials[10] = escaped and 1 or 0
    WorldEvents.start(battle.map_id, battle.situation, types)
    if WorldZolom and battle.id == 469 then WorldZolom.after_battle(escaped) end
    -- A weapon that is still there would start the same battle at once: it waits until the player is away.
    if battle.type ~= "system" and types[battle.type] then WorldEvents.held_loops[battle.type] = true end
end

--- Starts the next init, when the one before has ended.
local function start_next_init()
    local running = WorldEvents.init_running
    if running and #running.stack > 0 then return end
    WorldEvents.init_running = nil
    while #WorldEvents.pending_inits > 0 do
        local model_type = table.remove(WorldEvents.pending_inits, 1)
        local thread = WorldEvents.threads[model_type]
        if start_function(thread, entity_function(model_type, 0), 0, true) then
            WorldEvents.init_running = thread
            return
        end
    end
end

--- The player presses the button next to a vehicle.
-- @param name Name of the entity of the vehicle.
-- @return True if the scripts take care of it, false if the vehicle has to be boarded directly.
WorldEvents.board = function(name)
    if not WorldEvents.running then return false end
    local model_type = vehicle_type(name)
    local thread = model_type and WorldEvents.threads[model_type]
    local script_function = thread and entity_function(model_type, 4)
    if not script_function then return false end
    start_function(thread, script_function, priority_of(4))
    return true
end

--- The player has got off a vehicle.
-- @param name Name of the entity of the vehicle.
WorldEvents.vehicle_left = function(name)
    if not WorldEvents.running then return end
    local player = entity_manager:get_player_entity()
    if player ~= nil then
        local x, _, z = player:get_position()
        WorldEvents.dismount_position = {x = x, z = z}
    end
    local model_type = vehicle_type(name)
    local thread = model_type and WorldEvents.threads[model_type]
    if thread then start_function(thread, entity_function(model_type, 5), priority_of(5)) end
    -- The jump off a Chocobo starts on its back and ends at its side, where RestorePlayerPosition
    -- puts the player: the animation is played from the place of the Chocobo, facing it.
    local chocobo = entity_manager:get_entity(name)
    if thread and CHOCOBO_TYPES[model_type] and player ~= nil and chocobo ~= nil then
        local x, _, z = player:get_position()
        local chocobo_x, _, chocobo_z = chocobo:get_position()
        local angle = math.atan2(chocobo_x - x, chocobo_z - z) * 256 / (2 * math.pi)
        world_map_module:set_model_heading(player:get_name(), math.floor(angle + 0.5) % 256)
        world_map_module:move_entity(player:get_name(), chocobo_x - x, chocobo_z - z)
    end
end

--- The menu button was pressed. In the Highwind it doesn't open the menu: it goes inside (the system
-- function 6, 0x745836 of ff7.exe).
-- @return True if the map does something with it.
WorldEvents.menu_button = function()
    if not WorldEvents.running or not world_map_module:is_active() then return false end
    local player = entity_manager:get_player_entity()
    if player == nil or player:get_name() ~= "WorldMapHighwind" then return false end
    if not WorldEvents.control_locked and not world_map_module:is_event_paused() then
        WorldEvents.run_system(6)
    end
    return true
end

--- Runs a function of the system.
-- @param func Number of the function.
WorldEvents.run_system = function(func)
    if not WorldEvents.running then return false end
    return start_function(WorldEvents.system, system_function(func), priority_of(func))
end

--- Runs the function of a triangle of the map.
-- @param script_function The function (world_function_N).
WorldEvents.run_triangle = function(script_function)
    if not WorldEvents.running then return false end
    -- A scene that carries the player away runs nothing of what they pass over.
    if WorldEvents.system.detached then return true end
    return start_function(WorldEvents.system, script_function, 3)
end

local function run_thread(thread)
    local frame = thread.stack[#thread.stack]
    if not frame then return end
    thread.active = nil
    thread.is_init = frame.is_init
    WorldEvents.current = thread
    local ok, message = coroutine.resume(frame.co)
    WorldEvents.current = nil
    if not ok then print("World map event failed: " .. tostring(message)) end
    if coroutine.status(frame.co) == "dead" then
        for index = #thread.stack, 1, -1 do
            if thread.stack[index] == frame then table.remove(thread.stack, index) end
        end
    end
end

--- Puts the active entity of a thread at its height.
local function apply_height(thread)
    local _, name = entity_of(thread)
    if not name then return end
    if thread.altitude then world_map_module:set_entity_height(name, thread.altitude / 4096, true)
    elseif thread.offset then world_map_module:set_entity_height(name, thread.offset / 4096, false)
    end
end

--- Moves up or down the entities that a script gave a vertical speed.
local function move_vertically(thread)
    local sink, rise = thread.sink or 0, thread.rise or 0
    if sink == 0 and rise == 0 then return end
    if sink ~= 0 then thread.offset = (thread.offset or 0) - sink end
    if rise ~= 0 and thread.altitude then thread.altitude = thread.altitude + rise end
    apply_height(thread)
end

--- True if the engine has a function of the world map module (older engines lack the newer ones, and asking an
-- engine object for what it doesn't have may fail).
local function module_has(name)
    local ok, value = pcall(function() return world_map_module[name] end)
    return ok and value ~= nil
end

local function clamp(value, limits)
    return math.max(limits[1], math.min(value, limits[2]))
end

--- A frame of the camera that the scripts move.
local function update_camera()
    local camera = WorldEvents.camera
    if camera.turn ~= 0 then
        world_map_module:set_camera_yaw(world_map_module:get_camera_yaw() + camera.turn * 2 * math.pi / 4096)
    end
    if camera.mode ~= 1 then return end
    if camera.zoom == 0 and camera.tilt_speed == 0 and camera.applied then return end
    camera.distance = clamp(camera.distance + camera.zoom, CAMERA_DISTANCE_LIMITS)
    camera.tilt = clamp(camera.tilt + camera.tilt_speed, CAMERA_TILT_LIMITS)
    -- The tilt as an angle over the ground: ff7.exe turns the camera around X by it (0x744a8e), and 2048 looks
    -- parallel to the ground.
    world_map_module:set_camera_override(camera.distance / 4096, (2048 - camera.tilt) * 360 / 4096)
    camera.applied = true
end

--- A frame of a fade that a script started.
local function update_fade()
    local fade = WorldEvents.fade
    if not fade then return end
    fade.alpha = clamp(fade.alpha + fade.step, {0, 1})
    local widget = ui_manager:get_widget("Fade.Screen")
    if WorldEvents.flash and fade.alpha > 0 then
        -- The cover is an opaque grey as bright as the black that it has gained (0x74BA9C).
        widget:set_colour(fade.alpha, fade.alpha, fade.alpha)
        widget:set_alpha(1)
        WorldEvents.flash = WorldEvents.flash - 1
        if WorldEvents.flash <= 0 then WorldEvents.flash = nil end
        -- A fade that ends now is still drawn once more, black.
        if fade.step > 0 and fade.alpha >= 1 then return end
    else
        widget:set_colour(0, 0, 0)
        widget:set_alpha(fade.alpha)
    end
    if (fade.step > 0 and fade.alpha >= 1) or (fade.step < 0 and fade.alpha <= 0) then WorldEvents.fade = nil end
end

--- Distance in the units of the game (a mesh is 8192), the shortest way around the map. ff7.exe adds the
-- differences of the three axes (0x749DE3). The height is counted under the sea only: how the one of the
-- Highwind compares with the original is not known.
local function game_distance(from, x, z, y)
    local from_x, from_y, from_z = from:get_position()
    local width, height = 36 * WorldVM.MESH_SIZE, 28 * WorldVM.MESH_SIZE
    local dx = math.abs(x - from_x)
    local dz = math.abs(z - from_z)
    if WorldEvents.map_id == 0 then
        dx = math.min(dx, math.abs(width - dx))
        dz = math.min(dz, math.abs(height - dz))
    end
    local dy = 0
    if y and WorldEvents.map_id == 1 then dy = math.abs(y - from_y) end
    return (dx + dy + dz) * 8192 / WorldVM.MESH_SIZE
end

--- Colours the world and the sky when the player is near a light of the map, as ff7.exe does (0x74B259):
-- inside the radius of the light the colour is mixed in, fully up to its inner radius.
local function update_lights()
    local player = entity_manager:get_player_entity()
    if player == nil then return end
    local amount, light = 0, nil
    for _, point in pairs(WorldVM.points or {}) do
        if point.light and point.x and point.radius then
            -- The distance and the radiuses in units of the game, 1024 for each one of the radius.
            local distance = math.max(0, game_distance(player, point.x, point.z) - point.radius[2] * 1024)
            local reach = point.radius[1] * 1024
            if reach > 0 and distance < reach then amount, light = (reach - distance) / reach, point end
        end
    end
    local function rgb(colour)
        if not colour then return 0xffffff end
        return colour[1] * 65536 + colour[2] * 256 + colour[3]
    end
    world_map_module:set_point_light(
        amount, rgb(light and light.ambient), rgb(light and light.sky_top), rgb(light and light.sky_horizon)
    )
end

--- Plays the engine of the vehicle that the player drives.
local function update_engine_sound()
    local player = entity_manager:get_player_entity()
    local engine = player ~= nil and ENGINE_SOUNDS[player:get_name()]
    local sound = engine and engine.sound
    if engine and engine.moving_only then
        local x, _, z = player:get_position()
        local previous = WorldEvents.engine_position
        if not previous or (math.abs(x - previous.x) + math.abs(z - previous.z)) < 0.001 then sound = nil end
        WorldEvents.engine_position = {x = x, z = z}
    end
    sound = sound or false
    if sound == WorldEvents.engine_sound then return end
    WorldEvents.engine_sound = sound
    if sound then audio_manager:play_loop_sound(sound_name(sound))
    else audio_manager:stop_loop_sound()
    end
end

--- Moves the entities that a script gave a speed.
local function move(thread)
    if thread.speed == 0 then return end
    local _, name = entity_of(thread)
    if not name then return end
    local direction = thread.direction or world_map_module:get_model_heading(name)
    local angle = direction * 2 * math.pi / 256
    local unit = (WorldMapSettings and WorldMapSettings.scene_speed_unit) or (30 / 4096)
    local step = thread.speed * unit / 30
    local moved = world_map_module:move_entity(name, math.sin(angle) * step, math.cos(angle) * step)
    if thread.loose then
        local entity = entity_of(thread)
        local player = entity_manager:get_player_entity()
        local x, _, z
        if entity ~= nil then x, _, z = entity:get_position() end
        if entity ~= nil and player ~= nil and game_distance(player, x, z) > LOOSE_CHOCOBO_DISTANCE then
            -- Far away: out of sight.
            entity:set_visible(false)
            thread.speed, thread.loose = 0, nil
        elseif not moved then
            -- Something is in the way (the sea, a mountain): it turns to another direction.
            thread.direction = math.random(0, 255)
            world_map_module:set_model_heading(name, thread.direction)
        end
    end
end

--- Starts the function 2 of the entity that the player controls, if it has one that runs.
local function start_loop()
    local types = WorldEvents.loop_types[WorldEvents.map_id]
    local player = entity_manager:get_player_entity()
    if not types or player == nil then return end
    local model_type = vehicle_type(player:get_name())
    local thread = model_type and types[model_type] and WorldEvents.threads[model_type]
    if thread and #thread.stack == 0 then
        if start_function(thread, entity_function(model_type, 2), 0) then
            thread.stack[#thread.stack].is_loop = true
        end
    end
end

--- Keeps where the player is, for UndoActiveEntityMovement.
local function remember_position()
    local player = entity_manager:get_player_entity()
    if player == nil then return end
    local x, _, z = player:get_position()
    WorldEvents.previous = {name = player:get_name(), x = x, z = z}
end

--- If the player, at an offset from an entity in units of the game, is inside its shape.
local function in_shape(shape, dx, dz)
    local column = math.floor(dx / SHAPE_CELL) + SHAPE_HALF
    local row = math.floor(dz / SHAPE_CELL) + SHAPE_HALF
    if column < 0 or column >= 2 * SHAPE_HALF or row < 0 or row >= 2 * SHAPE_HALF then return false end
    local half = math.max(shape[row + 1], PLAYER_SHAPE[row + 1])
    return column >= SHAPE_HALF - half and column < SHAPE_HALF + half
end

--- The difference of two coordinates the shortest way around a map of a size, in units of the game.
local function offset_units(from, to, size)
    local difference = to - from
    if WorldEvents.map_id == 0 then difference = (difference + size / 2) % size - size / 2 end
    return difference * 8192 / WorldVM.MESH_SIZE
end

--- Runs the function 3 of the entities that the player walks into.
local function check_touches()
    local player = entity_manager:get_player_entity()
    if player == nil then return end
    local on_foot = player:get_name() == "WorldMapCloud"
    local detached = WorldEvents.system and WorldEvents.system.detached
    for model_type, shape in pairs(WorldEvents.touch_types) do
        local thread = WorldEvents.threads[model_type]
        local entity, name = nil, nil
        if thread then entity, name = entity_of(thread) end
        local touching = false
        if entity ~= nil and name ~= player:get_name() then
            local found, x, _, z, _, flags = world_map_module:get_entity_state(name, false)
            if found and flags % 2 == 1 then
                -- The shape decides how close the player gets: the model doesn't stop them on foot.
                entity:set_solid(not on_foot)
                local player_x, _, player_z = player:get_position()
                touching = on_foot and not detached and in_shape(
                    shape,
                    offset_units(x, player_x, 36 * WorldVM.MESH_SIZE),
                    offset_units(z, player_z, 28 * WorldVM.MESH_SIZE)
                )
            end
        end
        if touching and not WorldEvents.touching[model_type] and not WorldEvents.control_locked then
            start_function(thread, entity_function(model_type, 3), priority_of(3))
        end
        WorldEvents.touching[model_type] = touching or nil
    end
end

--- Starts the function 2 of the entities that run it on their own.
local function start_entity_loops()
    if #WorldEvents.pending_inits > 0 then return end
    for model_type in pairs(WorldEvents.entity_loops[WorldEvents.map_id] or {}) do
        local thread = WorldEvents.threads[model_type]
        if thread and WorldEvents.held_loops[model_type] then
            if DistanceBetween(0, model_type) > WorldEvents.rearm_distance then
                WorldEvents.held_loops[model_type] = nil
            end
        end
        if thread and #thread.stack == 0 and not WorldEvents.held_loops[model_type] then
            if start_function(thread, entity_function(model_type, 2), 0) then
                thread.stack[#thread.stack].is_loop = true
            end
        end
    end
end

--- Ends the events and starts the battle that a script asked for.
local function start_battle()
    local battle = WorldEvents.pending_battle
    WorldEvents.pending_battle = nil
    battle.map_id = WorldEvents.map_id
    battle.situation = WorldEvents.situation
    WorldEvents.stop()
    WorldEvents.battle = battle
    Encounter.start(battle.id)
    if battle.time_limit then Battle.start_countdown(battle.time_limit) end
end

--- Loads the map again as if it were entered by an exit of a field, which some scenes go on with.
local function reload_map()
    local record = WorldEvents.pending_reload
    WorldEvents.pending_reload = nil
    if WorldSave then WorldSave.keep_vehicles() end
    WorldEvents.stop()
    System.WorldMap.arrival = record
    System.WorldMap.arrival_name = nil
    System.WorldMap.entry_position = nil
    -- In the next frame: the entities can't go away while this script runs.
    world_map_module:request_reload()
end

--- Gives the weapons that no script has set an animation the one of their movement, as ff7.exe does
-- (0x759508): the second one while they move, the first one while they don't.
local function animate_weapons()
    for _, model_type in ipairs(WEAPON_TYPES) do
        local thread = WorldEvents.threads[model_type]
        local entity, name = nil, nil
        if thread and not thread.animation then entity, name = entity_of(thread) end
        if entity ~= nil then
            local x, _, z = entity:get_position()
            local last = thread.position
            local moved = false
            if last ~= nil then
                local dx, dz = WorldVM.offset(last.x, last.z, x, z, WorldEvents.map_id)
                moved = math.abs(dx) + math.abs(dz) > 0.001
            end
            thread.position = {x = x, z = z}
            local animation = moved and 1 or 0
            if animation ~= thread.automatic_animation then
                thread.automatic_animation = animation
                world_map_module:play_world_animation(name, animation, true)
            end
        end
    end
end

--- If a thread has something to do besides its function 2.
local function is_busy(thread)
    for _, frame in ipairs(thread.stack) do
        -- A function 2 that has locked the control is doing something that the player waits for.
        if not frame.is_loop or frame.locks then return true end
    end
    return false
end

--- A frame of the scripts.
WorldEvents.tick = function()
    if not WorldEvents.running then return end
    if not world_map_module:is_active() then
        WorldEvents.stop(true)
        return
    end
    if world_map_module:is_event_paused() then
        -- The engine of the Buggy isn't heard in a battle or a menu.
        if WorldEvents.engine_sound then
            audio_manager:stop_loop_sound()
            WorldEvents.engine_sound = false
        end
        return
    end
    WorldEvents.frame = (WorldEvents.frame or 0) + 1
    -- The materia of the party can change in the menu.
    WorldEvents.lure_frames = (WorldEvents.lure_frames or 0) - 1
    if WorldChocobo and WorldEvents.lure_frames < 0 then
        WorldEvents.lure_frames = 15
        world_map_module:set_chocobo_lure(WorldChocobo.get_lure())
        if WorldYuffie then world_map_module:set_yuffie_level(WorldYuffie.get_level()) end
    end
    -- The transitions of the maps unlock the player when they end.
    if WorldEvents.control_locked then player_lock(true) end
    -- The Diamond Weapon walks a bit less than its script says (see WorldMapSettings.diamond_walk_skip).
    local skip = WorldMapSettings and WorldMapSettings.diamond_walk_skip
    if skip and WorldEvents.threads[10] and ReadWord(912) == skip.at then WriteWord(912, skip.at + skip.frames) end
    start_next_init()
    start_loop()
    start_entity_loops()
    check_touches()
    run_thread(WorldEvents.system)
    if WorldEvents.pending_battle then return start_battle() end
    if not WorldEvents.running then return end
    local order = {}
    for model_type in pairs(WorldEvents.threads) do order[#order + 1] = model_type end
    table.sort(order)
    for _, model_type in ipairs(order) do
        local thread = WorldEvents.threads and WorldEvents.threads[model_type]
        if thread then
            run_thread(thread)
            if WorldEvents.pending_battle then return start_battle() end
            if not WorldEvents.running then return end
        end
    end
    if WorldEvents.pending_reload then return reload_map() end
    if WorldVM.restore_solid then WorldVM.restore_solid() end
    local busy = is_busy(WorldEvents.system)
    move(WorldEvents.system)
    move_vertically(WorldEvents.system)
    for _, thread in pairs(WorldEvents.threads) do
        move(thread)
        move_vertically(thread)
        if is_busy(thread) then busy = true end
    end
    animate_weapons()
    if WorldZolom then
        WorldZolom.tick((WorldMapSettings and WorldMapSettings.scene_fps) or DEFAULT_FPS)
        if WorldEvents.pending_battle then return start_battle() end
    end
    update_camera()
    update_fade()
    update_engine_sound()
    update_lights()
    remember_position()
    -- The scripts that move the camera end by putting it back, but not the shaking in all cases.
    if not busy then
        world_map_module:set_screen_shake(false)
    end
    -- A script that needs something that is not implemented could leave the player without control.
    if not busy and WorldEvents.control_locked then
        print("World map events: no script is running, the control is given back")
        set_control(true)
    end
end

System.WorldEvents = {
    on_update = function(self)
        if not WorldEvents.running then
            script:wait(0.1)
            return 0
        end
        -- The script runs once in each frame of the game, and the events as many times as the time that
        -- has passed has frames of theirs, so their speed doesn't depend on the frame rate.
        script:wait(0.001)
        local now = timer:get_game_time_total()
        local step = 1 / ((WorldMapSettings and WorldMapSettings.scene_fps) or DEFAULT_FPS)
        -- After a pause (a loading, a battle) the missed frames are not run.
        WorldEvents.time = math.min((WorldEvents.time or 0) + now - (WorldEvents.last_time or now), 4 * step)
        WorldEvents.last_time = now
        while WorldEvents.time >= step do
            WorldEvents.time = WorldEvents.time - step
            WorldEvents.tick()
        end
        return 0
    end,
}

--[[
The functions of the decompiled scripts. Outside of an event (the scripts that world_vm.lua runs only
to see what they do) they do what they did before, which is nothing for most of them.
]]

--- Defines a function of the scripts that does something in an event.
local function define(name, event_function)
    local previous = rawget(_G, name)
    _G[name] = function(...)
        if WorldEvents.current then return event_function(...) end
        if previous then return previous(...) end
        return 0
    end
end

define("SetWaitFrames", function(frames)
    WorldEvents.current.wait_frames = frames
    return 0
end)

define("Wait", function()
    local thread = WorldEvents.current
    local frames = math.max(1, thread.wait_frames or 1)
    thread.wait_frames = nil
    -- As in ff7.exe (0x75BE90): the function goes on in the last of the frames that it waits, so a function
    -- 2 that waits one frame runs once in each. Another wait in that frame starts in the next one.
    if thread.waited == WorldEvents.frame then coroutine.yield() end
    for _ = 2, frames do coroutine.yield() end
    thread.waited = WorldEvents.frame
    return 0
end)

define("LoadModel", function() return 0 end)

define("TriggerBattle", function(id)
    -- The function goes on until it waits (the one of the Zolom writes its flags then), and the events end
    -- when the battle starts.
    WorldEvents.pending_battle = {id = id, type = WorldEvents.current.type, time_limit = WorldEvents.time_limit}
    WorldEvents.time_limit = nil
    return 0
end)

define("SetActiveEntity", function(model_type)
    local thread = WorldEvents.threads[model_type]
    if thread then WorldEvents.current.active = thread end
    return 0
end)

define("CallFunction", function(model_type, func)
    local thread = WorldEvents.current
    if model_type > MAX_MODEL_TYPE then
        thread.last_call = active()
        start_function(thread.last_call, system_function(func), priority_of(func))
    else
        local target = WorldEvents.threads[model_type]
        thread.last_call = target
        if target then
            thread.active = target
            start_function(target, entity_function(model_type, func), priority_of(func))
        end
    end
    coroutine.yield()
    return 0
end)

define("WaitForFunction", function()
    local thread = WorldEvents.current
    local target = thread.last_call
    while target and target ~= thread and priority(target) > 0 do coroutine.yield() end
    return 0
end)

define("SetControlLock", function(allowed)
    local stack = WorldEvents.current.stack
    if stack[#stack] then stack[#stack].locks = allowed == 0 end
    set_control(allowed ~= 0)
    return 0
end)

define("SetBattleLock", function(allowed)
    WorldEvents.battle_locked = allowed == 0
    world_map_module:set_encounters_locked(allowed == 0)
    return 0
end)

define("SetWindowDimensions", function(x, y, width, height)
    local window = WorldEvents.window
    window.x, window.y, window.width, window.height = x, y, width, height
    return 0
end)

define("SetWindowParameters", function(mode, permanent)
    WorldEvents.window.mode = mode
    WorldEvents.window.permanent = permanent
    return 0
end)

--- Closes the window, if it is open, and waits until it is closed.
define("WaitForWindowReady", function()
    if not dialog:is_closed(WINDOW) then
        dialog:dialog_close(WINDOW)
        while not dialog:is_closed(WINDOW) do coroutine.yield() end
    end
    return 0
end)

--- Opens the window with a text.
local function show_window(message, first, last)
    local window = WorldEvents.window
    dialog:dialog_open(WINDOW, window.x, window.y, window.width, window.height)
    -- A permanent window can only be closed by the script.
    dialog:set_mode(WINDOW, window.mode, first ~= nil or window.permanent == 0)
    dialog:set_clickable(WINDOW, true)
    if first then dialog:set_cursor(WINDOW, first, last) end
    dialog:dialog_set_text(WINDOW, "world_" .. message)
    WorldEvents.window_used = true
end

define("SetWindowMessage", function(message)
    show_window(message)
    return 0
end)

define("SetWindowPrompt", function(message, first, last)
    WorldEvents.prompt_result = -1
    show_window(message, first, last)
    return 0
end)

define("WaitForMessageAcknowledge", function()
    while not dialog:is_closed(WINDOW) do coroutine.yield() end
    return 0
end)

define("WaitForPromptAcknowledge", function()
    while not dialog:is_closed(WINDOW) do coroutine.yield() end
    WorldEvents.prompt_result = dialog:get_cursor(WINDOW)
    return 0
end)

define("SetActiveEntityMovespeed", function(speed)
    active().speed = speed
    return 0
end)

define("SetActiveEntityDirection", function(direction)
    active().direction = direction % 256
    return 0
end)

define("SetActiveEntityDirectionAndFacing", function(direction)
    local thread = active()
    thread.direction = direction % 256
    local _, name = entity_of(thread)
    if name then world_map_module:set_model_heading(name, thread.direction) end
    return 0
end)

define("SetActiveEntityMeshCoordinates", function(mesh_x, mesh_y)
    local thread = active()
    thread.mesh_x, thread.mesh_y = mesh_x, mesh_y
    return 0
end)

define("SetActiveEntityMeshCoordinatesInMesh", function(x, y)
    local thread = active()
    -- world_vm.lua places the entities when the map starts (and keeps the positions of a saved game).
    if (WorldEvents.current.is_init and not placed_by_init(thread.type)) or not thread.mesh_x then return 0 end
    local entity, name = entity_of(thread)
    if entity == nil then return 0 end
    local current_x, _, current_z = entity:get_position()
    world_map_module:move_entity(
        name, thread.mesh_x * WorldVM.MESH_SIZE + x / 4096 - current_x,
        thread.mesh_y * WorldVM.MESH_SIZE + y / 4096 - current_z
    )
    return 0
end)

-- The animations of the scripts are not applied: the module plays the walking one while a script
-- moves the player.
define("PlayAnimation", function(index, loop)
    local thread = active()
    local _, name = entity_of(thread)
    -- 0 gives the choice back to the movement of the entity.
    thread.animation = index ~= 0 and index or nil
    thread.automatic_animation = nil
    if name then world_map_module:play_world_animation(name, index, loop ~= 0) end
    return 0
end)

define("SetActiveEntityHeightOffset", function(offset)
    local thread = active()
    thread.offset, thread.altitude = offset, nil
    apply_height(thread)
    return 0
end)

define("SetActiveEntitySinkSpeed", function(speed)
    active().sink = speed
    return 0
end)

define("SetActiveEntityHeight", function(height)
    local thread = active()
    thread.altitude, thread.offset = height, nil
    apply_height(thread)
    return 0
end)

define("SetActiveEntityVerticalSpeed", function(speed)
    local thread = active()
    thread.rise = speed
    -- It starts from where the entity is, and stops following the ground.
    local entity = entity_of(thread)
    if speed ~= 0 and not thread.altitude and entity ~= nil then
        local _, y = entity:get_position()
        thread.altitude, thread.offset = y * 4096, nil
    end
    return 0
end)

define("PlayEntityEffect", function(effect)
    local _, name = entity_of(active())
    if name then world_map_module:play_entity_effect(name, effect) end
    return 0
end)

define("StartEntityTrail", function(slot, effect, interval)
    local _, name = entity_of(active())
    if name then world_map_module:start_entity_trail(slot, name, effect, interval) end
    return 0
end)

define("StopEntityTrail", function(slot)
    world_map_module:stop_entity_trail(slot)
    return 0
end)

define("SetScreenShake", function(shake)
    world_map_module:set_screen_shake(shake ~= 0)
    return 0
end)

define("SetCameraView", function(view)
    -- The view 10 is the one of the scenes in which only the camera is seen to travel: the Highwind
    -- that it follows is hidden, until the map is loaded again.
    local entity, name = entity_of(active())
    if view == 10 and name == "WorldMapHighwind" then entity:set_visible(false) end
    local camera = WorldEvents.camera
    camera.view, camera.mode, camera.turn, camera.tilt_speed, camera.zoom = view % 4, 0, 0, 0, 0
    world_map_module:set_camera_override(0, 0)
    -- The camera moves to the view, and the ones that look north (0 and 1) turn back to it.
    -- Older engines have no views: they only turn the camera to the north.
    if module_has("set_camera_view") then world_map_module:set_camera_view(camera.view)
    elseif camera.view < 2 then world_map_module:set_camera_yaw(0) end
    return 0
end)

define("SetCameraMode", function(mode)
    local camera = WorldEvents.camera
    camera.mode, camera.applied = mode, false
    if mode == 1 then
        camera.distance, camera.tilt = CAMERA_DISTANCES[camera.view], CAMERA_TILTS[camera.view]
    else
        world_map_module:set_camera_override(0, 0)
    end
    return 0
end)

define("SetCameraTurnSpeed", function(speed)
    WorldEvents.camera.turn = speed
    return 0
end)

define("SetCameraTiltSpeed", function(speed)
    WorldEvents.camera.tilt_speed = speed
    return 0
end)

define("SetCameraZoomSpeed", function(speed)
    WorldEvents.camera.zoom = speed
    return 0
end)

define("SetCameraAngle", function(angle)
    world_map_module:set_camera_yaw(angle * 2 * math.pi / 256)
    return 0
end)

define("SetMusicVolume", function(volume)
    audio_manager:set_music_scale(volume / 127)
    return 0
end)

define("SetWorldMusic", function(number)
    -- The module plays it in its next check.
    if WorldMusic then WorldMusic.script_track = number end
    return 0
end)
-- The name that the decompiled scripts of older installations use.
Unknown_AKAO = SetWorldMusic

define("PlaySoundEffect", function(sound)
    if FLASH_SOUNDS[sound] then WorldEvents.flash = FLASH_FRAMES end
    if sound > 0 then audio_manager:play_sound(sound_name(sound)) end
    return 0
end)

--- Starts a fade. The speed is what the black gains or loses of 255 in each frame.
local function fade(speed, target)
    local step = math.max(1, speed) / 255
    WorldEvents.fade = {alpha = 1 - target, step = target == 1 and step or -step}
    return 0
end

define("FadeOut", function(speed)
    return fade(speed or 16, 1)
end)

define("FadeIn", function(speed)
    return fade(speed or 16, 0)
end)

local previous_read_special = ReadSpecial

--- The values that the engine gives to the scripts, about the entity that the event acts on.
ReadSpecial = function(address)
    local thread = active()
    if not thread then return previous_read_special(address) end
    if address == 8 then return player_type() end
    if address == 9 and WorldChocobo then return Read(WorldChocobo.RATING) end
    if address == 11 and WorldZolom then return WorldZolom.side or 0 end
    if address == 12 then return WorldEvents.prompt_result end
    if address == 15 then
        return thread.type == "system" and player_type() or thread.type
    end
    if address == 16 then return math.random(0, 255) end
    if address <= 4 or address == 13 then
        local entity, name = entity_of(thread)
        if entity == nil then return 0 end
        if address == 4 then return world_map_module:get_model_heading(name) end
        if address == 13 then return world_map_module:get_triangle_function_under_entity(name) end
        local x, _, z = entity:get_position()
        x, z = WorldVM.wrap(x, z, WorldEvents.map_id)
        local value = (address == 0 or address == 2) and x or z
        local mesh = math.floor(value / WorldVM.MESH_SIZE)
        if address < 2 then return mesh end
        return math.floor((value - mesh * WorldVM.MESH_SIZE) * 4096)
    end
    return previous_read_special(address)
end

--- Turns the active entity to a position.
-- @param offset Angle to add (256 is a full turn).
local function face(x, z, offset)
    local thread = active()
    local entity, name = entity_of(thread)
    if entity == nil then return end
    local from_x, _, from_z = entity:get_position()
    local dx, dz = WorldVM.offset(from_x, from_z, x, z, WorldEvents.map_id)
    local angle = math.atan2(dx, dz) * 256 / (2 * math.pi)
    thread.direction = math.floor(angle + (offset or 0) + 0.5) % 256
    world_map_module:set_model_heading(name, thread.direction)
end

--- The entity of a type, nil if the map doesn't have it.
local function entity_of_type(model_type)
    local thread = WorldEvents.threads[model_type]
    if not thread then return nil end
    return (entity_of(thread))
end

define("FaceEntity", function(model_type, offset)
    local target = entity_of_type(model_type)
    if target ~= nil then
        local x, _, z = target:get_position()
        face(x, z, offset)
    end
    return 0
end)
-- The name that the decompiled scripts of older installations use.
Unknown333 = FaceEntity

define("TurnToPoint", function(index)
    local point = WorldVM.points and WorldVM.points[index]
    if point and point.x then face(point.x, point.z) end
    return 0
end)

--- The direction from the active entity to a point, in 256 parts of a turn (the operator 0x1B of the
-- scripts, that ff7.exe computes as TurnToPoint does).
define("UnknownFunction1B", function(index)
    local point = WorldVM.points and WorldVM.points[index]
    local entity = entity_of(active())
    if entity == nil or not (point and point.x) then return 0 end
    local x, _, z = entity:get_position()
    local dx, dz = WorldVM.offset(x, z, point.x, point.z, WorldEvents.map_id)
    return math.floor(math.atan2(dx, dz) * 256 / (2 * math.pi) + 0.5) % 256
end)

--- Moves an entity to a position, over the ground.
local function move_to(entity, name, x, z)
    local current_x, _, current_z = entity:get_position()
    world_map_module:move_entity(name, x - current_x, z - current_z)
end

define("MoveToEntity", function(model_type)
    local target = entity_of_type(model_type)
    local entity, name = entity_of(active())
    if target ~= nil and entity ~= nil then
        local x, _, z = target:get_position()
        move_to(entity, name, x, z)
    end
    return 0
end)

define("UndoActiveEntityMovement", function()
    local entity, name = entity_of(active())
    local previous = WorldEvents.previous
    if entity ~= nil and previous and previous.name == name then
        move_to(entity, name, previous.x, previous.z)
    end
    return 0
end)

define("EnterVehicle", function()
    local _, name = entity_of(active())
    local player = entity_manager:get_player_entity()
    local vehicle = name and EntityContainer[name]
    if player ~= nil and name ~= player:get_name() and vehicle and vehicle.board then
        vehicle:board()
    end
    return 0
end)

define("LeaveVehicle", function()
    local player = entity_manager:get_player_entity()
    local vehicle = player ~= nil and EntityContainer[player:get_name()]
    if vehicle and vehicle.unboard then vehicle:unboard() end
    return 0
end)

--- The active entity stops being part of the world for the scripts (0x332). ff7.exe only makes it ignore the
-- player, and what it was doing goes on: the Chocobo that the player has got off, which its script has made run
-- (the walking animation), runs away by itself, in any direction.
define("RemoveActiveEntity", function()
    local thread = active()
    local entity, name = entity_of(thread)
    local player = entity_manager:get_player_entity()
    if entity ~= nil and player ~= nil and entity:get_name() ~= player:get_name() then
        entity:set_solid(false)
        entity:set_talkable(false)
        if CHOCOBO_TYPES[thread.type] then
            thread.speed = LOOSE_CHOCOBO_SPEED
            thread.direction = math.random(0, 255)
            thread.loose = true
            world_map_module:set_model_heading(name, thread.direction)
        else
            entity:set_visible(false)
        end
    end
    return 0
end)

define("SetActiveEntityInteractive", function(interactive)
    local entity = entity_of(active())
    if entity ~= nil then entity:set_talkable(interactive ~= 0) end
    return 0
end)

--- Distance between the entities of two types, in 16 units of the game, very big if there is none. The
-- type 0 stands for the player.
function DistanceBetween(first, second)
    local from, target
    if first == 0 then from = entity_manager:get_player_entity()
    elseif WorldEvents.threads[first] then from = entity_of(WorldEvents.threads[first])
    end
    if WorldEvents.threads[second] then target = entity_of(WorldEvents.threads[second]) end
    if from == nil or target == nil then return FAR end
    local x, y, z = target:get_position()
    return math.floor(game_distance(from, x, z, y) / 16)
end

--- Distance from the active entity to the one of a type, in 16 units of the game. Outside of an event
-- everything is far.
DistanceToEntity = function(model_type)
    if not WorldEvents.current then return FAR end
    local from = entity_of(active())
    local target = entity_of_type(model_type)
    if from == nil or target == nil then return FAR end
    local x, y, z = target:get_position()
    return math.floor(game_distance(from, x, z, y) / 16)
end

--- Distance from the active entity to a point of the map, in 32 units of the game.
DistanceToPoint = function(index)
    if not WorldEvents.current then return FAR end
    local from = entity_of(active())
    local point = WorldVM.points and WorldVM.points[index]
    if from == nil or not (point and point.x) then return FAR end
    return math.floor(game_distance(from, point.x, point.z) / 32)
end

--- After getting off a Chocobo, the player jumps down from it and goes back to where they got off (0x353).
define("RestorePlayerPosition", function()
    local player = entity_manager:get_player_entity()
    local position = WorldEvents.dismount_position
    if player ~= nil and position then move_to(player, player:get_name(), position.x, position.z) end
    return 0
end)

--- The active entity becomes the one of the player (0x302). The scripts that do it only create the map,
-- and WorldVM chooses the entity of the player then.
define("SetPlayerEntity", function()
    return 0
end)

--- Puts the Midgar Zolom in the swamp (0x320). WorldZolom does it when the player is near, and when the
-- count that keeps it away after its battle ends.
define("PlaceZolom", function()
    return 0
end)

--- The active entity stops reacting to the world (0x339): a scene carries it away. ff7.exe doesn't check
-- its collisions or the functions of what it passes over, until the map is loaded again.
define("DetachActiveEntity", function()
    local thread = active()
    local player = entity_manager:get_player_entity()
    local _, name = entity_of(thread)
    thread.detached = true
    if player ~= nil and name == player:get_name() then WorldEvents.system.detached = true end
    return 0
end)

--- The submarine of WM2 goes up to the surface (0x33C).
define("SurfaceSubmarine", function()
    world_map_module:surface_submarine()
    return 0
end)

--- Loads the world again as if it were entered by a record of FIELD.TBL (0x33D), once the function that
-- calls it has gone as far as it can.
define("ReloadWorldMap", function(record)
    WorldEvents.pending_reload = record
    return 0
end)

--- The seconds that the next battle of the scripts lasts at most (0x355).
define("SetBattleParameter", function(seconds)
    WorldEvents.time_limit = seconds > 0 and seconds or nil
    return 0
end)

local previous_enter_field_scene = EnterFieldScene

--- Entering a field ends the events.
EnterFieldScene = function(record, scenario)
    if WorldEvents.current then
        WorldEvents.stop()
        local result = previous_enter_field_scene(record, scenario)
        -- Nothing of the function goes on after it.
        coroutine.yield()
        return result
    end
    return previous_enter_field_scene(record, scenario)
end
