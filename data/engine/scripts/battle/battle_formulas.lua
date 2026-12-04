--- Formulas of the battle: hit chance, damage and healing.
--
-- They are the ones of ff7.exe (see the comments of each one), and are pure: they take plain numbers and flags, and a
-- function that gives random numbers, so they can be tested without the battle (test/lua/specs/battle_formulas.lua).
-- The battle UI (battle_ui.lua) gathers the stats and the statuses of the combatants and calls these.
--
-- Where a function takes `random`, it is called like math.random: random() gives a number in [0, 1) and random(1, 100)
-- an integer. It is math.random by default.
BattleFormulas = {}

--- Accuracy that always hits.
BattleFormulas.ALWAYS_HITS = 255

--- Highest defense that counts: the formulas use (512 - defense).
BattleFormulas.MAX_DEFENSE = 511

--- Most damage or healing of an attack.
BattleFormulas.MAX_AMOUNT = 9999

--- Checks if a formula rolls to hit, and which kind of roll it is.
--
-- @param formula Formula of the attack (the high nibble of the damage byte).
-- @return "physical" for formulas 1, 6 and 10, "magical" for 2 and 7, nil for the rest (they always hit).
BattleFormulas.hit_kind = function(formula)
    if formula == 1 or formula == 6 or formula == 10 then return "physical" end
    if formula == 2 or formula == 7 then return "magical" end
    return nil
end

--- Rolls if an attack hits, with the formulas of ff7.exe (0x5ddb20 physical, 0x5dddce magical).
--
-- Physical: the chance is the accuracy of the attack + dexterity / 4 of the attacker + the evade of the attacker
-- - the evade of the target, minus 30% if the attacker has Fury, and it is rolled from 1 to 100 (it hits if the roll is
-- lower). Darkness halves the accuracy of the attack. Luck lets attackers always hit (luck / 4 percent) and, for the
-- attacks of enemies, lets party members always evade. Some statuses of the target make it be always hit.
-- Magical: the chance is the accuracy (minus 30% with Fury) + level of the attacker - level of the target / 2, after a
-- roll against the magic evasion of the target (a percent). Reflect, and the statuses, make the target be hit. 255 or
-- more of accuracy always hits.
-- Elements: a target that nullifies or absorbs the attack, or dies by its element, is hit like the ones with those
-- statuses. For attacks without power (the ones that only add statuses), a weakness doubles the accuracy and a
-- resistance halves it.
--
-- @param f A table:
--  * formula, accuracy (byte, 0-255), power, element (factor of the target against the attack, 1 if nil).
--  * attacker: level, dex, luck, evade, fury (bool), darkness (bool), is_enemy (bool).
--  * target: level, meva (magic evasion, percent), luck, evade, reflect (bool), auto_physical, auto_magical (bool: it
--    has a status that makes it be always hit), is_party (bool).
-- @param random Random function, math.random by default.
-- @return True if the attack hits.
BattleFormulas.roll_hit = function(f, random)
    random = random or math.random
    local kind = BattleFormulas.hit_kind(f.formula)
    if kind == nil then return true end
    local physical, magical = kind == "physical", kind == "magical"
    local a, t = f.attacker, f.target
    local accuracy = f.accuracy
    local element = f.element or 1
    local element_hit = element >= 10 or element == 0 or (element < 0 and element > -10)
    if physical and a.darkness then accuracy = math.floor(accuracy / 2) end
    if f.power == 0 then
        if element == 2 then accuracy = accuracy * 2
        elseif element == 0.5 then accuracy = math.floor(accuracy / 2)
        end
    end
    if magical then
        if accuracy >= BattleFormulas.ALWAYS_HITS or element_hit then return true end
        if t.reflect or t.auto_magical then return true end
        if a.fury then accuracy = accuracy - math.floor(accuracy * 3 / 10) end
        if math.floor(random() * 100) < t.meva then return false end
        return random(1, 100) < accuracy + a.level - math.floor(t.level / 2)
    end
    local chance
    if element_hit or t.auto_physical then chance = BattleFormulas.ALWAYS_HITS
    else
        chance = accuracy + math.floor(a.dex / 4) + a.evade - t.evade
        if chance < BattleFormulas.ALWAYS_HITS and a.fury then chance = chance - math.floor(chance * 3 / 10) end
        if chance <= 0 then chance = 1 end
    end
    local roll = math.floor(random() * 100)
    if roll < math.floor(a.luck / 4) then chance = BattleFormulas.ALWAYS_HITS
    elseif a.is_enemy and t.is_party and roll < math.floor(t.luck / 4) then chance = 0
    end
    return random(1, 100) < chance
end

