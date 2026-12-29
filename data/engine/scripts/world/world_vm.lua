--[[
The part of the world map script machine that places the models.

The decompiled scripts of the world map (wm0.lua, wm2.lua and wm3.lua) have a function for each type
of entity that runs when the entity is created ("event 0" of the type), and sets where it is with
SetActiveEntityMeshCoordinates, SetActiveEntityMeshCoordinatesInMesh and
SetActiveEntityDirectionAndFacing. The installer writes which function is it in
System.WorldMap.entity_functions[type][event].

Here these three functions and LoadModel only store what the scripts ask, and WorldVM.place_models runs
the functions of the types that have a simple one, and the models are created in the module with the
positions that it got. Variables that the scripts read (Read) are 0 for now, as there is no savemap
for them.
]]

WorldVM = WorldVM or {}

--- Types of entities whose "event 0" function only sets the position, and that are not the
-- vehicles. The functions of the other types run windows and wait for them, or depend on the story.
WorldVM.static_types = {
    [7] = true, [12] = true, [14] = true, [15] = true, [16] = true, [17] = true, [18] = true,
    [20] = true, [24] = true, [25] = true, [26] = true, [28] = true,
    -- The weapons. Their functions set the position by the story variables and don't wait.
    [10] = true, [11] = true, [29] = true, [30] = true,
}

--- Situation of the models (the one of WorldMapModels.situations) that is used in the maps that don't
-- depend on the story: the underwater one and the snowstorm one (WM0 has WorldVM.get_situation).
WorldVM.default_situation = {[0] = 0, [1] = 11, [2] = 12}

--- The situation of the models of WM0, from the story. It is the function 0x75cd4f of ff7.exe: the story
-- counter (ReadWord(0)) and two flags of the savemap (the bits 976 and 7220) give a
-- stage from 0 to 8, which is the situation (0 the start, 1 to 4 the Diamond Weapon, 5 and 6 the
-- Ultimate Weapon, 7 and 8 the Ruby Weapon). The game also uses 9 and 10 (the Warship and the cannon)
-- when it enters the world from some fields of Midgar, which is not handled.
-- @return The situation.
WorldVM.get_story_situation = function()
    local story = ReadWord(0)
    if story < 1000 then return 0 end
    local late = story >= 1620 and 1 or 0
    if story < 1580 then
        -- The bit 976 is bit 0 of the byte 122 (the cannon is gone, as the world scripts use it).
        return 1 + ReadBit(976) + late * 2
    end
    -- The bit 7220 is bit 4 of the byte 902.
    return 5 + late + ReadBit(7220) * 2
end

--- Writes the variables of the story that the debug data has (WorldMapDebug.variables), for testing.
WorldVM.apply_debug_variables = function()
    local variables = WorldMapDebug and WorldMapDebug.variables
    if not variables then return end
    for address, value in pairs(variables.byte or {}) do Write(address, value) end
    for address, value in pairs(variables.word or {}) do WriteWord(address, value) end
    for address, value in pairs(variables.bit or {}) do WriteBit(address, value) end
    for address, value in pairs(variables.special or {}) do WriteSpecial(address, value) end
end

--- The bits of the submarine that the player has: 6787 the blue one, 6802 the red one (Junon writes one of them).
local BLUE_SUBMARINE_BIT, RED_SUBMARINE_BIT = 6787, 6802

local story_read_bit = ReadBit

--- Reads a bit of the game variables. Under the water the player is always in a submarine, which V-Gears gives
-- even if the story hasn't (the vehicles of the module don't depend on the story yet): then it is the blue one,
-- so that the scripts of WM2, which only load the submarine for one of the bits, have its events (the Gelnika,
-- the Key to the Ancients). The variables don't change.
ReadBit = function(bit_address)
    local value = story_read_bit(bit_address)
    if bit_address == BLUE_SUBMARINE_BIT and value == 0 and WorldVM.map_id == 1
      and story_read_bit(RED_SUBMARINE_BIT) == 0 then
        return 1
    end
    return value
end

--- Gets the situation of the models of a map.
-- WorldMapDebug.situation[map] has priority, for testing.
-- @param map_id Map of the module (0 WM0, 1 WM2, 2 WM3).
-- @return The situation.
WorldVM.get_situation = function(map_id)
    WorldVM.apply_debug_variables()
    local debug_situation = WorldMapDebug and WorldMapDebug.situation and WorldMapDebug.situation[map_id]
    if debug_situation then return debug_situation end
    if map_id == 0 and WorldVM.is_scene_record(ReadSpecial(6)) then return 9 end
    if map_id == 0 then return WorldVM.get_story_situation() end
    return WorldVM.default_situation[map_id]
