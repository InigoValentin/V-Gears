--[[
The Midgar Zolom, the snake of the swamp south of Kalm. It's not in the scripts of the world: ff7.exe
moves it (0x74C4B1 and 0x74C67F). It swims in the swamp, turns to the player when they walk or ride a Chocobo
into it, and runs the system function 7 (the battle) when it reaches them. It has
no model: ff7.exe draws the wake that it leaves, and the module draws something like it.

The positions here are in units of the game (a mesh is 8192) and the angles in 4096 parts of a turn.
]]

WorldZolom = WorldZolom or {}

--- The Zolom moves while the player is in these meshes (0x74C45B).
local ZONE = {x = {24, 32}, z = {14, 22}}
--- Where it starts, from the corner of the mesh (26, 16): one place or the other by where the player is
-- (0x74C2EA), and where it goes back to when it reaches the end of the swamp.
local CORNER = {x = 26 * 8192, z = 16 * 8192}
local START_NORTH = {x = 8200, z = 25400}
local START_SOUTH = {x = 7500, z = 4600}
local START_LIMIT_Z = 146072
local CENTRE = {x = 10000, z = 15000}
--- The distance (added over both axes) at which it attacks, and the one under which it doesn't turn more.
local ATTACK_DISTANCE = 200
local CHASE_LIMIT = 300
--- The distance that ff7.exe moves it in each frame, which the turns go with, and its frames per second.
local ORIGINAL_STEP = 100
local FPS = 30
--- Where the player is put after escaping, on the side of the swamp that they came from.
local EAST = {mesh_x = 27, mesh_z = 17, x = 6978, z = 1847, direction = 224}
local WEST = {mesh_x = 26, mesh_z = 18, x = 3261, z = 4070, direction = 96}

--- Forgets the Zolom, when the events of a map start.
WorldZolom.reset = function()
    WorldZolom.state = nil
    -- A count that is going on (after its battle) keeps it away.
    WorldZolom.fought = Read(897) > 0
    WorldZolom.frames = 0
end

local function to_world(units)
    return units / 8192 * WorldVM.MESH_SIZE
end

local function to_units(world)
    return world / WorldVM.MESH_SIZE * 8192
end

local function is_swamp(x, z)
    return world_map_module:get_terrain_type_at(to_world(x), to_world(z)) == "SWAMP"
end

--- Adds where the Zolom is to its wake, or removes the wake. ff7.exe adds a place in each frame, when the Zolom
-- moves 100 units; here it moves faster, so there is a place for each 100 units, as the wake looks in the original.
local function show(state, visible)
    local radians = state.angle * 2 * math.pi / 4096
    if not visible then
        state.wake = nil
        world_map_module:set_wake(to_world(state.x), to_world(state.z), radians, false)
        return
    end
    local last = state.wake
    -- When it goes back to the middle of the swamp the wake starts again.
    if last ~= nil and math.abs(state.x - last.x) + math.abs(state.z - last.z) > 20 * ORIGINAL_STEP then
        last = nil
        world_map_module:set_wake(to_world(state.x), to_world(state.z), radians, false)
    end
    if last == nil then
        world_map_module:set_wake(to_world(state.x), to_world(state.z), radians, true)
    else
        local dx, dz = state.x - last.x, state.z - last.z
        local distance = math.sqrt(dx * dx + dz * dz)
        local places = math.floor(distance / ORIGINAL_STEP)
        if places == 0 then return end
        local x, z
        for place = 1, places do
            local t = place * ORIGINAL_STEP / distance
            x, z = last.x + dx * t, last.z + dz * t
            world_map_module:set_wake(to_world(x), to_world(z), radians, true)
        end
        state.wake = {x = x, z = z}
        return
    end
    state.wake = {x = state.x, z = state.z}
end

local function spawn(player_z)
    local start = player_z < START_LIMIT_Z and START_NORTH or START_SOUTH
    return {x = CORNER.x + start.x, z = CORNER.z + start.z, angle = 1024, turn = 0, timer = 0}
end

