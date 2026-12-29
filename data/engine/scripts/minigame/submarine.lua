--- The submarine minigame (minigame 4).
--
-- It shows the data that the installer read from ff7.exe (game/minigame/submarine/submarine.lua): the map of a stage
-- (the digit is the depth of the floor, 0 is land) and the ships at its points, and the player drives a ship as the game
-- does (TRIANGLE and CROSS change the gear, the arrows turn it, L1 and L2 go up and down), until the player quits. It has none of
-- the rules of the game yet. Data installed by an older version has no ship: the scene is then seen from a free camera.
Submarine = {}

--- Gives the module the models, the map and the ships of a stage.
--
-- @param stage The stage, from 1.
-- @return False if the data doesn't fit.
Submarine.set_up = function(stage)
    submarine_module:clear()
    for _, model in ipairs(SubmarineData.models) do
        local points = {}
        for _, point in ipairs(model.vertices) do
            for _, value in ipairs(point) do table.insert(points, value) end
        end
        local triangles = {}
        for _, triangle in ipairs(model.triangles) do
            for _, index in ipairs(triangle) do table.insert(triangles, index) end
        end
        local colours = {}
        for _, corners in ipairs(model.colours) do
            for _, colour in ipairs(corners) do
                for _, value in ipairs(colour) do table.insert(colours, value) end
            end
        end
        submarine_module:add_model(points, triangles, colours)
    end
    -- The mines are one more model: an octahedron whose faces have the colours that the installer read.
    local mine = SubmarineData.mine
    if mine ~= nil then
        local points = {}
        for _, point in ipairs(mine.vertices) do
            for _, value in ipairs(point) do table.insert(points, value) end
        end
        local triangles = {}
        for _, triangle in ipairs(mine.triangles) do
            for _, index in ipairs(triangle) do table.insert(triangles, index) end
        end
        local colours = {}
        for _, colour in ipairs(mine.extra) do
            for _ = 1, 3 do
                for channel = 1, 3 do table.insert(colours, colour[channel]) end
            end
        end
        submarine_module:add_model(points, triangles, colours)
        submarine_module:set_mine_model(#SubmarineData.models)
    end
    local data = SubmarineData.stages[stage]
    if data == nil then return false end
    submarine_module:set_map(data.map_a)
    if SubmarineData.ship ~= nil then submarine_module:set_ship(SubmarineData.ship) end
    -- The points that the enemies go through, and the enemies: the 12 records of the stage that follow the first 21
    -- numbers of its parameters (position in cells, health, pitch and yaw as two shorts of a number, speed, speed to
    -- reach, flags (1 is active), model, first point). Only the active ones are on the map.
    submarine_module:set_nodes(data.points)
    for number = 0, 11 do
        local first = 22 + number * 12
        local record = data.parameters
        if record[first + 9] % 2 == 1 then
            local angles = record[first + 5] % 0x100000000
            local pitch = angles % 0x10000
            local yaw = (angles - pitch) / 0x10000
            if pitch >= 0x8000 then pitch = pitch - 0x10000 end
            if yaw >= 0x8000 then yaw = yaw - 0x10000 end
            submarine_module:add_enemy(
              record[first + 10], record[first], record[first + 1], record[first + 2], pitch, yaw, record[first + 7],
              record[first + 8], record[first + 11], record[first + 4]
            )
        end
    end
    return true
end

--- Plays the minigame.
--
-- The level is the byte that ff7.exe reads (0xdb2221, Banks[13][93]): 0 is the mission of the story, and 1 to 5 are the
-- missions of the Gold Saucer (a bigger number is the fifth). It is also the stage, so the story is the first of the
-- six stages and the levels are the others. When it ends, the word 0xdb2222 (Banks[14][94], and its two bytes in the
-- bank 13) says if the mission was won (1) or not (0), and the field that follows reads it.
--
-- @param level The level, from 0.
-- @return False if it can't be played (the data is not installed).
Submarine.play = function(level)
    level = math.min(math.max(math.floor(tonumber(level) or 0), 0), 5)
    local story = level == 0
    if SubmarineData == nil then
        local data = loadfile("game/minigame/submarine/submarine.lua")
        if data == nil then return false end
        data()
    end
    if SubmarineData.models == nil or not Submarine.set_up(level + 1) then return false end
    if not submarine_module:start() then return false end
    -- The music of the mission (0x773b97, 0x773bb3): one for the story and another for the arcade. The numbers of the
    -- exe are one more than the names of the files. The sounds are started by the module.
    local sound_constants = SubmarineData.ship ~= nil and SubmarineData.ship.constants or {}
    local music = sound_constants[story and "music_story" or "music_arcade"]
    if music ~= nil then audio_manager:play_music(tostring(music - 1)) end
    entity_manager:set_field_display(false)
    local pause_was_available = MenuSettings.pause_available
    MenuSettings.pause_available = false
    screen_fade:fade(1, 0, 0, 0, 8)
    local hud = SubmarineData.hud ~= nil and UiContainer ~= nil and UiContainer.SubmarineHud or nil
    if hud ~= nil then hud:show(SubmarineData.hud) end
    -- The pause and the question to quit, as in ff7.exe (0x774451 and the code after it): START pauses and shows the
    -- help; while paused, SELECT asks "QUIT? Y/N" (and again goes back to the pause); left and right choose, and
    -- CONFIRM does what is chosen (yes leaves, no goes back to the pause).
    local start_held, select_held, confirm_held, left_held, right_held = true, true, true, true, true
    local paused, asking, yes = false, false, false
    -- The mission, as in ff7.exe (0x774a37 and the code after it): the clock goes down from the time of the mission
    -- (in sixtieths of a second), and the mission ends when it reaches zero (TIMELIMIT, then MISSION INCOMPLETE) or
    -- when the ship has no health left (MISSION INCOMPLETE), or it is won (MISSION COMPLETE). Then a countdown of
    -- 15 seconds (20 in the arcade) runs before the game leaves; in the arcade the messages are followed by the target (at 10 seconds) and the score
    -- (at 12.5). The flags are the ones of the panels: 8 complete, 0x10 incomplete, 0x20 time limit, 0x40 target
    -- and 0x80 score. The mines and the shots of the enemies hurt the ship; the mission is complete when all the
    -- enemies are down or, in the story, when the first one is (the big ship of the stage).
    local constants = SubmarineData.ship ~= nil and SubmarineData.ship.constants or {}
    local time_limit = constants.time_limit or 36000
    local ending, end_flags, end_ticks, end_start = false, 0, 0, 0
    local won = false
    -- The warning lights (the flags above 0x1000 of the panels): 0x1000 is the one of the upper left corner, that
    -- ff7.exe lights when the ship is stopped by the edge of the map or by the floor, 0x2000 the first of the middle,
    -- when the sonar shows an enemy, and 0x4000 the second, when a shot of an enemy is in the water.
    local warning = 0
    local show = function()
        submarine_module:set_paused(paused)
        if hud ~= nil then hud:set_flags((paused and (asking and 2 or 5) or end_flags) + warning) end
    end
    -- The music of the story (0x7748b8 to 0x774944): the first track plays for a time, at the second 16 it fades to
    -- almost nothing, at the second 17 another track starts, and after that its volume follows the one of the alarm,
    -- so it is heard when the warnings are on. It is done each frame until the mission ends (0x77491a).
    local story_faded, story_changed, story_volume = false, false, -1
    while not submarine_module:is_finished() do
        local ticks = submarine_module:get_ticks()
        if story and not ending and sound_constants.story_music ~= nil then
            local second = math.floor(ticks / 60)
            if second == sound_constants.story_fade_second and not story_faded then
                story_faded = true
                audio_manager:set_track_volume(sound_constants.story_fade_volume, sound_constants.story_fade_time / 60)
            end
            if second == sound_constants.story_music_second and not story_changed then
                story_changed = true
                audio_manager:play_music(tostring(sound_constants.story_music - 1))
            end
            if second > sound_constants.story_music_second then
                -- (The exe sets it every frame; it is the same to set it when it changes.)
                local volume = submarine_module:get_alarm_volume()
                if volume ~= story_volume then
                    story_volume = volume
                    audio_manager:set_track_volume(volume, sound_constants.story_follow_time / 60)
                end
            end
        end
        if not ending then
            local result = 0
            if submarine_module:get_health() <= 0 then result = 2 end
            if ticks > time_limit then result = 3 end
            -- A mission that is won wins over the others (0x774a82 is the last to set the result).
            if submarine_module:is_mission_complete(story) then result = 1 end
            if result ~= 0 then
                ending = true
                submarine_module:end_view(result == 2)
                won = result == 1
                end_start = ticks
                -- The music fades out in the time that the exe says (0x774ba9), in sixtieths of a second.
                audio_manager:set_track_volume(0, (sound_constants.music_fade or 300) / 60)
                end_ticks = story and 900 or 1200
                end_flags = result == 1 and 8 or (result == 3 and 0x120 or 0x110)
                show()
            end
        else
            local left = end_ticks - (ticks - end_start)
            local flags = end_flags
            if story then
                if end_flags == 0x120 and left <= 450 then flags = 0x10 end
            elseif left <= 600 then
                -- The red flash (0x100) stays on after a lost mission: the code only clears the other messages.
                flags = (left <= 450 and 0x40 + 0x80 or 0x40) + (end_flags >= 0x100 and 0x100 or 0)
            end
            if flags ~= end_flags then
                -- The numbers of the target (while it is on) and of the score (0x789485, once, as the score comes on):
                -- the time that is left only counts if the mission was won.
                if hud ~= nil and flags >= 0x40 then
                    local time_left = won and math.max(time_limit - end_start, 0) or 0
                    hud:set_result(
                      submarine_module:get_targets_down(), submarine_module:get_targets(),
                      submarine_module:get_score(time_left)
                    )
                end
                end_flags = flags
                show()
            end
            if left <= 0 then submarine_module:finish() end
        end
        local down = input_manager:is_game_event_pressed(Config.ACTIONS.START)
        if down and not start_held then
            paused = not paused
            asking = false
            show()
        end
        start_held = down
        down = input_manager:is_game_event_pressed(Config.ACTIONS.SELECT)
        if down and not select_held and paused then
            asking = not asking
            yes = false
            show()
            if hud ~= nil then hud:set_choice(yes) end
        end
        select_held = down
        if paused and asking then
            down = input_manager:is_game_event_pressed("walk_left")
            if down and not left_held then
                yes = true
                if hud ~= nil then hud:set_choice(yes) end
            end
            left_held = down
            down = input_manager:is_game_event_pressed("walk_right")
            if down and not right_held then
                yes = false
                if hud ~= nil then hud:set_choice(yes) end
            end
            right_held = down
            down = input_manager:is_game_event_pressed(Config.ACTIONS.CONFIRM)
            if down and not confirm_held then
                if yes then
                    submarine_module:finish()
                else
                    asking = false
                    show()
                end
            end
            confirm_held = down
        end
        local lights = submarine_module:get_warnings()
        if lights ~= warning then
            warning = lights
            show()
        end
        if hud ~= nil then
            hud:set_launchers({
              submarine_module:get_launcher(0), submarine_module:get_launcher(1), submarine_module:get_launcher(2),
              submarine_module:get_launcher(3)
            })
            hud:update(
              submarine_module:get_depth(), submarine_module:get_speed(), submarine_module:get_yaw(),
              submarine_module:get_pitch(), math.max(submarine_module:get_health(), 0), (time_limit - ticks) / 60
            )
        end
        script:wait(0)
    end
    screen_fade:fade(2, 0, 0, 0, 8)
    screen_fade:wait()
    if hud ~= nil then hud:hide() end
    submarine_module:stop()
    audio_manager:stop_sounds()
    audio_manager:set_track_volume(127, 0)
    entity_manager:set_field_display(true)
    MenuSettings.pause_available = pause_was_available
    -- The result for the field (0x7740d4): the scripts keep the 8 and the 16 bit variables apart, so all are written.
    local result = won and 1 or 0
    Banks[14][94] = result
    Banks[13][94] = result % 256
    Banks[13][95] = math.floor(result / 256)
    return true
end
