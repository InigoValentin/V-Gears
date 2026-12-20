if UiContainer == nil then UiContainer = {} end



UiContainer.Fade = {
    --- True while the screen is black because of {@see fade_before_map_change}: the fade out of the
    -- change of map that follows doesn't start again.
    covered = false,

    --- Fades to black before the end of a movie that is followed by a change of map (the movie is
    -- asked for it with set_fade_at_end), so it ends with the screen black.
    fade_before_map_change = function( self )
        local fade = ui_manager:get_widget( "Fade.Screen" )
        UiContainer.Fade.covered = true
        fade:play_animation_stop( "FadeOut" )
        fade:animation_sync()

        return 0;
    end,

    fade_in = function( self )
        UiContainer.Fade.covered = false
        local fade = ui_manager:get_widget( "Fade.Screen" )
        fade:play_animation_stop( "FadeIn" )
        fade:animation_sync()

        return 0;
    end,



    --- Transition from the field or the world map to the battle in Battle.pending_id.
    --
    -- The screen flashes white and the battle starts under the flash, which BattleUi.show reveals.
    battle_transition = function( self )
        -- The player can't move during the transition. It's unlocked when the battle ends, unless
        -- the player was already locked.
        Battle.locked_by_transition = not entity_manager:is_player_locked()
        player_lock( true )
        local fade = ui_manager:get_widget( "Fade.Screen" )
        fade:set_colour( 1, 1, 1 )
        fade:play_animation_stop( "BattleFlash" )
        fade:animation_sync()
        local started = battle_manager:start_battle( Battle.pending_id )
        -- The battle takes over the screen, so the cover of the field goes away. It also goes away
        -- if the battle couldn't start.
        fade:set_alpha( 0 )
        fade:set_colour( 0, 0, 0 )
        if started then
            Battle.count_battle()
            UiContainer.BattleUi.show( UiContainer.BattleUi )
        else
            Battle.cancel()
        end
        return 0
    end,

    --- Leaves a battle that was escaped from: fades to black, ends the battle and fades in again.
    battle_escape = function( self )
        local fade = ui_manager:get_widget( "Fade.Screen" )
        fade:set_colour( 0, 0, 0 )
        fade:play_animation_stop( "BattleLeave" )
        fade:animation_sync()
        UiContainer.BattleUi:finish_battle()
        fade:play_animation_stop( "FadeIn" )
        fade:animation_sync()
        return 0
    end,

    fade_out = function( self )
        if UiContainer.Fade.covered then return 0 end
        local fade = ui_manager:get_widget( "Fade.Screen" )
        fade:play_animation_stop( "FadeOut" )
        fade:animation_sync()

        return 0;
    end,
}
