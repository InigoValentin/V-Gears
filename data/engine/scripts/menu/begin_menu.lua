if UiContainer == nil then UiContainer = {} end

--- The begin menu, shown when the game starts: new game, load, and some entries to test things.
UiContainer.BeginMenu = UiContainer.Menu.new{

    id = "begin",

    --- Cursor over the entries.
    cursor = UiContainer.Cursor.new{
        widget = "BeginMenu.Container.Cursor",
        total = 9,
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

    --- What each entry does. Indexed by cursor position.
    actions = {
        -- 1: New game
        function(self)
            generate_control_key()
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

        -- 3: Quick map (NMKIN_3 test), with the test data.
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

        -- 4: Walkmesh test map.
        function(self)
            script:request_end_sync(Script.UI, "BeginMenu", "hide", 0)
            -- console("camera_free true")
            map("test_2")
            MenuSettings.pause_available = true
        end,

        -- 5: World map test, with the test data.
        function(self)
            if DebugData then DebugData.apply() end
            set_party(0, 2, 3)
            script:request_end_sync(Script.UI, "BeginMenu", "hide", 0)
            -- console("camera_free true")
            MenuSettings.pause_available = true
            world_map_module:init()
        end,

        -- 6: World map 1 (WM2).
        function(self)
            set_party(0, 2, 3)
            script:request_end_sync(Script.UI, "BeginMenu", "hide", 0)
            -- console("camera_free true")
            MenuSettings.pause_available = true
            world_map_module:init(1)
        end,

        -- 7: World map 2 (WM3).
        function(self)
            set_party(0, 2, 3)
            script:request_end_sync(Script.UI, "BeginMenu", "hide", 0)
            -- console("camera_free true")
            MenuSettings.pause_available = true
            world_map_module:init(2)
        end,

        -- 8: Start map.
        function(self)
            load_field_map_request("startmap", "")
            -- console("camera_free false")
            script:request_end_sync(Script.UI, "BeginMenu", "hide", 0)
            MenuSettings.pause_available = true
        end,

        -- 9: Test battle, with the test data.
        function(self)
            if DebugData then DebugData.apply() end
            --load_field_map_request("startmap", "")
            -- console("camera_free false")
            script:request_end_sync(Script.UI, "BeginMenu", "hide", 0)
            set_party(0, 2, 3)
            Battle.start(372) -- Single level 2 MP, easy test battle
            MenuSettings.pause_available = true
        end,
    },

    states = {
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
