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
            for _, object in ipairs(track.sprites or {}) do chocobo_module:add_scenery(number, object) end
        end
    end
    for _, stats in ipairs(ChocoboData.classes or {}) do chocobo_module:add_class(stats) end
    chocobo_module:set_camera_fov(ChocoboData.camera_fov or 0)
    local camera = ChocoboData.camera or {}
    chocobo_module:set_chase_camera(camera.height or 0, camera.look or 0, camera.shift or 0)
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
        colour = Banks[11][17],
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
        tints = ChocoboData.tints, racer_tints = ChocoboData.racer_tints, player_tints = ChocoboData.player_tints,
        scale = Chocobo.model_scale, rider_offset = Chocobo.rider_offset,
    }
end

-- How big the models are drawn and where the riders sit, in units of the model.
Chocobo.model_scale = 6
Chocobo.rider_offset = {0, 0, 0}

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
    -- The three prizes, in the order of the list of the screen (the badges I, II and III).
    board.chosen = chosen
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

-- What each prize number is (the number that Banks[11][28] has, the fields give it): an item of Game.Items or a
-- materia of Game.Materia.
local PRIZES = {
    [0] = {"item", 304}, {"materia", 13}, {"materia", 25}, {"item", 286}, {"item", 315}, {"materia", 7},
    {"materia", 31}, {"item", 287}, {"item", 3}, {"item", 5}, {"item", 18}, {"item", 34}, {"item", 30},
    {"item", 32}, {"item", 35}, {"item", 31}, {"item", 33}, {"item", 6}, {"item", 4}, {"item", 0}, {"item", 7},
    {"item", 13}, {"item", 14}, {"item", 14},
}

--- The name of a prize, for the board.
--
-- @param number The number of the prize (Banks[11][28]).
-- @return The name, short enough for a cell of the board.
local function prize_name(number)
    local prize = PRIZES[number]
    local name = nil
    if prize ~= nil then
        local table = prize[1] == "item" and Game.Items or Game.Materia
        if table ~= nil and table[prize[2]] ~= nil then name = table[prize[2]].name end
    end
    return string.sub(name or "?", 1, 14)
end

--- Whether a button has just been pressed.
local function pressed(held, event)
    local down = input_manager:is_game_event_pressed(event)
    local was = held[event]
    held[event] = down
    return down and not was
end

