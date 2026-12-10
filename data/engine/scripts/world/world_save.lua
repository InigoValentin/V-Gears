--[[
Saving and loading a game on the world map.

A game saved on the world map has an empty field name in its location, and keeps the rest in settings of
the savemap, which are integers: "world_map" (the map of the module), "world_vehicle" (the entity that the
player controls, an index of WorldSave.entities) and, for each entity, its position, direction and flags. In
the underwater and snow maps the entities of the overworld are saved too, as the submarine needs them to
surface. The story and the vehicles that exist are in the data banks, saved as in a field.

Where the vehicles are is also kept while the player is in a field (WorldSave.kept), and saved in every game,
as settings "kept_<name>_...". So are the weapons that move, as ff7.exe keeps them. The view of the camera and the snow poles are saved with a game of the world.
]]

WorldSave = WorldSave or {}

--- Name of the location when the names of the areas are not installed or the area is unknown.
WorldSave.default_location_name = "World Map"

--- Regions of the names of the maps that have one name only: the underwater one (WM2) and the snow
-- one (WM3, whose terrain has the region of the Icicle Area).
local MAP_REGIONS = {[1] = 18, [2] = 19}

--- Names of the areas, by region (written by the installer). nil until they are read.
local area_names = nil

--- Name of the location that the save slots and the main menu show: the area where the player is.
WorldSave.get_location_name = function()
    if area_names == nil then
        local chunk = loadfile("./game/world/scripts/world_area_names.lua")
        WorldAreaNames = nil
        if chunk then pcall(chunk) end
        area_names = WorldAreaNames or false
    end
    local region = MAP_REGIONS[world_map_module:get_map_id()] or world_map_module:get_region()
    return area_names and area_names[region] or WorldSave.default_location_name
end

--- Entities of the world map that are saved, without the prefix "WorldMap".
WorldSave.entities = {"Cloud", "Chocobo", "Highwind", "Buggy", "Submarine", "TinyBronco"}

--- The positions are saved as integers: this is the value of one world unit.
local SCALE = 65536

--- Writes the state of an entity to the current savemap.
-- All the values are written even if it doesn't exist, so what an older save of this game had is replaced.
local function save_entity(name, prefix, overworld)
    local found, x, y, z, direction, flags = world_map_module:get_entity_state("WorldMap" .. name, overworld)
    local key = prefix .. name
    savemap_manager:set_setting(key .. "_found", found and 1 or 0)
    savemap_manager:set_setting(key .. "_x", math.floor(x * SCALE + 0.5))
    savemap_manager:set_setting(key .. "_y", math.floor(y * SCALE + 0.5))
    savemap_manager:set_setting(key .. "_z", math.floor(z * SCALE + 0.5))
    savemap_manager:set_setting(key .. "_direction", direction)
    savemap_manager:set_setting(key .. "_flags", flags)
end

--- Puts an entity as it was saved.
local function load_entity(slot, name, prefix, overworld)
    local key = prefix .. name
    if savemap_manager:get_slot_setting(slot, key .. "_found") ~= 1 then return end
    world_map_module:set_entity_state(
        "WorldMap" .. name, overworld,
        savemap_manager:get_slot_setting(slot, key .. "_x") / SCALE,
        savemap_manager:get_slot_setting(slot, key .. "_y") / SCALE,
        savemap_manager:get_slot_setting(slot, key .. "_z") / SCALE,
        savemap_manager:get_slot_setting(slot, key .. "_direction"),
        savemap_manager:get_slot_setting(slot, key .. "_flags")
    )
end

--- Where the vehicles were left in the overworld, by name: {x, y, z, direction}. The weapons are
-- "weapon_<type>".
WorldSave.kept = WorldSave.kept or {}

--- The types of the weapons whose place is kept: Diamond, Ultimate and Ruby. ff7.exe has one place for the
-- three in its saved game (the table at 0x95F540), and none for the Emerald one.
WorldSave.WEAPON_TYPES = {10, 11, 29}