end

--- Types of the vehicles of WM0, by the name of their entity.
WorldVM.vehicle_types = {Highwind = 3, Chocobo = 4, TinyBronco = 5, Buggy = 6, Submarine = 13}

--- Size of a mesh in the world, in the units of the module (8182 is the size in the fixed point of
-- the game, and 4096 is 1).
-- The exits of the fields save the world coordinates in units of 8 (to fit 16 bits). To be checked in game.
WorldVM.EXIT_SCALE = 8
WorldVM.MESH_SIZE = 8182 / 4096

--- The position that the script gave to the entity that it is placing.
WorldVM.current = nil

LoadModel = function(model_type)
    return 0
end

SetActiveEntityMeshCoordinates = function(mesh_x, mesh_y)
    if WorldVM.current then
        WorldVM.current.mesh_x = mesh_x
        WorldVM.current.mesh_y = mesh_y
    end
    local scene = WorldVM.scene
    if scene then
        scene.mesh_x = mesh_x
        scene.mesh_y = mesh_y
    end
    return 0
end

SetActiveEntityMeshCoordinatesInMesh = function(x, y)
    if WorldVM.current then
        WorldVM.current.in_x = x
        WorldVM.current.in_y = y
        -- To get only the first position of a scene.
        if WorldVM.current.stop_at_position then error(WorldVM.STOP) end
    end
    local scene = WorldVM.scene
    if scene and scene.mesh_x then
        scene.x = scene.mesh_x * WorldVM.MESH_SIZE + x / 4096
        scene.z = scene.mesh_y * WorldVM.MESH_SIZE + y / 4096
        scene.entity:set_position(scene.x, scene.y, scene.z)
    end
    return 0
end

--- Sets where the active entity moves and faces.
SetActiveEntityDirectionAndFacing = function(direction)
    if WorldVM.current then WorldVM.current.direction = direction end
    local scene = WorldVM.scene
    if scene then
        scene.direction = direction
        world_map_module:set_model_heading(scene.entity_name, direction)
        -- ReadSpecial(4) is the direction of the active entity: the scenes turn the ship with
        -- SetActiveEntityDirectionAndFacing(ReadSpecial(4) - 3) repeated, a few degrees each time.
        System.WorldMap.specials[4] = direction % 256
    end
    return 0
end

--- Sets where the active entity moves, without turning it.
SetActiveEntityDirection = function(direction)
    local scene = WorldVM.scene
    if scene then scene.direction = direction end
    return 0
end

--- Sets the speed of the active entity (see WorldMapSettings.scene_speed_unit).
SetActiveEntityMovespeed = function(speed)
    local scene = WorldVM.scene
    if scene then scene.speed = speed end
    return 0
end

--- Sets the frames that the next Wait lasts.
SetWaitFrames = function(frames)
    local scene = WorldVM.scene
    if scene then scene.wait_frames = frames end
    return 0
end

--- Waits the frames of SetWaitFrames (30 per second), the entity moving all the time. It only waits in a
-- scene, which runs as a script of the entity; anywhere else (when the scripts only look) it does nothing.
Wait = function()
    local scene = WorldVM.scene
    if not scene then return 0 end
    local frames = scene.wait_frames or 0
    scene.wait_frames = 0
    -- The speed is a distance for each FRAME of the script (speed / 8192 of a mesh, found in ff7.exe), so the
    -- frame rate only changes how long the scene lasts, not how far the ship goes.
    local unit = (WorldMapSettings and WorldMapSettings.scene_speed_unit) or 0.05
    local frame = 1 / ((WorldMapSettings and WorldMapSettings.scene_fps) or 30)
    while frames > 0 do
        script:wait(frame)
        if scene.speed ~= 0 then
            local angle = scene.direction * 2 * math.pi / 256
            local step = scene.speed * unit / 30
            scene.x = scene.x + math.sin(angle) * step
            scene.z = scene.z + math.cos(angle) * step
            scene.entity:set_position(scene.x, scene.y, scene.z)
        end
        frames = frames - 1
    end
    return 0
end

--- Duration of a frame of the scripts.
WorldVM.FRAME = 1 / 30
--- What the scripts that only look at the first position of a scene raise.
WorldVM.STOP = "world_vm_stop"

