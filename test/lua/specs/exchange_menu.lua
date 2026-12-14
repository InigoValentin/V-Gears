-- A weapon with four slots and an armor with two for the first character, two and three for the second.
local function exchange()
    local slots = {[1] = 4, [2] = 2, [3] = 2, [4] = 3}
    local env = sandbox({})
    env.Config = {CONTROLS = {UP = 1, DOWN = 2, LEFT = 3, RIGHT = 4}, ACTIONS = {L1 = 5, R1 = 6, MENU = 7}}
    env.MAX_MATERIA_SLOTS = 10
    env.Materia = {}
    env.Game = {Items = {}}
    for id, count in pairs(slots) do
        env.Game.Items[id] = {slots = {}}
        for s = 1, count do env.Game.Items[id].slots[s] = 0 end
    end
    env.Characters = {
        [0] = {weapon = {id = 1, materia = {}}, armor = {id = 2, materia = {}}},
        [1] = {weapon = {id = 3, materia = {}}, armor = {id = 4, materia = {}}},
        recalculate_stats = function() end,
    }
    env.UiContainer = {Menu = {new = function(menu) return menu end}, Sound = {}, play_sound = function() end}
    local chunk = assert(loadfile(SCRIPTS .. "/menu/exchange_menu.lua"))
    setfenv(chunk, env)
    chunk()
    local menu = env.UiContainer.ExchangeMenu
    menu.chars = {0, 1}
    menu.refresh = function() end
    return menu, env
end

test("exchange swaps whole rows and sends the materia that don't fit to the inventory", function()
    local menu, env = exchange()
    env.Characters[0].weapon.materia = {[0] = "a", [3] = "b"}
    env.Characters[1].weapon.materia = {[1] = "c"}
    truthy(menu:swap_groups({kind = "row", char = 1, part = "weapon"}, {kind = "row", char = 2, part = "weapon"}))
    same(env.Characters[0].weapon.materia, {[1] = "c"})
    same(env.Characters[1].weapon.materia, {[0] = "a"})
    same(env.Materia, {"b"})
end)

test("exchange swaps the weapons and armors of two characters", function()
    local menu, env = exchange()
    env.Characters[0].weapon.materia = {[0] = "a"}
    env.Characters[0].armor.materia = {[1] = "b"}
    env.Characters[1].armor.materia = {[0] = "c", [2] = "d"}
    truthy(menu:swap_groups({kind = "char", char = 1}, {kind = "char", char = 2}))
    same(env.Characters[0].weapon.materia, {})
    same(env.Characters[0].armor.materia, {[0] = "c"})
    same(env.Characters[1].weapon.materia, {[0] = "a"})
    same(env.Characters[1].armor.materia, {[1] = "b"})
    same(env.Materia, {"d"})
end)

test("exchange doesn't swap without room for the materia that don't fit", function()
    local menu, env = exchange()
    for i = 1, env.MAX_MATERIA_SLOTS do env.Materia[i] = "full" end
    env.Characters[0].weapon.materia = {[3] = "a"}
    falsy(menu:swap_groups({kind = "row", char = 1, part = "weapon"}, {kind = "row", char = 2, part = "weapon"}))
    same(env.Characters[0].weapon.materia, {[3] = "a"})
    same(env.Characters[1].weapon.materia, {})
end)

test("exchange unequips one materia, a row or a character", function()
    local menu, env = exchange()
    env.Characters[0].weapon.materia = {[0] = "a", [1] = "b"}
    env.Characters[0].armor.materia = {[0] = "c"}
    env.Characters[1].weapon.materia = {[0] = "d"}
    menu.pos = {kind = "equip", char = 1, part = "weapon", slot = 1}
    menu:unequip()
    same(env.Materia, {"b"})
    menu.pos = {kind = "char", char = 1}
    menu:unequip()
    same(env.Materia, {"b", "a", "c"})
    menu.pos = {kind = "row", char = 2, part = "weapon"}
    menu:unequip()
    same(env.Materia, {"b", "a", "c", "d"})
    same(env.Characters[0].weapon.materia, {})
    same(env.Characters[1].weapon.materia, {})
end)
