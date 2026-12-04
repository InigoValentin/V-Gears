-- Formulas of the battle (scripts/battle/battle_formulas.lua). The expected values are worked out by hand from the
-- formulas of ff7.exe, see the comments of the module.

local function formulas() return sandbox({"battle/battle_formulas.lua"}).BattleFormulas end

--- A random function that gives the values it is told. random() gives `fraction` and random(1, 100) gives `roll`.
local function fixed(fraction, roll)
    return function(low, high)
        if low ~= nil then return roll end
        return fraction
    end
end

local function stats(extra)
    local s = {level = 10, str = 50, def = 20, mag = 30, mdef = 20, hp = 500, hp_max = 1000, mp = 40, mp_max = 100}
    for k, v in pairs(extra or {}) do s[k] = v end
    return s
end

-- Facts for roll_hit: attacker and target with nothing special.
local function hit_facts(extra)
    local f = {
        formula = 1, accuracy = 100, power = 16, element = 1,
        attacker = {level = 20, dex = 40, luck = 0, evade = 0, fury = false, darkness = false, is_enemy = false},
        target = {level = 20, meva = 0, luck = 0, evade = 0, reflect = false, auto_physical = false,
            auto_magical = false, is_party = false},
    }
    for k, v in pairs(extra or {}) do f[k] = v end
    return f
end

test("hit_kind tells which formulas roll to hit", function()
    local f = formulas()
    eq(f.hit_kind(1), "physical")
    eq(f.hit_kind(6), "physical")
    eq(f.hit_kind(10), "physical")
    eq(f.hit_kind(2), "magical")
    eq(f.hit_kind(7), "magical")
    for _, formula in ipairs({0, 3, 4, 5, 8, 9, 11, 12, 15}) do eq(f.hit_kind(formula), nil, "formula " .. formula) end
end)

test("physical_damage: base damage and defense", function()
    local f = formulas()
    -- Level 0: the base is the attack.
    eq(f.physical_damage(32, 0, 0, 16), 32)
    -- Level 32, attack 32: 32 + (64 / 32) * (1024 / 32) = 96.
    eq(f.physical_damage(32, 32, 0, 16), 96)
    -- 256 of defense halves it, and the power scales it (16 is x1).
    eq(f.physical_damage(32, 32, 256, 16), 48)
    eq(f.physical_damage(32, 32, 0, 32), 192)
    -- The defense counts up to 511.
    near(f.physical_damage(32, 0, 9999, 16), 32 / 512, 1e-9)
    eq(f.physical_damage(32, 0, 9999, 16), f.physical_damage(32, 0, 511, 16))
end)

test("magical_damage: (magic + level) * 6 reduced by the magic defense", function()
    local f = formulas()
    eq(f.magical_damage(10, 2, 0, 16), 72)
    eq(f.magical_damage(10, 2, 256, 16), 36)
    eq(f.magical_damage(10, 2, 0, 8), 36)
    eq(f.magical_damage(10, 2, 9999, 16), f.magical_damage(10, 2, 511, 16))
end)

test("critical_chance: (luck + attacker level - target level) / 4 plus the weapon", function()
    local f = formulas()
    eq(f.critical_chance(40, 30, 10, 0), 15)
    eq(f.critical_chance(40, 30, 10, 5), 20)
    eq(f.critical_chance(40, 30, 10, nil), 15)
    -- A negative chance counts as zero.
    eq(f.critical_chance(0, 1, 99, 3), 3)
end)

test("roll_hit: formulas that don't roll always hit, without using the random numbers", function()
    local f = formulas()
    local function no_random() error("random was used") end
    for _, formula in ipairs({0, 3, 8, 11}) do
        truthy(f.roll_hit(hit_facts({formula = formula, accuracy = 0}), no_random), "formula " .. formula)
    end
end)

test("roll_hit physical: the chance is accuracy + dexterity / 4 + evades", function()
    local f = formulas()
    -- 100 + 40 / 4 = 110: any roll below 110 hits, a roll of 100 at most is possible.
    truthy(f.roll_hit(hit_facts(), fixed(0.99, 100)))
    -- With 30 of accuracy the chance is 40: a roll of 40 misses, 39 hits.
    local low = hit_facts({accuracy = 30})
    falsy(f.roll_hit(low, fixed(0.99, 40)))
    truthy(f.roll_hit(low, fixed(0.99, 39)))
    -- The evade of the target lowers it, the one of the attacker adds to it.
    local evading = hit_facts({accuracy = 30})
    evading.target.evade = 10
    falsy(f.roll_hit(evading, fixed(0.99, 30)))
    truthy(f.roll_hit(evading, fixed(0.99, 29)))
    evading.attacker.evade = 10
    truthy(f.roll_hit(evading, fixed(0.99, 39)))
end)

