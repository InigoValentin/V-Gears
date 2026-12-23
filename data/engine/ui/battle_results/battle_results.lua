if UiContainer == nil then UiContainer = {} end

--- Root of the widgets of the screen.
local ROOT = "BattleResults.Container."

--- Colour of the texts of a row.
local WHITE = {1, 1, 1}

--- Colour of the texts of a row whose character gained a level.
local YELLOW = {0.9, 0.9, 0}

--- Width in pixels of the full EXP bar.
local BAR_WIDTH = 54

--- Fades the whole screen (the Fade screen, over everything) to black or from black, and waits for it.
--
-- @param animation "FadeOut" (to black) or "FadeIn" (from black).
local function fade(animation)
    local screen = ui_manager:get_widget("Fade.Screen")
    screen:set_colour(0, 0, 0)
    screen:play_animation_stop(animation)
    screen:animation_sync()
end

--- Rows of the list of items won.
local ITEM_ROWS = 16

--- Escapes the characters that the text parser would take as markup (some materia names, like HP<->MP).
local function escape(text)
    return (string.gsub(tostring(text), "[&<>]", {["&"] = "&amp;", ["<"] = "&lt;", [">"] = "&gt;"}))
end

--- The level of a character with some experience, never below the level it had.
--
-- @param char_id ID of the character.
-- @param level Level to start from.
-- @param exp Total experience.
local function level_for(char_id, level, exp)
    while level < Characters.MAX_LEVEL and exp >= Characters.exp_threshold(char_id, level) do level = level + 1 end
    return level
end

