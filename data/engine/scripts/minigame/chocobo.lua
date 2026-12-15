--- The chocobo race (minigame 1).
--
-- game/minigame/chocobo/chocobo.lua, which the installer writes from the data of the game, has the guides of the
-- long and the short track. The race is not implemented yet: Chocobo.view only shows a track, from a camera that
-- goes along it.
Chocobo = {}

local TRACKS = {long = 0, short = 1}

--- Loads the guides of the tracks into the module.
--
-- @return True if the data is installed.
Chocobo.load = function()
    local chunk = loadfile("game/minigame/chocobo/chocobo.lua")
    if chunk == nil then return false end
    ChocoboData = nil
    chunk()
    if ChocoboData == nil or ChocoboData.tracks == nil then return false end
    chocobo_module:clear()
    for name, number in pairs(TRACKS) do
        local track = ChocoboData.tracks[name]
        if track ~= nil then
            for _, guide in ipairs(track.guides) do chocobo_module:add_guide(number, guide.left, guide.right) end
        end
    end
    return true
end

--- Shows a track from a camera that goes along it, until Chocobo.hide.
--
-- @param name "long" or "short".
-- @return True if it is shown.
Chocobo.view = function(name)
    if not Chocobo.load() then
        print("The data of the chocobo race is not installed.")
        return false
    end
    return chocobo_module:start(TRACKS[name or "long"])
end

--- Removes the track.
Chocobo.hide = function()
    chocobo_module:stop()
end