test("roll_hit physical: darkness halves the accuracy of the attack and fury takes 30% of the chance", function()
    local f = formulas()
    -- Accuracy 100 halves to 50, plus 10 of dexterity: 60.
    local dark = hit_facts()
    dark.attacker.darkness = true
    falsy(f.roll_hit(dark, fixed(0.99, 60)))
    truthy(f.roll_hit(dark, fixed(0.99, 59)))
    -- Fury: 110 - 33 = 77.
    local fury = hit_facts()
    fury.attacker.fury = true
    falsy(f.roll_hit(fury, fixed(0.99, 77)))
    truthy(f.roll_hit(fury, fixed(0.99, 76)))
end)

test("roll_hit physical: a chance of 0 or less becomes 1", function()
    local f = formulas()
    local facts = hit_facts({accuracy = 0})
    facts.attacker.dex = 0
    facts.target.evade = 50
    falsy(f.roll_hit(facts, fixed(0.99, 1)))
end)

test("roll_hit physical: luck gives always hits to the attacker and evades to party members hit by enemies", function()
    local f = formulas()
    -- Luck 40 is a 10% chance: a roll of 0 is lucky, and always hits even with no accuracy.
    local lucky = hit_facts({accuracy = 0})
    lucky.attacker.dex = 0
    lucky.attacker.luck = 40
    truthy(f.roll_hit(lucky, fixed(0, 100)))
    falsy(f.roll_hit(lucky, fixed(0.5, 1)), "no lucky roll and the chance is 1")
    -- An enemy attacking a lucky party member: a lucky roll of the target always evades.
    local evaded = hit_facts()
    evaded.attacker.is_enemy = true
    evaded.target.is_party = true
    evaded.target.luck = 40
    falsy(f.roll_hit(evaded, fixed(0, 1)))
    -- But not when it's a party member attacking a party member.
    evaded.attacker.is_enemy = false
    truthy(f.roll_hit(evaded, fixed(0, 1)))
end)

test("roll_hit physical: some statuses and element reactions of the target always hit", function()
    local f = formulas()
    local asleep = hit_facts({accuracy = 0})
    asleep.target.auto_physical = true
    asleep.target.evade = 90
    truthy(f.roll_hit(asleep, fixed(0.99, 100)))
    -- A target that absorbs (-1), nullifies (0) or dies by the element (10) is hit.
    for _, element in ipairs({-1, 0, 10, 12}) do
        local facts = hit_facts({accuracy = 0, element = element})
        facts.target.evade = 90
        truthy(f.roll_hit(facts, fixed(0.99, 100)), "element " .. element)
    end
end)

test("roll_hit: attacks without power double the accuracy against a weakness and halve it against a resistance", function()
    local f = formulas()
    -- Accuracy 30 + 10 = 40.
    local normal = hit_facts({accuracy = 30, power = 0})
    falsy(f.roll_hit(normal, fixed(0.99, 40)))
    -- Weakness: 60 + 10 = 70.
    local weak = hit_facts({accuracy = 30, power = 0, element = 2})
    truthy(f.roll_hit(weak, fixed(0.99, 69)))
    falsy(f.roll_hit(weak, fixed(0.99, 70)))
    -- Resistance: 15 + 10 = 25.
    local resist = hit_facts({accuracy = 30, power = 0, element = 0.5})
    truthy(f.roll_hit(resist, fixed(0.99, 24)))
    falsy(f.roll_hit(resist, fixed(0.99, 25)))
    -- With power, the element doesn't change the accuracy.
    local with_power = hit_facts({accuracy = 30, power = 10, element = 2})
    falsy(f.roll_hit(with_power, fixed(0.99, 40)))
end)

test("roll_hit magical: the chance is accuracy + attacker level - half of the target level", function()
    local f = formulas()
    -- 50 + 20 - 10 = 60.
    local facts = hit_facts({formula = 2, accuracy = 50})
    truthy(f.roll_hit(facts, fixed(0.99, 59)))
    falsy(f.roll_hit(facts, fixed(0.99, 60)))
end)

test("roll_hit magical: the magic evasion of the target is rolled first", function()
    local f = formulas()
    local facts = hit_facts({formula = 2, accuracy = 250})
    facts.target.meva = 30
    -- A roll of 29 is below the evasion: miss, whatever the accuracy.
    falsy(f.roll_hit(facts, fixed(0.29, 1)))
    truthy(f.roll_hit(facts, fixed(0.30, 1)))
end)

