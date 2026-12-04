Battle = {}

Battle.Action = {
    MONSTER_ACTION = 32,
}

Battle.Row = {
    BACK = 0,
    FRONT = 1,
}

Battle.Type = {
    ENEMY = 0,
    ALLY = 1,
    LOGIC = 2,
}

--- Menus that must be shown when selecting a command.
Battle.Menu = {

    --- No menu, execute command directly, without target selection.
    NONE = 0,

    --- Show magic menu.
    MAGIC = 1,

    --- Show summon menu.
    SUMMON = 2,

    --- Show item menu.
    ITEM = 3,

    --- Show enemy skill menu.
    E_SKILL = 4,

    --- Show throw menu.
    THROW = 5,

    --- Show limit menu.
    LIMIT = 6,

    --- No menu, skip to target selection.
    TARGET = 7,

    --- Show W-Magic menu
    W_MAGIC = 8,

    --- Show W-Summon menu
    W_SUMMON = 9,

    --- Show W-Item menu
    W_ITEM = 10,

    --- Show Coin menu
    COIN = 11,
}

--- Target modes
Battle.TargetType = {

    --- Single target
    SINGLE = 0,

    --- All targets in a battle side
    GROUP = 1
}

--- Target modes
Battle.TargetGroup = {

    --- Single target
    PARTY = 0,

    --- All targets in a battle side
    ENEMIES = 1
}

--- Action types
Battle.ActionType = {

    --- A command
    --
    -- An action of this type will be searched in the Commands array.
    COMMAND = 0,

    --- Anything that is not a command
    --
    -- -- An action of this type will be searched in the Attacks array.
    ATTACK = 1
}

Battle.ActionDefaults = {
    [ Battle.Action.MONSTER_ACTION ] = { animation_script = "0" }
}

Battle.AttackHitChance = {
    PhysicalCritical = 1, -- 0x01 upper 4 bits of formula
}

Battle.Damage = {
    Physical = 1, -- 0x01 lower 4 bits of formula
}



--- Is the ATB time stopped by the menus the player has open?
--
-- Depends on the ATB setting of the config menu (MenuSettings.config.atb):
--  * 1, active: time never stops.
--  * 2, recommended: time stops while a list (magic, summon, item) is open.
--  * 3, wait: time stops while a list is open and while a target is being chosen.
Battle.is_time_stopped = function()
    local mode = (MenuSettings.config ~= nil) and MenuSettings.config.atb or 2
    local ui = UiContainer.BattleUi
    if mode == 1 or ui == nil then return false end
    local state = ui.window_state
    if mode == 2 then return state == "list" end
    return state == "list" or state == "target"
end

--- Can the battle camera move by itself? (Camera angle: Auto in the config menu.)
--
-- Only the cameras of the actions check it (see BattleCameraController:start).
--
-- TODO: The cameras of the summons, of the animation scripts, of the start of the battle and of the victory move
-- even if this returns false. Check which of them the original game keeps still.
Battle.is_camera_auto = function()
    return MenuSettings.config == nil or MenuSettings.config.camera ~= 2
end

Battle.logic_script = {
    unit_type = Battle.Type.LOGIC,

    battle_speed = 0,
    game_timer = 0,

    enemy_number = 0,
    ally_number = 0,

    command_queue = {},

    temp_data = {
        attacker = nil,             -- 0x00
                                    -- 0x04 attacker level. We don't this. Instead we use direct data from copied attacker (0x00)
                                    -- 0x10 attack index. We don't this. Instead we use direct data from copied attack (0x2c)
        target = nil,               -- 0x18
        attack = nil,               -- 0x2c
                                    -- 0x40 formula. We don't this. Instead we use direct data from copied attack (0x2c)
                                    -- 0x48 power modifier. We don't this. Instead we use direct data from copied attack (0x2c)
        base_damage = 0,            -- 0x4c
                                    -- 0xa0 upper formula. We don't this. Instead we use direct data from copied attack (0x2c)
                                    -- 0xa4 lower formula. We don't this. Instead we use direct data from copied attack (0x2c)
        calculated_defense = 0,     -- 0x210
        calculated_damage = 0,      -- 0x214
    },


    on_update = function( self )
        local timer = timer:get_game_time_total()
        local delta = timer - self.game_timer
        -- The timers don't advance while the menus stop the ATB time.
        if Battle.is_time_stopped() then delta = 0 end

        -- update timers
        for key, value in pairs( EntityContainer ) do
            if value.unit_type ~= Battle.Type.LOGIC then
                if value.timer < 65535 then
                    value.timer = value.timer + delta * 30 * value.battle_speed
                    --print( tostring( key ) .. ".timer " .. tostring( value.timer ) )

                    if value.timer > 65535 then
                        print( tostring( key ) .. " performs script \"on_action\"" )
                        script:request( Script.ENTITY, key, "on_action", 2 )
                    end
                end
            end
        end

        self.game_timer = timer



        -- update command queue
        for key_p, value_p in pairs( self.command_queue ) do
            for key_c, value_c in pairs( value_p ) do
                Battle.run_command( self, value_c )

                value_c.self.timer = 0

                table.remove( value_p, key_c )
            end
        end



        return 0
    end,
}