--- A frame of ff7.exe: the Zolom moves, and attacks if it reaches the player.
-- @param state The Zolom.
-- @param player Position of the player.
-- @param hunted True if the player walks or rides a Chocobo.
-- @param in_swamp True if such a player is in the swamp.
-- @param step Distance of the frame.
-- @return True if it attacks.
local function frame(state, player, hunted, in_swamp, step)
    local function distance(x, z) return math.abs(player.x - x) + math.abs(player.z - z) end
    local now = distance(state.x, state.z)
    if hunted and now <= math.max(ATTACK_DISTANCE, step) then return true end
    local turns = step / ORIGINAL_STEP
    local function ahead(angle)
        local radians = angle * 2 * math.pi / 4096
        return state.x + math.sin(radians) * step, state.z + math.cos(radians) * step
    end
    if in_swamp then
        -- Straight on, or turned to the side that gets closer to the player.
        local amount = now > CHASE_LIMIT and 300000 / now * turns or 0
        local best, best_distance = state.angle, distance(ahead(state.angle))
        for _, angle in ipairs({state.angle + amount, state.angle - amount}) do
            local d = distance(ahead(angle))
            if d < best_distance then best, best_distance = angle, d end
        end
        state.angle = best
    else
        -- It wanders: a new turn every now and then.
        state.timer = state.timer - 1
        if state.timer <= 0 then
            state.timer = math.floor((math.random(0, 255) + 64) / 4)
            state.turn = (math.random(0, 255) - 128) / 4
        end
        state.angle = state.angle + state.turn * turns
    end
    state.angle = state.angle % 4096
    local x, z = ahead(state.angle)
    if is_swamp(x, z) then
        state.x, state.z = x, z
    else
        -- The end of the swamp: back to the middle, turning around.
        state.x = (state.x * 63 + CORNER.x + CENTRE.x) / 64
        state.z = (state.z * 63 + CORNER.z + CENTRE.z) / 64
        state.angle = (state.angle + 2048) % 4096
    end
    return false
end

--- A frame of the events of the map.
-- @param fps Frames of the events for each second.
WorldZolom.tick = function(fps)
    local player = entity_manager:get_player_entity()
    if WorldEvents.map_id ~= 0 or player == nil then return end
    local x, _, z = player:get_position()
    local at = {x = to_units(x), z = to_units(z)}
    local inside = at.x >= ZONE.x[1] * 8192 and at.x < ZONE.x[2] * 8192
        and at.z >= ZONE.z[1] * 8192 and at.z < ZONE.z[2] * 8192
    if not inside then
        -- Far away: it will start again.
        if WorldZolom.state then show(WorldZolom.state, false) end
        WorldZolom.state = nil
        return
    end
    if WorldZolom.fought then
        -- After its battle it stays away while the scripts count down (system function 8, that ends calling
        -- 0x320, which brings it back). How often ff7.exe runs it has not been checked: once a frame here.
        if Read(897) > 0 then WorldEvents.run_system(8)
        else WorldZolom.fought = false
        end
        return
    end
    local name = player:get_name()
    local hunted = name == "WorldMapCloud" or name == "WorldMapChocobo"
    local in_swamp = hunted and world_map_module:get_terrain_type_under_entity(name) == "SWAMP"
    -- The side that the player comes from (the value 11 of the scripts).
    if not in_swamp then WorldZolom.side = at.x > 27 * 8192 and 1 or 0 end
    WorldZolom.state = WorldZolom.state or spawn(at.z)
    local state = WorldZolom.state
    local speed = (WorldMapSettings and WorldMapSettings.speed and WorldMapSettings.speed.zolom) or 1.1
    local step = to_units(speed) / FPS
    -- The frames of ff7.exe that fit in one of the events.
    WorldZolom.frames = (WorldZolom.frames or 0) + FPS / fps
    while WorldZolom.frames >= 1 do
        WorldZolom.frames = WorldZolom.frames - 1
        if frame(state, at, hunted, in_swamp, step) then
            if WorldEvents.run_system(7) then
                WorldZolom.fought = true
                show(state, false)
            end
            return
        end
        show(state, true)
    end
end

--- After the battle with it, as the init of the map does when ff7.exe loads it again: a player that
-- escaped is put out of the swamp.
-- @param escaped True if the party escaped.
WorldZolom.after_battle = function(escaped)
    -- It doesn't come back until the player goes away.
    WorldZolom.fought = true
    if ReadBit(7200) == 0 then return end
    WriteBit(7200, 0)
    if not escaped then
        Write(897, 90)
        return
    end
    local place = ReadBit(7201) ~= 0 and EAST or WEST
    local player = entity_manager:get_player_entity()
    if player == nil then return end
    local x, _, z = player:get_position()
    world_map_module:move_entity(
        player:get_name(),
        place.mesh_x * WorldVM.MESH_SIZE + place.x / 4096 - x,
        place.mesh_z * WorldVM.MESH_SIZE + place.z / 4096 - z
    )
    world_map_module:set_model_heading(player:get_name(), place.direction)
    world_map_module:snap_camera()
end