test("roll_hit magical: 255 of accuracy, reflect, statuses and elements always hit", function()
    local f = formulas()
    local function always(facts) truthy(f.roll_hit(facts, fixed(0, 100))) end
    local sure = hit_facts({formula = 2, accuracy = 255})
    sure.target.meva = 100
    always(sure)
    local reflecting = hit_facts({formula = 2, accuracy = 1})
    reflecting.target.meva = 100
    reflecting.target.reflect = true
    always(reflecting)
    local stopped = hit_facts({formula = 2, accuracy = 1})
    stopped.target.meva = 100
    stopped.target.auto_magical = true
    always(stopped)
    local absorbing = hit_facts({formula = 2, accuracy = 1, element = -1})
    absorbing.target.meva = 100
    always(absorbing)
end)

test("roll_hit magical: fury takes 30% of the accuracy", function()
    local f = formulas()
    -- 100 - 30 = 70, + 20 - 10 = 80.
    local facts = hit_facts({formula = 2, accuracy = 100})
    facts.attacker.fury = true
    truthy(f.roll_hit(facts, fixed(0.99, 79)))
    falsy(f.roll_hit(facts, fixed(0.99, 80)))
end)

test("base_amount: items", function()
    local f = formulas()
    -- Potion-like (2, 6): restores power * 20.
    local amount, mp = f.base_amount({is_item = true, formula = 2, modifier = 6, power = 10, a = stats(), t = stats(),
        mp = false, restores = false})
    eq(amount, -200)
    eq(mp, false)
    -- Ether-like (2, 4) restoring MP: a fraction of the maximum MP.
    amount, mp = f.base_amount({is_item = true, formula = 2, modifier = 4, power = 8, a = stats(), t = stats(),
        mp = false, restores = true})
    eq(amount, -(100 * 8 / 32))
    eq(mp, true)
    -- The same restoring HP.
    amount, mp = f.base_amount({is_item = true, formula = 2, modifier = 4, power = 8, a = stats(), t = stats(),
        mp = false, restores = false})
    eq(amount, -(1000 * 8 / 32))
    eq(mp, false)
    -- Elixir (0, 8): all HP and MP.
    local extra
    amount, mp, extra = f.base_amount({is_item = true, formula = 0, modifier = 8, power = 0, a = stats(),
        t = stats(), mp = false})
    eq(amount, -500)
    eq(extra, -60)
    -- Items of formula 3 modifier 7 use the defense.
    amount = f.base_amount({is_item = true, formula = 3, modifier = 7, power = 32, a = stats(), t = stats({def = 256}),
        mp = false})
    eq(amount, 32 * 256 / 32)
    -- A fraction of the current HP (2, 3).
    amount = f.base_amount({is_item = true, formula = 2, modifier = 3, power = 16, a = stats(), t = stats(), mp = false})
    eq(amount, 250)
    -- Other items do nothing.
    eq(f.base_amount({is_item = true, formula = 5, modifier = 1, power = 10, a = stats(), t = stats(), mp = false}), 0)
end)

test("base_amount: physical attacks", function()
    local f = formulas()
    local p = {formula = 1, modifier = 1, power = 16, a = stats({str = 32, level = 0}), t = stats({def = 0}), mp = false}
    eq(f.base_amount(p), 32)
    p.attack_bonus = 8
    eq(f.base_amount(p), 40)
    p.attack_bonus = nil
    p.attacker_berserk = true
    eq(f.base_amount(p), 48)
    p.attacker_berserk = false
    p.attacker_frog = true
    eq(f.base_amount(p), 8)
    -- Small does almost nothing, and wins over frog.
    p.attacker_small = true
    eq(f.base_amount(p), 1)
    p.attacker_berserk = true
    eq(f.base_amount(p), 1.5, "berserk still applies to the 1 of small")
end)

