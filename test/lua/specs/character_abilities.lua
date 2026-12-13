-- Abilities that the equipped materia give (core/character_abilities.lua). The materia and items are made up here,
-- the real ones are written by the installer from the game data.

local function abilities()
    local env = sandbox({
        "core/config.lua", "core/data.lua", "core/character_effects.lua", "core/character_abilities.lua",
        "battle/battle_formulas.lua",
    })
    env.Game.Materia = {}
    env.Game.Items = {}
    env.Game.MagicOrder = nil
    return env
end

local function magic_materia(spells, sub_type)
    return {type = 1, sub_type = sub_type or 0, magic = spells, levels_ap = {0, 100, 200, 300, 400}}
end

test("get_materia_level uses the AP needed for each level", function()
    local c = abilities().Characters
    local materia = {levels_ap = {0, 100, 250}}
    eq(c.get_materia_level(materia, 0), 1)
    eq(c.get_materia_level(materia, 99), 1)
    eq(c.get_materia_level(materia, 100), 2)
    eq(c.get_materia_level(materia, 249), 2)
    eq(c.get_materia_level(materia, 250), 3)
    eq(c.get_materia_level(materia, 99999), 3)
end)

test("get_materia_level is 0 when the first level needs AP that the materia hasn't got", function()
    eq(abilities().Characters.get_materia_level({levels_ap = {10, 20}}, 5), 0)
end)

test("get_materia_spells gives the spells up to the level", function()
    local c = abilities().Characters
    local fire = magic_materia({1, 2, 3})
    same(c.get_materia_spells(fire, 0), {})
    same(c.get_materia_spells(fire, 1), {1})
    same(c.get_materia_spells(fire, 2), {1, 2})
    same(c.get_materia_spells(fire, 5), {1, 2, 3})
end)

test("get_materia_spells skips a level that gives no spell", function()
    -- The Full Cure materia gives its spell at the second level: the first position is empty.
    local c = abilities().Characters
    local materia = magic_materia({[2] = 7})
    same(c.get_materia_spells(materia, 1), {})
    same(c.get_materia_spells(materia, 2), {7})
end)

test("get_materia_spells is empty for materia that isn't magic", function()
    local c = abilities().Characters
    same(c.get_materia_spells({type = 2, magic = {1, 2}}, 5), {})
end)

test("get_materia_spells of Master Magic gives every spell once, sorted", function()
    local e = abilities()
    e.Game.Materia[1] = magic_materia({3, 1, 2})
    e.Game.Materia[2] = magic_materia({2, 9})
    local master = magic_materia(nil, e.Characters.MASTER_MAGIC_SUB_TYPE)
    same(e.Characters.get_materia_spells(master, 1), {1, 2, 3, 9})
end)

test("get_materia_summons gives the summon with the times of the level", function()
    local c = abilities().Characters
    local ifrit = {type = 5, sub_type = 11, summon = 50, times = {1, 1, 2, 3, 255}}
    same(c.get_materia_summons(ifrit, 0), {})
    same(c.get_materia_summons(ifrit, 1), {{id = 50, times = 1}})
    same(c.get_materia_summons(ifrit, 3), {{id = 50, times = 2}})
    same(c.get_materia_summons(ifrit, 5), {{id = 50, times = 255}})
end)

test("get_materia_summons of Master Summon gives the summons of the others, sorted, with its own times", function()
    local e = abilities()
    e.Game.Materia[1] = {type = 5, sub_type = 11, summon = 52, times = {1}}
    e.Game.Materia[2] = {type = 5, sub_type = 11, summon = 50, times = {1}}
    e.Game.Materia[3] = {type = 5, sub_type = 11, summon = 50, times = {1}} -- A duplicate.
    local master = {type = 5, sub_type = e.Characters.MASTER_SUMMON_SUB_TYPE, times = {1, 2, 255}}
    same(e.Characters.get_materia_summons(master, 3), {{id = 50, times = 255}, {id = 52, times = 255}})
end)

test("get_materia_summons is empty for other materia", function()
    same(abilities().Characters.get_materia_summons({type = 1}, 3), {})
end)

test("magic_before orders by the id when the game has no magic order", function()
    local c = abilities().Characters
    truthy(c.magic_before(1, 2))
    falsy(c.magic_before(2, 1))
    falsy(c.magic_before(3, 3))
end)

