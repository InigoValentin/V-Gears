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
-- @param story True in the story, false in the Gold Saucer.
-- @return False if it can't be played (the data is not installed).
Submarine.play = function(story)
    if SubmarineData == nil then
        local data = loadfile("game/minigame/submarine/submarine.lua")
        if data == nil then return false end
        data()
    end
    if SubmarineData.models == nil or not Submarine.set_up(1) then return false end
    if not submarine_module:start() then return false end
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
    local show = function()
        submarine_module:set_paused(paused)
        if hud ~= nil then hud:set_flags(paused and (asking and 2 or 5) or 0) end
    end
    while not submarine_module:is_finished() do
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
        end
        select_held = down
        if paused and asking then
            down = input_manager:is_game_event_pressed("walk_left")
            if down and not left_held then yes = true end
            left_held = down
            down = input_manager:is_game_event_pressed("walk_right")
            if down and not right_held then yes = false end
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
        if hud ~= nil then hud:update(submarine_module:get_depth(), submarine_module:get_speed(), submarine_module:get_yaw()) end
        script:wait(0)
    end
    screen_fade:fade(2, 0, 0, 0, 8)
    screen_fade:wait()
    if hud ~= nil then hud:hide() end
    submarine_module:stop()
    entity_manager:set_field_display(true)
    MenuSettings.pause_available = pause_was_available
    return true
end