test("base_amount: magical attacks", function()
    local f = formulas()
    local base = {formula = 2, modifier = 2, power = 16, a = stats({mag = 10, level = 2}), t = stats({mdef = 0}), mp = false}
    eq(f.base_amount(base), 72)
    -- Cure: (mag + level) * 6 + power * 22, healing.
    local cure = {formula = 2, modifier = 5, power = 10, a = stats({mag = 10, level = 2}), t = stats(), mp = false}
    eq(f.base_amount(cure), -(72 + 220))
    -- Life brings back a fraction of the maximum HP, 8/32 if the power is unknown.
    local life = {formula = 2, modifier = 1, power = 16, a = stats(), t = stats(), mp = false, revives = true}
    eq(f.base_amount(life), -500)
    life.power = 0
    eq(f.base_amount(life), -250)
    -- A fraction of the HP, or the MP if the attack damages MP.
    local fraction = {formula = 2, modifier = 3, power = 16, a = stats(), t = stats(), mp = false}
    eq(f.base_amount(fraction), 250)
    fraction.mp_damage = true
    local amount, mp = f.base_amount(fraction)
    eq(amount, 20)
    eq(mp, true)
    -- A fraction of the maximum, and the same restoring.
    local maximum = {formula = 2, modifier = 4, power = 16, a = stats(), t = stats(), mp = false}
    eq(f.base_amount(maximum), 500)
    maximum.restores = true
    eq(f.base_amount(maximum), -500)
    -- Fixed by the power (x20) and by the defense (7).
    local fixed_power = {formula = 2, modifier = 6, power = 5, a = stats(), t = stats(), mp = false}
    eq(f.base_amount(fixed_power), 100)
    local defense = {formula = 2, modifier = 7, power = 32, a = stats(), t = stats({def = 256}), mp = false}
    eq(f.base_amount(defense), 256)
end)

test("base_amount: special attacks of formula 6", function()
    local f = formulas()
    local function special(modifier, extra)
        local p = {formula = 6, modifier = modifier, power = 0, mp = false,
            a = stats({hp = 300, hp_max = 900}), t = stats({hp = 80})}
        for k, v in pairs(extra or {}) do p[k] = v end
        return f.base_amount(p)
    end
    eq(special(0), -300, "White Wind: the HP of the caster")
    eq(special(1), 600, "the HP the caster is missing")
    eq(special(10), 79, "Heartless Angel leaves 1 HP")
    eq(special(12, {kills = 4}), 40, "Everyone's Grudge: 10 per kill")
    eq(special(13, {materia_count = 3}), 3333, "Aire Tam Storm: 1111 per materia")
    eq(special(9, {escapes = 37}), 37, "Chocobuckle: 1 per escape")
    eq(special(9), 0, "no escapes, no damage")
    eq(special(11, {play_time = 12 * 3600 + 34 * 60 + 59}), 1234, "Time Damage: hours and minutes")
    eq(special(11, {play_time = 5 * 60}), 5, "under an hour")
    eq(special(11, {play_time = 3600}), 100)
end)

test("base_amount: attacks of other formulas do nothing", function()
    eq(formulas().base_amount({formula = 5, modifier = 1, power = 50, a = stats(), t = stats(), mp = false}), 0)
end)

test("is_spread: several targets reduce the physical, Cure and magical attacks, except the random ones", function()
    local f = formulas()
    local plain = {random = 0, default_multiple = 0, toggle_multiple = 0}
    truthy(f.is_spread(1, 1, 2, plain))
    falsy(f.is_spread(1, 1, 1, plain), "a single target")
    falsy(f.is_spread(1, 1, nil, plain), "no count is a single target")
    truthy(f.is_spread(2, 2, 3, plain))
    truthy(f.is_spread(2, 5, 3, plain), "Cure")
    falsy(f.is_spread(2, 3, 3, plain), "fractions of HP don't spread")
    falsy(f.is_spread(3, 1, 3, plain), "other formulas")
    falsy(f.is_spread(1, 1, 3, {random = 1}), "random targets")
    -- Magic that can only be aimed at all doesn't lose power (but Cure does).
    local only_all = {random = 0, default_multiple = 1, toggle_multiple = 0}
    falsy(f.is_spread(2, 2, 3, only_all))
    truthy(f.is_spread(2, 5, 3, only_all))
    truthy(f.is_spread(2, 2, 3, {random = 0, default_multiple = 1, toggle_multiple = 1}))
end)

test("has_variance: which attacks vary", function()
    local f = formulas()
    truthy(f.has_variance(1, 1, false))
    truthy(f.has_variance(2, 2, false))
    truthy(f.has_variance(2, 5, false))
    falsy(f.has_variance(2, 3, false))
    falsy(f.has_variance(6, 1, false))
    falsy(f.has_variance(2, 2, true), "items, except formula 3")
    truthy(f.has_variance(3, 7, true))
end)

--- Parameters of finish_amount with nothing special.
local function finish_params(extra)
    local p = {
        formula = 1, modifier = 1, is_item = false, target_count = 1, target = {}, weapon_critical = 0,
        always_critical = 0, luck = 0, a_level = 10, t_level = 10, element = 1, t_hp_max = 1000,
    }
    for k, v in pairs(extra or {}) do p[k] = v end
    return p