--- Runs something that only looks at what a script does, and undoes what it wrote to the variables
-- (it marks that it showed a window...).
-- @param action Function to run.
-- @return What the function returns.
WorldVM.run_sandboxed = function(action)
    local journal = {}
    local previous_journal = System.WorldMap.journal
    local saved_locals = System.WorldMap.locals
    local saved_specials = {}
    for address, value in pairs(System.WorldMap.specials) do saved_specials[address] = value end
    System.WorldMap.journal = journal
    System.WorldMap.locals = {}
    local a, b, c = action()
    for index = #journal, 1, -1 do
        local entry = journal[index]
        entry[1][entry[2]] = entry[3]
    end
    System.WorldMap.journal = previous_journal
    System.WorldMap.locals = saved_locals
    System.WorldMap.specials = saved_specials
    return a, b, c
end

--- Runs the function that creates an entity of a type, and gets where it puts it.
-- @param model_type Type of the entity.
-- @return A table with x and z (world units) and direction (0 to 255), nil if the type has no function
-- or it didn't set a position.
WorldVM.get_spawn = function(model_type)
    local functions = System.WorldMap.entity_functions
    local function_id = functions and functions[model_type] and functions[model_type][0]
    local script_function = function_id and System.WorldMap["world_function_" .. function_id]
    if not script_function then return nil end
    local spawn, ok, message = WorldVM.run_sandboxed(function()
        WorldVM.current = {}
        local call_ok, call_message = pcall(script_function, System.WorldMap)
        local result = WorldVM.current
        WorldVM.current = nil
        return result, call_ok, call_message
    end)
    if not ok then
        print("World map entity function of type " .. model_type .. " failed: " .. tostring(message))
        return nil
    end
    if not (spawn.mesh_x and spawn.mesh_y and spawn.in_x and spawn.in_y) then return nil end
    return {
        x = spawn.mesh_x * WorldVM.MESH_SIZE + spawn.in_x / 4096,
        z = spawn.mesh_y * WorldVM.MESH_SIZE + spawn.in_y / 4096,
        direction = spawn.direction or 0,
    }
end

--- FIELD.TBL records of the exits to the world that start a scene of the Warship (the parade of Junon, the
-- Jenova·BIRTH of shpin_3...): the function of its type (8) is the whole scene.
WorldVM.scene_records = {[36] = true, [37] = true, [38] = true, [39] = true}

--- If an arrival record starts a scene.
WorldVM.is_scene_record = function(record)
    return record ~= nil and WorldVM.scene_records[record] == true
end

--- Where the first command of a function puts the active entity.
-- @return {x, z, direction} or nil.
WorldVM.first_position = function(script_function)
    local spawn = WorldVM.run_sandboxed(function()
        WorldVM.current = {stop_at_position = true}
        pcall(script_function, System.WorldMap)
        local result = WorldVM.current
        WorldVM.current = nil
        return result
    end)
    if not (spawn.mesh_x and spawn.in_x) then return nil end
    return {
        x = spawn.mesh_x * WorldVM.MESH_SIZE + spawn.in_x / 4096,
        z = spawn.mesh_y * WorldVM.MESH_SIZE + spawn.in_y / 4096,
        direction = spawn.direction or 0,
    }
end

--- Starts the scene of the Warship, if the way into the world has one: creates the ship and runs its
-- function as a script of the entity, so that it can wait. The ship is the active entity (the camera
-- follows it) and Cloud is hidden. The function ends entering a field.
-- @param map_id Map of the module (0 WM0, 1 WM2, 2 WM3).
WorldVM.start_scene = function(map_id)
    if map_id ~= 0 or not WorldVM.is_scene_record(ReadSpecial(6)) then return end
    local functions = System.WorldMap.entity_functions
    local function_id = functions and functions[8] and functions[8][0]
    local scene_function = function_id and System.WorldMap["world_function_" .. function_id]
    local model = WorldMapModels.models[WorldMapModels.situations[9][8]]
    if not (scene_function and model) then
        print("World map scene: there is no function or model for the Warship")
        return
    end
    local start = WorldVM.first_position(scene_function)
    if not start then
        print("World map scene: the function of the Warship doesn't place it")
        return
    end
    local entity_name = "WorldMap" .. model.name .. "_8"
    EntityContainer[entity_name] = {
        on_start = function(self)
            local entity = entity_manager:get_entity(entity_name)
            if entity == nil then return 0 end
            local x, y, z = entity:get_position()
            WorldVM.scene = {
                entity = entity, entity_name = entity_name, x = x, y = y, z = z,
                direction = start.direction, speed = 0, wait_frames = 0,
            }
            System.WorldMap.specials[4] = start.direction % 256
            local ok, message = pcall(scene_function, System.WorldMap)
            WorldVM.scene = nil
            if not ok then print("World map scene failed: " .. tostring(message)) end
            return 0
        end,
    }
    world_map_module:add_world_model(
        model.name .. "_8", WorldMapModels.situations[9][8], start.x, start.z, model.scale, start.direction,
        0, 0, 0
    )
    local cloud = entity_manager:get_entity("WorldMapCloud")
    if cloud ~= nil then cloud:set_visible(false) end
    entity_manager:set_player_entity(entity_name)
