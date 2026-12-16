if UiContainer == nil then UiContainer = {} end

--- The numbers over the chocobo race. Chocobo.play shows it when the race starts and updates it every frame.
UiContainer.ChocoboHud = {

    --- Shows the screen.
    show = function(self)
        ui_manager:get_widget("ChocoboHud.Container.Banner"):set_visible(false)
        ui_manager:get_widget("ChocoboHud"):set_visible(true)
    end,

    --- Hides the screen.
    hide = function(self)
        ui_manager:get_widget("ChocoboHud"):set_visible(false)
    end,

    --- Writes a text in the middle, or nothing.
    --
    -- @param text The text, nil to hide it.
    banner = function(self, text)
        local widget = ui_manager:get_widget("ChocoboHud.Container.Banner")
        widget:set_visible(text ~= nil)
        if text ~= nil then ui_manager:get_widget("ChocoboHud.Container.Banner.Value"):set_text(text) end
    end,

    --- Writes the numbers.
    --
    -- @param rank The place of the player now.
    -- @param time The seconds of the race. The font of the digits has no quote marks, the parts of the time are
    -- separated with colons.
    -- @param stamina The stamina of the chocobo.
    update = function(self, rank, time, stamina)
        local root = "ChocoboHud.Container."
        ui_manager:get_widget(root .. "Place.Value"):set_text(tostring(rank))
        ui_manager:get_widget(root .. "Place.Of"):set_text("/6")
        local minutes = math.floor(time / 60)
        local seconds = math.floor(time % 60)
        local tenths = math.floor((time * 10) % 10)
        ui_manager:get_widget(root .. "Time.Value"):set_text(
            UiContainer.zero_pad_value(minutes, 2) .. ":" .. UiContainer.zero_pad_value(seconds, 2) .. ":" .. tenths
        )
        ui_manager:get_widget(root .. "Stamina.Value"):set_text(UiContainer.pad_value(stamina, 4))
    end,
}