test("magic_before uses the group and position of the game, and the order of the config menu", function()
    local e = abilities()
    -- Group 0 is restore, 1 attack, 2 indirect.
    e.Game.MagicOrder = {
        [10] = {group = 0, position = 5}, [11] = {group = 1, position = 1}, [12] = {group = 2, position = 1},
    }
    -- The default order is restore, attack, indirect.
    truthy(e.Characters.magic_before(10, 11))
    truthy(e.Characters.magic_before(11, 12))
    falsy(e.Characters.magic_before(12, 10))
    -- The third option of the config menu is attack, indirect, restore.
    e.MenuSettings.config = {magic_order = 3}
    truthy(e.Characters.magic_before(11, 10))
    truthy(e.Characters.magic_before(12, 10))
    truthy(e.Characters.magic_before(11, 12))
end)

test("magic_before puts the spells that the game doesn't list after the listed ones", function()
    local e = abilities()
    e.Game.MagicOrder = {[10] = {group = 2, position = 1}}
    truthy(e.Characters.magic_before(10, 99))
    falsy(e.Characters.magic_before(99, 10))
end)

test("group_magic makes a group for each materia, sorted by the position in it", function()
    local e = abilities()
    e.Game.Materia[1] = magic_materia({10, 11, 12})
    e.Game.Materia[2] = magic_materia({20, 21})
    same(e.Characters.group_magic({21, 12, 20, 10}), {{10, 12}, {20, 21}})
end)

