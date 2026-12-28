--- The snowboard minigame (minigames 2 and 6).
--
-- game/minigame/snowboard/snowboard.lua, which the installer writes from ff7.exe, has the courses of the story
-- and of the Gold Saucer: their blocks and tracks, the poles that stand where there is no scenery, the sky, and
-- how the riders ride (ride). game/minigame/snowboard/snowboard_riders.lua has the parts and poses of the riders,
-- and game/minigame/snowboard/snowboard_objects.lua the objects of the courses (balloons, trees, flags...).
-- Cloud rides down the course; with data installed by an older version, the course is only shown.
Snowboard = {
    --- The best time (thousandths of a second) and the best total of each course of the Gold Saucer, from 1, as
    -- 0x71b7a3 keeps them. They are kept in the file of the user between games.
    best_times = {},
    best_totals = {},
    -- The choices of the pause in the time attack (0x9179e8, 0xdc98cc): the ghost (0 off) and the surface (1 checked).
    ghost = 0,
    surface = 1,
    -- 0x71b825: the five best times of the time attack of each course (0 for none), kept with them.
    ranks = {},
}

local BESTS_FILE = "./user/snowboard.lua"
local COURSES = 3

--- Reads the best times and totals from the file of the user, if there is one.
Snowboard.load_bests = function()
    local chunk = loadfile(BESTS_FILE)
    if chunk == nil then return end
    local ok, bests = pcall(chunk)
    if not ok or type(bests) ~= "table" then return end
    for course = 1, COURSES do
        local time = bests.times and tonumber(bests.times[course])
        local total = bests.totals and tonumber(bests.totals[course])
        if time ~= nil and time > 0 then Snowboard.best_times[course] = time end
        if total ~= nil and total > 0 then Snowboard.best_totals[course] = total end
        local list = bests.ranks and bests.ranks[course]
        if type(list) == "table" then
            Snowboard.ranks[course] = {}
            for place = 1, 5 do Snowboard.ranks[course][place] = tonumber(list[place]) or 0 end
        end
    end
end

--- Puts a time among the times of the time attack of a course (0x71b825): it goes before the first that is
-- empty or longer, and the ones after it move down.
--
-- @param course The course, from 1.
-- @param time The time, in thousandths of a second.
-- @return Its place from 0, 5 if it is not among the five best.
Snowboard.add_rank = function(course, time)
    local list = Snowboard.ranks[course]
    if list == nil then
        list = {0, 0, 0, 0, 0}
        Snowboard.ranks[course] = list
    end
    local place = 0
    while place < 5 and list[place + 1] ~= 0 and time >= list[place + 1] do place = place + 1 end
    if place < 5 then
        for i = 5, place + 2, -1 do list[i] = list[i - 1] end
        list[place + 1] = time
        -- The best time of the course is the first.
        if place == 0 then Snowboard.best_times[course] = time end
    end
    return place
end

--- Writes the best times and totals in the file of the user.
Snowboard.save_bests = function()
    local file = io.open(BESTS_FILE, "w")
    if file == nil then
        print("Can't write the best results of the snowboard in " .. BESTS_FILE)
        return
    end
    local times = {}
    local totals = {}
    local ranks = {}
    for course = 1, COURSES do
        table.insert(times, tostring(Snowboard.best_times[course] or 0))
        table.insert(totals, tostring(Snowboard.best_totals[course] or 0))
        local list = Snowboard.ranks[course] or {0, 0, 0, 0, 0}
        table.insert(ranks, "{" .. table.concat(list, ", ") .. "}")
    end
    file:write(
      "return {times = {" .. table.concat(times, ", ") .. "}, totals = {" .. table.concat(totals, ", ") .. "}, ranks = {"
      .. table.concat(ranks, ", ") .. "}}\n"
    )
    file:close()
end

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
        if track.flags ~= nil then
            snowboard_module:set_track_ride(index - 1, track.flags, track.closed == true, track.ahead)
        end
    end
    return true
