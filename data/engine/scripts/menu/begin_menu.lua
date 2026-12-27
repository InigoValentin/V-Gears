if UiContainer == nil then UiContainer = {} end

--- Character ids of the party of the test entries.
local CLOUD, BARRET, TIFA, AERITH, RED, YUFFIE, CAIT, VINCENT, CID = 0, 1, 2, 3, 4, 5, 6, 7, 8

--- Starts a battle with a party, from the begin menu.
--
-- The party is raised to the level that the battle asks for, as Ctrl + Shift + F8 does.
--
-- @param battle Battle id (the formation).
-- @param party The characters of the party, Cloud first.
-- @param level Level for the weakest of them.
local function start_battle(battle, party, level)
    if DebugData then DebugData.apply() end
    script:request_end_sync(Script.UI, "BeginMenu", "hide", 0)
    set_party(party[1], party[2], party[3])
    if DebugData then DebugData.level_party(level) end
    Battle.start(battle)
    MenuSettings.pause_available = true
end

--- Clears what the previous test entry of the world map left in the debug data.
local function clear_world_debug()
    WorldMapDebug = WorldMapDebug or {}
    WorldMapDebug.spawn = nil
    WorldMapDebug.party = nil
    WorldMapDebug.situation = nil
    WorldMapDebug.variables = {}
end

--- Opens a map of the world.
--
-- @param map Map of the module (0 WM0, 1 WM2, 2 WM3).
-- @param party The characters of the party.
local function open_world(map, party)
    if DebugData then DebugData.apply() end
    set_party(party[1], party[2], party[3])
    script:request_end_sync(Script.UI, "BeginMenu", "hide", 0)
    MenuSettings.pause_available = true
    world_map_module:init(map)
end

--- Opens a field, from the begin menu.
--
-- @param name Name of the field.
-- @param story The story counter (Banks[2][0]) that the scripts of the field expect.
-- @param party The characters of the party, Cloud first.
local function open_field(name, story, party)
    if DebugData then DebugData.apply() end
    set_party(party[1], party[2], party[3])
    Banks[2][0] = story
    System["MapChanger"].leaving = false
    load_field_map_request(name, "")
    script:request_end_sync(Script.UI, "BeginMenu", "hide", 0)
    MenuSettings.pause_available = true
end

--- Bits of the story that give the vehicles (the debug data explains them).
local VEHICLE_BITS = {Chocobo = 1008, Buggy = 1016, TinyBronco = 1018, Highwind = 1020}

--- Opens the world map at a place of the story, with its vehicles next to the player.
--
-- The vehicles exist, whatever the story says, and wait a few steps from the player.
--
-- @param place Table with `story` (the story counter), `x` and `z` (where the player appears, in world units,
-- from the field exit of a place), `party` and `vehicles` (names of the vehicles).
local function open_world_at(place)
    clear_world_debug()
    local spawn = {Cloud = {place.x, place.z}}
    local bits = {}
    for index, name in ipairs(place.vehicles or {}) do
        -- Around the player, each on its side.
        spawn[name] = {place.x + 0.7 + 0.5 * (index - 1), place.z + 0.5 - 0.9 * ((index - 1) % 2)}
        bits[VEHICLE_BITS[name]] = 1
    end
    WorldMapDebug.spawn = spawn
    WorldMapDebug.variables = {word = {[0] = place.story}, bit = bits}
    WorldMapDebug.party = place.party
    open_world(0, place.party)
end

