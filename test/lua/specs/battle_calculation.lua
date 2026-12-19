-- Characterization test of the damage and hit calculation of the battle (BattleUi.calculate_attack and roll_hit in
-- scripts/battle/battle_ui.lua). It builds thousands of made up fights, runs the real code with a fixed random seed
-- for each and compares the results with golden/battle_calculation.txt, which was written by the code as it was before
-- the formulas were moved to battle_formulas.lua. If a change in the formulas is intended, check the differences and
-- write the file again:
--
--   VGEARS_UPDATE_GOLDEN=1 luajit test/lua/run.lua . test/lua/specs/battle_calculation.lua

local SCENARIOS = 4000
local GOLDEN = ROOT .. "/test/lua/golden/battle_calculation.txt"

-- A random generator of our own, so the scenarios don't depend on math.random (which the code under test uses).
local function generator(seed)
    local state = seed
    return function(n)
        state = (state * 1103515245 + 12345) % 2147483648
        return math.floor(state / 65536) % n
    end
end

local function chance(rnd, percent) return rnd(100) < percent end

-- The script is loaded once: loading it for each scenario would take minutes. A scenario sets the state it needs.
local shared_env, shared_ui
local function new_ui()
    if shared_env ~= nil then return shared_env, shared_ui end
    local env = sandbox({"core/config.lua", "core/data.lua", "core/character_effects.lua", "battle/battle.lua",
        "battle/battle_formulas.lua"})
    -- Time Damage reads the time played. No time and no escapes, as the golden results expect.
    env.timer = {get_play_time = function() return 0 end}
    local chunk = assert(loadfile(SCRIPTS .. "/battle/battle_ui.lua"))
    setfenv(chunk, env)
    chunk()
    shared_env, shared_ui = env, env.UiContainer.BattleUi
    return shared_env, shared_ui
end

local function make_status(rnd, env)
    local status = {}
    for _, name in ipairs({"DEATH", "SLEEP", "CONFUSION", "STOP", "PETRIFY", "MANIPULATE", "PARALYSIS", "DARKNESS",
      "FURY", "SADNESS", "BERSERK", "FROG", "SMALL", "BARRIER", "M_BARRIER", "REFLECT", "PEERLESS"}) do
        if chance(rnd, 12) then status[env.BattleStatus[name]] = true end
    end
    return status
end