end

--- Gives the module the objects of a course (balloons, trees, flags...), if they were installed.
--
-- @param story True for the course of the story, false for the one of the Gold Saucer.
-- @return False if there are none.
Snowboard.set_up_objects = function(story)
    if SnowboardObjects == nil then
        local objects = loadfile("game/minigame/snowboard/snowboard_objects.lua")
        if objects == nil then return false end
        objects()
    end
    if SnowboardObjects == nil or SnowboardObjects.rules == nil then return false end
    local course = story and SnowboardObjects.story or SnowboardObjects.gold_saucer
    if course == nil then return false end
    snowboard_module:set_objects(course, SnowboardObjects.rules)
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

--- The result of a race in the Gold Saucer, as 0x71fb0e counts it: points for the form (fewer for the hits),
-- for the time (fewer the longer it takes over the time of the course) and for the balloons, and their total.
--
-- @param rules SnowboardObjects.rules.
-- @param hits The hits that the rider took.
-- @param time The time of the race, in thousandths of a second.
-- @param course The course, from 1.
-- @param points The points of the balloons taken.
-- @return The form, time, balloon and total points.
Snowboard.score = function(rules, hits, time, course, points)
    local form = math.max(0, rules.form_points - math.floor(hits / rules.hits_per_point))
    -- The seconds of the time, without the thousandths (0x723645).
    local over = math.floor(time / 1000) - (rules.par_times[course] or 0)
    -- Halved towards 0.
    over = over >= 0 and math.floor(over / 2) or - math.floor(- over / 2)
    local timing = math.max(0, math.min(rules.time_points, rules.time_points - over))
    local balloons = math.min(points, rules.balloon_points)
    return form, timing, balloons, form + timing + balloons
end

--- What goes with a total in a list of SnowboardData.results (rider_states, stamps): the first whose least
-- total it reaches.
--
-- @param list The list.
-- @param total The total.
-- @param key The value to take.
-- @return The value, nil if none.
Snowboard.by_total = function(list, total, key)
    for _, entry in ipairs(list) do
        if entry.least == nil or total >= entry.least then return entry[key] end
    end
    return nil
end

--- Updates the texts over the race.
--
-- @param hud UiContainer.SnowboardHud, or nil.
-- @param story True in the story.
Snowboard.update_hud = function(hud, story)
    if hud == nil then return end
    local best = nil
    if not story then best = Snowboard.best_times[snowboard_module:get_course()] end
    hud:update(
      snowboard_module:get_frame(), snowboard_module:get_time(), story or snowboard_module:is_timing()
        or snowboard_module:get_course() ~= 0,
      best, snowboard_module:get_speed()
    )
end

--- Whether a button has just been pressed.
--
-- @param held The table where the last state of each button is kept.
-- @param event The button.
-- @return True if it is down and was not.
Snowboard.pressed = function(held, event)
    local down = input_manager:is_game_event_pressed(event)
    local was = held[event]
    held[event] = down
    return down and not was
end