end

--- A vehicle that is this close to the player when the map starts doesn't block them.
WorldVM.OVERLAP_DISTANCE = 0.45

--- Turns the vehicles that are where they were left to the direction that they had. One can have been left
-- where the player appears (the entrance of a place): it isn't solid then, so the player can walk away.
WorldVM.restore_kept_vehicles = function()
    WorldVM.passable = {}
    local cloud = entity_manager:get_entity("WorldMapCloud")
    for name, kept in pairs(WorldVM.kept_vehicles or {}) do
        local entity = entity_manager:get_entity("WorldMap" .. name)
        if entity ~= nil then
            world_map_module:set_model_heading("WorldMap" .. name, kept.direction)
            if cloud ~= nil then
                local x, _, z = entity:get_position()
                local cloud_x, _, cloud_z = cloud:get_position()
                local dx, dz = WorldVM.offset(cloud_x, cloud_z, x, z)
                if math.sqrt(dx ^ 2 + dz ^ 2) < WorldVM.OVERLAP_DISTANCE then
                    entity:set_solid(false)
                    WorldVM.passable["WorldMap" .. name] = true
                end
            end
        end
    end
    WorldVM.kept_vehicles = {}
end

--- The map that wraps around, in meshes.
local MAP_MESHES = {x = 36, z = 28}

--- Gets how far a position is from another one, the shortest way: the overworld wraps around.
-- @param from_x Position to go from.
-- @param from_z Position to go from.
-- @param x Position to go to.
-- @param z Position to go to.
-- @param map_id Map of the module, only 0 wraps around. Default 0.
-- @return The differences in x and z.
WorldVM.offset = function(from_x, from_z, x, z, map_id)
    local dx, dz = x - from_x, z - from_z
    if (map_id or 0) == 0 then
        local width, depth = MAP_MESHES.x * WorldVM.MESH_SIZE, MAP_MESHES.z * WorldVM.MESH_SIZE
        dx = (dx + width / 2) % width - width / 2
        dz = (dz + depth / 2) % depth - depth / 2
    end
    return dx, dz
end

--- Gets a position of the overworld as it is in the map: an entity seen past an edge has one outside of it.
-- @param x Position.
-- @param z Position.
-- @param map_id Map of the module, only 0 wraps around. Default 0.
-- @return The position inside of the map.
WorldVM.wrap = function(x, z, map_id)
    if (map_id or 0) ~= 0 then return x, z end
    return x % (MAP_MESHES.x * WorldVM.MESH_SIZE), z % (MAP_MESHES.z * WorldVM.MESH_SIZE)
end

--- Makes solid again the vehicles that weren't, once the player has walked away from them or is in them.
WorldVM.restore_solid = function()
    if not WorldVM.passable or next(WorldVM.passable) == nil then return end
    local player = entity_manager:get_player_entity()
    if player == nil then return end
    local player_x, _, player_z = player:get_position()
    for name in pairs(WorldVM.passable) do
        local entity = entity_manager:get_entity(name)
        if entity == nil then
            WorldVM.passable[name] = nil
        else
            local x, _, z = entity:get_position()
            local dx, dz = WorldVM.offset(player_x, player_z, x, z)
            if name == player:get_name() or math.sqrt(dx ^ 2 + dz ^ 2) >= WorldVM.OVERLAP_DISTANCE then
                entity:set_solid(true)
                WorldVM.passable[name] = nil
            end
        end
    end
end

--- Where the entities start whose function doesn't always say it, if the game doesn't have where they were
-- either: the Ultimate Weapon once it flies around. It is where its function puts it the first time.
WorldVM.fallback_spawns = {
    [11] = {x = 22 * 8182 / 4096 + 6620 / 4096, z = 18 * 8182 / 4096 + 1196 / 4096, direction = 0},
}

