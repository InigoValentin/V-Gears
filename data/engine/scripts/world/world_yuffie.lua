--[[
The battles with Yuffie in the forests and the jungles of the world map, before she joins. The engine chooses
them as ff7.exe does (0x75D951), and this says when they can happen and what comes after.
]]

WorldYuffie = WorldYuffie or {}

--- The bit of the game variables that the fields set while Yuffie can be found: the bit 0 of the byte 133 of
-- the bank 3 (0xDB2049 of ff7.exe), as an address of the world scripts.
WorldYuffie.AVAILABLE_BIT = (256 + 133) * 8
--- The FIELD.TBL record of the field that follows a battle that is won: yougan2, where she can join.
WorldYuffie.SCENE = 33

--- The level that the engine chooses the battle with: the one of Cloud, 0 if she can't be found.
WorldYuffie.get_level = function()
    if ReadBit(WorldYuffie.AVAILABLE_BIT) == 0 then return 0 end
    return Characters[0] and Characters[0].level or 0
end

--- A battle with Yuffie, called by the engine.
-- @param battle Battle ID.
WorldYuffie.encounter = function(battle)
    WorldYuffie.fighting = true
    Encounter.start(battle)
end

--- After a battle on the world map: if it was with Yuffie and it was won, the scene with her starts.
-- @param won True if the battle was won.
WorldYuffie.after_battle = function(won)
    local fought = WorldYuffie.fighting
    WorldYuffie.fighting = false
    if fought and won then EnterFieldScene(WorldYuffie.SCENE, 0) end
end