--- The pause (0x71af7f). In the story START stops the race and starts it again. In the Gold Saucer the race stops
-- under a menu (0x71b044): CONTINUE, RETRY and EXIT, and, in the time attack, OPTION before them, which leads to
-- the choices GHOST (OFF, BOARD, SLEIGH, ? ? ?) and SURFACE (SNOW, CHECKED); a choice goes on with the race.
--
-- @param hud UiContainer.SnowboardHud.
-- @param results SnowboardData.results.
-- @param held The table of Snowboard.pressed.
-- @param story True in the story.
-- @param time_attack True in the time attack.
-- @return 1 to go on, 2 to retry, 3 to leave.
Snowboard.pause = function(hud, results, held, story, time_attack)
    snowboard_module:set_paused(true)
    if story then
        while not snowboard_module:is_finished() do
            if Snowboard.pressed(held, Config.ACTIONS.START) then break end
            script:wait(0)
        end
        snowboard_module:set_paused(false)
        return 1
    end
    local pages = results.pause_pages
    -- The pages are those of the table of the menus: 1 CONTINUE, RETRY, EXIT; 2 the same with OPTION; 3 GHOST and
    -- SURFACE; 4 and 5 their choices.
    local page = time_attack and 2 or 1
    local choice = time_attack and 2 or 1
    local frame = 0
    while not snowboard_module:is_finished() do
        local count = #pages[page].items
        if Snowboard.pressed(held, Config.CONTROLS.UP) then choice = choice - 1 end
        if Snowboard.pressed(held, Config.CONTROLS.DOWN) then choice = choice + 1 end
        choice = math.max(1, math.min(count, choice))
        -- The choices are kept as the cursor moves over them (0x71b222, 0x71b2a2).
        if page == 4 then Snowboard.ghost = choice - 1 end
        if page == 5 then Snowboard.surface = choice - 1 end
        local confirm = Snowboard.pressed(held, Config.ACTIONS.CONFIRM)
        if Snowboard.pressed(held, Config.ACTIONS.START) then confirm = true end
        if confirm then
            local item = choice - 1
            local done = nil
            if page == 2 and item == 0 then
                page = 3
            elseif page == 3 then
                if item == 0 then
                    page = 4
                    choice = (Snowboard.ghost or 0) + 1
                else
                    page = 5
                    choice = (Snowboard.surface or 0) + 1
                end
            elseif page == 4 or page == 5 then
                done = 1
            else
                -- The pages of the race: continue, retry, exit (the option takes the first item of its page).
                if page == 2 then item = item - 1 end
                done = item + 1
            end
            if done ~= nil then
                snowboard_module:set_paused(false)
                hud:hide_results()
                return done
            end
        end
        local p = pages[page]
        local layout = {
          window_texture = results.window_texture, menu_items = p.items, menu_x = p.x, menu_y = p.y,
          menu_window = p.window, menu_spacing = results.menu_spacing, cursor = results.cursor,
          cursor_x = p.x - (results.menu_x - results.cursor_x), blink_mask = results.blink_mask,
          blink_half = results.blink_half, blink_top = results.blink_top, blink_shift = results.blink_shift,
          blink_base = results.blink_base
        }
        hud:show_menu(layout, choice, frame)
        frame = frame + 1
        script:wait(0)
    end
    hud:hide_results()
    snowboard_module:set_paused(false)
    return 1
end

--- Runs a race until it ends: at the goal in the story, when the rider has stopped after it in the Gold Saucer.
-- START pauses it, if the data of the pause is installed.
--
-- @param hud UiContainer.SnowboardHud, or nil.
-- @param story True in the story.
-- @return "retry" or "leave" if the pause chose it, nil if the race ended.
Snowboard.race = function(hud, story)
    local results = hud ~= nil and SnowboardData.results or nil
    if results ~= nil and results.pause_pages == nil then results = nil end
    local held = {}
    Snowboard.pressed(held, Config.ACTIONS.START)
    Snowboard.pressed(held, Config.ACTIONS.CONFIRM)
    Snowboard.pressed(held, Config.CONTROLS.UP)
    Snowboard.pressed(held, Config.CONTROLS.DOWN)
    while not snowboard_module:is_finished() and not snowboard_module:is_stopped() do
        Snowboard.update_hud(hud, story)
        if snowboard_module:is_flying_in() then
            -- 0x719c95: START ends the fly-in of the camera, and the screen is clear.
            if Snowboard.pressed(held, Config.ACTIONS.START) then
                snowboard_module:skip_intro()
                screen_fade:fade(1, 0, 0, 0, 255)
            end
        elseif (story or results ~= nil) and Snowboard.pressed(held, Config.ACTIONS.START) then
            local choice = Snowboard.pause(hud, results, held, story, snowboard_module:is_time_attack())
            if choice == 2 then return "retry" end
            if choice == 3 then return "leave" end
        end
        script:wait(0)
    end
    return nil
