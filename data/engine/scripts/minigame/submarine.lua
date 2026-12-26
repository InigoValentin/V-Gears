--- The submarine minigame (minigame 4).
--
-- It shows the data that the installer read from ff7.exe (game/minigame/submarine/submarine.lua): the map of a stage
-- (the digit is the depth of the floor, 0 is land) and the ships at its points, and the player drives a ship as the game
-- does (TRIANGLE and CROSS change the gear, the arrows turn it, L1 and L2 go up and down), until START. It has none of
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
    for _, point in ipairs(data.points) do
        -- The player's ship is not known yet: the blue model stands at each point.
        submarine_module:add_ship(1, point[1], point[2], point[3])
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
    local start_held = true
    while not submarine_module:is_finished() do
        -- START leaves.
        local down = input_manager:is_game_event_pressed(Config.ACTIONS.START)
        if down and not start_held then submarine_module:finish() end
        start_held = down
        script:wait(0)
    end
    screen_fade:fade(2, 0, 0, 0, 8)
    screen_fade:wait()
    submarine_module:stop()
    entity_manager:set_field_display(true)
    MenuSettings.pause_available = pause_was_available
    return true
end