test("group_magic keeps a spell of no materia in a group of its own", function()
    local e = abilities()
    e.Game.Materia[1] = magic_materia({10, 11})
    local groups = e.Characters.group_magic({10, 77, 78})
    eq(#groups, 3)
end)

test("group_magic gives the family of the lowest materia when two give the same spell", function()
    local e = abilities()
    e.Game.Materia[5] = magic_materia({10})
    e.Game.Materia[3] = magic_materia({10, 11})
    local family, position = e.Characters.magic_family(10)
    eq(family, 3)
    eq(position, 1)
end)

test("get_materia_links is all zeros when the item has no slots data", function()
    local e = abilities()
    local links = e.Characters.get_materia_links({id = 1, materia = {}}, 1)
    same(links, {all = 0, mp_turbo = 0, hp_absorb = 0, mp_absorb = 0, quadra = 0, added_cut = 0, steal_as_well = 0})
end)

test("get_materia_links reads the support materia linked to the slot", function()
    local e = abilities()
    e.Game.Items[1] = {slots = {1, 0, 0, 0}}
    -- All, level 2 of 3 (param by level), and HP Absorb.
    e.Game.Materia[1] = {levels_ap = {0, 10, 20}, link = {id = e.Materia.LINK.ALL, param = {1, 3, 5}}}
    e.Game.Materia[2] = {levels_ap = {0}, link = {id = e.Materia.LINK.HP_ABSORB, param = {0}}}
    local equip = {id = 1, materia = {[1] = {id = 1, ap = 10}, [0] = {id = 2, ap = 0}}}
    -- Slot 1 is linked to slot 2 (index 1), which has All at level 2.
    local from_first = e.Characters.get_materia_links(equip, 1)
    eq(from_first.all, 3)
    eq(from_first.hp_absorb, 0)
    -- Slot 2 is linked to slot 1 (index 0), which has HP Absorb.
    local from_second = e.Characters.get_materia_links(equip, 2)
    eq(from_second.hp_absorb, 1)
    eq(from_second.all, 0)
    -- Slot 3 isn't linked to anything.
    eq(e.Characters.get_materia_links(equip, 3).all, 0)
end)

-- A party of one with some independent materia in the weapon.
local function with_materia(list)
    local e = abilities()
    e.Party = e.Party or {}
    e.Party.MAX = 3
    e.Party[1] = 0
    local weapon = {materia = {}}
    for slot, entry in ipairs(list) do
        e.Game.Materia[slot] = {
            type = e.Materia.TYPE.INDEPENDENT, levels_ap = {0, 100},
            ability = {id = entry.id, param = entry.param},
        }
        weapon.materia[slot - 1] = {id = slot, ap = entry.ap or 0}
    end
    e.Characters[0] = {weapon = weapon, armor = {materia = {}}}
    return e
end

test("a party without materia has the usual encounters and pre-emptive chance", function()
    local e = with_materia({})
    eq(e.Party.get_encounter_modifier(), 1)
    eq(e.Party.get_encounter_modifier(true), 1)
    eq(e.Party.get_preemptive_chance(), 16)
    eq(e.Party.get_special_battle_divisor(), 1)
end)

test("Enemy Lure and Enemy Away add and take sixteenths of the encounter rate", function()
    local lure = {id = 108, param = {8, 12}}
    local e = with_materia({lure})
    eq(e.Party.get_encounter_modifier(true), 24 / 16)
    -- In the fields the part over 16 counts double.
    eq(e.Party.get_encounter_modifier(), 3)
    e = with_materia({{id = 107, param = {8, 12}}})
    eq(e.Party.get_encounter_modifier(), 0.5)
    -- Never under 2 sixteenths nor over 32.
    e = with_materia({{id = 107, param = {12}}, {id = 107, param = {12}}})
    eq(e.Party.get_encounter_modifier(true), 2 / 16)
    e = with_materia({{id = 108, param = {12}}, {id = 108, param = {12}}})
    eq(e.Party.get_encounter_modifier(true), 2)
end)

test("Pre-Emptive materia raise the chance and, mastered, halve the special battles", function()
    local e = with_materia({{id = 103, param = {10, 40}}})
    eq(e.Party.get_preemptive_chance(true), 26)
    eq(e.Party.get_preemptive_chance(), 52)
    eq(e.Party.get_special_battle_divisor(), 1)
    e = with_materia({{id = 103, param = {10, 40}, ap = 100}, {id = 103, param = {10, 40}, ap = 100}})
    eq(e.Party.get_preemptive_chance(true), 85)
    eq(e.Party.get_special_battle_divisor(), 2)
end)

local function cure_party()
    local e = abilities()
    e.Game.Attacks = {[0] = {mp = 5, power = 5, dmg_formula = 2, dmg_modifier = 5, status = {}}}
    local function member(hp)
        return {level = 10, stats = {hp = {current = hp, base = 100}, mp = {current = 20, base = 50}, mag = {base = 20}}}
    end
    e.Characters[0], e.Characters[1], e.Characters[2] = member(100), member(10), member(50)
    return e
end

test("a cure from the menu on one character costs the MP once and heals only that one", function()
    local e = cure_party()
    local ok, healed = e.Characters.cast_menu_spell(0, 0, 1)
    truthy(ok)
    truthy(healed > 0)
    truthy(e.Characters[1].stats.hp.current > 10)
    eq(e.Characters[2].stats.hp.current, 50)
    eq(e.Characters[0].stats.mp.current, 15)
end)

test("a cure from the menu on a list of characters heals all of them and pays the MP once", function()
    local e = cure_party()
    local ok = e.Characters.cast_menu_spell(0, 0, {0, 1, 2})
    truthy(ok)
    -- The one with all the HP is not healed.
    eq(e.Characters[0].stats.hp.current, 100)
    truthy(e.Characters[1].stats.hp.current > 10)
    truthy(e.Characters[2].stats.hp.current > 50)
    eq(e.Characters[0].stats.mp.current, 15)
end)

test("a cure from the menu heals what it does in battle, and two thirds of it when split", function()
    local e = cure_party()
    local function healed(targets)
        e.Characters[1].stats.hp = {current = 1, base = 9999}
        e.Characters[2].stats.hp = {current = 1, base = 9999}
        e.Characters[0].stats.mp.current = 20
        local _, total = e.Characters.cast_menu_spell(0, 0, targets)
        return total
    end
    -- (20 + 10) * 6 + 5 * 22 = 290, with a variance between 15/16 and 1.
    local one = healed(1)
    truthy(one >= 271 and one <= 290, "healed " .. one)
    local both = healed({1, 2})
    truthy(both >= 2 * 181 and both <= 2 * 193, "healed " .. both)
end)

test("a cure from the menu on a party that doesn't need it costs nothing", function()
    local e = cure_party()
    e.Characters[1].stats.hp.current, e.Characters[2].stats.hp.current = 100, 100
    eq(e.Characters.cast_menu_spell(0, 0, {0, 1, 2}), false)
    eq(e.Characters[0].stats.mp.current, 20)
end)
