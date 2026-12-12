--- The motorbike chase (minigame 0).
--
-- game/minigame/highway/highway.lua, which the installer writes from the data of the game and ff7.exe,
-- says how long it lasts, the shape of the road and its scenery, the numbers of the rules and the models.
-- The results are applied as ff7.exe does:
--
-- - Story (Banks[3][115] is 0): the HP of each of the first five characters is scaled by the health
--   it ends with, out of the full health, keeping at least 1.
-- - Arcade (Banks[3][115] is 1): the score and the best score go to the variables 107 and 109 of
--   the banks 11 and 12.
Highway = {}

local CHARACTER_COUNT = 5

--- Scales the HP of the characters by the health they ended the chase with.
--
-- @param health Health of the characters 0 to 4.
-- @param health_full The health they started with.
Highway.apply_story_results = function(health, health_full)
    for id = 0, CHARACTER_COUNT - 1 do
        local character = Characters[id]
        if character ~= nil then
            local hp = math.floor(character.stats.hp.current * health[id] / health_full)
            character.stats.hp.current = math.max(1, hp)
        end
    end
end

--- Stores the score of the arcade version.
--
-- @param score The score.
Highway.apply_arcade_results = function(score)
    score = math.min(score, 0xFFFF)
    local best = math.max(score, Banks[12][109])
    -- The scripts keep the 8 and the 16 bit variables apart, so both are written.
    for address, value in pairs({[107] = score, [109] = best}) do
        Banks[12][address] = value
        Banks[11][address] = value % 256
        Banks[11][address + 1] = math.floor(value / 256)
    end
end

--- Gives the chase the road of one of its versions, with its scenery.
local function set_up_road(chase)
    for _, s in ipairs(chase.road) do
        highway_module:add_stretch(s[1], s[2], s[3], s[4], s[5], s[6], s[7])
    end
    for _, surface in ipairs(chase.surfaces) do
        highway_module:add_surface()
        for _, texture in ipairs(surface) do highway_module:add_surface_tile(texture) end
    end
    -- Seven numbers per piece, see the installer.
    local p = chase.pieces
    for i = 1, #p, 7 do
        highway_module:add_piece(p[i], p[i + 1], p[i + 2], p[i + 3], p[i + 4], p[i + 5], p[i + 6])
    end
    for _, change in ipairs(chase.switches) do
        highway_module:add_switch(change[1], change[2], change[3])
    end
    -- The pieces and the layers of the background are numbered from 0.
    for i, name in ipairs(HighwayData.piece_names) do highway_module:set_piece_name(i - 1, name) end
    for _, name in ipairs(HighwayData.asphalt) do highway_module:add_asphalt(name) end
    for _, name in ipairs(HighwayData.barriers) do highway_module:add_barrier(name) end
    for i, piece in ipairs(HighwayData.background) do highway_module:set_background(i - 1, piece) end
    highway_module:set_scales(
        HighwayData.model_scale, HighwayData.piece_scale, HighwayData.background_scale,
        HighwayData.background_drop
    )
end

--- Gives the chase its camera: the recorded paths and when it changes, and when its ending starts.
local function set_up_camera(chase)
    highway_module:set_camera_fov(HighwayData.camera_fov)
    -- Three numbers per frame of a path.
    for _, path in ipairs(HighwayData.paths) do
        highway_module:add_path()
        for i = 1, #path, 3 do highway_module:add_path_frame(path[i], path[i + 1], path[i + 2]) end
    end
    for _, event in ipairs(chase.cameras) do highway_module:add_camera_event(event[1], event[2]) end
    highway_module:set_ending(chase.ending, chase.steer)
end

--- Gives the chase the numbers of its rules, its models, its road and the names of the characters.
local function set_up(chase)
    highway_module:clear()
    set_up_road(chase)
    set_up_camera(chase)
    for name, value in pairs(HighwayData.rules) do
        highway_module:set_rule(name, value)
    end
    for _, model in ipairs(HighwayData.models) do
        highway_module:add_model(model.name)
        for _, animation in ipairs(model.animations) do
            highway_module:add_animation(animation)
        end
    end
    for id = 0, CHARACTER_COUNT - 1 do
        local character = Characters[id]
        if character ~= nil then highway_module:set_name(id, character.name) end
    end
end

--- Plays the chase. Must be called from a script, as it waits until the chase ends.
--
-- @return False if its data is not installed, and then nothing is played.
Highway.play = function()
    if HighwayData == nil then
        local data = loadfile("game/minigame/highway/highway.lua")
        if data == nil then return false end
        data()
    end
    local arcade = Banks[3][115] == 1
    local chase = arcade and HighwayData.arcade or HighwayData.story

    -- Data installed by an older version has no rules, no road, no scale for the models or no camera.
    if HighwayData.rules == nil or chase.road == nil or HighwayData.model_scale == nil
      or HighwayData.paths == nil then
        return false
    end
    set_up(chase)
    local ball = chase.motor_ball or 0
    if not highway_module:start(chase.duration, chase.enemies_leave, ball, chase.road_width, arcade) then
        return false
    end

    entity_manager:set_field_display(false)
    -- The portraits and the health bars, or the scores, drawn over the chase if the installer recorded them.
    local hud = HighwayData.hud ~= nil and UiContainer ~= nil and UiContainer.HighwayHud or nil
    if hud ~= nil then hud:show(HighwayData.hud, arcade, HighwayData.rules.health_full, Banks[12][109]) end
    local function health(id) return highway_module:get_health(id) end
    screen_fade:fade(1, 0, 0, 0, 8)
    while not highway_module:is_finished() do
        if hud ~= nil then hud:update(highway_module:get_frame(), health, highway_module:get_score()) end
        script:wait(0)
    end
    screen_fade:fade(2, 0, 0, 0, 8)
    screen_fade:wait()
    if hud ~= nil then hud:hide() end

    if arcade then
        Highway.apply_arcade_results(highway_module:get_score())
    else
        local health = {}
        for id = 0, CHARACTER_COUNT - 1 do
            health[id] = highway_module:get_health(id)
        end
        Highway.apply_story_results(health, HighwayData.rules.health_full)
    end
    highway_module:stop()
    entity_manager:set_field_display(true)
    return true
end
