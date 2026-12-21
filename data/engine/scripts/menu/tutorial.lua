--- The tutorials of the menus (the TUTOR opcode of the fields).
--
-- A tutorial opens the main menu and plays it by itself, as ff7.exe does (0x70e4ee): a list of
-- steps that press the buttons of the pad and show texts. The installer converts the files of the
-- game into game/field/tutorials/<name>.lua, which have one list for each tutorial.
Tutorial = {}

--- Frames of a second of the tutorials. The waits of the steps are counted in them.
Tutorial.FRAMES = 30

--- Frames that the tutorial waits after pressing a button, as ff7.exe does.
Tutorial.KEY_WAIT = 20

--- Frames that the tutorial waits after a text.
Tutorial.TEXT_WAIT = 80

--- Frames that the tutorial waits after moving the window of the texts.
Tutorial.WINDOW_WAIT = 60

--- Names of the buttons that the files use.
Tutorial.BUTTONS = {
    UP = function() return Config.CONTROLS.UP end,
    DOWN = function() return Config.CONTROLS.DOWN end,
    LEFT = function() return Config.CONTROLS.LEFT end,
    RIGHT = function() return Config.CONTROLS.RIGHT end,
    CONFIRM = function() return Config.ACTIONS.CONFIRM end,
    CANCEL = function() return Config.ACTIONS.CANCEL end,
    MENU = function() return Config.ACTIONS.MENU end,
    EXTRA = function() return Config.ACTIONS.EXTRA end,
    L1 = function() return Config.ACTIONS.L1 end,
    L2 = function() return Config.ACTIONS.L2 end,
    R1 = function() return Config.ACTIONS.R1 end,
    R2 = function() return Config.ACTIONS.R2 end,
}

--- Loads the tutorials of a file.
--
-- @param name Name of the file, like "mds7pb".
-- @return The list of tutorials, nil if the file isn't installed.
Tutorial.load = function(name)
    local path = "game/field/tutorials/" .. name .. ".lua"
    local chunk = loadfile(path)
    if chunk == nil then return nil end
    return chunk()
end

--- Waits some time without blocking the other scripts of the menu.
--
-- A script that waits with script:wait(seconds) stops the rest of the scripts of its entity, and the
-- buttons that the tutorial presses are handled by the menu, which is that entity. The wait is made
-- of waits of a frame, which let them run.
--
-- @param seconds Time to wait.
Tutorial.wait = function(seconds)
    local target = timer:get_game_time_total() + seconds
    while timer:get_game_time_total() < target do script:wait(0) end
end

--- Plays a step of a tutorial.
--
-- @param step The step: {"wait", frames}, {"key", button}, {"window", x, y} or {"text", text}.
-- @param state Table that keeps the position of the window and the window that shows the text.
-- @return True if the tutorial goes on, false if it ends.
Tutorial.play_step = function(step, state)
    local kind = step[1]
    if kind == "wait" then
        Tutorial.wait(step[2] / Tutorial.FRAMES)
    elseif kind == "key" then
        local button = Tutorial.BUTTONS[step[2]]
        if button ~= nil then script:press_button(button()) end
        Tutorial.wait(Tutorial.KEY_WAIT / Tutorial.FRAMES)
    elseif kind == "window" then
        state.x, state.y = step[2], step[3]
        Tutorial.wait(Tutorial.WINDOW_WAIT / Tutorial.FRAMES)
    elseif kind == "text" then
        if state.window ~= nil and state.window ~= "" then dialog:dialog_close(state.window) end
        -- The window is as wide as the screen leaves it, and as high as the lines of the text.
        local width = math.min(300, 320 - state.x)
        local lines = math.ceil(#step[2] / math.max(1, math.floor(width / 8)))
        state.window = dialog:show_text_at(step[2], state.x, state.y, width, 16 * lines + 8)
        Tutorial.wait(Tutorial.TEXT_WAIT / Tutorial.FRAMES)
    elseif kind == "end" then
        return false
    end
    return true
end

--- Plays a tutorial of the menus, and waits for it to end.
--
-- It is the TUTOR opcode. The main menu is opened for the tutorial and closed at its end, and the
-- keys of the player are ignored in between.
--
-- @param name Name of the file of the tutorials, like "junpb".
-- @param number Number of the tutorial, from 1. A file with only one has it for any number.
tutorial = function(name, number)
    local tutorials = Tutorial.load(name)
    if tutorials == nil then
        print("The tutorials '" .. tostring(name) .. "' are not installed: skipping the tutorial.")
        return
    end
    local steps = tutorials[number] or (#tutorials == 1 and tutorials[1]) or nil
    if steps == nil then
        print("There is no tutorial " .. tostring(number) .. " in '" .. name .. "'.")
        return
    end
    -- The game is paused while the menu is open, and the scripts of the fields don't run then, so
    -- the menu plays the tutorial by itself.
    Tutorial.pending = steps
    script:request_end_sync(Script.UI, "MainMenu", "play_tutorial", 0)
end

--- Plays the steps of a tutorial in the main menu. It runs as a script of the menu.
--
-- Opens the menu, plays the steps with the keys of the player ignored, and closes the menu.
--
-- @param steps The steps of the tutorial.
Tutorial.run = function(steps)
    -- The tutorials use PHS and Save, even where the player can't.
    local shown, locked = Banks[2][28], Banks[2][30]
    for _, name in ipairs({"PHS", "SAVE"}) do MenuAccess.set_enabled(name, true) end
    UiContainer.MainMenu:show()
    -- The steps count the presses from the first entry, whatever the cursor memory leaves.
    UiContainer.MainMenu.cursor:set(1)
    UiContainer.MainMenu.cursor:refresh()
    script:block_input(true)
    -- The texts are over the menu.
    ui_manager:set_widget_on_top("Dialog")
    local state = {x = 10, y = 10, window = nil}
    for _, step in ipairs(steps) do
        if not Tutorial.play_step(step, state) then break end
    end
    script:block_input(false)
    ui_manager:set_widget_on_top("")
    if state.window ~= nil and state.window ~= "" then dialog:dialog_close(state.window) end
    -- Whatever submenu the tutorial left open is closed.
    while UiContainer.current_menu ~= nil and UiContainer.current_menu ~= "" and UiContainer.current_menu ~= "main" do
        script:press_button(Config.ACTIONS.CANCEL)
        Tutorial.wait(Tutorial.KEY_WAIT / Tutorial.FRAMES)
    end
    -- The last button of a tutorial usually closes the menu: it is waited for, because closing it
    -- again would wait forever for an animation that doesn't play.
    if UiContainer.current_menu == "main" then
        UiContainer.MainMenu:hide()
    else
        while ui_manager:get_widget("MainMenu"):is_visible() do script:wait(0) end
    end
    Banks[2][28], Banks[2][30] = shown, locked
end