end

test("finish_amount: variance goes from 15/16 to 31/32 of the damage", function()
    local f = formulas()
    eq((f.finish_amount(1600, finish_params({formula = 3, modifier = 4}), fixed(0))), 1600, "no variance")
    eq((f.finish_amount(1600, finish_params({formula = 2, modifier = 2}), fixed(0))), 1500)
    eq((f.finish_amount(1600, finish_params({formula = 2, modifier = 2}), fixed(0.9999))), 1599)
end)

test("finish_amount: criticals double the physical damage", function()
    local f = formulas()
    local amount, critical = f.finish_amount(160, finish_params({always_critical = 1}), fixed(0))
    eq(critical, true)
    eq(amount, 300, "the variance of 15/16 and x2")
    -- Chance of (40 + 30 - 10) / 4 = 15 plus 5 of the weapon = 20.
    local params = finish_params({luck = 40, a_level = 30, t_level = 10, weapon_critical = 5})
    amount, critical = f.finish_amount(160, params, fixed(0.19))
    eq(critical, true)
    amount, critical = f.finish_amount(160, params, fixed(0.20))
    eq(critical, false)
    -- A limit that never is critical.
    params.no_critical = true
    _, critical = f.finish_amount(160, params, fixed(0))
    eq(critical, false)
    -- Magical attacks have no criticals, even if told so.
    _, critical = f.finish_amount(160, finish_params({formula = 2, modifier = 2, always_critical = 1}), fixed(0))
    eq(critical, false)
end)

test("finish_amount: defending and the back row halve the physical damage", function()
    local f = formulas()
    local plain = f.finish_amount(160, finish_params(), fixed(0))
    eq(plain, 150)
    eq((f.finish_amount(160, finish_params({target_defending = true}), fixed(0))), 75)
    eq((f.finish_amount(160, finish_params({short_range_penalty = true}), fixed(0))), 75)
    eq((f.finish_amount(160, finish_params({target_defending = true, short_range_penalty = true}), fixed(0))), 37)
end)

test("finish_amount: spread, MP Turbo and barriers", function()
    local f = formulas()
    local noise = fixed(1 - 1 / 1000000)
    -- Without variance (formula 3), numbers are exact.
    local function amount(extra, base) return (f.finish_amount(base or 900, finish_params(extra), noise)) end
    eq(amount({formula = 3, modifier = 4}), 900)
    eq(amount({formula = 3, modifier = 4, power_bonus = 50}), 1350)
    eq(amount({formula = 1, modifier = 4, target_count = 3, always_critical = 0, luck = 0, a_level = 0, t_level = 99,
        is_item = true}), 600, "spread")
    -- A physical barrier halves physical damage and a magic barrier the magical one.
    eq(amount({formula = 1, modifier = 4, is_item = true, target_barrier = true}), 450)
    eq(amount({formula = 1, modifier = 4, is_item = true, target_m_barrier = true}), 900)
    eq(amount({formula = 2, modifier = 4, target_m_barrier = true}), 450)
    eq(amount({formula = 2, modifier = 4, target_barrier = true}), 900)
    -- Sadness takes 30%, Peerless takes all.
    eq(amount({formula = 2, modifier = 4, target_sadness = true}), 630)
    eq(amount({formula = 2, modifier = 4, target_peerless = true}), 0)
end)

test("finish_amount: the element of the target", function()
    local f = formulas()
    local function amount(element, base) return (f.finish_amount(base, finish_params({formula = 2, modifier = 4, element = element}), fixed(0))) end
    eq(amount(2, 800), 1600)
    eq(amount(0.5, 800), 400)
    eq(amount(0, 800), 0)
    eq(amount(-1, 800), -800, "absorbed: it heals")
    eq(amount(10, 800), 1000, "dies by the element: all the HP")
    eq(amount(-10, 800), -1000, "all the HP is restored")
    -- Healing is not changed by a weakness, only absorbed ones turn around.
    eq(amount(2, -300), -300)
end)

test("finish_amount: limits of the result", function()
    local f = formulas()
    local function amount(base) return (f.finish_amount(base, finish_params({formula = 3, modifier = 4}), fixed(0))) end
    eq(amount(123456), 9999)
    eq(amount(0.2), 1, "damage is at least 1")
    eq(amount(0), 0)
    eq(amount(-123456), -123456, "healing has no limit here, the heal is capped by the HP of the target")
    eq(amount(-0.2), -1)
    eq(amount(10.9), 10, "damage is rounded down")
    eq(amount(-10.9), -10, "healing is rounded towards zero")
end)