--- Flags set by the field opcode BTLMD (battle_manager:set_mode).
Battle.Mode = {
    NO_RESULTS = 0x80,
    ARENA = 0x40,
    NO_VICTORY_MUSIC = 0x20,
    NO_ESCAPE = 0x08,
    PREEMPTIVE = 0x04,
    TIMED = 0x02,
    NO_GAME_OVER = 0x100,
    NO_VICTORY_POSE = 0x200,
}

--- Flags of the result of a battle, as the field scripts read it (BTRLD). A victory has none.
Battle.Result = {
    DEFEATED = 0x01,
    TIMED_OUT = 0x02,
    ESCAPED = 0x08,
}

--- Result of the last battle, {@see Battle.Result}.
Battle.result = 0

--- Game variables with the number of battles fought and of battles escaped from, 16 bits each,
-- where ff7.exe keeps them. The field scripts read them too, and they are saved with the game.
Battle.COUNTERS_BANK = 2
Battle.BATTLES_ADDRESS = 24
Battle.ESCAPES_ADDRESS = 26

--- Adds one to a counter, which wraps around, as in the original.
local function count(address)
    Banks[Battle.COUNTERS_BANK][address] = ((Banks[Battle.COUNTERS_BANK][address] or 0) + 1) % 65536
end

--- Gets the number of battles fought.
Battle.get_battles = function()
    return Banks[Battle.COUNTERS_BANK][Battle.BATTLES_ADDRESS] or 0
end

--- Counts a battle. As ff7.exe does, once for each battle started from a field or the world map:
-- not for the ones that follow it.
Battle.count_battle = function()
    count(Battle.BATTLES_ADDRESS)
end

--- Gets the number of battles escaped from.
Battle.get_escapes = function()
    return Banks[Battle.COUNTERS_BANK][Battle.ESCAPES_ADDRESS] or 0
end

--- Counts a battle escaped from.
Battle.count_escape = function()
    count(Battle.ESCAPES_ADDRESS)
end

--- Checks if a BTLMD flag is set for the current battle.
Battle.has_mode = function(flag)
    return math.floor(battle_manager:get_mode() / flag) % 2 == 1
end

--- Gives the battle that is starting a time limit, as the scripts of the world map do with one of the
-- Emerald Weapon. The fields set theirs with their own timer and mode.
-- @param seconds The time limit.
Battle.start_countdown = function(seconds)
    Battle.countdown = {mode = battle_manager:get_mode()}
    if not Battle.has_mode(Battle.Mode.TIMED) then
        battle_manager:set_mode(Battle.countdown.mode + Battle.Mode.TIMED)
    end
    timer:set_timer(seconds)
end

--- Removes the countdown of a battle that ends.
Battle.end_countdown = function()
    if not Battle.countdown then return end
    battle_manager:set_mode(Battle.countdown.mode)
    Battle.countdown = nil
    timer:set_timer(0)
end

--- Indicates that the field has locked the battles (BTLCK). Loading a field unlocks them.
Battle.locked = false

--- Locks or unlocks the battles started by the scripts and the random encounters.
--
-- @param lock True to lock them.
Battle.set_lock = function(lock)
    Battle.locked = lock
end

--- Starts a battle.
--
-- @param id Battle ID.
Battle.start = function(id)
    if Battle.locked then return 0 end
    Battle.pending_id = id
    script:request_end_sync(Script.UI, "Fade", "battle_transition", 0)
    return 0
end