--- The bets of who watches a race: the board of prizes, where up to three pairs of racers are marked.
--
-- The cursor moves with the directions, the confirm button marks a pair or takes the mark away (each mark costs
-- more, ChocoboData.board.costs, and the player needs the money), the start button starts the race and cancel
-- takes all the marks away. Must be called from a script. The caller shows the screen behind.
--
-- @param board A board of Chocobo.make_board.
-- @param race_class The class of the race.
-- @param view_only True when the player rides: the cells of the pairs with the chocobo of the player are marked, no cursor
-- is shown, and the only things to do are to look at the racers (L1 and R1) and start.
-- @return A function that tells if a pair (the lower racer, the higher one) is marked, and the cost of the bets.
Chocobo.bet = function(board, race_class, view_only)
    local data = ChocoboData.board
    local ui = UiContainer.ChocoboBoard
    local costs = data.costs[race_class + 1]
    local marks = {}
    local count = 0
    local column = 0
    local row = 0
    for _, pair in ipairs(data.pairs) do
        ui:set_cell(pair[4], pair[3], tostring(pair[1] + 1) .. "-" .. tostring(pair[2] + 1))
    end
    local gifts = {}
    for tier = 1, 3 do gifts[tier] = prize_name(data.prizes[board.chosen[tier] + 1]) end
    ui:set_gifts(gifts)
    -- The badge of a cell is the place of its prize in the list.
    local function tier_of(c, r)
        for tier = 1, 3 do
            if board.chosen[tier] == board[c + 1][r + 1] then return tier end
        end
        return 1
    end
    if view_only then
        for _, pair in ipairs(data.pairs) do
            if pair[1] == 0 then marks[pair[4] * 5 + pair[3]] = 1 end
        end
    end
    local racer = 0
    -- Each racer has a name from the table, none repeated (they are picked at random).
    local names = {}
    local pool = {}
    for index, name in ipairs(data.names or {}) do pool[index] = name end
    for number = 1, 6 do
        if #pool > 0 then names[number] = table.remove(pool, math.random(#pool)) end
    end
    Chocobo.names = names
    local viewed = nil
    local function refresh()
        local racers = chocobo_module:get_racers()
        -- The model of the racer in the big panel of the screen.
        if viewed ~= racer then
            viewed = racer
            chocobo_module:show_racer(racer, 218 / 342, 122 / 256, 100 / 342, 82 / 256)
        end
        local shown = racers[racer + 1]
        if shown ~= nil then ui:set_racer(racer, math.floor(shown.dash / 34), math.floor(shown.max_stamina / 10), names[racer + 1]) end
        for c = 0, 2 do
            for r = 0, 4 do ui:set_state(c, r, not view_only and marks[c * 5 + r] ~= nil, not view_only and c == column and r == row, tier_of(c, r)) end
        end
        -- The money that is shown is what is left after the bets (the original takes the cost from it).
        ui:set_info(Inventory.money - costs[count + 1], "")
    end
    local held = {}
    for _, event in ipairs({"walk_up", "walk_down", "walk_left", "walk_right", "CONFIRM", "CANCEL", "START", "L1", "R1"}) do
        held[event] = input_manager:is_game_event_pressed(event)
    end
    ui:show()
    refresh()
    while true do
        script:wait(0)
        local old_column, old_row = column, row
        -- A column of the board is a line of 5 cells across the screen, and a row goes down the screen: 3 lines of 5.
        if not view_only then
            if pressed(held, "walk_left") then row = (row + 4) % 5 end
            if pressed(held, "walk_right") then row = (row + 1) % 5 end
            if pressed(held, "walk_up") then column = (column + 2) % 3 end
            if pressed(held, "walk_down") then column = (column + 1) % 3 end
        end
        if column ~= old_column or row ~= old_row then UiContainer.play_sound("Cursor") end
        if not view_only and pressed(held, "CONFIRM") then
            local key = column * 5 + row
            if marks[key] then
                -- The bets after it move up one.
                local order = marks[key]
                marks[key] = nil
                for other, number in pairs(marks) do
                    if number > order then marks[other] = number - 1 end
                end
                count = count - 1
            elseif count < 3 and Inventory.money >= costs[count + 2] then
                count = count + 1
                marks[key] = count
            end
        end
        if not view_only and pressed(held, "CANCEL") then
            marks = {}
            count = 0
        end
        if pressed(held, "R1") then racer = (racer + 1) % 6 end
        if pressed(held, "L1") then racer = (racer + 5) % 6 end
        local start = pressed(held, "START")
        refresh()
        if start then break end
    end
    ui:hide()
    local function marked(low, high)
        for _, pair in ipairs(data.pairs) do
            if pair[1] == low and pair[2] == high then return marks[pair[4] * 5 + pair[3]] ~= nil end
        end
        return false
    end
    chocobo_module:hide_racer()
    return marked, costs[count + 1]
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
    -- Who does not ride (Banks[11][8] and Banks[11][9] are 0) watches the race and bets on it.
    local spectator = Banks[11][8] == 0 and Banks[11][9] == 0
    local race_class = math.min(Banks[11][23], 3)
    -- Each class has its own textures for the screens and the pictures over the race.
    if ChocoboData.huds ~= nil and ChocoboData.huds[race_class + 1] ~= nil then
        ChocoboData.hud = ChocoboData.huds[race_class + 1]
    end
    local stats = Chocobo.player_stats()
    stats.spectator = spectator
    if not chocobo_module:start_race(track, stats, race_class, 0, Chocobo.models()) then
        return false
    end
    -- The race starts with no sounds (ff7.exe, 0x761c16).
    audio_manager:stop_sounds()
    chocobo_module:set_frozen(true)
    entity_manager:set_field_display(false)
    local hud = UiContainer ~= nil and UiContainer.ChocoboHud or nil
    local board = nil
    if ChocoboData.board ~= nil then board = Chocobo.make_board(race_class, Banks[2][0]) end
    local marked = nil
    screen_fade:fade(1, 0, 0, 0, 8)
    if board ~= nil and UiContainer ~= nil and UiContainer.ChocoboBoard ~= nil then
        if spectator then
            -- The track of the bets (ff7.exe, 0x76c525: 61, whose file is the number minus one).
            audio_manager:play_music("60")
            local cost = 0
            marked, cost = Chocobo.bet(board, race_class)
            Inventory.remove_money(cost)
        else
            -- The player rides: the board is shown with the cells of its chocobo marked, and nothing can be chosen.
            Chocobo.bet(board, race_class, true)
        end
    end
    if hud ~= nil then hud:show(not spectator) end
    -- The music of the race (ff7.exe): track 8 as it starts (0x772752), 59 when the first racer crosses the line, 60
    -- when the player crosses it and is not the first (0x76b364, 0x76b3e0). ff7.exe numbers the tracks one more than
    -- their files (the world map does the same), so the files are those numbers minus one.
    audio_manager:play_music("7")
    -- The count to the start: the race waits, the chocobos stand in the row.
    local FRAMES = 30
    local start = chocobo_module:get_clock()
    while chocobo_module:get_clock() - start < 4 * FRAMES do
        local clock = chocobo_module:get_clock() - start
        if hud ~= nil then
            hud:banner(clock < 3 * FRAMES and tostring(3 - math.floor(clock / FRAMES)) or "GO")
            hud:update(chocobo_module:get_racers(), chocobo_module:get_clock())
        end
        script:wait(0)
    end
    chocobo_module:set_frozen(false)
    local banner_end = chocobo_module:get_clock() + FRAMES
    -- The race is over for the player when it crosses the line, for who watches when the first two are in.
    local function over()
        if spectator then return #chocobo_module:get_top_two() == 2 end
        return chocobo_module:is_player_finished()
    end
    local first_in = false
    local bumps = chocobo_module:get_player_bumps()
    while not over() do
        -- A bump of the player with another racer makes a sound (ff7.exe, 0x769cb5 to 0x769d6c): sound 276 or 277 at
        -- random in the fourth channel, as loud as the chocobo is near the camera (127 minus its distance in steps of
        -- 32 units) and on the side of the track that it is on (the engine numbers are the ones of the exe minus one).
        local now_bumps = chocobo_module:get_player_bumps()
        if now_bumps > bumps then
            local volume = math.max(0, math.min(127, 127 - math.floor(chocobo_module:get_player_depth() / 32)))
            audio_manager:set_channel_volume(4, volume, 0)
            audio_manager:play_channel_sound(tostring(275 + math.random(0, 1)), 4, math.min(127, math.floor(chocobo_module:get_player_lateral() / 2)))
            bumps = now_bumps
        end
        if not first_in and #chocobo_module:get_top_two() >= 1 then
            first_in = true
            audio_manager:play_music("58")
        end
        if hud ~= nil then
            if chocobo_module:get_clock() > banner_end then hud:banner(nil) end
            hud:update(chocobo_module:get_racers(), chocobo_module:get_clock())
        end
        script:wait(0)
    end
    if hud ~= nil and not spectator then hud:banner(tostring(chocobo_module:get_place())) end
    if not first_in then audio_manager:play_music("58") end
    if not spectator and chocobo_module:get_place() ~= 1 then audio_manager:play_music("59") end
    -- The others run on for a moment, the player sees the end; the first two have to be in for the prize.
    -- (The clock counts the 30 ticks of a second of the race, whatever the frames are.)
    local function wait_ticks(ticks)
        local until_clock = chocobo_module:get_clock() + ticks
        while chocobo_module:get_clock() < until_clock do script:wait(0) end
    end
    wait_ticks(3 * FRAMES)
    -- The sound of the results (ff7.exe 0x76f05a: sound 0x84, 10 frames into the results screen). The music of the
    -- race goes on, as ff7.exe plays no other.
    audio_manager:play_sound("131")
    local top = chocobo_module:get_top_two()
    local give_up = chocobo_module:get_clock() + 60 * FRAMES
    while #top ~= 2 and chocobo_module:get_clock() < give_up do
        script:wait(0)
        top = chocobo_module:get_top_two()
    end
    if not spectator then Banks[11][25] = chocobo_module:get_place() - 1 end
    -- The prize (the field reads it from Banks[11][28], 255 is none): the player's if it is one of the first two,
    -- the bet's if who watches marked their pair.
    local results_shown = false
    if #top == 2 and board ~= nil then
        local prize = Chocobo.prize(board, top[1], top[2], marked)
        if prize ~= nil then Banks[11][28] = prize end
        if UiContainer ~= nil and UiContainer.ChocoboBoard ~= nil and ChocoboData.hud ~= nil then
            -- The board shows the order the racers came in and the pair that won; the bets stay marked.
            local ui = UiContainer.ChocoboBoard
            local racers = chocobo_module:get_racers()
            local order = {}
            for index, racer in ipairs(racers) do
                table.insert(order, {index = index - 1, key = racer.finished > 0 and racer.finished or racer.rank + 10})
            end
            table.sort(order, function(a, b)
                if a.key ~= b.key then return a.key < b.key end
                return a.index < b.index
            end)
            local list = {}
            for _, entry in ipairs(order) do table.insert(list, entry.index) end
            if hud ~= nil then hud:hide() end
            results_shown = true
            ui:show()
            local low, high = math.min(top[1], top[2]), math.max(top[1], top[2])
            ui:show_results(low, high)
            ui:set_order(list, Chocobo.names)
            -- The tile of the cell that won comes up, in eight steps like the animation of the original.
            for _, pair in ipairs(ChocoboData.board.pairs) do
                if pair[1] == low and pair[2] == high then
                    local tier = 1
                    for t = 1, 3 do
                        if board.chosen[t] == board[pair[4] + 1][pair[3] + 1] then tier = t end
                    end
                    for step = 0, 8 do
                        ui:set_winner(pair[4], pair[3], tier, step / 8)
                        script:wait(0.05)
                    end
                    -- A couple of seconds later the icons of the prizes come up over all the cells.
                    script:wait(2)
                    local tiers = {}
                    for c = 0, 2 do
                        tiers[c + 1] = {}
                        for r = 0, 4 do
                            local tier = 1
                            for t = 1, 3 do
                                if board.chosen[t] == board[c + 1][r + 1] then tier = t end
                            end
                            tiers[c + 1][r + 1] = tier
                        end
                    end
                    ui:reveal_prizes(tiers)
                end
            end
        elseif hud ~= nil and spectator then
            hud:banner(tostring(top[1] + 1) .. "-" .. tostring(top[2] + 1))
        end
        if results_shown then
            -- The results stay until the start button is pressed (not before a second, so a press for the race does not close them).
            script:wait(1)
            local held = {START = true}
            repeat
                script:wait(0)
            until pressed(held, "START")
            -- The music fades out in a second when the results are left (0x772ab4).
            audio_manager:set_track_volume(0, 1)
        end
    end
    screen_fade:fade(2, 0, 0, 0, 8)
    screen_fade:wait()
    if hud ~= nil then hud:hide() end
    if UiContainer ~= nil and UiContainer.ChocoboBoard ~= nil then UiContainer.ChocoboBoard:hide() end
    chocobo_module:stop()
    -- The sounds and the music end with the race (0x76ebec).
    audio_manager:stop_sounds()
    audio_manager:stop_music()
    audio_manager:set_track_volume(127, 0)
    audio_manager:set_channel_volume(0, 127, 0)
    entity_manager:set_field_display(true)
    return true
end