--- Creates the models that the scripts place in a map.
-- @param map_id Map of the module (0 WM0, 1 WM2, 2 WM3).
WorldVM.place_models = function(map_id)
    local situation = WorldVM.get_situation(map_id)
    local set = situation and WorldMapModels.situations[situation]
    if not set then return end
    WorldVM.apply_debug_variables()
    for model_type, hrc in pairs(set) do
        local model = WorldMapModels.models[hrc]
        local exists = WorldVM.loaded_types == nil or WorldVM.loaded_types[model_type]
        if exists and WorldVM.static_types[model_type] and model then
            local spawn = WorldVM.get_spawn(model_type)
                or (WorldSave and WorldSave.kept["weapon_" .. model_type])
                or WorldVM.fallback_spawns[model_type]
            if spawn then
                local rotation = model.rotation or {0, 0, 0}
                world_map_module:add_world_model(
                    model.name .. "_" .. model_type, hrc, spawn.x, spawn.z, model.scale, spawn.direction,
                    rotation[1], rotation[2], rotation[3]
                )
                -- The model plays its default animation (model.animation, the first one if it
                -- is not set: the scenery has a single static one). The others are for events.
                local entity_name = "WorldMap" .. model.name .. "_" .. model_type
                if model.altitude then world_map_module:set_entity_altitude(entity_name, model.altitude) end
                local entity = entity_manager:get_entity(entity_name)
                if entity ~= nil and model.solid == false then entity:set_solid(false) end
                if entity ~= nil and entity:get_animation_count() > 0 then
                    entity:set_default_animation_index(model.animation or 0)
                    entity:play_animation_index(model.animation or 0)
                end
            end
        end
    end
    if map_id == 0 and WorldChocobo then
        -- The colour is the one of the Chocobo of the player (type 19), the wild one is yellow.
        local owned = WorldVM.loaded_types and WorldVM.loaded_types[19]
        WorldChocobo.apply_colours(owned and WorldVM.chocobo_colour or nil, WorldVM.submarine_colour)
    end
    if map_id == 1 and WorldChocobo then
        -- The submarine that the player drives under the water is of the colour that the init of the map asks for too.
        WorldChocobo.apply_submarine_colour(WorldVM.submarine_colour)
    end
    WorldVM.start_scene(map_id)
    if map_id == 0 then
        WorldVM.restore_kept_vehicles()
        -- Before the events, which can move the vehicle that the player is in.
        WorldVM.board_arrival_vehicle()
    end
    -- A scene of the Warship has no other events.
    if WorldEvents then
        if map_id == 0 and WorldVM.is_scene_record(ReadSpecial(6)) then WorldEvents.stop()
        else WorldEvents.start(map_id, situation, WorldVM.loaded_types) end
    end
end

--- Gets the entity name (without "WorldMap") of a type of vehicle.
WorldVM.vehicle_name = function(model_type)
    -- The Chocobo that the story gives later is another type of entity.
    if model_type == 19 then return "Chocobo" end
    for name, vehicle_type in pairs(WorldVM.vehicle_types) do
        if vehicle_type == model_type then return name end
    end
    return nil
end

--- Puts the player in the vehicle that the world is entered in (WorldVM.arrival_vehicle).
WorldVM.board_arrival_vehicle = function()
    local arrival = WorldVM.arrival_vehicle
    WorldVM.arrival_vehicle = nil
    if not arrival then return end
    local entity_name = "WorldMap" .. arrival.name
    local vehicle = EntityContainer[entity_name]
    local player = entity_manager:get_player_entity()
    if player == nil or player:get_name() ~= "WorldMapCloud" or not (vehicle and vehicle:board()) then
        print("World map arrival: could not board " .. arrival.name)
        return
    end
    if arrival.direction then world_map_module:set_model_heading(entity_name, arrival.direction) end
    -- The Highwind goes on at the height that it was left flying at.
    local entity = entity_manager:get_entity(entity_name)
    if arrival.height and entity ~= nil then
        local x, y, z = entity:get_position()
        if arrival.height > y then entity:set_position(x, arrival.height, z) end
    end
    world_map_module:snap_camera()
end