--- Starts a battle right away, with no transition. It can be called from the battle tick, so it
-- doesn't yield. Used for battles that follow another battle.
--
-- @param id Battle ID.
Battle.chain = function(id)
    if battle_manager:start_battle(id) then script:request(Script.UI, "BattleUi", "show", 0) end
end

--- Random encounters.
Encounter = {

    --- Indicates that the current battle is a random encounter.
    active = false,
}

--- Starts a random encounter.
--
-- Called by the engine when the player walks into one. It isn't a script, so it can't yield.
-- @param id Battle ID.
-- @param preemptive True if the party gets a pre-emptive attack (only in battles of the normal layout).
Encounter.start = function(id, preemptive)
    if Battle.locked then return end
    Encounter.preemptive = preemptive == true
    -- The player can't walk during the battle.
    player_lock(true)
    Encounter.active = true
    Battle.won = false
    Battle.escaped = false
    Battle.pending_id = id
    script:request(Script.UI, "Fade", "battle_transition", 0)
end

--- Gives control back to the player after a battle, or after one that couldn't start.
local function release_player()
    -- Random encounters give control back to the player.
    if Encounter.active then
        Encounter.active = false
        player_lock(false)
    elseif Battle.locked_by_transition then
        player_lock(false)
    end
    Battle.locked_by_transition = false
end

--- Leaves the transition to a battle that couldn't start, as if it had been escaped.
--
-- The engine has already gone back to where the player was.
Battle.cancel = function()
    print("The battle " .. tostring(Battle.pending_id) .. " can't be loaded: skipping it.")
    Battle.end_countdown()
    Battle.won = false
    Battle.escaped = false
    Battle.result = 0
    release_player()
    -- A battle started by the scripts of the world map: they go on. As escaped, so a weapon that is
    -- still there doesn't start the same battle at once.
    if WorldEvents then WorldEvents.battle_ended(false, true) end
end

--- Ends a battle.
Battle.finish = function()
    Battle.end_countdown()
    battle_manager:end_battle()
    release_player()
    -- Not "request_end_sync": this can be called from the battle tick, which can't yield.
    script:request(Script.UI, "BattleUi", "hide", 0)
    -- A battle started by the scripts of the world map: they go on.
    if WorldEvents then WorldEvents.battle_ended(Battle.won, Battle.escaped) end
    return 0
end


Battle.init = function()
    EntityContainer.BattleLogic = Battle.logic_script
    entity_manager:add_entity_script( "BattleLogic" )



    -- load players
    EntityContainer.Cloud = Characters.Cloud
    entity_manager:add_entity( "Cloud", "models/ffvii/battle/units/first_ray.mesh", 0, 2, 0, 0 -1)



    -- init timer with start value
    EntityContainer.BattleLogic.game_timer = timer:get_game_time_total()



    -- init battle speed calculated from menu settings
    EntityContainer.BattleLogic.battle_speed = 65536 / ( ( ( MenuSettings.battle_speed * 480 / 256 ) + 120 ) * 2 )



    local party_speed = 0
    for key, value in pairs( EntityContainer ) do
        if value.unit_type == Battle.Type.ALLY then
            EntityContainer.BattleLogic.ally_number = EntityContainer.BattleLogic.ally_number + 1

            party_speed = party_speed + value.dexterity
            value.speed = value.dexterity + 50
        elseif value.unit_type == Battle.Type.ENEMY then
            EntityContainer.BattleLogic.enemy_number = EntityContainer.BattleLogic.enemy_number + 1
        end
    end

    print( "ally_number = " .. tostring( EntityContainer.BattleLogic.ally_number ) )
    print( "enemy_number = " .. tostring( EntityContainer.BattleLogic.enemy_number ) )

    if EntityContainer.BattleLogic.ally_number > 0 then
        party_speed = ( party_speed - 1 + EntityContainer.BattleLogic.ally_number ) / EntityContainer.BattleLogic.ally_number + 50;

        for key, value in pairs( EntityContainer ) do
            if value.unit_type ~= Battle.Type.LOGIC then
                value.battle_speed = EntityContainer.BattleLogic.battle_speed * value.speed / party_speed
                value.battle_speed = value.battle_speed * 2 -- normal speed (initial value calculated for slow)
            end
        end
    end
end