--- The begin menu, shown when the game starts: new game, load, and some entries to test things.
UiContainer.BeginMenu = UiContainer.Menu.new{

    id = "begin",

    --- Cursor over the entries.
    cursor = UiContainer.Cursor.new{
        widget = "BeginMenu.Container.Cursor",
        total = 7,
    },

    --- Run when the menu is created.
    --
    -- Sets this menu as the one being displayed.
    on_start = function(self)
        -- Engines older than the data have no version.
        ui_manager:get_widget("BeginMenu.Version"):set_text(VGEARS_VERSION and ("V-GEARS v" .. VGEARS_VERSION) or "V-GEARS")
        self:activate()
        self.cursor:refresh()
        return 0
    end,

    --- What each entry of the list does. Indexed by cursor position.
    --
    -- The entries from 4 on only open a window with choices (`choices`).
    actions = {
        -- 1: New game
        function(self)
            generate_control_key()
            set_disk(1)
            load_field_map_request("md1stin", "")
            -- console("camera_free false")
            script:request_end_sync(Script.UI, "BeginMenu", "hide", 0)
            MenuSettings.pause_available = true
        end,

        -- 2: Load, show save menu.
        function(self)
            UiContainer.SaveMenu.operation = "load"
            script:request_end_sync(Script.UI, "SaveMenu", "show", 0)
        end,

        -- 3: Debug room.
        function(self)
            load_field_map_request("startmap", "")
            -- console("camera_free false")
            script:request_end_sync(Script.UI, "BeginMenu", "hide", 0)
            MenuSettings.pause_available = true
        end,

        -- 4: Fields.
        function(self) self:open_choices(4) end,

        -- 5: World map.
        function(self) self:open_choices(5) end,

        -- 6: Battles.
        function(self) self:open_choices(6) end,

        -- 7: Mini games.
        function(self) self:open_choices(7) end,
    },

    --- The windows of the entries from 4 on: a list of the texts of the choices and what each does.
    --
    -- At most `MAX_CHOICES` choices (the lines of the window in the XML).
    choices = {
        -- 4: Fields.
        [4] = {
        {text = "Quick map", run =
            function(self)
                if DebugData then DebugData.apply() end
                Data.progress_game = 27
                set_party(0, 1, -1)
                load_field_map_request("nmkin_3", "")
                -- console("camera_free false")
                script:wait(1)
                script:request_end_sync(Script.UI, "BeginMenu", "hide", 0)
                entity_manager:get_entity("Cloud"):set_position(-1.090750, 15.310307, 17.281244)
                entity_manager:set_player_entity("Cloud")
                script:wait(1)
                entity_manager:get_player_entity():set_position(-1.093750, 15.320307, 17.281244)
                entity_manager:get_entity("Cloud"):jump_to_position(0.46875, 14.9922, -1, 1, 42) -- Triangle 42, 2 steps.
                entity_manager:get_entity("Cloud"):jump_sync()
                entity_manager:player_lock(false)
                MenuSettings.pause_available = true
                -- NMKIN_4 test:
                --[[Data.progress_game = 14
                --load_field_map_request("nmkin_4", "")
                map("nmkin_4")
                -- console("camera_free false")
                script:wait(1.5)
                script:request_end_sync(Script.UI, "BeginMenu", "hide", 0)
                entity_manager:get_entity("Cloud"):set_position(-0.820312, 0.500000, 17.281244)
                entity_manager:set_player_entity("Cloud")
                set_party(0, 1, 4)
                script:wait(0.5)
                entity_manager:get_player_entity():set_position(-0.820312, 0.500000, 17.281244)
                entity_manager:get_entity("Cloud"):jump_to_position(-0.800312, 0.500000, -1, 1) -- Triangle 42, 2 steps.
                entity_manager:get_entity("Cloud"):jump_sync()
                entity_manager:player_lock(false)
                print("TRIANGLE " .. entity_manager:get_entity("Cloud"):get_move_triangle_id())
                MenuSettings.pause_available = true]]
            end,
        },
        {text = "Entity testarea", run =
            function(self)
                script:request_end_sync(Script.UI, "BeginMenu", "hide", 0)
                -- console("camera_free true")
                map("test_2")
                MenuSettings.pause_available = true
            end,
        },
            {text = "Midgar, Sector 5 slums", run = function(self) open_field("mds5_5", 335, {CLOUD, BARRET, TIFA}) end},
            {text = "Wall Market", run = function(self) open_field("blin59", 250, {CLOUD, BARRET, TIFA}) end},
            {text = "Kalm", run = function(self) open_field("elm", 600, {CLOUD, TIFA, AERITH}) end},
            {text = "Kalm, the inn", run = function(self) open_field("elmin1_1", 1000, {CLOUD, TIFA, AERITH}) end},
            {text = "Gold Saucer, gate", run = function(self) open_field("gldgate", 440, {CLOUD, BARRET, AERITH}) end},
            {text = "Gold Saucer, arcade", run = function(self) open_field("games_1", 1008, {CLOUD, TIFA, YUFFIE}) end},
            {text = "Gold Saucer, chocobo races", run = function(self) open_field("chorace", 442, {CLOUD, BARRET, AERITH}) end},
            {text = "Cosmo Canyon", run = function(self) open_field("cosmo", 700, {CLOUD, RED, TIFA}) end},
            {text = "Cosmo Canyon, the inn", run = function(self) open_field("cosin1", 1100, {CLOUD, RED, VINCENT}) end},
            {text = "Icicle Inn", run = function(self) open_field("sninn_1", 1300, {CLOUD, TIFA, CAIT}) end},
            {text = "Great Glacier", run = function(self) open_field("hyou1", 1300, {CLOUD, TIFA, CAIT}) end},
            {text = "The Crater", run = function(self) open_field("crater_1", 1650, {CLOUD, CID, VINCENT}) end},
        },

        -- 5: World map.
        [5] = {
            {text = "World map test", run = function(self)
                clear_world_debug()
                open_world(0, {CLOUD, TIFA, AERITH})
            end},
            {text = "Kalm, the start", run = function(self)
                open_world_at{story = 100, x = 45.27, z = 30.07, party = {CLOUD, BARRET, TIFA}}
            end},
            {text = "Chocobo Farm, a Chocobo", run = function(self)
                open_world_at{story = 400, x = 49.18, z = 27.54, party = {CLOUD, TIFA, AERITH}, vehicles = {"Chocobo"}}
            end},
            {text = "Junon, Buggy and Tiny Bronco", run = function(self)
                open_world_at{story = 900, x = 49.57, z = 41.58, party = {CLOUD, BARRET, RED},
                    vehicles = {"Buggy", "TinyBronco"}}
            end},
            {text = "Fort Condor, Diamond Weapon", run = function(self)
                open_world_at{story = 1100, x = 50.93, z = 38.54, party = {CLOUD, CID, YUFFIE},
                    vehicles = {"Buggy", "TinyBronco", "Chocobo"}}
            end},
            {text = "Cosmo Canyon, Highwind", run = function(self)
                open_world_at{story = 1300, x = 27.52, z = 45.04, party = {CLOUD, CAIT, VINCENT},
                    vehicles = {"Highwind", "Buggy"}}
            end},
            {text = "Nibelheim, Ultimate Weapon", run = function(self)
                open_world_at{story = 1590, x = 21.28, z = 41.71, party = {CLOUD, YUFFIE, VINCENT},
                    vehicles = {"Highwind", "Chocobo"}}
            end},
            {text = "Rocket Town, end of the story", run = function(self)
                open_world_at{story = 1625, x = 22.59, z = 33.46, party = {CLOUD, CID, TIFA},
                    vehicles = {"Highwind", "TinyBronco", "Buggy"}}
            end},
            {text = "World map 1 (WM2)", run = function(self)
                clear_world_debug()
                open_world(1, {CLOUD, TIFA, AERITH})
            end},
            {text = "World map 2 (WM3)", run = function(self)
                clear_world_debug()
                open_world(2, {CLOUD, TIFA, AERITH})
            end},
        },

        -- 6: Battles.
        [6] = {
            {text = "Test battle", run = function(self) start_battle(372, {CLOUD, TIFA, AERITH}, 3) end},
            {text = "Reno (Sector 7 pillar)", run = function(self) start_battle(412, {CLOUD, BARRET, TIFA}, 16) end},
            {text = "Air Buster (side attack)", run = function(self) start_battle(364, {BARRET, CLOUD, TIFA}, 14) end},
            {text = "Carry Armor", run = function(self) start_battle(780, {CLOUD, AERITH, RED}, 40) end},
            {text = "Grunts and Mono Drives", run = function(self) start_battle(317, {CLOUD, TIFA, YUFFIE}, 8) end},
            {text = "Chuse Tanks and Grashtrikes", run = function(self) start_battle(338, {CLOUD, CAIT, VINCENT}, 10) end},
            {text = "Six Adamantaimais", run = function(self) start_battle(27, {CLOUD, CID, RED}, 30) end},
            {text = "Zombie Dragon (final attack)", run = function(self) start_battle(881, {CLOUD, TIFA, BARRET}, 50) end},
        },
        -- 7: Mini games.
        [7] = {
        {text = "Motorbike chase (story)", run = function(self) UiContainer.BeginMenu.play_minigame(function() return Highway.play() end, 0, 37) end},
        {text = "Motorbike chase (arcade)", run = function(self) UiContainer.BeginMenu.play_minigame(function() return Highway.play() end, 1, 53) end},
        {text = "Snowboard (story)", run = function(self) UiContainer.BeginMenu.play_minigame(function() return Snowboard ~= nil and Snowboard.play(true) end, nil, 76) end},
        {text = "Snowboard (Gold Saucer)", run = function(self) UiContainer.BeginMenu.play_minigame(function() return Snowboard ~= nil and Snowboard.play(false) end, nil, 65) end},
        {text = "Submarine (story)", run = function(self) UiContainer.BeginMenu.play_minigame(function() return Submarine ~= nil and Submarine.play(0) end) end},
        {text = "Submarine (arcade 1)", run = function(self) UiContainer.BeginMenu.play_minigame(function() return Submarine ~= nil and Submarine.play(1) end) end},
        {text = "Submarine (arcade 2)", run = function(self) UiContainer.BeginMenu.play_minigame(function() return Submarine ~= nil and Submarine.play(2) end) end},
        {text = "Submarine (arcade 3)", run = function(self) UiContainer.BeginMenu.play_minigame(function() return Submarine ~= nil and Submarine.play(3) end) end},
        {text = "Submarine (arcade 4)", run = function(self) UiContainer.BeginMenu.play_minigame(function() return Submarine ~= nil and Submarine.play(4) end) end},
        {text = "Submarine (arcade 5)", run = function(self) UiContainer.BeginMenu.play_minigame(function() return Submarine ~= nil and Submarine.play(5) end) end},
        {text = "Chocobo race (long track)", run = function(self) UiContainer.BeginMenu.play_chocobo(0, true) end},
        {text = "Chocobo race (short track)", run = function(self) UiContainer.BeginMenu.play_chocobo(1, true) end},
        {text = "Chocobo race (watch and bet)", run = function(self) UiContainer.BeginMenu.play_chocobo(0, false) end},
        },
    },

    --- Cursor over the choices of the open window.
    choice_cursor = UiContainer.Cursor.new{
        widget = "BeginMenu.Container.Choices.Cursor",
        total = 1,
    },

    --- Runs a minigame over the begin menu, which comes back when it ends.
    --
    -- @param play Function that plays it; returns false if it can't (the data isn't installed).
    -- @param arcade 1 for the arcade version of the motorbike chase, 0 for the story one.
    -- @param music Track that plays while it lasts: the one of the field that starts it, or the one that the code
    -- of the minigame asks for (the Gold Saucer snowboard). No track if it is nil.
    play_minigame = function(play, arcade, music)
        local menu = UiContainer.BeginMenu
        script:request_end_sync(Script.UI, "BeginMenu", "hide", 0)
        local previous = Banks[3][115]
        if arcade ~= nil then Banks[3][115] = arcade end
        if music ~= nil then audio_manager:play_music(tostring(music)) end
        if not play() then print("The minigame is not available: the data isn't installed.") end
        Banks[3][115] = previous
        audio_manager:stop_music()
        script:request_end_sync(Script.UI, "BeginMenu", "show", 0)
    end,

    --- Plays the chocobo race over the begin menu, with the chocobo of the debug room.
    --
    -- @param short 1 for the short track, 0 for the long one.
    -- @param ride True to ride, false to watch the race and bet.
    play_chocobo = function(short, ride)
        Banks[11][7] = short
        Banks[11][8] = ride and 1 or 0
        Banks[11][9] = ride and 1 or 0
        Banks[11][28] = 255
        Inventory.money = math.max(Inventory.money, 5000)
        Banks[11][23] = 1
        UiContainer.BeginMenu.play_minigame(function() return Chocobo.play(false) end, nil, 70)
    end,

    --- Opens the window with the choices of an entry.
    open_choices = function(self, entry)
        local choices = self.choices[entry]
        self.open_entry = entry
        for line = 1, UiContainer.BeginMenu.MAX_CHOICES do
            local text = choices[line] and choices[line].text or ""
            ui_manager:get_widget("BeginMenu.Container.Choices.Line" .. line):set_text(text)
        end
        ui_manager:get_widget("BeginMenu.Container.Choices"):set_visible(true)
        -- The window is as tall as its lines.
        ui_manager:get_widget("BeginMenu.Container.Choices"):set_height(16 + 12 * #choices)
        self.choice_cursor.total = #choices
        self.choice_cursor.position = 1
        self.choice_cursor:refresh()
        self:set_state("choices")
    end,

    --- Closes the window with the choices.
    close_choices = function(self)
        ui_manager:get_widget("BeginMenu.Container.Choices"):set_visible(false)
        self:set_state("")
    end,

    --- Lines of the window with the choices.
    MAX_CHOICES = 14,

    states = {
        -- The window with the choices of an entry.
        choices = {
            cursor = function(self) return self.choice_cursor end,
            axis = "vertical",
            confirm_sound = false,
            confirm = function(self, cursor)
                UiContainer.play_sound("Cursor")
                local choice = self.choices[self.open_entry][cursor:index()]
                self:close_choices()
                timer:set_play_time(0)
                Timer.set(0)
                choice.run(self)
            end,
            cancel = function(self) self:close_choices() end,
        },
        [""] = {
            cursor = function(self) return self.cursor end,
            axis = "vertical",
            -- The sound is played before the action, that may take a while.
            confirm_sound = false,
            confirm = function(self, cursor)
                local position = cursor:index()
                -- A new game has its own sound.
                UiContainer.play_sound(position == 1 and "Window" or "Cursor")
                -- The time of the begin menu isn't played time. Loading a game sets its own.
                timer:set_play_time(0)
                Timer.set(0)
                self.actions[position](self)
            end,
        },
    },

    --- Opens the begin menu.
    show = function(self)
        self:activate()
        -- The cursor starts at the first entry, or where it was left if the cursor memory is on.
        if not UiContainer.cursor_memory() then self.cursor.position = 1 end
        self.cursor:refresh()
        ui_manager:get_widget("BeginMenu.Container.Choices"):set_visible(false)
        ui_manager:get_widget("BeginMenu"):set_visible(true)
        return 0
    end,

    --- Hides the begin menu.
    --
    -- It doesn't do anything else.
    hide = function(self)
        self:deactivate("")
        ui_manager:get_widget("BeginMenu"):set_visible(false)
        return 0
    end,
}
