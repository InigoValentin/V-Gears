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

--- Builds the board of prizes of a race, as the code of the game does.
--
-- Three different prizes are picked from the table of the class of the race, a special one (there is one at most) goes
-- to the last place, and they are mixed on 15 cells: 7 of the first prize, 5 of the second one, 3 of the third. Each
-- cell is a pair of racers (see ChocoboData.board.pairs).
--
-- @param race_class The class of the race, 0 to 3.
-- @param progress The progress of the story (Banks[2][0]); the late prizes need ChocoboData.board.late_progress.
-- @return A table of 3 columns of 5 rows (board[column + 1][row + 1]) of prize ids.
Chocobo.make_board = function(race_class, progress)
    local data = ChocoboData.board
    local entries = data.tables[race_class + 1]
    local chosen = {}
    local special = nil
    local has_special = false
    while #chosen < 3 do
        local entry = entries[math.random(#entries)]
        local taken = false
        for _, id in ipairs(chosen) do
            if id == entry[1] then taken = true end
        end
        if not taken and not (has_special and entry[3]) then
            if not entry[2] or progress >= data.late_progress then chosen[#chosen + 1] = entry[1] end
            -- The code takes the special prize as picked even when a late one is not given yet.
            if entry[3] then
                special = entry[1]
                has_special = true
            end
        end
    end
    table.sort(chosen)
    if special ~= nil then
        if chosen[1] == special then
            chosen[1] = chosen[3]
            chosen[3] = special
        elseif chosen[2] == special then
            chosen[2] = chosen[3]
            chosen[3] = special
        end
    end
    local slots = {}
    for i = 1, 15 do slots[i] = i <= 7 and chosen[1] or (i <= 12 and chosen[2] or chosen[3]) end
    for _ = 1, 100 do
        local a = math.random(15)
        local b = math.random(15)
        slots[a], slots[b] = slots[b], slots[a]
    end
    local board = {}
    for column = 1, 3 do
        board[column] = {}
        for row = 1, 5 do board[column][row] = slots[(column - 1) * 5 + row] end
    end
    return board
end

--- The prize of a race: the one in the cell of the first two racers, if it is one of the player.
--
-- When the player rides, the cells of the pairs that have the player are the player's; the others are for those who
-- watch a race and bet.
--
-- @param board A board of Chocobo.make_board.
-- @param first The racer that came first, from 0; the player is 0.
-- @param second The racer that came second.
-- @param marked A function that tells if a pair (the lower racer, the higher one) is marked; the player's by default.
-- @return The number of the prize for the fields (Banks[11][28]), nil if the cell is not marked.
Chocobo.prize = function(board, first, second, marked)
    local low = math.min(first, second)
    local high = math.max(first, second)
    if marked == nil then marked = function(a, b) return a == 0 end end
    if not marked(low, high) then return nil end
    for _, pair in ipairs(ChocoboData.board.pairs) do
        if pair[1] == low and pair[2] == high then
            return ChocoboData.board.prizes[board[pair[4] + 1][pair[3] + 1] + 1]
        end
    end
    return nil
end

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
    -- The others run on for a moment, the player sees the end; the first two have to be in for the prize.
    for _ = 1, 90 do script:wait(0) end
    local top = chocobo_module:get_top_two()
    for _ = 1, 900 do
        if #top == 2 then break end
        script:wait(0)
        top = chocobo_module:get_top_two()
    end
    Banks[11][25] = chocobo_module:get_place() - 1
    -- The prize, if the player is one of the first two (the field reads it from Banks[11][28], 255 is none).
    if #top == 2 and ChocoboData.board ~= nil then
        local prize = Chocobo.prize(Chocobo.make_board(math.min(Banks[11][23], 3), Banks[2][0]), top[1], top[2])
        if prize ~= nil then Banks[11][28] = prize end
    end
    screen_fade:fade(2, 0, 0, 0, 8)
    screen_fade:wait()
    if hud ~= nil then hud:hide() end
    chocobo_module:stop()
    entity_manager:set_field_display(true)
    return true
end