--- Builds a scenario: a ui with one party member and one enemy, and an attack.
local function make_scenario(rnd)
    local env, ui = new_ui()
    local party_side = rnd(2) == 0
    local function combatant_data(is_party)
        return {
            level = 1 + rnd(99), str = rnd(255), def = rnd(300), mag = rnd(255), mdef = rnd(300), dex = rnd(255),
            eva = rnd(60), meva = rnd(60), lck = rnd(255), hp_max = 100 + rnd(9000), mp_max = 10 + rnd(900),
        }
    end
    local p, e = combatant_data(true), combatant_data(false)
    p.hp, p.mp = 1 + rnd(p.hp_max), rnd(p.mp_max + 1)
    e.hp, e.mp = 1 + rnd(e.hp_max), rnd(e.mp_max + 1)
    env.Characters[1] = {
        level = p.level, back_row = chance(rnd, 40), kills = rnd(30),
        weapon = {attack = rnd(50), materia = {[0] = {id = 1}, [3] = {id = 2}}}, armor = {materia = {[1] = {id = 3}}},
        stats = {
            str = {total = p.str}, vit = {total = 0}, mag = {total = p.mag}, spr = {total = 0}, dex = {total = p.dex},
            lck = {total = p.lck}, def = p.def, mdef = p.mdef, eva = p.eva, meva = p.meva,
            hp = {current = p.hp, base = p.hp_max}, mp = {current = p.mp, base = p.mp_max},
        },
    }
    -- Characters.recalculate_stats: the attack is the strength plus the attack of the weapon.
    env.Characters[1].stats.atk = p.str + env.Characters[1].weapon.attack
    local weak = {[0] = 1, 2, 0.5, 0, -1, 10, -10}
    local enemy_factor = weak[rnd(7)]
    ui.party = {{
        character = 1, status = make_status(rnd, env), defending = chance(rnd, 25),
        independent = chance(rnd, 20) and {long_range = true} or nil,
        effects = {elements = {defense = {[0] = env.Characters.ELEMENT_MODE.HALF}}},
    }}
    ui.enemies = {{
        level = e.level, status = make_status(rnd, env),
        stats = {
            str = e.str, def = e.def, mag = e.mag, spr = e.mdef, hp = e.hp, hp_max = e.hp_max, mp = e.mp,
            mp_max = e.mp_max, dex = e.dex, eva = e.eva, meva = e.meva, lck = e.lck,
        },
    }}
    env.battle_manager = {get_enemy = function()
        return {
            is_front = function() return true end, get_element_count = function() return 1 end,
            get_element = function() return 0 end, get_element_factor = function() return enemy_factor end,
        }
    end}
    if chance(rnd, 30) then ui.party[1].stat_mods = {str = rnd(100) - 50, eva = rnd(60) - 30} end
    if chance(rnd, 30) then ui.enemies[1].stat_mods = {def = rnd(100) - 50, mdef = rnd(60) - 30} end
    local formulas = {0, 1, 1, 1, 2, 2, 2, 3, 6, 7, 8, 10, 11}
    local modifiers = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13}
    local attack = {
        item = chance(rnd, 20),
        elements = chance(rnd, 50) and {0} or {},
        effects = chance(rnd, 10) and {{id = env.BattleStatus.DEATH, mode = "cure"}} or {},
        target = {
            short_range = rnd(2), random = rnd(2), default_multiple = rnd(2), toggle_multiple = rnd(2),
        },
        damage = {
            formula = formulas[1 + rnd(#formulas)], modifier = modifiers[1 + rnd(#modifiers)],
            power = rnd(4) == 0 and 0 or 1 + rnd(120), accuracy = chance(rnd, 20) and 0 or rnd(256) / 255,
            critical = rnd(30), always_critical = rnd(10) == 0 and 1 or 0, restore = rnd(2), damage_mp = rnd(2),
            attack_bonus = rnd(3) == 0 and rnd(40) or nil, power_bonus = rnd(3) == 0 and rnd(100) or nil,
            no_damage = chance(rnd, 10) or nil, mp_damage = chance(rnd, 15) or nil,
            fixed_damage = chance(rnd, 3) and 1 + rnd(500) or nil,
        },
    }
    local from_party = rnd(2) == 0
    local sides = env.Battle.TargetGroup
    local attacker_side, target_side
    if from_party then attacker_side, target_side = sides.PARTY, sides.ENEMIES
    else attacker_side, target_side = sides.ENEMIES, sides.PARTY end
    if party_side and rnd(4) == 0 then target_side = attacker_side end
    return ui, attack, attacker_side, target_side, 1 + rnd(3)
end

local function describe(result)
    return string.format("hit=%s amount=%d mp=%s extra_mp=%d critical=%s", tostring(result.hit), result.amount,
        tostring(result.mp), result.extra_mp, tostring(result.critical == true))
end

local cached_lines
local function run_all()
    if cached_lines ~= nil then return cached_lines end
    local lines = {}
    for n = 1, SCENARIOS do
        local rnd = generator(n * 7919)
        local ui, attack, attacker_side, target_side, count = make_scenario(rnd)
        math.randomseed(n)
        local result = ui:calculate_attack(attack, attacker_side, 1, target_side, 1, count)
        lines[#lines + 1] = n .. " " .. describe(result)
    end
    cached_lines = lines
    return lines
end

test("calculate_attack gives the same results as before the formulas were moved", function()
    local lines = run_all()
    if os.getenv("VGEARS_UPDATE_GOLDEN") == "1" then
        local f = assert(io.open(GOLDEN, "w"))
        f:write(table.concat(lines, "\n"), "\n")
        f:close()
        return
    end
    local f = assert(io.open(GOLDEN, "r"), "the golden file doesn't exist, write it with VGEARS_UPDATE_GOLDEN=1")
    local expected = {}
    for line in f:lines() do expected[#expected + 1] = line end
    f:close()
    eq(#lines, #expected, "number of scenarios")
    local differences = {}
    for i = 1, #lines do
        if lines[i] ~= expected[i] and #differences < 5 then
            differences[#differences + 1] = "expected '" .. expected[i] .. "', got '" .. lines[i] .. "'"
        end
    end
    same(differences, {}, "scenarios that changed")
end)

test("the scenarios cover hits, misses, criticals, heals and damage", function()
    local lines = run_all()
    local seen = {hit = false, miss = false, critical = false, heal = false, damage = false, mp = false}
    for _, line in ipairs(lines) do
        if line:find("hit=true") then seen.hit = true else seen.miss = true end
        if line:find("critical=true") then seen.critical = true end
        if line:find("mp=true") then seen.mp = true end
        local amount = tonumber(line:match("amount=(-?%d+)"))
        if amount > 0 then seen.damage = true elseif amount < 0 then seen.heal = true end
    end
    same(seen, {hit = true, miss = true, critical = true, heal = true, damage = true, mp = true})
end)