--- The screen with the experience and AP won in a battle ("Gained EXP and AP.").
--
-- It fades in over the battle once the victory poses end. When the player confirms, the experience of
-- each character counts up, its level going up as it reaches the next one. Then the limit techniques
-- learned and the materia that gained a level are shown, in a window over the row of their character.
-- After that comes a second screen ("Gained gil and item(s).") with the gil won, the gil the party has
-- now and the list of the items won, already in the inventory. Unlike the original, nothing is chosen in
-- it: confirming closes it.
UiContainer.BattleResults = {

    --- Seconds that the experience takes to count up, whatever the amount.
    COUNT_TIME = 1.5,

    --- Indicates that the screen is being shown.
    active = false,

    --- What the screen is doing: "fading", "ready" (waiting to count), "counting", "popups", "spoils" or
    -- "closing".
    state = "hidden",

    --- Results to show, given before showing the screen (see show):
    -- {exp, ap, rows = {[1..3] = {char_id, exp_before, exp_after, level_before, popups} or nil},
    -- gil, total (gil of the party after the battle), items = {{name, count}}, on_done = function}.
    -- Each popup is {text} for a limit technique, or {text, type, level, max_level} for a materia.
    results = nil,

    --- Game time when the counting started.
    count_start = 0,

    --- Index of the popups being shown in each row.
    popup = 0,

    --- Sets the results to show. Call it before requesting show.
    set_results = function(self, results)
        self.results = results
    end,

    --- Shows the screen, with the experience as it was before the battle: the battle fades to black, and
    -- the screen fades in from it.
    show = function(self)
        if self.results == nil then return 0 end
        self.active = true
        self.state = "fading"
        self.popup = 0
        fade("FadeOut")
        ui_manager:get_widget(ROOT .. "Title.Text"):set_text("<include name=\"BattleResultsTitle\"/>")
        ui_manager:get_widget(ROOT .. "Exp.Value"):set_text(UiContainer.pad_value(self.results.exp, 8))
        ui_manager:get_widget(ROOT .. "Ap.Value"):set_text(UiContainer.pad_value(self.results.ap, 8))
        ui_manager:get_widget(ROOT .. "Exp"):set_visible(true)
        ui_manager:get_widget(ROOT .. "Ap"):set_visible(true)
        ui_manager:get_widget(ROOT .. "Gil"):set_visible(false)
        ui_manager:get_widget(ROOT .. "Items"):set_visible(false)
        for r = 1, 3 do
            local path = ROOT .. "Row" .. tostring(r)
            local row = self.results.rows[r]
            ui_manager:get_widget(path):set_visible(true)
            ui_manager:get_widget(path .. ".Popup"):set_visible(false)
            ui_manager:get_widget(path .. ".Character"):set_visible(row ~= nil)
            if row ~= nil then
                ui_manager:get_widget(path .. ".Character.Portrait"):set_image("characters/" .. tostring(row.char_id) .. ".png")
                self:show_exp(r, row.exp_before)
            end
        end
        ui_manager:get_widget("BattleResults"):set_visible(true)
        fade("FadeIn")
        if self.active then self.state = "ready" end
        return 0
    end,

    --- Shows the experience of a row, with the level, the experience left for the next one and the bar.
    --
    -- @param r Row (1 to 3).
    -- @param exp Total experience to show.
    show_exp = function(self, r, exp)
        local row = self.results.rows[r]
        local id = row.char_id
        local level = level_for(id, row.level_before, exp)
        local next, fraction = 0, 0
        if level < Characters.MAX_LEVEL then
            local from, to = Characters.exp_threshold(id, level - 1), Characters.exp_threshold(id, level)
            next = math.max(0, to - exp)
            if to > from then fraction = (exp - from) / (to - from) end
        end
        local path = ROOT .. "Row" .. tostring(r) .. ".Character."
        local colour = level > row.level_before and YELLOW or WHITE
        -- The text is set after the colour to apply it.
        local texts = {
            {"Name", escape(Characters[id].name)}, {"LevelLbl", "<include name=\"BattleResultsLevel\"/>"},
            {"Level", UiContainer.pad_value(level, 2)}, {"ExpLbl", "<include name=\"BattleResultsExpLbl\"/>"},
            {"Exp", UiContainer.pad_value(exp, 8)}, {"ExpP", "<include name=\"BattleResultsP\"/>"},
            {"NextLbl", "<include name=\"BattleResultsNext\"/>"}, {"Next", UiContainer.pad_value(next, 8)},
            {"NextP", "<include name=\"BattleResultsP\"/>"},
        }
        for _, text in ipairs(texts) do
            local widget = ui_manager:get_widget(path .. text[1])
            widget:set_colour(colour[1], colour[2], colour[3])
            widget:set_text(text[2])
        end
        UiContainer.set_bar(path .. "NextLevelLinePart", fraction, BAR_WIDTH)
    end,

    --- Advances the counting of the experience. Called every frame by the battle.
    --
    -- @param now Game time.
    update = function(self, now)
        if not self.active or self.state ~= "counting" then return end
        local u = math.min(1, (now - self.count_start) / self.COUNT_TIME)
        for r = 1, 3 do
            local row = self.results.rows[r]
            if row ~= nil then
                self:show_exp(r, row.exp_before + math.floor((row.exp_after - row.exp_before) * u))
            end
        end
        if u >= 1 then self:next_popups() end
    end,

    --- Shows the next popup of each row (the limit techniques first, then the materia).
    --
    -- @return True if any row has one.
    next_popups = function(self)
        self.state = "popups"
        self.popup = self.popup + 1
        local any = false
        for r = 1, 3 do
            local row = self.results.rows[r]
            local popup = row ~= nil and row.popups[self.popup] or nil
            local path = ROOT .. "Row" .. tostring(r) .. ".Popup"
            ui_manager:get_widget(path):set_visible(popup ~= nil)
            if popup ~= nil then
                any = true
                local materia = popup.type ~= nil
                ui_manager:get_widget(path .. ".Icon"):set_visible(materia)
                ui_manager:get_widget(path .. ".Stars"):set_visible(materia)
                -- A materia has two lines, its name and what happened to it, and under it the icon and the stars. A
                -- technique that is learned has one.
                local window = ui_manager:get_widget(path)
                window:set_height(materia and 46 or 24)
                window:set_y(100, materia and -47 or -25)
                local text = ui_manager:get_widget(path .. ".Text")
                text:set_text(popup.text)
                -- The place is set after the text, so it is calculated again with the new place and size of the window,
                -- and not with the ones of the popup before. If not, the text of the last row can be left where the
                -- window was, over the icon and the stars.
                text:set_x(0, 10)
                text:set_y(0, 5)
                if materia then
                    ui_manager:get_widget(path .. ".Icon"):set_y(0, 25)
                    ui_manager:get_widget(path .. ".Stars"):set_x(0, 28)
                    ui_manager:get_widget(path .. ".Stars"):set_y(0, 25)
                    ui_manager:get_widget(path .. ".Icon"):set_image("icons/materia_" .. tostring(popup.type) .. ".png")
                    for star = 1, 5 do
                        local sprite = ui_manager:get_widget(path .. ".Stars.Star" .. tostring(star))
                        sprite:set_visible(star <= popup.max_level)
                        sprite:set_image((star <= popup.level and "icons/materia_star_" or "icons/materia_star_empty_")
                          .. tostring(popup.type) .. ".png")
                    end
                end
            end
        end
        return any
    end,

    --- Shows the second screen, with the gil and the items won.
    show_spoils = function(self)
        self.state = "spoils"
        ui_manager:get_widget(ROOT .. "Exp"):set_visible(false)
        ui_manager:get_widget(ROOT .. "Ap"):set_visible(false)
        for r = 1, 3 do ui_manager:get_widget(ROOT .. "Row" .. tostring(r)):set_visible(false) end
        ui_manager:get_widget(ROOT .. "Title.Text"):set_text("<include name=\"BattleResultsSpoilsTitle\"/>")
        ui_manager:get_widget(ROOT .. "Gil.Gained"):set_text(UiContainer.pad_value(self.results.gil or 0, 8))
        ui_manager:get_widget(ROOT .. "Gil.Total"):set_text(UiContainer.pad_value(self.results.total or 0, 8))
        ui_manager:get_widget(ROOT .. "Gil"):set_visible(true)
        local items = self.results.items or {}
        for n = 1, ITEM_ROWS do
            local item = items[n]
            ui_manager:get_widget(ROOT .. "Items.Name" .. tostring(n)):set_text(item ~= nil and escape(item.name) or "")
            ui_manager:get_widget(ROOT .. "Items.Count" .. tostring(n))
              :set_text(item ~= nil and UiContainer.pad_value(item.count, 3) or "")
        end
        ui_manager:get_widget(ROOT .. "Items"):set_visible(true)
    end,

    --- Handles button events.
    on_button = function(self, button, event)
        if not self.active or button ~= Config.ACTIONS.CONFIRM then return 0 end
        if self.state == "ready" then
            audio_manager:play_sound("Cursor")
            self.state = "counting"
            self.count_start = timer:get_game_time_total()
        elseif self.state == "counting" then
            -- Confirming again ends the counting.
            audio_manager:play_sound("Cursor")
            self.count_start = timer:get_game_time_total() - self.COUNT_TIME
            self:update(timer:get_game_time_total())
        elseif self.state == "popups" then
            audio_manager:play_sound("Cursor")
            if not self:next_popups() then self:show_spoils() end
        elseif self.state == "spoils" then
            audio_manager:play_sound("Cursor")
            self.state = "closing"
            -- It fades, so it must be a script that can wait.
            script:request(Script.UI, "BattleResults", "close", 0)
        end
        return 0
    end,

    --- Closes the screen: it fades to black, the battle ends, and what comes after it (the field, the
    -- world map or the next battle) fades in from black.
    close = function(self)
        fade("FadeOut")
        self:leave()
        fade("FadeIn")
        return 0
    end,

    --- Hides the screen and tells the battle that the results have been seen.
    leave = function(self)
        self.active = false
        self.state = "hidden"
        ui_manager:get_widget("BattleResults"):set_visible(false)
        ui_manager:get_widget(ROOT .. "Gil"):set_visible(false)
        ui_manager:get_widget(ROOT .. "Items"):set_visible(false)
        local on_done = self.results.on_done
        self.results = nil
        if on_done ~= nil then on_done() end
    end,
}
