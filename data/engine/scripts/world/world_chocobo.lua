--[[
The wild Chocobos of the world map: the battles on their tracks, the one that is caught, and the colour of
the Chocobo of the player.
]]

WorldChocobo = WorldChocobo or {}

--- The byte of the game variables where the battles keep the rating of the Chocobo (0xDB22C0 of ff7.exe,
-- the value 9 of the world scripts), and the one that their enemy scripts set when it is caught.
WorldChocobo.RATING = 1020
WorldChocobo.CAUGHT = 84

--- The music of the battles with a Chocobo.
WorldChocobo.MUSIC = "43"

--- What is added to the colours of the model for each colour (table at 0x95F438 of ff7.exe, of 255).
WorldChocobo.COLOURS = {
    yellow = {50, 50, -30}, green = {-30, 50, -30}, blue = {-30, 50, 50}, black = {-80, -80, -80},
    gold = {69, 17, -147},
}

--- The same for the submarines.
WorldChocobo.SUBMARINE_COLOURS = {red = {0, -255, -255}, blue = {-17, -15, 10}}

--- The materia that attracts Chocobos, and the most that the party can have.
local LURE_MATERIA = 9
local LURE_LIMIT = 32

--- How much the Chocobo Lure materia of the party attracts them (0x5CB097 of ff7.exe).
WorldChocobo.get_lure = function()
    local lure = 0
    local materia = Game.Materia[LURE_MATERIA]
    for slot = 1, Party.MAX do
        local character = Party[slot] ~= nil and Characters[Party[slot]]
        for _, part in ipairs(character and {"weapon", "armor"} or {}) do
            for position = 0, 7 do
                local equipped = character[part].materia[position]
                if equipped ~= nil and equipped.id == LURE_MATERIA and materia ~= nil then
                    local level = 1
                    for number, ap in pairs(materia.levels_ap) do
                        if (equipped.ap or 0) >= ap and number > level then level = number end
                    end
                    local param = materia.ability.param
                    lure = lure + (param[level] or param[#param] or 0)
                end
            end
        end
    end
    return math.min(lure, LURE_LIMIT)
end

--- A battle with a Chocobo, called by the engine on the tracks.
-- @param battle Battle ID.
-- @param rating What the Chocobo is like.
WorldChocobo.encounter = function(battle, rating)
    Write(WorldChocobo.RATING, rating % 256)
    Write(WorldChocobo.CAUGHT, 0)
    BattleMusic.next = WorldChocobo.MUSIC
    Encounter.start(battle)
end

local function colour_entity(name, colour)
    local values = colour or {0, 0, 0}
    world_map_module:set_entity_colour(name, values[1] / 255, values[2] / 255, values[3] / 255)
end

--- Gives the Chocobo and the submarine the colours that the init of the map asks for.
-- @param chocobo Name of the colour of the Chocobo of the player, nil for a wild one, which is yellow
-- (ff7.exe, 0x757C28, gives its model the first colour of the table).
-- @param submarine Name of the colour of the submarine, or nil.
WorldChocobo.apply_colours = function(chocobo, submarine)
    local container = EntityContainer["WorldMapChocobo"]
    if container ~= nil and container.set_color then container:set_color(chocobo or "yellow") end
    colour_entity("WorldMapChocobo", WorldChocobo.COLOURS[chocobo or "yellow"])
    WorldChocobo.apply_submarine_colour(submarine)
end

--- Gives the submarine its colour.
-- @param submarine Name of the colour, or nil for the one of the model.
WorldChocobo.apply_submarine_colour = function(submarine)
    colour_entity("WorldMapSubmarine", submarine and WorldChocobo.SUBMARINE_COLOURS[submarine])
end

--- After a battle on the world map: if a Chocobo was caught, the player rides it, as the init of the map
-- does when ff7.exe loads it again after the battle.
WorldChocobo.after_battle = function()
    if not world_map_module:is_active() or world_map_module:get_map_id() ~= 0 then return end
    if Read(WorldChocobo.CAUGHT) == 0 then return end
    local player = entity_manager:get_player_entity()
    local chocobo = entity_manager:get_entity("WorldMapChocobo")
    if player == nil or chocobo == nil or player:get_name() ~= "WorldMapCloud" then return end
    Write(WorldChocobo.CAUGHT, 0)
    -- The Chocobo exists, and the player is on it.
    WriteBit(1008, 1)
    WriteBit(1009, 1)
    local x, _, z = player:get_position()
    local mesh_x, mesh_z = math.floor(x / WorldVM.MESH_SIZE), math.floor(z / WorldVM.MESH_SIZE)
    Write(898, mesh_x)
    Write(899, mesh_z)
    WriteWord(904, math.floor((x - mesh_x * WorldVM.MESH_SIZE) * 4096))
    WriteWord(906, math.floor((z - mesh_z * WorldVM.MESH_SIZE) * 4096))
    local chocobo_x, _, chocobo_z = chocobo:get_position()
    world_map_module:move_entity("WorldMapChocobo", x - chocobo_x, z - chocobo_z)
    chocobo:set_visible(true)
    chocobo:set_solid(true)
    WorldChocobo.apply_colours(nil, nil)
    if WorldSave then WorldSave.kept["Chocobo"] = nil end
    WorldEvents.add_entity(4)
    local container = EntityContainer["WorldMapChocobo"]
    if not (container and container:board()) then print("Could not ride the caught Chocobo") end
end