end

--- Waits for some frames of the race (which goes on behind), updating the texts over it.
--
-- @param hud UiContainer.SnowboardHud, or nil.
-- @param frames The frames.
Snowboard.wait_frames = function(hud, frames)
    local start = snowboard_module:get_frame()
    while snowboard_module:get_frame() - start <= frames and not snowboard_module:is_finished() do
        Snowboard.update_hud(hud, false)
        script:wait(0)
    end
end

--- Shows the result of a race in the Gold Saucer (0x71aecf, 0x719e98) and the menu after it (0x71a120).
--
-- @param hud UiContainer.SnowboardHud.
-- @return True to race again, false to leave.
Snowboard.show_result = function(hud)
    local results = SnowboardData.results
    local course = snowboard_module:get_course()
    local form, timing, balloons, total = Snowboard.score(
      SnowboardObjects.rules, snowboard_module:get_hits(), snowboard_module:get_time(), course,
      snowboard_module:get_points()
    )
    Snowboard.wait_frames(hud, results.goal_wait)
    -- In the time attack (0x71af41) the time is ranked among the five best of the course (0x71b825); otherwise
    -- (0x71b7a3) the best time and the best total of the course are kept.
    local time_attack = snowboard_module:is_time_attack() and results.rank_rows ~= nil
    local rank = 5
    if course ~= 0 then
        local time = snowboard_module:get_time()
        if time_attack then
            rank = Snowboard.add_rank(course, time)
        else
            if (Snowboard.best_times[course] or 0) == 0 or Snowboard.best_times[course] > time then
                Snowboard.best_times[course] = time
            end
            if (Snowboard.best_totals[course] or 0) < total then Snowboard.best_totals[course] = total end
        end
        Snowboard.save_bests()
    end
    local values = {form, timing, balloons, total, Snowboard.best_totals[course] or 0}
    local start = snowboard_module:get_frame()
    local menu = false
    local stamp = nil
    local choice = 1
    local held = {}
    -- Whether a button has just been pressed.
    local pressed = function(event)
        local down = input_manager:is_game_event_pressed(event)
        local was = held[event]
        held[event] = down
        return down and not was
    end
    for _, event in ipairs({Config.CONTROLS.UP, Config.CONTROLS.DOWN, Config.ACTIONS.CONFIRM, Config.ACTIONS.START}) do
        pressed(event)
    end
    while not snowboard_module:is_finished() do
        local frames = snowboard_module:get_frame() - start
        local frame = snowboard_module:get_frame()
        Snowboard.update_hud(hud, false)
        if menu then
            -- 0x71a120: up and down choose, START, cross or circle confirm.
            if pressed(Config.CONTROLS.UP) then choice = 1 end
            if pressed(Config.CONTROLS.DOWN) then choice = 2 end
            if pressed(Config.ACTIONS.CONFIRM) or pressed(Config.ACTIONS.START) then break end
            hud:show_menu(results, choice, frame)
            if stamp ~= nil then hud:show_stamp(results, stamp) end
        elseif frames >= (time_attack and results.ta_menu_wait or results.menu_wait) then
            -- 0x719e98: the rider shows how it went, and the picture of the result comes. In the time attack
            -- (0x719f9e) it goes by the points of the balloons.
            local state = Snowboard.by_total(results.rider_states, total, "state")
            if time_attack then
                local points = snowboard_module:get_points()
                if points >= results.ta_points_top then state = results.ta_state_top
                elseif points >= results.ta_points_mid then state = results.ta_state_mid
                else state = results.ta_state_low end
            end
            if state ~= nil then snowboard_module:set_rider_state(state) end
            stamp = Snowboard.by_total(results.stamps, total, "picture")
            menu = true
        end
        if time_attack then
            hud:show_ranking(results, course, Snowboard.ranks[course] or {0, 0, 0, 0, 0}, rank, frames, frame)
        else
            hud:show_results(results, values, frames, frame)
        end
        script:wait(0)
    end
    screen_fade:fade(2, 0, 0, 0, 8)
    screen_fade:wait()
    hud:hide_results()
    return choice == 1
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
    Snowboard.load_bests()
    -- 0x719464: the surface is checked each time the game starts.
    Snowboard.surface = 1
    if course == nil or not Snowboard.set_up_course(course) then return false end
    -- Data installed by an older version has no sky.
    if SnowboardData.sky ~= nil then snowboard_module:set_sky(SnowboardData.sky, story) end
    -- Data installed by an older version has no objects.
    local objects = Snowboard.set_up_objects(story)
    -- 0x7193c4: the story has the first rider; the Gold Saucer takes it from the variable that its field sets
    -- (bank 11, 127: 2 is the second rider, 8 the third, anything else the first).
    local rider = 1
    if not story and Banks ~= nil and Banks[11] ~= nil then
        local choice = Banks[11][127]
        if choice == 2 then rider = 2 elseif choice == 8 then rider = 3 end
    end
    if not Snowboard.set_up_ride(rider) then Snowboard.set_up_ride(1) end
    if not snowboard_module:start(story and "ev" or "gs") then return false end
    -- 0x71967e (the story) and 0x72014b (the Gold Saucer): the music of the ride, from the numbers of ff7.exe, which
    -- count from 1.
    local constants = SnowboardData.ride.constants
    local music = story and constants.music_story or constants.music_gold_saucer
    if music ~= nil then
        audio_manager:play_music(tostring(music - 1))
        audio_manager:set_track_volume(constants.music_story_volume or 127, 0)
    end
    entity_manager:set_field_display(false)
    -- The race has its own pause on START: the pause menu of the game would pause it a second time.
    local pause_was_available = MenuSettings.pause_available
    MenuSettings.pause_available = false
    -- Data installed by an older version has no texts over the race.
    local hud = SnowboardData.hud ~= nil and UiContainer ~= nil and UiContainer.SnowboardHud or nil
    if hud ~= nil then hud:show(SnowboardData.hud, story) end
    -- Nor the result of the Gold Saucer.
    local results = not story and objects and hud ~= nil and SnowboardData.results ~= nil
    -- 0x719cee: the screen fades in as the camera flies in, in the frames (30 a second) the exe takes; the fade
    -- takes 8 / speed seconds.
    local speed = 8
    local ride = SnowboardData.ride
    if ride ~= nil and ride.constants ~= nil and (ride.constants.intro_fade or 0) > 0 then
        speed = math.max(1, math.floor(8 * 30 / ride.constants.intro_fade + 0.5))
    end
    while true do
        screen_fade:fade(1, 0, 0, 0, speed)
        local choice = Snowboard.race(hud, story)
        if choice == "leave" then
            screen_fade:fade(2, 0, 0, 0, 8)
            screen_fade:wait()
            break
        end
        if choice == nil and (not results or not snowboard_module:is_stopped() or not Snowboard.show_result(hud)) then
            break
        end
        -- 0x71a296: the race starts again (after a fade, if the pause chose it).
        if choice == "retry" then
            screen_fade:fade(2, 0, 0, 0, 8)
            screen_fade:wait()
        end
        snowboard_module:restart()
    end
    if not results or snowboard_module:is_finished() then
        screen_fade:fade(2, 0, 0, 0, 8)
        screen_fade:wait()
    end
    if hud ~= nil then hud:hide() end
    snowboard_module:stop()
    audio_manager:stop_music()
    audio_manager:set_track_volume(127, 0)
    entity_manager:set_field_display(true)
    MenuSettings.pause_available = pause_was_available
    return true
end
