--- The snowboard minigame (minigames 2 and 6).
--
-- game/minigame/snowboard/snowboard.lua, which the installer writes from ff7.exe, has the courses of the story
-- and of the Gold Saucer: their blocks and tracks, the poles that stand where there is no scenery, the sky, and
-- how the riders ride (ride). game/minigame/snowboard/snowboard_riders.lua has the parts and poses of the riders.
-- Cloud rides down the course; with data installed by an older version, the course is only shown.
Snowboard = {}

--- Gives the module a course.
--
-- @param course SnowboardData.story or SnowboardData.gold_saucer.
-- @return False if the course doesn't fit.
Snowboard.set_up_course = function(course)
    snowboard_module:clear()
    for _, block in ipairs(course.blocks) do
        if not snowboard_module:add_block(block.header, block.points, block.colours, block.triangles) then
            return false
        end
    end
    for _, track in ipairs(course.tracks) do
        if not snowboard_module:add_track(
          track.previous, track.next[1], track.next[2], track.blocks, track.positions, track.yaws, track.scenery
        ) then
            return false
        end
    end
    snowboard_module:set_poles(course.pole, SnowboardData.pole_points)
    -- Data installed by an older version has no ride: then the course is only shown.
    for index, block in ipairs(course.blocks) do
        if block.measures ~= nil and block.ground ~= nil then
            snowboard_module:set_block_ride(index - 1, block.measures, block.ground)
        end
    end
    for index, track in ipairs(course.tracks) do
        if track.flags ~= nil then snowboard_module:set_track_ride(index - 1, track.flags, track.closed == true) end
    end
    return true
end

--- Gives the module how to ride, and the rider.
--
-- @param rider The number of the rider, from 1.
-- @return False if the data has no ride or no such rider.
Snowboard.set_up_ride = function(rider)
    local ride = SnowboardData.ride
    if ride == nil or ride.riders == nil or ride.riders[rider] == nil then return false end
    if SnowboardRiders == nil then
        local riders = loadfile("game/minigame/snowboard/snowboard_riders.lua")
        if riders == nil then return false end
        riders()
    end
    if SnowboardRiders == nil or SnowboardRiders[rider] == nil then return false end
    for name, value in pairs(ride.constants) do snowboard_module:set_ride_constant(name, value) end
    snowboard_module:set_ride_tables(ride)
    return snowboard_module:set_rider(ride.riders[rider], SnowboardRiders[rider])
end

--- Plays the minigame. Must be called from a script, as it waits until it ends.
--
-- @param story True for the course of the story, false for the one of the Gold Saucer.
-- @return False if its data is not installed, and then nothing is played.
Snowboard.play = function(story)
    if SnowboardData == nil then
        local data = loadfile("game/minigame/snowboard/snowboard.lua")
        if data == nil then return false end
        data()
    end
    local course = story and SnowboardData.story or SnowboardData.gold_saucer
    if course == nil or not Snowboard.set_up_course(course) then return false end
    -- Data installed by an older version has no sky.
    if SnowboardData.sky ~= nil then snowboard_module:set_sky(SnowboardData.sky, story) end
    -- Cloud rides the first rider of ff7.exe in the story. TODO: the Gold Saucer picks the rider of its course.
    Snowboard.set_up_ride(1)
    if not snowboard_module:start(story and "ev" or "gs") then return false end
    entity_manager:set_field_display(false)
    screen_fade:fade(1, 0, 0, 0, 8)
    while not snowboard_module:is_finished() do script:wait(0) end
    screen_fade:fade(2, 0, 0, 0, 8)
    screen_fade:wait()
    snowboard_module:stop()
    entity_manager:set_field_display(true)
    return true
end
