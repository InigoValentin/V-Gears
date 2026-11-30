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
-- the Buggy and the submarine, which show the instructions the first time, and the Emerald Weapon,
-- which chooses where it starts and the route that it swims. The ones of other types are scenes that
-- can't run yet.
WorldEvents.init_types = {
    [0] = true, [1] = true, [2] = true, [4] = true, [5] = true, [6] = true, [13] = true, [30] = true,
}

--- Types of entity that their init places (the other ones are placed by world_vm.lua).
local PLACED_BY_INIT = {[30] = true}

--- Types of entity whose function 2 runs all the time while the player controls them, by map: the
-- Highwind (the places of the story that it goes to) and the submarine of WM2.
WorldEvents.loop_types = {[0] = {[3] = true}, [1] = {[13] = true}}

--- Types of entity whose function 2 runs all the time, by map: the Ruby Weapon, which waits for the
-- player to come close, and the Emerald Weapon, which swims until the submarine runs into it. The other
-- weapons need things that are not implemented. They start when all the inits have run.
WorldEvents.entity_loops = {[0] = {[29] = true}, [1] = {[30] = true}}

--- The entities that go away when a battle changes what exists: the weapons.
local WEAPON_TYPES = {10, 11, 29, 30}

--- Names of the entities of the player and the vehicles, by type.
local ENTITY_NAMES = {
    [0] = "WorldMapCloud", [1] = "WorldMapCloud", [2] = "WorldMapCloud",
    [3] = "WorldMapHighwind", [4] = "WorldMapChocobo", [5] = "WorldMapTinyBronco",
    [6] = "WorldMapBuggy", [13] = "WorldMapSubmarine", [19] = "WorldMapChocobo",
}
--- The types of the vehicles, in the order in which they are looked for by the name of the entity.
local VEHICLE_TYPES = {3, 4, 19, 5, 6, 13}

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
    -- The system acts on the player.
    if not name then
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
    table.sort(WorldEvents.pending_inits)
    WorldEvents.init_running = nil
    WorldEvents.pending_battle = nil
    WorldEvents.battle = nil
    -- The loops that don't run until the map is loaded again.
    WorldEvents.held_loops = {}
    WorldEvents.running = true
end

--- A battle has ended. If a script of the world map started it, the entities that the story doesn't
-- have any more (a defeated weapon) are removed, and the events start again.
-- @param won True if the enemies were defeated.
-- @param escaped True if the party escaped.
WorldEvents.battle_ended = function(won, escaped)
    local battle = WorldEvents.battle
    if not battle then return end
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
    WorldEvents.start(battle.map_id, battle.situation, types)
    -- Without a victory the one that started the battle would start it again at once: the original
    -- has a game over there, or moves away.
    if not won and battle.type ~= "system" then WorldEvents.held_loops[battle.type] = true end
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
    local model_type = vehicle_type(name)
    local thread = model_type and WorldEvents.threads[model_type]
    if thread then start_function(thread, entity_function(model_type, 5), priority_of(5)) end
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

--- Moves the entities that a script gave a speed.
local function move(thread)
    if thread.speed == 0 then return end
    local _, name = entity_of(thread)
    if not name then return end
    local direction = thread.direction or world_map_module:get_model_heading(name)
    local angle = direction * 2 * math.pi / 256
    local unit = (WorldMapSettings and WorldMapSettings.scene_speed_unit) or (30 / 4096)
    local step = thread.speed * unit / 30
    world_map_module:move_entity(name, math.sin(angle) * step, math.cos(angle) * step)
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

--- Starts the function 2 of the entities that run it on their own.
local function start_entity_loops()
    if #WorldEvents.pending_inits > 0 then return end
    for model_type in pairs(WorldEvents.entity_loops[WorldEvents.map_id] or {}) do
        local thread = WorldEvents.threads[model_type]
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
end