--- Damage of a physical attack before the modifiers: base = str + (level + str) / 32 * (level * str) / 32, reduced
-- by the defense of the target.
--
-- @param str Attack of the attacker.
-- @param level Level of the attacker.
-- @param defense Defense of the target.
-- @param power Power of the attack.
BattleFormulas.physical_damage = function(str, level, defense, power)
    local base = str + ((level + str) / 32) * ((level * str) / 32)
    return base * (512 - math.min(defense, BattleFormulas.MAX_DEFENSE)) * power / (16 * 512)
end

--- Damage of a magical attack before the modifiers: (magic + level) * 6, reduced by the magic defense of the target.
BattleFormulas.magical_damage = function(mag, level, mdef, power)
    return (mag + level) * 6 * (512 - math.min(mdef, BattleFormulas.MAX_DEFENSE)) * power / (16 * 512)
end

--- Gets the amount of an attack (positive damages, negative heals) before the modifiers of the attack and the target.
--
-- @param p A table:
--  * formula, modifier, power, is_item (bool), restores (bool: the attack restores instead of damaging), mp (bool: the
--    amount is for MP), mp_damage (bool, magical attacks that damage MP), revives (bool: it brings back the dead),
--    attack_bonus (added to the attack of the attacker, nil is 0).
--  * a, t: stats of the attacker and the target (level, str, def, mag, mdef, hp, hp_max, mp, mp_max).
--  * attacker_small, attacker_frog, attacker_berserk (bool): statuses of the attacker, for physical attacks.
--  * kills: kills of the target (Everyone's Grudge), materia_count: materia equipped by the target (Aire Tam Storm).
--  * escapes: battles escaped from (Chocobuckle), play_time: seconds played (Time Damage).
-- @return The amount, whether it is for MP, and the extra MP restored (Elixirs, negative).
BattleFormulas.base_amount = function(p)
    local a, t = p.a, p.t
    local formula, modifier, power = p.formula, p.modifier, p.power
    local amount, mp, extra_mp = 0, p.mp, 0
    if p.is_item then
        local restores_mp = p.restores
        if formula == 2 and modifier == 6 then
            amount = -power * 20
            mp = restores_mp
        elseif formula == 2 and modifier == 4 then
            mp = restores_mp
            amount = -((restores_mp and t.mp_max or t.hp_max) * power / 32)
        elseif formula == 0 and modifier == 8 then
            -- Elixirs restore all HP and MP.
            amount = -(t.hp_max - t.hp)
            extra_mp = -(t.mp_max - t.mp)
        elseif formula == 3 and modifier == 7 then
            -- Original: power * (512 - defense) / 32.
            amount = power * (512 - math.min(t.def, BattleFormulas.MAX_DEFENSE)) / 32
        elseif formula == 2 and modifier == 3 then
            amount = t.hp * power / 32
        end
    elseif formula == 1 then
        amount = BattleFormulas.physical_damage(a.str + (p.attack_bonus or 0), a.level, t.def, power)
        -- Small characters hit for almost nothing.
        -- Original: Berserk x1.5, Frog /4, Small 0 (so 1).
        if p.attacker_small then amount = 1
        elseif p.attacker_frog then amount = amount / 4
        end
        if p.attacker_berserk then amount = amount * 1.5 end
    elseif formula == 6 then
        -- Special attacks, as in the original game.
        if modifier == 0 then amount = -a.hp -- White Wind: the HP of the caster.
        elseif modifier == 1 then amount = a.hp_max - a.hp -- ????: the HP the caster is missing.
        elseif modifier == 9 then amount = p.escapes or 0 -- Chocobuckle: 1 per escape.
        elseif modifier == 10 then amount = t.hp - 1 -- Heartless Angel: leaves 1 HP.
        elseif modifier == 11 then
            -- Time Damage: the play time read as a number, hours and minutes (12:34 does 1234).
            local minutes = math.floor((p.play_time or 0) / 60)
            amount = math.floor(minutes / 60) * 100 + minutes % 60
        elseif modifier == 12 then amount = (p.kills or 0) * 10 -- Everyone's Grudge: 10 per kill of a party member.
        elseif modifier == 13 then amount = (p.materia_count or 0) * 1111 -- Aire Tam Storm: 1111 per materia.
        end
    elseif formula == 2 then
        -- Magical attack stat (mag + level) * 6, not the physical one.
        if p.mp_damage then mp = true end
        local sum = (a.mag + a.level) * 6
        if p.revives then
            -- Life and Life2: a fraction of the maximum HP, a quarter if the power is unknown.
            amount = -t.hp_max * (power > 0 and power or 8) / 32
        elseif modifier == 5 then amount = -(sum + power * 22) -- Cure: (mag + level) * 6 + power * 22.
        elseif modifier == 3 then amount = (mp and t.mp or t.hp) * power / 32
        elseif modifier == 4 then
            amount = (mp and t.mp_max or t.hp_max) * power / 32
            if p.restores then amount = -amount end
        elseif modifier == 6 then
            amount = power * 20
            if p.restores then amount = -amount end
        elseif modifier == 7 then amount = power * (512 - math.min(t.def, BattleFormulas.MAX_DEFENSE)) / 32
        else amount = BattleFormulas.magical_damage(a.mag, a.level, t.mdef, power)
        end
    end
    return amount, mp, extra_mp
end

--- Checks if the damage of an attack is reduced because it hits several targets (two thirds of it).
--
-- Original: physical, Cure and magic (unless it can only be aimed at all), but not the attacks that hit random targets.
--
-- @param formula Formula of the attack.
-- @param modifier Modifier of the attack.
-- @param target_count Number of targets of the action.
-- @param target A table of the target data of the attack: random, default_multiple and toggle_multiple (0 or 1).
BattleFormulas.is_spread = function(formula, modifier, target_count, target)
    return (target_count or 1) >= 2 and (formula == 1 or (formula == 2 and (modifier == 1 or modifier == 2 or modifier == 5)))
      and (target.random or 0) ~= 1
      and not (formula == 2 and modifier ~= 5 and (target.default_multiple or 0) == 1 and (target.toggle_multiple or 0) == 0)
end

--- Checks if the modifier of an attack has the variance of the damage.
BattleFormulas.has_variance = function(formula, modifier, is_item)
    return formula ~= 6 and (modifier == 1 or modifier == 2 or modifier == 5 or modifier == 7 or modifier == 9)
      and not (is_item and formula ~= 3)
end

--- Chance of a critical hit, in percent: (luck + attacker level - target level) / 4, plus the one of the weapon.
BattleFormulas.critical_chance = function(luck, attacker_level, target_level, weapon_critical)
    return math.max(0, (luck + attacker_level - target_level) / 4) + (weapon_critical or 0)
end

--- Applies the modifiers to the amount of an attack and gives the final one.
--
-- MP Turbo, spread, variance, criticals, defending, rows, barriers, Sadness, Peerless, the element of the target and
-- the limits of the amount. Must be called after base_amount.
--
-- @param amount Amount of base_amount.
-- @param p A table:
--  * formula, modifier, is_item, power_bonus (percent, nil is 0), target_count, target (see is_spread).
--  * weapon_critical, always_critical (0 or 1), no_critical (bool), luck (of the attacker), a_level, t_level.
--  * target_defending, short_range_penalty (bool: a short range attack to or from the back row).
--  * target_barrier, target_m_barrier, target_sadness, target_peerless (bool): statuses of the target.
--  * element (factor of the target against the attack), t_hp_max.
-- @param random Random function, math.random by default.
-- @return The final amount (positive damages, negative heals, 0 nothing) and whether the hit was critical.
BattleFormulas.finish_amount = function(amount, p, random)
    random = random or math.random
    local formula, modifier = p.formula, p.modifier
    local critical = false
    -- MP Turbo adds a percent of power to the damage and the healing.
    if amount ~= 0 and (p.power_bonus or 0) > 0 then amount = amount * (100 + p.power_bonus) / 100 end
    -- Spread: attacks that hit several targets (but not the ones that always do) do 2/3 of the damage.
    if amount ~= 0 and BattleFormulas.is_spread(formula, modifier, p.target_count, p.target) then
        amount = amount * 2 / 3
    end
    if amount ~= 0 and BattleFormulas.has_variance(formula, modifier, p.is_item) then
        amount = amount * (15 + random()) / 16
    end
    if amount > 0 and formula == 1 and not p.is_item then
        -- Criticals double the damage.
        local chance = BattleFormulas.critical_chance(p.luck, p.a_level, p.t_level, p.weapon_critical)
        if not p.no_critical and ((p.always_critical or 0) == 1 or random() * 100 < chance) then
            amount = amount * 2
            critical = true
        end
        -- A defending target takes half of the physical damage (the exe halves only the physical one).
        if p.target_defending then amount = amount / 2 end
        -- Short range attacks do half the damage from or to the back row.
        if p.short_range_penalty then amount = amount / 2 end
    end
    -- Barriers halve the damage of physical attacks, and magic barriers the one of magic.
    if amount > 0 then
        if formula == 1 and p.target_barrier then amount = amount / 2 end
        if formula == 2 and p.target_m_barrier then amount = amount / 2 end
        if p.target_sadness then amount = amount * 0.7 end
        -- Peerless can't be hurt.
        if p.target_peerless then amount = 0 end
    end
    local factor = p.element
    if factor >= 10 then amount = p.t_hp_max
    elseif factor <= -10 then amount = -p.t_hp_max
    elseif amount > 0 or factor < 0 then
        -- Absorbed attacks heal, whatever they were doing.
        amount = (amount == 0 and 0 or math.abs(amount)) * factor
    end
    if amount > 0 then return math.min(BattleFormulas.MAX_AMOUNT, math.max(1, math.floor(amount))), critical end
    if amount < 0 then return math.min(-1, math.ceil(amount)), critical end
    return 0, critical
end