--- The types of entities that the init function of the map (function 1) creates with LoadModel,
-- for the story and the flags that there are. For WM0 it also gives where the player appears when the
-- world is entered from a field (SetActiveEntity... of that function).
-- It also stores in WorldVM.entered_type the type of the vehicle that the player enters the world in.
-- @return A table with the types as keys, and the position of the player (as get_spawn) or nil.
WorldVM.scan_init = function()
    local init = System.WorldMap.world_function_1
    local types = {}
    if not init then return nil end
    local previous_load_model = LoadModel
    local loaded = nil
    LoadModel = function(model_type)
        types[model_type] = true
        loaded = model_type
        return 0
    end
    -- The player enters the vehicle that was loaded last; some records enter two, one after the other.
    local entered = nil
    local previous_enter_vehicle = EnterVehicle
    EnterVehicle = function()
        entered = loaded
        return 0
    end
    -- The init also sets the points of the map (the places that the distances of the scripts are to).
    local points, point = {}, nil
    local previous_point = {SetActivePoint, SetLightMeshCoordinates, SetLightMeshCoordinatesInMesh}
    -- The ones that are lights (the second value) have colours and a size.
    SetActivePoint = function(index, light)
        point = {light = light == 1}
        points[index] = point
        return 0
    end
    local previous_lights = {SetPointAmbientColor, SetPointRadius, SetPointSkyTopColor, SetPointSkyHorizonColor}
    SetPointAmbientColor = function(r, g, b)
        if point then point.ambient = {r, g, b} end
        return 0
    end
    SetPointRadius = function(outer, inner)
        if point then point.radius = {outer, inner} end
        return 0
    end
    SetPointSkyTopColor = function(r, g, b)
        if point then point.sky_top = {r, g, b} end
        return 0
    end
    SetPointSkyHorizonColor = function(r, g, b)
        if point then point.sky_horizon = {r, g, b} end
        return 0
    end
    SetLightMeshCoordinates = function(mesh_x, mesh_y)
        if point then point.mesh_x, point.mesh_y = mesh_x, mesh_y end
        return 0
    end
    SetLightMeshCoordinatesInMesh = function(x, y)
        if point and point.mesh_x then
            point.x = point.mesh_x * WorldVM.MESH_SIZE + x / 4096
            point.z = point.mesh_y * WorldVM.MESH_SIZE + y / 4096
        end
        return 0
    end
    -- And the progress of the story, which changes the terrain.
    local progress = 0
    local previous_progress = SetWorldProgress
    SetWorldProgress = function(value)
        progress = value
        return 0
    end
    -- And the music, in some points of the story.
    local music = nil
    -- And the Meteor in the sky.
    local meteor = false
    local previous_meteor = SetMeteorTexture
    SetMeteorTexture = function(value)
        meteor = value ~= 0
        return 0
    end
    -- And the colours of the Chocobo of the player and of the submarine.
    local chocobo_colour, submarine_colour = nil, nil
    local previous_colours = {SetChocoboType, SetSubmarineColor}
    SetChocoboType = function(colour)
        chocobo_colour = colour
        return 0
    end
    SetSubmarineColor = function(colour)
        submarine_colour = colour
        return 0
    end
    local previous_music = SetWorldMusic
    SetWorldMusic = function(number)
        music = number
        return 0
    end
    Unknown_AKAO = SetWorldMusic
    local player, ok, message = WorldVM.run_sandboxed(function()
        WorldVM.current = {}
        local call_ok, call_message = pcall(init, System.WorldMap)
        local result = WorldVM.current
        WorldVM.current = nil
        return result, call_ok, call_message
    end)
    LoadModel = previous_load_model
    EnterVehicle = previous_enter_vehicle
    WorldVM.entered_type = entered
    SetActivePoint, SetLightMeshCoordinates, SetLightMeshCoordinatesInMesh = unpack(previous_point)
    SetPointAmbientColor, SetPointRadius = previous_lights[1], previous_lights[2]
    SetPointSkyTopColor, SetPointSkyHorizonColor = previous_lights[3], previous_lights[4]
    WorldVM.points = points
    SetWorldMusic = previous_music
    Unknown_AKAO = previous_music
    if WorldMusic then WorldMusic.script_track = music end
    SetWorldProgress = previous_progress
    SetMeteorTexture = previous_meteor
    WorldVM.meteor = meteor
    SetChocoboType, SetSubmarineColor = previous_colours[1], previous_colours[2]
    WorldVM.chocobo_colour, WorldVM.submarine_colour = chocobo_colour, submarine_colour
    WorldVM.progress = progress
    if not ok then
        print("World map init function failed: " .. tostring(message))
        return nil
    end
    local position = nil
    if player.mesh_x and player.mesh_y and player.in_x and player.in_y then
        position = {
            x = player.mesh_x * WorldVM.MESH_SIZE + player.in_x / 4096,
            z = player.mesh_y * WorldVM.MESH_SIZE + player.in_y / 4096,
            direction = player.direction,
        }
    end
    return types, position