--- If a thread has something to do besides its function 2.
local function is_busy(thread)
    for _, frame in ipairs(thread.stack) do
        if not frame.is_loop then return true end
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
    if world_map_module:is_event_paused() then return end
    -- The transitions of the maps unlock the player when they end.
    if WorldEvents.control_locked then player_lock(true) end
    start_next_init()
    start_loop()
    start_entity_loops()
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
    local busy = is_busy(WorldEvents.system)
    move(WorldEvents.system)
    for _, thread in pairs(WorldEvents.threads) do
        move(thread)
        if is_busy(thread) then busy = true end
    end
    remember_position()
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
        script:wait(1 / ((WorldMapSettings and WorldMapSettings.scene_fps) or 15))
        WorldEvents.tick()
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
    for _ = 1, frames do coroutine.yield() end
    return 0
end)

define("LoadModel", function() return 0 end)

define("TriggerBattle", function(id)
    WorldEvents.pending_battle = {id = id, type = WorldEvents.current.type}
    -- The function doesn't go on: the events end when the battle starts.
    coroutine.yield()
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
    if (WorldEvents.current.is_init and not PLACED_BY_INIT[thread.type]) or not thread.mesh_x then return 0 end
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
define("PlayAnimation", function() return 0 end)

define("SetWorldMusic", function(number)
    -- The module plays it in its next check.
    if WorldMusic then WorldMusic.script_track = number end
    return 0
end)
-- The name that the decompiled scripts of older installations use.
Unknown_AKAO = SetWorldMusic

define("PlaySoundEffect", function(sound)
    audio_manager:play_sound(tostring(sound))
    return 0
end)

define("FadeOut", function()
    script:request(Script.UI, "Fade", "fade_out", 0)
    return 0
end)

define("FadeIn", function()
    script:request(Script.UI, "Fade", "fade_in", 0)
    return 0
end)

local previous_read_special = ReadSpecial

--- The values that the engine gives to the scripts, about the entity that the event acts on.
ReadSpecial = function(address)
    local thread = active()
    if not thread then return previous_read_special(address) end
    if address == 8 then return player_type() end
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
    local angle = math.atan2(x - from_x, z - from_z) * 256 / (2 * math.pi)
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
    return math.floor(math.atan2(point.x - x, point.z - z) * 256 / (2 * math.pi) + 0.5) % 256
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

define("RemoveActiveEntity", function()
    local entity = entity_of(active())
    local player = entity_manager:get_player_entity()
    if entity ~= nil and player ~= nil and entity:get_name() ~= player:get_name() then
        entity:set_visible(false)
        entity:set_solid(false)
        entity:set_talkable(false)
    end
    return 0
end)

define("SetActiveEntityInteractive", function(interactive)
    local entity = entity_of(active())
    if entity ~= nil then entity:set_talkable(interactive ~= 0) end
    return 0
end)

--- Distance in the units of the game (a mesh is 8192), the shortest way around the map.
local function game_distance(from, x, z)
    local from_x, _, from_z = from:get_position()
    local width, height = 36 * WorldVM.MESH_SIZE, 28 * WorldVM.MESH_SIZE
    local dx = math.abs(x - from_x)
    local dz = math.abs(z - from_z)
    if WorldEvents.map_id == 0 then
        dx = math.min(dx, math.abs(width - dx))
        dz = math.min(dz, math.abs(height - dz))
    end
    return math.sqrt(dx * dx + dz * dz) * 8192 / WorldVM.MESH_SIZE
end

--- Distance from the active entity to the one of a type, in 16 units of the game. Outside of an event
-- everything is far.
DistanceToEntity = function(model_type)
    if not WorldEvents.current then return FAR end
    local from = entity_of(active())
    local target = entity_of_type(model_type)
    if from == nil or target == nil then return FAR end
    local x, _, z = target:get_position()
    return math.floor(game_distance(from, x, z) / 16)
end

--- Distance from the active entity to a point of the map, in 32 units of the game.
DistanceToPoint = function(index)
    if not WorldEvents.current then return FAR end
    local from = entity_of(active())
    local point = WorldVM.points and WorldVM.points[index]
    if from == nil or not (point and point.x) then return FAR end
    return math.floor(game_distance(from, point.x, point.z) / 32)
end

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
