--- The chocobo race (minigame 1).
--
-- game/minigame/chocobo/chocobo.lua, which the installer writes from the data of the game, has the guides of the
-- long and the short track, the lanes of the computer racers and their stats.
Chocobo = {}

local TRACKS = {long = 0, short = 1}

--- Loads the guides of the tracks into the module.
--
-- @return True if the data is installed.
Chocobo.load = function()
    local chunk = loadfile("game/minigame/chocobo/chocobo.lua")
    if chunk == nil then return false end
    ChocoboData = nil
    chunk()
    if ChocoboData == nil or ChocoboData.tracks == nil then return false end
    chocobo_module:clear()
    for name, number in pairs(TRACKS) do
        local track = ChocoboData.tracks[name]
        if track ~= nil then
            for _, guide in ipairs(track.guides) do chocobo_module:add_guide(number, guide) end
            if track.sprint_guide ~= nil then chocobo_module:set_sprint_guide(number, track.sprint_guide) end
        end
    end
    for _, stats in ipairs(ChocoboData.classes or {}) do chocobo_module:add_class(stats) end
    return true
end

--- Shows a track from a camera that goes along it, until Chocobo.hide.
--
-- @param name "long" or "short".
-- @return True if it is shown.
Chocobo.view = function(name)
    if not Chocobo.load() then
        print("The data of the chocobo race is not installed.")
        return false
    end
    return chocobo_module:start(TRACKS[name or "long"])
end

--- Removes the track.
Chocobo.hide = function()
    chocobo_module:stop()
end

--- The stats of the chocobo of the player, from the variables that the field sets.
--
-- @return A table for chocobo_module:start_race.
Chocobo.player_stats = function()
    local terrain = {[1] = 1, [2] = 2, [3] = 0}
    local stats = {
        dash = Banks[12][10], run = Banks[12][12], response = Banks[11][14], handling = Banks[11][15],
        cunning = Banks[11][16], type = Banks[11][18], terrain = terrain[Banks[11][17]] or 3,
        stamina = Banks[12][26]
    }
    -- Without a chocobo (the debug room) the race has these.
    if stats.dash == 0 then stats.dash = 3500 end
    if stats.run == 0 then stats.run = 2600 end
    if stats.response == 0 then stats.response = 50 end
    if stats.handling == 0 then stats.handling = 75 end
    if stats.cunning == 0 then stats.cunning = 50 end
    if stats.stamina == 0 then stats.stamina = 4000 end
    return stats
end

--- The models of the racers: the first three of the table of the code are the chocobo and two riders.
--
-- @return A table for chocobo_module:start_race, empty if the models are not installed.
Chocobo.models = function()
    local models = ChocoboData.models
    if models == nil or #models < 3 then return {} end
    return {
        chocobo = models[1].name, player_rider = models[3].name, opponent_rider = models[2].name,
        animations = {models[1].animations, models[3].animations, models[2].animations},
        tints = ChocoboData.tints, scale = Chocobo.model_scale, rider_offset = Chocobo.rider_offset,
    }
end

-- How big the models are drawn and where the riders sit, in units of the model.
Chocobo.model_scale = 6
Chocobo.rider_offset = {0, 12, 0}

--- Plays the race. Must be called from a script, as it waits until it ends.
--
-- Banks[11][7] picks the short track (0x761a7e). The result is left where the fields read it: the place of the player minus one in Banks[11][25].
--
-- @param story True for the race of the story (the long track).
-- @return False if its data is not installed, and then nothing is played.
Chocobo.play = function(story)
    if not Chocobo.load() then return false end
    local track = TRACKS[Banks[11][7] ~= 0 and "short" or "long"]
    if not chocobo_module:start_race(track, Chocobo.player_stats(), math.min(Banks[11][23], 3), 0,
        Chocobo.models()) then
        return false
    end
    entity_manager:set_field_display(false)
    local hud = UiContainer ~= nil and UiContainer.ChocoboHud or nil
    if hud ~= nil then hud:show() end
    screen_fade:fade(1, 0, 0, 0, 8)
    -- The count to the start: the race waits, the chocobos stand in the row.
    local FRAMES = 30
    chocobo_module:set_frozen(true)
    while chocobo_module:get_clock() < 4 * FRAMES do
        local clock = chocobo_module:get_clock()
        if hud ~= nil then
            hud:banner(clock < 3 * FRAMES and tostring(3 - math.floor(clock / FRAMES)) or "GO")
            hud:update(chocobo_module:get_rank(), 0, chocobo_module:get_stamina())
        end
        script:wait(0)
    end
    chocobo_module:set_frozen(false)
    local banner_end = chocobo_module:get_clock() + FRAMES
    while not chocobo_module:is_player_finished() do
        if hud ~= nil then
            if chocobo_module:get_clock() > banner_end then hud:banner(nil) end
            hud:update(chocobo_module:get_rank(), chocobo_module:get_time(), chocobo_module:get_stamina())
        end
        script:wait(0)
    end
    if hud ~= nil then hud:banner(tostring(chocobo_module:get_place())) end
    -- The others run on for a moment, the player sees the end.
    for _ = 1, 90 do script:wait(0) end
    Banks[11][25] = chocobo_module:get_place() - 1
    screen_fade:fade(2, 0, 0, 0, 8)
    screen_fade:wait()
    if hud ~= nil then hud:hide() end
    chocobo_module:stop()
    entity_manager:set_field_display(true)
    return true
end
