if UiContainer == nil then UiContainer = {} end

--- The game over screen.
--
-- Shown when the whole party dies in battle. It fades to black, plays the game over music, and
-- when the player confirms, goes back to the begin menu.
UiContainer.GameOver = {

    --- Music to play. Name as in the musics file (57 is the game over music of the original game).
    MUSIC = "57",

    --- Indicates that the screen is being shown.
    active = false,

    --- Indicates that the screen is fully shown and can be dismissed.
    ready = false,

    --- Indicates that the game has been ended by a script of a field, and not by a lost battle.
    from_field = false,

    --- Shows the game over screen.
    show = function(self)
        self.active = true
        self.ready = false
        UiContainer.current_menu = "game_over"
        ui_manager:get_widget("GameOver.Container.Text"):set_visible(false)
        ui_manager:get_widget("GameOver"):set_visible(true)
        audio_manager:play_music(self.MUSIC)
        local background = ui_manager:get_widget("GameOver.Background")
        background:play_animation_stop("FadeIn")
        background:animation_sync()
        -- ff7.exe leaves the field when a script ends the game (GAMEOVER): once the screen is black
        -- the field is unloaded, so its scripts don't go on behind it. This also ends the script
        -- that called it, which waits for this.
        if self.from_field then entity_manager:clear_field() end
        ui_manager:get_widget("GameOver.Container.Text"):set_visible(true)
        self.ready = true
        return 0
    end,

    --- Handles button events.
    --
    -- Confirming, once the screen is shown, leaves it.
    on_button = function(self, button, event)
        if self.active == false or self.ready == false then do return 0 end end
        if button == Config.ACTIONS.CONFIRM then self:leave() end
        return 0
    end,

    --- Leaves the game over screen and goes back to the begin menu.
    --
    -- TODO: Reload the last save, as the original game does. For now the party is healed, so the
    -- debug battles of the begin menu can be started again.
    leave = function(self)
        self.active = false
        self.ready = false
        ui_manager:get_widget("GameOver.Container.Text"):set_visible(false)
        ui_manager:get_widget("GameOver"):set_visible(false)
        for i = 1, Party.MAX do
            if Party[i] ~= nil then
                local stats = Characters[Party[i]].stats
                stats.hp.current = stats.hp.max or stats.hp.base
            end
        end
        -- A script of a field can end the game with no battle.
        if not self.from_field then Battle.finish() end
        -- A battle on the world map goes back to it when it finishes: it is closed, or it would go on
        -- behind the menu.
        if world_map_module:is_active() then world_map_module:close() end
        -- A battle of a field goes back to it when it finishes, and the field would go on behind the
        -- menu: it is unloaded.
        entity_manager:clear_field()
        -- The countdown of the scenes (the bombing mission) doesn't go on in the begin menu.
        Timer.set(0)
        -- The music of the battle's field or map starts again when the battle ends: the menu has none.
        audio_manager:stop_music()
        self.from_field = false
        MenuSettings.pause_available = false
        UiContainer.current_menu = ""
        script:request_end_sync(Script.UI, "BeginMenu", "show", 0)
        return 0
    end,
}
