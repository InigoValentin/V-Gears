--- Abilities of the characters that come from their equipped materia.

--- Command of the Enemy Skill materia (see Game.Commands).
Characters.E_SKILL_COMMAND = 13

--- ID of the attack of the first enemy skill. There are 24, in the order of the Enemy Skill materia.
Characters.FIRST_E_SKILL_ATTACK = 72

--- Gets the level of a materia given its AP.
--
-- @param materia Definition of the materia (an entry of Game.Materia).
-- @param ap AP of the materia.
-- @return The level (1 or more), or 0 if the AP are less than needed for the first level.
local function get_materia_level(materia, ap)
    local level = 0
    for l = 1, #materia.levels_ap do
        if materia.levels_ap[l] <= ap then level = l end
    end
    return level
end

--- See get_materia_level, the stats need it too.
Characters.get_materia_level = get_materia_level

--- Sub type of the Master Magic materia (the others of magic have 9).
Characters.MASTER_MAGIC_SUB_TYPE = 10

--- Most spells a magic materia can give.
local MATERIA_SPELLS = 6

--- Gets the spells a magic materia gives at a level.
--
-- The spells of a materia are listed by the level that gives them, and not all the levels give one
-- (the Full Cure materia gives its spell at the second). Master Magic has no list: it gives all the
-- spells of the other magic materia.
--
-- @param materia Definition of the materia (an entry of Game.Materia).
-- @param level Level of the materia.
-- @return List of attack IDs, empty if it isn't a magic materia.
Characters.get_materia_spells = function(materia, level)
    local spells = {}
    if materia.type ~= Materia.TYPE.MAGIC then return spells end
    if materia.sub_type == Characters.MASTER_MAGIC_SUB_TYPE then
        local seen = {}
        for _, other in pairs(Game.Materia) do
            if other.type == Materia.TYPE.MAGIC and other.magic ~= nil then
                for position = 1, MATERIA_SPELLS do
                    local spell = other.magic[position]
                    if spell ~= nil and not seen[spell] then
                        seen[spell] = true
                        spells[#spells + 1] = spell
                    end
                end
            end
        end
        table.sort(spells)
        return spells
    end
    for position = 1, MATERIA_SPELLS do
        local spell = materia.magic ~= nil and materia.magic[position] or nil
        if spell ~= nil and level >= position then spells[#spells + 1] = spell end
    end
    return spells
end

--- Sub type of the Master Summon materia (the others of summons have 11).
Characters.MASTER_SUMMON_SUB_TYPE = 12

--- Gets the summons a summon materia gives at a level, and how many times each can be used.
--
-- Master Summon has no summon of its own: it gives the ones of all the other summon materia, with
-- its times.
--
-- @param materia Definition of the materia (an entry of Game.Materia).
-- @param level Level of the materia.
-- @return List of tables {id = attack ID, times = times it can be used per battle (255 is no
-- limit)}, sorted by attack ID. Empty if it isn't a summon materia.
Characters.get_materia_summons = function(materia, level)
    local summons = {}
    if materia.type ~= Materia.TYPE.SUMMON or level <= 0 then return summons end
    local times = materia.times[level] or 1
    if materia.sub_type ~= Characters.MASTER_SUMMON_SUB_TYPE then
        if materia.summon ~= nil then summons[1] = {id = materia.summon, times = times} end
        return summons
    end
    local seen = {}
    for _, other in pairs(Game.Materia) do
        if other.type == Materia.TYPE.SUMMON and other.sub_type ~= Characters.MASTER_SUMMON_SUB_TYPE
          and other.summon ~= nil and not seen[other.summon] then
            seen[other.summon] = true
            summons[#summons + 1] = {id = other.summon, times = times}
        end
    end
    table.sort(summons, function(a, b) return a.id < b.id end)
    return summons
end

--- Effects the support materia give to the magic and summons of the materia linked to them.
Characters.LINK_EFFECTS = {"all", "mp_turbo", "hp_absorb", "mp_absorb", "quadra", "added_cut", "steal_as_well"}

--- Gets the effects of the support materia linked to the materia of a slot.
--
-- @param equip The weapon or armor of the character ({@see Characters}).
-- @param slot Slot of the materia (1-8).
-- @return A table: all (times it can be used on all the targets, per battle), mp_turbo (percent
-- of extra power), hp_absorb, mp_absorb, quadra (times per battle), added_cut and steal_as_well (0 or 1).
Characters.get_materia_links = function(equip, slot)
    local links = {all = 0, mp_turbo = 0, hp_absorb = 0, mp_absorb = 0, quadra = 0, added_cut = 0, steal_as_well = 0}
    local item = Game.Items[equip.id]
    if item == nil or item.slots == nil then return links end
    for _, partner_slot in ipairs(Characters.get_linked_slots(item, slot)) do
        local partner = equip.materia[partner_slot - 1]
        local definition = partner ~= nil and Game.Materia[partner.id] or nil
        if definition ~= nil and definition.link ~= nil then
            local id = definition.link.id
            local level = Characters.get_materia_level(definition, partner.ap or 0)
            local param = definition.link.param[level] or definition.link.param[1] or 0
            if id == Materia.LINK.ALL then links.all = math.max(links.all, param)
            elseif id == Materia.LINK.MP_TURBO then links.mp_turbo = math.max(links.mp_turbo, param)
            elseif id == Materia.LINK.HP_ABSORB then links.hp_absorb = 1
            elseif id == Materia.LINK.MP_ABSORB then links.mp_absorb = 1
            elseif id == Materia.LINK.QUADRA_MAGIC then links.quadra = math.max(links.quadra, param)
            elseif id == Materia.LINK.ADDED_CUT then links.added_cut = 1
            elseif id == Materia.LINK.STEAL_AS_WELL then links.steal_as_well = 1
            end
        end
    end
    return links
end

--- Adds the effects of some links to the ones of an ability, keeping the best of each.
local function merge_links(all_links, id, links)
    local merged = all_links[id] or {}
    for _, effect in ipairs(Characters.LINK_EFFECTS) do
        merged[effect] = math.max(merged[effect] or 0, links[effect])
    end
    all_links[id] = merged
end

--- Where each group of spells goes with each of the orders of the config menu, as in ff7.exe
-- (0x7ad680): the places of the restore, attack and indirect ones. The rest (Comet to Ultima) are
-- always the last ones.
local MAGIC_ORDERS = {
    {1, 2, 3}, -- Restore, attack, indirect.
    {1, 3, 2}, -- Restore, indirect, attack.
    {3, 1, 2}, -- Attack, indirect, restore.
    {2, 1, 3}, -- Attack, restore, indirect.
    {2, 3, 1}, -- Indirect, restore, attack.
    {3, 2, 1}, -- Indirect, attack, restore.
}

--- Checks if a spell goes before another one with the order of the magic of the config menu.
--
-- The group of each spell and its position in it come from the game (Game.MagicOrder, written by
-- the installer). Without them the spells go by ID.
--
-- @param a Attack ID of a spell.
-- @param b Attack ID of another one.
Characters.magic_before = function(a, b)
    local option = MenuSettings ~= nil and MenuSettings.config ~= nil and MenuSettings.config.magic_order or 1
    local places = MAGIC_ORDERS[option] or MAGIC_ORDERS[1]
    local function key(id)
        local entry = Game.MagicOrder ~= nil and Game.MagicOrder[id] or nil
        if entry == nil then return 4, id end
        return places[entry.group + 1] or 4, entry.position
    end
    local place_a, position_a = key(a)
    local place_b, position_b = key(b)
    if place_a ~= place_b then return place_a < place_b end
    if position_a ~= position_b then return position_a < position_b end
    return a < b
end

--- Materia and position in it of each spell, by attack ID. Filled when first needed.
local magic_families = nil

--- Gets the magic materia a spell belongs to, ignoring the Master Magic materia.
--
-- @param id Attack ID of a spell.
-- @return ID of the materia and position of the spell in it. Spells of no materia get a number of
-- their own, below zero.
Characters.magic_family = function(id)
    if magic_families == nil then
        magic_families = {}
        for materia_id, materia in pairs(Game.Materia) do
            if materia.type == Materia.TYPE.MAGIC and materia.sub_type ~= Characters.MASTER_MAGIC_SUB_TYPE then
                for position = 1, MATERIA_SPELLS do
                    local spell = materia.magic ~= nil and materia.magic[position] or nil
                    if spell ~= nil and (magic_families[spell] == nil or materia_id < magic_families[spell][1]) then
                        magic_families[spell] = {materia_id, position}
                    end
                end
            end
        end
    end
    local family = magic_families[id]
    if family == nil then return -1 - id, 1 end
    return family[1], family[2]
end

--- Puts spells in groups, one for each magic materia that gives them on its own, wherever the
-- character has them from (two materia of the same kind, or Master Magic).
--
-- @param spells List of attack IDs.
-- @return List of groups (lists of attack IDs, in the order of their materia), in the order of the
-- magic of the config menu by their first spell.
Characters.group_magic = function(spells)
    local groups, by_family = {}, {}
    for _, id in ipairs(spells) do
        local family = Characters.magic_family(id)
        if by_family[family] == nil then
            by_family[family] = {}
            groups[#groups + 1] = by_family[family]
        end
        table.insert(by_family[family], id)
    end
    for _, group in ipairs(groups) do
        table.sort(group, function(a, b)
            local _, first = Characters.magic_family(a)
            local _, second = Characters.magic_family(b)
            return first < second
        end)
    end
    table.sort(groups, function(a, b) return Characters.magic_before(a[1], b[1]) end)
    return groups
end

--- Gets the magic, summons and enemy skills a character can use with the materia that is equipped.
--
-- Every ability is listed once, even if more than one materia gives it.
--
-- @param char_id ID of the character.
-- @return A table with these lists, sorted by attack ID:
--  * magic: Attack IDs of the spells.
--  * magic_groups: The same spells, in a list for each kind of materia that gives them (see
--    Characters.group_magic).
--  * summon: Tables {id = attack ID, times = times it can be used per battle (255 is no limit)}.
--  * e_skill: Attack IDs of the enemy skills that were learned.
--  * links: Effects of the support materia linked to the magic and summons, by attack ID (see
--    Characters.get_materia_links).
Characters.get_abilities = function(char_id)
    local result = { magic = {}, magic_groups = {}, summon = {}, e_skill = {}, links = {} }
    local character = Characters[char_id]
    if character == nil then return result end

    local magic_seen = {}
    local e_skill_seen = {}
    local summon_by_id = {}

    for _, part in ipairs({ "weapon", "armor" }) do
        local equipment = character[part]
        -- Slots are 0-7.
        for slot = 0, 7 do
            local equipped = equipment.materia[slot]
            local materia = (equipped ~= nil) and Game.Materia[equipped.id] or nil
            if materia ~= nil then
                local level = get_materia_level(materia, equipped.ap or 0)
                if materia.type == Materia.TYPE.MAGIC then
                    local links = Characters.get_materia_links(equipment, slot + 1)
                    for _, spell in ipairs(Characters.get_materia_spells(materia, level)) do
                        merge_links(result.links, spell, links)
                        if not magic_seen[spell] then
                            magic_seen[spell] = true
                            result.magic[#result.magic + 1] = spell
                        end
                    end
                elseif materia.type == Materia.TYPE.SUMMON then
                    local links = Characters.get_materia_links(equipment, slot + 1)
                    for _, summon in ipairs(Characters.get_materia_summons(materia, level)) do
                        merge_links(result.links, summon.id, links)
                        local existing = summon_by_id[summon.id]
                        if existing == nil then
                            summon_by_id[summon.id] = summon
                            result.summon[#result.summon + 1] = summon
                        elseif summon.times > existing.times then
                            existing.times = summon.times
                        end
                    end
                elseif materia.type == Materia.TYPE.COMMAND and materia.command ~= nil then
                    for _, command in ipairs(materia.command) do
                        if command == Characters.E_SKILL_COMMAND and equipped.skills ~= nil then
                            for skill = 1, 24 do
                                local attack = Characters.FIRST_E_SKILL_ATTACK + skill - 1
                                if equipped.skills[skill] == true and not e_skill_seen[attack] then
                                    e_skill_seen[attack] = true
                                    result.e_skill[#result.e_skill + 1] = attack
                                end
                            end
                        end
                    end
                end
            end
        end
    end

    table.sort(result.magic)
    result.magic_groups = Characters.group_magic(result.magic)
    table.sort(result.e_skill)
    table.sort(result.summon, function(a, b) return a.id < b.id end)
    return result
end

--- Gets the commands a character has in battle, in the order the battle menu shows them.
--
-- The Attack command (or the materia that replace it, like Slash-All or Flash) goes first. Then
-- come the commands of the materia, Item (unless W-Item is equipped), Magic and Summon (if the
-- character has spells or summons, and no W-Magic or W-Summon is equipped). The Limit command is
-- not included, as it only appears in battle when the limit bar is full.
--
-- @param char_id ID of the character.
-- @return List of IDs of commands (see Game.Commands).
Characters.get_commands = function(char_id)
    local commands = { 1 }
    local character = Characters[char_id]
    if character == nil then return commands end
    local w_magic, w_summon, w_item = false, false, false
    for _, part in ipairs({ "weapon", "armor" }) do
        local equipment = character[part]
        for slot = 0, 7 do
            local equipped = equipment.materia[slot]
            local materia = (equipped ~= nil) and Game.Materia[equipped.id] or nil
            if materia ~= nil and materia.type == Materia.TYPE.COMMAND and materia.command ~= nil then
                local level = get_materia_level(materia, equipped.ap or 0)
                local command
                for l, id in ipairs(materia.command) do
                    if level >= l then command = id end
                end
                if command ~= nil then
                    if command == 1 or command == 20 or (command >= 24 and command <= 27) then
                        commands[1] = command
                    else
                        -- A command appears once, however many materia give it.
                        local present = false
                        for _, existing in ipairs(commands) do
                            if existing == command then present = true end
                        end
                        if not present then commands[#commands + 1] = command end
                    end
                    if command == 21 then w_magic = true end
                    if command == 22 then w_summon = true end
                    if command == 23 then w_item = true end
                end
            end
        end
    end
    local abilities = Characters.get_abilities(char_id)
    if not w_item then commands[#commands + 1] = 4 end
    if #abilities.magic > 0 and not w_magic then commands[#commands + 1] = 2 end
    if #abilities.summon > 0 and not w_summon then commands[#commands + 1] = 3 end
    local function substitute(id) return id == 1 or id == 20 or (id >= 24 and id <= 27) end
    table.sort(commands, function(l, r)
        if substitute(l) ~= substitute(r) then return substitute(l) end
        return l < r
    end)
    return commands
end

--- Chance of a pre-emptive attack without materia and highest one, out of 256.
local PREEMPTIVE_BASE, PREEMPTIVE_MAX = 16, 85

--- Gets what the independent materia (Long Range, Mega All, Counter Attack, Cover, Pre-Emptive, EXP
-- Plus and Gil Plus) of a character do in battle.
--
-- @param char_id ID of the character.
-- @return A table: long_range (boolean), mega_all (times per battle, 0 if none), counter_attack and
-- cover (chance in percent, 0 if none), preemptive (added to the chance of a pre-emptive attack, out of
-- 256, 85 at most), preemptive_mastered (boolean), exp_plus and gil_plus (multipliers, 1 if none), and
-- encounter_away and encounter_lure (sixteenths of the encounter rate that Enemy Away takes and Enemy
-- Lure adds).
Characters.get_independent = function(char_id)
    local result = {
        long_range = false, mega_all = 0, counter_attack = 0, cover = 0, preemptive = 0,
        preemptive_mastered = false, exp_plus = 1, gil_plus = 1, encounter_away = 0, encounter_lure = 0,
    }
    local character = Characters[char_id]
    if character == nil then return result end
    for _, part in ipairs({ "weapon", "armor" }) do
        for slot = 0, 7 do
            local equipped = character[part].materia[slot]
            local materia = (equipped ~= nil) and Game.Materia[equipped.id] or nil
            if materia ~= nil and materia.type == Materia.TYPE.INDEPENDENT and materia.ability ~= nil then
                local level = math.max(1, get_materia_level(materia, equipped.ap or 0))
                local param = materia.ability.param or {}
                -- The parameter of the level, or the last one if the materia has more levels.
                local value = param[level] or param[#param] or 0
                local id = materia.ability.id
                if id == Materia.ABILITY.LONG_RANGE then result.long_range = true
                elseif id == Materia.ABILITY.MEGA_ALL then result.mega_all = math.max(result.mega_all, value)
                elseif id == Materia.ABILITY.COUNTER_ATTACK then result.counter_attack = math.max(result.counter_attack, value)
                elseif id == Materia.ABILITY.COVER then result.cover = math.max(result.cover, value)
                elseif id == Materia.ABILITY.PREEMPTIVE then
                    result.preemptive = math.min(PREEMPTIVE_MAX, result.preemptive + value)
                    if level >= #materia.levels_ap then result.preemptive_mastered = true end
                -- The parameters of EXP Plus and Gil Plus are sixteenths: 24 is x1.5 and 32 is x2.
                elseif id == Materia.ABILITY.ENCOUNTER_DOWN then result.encounter_away = result.encounter_away + value
                elseif id == Materia.ABILITY.ENCOUNTER_UP then result.encounter_lure = result.encounter_lure + value
                elseif id == Materia.ABILITY.EXP_PLUS then result.exp_plus = math.max(result.exp_plus, value / 16)
                elseif id == Materia.ABILITY.MONEY_PLUS then result.gil_plus = math.max(result.gil_plus, value / 16)
                end
            end
        end
    end
    return result
end

--- Adds up a value of the independent materia of the party.
local function party_total(field)
    local total = 0
    for slot = 1, Party.MAX do
        if Party[slot] ~= nil and Characters[Party[slot]] ~= nil then
            total = total + Characters.get_independent(Party[slot])[field]
        end
    end
    return total
end

--- Gets the multiplier of the random encounter rate that the party causes with its Enemy Away and Enemy
-- Lure materia (1 if it has none). The engine asks for it in every encounter check.
--
-- As in ff7.exe (0x5cb1af): sixteen sixteenths, plus the ones of Enemy Lure and minus the ones of Enemy
-- Away, between 2 and 32. In the fields the part over 16 counts double (0x75de05).
--
-- @param world True for the encounters of the world map.
Party.get_encounter_modifier = function(world)
    local lure, away = party_total("encounter_lure"), party_total("encounter_away")
    local rate = 2
    if lure + 16 >= away then rate = math.min(32, 16 + lure - away) end
    if not world and rate > 16 then rate = rate * 2 end
    return rate / 16
end

--- Gets the chance of a random encounter starting with a pre-emptive attack, out of 256.
--
-- As in ff7.exe (0x5cb220): 16 plus what the Pre-Emptive materia add, 85 at most. In the fields it is
-- doubled if there is materia (0x75de27).
--
-- @param world True for the encounters of the world map.
Party.get_preemptive_chance = function(world)
    local chance = math.min(PREEMPTIVE_MAX, PREEMPTIVE_BASE + party_total("preemptive"))
    if not world and chance > PREEMPTIVE_BASE then chance = chance * 2 end
    return chance
end

--- Gets what divides the chance of the back, side and pincer attacks of the random encounters: 2 with a
-- mastered Pre-Emptive materia in the party, 1 without it (ff7.exe, 0x75db88).
Party.get_special_battle_divisor = function()
    for slot = 1, Party.MAX do
        if Party[slot] ~= nil and Characters[Party[slot]] ~= nil
          and Characters.get_independent(Party[slot]).preemptive_mastered then return 2 end
    end
    return 1
end

--- Status of death (see BattleStatus). The characters with no HP are dead.
local STATUS_DEATH = 0

--- Checks if an attack revives (cures the death status).
local function revives(attack)
    for _, effect in ipairs(attack.status or {}) do
        -- Mode 1 is cure.
        if effect.status == STATUS_DEATH and effect.mode == 1 then return true end
    end
    return false
end

--- Gets the maximum of a stat (HP or MP) of a character.
-- @param stat The stat, with the fields max (if it was calculated) and base.
local function get_stat_max(stat)
    return stat.max or stat.base
end

--- Casts a spell from the menu, out of battle: the cure and life families.
--
-- The spell heals (or revives) the target and the caster pays the MP. If the spell can't be cast
-- (not enough MP, the target is dead for a cure, alive for a life, or already has all its HP), it
-- does nothing and costs nothing.
--
-- The amounts are the ones of the battle: cures heal (magic + level) * 6 + power * 22, and life
-- spells a fraction of the maximum HP (power / 32).
--
-- @param caster_id ID of the character that casts.
-- @param attack_id ID of the attack (spell).
-- @param target_id ID of the character that receives it, or a list of IDs to cast it on all of them (the
-- All materia linked to the spell). The MP are paid once, and the spell is cast if it works on any of them.
-- @return True if it was cast, and the HP that were restored (in total).
Characters.cast_menu_spell = function(caster_id, attack_id, target_id)
    local attack = Game.Attacks[attack_id]
    local caster = Characters[caster_id]
    if attack == nil or caster == nil then return false end

    local cost = attack.mp or 0
    if caster.stats.mp.current < cost then return false end

    local target_ids = type(target_id) == "table" and target_id or {target_id}
    local power = attack.power or 0
    local total = 0
    local cast = false
    for _, id in ipairs(target_ids) do
        local target = Characters[id]
        if target ~= nil then
            local hp = target.stats.hp
            local hp_max = get_stat_max(hp)
            local dead = hp.current <= 0
            local amount = nil
            if revives(attack) then
                -- Life: only works on dead characters. A quarter of the HP if the power is unknown.
                if dead then amount = hp_max * ((power > 0) and power or 8) / 32 end
            elseif attack.dmg_formula == 2 and attack.dmg_modifier == 5 then
                -- Cure: doesn't work on dead characters, or on the ones with all their HP.
                if not dead and hp.current < hp_max then
                    local mag = caster.stats.mag.total or caster.stats.mag.base or 1
                    local level = caster.level or 1
                    -- The same as in battle: the formula of the cures, two thirds of it when split between several
                    -- characters, and the variance.
                    amount = -BattleFormulas.base_amount({
                        formula = 2, modifier = 5, power = power, a = {mag = mag, level = level}, t = {}
                    })
                    if BattleFormulas.is_spread(2, 5, #target_ids, attack.target or {}) then amount = amount * 2 / 3 end
                    amount = amount * (15 + math.random()) / 16
                end
            else
                return false
            end
            if amount ~= nil then
                amount = math.max(1, math.min(math.floor(amount), hp_max - hp.current))
                hp.current = hp.current + amount
                total = total + amount
                cast = true
            end
        end
    end
    if not cast then return false end
    caster.stats.mp.current = caster.stats.mp.current - cost
    return true, total
end

--- Items that can't be told apart by their data.
local TENT = 70
local SAVE_CRYSTAL = 98
--- Flags of the Save Crystal, in bank 13 of the field scripts: the scripts of the Northern Crater
-- set CAN_USE where it can be used, and wait for USED to ask where to put the save point.
local CRYSTAL_BANK, CRYSTAL_ADDRESS = 13, 96
local CRYSTAL_USED, CRYSTAL_CAN_USE = 0, 1
local SOURCES = { [71] = "str", [72] = "vit", [73] = "mag", [74] = "spr", [75] = "dex", [76] = "lck" }
--- Manuals of the last limit breaks, and the character each one is for.
local LIMIT_MANUALS = {
    [87] = 0, [88] = 1, [89] = 2, [90] = 3, [91] = 4, [92] = 5, [93] = 7, [94] = 8,
}
--- Vincent, who has one technique in each limit level instead of two.
local VINCENT = 7

--- Statuses given by Hyper and Tranquilizer, and the one each of them cures.
local STATUS_SADNESS = 4
local STATUS_FURY = 5
local OPPOSITE_STATUS = { [STATUS_SADNESS] = STATUS_FURY, [STATUS_FURY] = STATUS_SADNESS }

--- Restores HP or MP of a character.
--
-- @return True if something was restored.
local function restore(stat, amount)
    local max = get_stat_max(stat)
    if stat.current >= max then return false end
    stat.current = math.min(max, stat.current + math.max(1, math.floor(amount)))
    return true
end

--- Gives Fury or Sadness to a character. If it has the other one, that one is cured instead.
--
-- @return False if the character already had the status.
local function change_mood(character, status)
    local opposite = nil
    for index, current in ipairs(character.status) do
        if current == status then return false end
        if current == OPPOSITE_STATUS[status] then opposite = index end
    end
    if opposite ~= nil then table.remove(character.status, opposite)
    else character.status[#character.status + 1] = status
    end
    return true
end

--- Teaches the last limit break to a character, if it knows all the others.
local function learn_last_limit(id, character)
    local learned = character.limit.learned
    for level = 1, 3 do
        for technique = 1, (id == VINCENT) and 1 or 2 do
            if learned[level] == nil or learned[level][technique] ~= true then return false end
        end
    end
    learned[4] = learned[4] or {}
    if learned[4][1] == true then return false end
    learned[4][1] = true
    return true
end

--- Gets what the character a limit manual is used on says about it.
--
-- The texts come from the game (Game.LimitManualMessages, written by the installer).
--
-- @param item_id ID of the item.
-- @param target_id ID of the character it was used on.
-- @param used True if it taught the limit.
-- @return The text, or nil if the item is not a manual or the texts are not installed.
Characters.get_limit_manual_message = function(item_id, target_id, used)
    local owner = LIMIT_MANUALS[item_id]
    local messages = Game.LimitManualMessages
    if owner == nil or messages == nil then return nil end
    if target_id == owner then
        return used and messages[owner].learned or messages[owner].not_ready
    end
    -- The characters that are only in the story say what Cait Sith does.
    return (messages[target_id] or messages[6]).other
end

--- Applies the effect of an item to a character.
--
-- @return True if it did something.
local function apply_item(item_id, id)
    local item = Game.Items[item_id]
    local character = Characters[id]
    local hp, mp = character.stats.hp, character.stats.mp
    if SOURCES[item_id] ~= nil then return Characters.add_stat_bonus(id, SOURCES[item_id]) end
    if LIMIT_MANUALS[item_id] ~= nil then
        return LIMIT_MANUALS[item_id] == id and learn_last_limit(id, character)
    end
    -- Phoenix Down only works on the dead, and the rest only on the living.
    if revives(item) then
        return hp.current <= 0 and restore(hp, get_stat_max(hp) * item.power / 32)
    end
    if hp.current <= 0 then return false end
    -- Tent and the elixirs: all the HP and MP.
    if item_id == TENT or (item.dmg_formula == 0 and item.dmg_modifier == 8) then
        local restored_hp = restore(hp, get_stat_max(hp))
        local restored_mp = restore(mp, get_stat_max(mp))
        return restored_hp or restored_mp
    end
    if item.dmg_formula == 2 then
        local stat = (item.restore == 1) and mp or hp
        -- Potions and ethers: a fixed amount. X-Potion and Turbo Ether: a fraction of the maximum.
        if item.dmg_modifier == 6 then return restore(stat, item.power * 20)
        elseif item.dmg_modifier == 4 then return restore(stat, get_stat_max(stat) * item.power / 32)
        end
    elseif item.dmg_formula == 4 then
        local changed = false
        for _, effect in ipairs(item.status or {}) do
            if OPPOSITE_STATUS[effect.status] ~= nil then
                changed = change_mood(character, effect.status) or changed
            end
        end
        return changed
    end
    return false
end

--- Checks if an item is used on the whole party (Megalixir, Tent), instead of on one character.
--
-- @param item_id ID of the item.
Characters.is_party_item = function(item_id)
    return item_id == TENT or Game.Items[item_id].target.default_multiple == 1
end

--- Checks if an item can be used from the menu now.
--
-- The Tent needs a place where the game can be saved, and the Save Crystal one that the scripts
-- allow.
--
-- @param item_id ID of the item.
Characters.can_use_menu_item = function(item_id)
    if Game.Items[item_id] == nil or Game.Items[item_id].menu ~= 1 then return false end
    if item_id == TENT then return not MenuAccess.is_locked(MenuAccess.ENTRY.SAVE) end
    if item_id == SAVE_CRYSTAL then
        return get_bank_bit(CRYSTAL_BANK, CRYSTAL_ADDRESS, CRYSTAL_CAN_USE) == 1
    end
    return true
end

--- Checks if an item is the Save Crystal, that is not used on a character (see use_save_crystal).
Characters.is_save_crystal = function(item_id)
    return item_id == SAVE_CRYSTAL
end

--- Uses the Save Crystal. The menu has to be closed: the script of the field asks for confirmation,
-- places the save point where the player is, and removes the item.
--
-- @return False if it can't be used here.
Characters.use_save_crystal = function()
    if Inventory.get_item_quantity(SAVE_CRYSTAL) < 1
        or not Characters.can_use_menu_item(SAVE_CRYSTAL)
    then
        return false
    end
    set_bank_bit(CRYSTAL_BANK, CRYSTAL_ADDRESS, CRYSTAL_USED, 1)
    return true
end

--- Uses an item of the inventory from the menu, out of battle.
--
-- If the item does something, one of them is removed from the inventory. If it doesn't (a Potion
-- on a character with all its HP, an item that isn't implemented...), nothing happens.
--
-- @param item_id ID of the item.
-- @param target_id ID of the character that receives it. Ignored by the items of the whole party.
-- @return True if the item was used.
Characters.use_menu_item = function(item_id, target_id)
    if not Characters.can_use_menu_item(item_id) or Inventory.get_item_quantity(item_id) < 1 then
        return false
    end
    local targets = {}
    if Characters.is_party_item(item_id) then
        for slot = 1, Party.MAX do
            if Party[slot] ~= nil then targets[#targets + 1] = Party[slot] end
        end
    else
        targets[1] = target_id
    end
    local used = false
    for _, id in ipairs(targets) do
        if Characters[id] ~= nil then used = apply_item(item_id, id) or used end
    end
    if used then Inventory.remove_item(item_id, 1) end
    return used
end