Battle.run_command = function( self, command )
    print( "Command: attack = \"" .. command.attack.name .. "\", target = \"" .. tostring( command.target[ 1 ] ) .. "\"" )



    -- todo a lot of preparation



    EntityContainer.BattleLogic.temp_data.attacker = command.self
    EntityContainer.BattleLogic.temp_data.attack = command.attack
    EntityContainer.BattleLogic.temp_data.target = command.target



    -- todo a lot of preparation



    if command.action == Battle.Action.MONSTER_ACTION then
        -- todo action_type_07
        -- todo action_type_0C
        Battle.calculate_and_apply_damage()   -- action_type_09
    end
end



-- action_type_09
Battle.calculate_and_apply_damage = function()
    -- todo mp check
    -- todo a lot of fuctions



    Battle.set_base_damage()



    -- todo a lot of fuctions



    -- attack every unit in target
    for key, value in pairs( EntityContainer.BattleLogic.temp_data.target ) do
        Battle.main_damage_calculation( value )
    end



    -- todo a lot of functions
end



Battle.set_base_damage = function()
    -- todo force physical attack settings in physical formula
    -- todo use special settings for special attacks
    -- todo use another base damage for magic attack



    EntityContainer.BattleLogic.temp_data.base_damage = EntityContainer.BattleLogic.temp_data.attacker.physical_power



    -- todo apply damage modifier
end



Battle.main_damage_calculation = function( target )
    -- todo a lot of fuctions



    Battle.calculate_target_stats( target )



    -- todo a lot of fuctions



    Battle.damage_formula_run()



    -- todo a lot of fuctions
end



Battle.calculate_target_stats = function( target )
    -- todo a lot of initialization
    -- todo a lot of initialization
    -- todo defense check and modification



    EntityContainer.BattleLogic.temp_data.calculated_defense = target.physical_defense



    -- todo a lot of initialization



    if EntityContainer.BattleLogic.temp_data.calculated_defense > 512 then
        EntityContainer.BattleLogic.temp_data.calculated_defense = 512
    end



    -- todo sadness check
end



Battle.damage_formula_run = function()
    -- run high formula
    if EntityContainer.BattleLogic.temp_data.attack.hit_chance_formula == Battle.AttackHitChance.PhysicalCritical then
        Battle.HighFormula.Physical()
        Battle.HighFormula.Critical()
    end



    -- run low formula
    if EntityContainer.BattleLogic.temp_data.attack.power_modifier ~= 0 then



        -- todo add additional conditions for special attacks (A0 = 0;funca8e84;)



        if EntityContainer.BattleLogic.temp_data.attack.damage_formula == Battle.Damage.Physical then
            Battle.LowFormula.Physical()
        end



        -- todo add additional conditions for special attacks (A0 = 1;funca8e84;)
    end
end



Battle.HighFormula = {}



Battle.HighFormula.Physical = function()
    -- todo add physical hit
end



Battle.HighFormula.Critical = function()
    -- todo add critical hit
end



Battle.LowFormula = {}



Battle.LowFormula.Physical = function()
    local damage = EntityContainer.BattleLogic.temp_data.base_damage
    -- calculate base damage
    damage = damage + ( ( EntityContainer.BattleLogic.temp_data.attacker.level + damage ) / 32 ) * ( ( EntityContainer.BattleLogic.temp_data.attacker.level * damage ) / 32 )
    -- apply attack data power
    damage = damage * EntityContainer.BattleLogic.temp_data.attack.power
    -- apply defense
    damage = damage * ( 512 - EntityContainer.BattleLogic.temp_data.calculated_defense ) / 512



    -- todo add always critical check
    -- todo critical damage
    -- todo berserk modificator
    -- todo back row modificator
    -- todo target defend
    -- todo attack from back
    -- todo a lot of status modifiers



    damage = Battle.add_random_modifier_and_zero_check( damage )

    EntityContainer.BattleLogic.temp_data.calculated_damage = damage

    print( "Command: damage = \"" .. damage .. "\"." )
end



Battle.add_random_modifier_and_zero_check = function( damage )
    local random_damage = damage * ( 15 + math.random() ) / 16;

    if random_damage == 0 then
        random_damage = 1
    end

    return random_damage
end

--- Opcodes of the world map scripts that deal with battles.
SetBattleLock = function(locked)
    world_map_module:set_encounters_locked(locked ~= 0)
end

TriggerBattle = function(id)
    Encounter.start(id)
end