end

--- What exists in the overworld after a battle: the init function of the map runs as it does when
-- ff7.exe loads the world again then (ReadSpecial(5) is not 0, and 10 says if the party escaped).
-- @param escaped True if the party escaped.
-- @return The types, as scan_init.
WorldVM.scan_after_battle = function(escaped)
    local specials = System.WorldMap.specials
    local entered_from, flag = specials[5], specials[10]
    specials[5] = 1
    specials[10] = escaped and 1 or 0
    local types = WorldVM.scan_init()
    System.WorldMap.specials[5] = entered_from
    System.WorldMap.specials[10] = flag
    return types
end

--- The position that a field exit gives in the world map.
-- The exit saves x, y (world units of the exit, 16 bits) by the name of its spawn point.
-- @param name Spawn point name given by the field.
-- @return {x, z} in the units of the module, or nil.
WorldVM.arrival_point = function(name)
    if not name or name == "" then return nil end
    if WorldVM.arrivals == nil then
        local chunk = loadfile("./game/world/scripts/world_arrivals.lua")
        WorldArrivals = nil
        if chunk then pcall(chunk) end
        WorldVM.arrivals = WorldArrivals or false
    end
    local exit = WorldVM.arrivals and WorldVM.arrivals[name]
    -- The exits to the world have 0, 0 (all of the ones of the game): the position is in the scripts.
    if not exit or (exit.x == 0 and exit.y == 0) then return nil end
    return {x = exit.x * WorldVM.EXIT_SCALE / 4096, z = exit.y * WorldVM.EXIT_SCALE / 4096}
end

--- Who is seen on the world map, as ff7.exe chooses it (0x75D51E, the value 14 of the scripts): Cloud if in
-- the party, if not Tifa, if not Cid, and Cloud when there is none of them.
-- @return 0 Cloud, 1 Tifa, 2 Cid.
WorldVM.get_leader = function()
    local members = {}
    for slot = 1, Party and Party.MAX or 0 do
        if Party[slot] ~= nil then members[Party[slot]] = true end
    end
    if members[0] then return 0 end
    if members[2] then return 1 end
    if members[8] then return 2 end
    return 0
end

