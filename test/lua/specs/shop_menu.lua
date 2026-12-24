-- The counters of the shop menu (scripts/menu/shop_menu.lua).

local function shop()
    local env = sandbox({})
    env.Config = {CONTROLS = {UP = 1, DOWN = 2, LEFT = 3, RIGHT = 4}, ACTIONS = {L1 = 5, R1 = 6, MENU = 7, CANCEL = 8, CONFIRM = 9}}
    env.MAX_MATERIA_SLOTS = 10
    env.MAX_INVENTORY_SLOTS = 10
    env.Materia = {}
    env.Inventory = {get_item_quantity = function() return 0 end}
    env.Game = {Items = {}, Materia = {}}
    local function make(t) return t end
    env.UiContainer = {Menu = {new = make}, Cursor = {new = make}, ListCursor = {new = make}, Sound = {},
        play_sound = function() end}
    env.Characters = {}
    local chunk = assert(loadfile(SCRIPTS .. "/menu/shop_menu.lua"))
    setfenv(chunk, env)
    chunk()
    env.Characters.is_guest = function(id)
        local character = env.Characters[id]
        return character ~= nil and (character.char_id == 9 or character.char_id == 10)
    end
    return env.UiContainer.ShopMenu, env
end

local function character(id, enabled, weapon, materia)
    return {char_id = id, enabled = enabled, weapon = {id = weapon, materia = {[0] = materia}}, armor = {id = 0, materia = {}}}
end

test("the equipped counter only counts the characters of the PHS", function()
    local menu, env = shop()
    env.Characters[0] = character(0, true, 5, {id = 7})
    -- A character that has not joined yet.
    env.Characters[1] = character(1, false, 5, {id = 7})
    -- The slot of Cait Sith holds the young Cloud of the flashbacks, and the one of Vincent has Sephiroth.
    env.Characters[6] = character(9, true, 5, {id = 7})
    env.Characters[7] = character(10, true, 5, {id = 7})
    eq(menu:equipped_count({materia = true, id = 7}), 1)
    eq(menu:equipped_count({materia = false, id = 5}), 1)
end)