--- All the names that WorldSave.kept can have.
local function kept_names()
    local names = {}
    for _, name in ipairs(WorldSave.entities) do names[#names + 1] = name end
    for _, model_type in ipairs(WorldSave.WEAPON_TYPES) do names[#names + 1] = "weapon_" .. model_type end
    return names
end

--- Keeps where an entity of the overworld is.
local function keep(key, entity_name, overworld)
    local found, x, y, z, direction, flags = world_map_module:get_entity_state(entity_name, overworld)
    if not found then return end
    -- One that isn't visible isn't anywhere: the story hasn't given it, or it is gone.
    if flags % 2 == 1 then WorldSave.kept[key] = {x = x, y = y, z = z, direction = direction}
    else WorldSave.kept[key] = nil end
end

--- Keeps where the vehicles and the weapons are, when the player leaves the world map.
WorldSave.keep_vehicles = function()
    if not world_map_module:is_active() then return end
    local overworld = world_map_module:get_map_id() ~= 0
    for _, name in ipairs(WorldSave.entities) do
        if name ~= "Cloud" then keep(name, "WorldMap" .. name, overworld) end
    end
    local situation = WorldVM and WorldVM.get_situation(0)
    local set = situation and WorldMapModels.situations[situation]
    for _, model_type in ipairs(WorldSave.WEAPON_TYPES) do
        local model = set and WorldMapModels.models[set[model_type]]
        if model then
            keep("weapon_" .. model_type, "WorldMap" .. model.name .. "_" .. model_type, overworld)
        end
    end
end

--- Writes the kept positions to the current savemap.
WorldSave.write_kept = function()
    for _, name in ipairs(kept_names()) do
        local kept = WorldSave.kept[name]
        local key = "kept_" .. name
        if kept then
            savemap_manager:set_setting(key .. "_x", math.floor(kept.x * SCALE + 0.5))
            savemap_manager:set_setting(key .. "_z", math.floor(kept.z * SCALE + 0.5))
            savemap_manager:set_setting(key .. "_direction", kept.direction)
            if kept.y then savemap_manager:set_setting(key .. "_y", math.floor(kept.y * SCALE + 0.5)) end
        end
    end
end

--- Reads the kept positions of a saved game.
-- @param slot The slot (0-15).
WorldSave.read_kept = function(slot)
    WorldSave.kept = {}
    for _, name in ipairs(kept_names()) do
        local key = "kept_" .. name
        if savemap_manager:is_slot_setting_set(slot, key .. "_x") then
            WorldSave.kept[name] = {
                x = savemap_manager:get_slot_setting(slot, key .. "_x") / SCALE,
                y = savemap_manager:is_slot_setting_set(slot, key .. "_y")
                    and savemap_manager:get_slot_setting(slot, key .. "_y") / SCALE or nil,
                z = savemap_manager:get_slot_setting(slot, key .. "_z") / SCALE,
                direction = savemap_manager:get_slot_setting(slot, key .. "_direction"),
            }
        end
    end
end

--- True if the engine has a function of the world map module (older engines lack the newer ones, and asking an
-- engine object for what it doesn't have may fail).
local function module_has(name)
    local ok, value = pcall(function() return world_map_module[name] end)
    return ok and value ~= nil
end

--- Number of poles that can be in the snow map.
local SNOW_POLES = 4

--- Writes the view of the camera and the snow poles.
local function save_view(map_id)
    savemap_manager:set_setting("world_camera", math.floor(world_map_module:get_camera_yaw() * SCALE + 0.5))
    -- ff7.exe saves the view too (bits 12 and 13 of the word 0xdb22bc, read at 0x75cebe).
    -- Older engines have no views.
    if module_has("get_camera_view") then
        savemap_manager:set_setting("world_camera_view", world_map_module:get_camera_view())
    end
    if map_id ~= 2 then return end
    for index = 0, SNOW_POLES - 1 do
        local pole = world_map_module:get_snow_pole_name(index)
        if pole ~= "" then
            local found, x, _, z = world_map_module:get_entity_state(pole, false)
            if found then
                savemap_manager:set_setting("world_pole" .. index .. "_x", math.floor(x * SCALE + 0.5))
                savemap_manager:set_setting("world_pole" .. index .. "_z", math.floor(z * SCALE + 0.5))
            end
        end
    end
end

--- Puts the view of the camera and the snow poles of a saved game.
local function load_view(slot, map_id)
    if module_has("set_camera_view") and savemap_manager:is_slot_setting_set(slot, "world_camera_view") then
        world_map_module:set_camera_view(savemap_manager:get_slot_setting(slot, "world_camera_view"))
    end
    if savemap_manager:is_slot_setting_set(slot, "world_camera") then
        world_map_module:set_camera_yaw(savemap_manager:get_slot_setting(slot, "world_camera") / SCALE)
    end
    if map_id ~= 2 then return end
    for index = 0, SNOW_POLES - 1 do
        local key = "world_pole" .. index
        if savemap_manager:is_slot_setting_set(slot, key .. "_x") then
            world_map_module:place_snow_pole(
                savemap_manager:get_slot_setting(slot, key .. "_x") / SCALE,
                savemap_manager:get_slot_setting(slot, key .. "_z") / SCALE
            )
        end
    end
end

--- Writes the location and the state of the world to the current savemap.
WorldSave.save = function()
    local map_id = world_map_module:get_map_id()
    local player = entity_manager:get_player_entity()
    local x, y, z = player:get_position()
    savemap_manager:set_location(x, y, z, 0, 0, "", WorldSave.get_location_name())
    savemap_manager:set_setting("world_map", map_id)
    WorldSave.keep_vehicles()
    WorldSave.write_kept()
    save_view(map_id)
    for index, name in ipairs(WorldSave.entities) do
        if player:get_name() == "WorldMap" .. name then
            savemap_manager:set_setting("world_vehicle", index)
        end
        save_entity(name, "world_", false)
        if map_id ~= 0 then save_entity(name, "world_overworld_", true) end
    end
end

--- If a saved game was saved on the world map.
-- @param slot The slot (0-15).
WorldSave.is_world_slot = function(slot)
    return savemap_manager:get_slot_location_field(slot) == ""
        and savemap_manager:is_slot_setting_set(slot, "world_map")
end

--- Goes to the world map of a saved game. The data banks and the party have to be loaded already.
-- @param slot The slot (0-15).
WorldSave.load = function(slot)
    local map_id = savemap_manager:get_slot_setting(slot, "world_map")
    local vehicle = WorldSave.entities[savemap_manager:get_slot_setting(slot, "world_vehicle")]
    script:request_end_sync(Script.UI, "Fade", "fade_out", 0)
    prepare_world_map()
    System.WorldMap.arrival = nil
    System.WorldMap.arrival_name = nil
    System.WorldMap.entry_position = nil
    -- The vehicle is the saved one.
    System.WorldMap.no_boarding = true
    world_map_module:enter(map_id)
    -- The underwater map is played with the submarine, which is in control already.
    if map_id == 0 and vehicle and vehicle ~= "Cloud" then
        local container = EntityContainer["WorldMap" .. vehicle]
        if not (container and container:board()) then
            print("Could not board the vehicle of the saved game: " .. vehicle)
            vehicle = nil
        end
    end
    -- After boarding, which moves and hides entities.
    world_map_module:clear_overworld_state()
    for _, name in ipairs(WorldSave.entities) do
        -- If the vehicle couldn't be boarded, Cloud stays where the map put him, visible.
        if vehicle or name ~= "Cloud" then load_entity(slot, name, "world_", false) end
        if map_id ~= 0 then load_entity(slot, name, "world_overworld_", true) end
    end
    load_view(slot, map_id)
    world_map_module:snap_camera()
    player_lock(false)
    script:request_end_sync(Script.UI, "Fade", "fade_in", 0)
end