--- Prepares a map before its entities are created: gives the scripts how the world was entered, finds out
-- which entities exist for the story and the flags, and sets where they start.
--
-- The way in is the FIELD.TBL record of the field exit that was used (System.WorldMap.arrival, or
-- WorldMapDebug.arrival to test), 0 if the world wasn't entered from a field. The vehicles that the
-- story hasn't given are hidden, except the ones that the debug data has a spawn for (WorldMapDebug.spawn),
-- which also keep that position. The other ones are where their scripts put them, or at the default of
-- the module if the script doesn't say (their last position is not saved yet).
-- @param map_id Map of the module (0 WM0, 1 WM2, 2 WM3).
WorldVM.prepare = function(map_id)
    WorldVM.map_id = map_id
    WorldVM.apply_debug_variables()
    -- The speeds of walking and of each vehicle (world_settings.lua).
    if WorldMapSettings and WorldMapSettings.speed then
        for name, speed in pairs(WorldMapSettings.speed) do world_map_module:set_speed(name, speed) end
    end
    -- How far the model of the player goes under the ground on some terrains.
    if WorldMapSettings and WorldMapSettings.lowering then
        for name, units in pairs(WorldMapSettings.lowering) do world_map_module:set_lowering(name, units) end
    end
    if WorldMapSettings and WorldMapSettings.fog then
        world_map_module:set_fog(WorldMapSettings.fog.start, WorldMapSettings.fog.finish)
    end
    -- The distance and the angle of the camera for walking and for each vehicle.
    if WorldMapSettings and WorldMapSettings.camera then
        for name, camera in pairs(WorldMapSettings.camera) do
            world_map_module:set_camera(name, camera.distance, camera.pitch)
        end
    end
    System.WorldMap.specials = {}
    -- Where the player entered the field that the world is entered from (EnterFieldScene).
    local entry = System.WorldMap.entry_position
    if entry then
        System.WorldMap.specials[0] = entry.mesh_x
        System.WorldMap.specials[1] = entry.mesh_y
        System.WorldMap.specials[4] = entry.direction
    end
    -- The arrival of a real field exit has priority over the spawn points of the debug data.
    local real_arrival = System.WorldMap.arrival
    local arrival = real_arrival or (WorldMapDebug and WorldMapDebug.arrival) or 0
    System.WorldMap.arrival = nil
    System.WorldMap.specials[5] = 0
    System.WorldMap.specials[6] = arrival
    -- WorldMapDebug.party is the party to test with, after the one that the test menu sets.
    if WorldMapDebug and WorldMapDebug.party then set_party(unpack(WorldMapDebug.party)) end
    -- Who leads the party on the map.
    System.WorldMap.specials[14] = WorldVM.get_leader()
    world_map_module:set_leader(System.WorldMap.specials[14])
    local types, player = WorldVM.scan_init()
    WorldVM.loaded_types = types
    world_map_module:set_terrain_progress(WorldVM.progress or 0)
    world_map_module:set_sky_meteor(WorldVM.meteor or false)
    -- Whether Yuffie can be found, before the first battle can happen.
    if WorldYuffie then world_map_module:set_yuffie_level(WorldYuffie.get_level()) end
    -- The field exit gives the coordinates itself (installer: world_arrivals.lua), they are what counts.
    local point = real_arrival and WorldVM.arrival_point(System.WorldMap.arrival_name)
    System.WorldMap.arrival_name = nil
    if point then
        print("World map arrival: the exit gives " .. point.x .. ", " .. point.z
            .. (player and (" (the scripts of the record say " .. player.x .. ", " .. player.z .. ")") or ""))
        player = point
    elseif arrival ~= 0 then
        -- The exits that place the player by the mesh that he entered from (the chocobo ones) put him at the
        -- corner of that mesh, which can be a mountain: he appears where he entered.
        if entry and entry.x and player
            and math.abs(player.x - entry.mesh_x * WorldVM.MESH_SIZE) < 0.01
            and math.abs(player.z - entry.mesh_y * WorldVM.MESH_SIZE) < 0.01 then
            player = {x = entry.x, z = entry.z}
            print("World map arrival: the player appears where he entered, " .. entry.x .. ", " .. entry.z)
        end
        print("World map arrival: FIELD.TBL record " .. arrival .. (player
            and (", the player appears at " .. player.x .. ", " .. player.z)
            or ", the scripts don't place the player"))
    end
    WorldVM.arrival_vehicle = nil
    local boarding = not System.WorldMap.no_boarding
    System.WorldMap.no_boarding = nil
    if map_id ~= 0 then return end
    local debug_spawn = WorldMapDebug and WorldMapDebug.spawn or {}
    -- The vehicles that are where the player left them, and not where a script puts them.
    WorldVM.kept_vehicles = {}
    WorldVM.passable = {}
    for name, model_type in pairs(WorldVM.vehicle_types) do
        -- The Chocobo that the story gives later is another type of entity.
        if name == "Chocobo" and types and not types[model_type] and types[19] then model_type = 19 end
        local forced = debug_spawn[name] ~= nil
        if types and not types[model_type] and not forced then
            world_map_module:set_vehicle_hidden(name)
        elseif not forced or real_arrival then
            local spawn = WorldVM.get_spawn(model_type)
            local kept = WorldSave and WorldSave.kept[name]
            if spawn then
                world_map_module:set_spawn(name, spawn.x, spawn.z)
            elseif kept then
                world_map_module:set_spawn(name, kept.x, kept.z)
                WorldVM.kept_vehicles[name] = kept
            end
        end
    end
    if arrival ~= 0 and player and (debug_spawn.Cloud == nil or real_arrival) then
        world_map_module:set_spawn("Cloud", player.x, player.z)
    end
    -- Some exits are taken in a vehicle: the player appears in it, where the scripts put the player. Without
    -- an arrival record (0) the scripts enter the submarine, but that isn't a way in from a field.
    local name = boarding and arrival ~= 0 and WorldVM.vehicle_name(WorldVM.entered_type)
    if name then
        local kept = name == "Highwind" and WorldSave and WorldSave.kept[name]
        WorldVM.arrival_vehicle = {
            name = name, direction = player and player.direction, height = kept and kept.y or nil,
        }
        if player and (debug_spawn[name] == nil or real_arrival) then
            world_map_module:set_spawn(name, player.x, player.z)
        end
        WorldVM.kept_vehicles[name] = nil
    end
end
