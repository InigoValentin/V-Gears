if UiContainer == nil then UiContainer = {} end

--- Animation settings used in battle.
--
-- Battle models have animations named XX_NN (XX are the first two letters of the model name, NN a
-- two digit number). A model also has numbered animation scripts (generated in
-- game/battle/scripts/) that chain animations, mark the moment an attack hits and so on. Attacks,
-- hurt reactions and deaths play one of those scripts.
--
-- Enemies attacks use the script number set in the enemy data. The scripts for the other
-- reactions are set here. Player models share the layout of their scripts, and can be overridden
-- by model name (like "rt_cloud") in `models`.
BattleAnimations = {
    enemy = {hurt_script = 1},
    -- Script 12 is the victory pose, 5 and 6 are hurt reactions, 7 is the fall to the floor (animation
    -- 18, the root height goes from 673 to 58), 13 and 14 are the run away.
    player = {attack_script = 20, hurt_script = 5, death_script = 7, victory_script = 12, escape_script = 13,
        -- Script 29 (17 and 30 are the same): ready the weapon, incantation and release.
        magic_script = 29,
        -- Script 44 (45 is the same): ready, hit mark and the throwing animation 21, shared by all the party.
        throw_script = 44,
        -- Script 32 (33 is the same with animation 10 instead of 9): the pose of the commands that don't hit
        -- (Manipulate). The hit lands when it ends.
        manip_script = 32,
        -- Script 30 is the same as 29 with the pink aura of the enemy skills.
        eskill_script = 30},
    models = {},
}

--- Music of the battles, by the names of the music index.
--
-- `battle` is the music of normal battles and `victory` the fanfare played once when a battle is won.
-- The music of the battles of a field can be changed by its scripts, with the BMUSC opcode.
-- Setting `next` makes the next battle use that track only.
BattleMusic = {
    battle = "bat",
    boss = "chu",
    victory = "fanfare",
    next = nil,
}

--- Status effects.
--
-- Status IDs are the bit positions of the original game, as stored in the attack and enemy data.
BattleStatus = {
    DEATH = 0, NEAR_DEATH = 1, SLEEP = 2, POISON = 3, SADNESS = 4, FURY = 5, CONFUSION = 6,
    SILENCE = 7, HASTE = 8, SLOW = 9, STOP = 10, FROG = 11, SMALL = 12, SLOW_NUMB = 13,
    PETRIFY = 14, REGEN = 15, BARRIER = 16, M_BARRIER = 17, REFLECT = 18, DUAL = 19, SHIELD = 20,
    D_SENTENCE = 21, MANIPULATE = 22, BERSERK = 23, PEERLESS = 24, PARALYSIS = 25, DARKNESS = 26,
    LUCKY_GIRL = 30, IMPRISONED = 31,
}

BattleStatus.NAME = {
    [0] = "Death", "Near-death", "Sleep", "Poison", "Sadness", "Fury", "Confusion", "Silence",
    "Haste", "Slow", "Stop", "Frog", "Small", "Slow-numb", "Petrify", "Regen", "Barrier",
    "M.Barrier", "Reflect", "Dual", "Shield", "D.Sentence", "Manipulate", "Berserk", "Peerless",
    "Paralysis", "Darkness",
}
BattleStatus.NAME[BattleStatus.IMPRISONED] = "Imprisoned"

--- Time units each timed status lasts (the table of ff7.exe at 0x7ad3e0). The other statuses last until they
-- are cured, the character is KO'd or the battle ends. How long a unit is depends on the battle speed and on
-- haste and slow, see {@see get_status_speed}.
BattleStatus.UNITS = {
    [BattleStatus.STOP] = 30, [BattleStatus.PARALYSIS] = 20, [BattleStatus.D_SENTENCE] = 60,
    [BattleStatus.SLOW_NUMB] = 30, [BattleStatus.BARRIER] = 127, [BattleStatus.M_BARRIER] = 127,
    [BattleStatus.SLEEP] = 100, [BattleStatus.REGEN] = 127, [BattleStatus.SHIELD] = 64, [BattleStatus.PEERLESS] = 64,
}

--- Statuses that stop the ATB, so the combatant can't act.
BattleStatus.FROZEN = {
    [BattleStatus.SLEEP] = true, [BattleStatus.STOP] = true, [BattleStatus.PETRIFY] = true,
    [BattleStatus.PARALYSIS] = true, [BattleStatus.IMPRISONED] = true,
}

--- Kinds of imprisonment. In an attack that imprisons, the bits of Death and Near-death are not statuses: they
-- are the kind (ff7.exe, 0x5ca6d6). The game keeps one kind for the whole battle.
--
-- With PYRAMID and ARM the member is stopped and counts as down. In the WATER bubble it is paralyzed, loses HP
-- as fast as Regen restores it and doesn't count as down (ff7.exe, 0x433932, 0x4340b9 and 0x432c9a).
BattleStatus.TRAP = {PYRAMID = 0, WATER = 1, ARM = 3}

--- Statuses that each status removes when it is inflicted (ff7.exe: the pair of the table at 0x7ad628 for Haste
-- and Slow, and the gain of Petrify at 0x433fe0). Fury and Sadness are handled with their items.
BattleStatus.REMOVES = {
    [BattleStatus.HASTE] = {BattleStatus.SLOW}, [BattleStatus.SLOW] = {BattleStatus.HASTE},
    [BattleStatus.PETRIFY] = {BattleStatus.SLEEP, BattleStatus.POISON, BattleStatus.CONFUSION, BattleStatus.REGEN},
}

--- Seconds between the damage or healing of poison and regen.
BattleStatus.TICK = 3

--- Fraction of the maximum HP lost by poison and recovered by regen on each tick.
BattleStatus.POISON_FRACTION = 1 / 32
BattleStatus.REGEN_FRACTION = 1 / 16

--- Playback speed of battle animations.
--
-- Animations are converted at 30 frames per second, but battle animations were designed to be
-- slower. 1 is the converted speed, 0.5 is half of it. It can be changed during a battle with
-- the keys Z (slower) and X (faster).
BattleAnimations.SPEED = 0.4

--- Seconds an action lasts when the animation to play is unknown.
BattleAnimations.DEFAULT_ACTION_TIME = 0.6

--- Distance, in battle units, party members run when escaping from a battle.
BattleAnimations.ESCAPE_DISTANCE = 40

--- Seconds an enemy without a death effect takes to disappear after dying.
BattleAnimations.ENEMY_DEATH_TIME = 0.5

--- Shortest time, in seconds, a single frame animation is shown.
BattleAnimations.MIN_FRAME_TIME = 0.1

--- Speed, in battle units per second, at which combatants run to their targets and back.
BattleAnimations.RUN_SPEED = 12

--- Distances in the scripts are in original game units. This is the divisor to turn them into
-- battle units (the same one the installer uses for model coordinates).
BattleAnimations.DISTANCE_DIVISOR = 255

--- Cache of the animation scripts read from the files, by model name.
BattleAnimations.script_cache = {}

--- Reads the animation scripts of a model.
--
-- The generated files can't be run (some have jumps to missing labels), so they are read as text.
-- @param model Model name, without extension (like "aq_mp").
-- @return A table indexed by script number, each a list of steps: {type = "anim", number = N} for
-- animations to play, {type = "hit"} where the attack lands. Empty if the file can't be read.
BattleAnimations.die_scripts = {}

BattleAnimations.get_scripts = function(model)
    if BattleAnimations.script_cache[model] ~= nil then return BattleAnimations.script_cache[model] end
    local scripts = {}
    local file = io.open("./game/battle/scripts/" .. model .. ".lua", "r")
    if file == nil then
        print("No animation scripts found for model " .. model)
    else
        local text = file:read("*a")
        file:close()
        for number, body in text:gmatch("%.script(%d+) = function%(%)(.-)\nend") do
            local steps = {}
            -- Tifa's limits hit where they start their effects (opcode 9D, which is only left as a comment).
            body = body:gsub("%-%- Not decompiled opcode, parameters: (%d+) %-%- 0x9D", "limit_hit(%1)")
            -- Some models (Tifa, many enemies) only mark where the damage is shown, not where the attack hits.
            local mark = (body:find("execute_attack", 1, true) or body:find("limit_hit", 1, true))
              and "execute_attack" or "execute_damage"
            for fn, args in body:gmatch("([%w_]+)%(([^)]*)%)") do
                if fn == "play_animation" and tonumber(args) ~= nil then
                    table.insert(steps, {type = "anim", number = tonumber(args)})
                elseif fn == mark or fn == "limit_hit" then
                    table.insert(steps, {type = "hit"})
                elseif fn == "move_to_target" then
                    -- Arguments: distance to stop from the target, unknown, unknown.
                    table.insert(steps, {type = "move", distance = tonumber(args:match("^%s*(-?%d+)")) or 0})
                elseif fn == "return_position" then
                    table.insert(steps, {type = "return"})
                elseif fn == "set_wait" and tonumber(args) ~= nil then
                    table.insert(steps, {type = "wait", frames = tonumber(args)})
                elseif fn == "show_action_name" then
                    -- The name of the attack goes in the bar at this point of the script (opcode 0xEA).
                    table.insert(steps, {type = "name"})
                elseif fn == "exectute_aditional_effect" then
                    table.insert(steps, {type = "effect"})
                elseif (fn == "set_camera" or fn == "set_formation_camera") and tonumber(args) ~= nil
                  -- Some models have scripts that are not real ones (they don't end).
                  and body:find("return 0", 1, true) then
                    table.insert(steps, {type = fn == "set_camera" and "camera" or "view", number = tonumber(args)})
                end
                -- TODO: set_direction, effects, sounds...
            end
            scripts[tonumber(number)] = steps
            -- Opcode 0xF6: the death effect of the model starts here if the combatant is dead (the scripts that
            -- don't have it, as the ones that Air Buster uses to die, don't start the effect).
            if body:find("play_die_if_dead", 1, true) then
                BattleAnimations.die_scripts[model] = BattleAnimations.die_scripts[model] or {}
                BattleAnimations.die_scripts[model][tonumber(number)] = true
            end
        end
    end
    BattleAnimations.script_cache[model] = scripts
    return scripts
end

--- Tells if an animation script starts the death effect of the model when the combatant is dead.
--
-- @param model Name of the model.
-- @param number Number of the script.
-- @return False only if the script is known and doesn't have the opcode.
BattleAnimations.script_starts_death = function(model, number)
    if number == nil or number < 0 then return true end
    local scripts = BattleAnimations.get_scripts(model)
    if scripts[number] == nil then return true end
    return BattleAnimations.die_scripts[model] ~= nil and BattleAnimations.die_scripts[model][number] == true
end

--- Switches of the battle debug keys (see DebugKeys.cpp). They last for the current battle.
BattleDebug = {
    --- The party loses no HP.
    invulnerable = false,
    --- Everything the party does to HP and MP is DEBUG_MAX_DAMAGE.
    max_damage = false,
}

local DEBUG_MAX_DAMAGE = 9999

--- The amount of the damage (positive) or healing (negative) of a party member, with the 9999 mode
-- of the debug keys.
local function debug_party_amount(amount)
    if not BattleDebug.max_damage or amount == 0 then return amount end
    return amount > 0 and DEBUG_MAX_DAMAGE or -DEBUG_MAX_DAMAGE
end

--- The battle UI
--
-- Controls the battle UI and the battle flow
-- TODO: Merge this code into Battle
UiContainer.BattleUi = {

    --- Party members
    --
    --
    party = {},

    --- Enemies
    enemies = {},

    --- Battle action queue.
    --
    -- Every battle action gets added to the end of this queue, and the actions are executed in
    -- order. ff7.exe does not sort the queue (its ring buffer at 0x99c420 is only appended to), so
    -- there are no priorities. The exception is the counterattacks of enemies, which go to the
    -- front: see {@see ai_action}. Actions for enemies and allies are stored here.
    action_queue = {},

    -- The formations and the AI scripts keep three flags of each enemy, as ff7.exe does in the flags of
    -- its combatants (0x99c790): "shown" (bit 0), "targetable" (bit 3) and "active" (bit 4). An enemy
    -- without a flag has it set. Some enemies are in the formation without any of them, and the scripts
    -- bring them in later.

    --- Checks if a combatant can be targeted. Dead ones can, by what revives.
    --
    -- Party members always can, unless a script says otherwise (what grabs one does).
    is_targetable = function(self, side, index)
        if side == Battle.TargetGroup.PARTY then
            local member = self.party[index]
            if member ~= nil and member.absent then return false end
            if member ~= nil and member.dead ~= true and self.trap_kind == BattleStatus.TRAP.PYRAMID
              and self:has_status(side, index, BattleStatus.IMPRISONED) then
                -- The ones in a Pyramid are out of reach.
                return false
            end
            return member == nil or member.dead == true or member.targetable ~= false
        end
        local enemy = self.enemies[index]
        return enemy ~= nil and (enemy.dead == true or enemy.targetable ~= false)
    end,

    --- Checks if an enemy is still fighting: not defeated, and targetable or active (ff7.exe,
    -- 0x432efb). The battle is won when there are none.
    --
    -- An active enemy that has never been targetable during the battle doesn't count once any other
    -- has been. Some formations have one that never is (a form of Lost Number that is not used),
    -- which would make the battle endless. This is not taken from the original.
    is_in_battle = function(self, index)
        local enemy = self.enemies[index]
        -- One that is dead but has not done its final attack yet is still in the battle.
        if enemy.final_wait then return true end
        if self:is_defeated(index) then return false end
        if enemy.targetable ~= false then return true end
        if enemy.active == false then return false end
        if enemy.was_targetable then return true end
        for _, other in ipairs(self.enemies) do
            if other.was_targetable or other.targetable ~= false then return false end
        end
        return true
    end,

    --- Sets whether an enemy can be targeted.
    set_enemy_targetable = function(self, enemy, targetable)
        enemy.targetable = targetable
        if targetable then enemy.was_targetable = true end
    end,

    --- Shows or hides the model of an enemy, following its flags.
    update_enemy_visibility = function(self, index)
        local enemy = self.enemies[index]
        battle_manager:set_enemy_visible(index - 1, enemy.shown ~= false and not enemy.hidden and not enemy.pyramid_waiting)
    end,

    --- Indexes in {@see enemies} of the living enemies shown in the target window.
    --
    -- Dead enemies can't be targeted. Refreshed every time the target window opens.
    target_enemies = {},

    --- Refreshes the list of enemies that can be targeted.
    refresh_target_enemies = function(self)
        self.target_enemies = {}
        for i = 1, #self.enemies do
            if self.enemies[i].dead == false and self:is_targetable(Battle.TargetGroup.ENEMIES, i) then
                table.insert(self.target_enemies, i)
            end
        end
    end,

    --- Results of a victory, for the results screen (see apply_rewards), until it is shown.
    results = nil,

    --- Victory poses still playing: the results are shown when they end.
    victory_poses = 0,

    --- Game time after which the results are shown, even if the victory poses haven't ended.
    victory_deadline = 0,

    --- The enemies of the next formation are about to come: {time = game time, at the earliest}.
    next_wave = nil,

    --- Arena battles won in a row, in the current chain of battles.
    arena_wins = 0,

    --- The most arena battles in a chain.
    ARENA_BATTLES = 8,

    --- Cursor of the arena question: 1 goes on to the next battle, 2 stops.
    arena_cursor = 1,

    --- Reels of the arena (ff7.exe, 0x6d9a0f): the most there can be (one between each pair of battles), the side
    -- of a symbol, the frames that the reel spins before it can be stopped, the frames of a second and the
    -- seconds that the result stays.
    ARENA_REEL_COUNT = 7,
    ARENA_CELL = 40,
    ARENA_REEL_HEIGHT = 61,
    ARENA_REEL_MIDDLE = 10,
    ARENA_REEL_WAIT = 10,
    ARENA_STEPS_PER_SECOND = 30,
    ARENA_RESULT_TIME = 1.5,

    --- The run of the arena in progress: the set of reels, the symbols that came up and the points. Nil if none.
    arena_run = nil,

    --- What the enemies of the formations that are over have given: {gil, exp, ap, items}. The
    -- battles that follow another one have a single results screen, at the end.
    carried = nil,

    --- Seconds between the last death of a formation and the arrival of the next one.
    NEXT_WAVE_DELAY = 1,

    --- Windows that holding EXTRA hides: the ones with cursors, and the pointer of the target. The help bar,
    -- the windows of the party, the messages and the countdown stay.
    HIDEABLE_MENUS = {
        "BattleUi.Container.Bottom.Commands", "BattleUi.Container.Bottom.Change", "BattleUi.Container.Bottom.Defend",
        "BattleUi.Container.Bottom.Coin", "BattleUi.Container.Bottom.List", "BattleUi.Container.Bottom.Target",
        "BattleFx.Pointer",
    },

    --- Indicates that the menus are hidden because EXTRA is held.
    menus_hidden = false,

    --- Visibility of each of HIDEABLE_MENUS when they were hidden, to show them as they were.
    hidden_menus = {},

    --- Most seconds that the results wait for the victory poses to end.
    VICTORY_POSE_MAX_TIME = 8,

    --- Animation scripts being played, by combatant.
    animation_queues = {},

    --- The action being executed. Nil if none.
    current_action = nil,

    --- Entities to hide when their death animation ends: {entity name, side, index, time}.
    pending_hides = {},

    --- Attack data already read, by attack ID.
    attack_cache = {},

    --- Rows of the list window, see {@see build_list_rows}: {entries = {...}, tag = text}.
    list_entries = {},

    --- Item, spell or summon selected to be used.
    selected_item = nil,
    selected_summon = nil,
    selected_links = nil,
    selected_limit = nil,
    selected_throw = nil,
    selected_coin = nil,

    --- Data of the basic physical attack ("Attack" command).
    --
    -- Party members use {@see get_weapon_attack} instead.
    basic_attack = {
        id = -1, name = "Attack", mp = 0,
        damage = {formula = 1, modifier = 1, power = 16, accuracy = 1},
        target = {}, effects = {}, elements = {}, animation = {},
    },

    --- Determines if an action is being executed.
    action_executing = false,

    --- Last time (game time) L1 and R1 were pressed, to detect that both are being held.
    escape_seen = {},

    --- Party members that have turned their back to the enemies while trying to escape, by
    -- party index: {rotation = original rotation, animation = run animation, next_time = ...}.
    escape_pose = {},

    --- Time (in seconds) L1 and R1 have been held together.
    escape_progress = 0,

    --- Game time of the last tick, to calculate the time delta.
    last_tick_time = 0,

    --- Party ATBs are not filling (back attacks).
    party_hold = false,

    --- Enemy ATBs are not filling (preemptive attacks).
    enemy_hold = false,

    --- Game time at which the ATB hold started.
    hold_start = 0,

    --- Seconds before a held ATB starts to fill again if nobody has acted.
    HOLD_TIME = 15,

    --- Party command selection queue.
    --
    -- When a party member ATB is filled, the character is added to this queue. Command selection
    -- windows are show in this order. If a character is dismissed (triangle in PSX), the character
    -- gets moved to the end of the queue.
    command_queue = {},

    --- Run when the menu is creaded.
    --
    -- It does nothing.
    on_start = function(self)
        return 0
    end,

    --- Indicates what the current cursor is for.
    --
    -- Possible values are "wait" (no cursor), "command" (for command selection), "list" (for
    -- magic, item, summon... selection), and "target" for target selection.
    window_state = "wait", -- wait, command, list, target

    --- Current position for the cursor in the command window.
    cursor_command = 1,

    --- Last command chosen by each party member (position in the command window), by party slot.
    -- Used when the cursor memory is on.
    memory_command = {},

    --- Last position chosen by each party member in the lists (magic, summon, item), by party slot
    -- and list kind: {first = first visible entry, cursor = row of the cursor}.
    memory_list = {},

    --- Current position for the cursor in the list window.
    cursor_list = 1,

    --- Column of the cursor in the magic list, which has several spells in each row.
    cursor_col = 1,

    --- First visible item in the list window
    first_list = 1,

    --- Current horizontal position for the cursor in the target window.
    cursor_target_h = 1,

    --- Current vertical position for the cursor in the target window.
    cursor_target_v = 1,

    --- First visible enemy in the target window
    first_target = 1,

    --- ID of the character the cursor is for.
    current_character_window = -1,

    --- Indicates the currently opened menu
    --
    -- Possible values are none, magic, wmagic1, wmagic2, summon, wsummon1, wsummon2, item, witem1,
    -- witem2, eskill, throw, limit, coin.
    current_list = "none",

    --- Target options of the currently selected attack
    target_options = {},

    --- Target mode.
    target_type = Battle.TargetType.SINGLE,

    --- The targeted group.
    target_group = Battle.TargetGroup.ENEMIES,

    --- The targeted unit index in the targeted group.
    target_index = 1,


    --- Handles button events.
    --
    -- For the current submenu, handles directional keys, enter and escape events.
    -- @param button Game event (the directions, OK, cancel...).
    -- @param event Trigger event. Normally, "Press".
    on_button = function(self, button, event)
        if self.active == false then do return 0 end end
        if self.window_state == "gameover" then do return 0 end end
        -- While the menus are hidden (EXTRA held) they can't be used, but the party can still run away.
        if self.menus_hidden and button ~= Config.ACTIONS.L1 and button ~= Config.ACTIONS.R1 then return 0 end
        -- SELECT shows and hides the help bar, and it stays that way in the next battles.
        if button == Config.ACTIONS.SELECT then
            if event == "Press" then
                self.help_visible = self.help_visible == false
                ui_manager:get_widget("BattleUi.Container.Help"):set_visible(self.help_visible)
            end
            do return 0 end
        end
        -- The results screen handles its own buttons.
        if self.window_state == "victory" or self.window_state == "results" then return 0 end
        -- Escape: L1 and R1 must be held together. Release events are not received, so
        -- the key repeat events are used to know if they are still held.
        if button == Config.ACTIONS.L1 or button == Config.ACTIONS.R1 then
            self.escape_seen[button] = timer:get_game_time_total()
        end
        -- Handle command cursors
        if self.window_state == "command" then
            local command_count = #self:get_command_list(self.current_character_window)
            local cursor = ui_manager:get_widget("BattleUi.Container.Bottom.Commands.Cursor")
            if button == Config.CONTROLS.DOWN then
                if self.cursor_command < 4 then
                    -- If on the first three ones, always alow to go down to reach "Item"
                    self.cursor_command = self.cursor_command + 1
                    cursor:set_default_animation("Position" .. tostring(self.cursor_command))
                    audio_manager:play_sound("Cursor")
                elseif self.cursor_command % 4 == 0 then
                    -- If on a multiple of 4, go to the top of the column
                    self.cursor_command = self.cursor_command - 3
                    cursor:set_default_animation("Position" .. tostring(self.cursor_command))
                    audio_manager:play_sound("Cursor")
                elseif command_count > self.cursor_command then
                    -- If there is a command below, allow one position down.
                    self.cursor_command = self.cursor_command + 1
                    cursor:set_default_animation("Position" .. tostring(self.cursor_command))
                    audio_manager:play_sound("Cursor")
                else
                    -- Back to the first row
                    self.cursor_command = 4 * math.floor(self.cursor_command / 4) + 1
                    cursor:set_default_animation("Position" .. tostring(self.cursor_command))
                    audio_manager:play_sound("Cursor")
                end
            elseif button == Config.CONTROLS.UP then
                if self.cursor_command == 1 then
                    -- If on "Attack, always go to item
                    self.cursor_command = 4
                    cursor:set_default_animation("Position" .. tostring(self.cursor_command))
                    audio_manager:play_sound("Cursor")
                elseif self.cursor_command > 1 and self.cursor_command < 5 then
                    -- If on the second, third, or fourth, always alwow to go down to
                    -- reach "Attack" from "Item"
                    self.cursor_command = self.cursor_command - 1
                    cursor:set_default_animation("Position" .. tostring(self.cursor_command))
                    audio_manager:play_sound("Cursor")
                elseif self.cursor_command % 4 == 1 and command_count > self.cursor_command then
                    -- If on the first row, go to the last where there is a command
                    self.cursor_command = self.cursor_command + 3
                    while self.cursor_command > command_count do self.cursor_command = self.cursor_command - 1 end
                    cursor:set_default_animation("Position" .. tostring(self.cursor_command))
                    audio_manager:play_sound("Cursor")
                else
                    -- Else, always allow to go one up.
                    self.cursor_command = self.cursor_command - 1
                    cursor:set_default_animation("Position" .. tostring(self.cursor_command))
                    audio_manager:play_sound("Cursor")
                end
            elseif button == Config.CONTROLS.LEFT then
                if self.cursor_command > 4 then
                    self.cursor_command = self.cursor_command - 4
                    cursor:set_default_animation("Position" .. tostring(self.cursor_command))
                    audio_manager:play_sound("Cursor")
                else
                    -- Left of the first column is the Change window.
                    self:open_side_window("change")
                end
            elseif button == Config.CONTROLS.RIGHT then
                if self.cursor_command + 4 <= command_count then
                    self.cursor_command = self.cursor_command + 4
                    cursor:set_default_animation("Position" .. tostring(self.cursor_command))
                    audio_manager:play_sound("Cursor")
                else
                    -- Right of the last column is the Defend window.
                    self:open_side_window("defend")
                end
            elseif button == Config.ACTIONS.CANCEL then
                -- Push the current character to the end of the command queue, and show the first.
                local new_queue = {}
                for i = 1, #self.command_queue do
                    if self.command_queue[i + 1] ~= nil then table.insert(new_queue, self.command_queue[i + 1]) end
                end
                table.insert(new_queue, self.command_queue[1])
                self.command_queue = new_queue
                audio_manager:play_sound("Cursor")
                self:show_commands(self.command_queue[1])
            elseif button == Config.ACTIONS.CONFIRM and self.party[self.current_character_window].manip_commands ~= nil
              and self:has_status(Battle.TargetGroup.PARTY, self.current_character_window, BattleStatus.FROG) then
                audio_manager:play_sound("Error")
            elseif button == Config.ACTIONS.CONFIRM and self.party[self.current_character_window].manip_commands ~= nil then
                -- The commands are the attacks of the manipulated enemy.
                self:select_manip_attack(self.cursor_command)
            elseif button == Config.ACTIONS.CONFIRM then
                self.memory_command[self.current_character_window] = self.cursor_command
                -- Check if a menu must be shown
                local cmd = Game.Commands[self.party[self.current_character_window].command[self.cursor_command]]
                if cmd == nil then
                    print("DEBUG: no command at the cursor " .. tostring(self.cursor_command) .. " of " .. tostring(self.current_character_window))
                    return 0
                end
                local command_id = self.party[self.current_character_window].command[self.cursor_command]
                if self:is_frog_blocked(self.current_character_window, command_id) then
                    audio_manager:play_sound("Error")
                    return 0
                end
                if command_id == self.MANIP_COMMAND and self.party[self.current_character_window].manipulating ~= nil then
                    -- Nobody can manipulate an enemy while manipulating another one.
                    audio_manager:play_sound("Error")
                    return 0
                end
                if cmd.menu == Battle.Menu.NONE and not self.ENEMY_COMMANDS[command_id] then
                    if not self:queue_direct_command(self.party[self.current_character_window].command[self.cursor_command]) then
                        print("DIRECT COMMAND")
                    end
                elseif cmd.menu == Battle.Menu.COIN then
                    self:open_coin_window()
                elseif cmd.menu == Battle.Menu.TARGET or self.ENEMY_COMMANDS[command_id] then
                    audio_manager:play_sound("Cursor")
                    self:select_command_target(self.party[self.current_character_window].command[self.cursor_command])
                elseif self.SILENCED_COMMANDS[command_id] and self:has_status(Battle.TargetGroup.PARTY, self.current_character_window, BattleStatus.SILENCE) then
                    -- Silenced characters can't cast, summon nor use enemy skills.
                    audio_manager:play_sound("Error")
                else
                    self.selected_command = self.party[self.current_character_window].command[self.cursor_command]
                    self.w_first = nil
                    self:show_list(cmd.menu)
                end
            end
        elseif self.window_state == "tifa_reels" then
            if button == Config.ACTIONS.CONFIRM and self.tifa_reels ~= nil and self:press_tifa_reels(self.tifa_reels) then
                audio_manager:play_sound("Cursor")
            end
        elseif self.window_state == "arena" then
            self:handle_arena_button(button)
        elseif self.window_state == "arena_reels" then
            -- There is no way back: the press stops the reel.
            if button == Config.ACTIONS.CONFIRM and self:press_arena_reels() then audio_manager:play_sound("Cursor") end
        elseif self.window_state == "slots" then
            -- There is no way back: each press stops a reel.
            if button == Config.ACTIONS.CONFIRM and self.reels ~= nil and self:press_reels(self.reels) then
                audio_manager:play_sound("Cursor")
            end
        -- Coin: the amount of gil is chosen with the directions.
        elseif self.window_state == "coin" then
            self:handle_coin_button(button)
        -- Change (on the left of the commands) and Defend (on the right) have a window with one option.
        elseif self.window_state == "change" or self.window_state == "defend" then
            local kind = self.window_state
            if button == Config.ACTIONS.CANCEL or (kind == "change" and button == Config.CONTROLS.RIGHT)
              or (kind == "defend" and button == Config.CONTROLS.LEFT) then
                audio_manager:play_sound("Cursor")
                self:close_side_window()
            elseif button == Config.ACTIONS.CONFIRM then
                audio_manager:play_sound("Cursor")
                self:queue_side_command(kind == "change" and 18 or 19)
            end
        -- Handle menu list cursor
        elseif self.window_state == "list" then
            local total = #self.list_entries
            local cursor = ui_manager:get_widget("BattleUi.Container.Bottom.List.Cursor")
            if button == Config.ACTIONS.CANCEL then
                audio_manager:play_sound("Cursor")
                self:close_list()
            elseif button == Config.CONTROLS.DOWN then
                if total <=  self.cursor_list + self.first_list - 1 then do return 0 end end
                if self.cursor_list < 4 then
                    -- Move cursor down
                    audio_manager:play_sound("Cursor")
                    self.cursor_list = self.cursor_list + 1
                else
                    -- Scroll down
                    audio_manager:play_sound("Cursor")
                    self.first_list = self.first_list + 1
                    self:repopulate_list()
                end
                self:update_list_cursor()
            elseif button == Config.CONTROLS.UP then
                if self.cursor_list == 1 and self.first_list == 1 then do return 0 end end
                if self.cursor_list > 1 then
                    -- Move cursor up
                    audio_manager:play_sound("Cursor")
                    self.cursor_list = self.cursor_list - 1
                else
                    -- Scroll up
                    audio_manager:play_sound("Cursor")
                    self.first_list = self.first_list - 1
                    self:repopulate_list()
                end
                self:update_list_cursor()
            elseif button == Config.CONTROLS.LEFT or button == Config.CONTROLS.RIGHT then
                -- The rows of the magic list have several spells.
                local row = self.list_entries[self.cursor_list + self.first_list - 1]
                local column = self.cursor_col + (button == Config.CONTROLS.LEFT and -1 or 1)
                if row ~= nil and column >= 1 and column <= #row.entries then
                    audio_manager:play_sound("Cursor")
                    self.cursor_col = column
                    self:update_list_cursor()
                end
            elseif button == Config.ACTIONS.CONFIRM then
                audio_manager:play_sound("Cursor")
                self:select_target()
            end
        elseif self.window_state == "target" then
            if button == Config.ACTIONS.CANCEL then
                audio_manager:play_sound("Cursor")
                self:close_target()
            elseif button == Config.CONTROLS.UP then
                if self.cursor_target_h == 2 then
                    -- Allies cursor, never scroll. Go un up or to the bottom
                    self.cursor_target_v = self.cursor_target_v - 1
                    if self.cursor_target_v == 0 then self.cursor_target_v = #self.party end
                    audio_manager:play_sound("Cursor")
                    self:populate_target_list()
                else
                    -- Cursor on the left. Can be enemies or allies, depends on the options.
                    if self.target_options.fixed_row == 1 and self.target_options.default_enemy == 0 then
                        -- Allies
                        self.cursor_target_v = self.cursor_target_v - 1
                        if self.cursor_target_v == 0 then self.cursor_target_v = #self.party end
                        audio_manager:play_sound("Cursor")
                        self:populate_target_list()
                    else
                        -- Enemies
                        if #self.target_enemies > 4 then
                            if self.cursor_target_v == 1 then
                                if self.first_target == 1 then
                                    -- Scroll to the bottom, set  cursor in last
                                    self.first_target = #self.target_enemies - 3
                                    self.cursor_target_v = 4
                                    audio_manager:play_sound("Cursor")
                                    self:populate_target_list()
                                else
                                    self.first_target = self.first_target - 1
                                    audio_manager:play_sound("Cursor")
                                    self:populate_target_list()
                                end
                            else
                                self.cursor_target_v = self.cursor_target_v - 1
                                audio_manager:play_sound("Cursor")
                                self:populate_target_list()
                            end
                        else
                            self.cursor_target_v = self.cursor_target_v - 1
                            if self.cursor_target_v == 0 then self.cursor_target_v = #self.target_enemies end
                            audio_manager:play_sound("Cursor")
                            self:populate_target_list()
                        end
                    end
                end
            elseif button == Config.CONTROLS.DOWN then
                if self.cursor_target_h == 2 then
                    -- Allies cursor, never scroll. Go un up or to the bottom
                    self.cursor_target_v = self.cursor_target_v + 1
                    if self.cursor_target_v > #self.party then self.cursor_target_v = 1 end
                    audio_manager:play_sound("Cursor")
                    self:populate_target_list()
                else
                    -- Cursor on the left. Can be enemies or allies, depends on the options.
                    if self.target_options.fixed_row == 1 and self.target_options.default_enemy == 0 then
                        -- Allies
                        self.cursor_target_v = self.cursor_target_v + 1
                        if self.cursor_target_v > #self.party then self.cursor_target_v = 1 end
                        audio_manager:play_sound("Cursor")
                        self:populate_target_list()
                    else
                        -- Enemies
                        if #self.target_enemies > 4 then
                            if self.cursor_target_v == 4 then
                                if self.first_target + 3 >= #self.target_enemies then
                                    -- Scroll to the top, set  cursor in first
                                    self.first_target = 1
                                    self.cursor_target_v = 1
                                    audio_manager:play_sound("Cursor")
                                    self:populate_target_list()
                                else
                                    self.first_target = self.first_target + 1
                                    audio_manager:play_sound("Cursor")
                                    self:populate_target_list()
                                end
                            else
                                self.cursor_target_v = self.cursor_target_v + 1
                                audio_manager:play_sound("Cursor")
                                self:populate_target_list()
                            end
                        else
                            self.cursor_target_v = self.cursor_target_v + 1
                            if self.cursor_target_v > #self.target_enemies then self.cursor_target_v = 1 end
                            audio_manager:play_sound("Cursor")
                            self:populate_target_list()
                        end
                    end
                end
            elseif button == Config.CONTROLS.LEFT then
                if self.target_options.fixed_row == 0 and self.target_options.toggle_multiple == 0 then
                    -- If both rows are present and multiple toggling is not available...
                    if self.cursor_target_h == 2 then
                        -- and the cursor is in the second column, go to the fisrt. Also, move the
                        --cursor up until a valid enemy is pointed.
                        self.cursor_target_h = 1
                        while self.cursor_target_v + self.first_target - 1 > #self.target_enemies do self.cursor_target_v = self.cursor_target_v - 1 end
                        audio_manager:play_sound("Cursor")
                        self:populate_target_list()
                    end
                elseif self.target_options.fixed_row == 0 and self.target_options.toggle_multiple == 1 then
                    -- If both rows are present, and multiple targets can be toggled...
                    if self.cursor_target_h == 2 and self.target_type == Battle.TargetType.GROUP then
                        -- ... and the cursor is on the rigth, with multiple targets, set to single
                        -- target
                        self.target_type = Battle.TargetType.SINGLE
                        audio_manager:play_sound("Cursor")
                        self:populate_target_list()
                    elseif self.cursor_target_h == 2 and self.target_type == Battle.TargetType.SINGLE then
                        -- ... and the cursor is on the rigth, with single targets, go to the left
                        -- target. Also, move the cursor up until a valid enemy is pointed.
                        self.cursor_target_h = 1
                        while self.cursor_target_v + self.first_target - 1 > #self.target_enemies do self.cursor_target_v = self.cursor_target_v - 1 end
                        audio_manager:play_sound("Cursor")
                        self:populate_target_list()
                    elseif self.cursor_target_h == 1 and self.target_type == Battle.TargetType.SINGLE then
                        -- ... and the cursor is on the left, with single targets, set to multiple
                        -- targets
                        self.target_type = Battle.TargetType.GROUP
                        audio_manager:play_sound("Cursor")
                        self:populate_target_list()
                    end
                elseif self.target_options.fixed_row == 1 and self.target_options.toggle_multiple == 1 then
                    -- If only one row is present and multiple can be toggled, toggle it
                    local prev_mode = self.target_type
                    if prev_mode == Battle.TargetType.GROUP then self.target_type = Battle.TargetType.SINGLE
                    elseif prev_mode == Battle.TargetType.SINGLE then self.target_type = Battle.TargetType.GROUP
                    end
                end
            elseif button == Config.CONTROLS.RIGHT then
                if self.target_options.fixed_row == 0 and self.target_options.toggle_multiple == 0 then
                    -- If both rows are present and multiple toggling is not available...
                    if self.cursor_target_h == 1 then
                        -- and the cursor is in the left column, go to the right. Also, move the
                        --cursor up until a valid party member is pointed.
                        self.cursor_target_h = 2
                        while self.cursor_target_v + self.first_target - 1 > #self.party do self.cursor_target_v = self.cursor_target_v - 1 end
                        audio_manager:play_sound("Cursor")
                        self:populate_target_list()
                    end
                elseif self.target_options.fixed_row == 0 and self.target_options.toggle_multiple == 1 then
                    -- If both rows are present, and multiple targets can be toggled...
                    if self.cursor_target_h == 1 and self.target_type == Battle.TargetType.GROUP then
                        -- ... and the cursor is on the left, on multiple target mode, set to
                        -- single target mode.
                        self.target_type = Battle.TargetType.SINGLE
                        audio_manager:play_sound("Cursor")
                        self:populate_target_list()
                    elseif self.cursor_target_h == 1 and self.target_type == Battle.TargetType.SINGLE then
                        -- ... and the cursor is on the left, on single target mode, go to the
                        -- right. Also, move the cursor up until a valid party member is pointed.
                        self.cursor_target_h = 2
                        while self.cursor_target_v + self.first_target - 1 > #self.party do self.cursor_target_v = self.cursor_target_v - 1 end
                        audio_manager:play_sound("Cursor")
                        self:populate_target_list()
                    elseif self.cursor_target_h == 2 and self.target_type == Battle.TargetType.SINGLE then
                        -- ... and the cursor is on the right, on single target mode, set to
                        -- multiple target mode.
                        self.target_type = Battle.TargetType.GROUP
                        audio_manager:play_sound("Cursor")
                        self:populate_target_list()
                    end
                elseif self.target_options.fixed_row == 1 and self.target_options.toggle_multiple == 1 then
                    -- If only one row is present and multiple can be toggled, toggle it
                    local prev_mode = self.target_type
                    if prev_mode == Battle.TargetType.GROUP then self.target_type = Battle.TargetType.SINGLE
                    elseif prev_mode == Battle.TargetType.SINGLE then self.target_type = Battle.TargetType.GROUP
                    end
                end
            elseif button == Config.ACTIONS.CONFIRM then
                -- No enemy may be left to target: the scripts can hide them all for a while.
                local on_enemies = self.cursor_target_h == 1
                if self.target_options.fixed_row == 1 then on_enemies = self.target_options.default_enemy == 1 end
                if on_enemies and #self.target_enemies == 0 then do return end end
                -- Nor a party member that is grabbed.
                if not on_enemies and self.target_type == Battle.TargetType.SINGLE
                  and not self:is_targetable(Battle.TargetGroup.PARTY, self.cursor_target_v) then do return end end
                -- Determine target type and target index
                if self.target_options.fixed_row == 1 then
                    if self.target_options.default_enemy == 1 then
                        self.target_group = Battle.TargetGroup.ENEMIES
                        if self.target_type == Battle.TargetType.SINGLE then self.target_index = self.target_enemies[self.cursor_target_v + self.first_target - 1]
                        else self.target_index = nil
                        end
                    else
                        self.target_group = Battle.TargetGroup.PARTY
                        if self.target_type == Battle.TargetType.SINGLE then self.target_index = self.cursor_target_v
                        else self.target_index = nil
                        end
                    end
                else
                    if self.cursor_target_h == 1 then
                        self.target_group = Battle.TargetGroup.ENEMIES
                        if self.target_type == Battle.TargetType.SINGLE then self.target_index = self.target_enemies[self.cursor_target_v + self.first_target - 1]
                        else self.target_index = nil
                        end
                    else
                        self.target_group = Battle.TargetGroup.PARTY
                        if self.target_type == Battle.TargetType.SINGLE then self.target_index = self.cursor_target_v
                        else self.target_index = nil
                        end
                    end
                end
                -- Add the action to the queue.
                self:queue_character_action()
            end
        end
        return 0
    end,

    --- Repopulates a list
    --
    -- Repopulates the currently shown list with the current cursor and scroll positions.
    repopulate_list = function(self)
        self:populate_list()
    end,

    --- Distance a character moves to change the row, in world units (about the size of the character).
    -- TODO: Estimated, tune it here.
    ROW_STEP = 3.0,

    --- Seconds a row change lasts.
    ROW_MOVE_TIME = 0.4,

    --- Seconds that a party member takes to turn to the enemies after a back attack.
    TURN_TIME = 0.3,

    --- Distance in front of the covered character where the one that covers stands, and seconds it takes
    -- to get there and back.
    COVER_DISTANCE = 2.5,
    COVER_MOVE_TIME = 0.25,

    --- Slides a party member to a position, replacing the slide it was doing.
    --
    -- @param index Index in the party.
    -- @param to Destination, {x, y, z}.
    -- @param duration Seconds it takes.
    slide_party = function(self, index, to, duration)
        local entity = self:get_entity(Battle.TargetGroup.PARTY, index)
        if entity == nil then return end
        for i = #self.row_moves, 1, -1 do
            if self.row_moves[i].index == index then table.remove(self.row_moves, i) end
        end
        local x, y, z = entity:get_position()
        local now = timer:get_game_time_total()
        table.insert(self.row_moves, {index = index, from = {x = x, y = y, z = z}, to = to, start = now, finish = now + duration})
    end,

    --- Slides a party member back to its place once its animations are over (the end of an animation puts
    -- the character where the animation started, which would undo the slide).
    --
    -- @param index Index in the party.
    -- @param home Place to go back to, {x, y, z}.
    return_to_place = function(self, index, home, since)
        local now = timer:get_game_time_total()
        since = since or now
        local key = tostring(Battle.TargetGroup.PARTY) .. "_" .. tostring(index)
        -- It doesn't wait more than two seconds.
        if self.animation_queues[key] ~= nil and now - since < 2 then
            table.insert(self.delayed_calls, {
                time = now + 0.05, call = function() self:return_to_place(index, home, since) end,
            })
            return
        end
        self:slide_party(index, home, self.COVER_MOVE_TIME)
    end,

    --- Animation of the defensive stance of the party. TODO: Unverified.
    DEFEND_ANIMATION = 3,

    --- Opens the window of the Change command (on the left of the commands) or of the Defend command
    -- (on the right).
    --
    -- @param kind "change" or "defend".
    open_side_window = function(self, kind)
        local name = kind == "change" and "Change" or "Defend"
        local window = ui_manager:get_widget("BattleUi.Container.Bottom." .. name)
        ui_manager:get_widget("BattleUi.Container.Bottom." .. name .. ".Text"):set_text(Game.Commands[kind == "change" and 18 or 19].name)
        -- Defend goes right after the commands.
        if kind == "defend" then window:set_x(22, self.commands_width or 120) end
        window:set_visible(true)
        ui_manager:get_widget("BattleUi.Container.Bottom.Commands.Cursor"):set_visible(false)
        audio_manager:play_sound("Cursor")
        self.window_state = kind
    end,

    --- Closes the window of Change or Defend, and goes back to the commands.
    close_side_window = function(self)
        ui_manager:get_widget("BattleUi.Container.Bottom.Change"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.Defend"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.Commands.Cursor"):set_visible(true)
        self.window_state = "command"
    end,

    --- Queues Change or Defend for the character that is choosing.
    --
    -- @param command_id 18 for Change, 19 for Defend.
    queue_side_command = function(self, command_id)
        if self:is_frog_blocked(self.current_character_window, command_id) then
            audio_manager:play_sound("Error")
            return
        end
        self.selected_command = command_id
        self.current_list = "none"
        self.selected_attack = nil
        self.selected_item = nil
        self.selected_summon = nil
        self.selected_limit = nil
        self.selected_throw = nil
        self.selected_coin = nil
        self.selected_links = nil
        self.target_type = Battle.TargetType.SINGLE
        self.target_group = Battle.TargetGroup.PARTY
        self.target_index = self.current_character_window
        self:queue_character_action()
    end,

    --- Gets the direction a party member faces to look at the enemies, as a unit vector in the ground.
    get_row_direction = function(self, x, y)
        local cx, cy, count = 0, 0, 0
        for e = 0, battle_manager:get_enemy_count() - 1 do
            local ex, ey = battle_manager:get_enemy(e):get_position()
            cx, cy, count = cx + ex, cy + ey, count + 1
        end
        if count > 0 then
            local dx, dy = cx / count - x, cy / count - y
            local length = math.sqrt(dx * dx + dy * dy)
            if length > 0.001 then return dx / length, dy / length end
        end
        -- The party is on the positive side of the ground, facing the negative one.
        return 0, y > 0 and -1 or 1
    end,

    --- Moves a party member forward or back, as the rows do.
    --
    -- @param index Index in the party.
    -- @param back True to move away from the enemies (back row), false to go towards them.
    -- @param instant True to move at once, otherwise it slides (see {@see update_row_moves}).
    -- @param on_done Function to call at the end of a slide, or nil.
    move_row = function(self, index, back, instant, on_done)
        local entity = self:get_entity(Battle.TargetGroup.PARTY, index)
        if entity == nil then
            if on_done ~= nil then on_done() end
            return
        end
        local x, y, z = entity:get_position()
        local dx, dy = self:get_row_direction(x, y)
        local sign = back and -1 or 1
        local to = {x = x + dx * self.ROW_STEP * sign, y = y + dy * self.ROW_STEP * sign, z = z}
        -- The new row is the place of the character.
        if self.party[index] ~= nil then self.party[index].home = {x = to.x, y = to.y, z = to.z} end
        if instant then
            entity:set_position(to.x, to.y, to.z)
            if on_done ~= nil then on_done() end
        else
            local now = timer:get_game_time_total()
            table.insert(self.row_moves, {
                index = index, from = {x = x, y = y, z = z}, to = to, start = now, finish = now + self.ROW_MOVE_TIME, on_done = on_done,
            })
        end
    end,

    --- Advances the slides of the row changes.
    update_row_moves = function(self, now)
        for i = #self.row_moves, 1, -1 do
            local move = self.row_moves[i]
            local entity = self:get_entity(Battle.TargetGroup.PARTY, move.index)
            local t = math.min(1, (now - move.start) / (move.finish - move.start))
            if entity ~= nil then
                entity:set_position(
                    move.from.x + (move.to.x - move.from.x) * t, move.from.y + (move.to.y - move.from.y) * t,
                    move.from.z + (move.to.z - move.from.z) * t
                )
            end
            if t >= 1 then
                table.remove(self.row_moves, i)
                if move.on_done ~= nil then move.on_done() end
            end
        end
    end,

    --- Slides that are in progress, see {@see update_row_moves}.
    row_moves = {},

    --- Party members that are turning to the enemies.
    turns = {},

    --- Checks if a combatant is in a defensive stance.
    is_defending = function(self, side, index)
        return side == Battle.TargetGroup.PARTY and self.party[index] ~= nil and self.party[index].defending == true
    end,

    --- Puts a party member in the defensive stance or takes it out of it.
    set_defending = function(self, index, defending)
        self.party[index].defending = defending
        local entity = self:get_entity(Battle.TargetGroup.PARTY, index)
        local name = self:get_animation_name(Battle.TargetGroup.PARTY, index, defending and self.DEFEND_ANIMATION or 0)
        if entity ~= nil and name ~= nil and entity:get_animation_count() > 0 then
            if defending then entity:play_animation_stop(name) else entity:play_animation(name) end
        end
    end,

    --- Goes back to the defensive stance after an animation that interrupted it (a hit).
    restore_stance = function(self, side, index)
        if self:is_defending(side, index) and not self.party[index].dead then self:set_defending(index, true) end
    end,

    --- Runs Change or Defend for the party member that chose it.
    --
    -- Change moves the character to the other row for good (it stays after the battle), and Defend puts it
    -- in a defensive stance until its ATB is full again: the physical damage it takes is halved.
    run_side_command = function(self, current, action)
        local index = action.actor
        local member = self.party[index]
        local char = Characters[member.character]
        self:show_message(Game.Commands[action.command].name)
        current.hit_done = true
        current.pending = 0
        if action.command == 18 then
            char.back_row = not (char.back_row == true)
            if member.defending then self:set_defending(index, false) end
            current.pending = 1
            self:move_row(index, self:party_back_row(index), false, function()
                current.pending = current.pending - 1
            end)
        else
            self:set_defending(index, true)
        end
        self:update_action(timer:get_game_time_total())
    end,

    --- Opens the target window for a command that goes straight to target selection.
    --
    -- Used by commands with {@see Battle.Menu.TARGET}, like "Attack".
    -- @param command_id ID of the command in Game.Commands.
    select_command_target = function(self, command_id)
        self.selected_command = command_id
        self.current_list = "none"
        self.selected_attack = nil
        self.selected_item = nil
        self.selected_summon = nil
        self.selected_limit = nil
        self.selected_throw = nil
        self.selected_coin = nil
        self.selected_links = nil
        self.target_options = {
            fixed_row = 0, default_enemy = 1, default_multiple = 0, toggle_multiple = 0,
            all_rows = 0, random = 0, selectable = 1
        }
        -- Mega All lets the attack hit all the enemies.
        if self:mega_all_left(self.party[self.current_character_window]) > 0 then self.target_options.toggle_multiple = 1 end
        self.target_type = Battle.TargetType.SINGLE
        self.cursor_target_h = 1
        self.cursor_target_v = 1
        self.first_target = 1
        self:refresh_target_enemies()
        self:populate_target_list()
        ui_manager:get_widget("BattleUi.Container.Bottom.Target"):set_visible(true)
        self.window_state = "target"
    end,

    --- Attack commands that are done: the number of attacks they make (the others make one), and the ones
    -- that aim each attack at a random enemy.
    COMMAND_STRIKES = {[25] = 2, [27] = 4},
    COMMAND_RANDOM = {[27] = true},

    --- Chance of the instant death of Flash on an enemy that is hit (and not immune to it).
    FLASH_CHANCE = 1,

    --- Queues a command that has no target window: Slash-All and Flash hit all the enemies, and 4x-Cut
    -- picks a random enemy for each hit.
    --
    -- @param command_id ID of the command in Game.Commands.
    -- @return True if the command is one of them and was queued.
    --- Gets the attacks of an enemy that a party member can use while it manipulates it.
    --
    -- Builds the commands of the window (virtual commands that have the names of the attacks), or removes them
    -- if the member is not manipulating an enemy.
    update_manip_commands = function(self, index)
        local member = self.party[index]
        member.manip_commands = nil
        self.manip_attack = nil
        local enemy = member.manipulating
        if enemy == nil then return end
        local source = battle_manager:get_enemy(enemy - 1)
        member.manip_commands = {}
        member.manip_attacks = {}
        for slot = 0, math.min(11, source:get_manip_count() - 1) do
            local id = source:get_manip_attack(slot)
            local data = self:get_attack_data(id)
            Game.Commands[1000 + slot] = {name = data ~= nil and data.name or "?", menu = Battle.Menu.NONE, camera = {single = 65535, multiple = 65535}}
            table.insert(member.manip_commands, 1000 + slot)
            table.insert(member.manip_attacks, id)
        end
    end,

    --- Picks an attack of the manipulated enemy and asks for its targets.
    select_manip_attack = function(self, cursor)
        local member = self.party[self.current_character_window]
        local id = member.manip_attacks[cursor]
        if id == nil then return end
        audio_manager:play_sound("Cursor")
        local data = self:get_attack_data(id)
        local target = data.target or {}
        self.manip_attack = id
        self.selected_command = nil
        self.current_list = "none"
        self.selected_attack = nil
        self.selected_item = nil
        self.selected_summon = nil
        self.selected_limit = nil
        self.selected_throw = nil
        self.selected_coin = nil
        self.selected_links = nil
        -- The attacks of an enemy that aim at "enemies" are aimed at the party, so the sides are the other way round.
        self.target_options = {
            selectable = 1, default_enemy = target.default_enemy == 1 and 0 or 1, default_multiple = target.default_multiple or 0,
            toggle_multiple = target.toggle_multiple or 0, fixed_row = target.fixed_row or 0, all_rows = target.all_rows or 0,
            random = target.random or 0, short_range = target.short_range or 0,
        }
        self.target_type = self.target_options.default_multiple == 1 and Battle.TargetType.GROUP or Battle.TargetType.SINGLE
        self.cursor_target_h = self.target_options.default_enemy == 1 and 1 or 2
        self.cursor_target_v = 1
        self.first_target = 1
        self:refresh_target_enemies()
        self:populate_target_list()
        ui_manager:get_widget("BattleUi.Container.Bottom.Target"):set_visible(true)
        self.window_state = "target"
    end,

    --- Queues the attack of the manipulated enemy chosen by its controller. It takes the turn of the controller.
    queue_manip_action = function(self)
        local controller = self.current_character_window
        local member = self.party[controller]
        local enemy = member.manipulating
        local id = self.manip_attack
        local script = nil
        local source = battle_manager:get_enemy(enemy - 1)
        for slot = 0, source:get_attack_count() - 1 do
            if source:get_attack(slot) == id then
                script = source:get_attack_animation(slot)
                break
            end
        end
        if script ~= nil and script < 0 then script = nil end
        table.insert(self.action_queue, {
            actor = enemy, actor_side = Battle.TargetGroup.ENEMIES, type = Battle.ActionType.COMMAND, command = 1,
            attack_id = id, script = script, controller = controller,
            target_type = self.target_type, target_group = self.target_group, target_index = self.target_index,
        })
        member.acting = true
        member.manip_commands = nil
        self.manip_attack = nil
        for i = #self.command_queue, 1, -1 do
            if self.command_queue[i] == controller then table.remove(self.command_queue, i) end
        end
        ui_manager:get_widget("BattleUi.Container.Bottom.Target"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.List"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.Commands"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.Change"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.Defend"):set_visible(false)
        self.current_list = "none"
        self.window_state = "wait"
    end,

    --- Builds the action that a Mime command does: a copy of the last action of the party, done by the member that mimes.
    --
    -- Limits can only be mimed by their owner. The copy uses no MP, summon or All counters; items, thrown things
    -- and gil are paid again.
    --
    -- @return The action, or nil and the message of why it can't be done.
    build_mime_action = function(self, action)
        local last = self.last_party_action
        if last == nil then return nil, "Nothing to mime" end
        if last.limit ~= nil and last.actor ~= action.actor then return nil, "Can't mime that" end
        local copy = {}
        for key, value in pairs(last) do copy[key] = value end
        copy.actor = action.actor
        copy.actor_side = Battle.TargetGroup.PARTY
        copy.mimed = true
        copy.no_atb = nil
        -- Dice and Toy Box roll again.
        copy.dice, copy.toy = nil, nil
        return copy
    end,

    --- Makes an enemy a puppet of a party member (Manipulate). It fails with a message if the enemy has no attacks
    -- to be manipulated with, is immune, or the member is already controlling one.
    manipulate = function(self, actor, target)
        local member = self.party[actor]
        local enemy = self.enemies[target]
        local source = battle_manager:get_enemy(target - 1)
        if member.manipulating ~= nil or enemy == nil or enemy.manipulated_by ~= nil or source:get_manip_count() == 0 then
            self:show_message("Can't be manipulated")
            return
        end
        self:apply_attack_effects({effects = {{id = BattleStatus.MANIPULATE, chance = 1, mode = "inflict"}}}, Battle.TargetGroup.ENEMIES, target)
        if self:has_status(Battle.TargetGroup.ENEMIES, target, BattleStatus.MANIPULATE) then
            member.manipulating = target
            enemy.manipulated_by = actor
            -- The puppet turns around while it is controlled.
            local entity = self:get_entity(Battle.TargetGroup.ENEMIES, target)
            if entity ~= nil then
                enemy.manip_rotation = entity:get_rotation()
                entity:set_rotation((enemy.manip_rotation + 180) % 360)
            end
        else
            self:show_message("Can't be manipulated")
        end
    end,

    --- Frees an enemy that was manipulated: its controller dies, it dies, or it takes physical damage.
    release_manipulation = function(self, target)
        local enemy = self.enemies[target]
        if enemy == nil or enemy.manipulated_by == nil then return end
        local controller = enemy.manipulated_by
        enemy.manipulated_by = nil
        local entity = self:get_entity(Battle.TargetGroup.ENEMIES, target)
        if entity ~= nil and enemy.manip_rotation ~= nil then entity:set_rotation(enemy.manip_rotation) end
        enemy.manip_rotation = nil
        self.party[controller].manipulating = nil
        self:clear_status(Battle.TargetGroup.ENEMIES, target, BattleStatus.MANIPULATE)
        -- If its controller was choosing, it chooses its own commands again.
        if self.party[controller].manip_commands ~= nil and not self.party[controller].acting then
            self.manip_attack = nil
            ui_manager:get_widget("BattleUi.Container.Bottom.Target"):set_visible(false)
            if self.current_character_window == controller and (self.window_state == "command" or self.window_state == "target") then
                self:show_commands(controller)
            else
                self.party[controller].manip_commands = nil
            end
        end
    end,

    --- Gets the commands a member shows: its own, or the attacks of the enemy it manipulates.
    get_command_list = function(self, index)
        local member = self.party[index]
        return member.manip_commands or member.command
    end,

    queue_direct_command = function(self, command_id)
        -- Mime copies the last action when its turn comes, so it has no choices.
        if command_id == self.MIME_COMMAND then
            audio_manager:play_sound("Cursor")
            self.selected_command = command_id
            self.current_list = "none"
            self.selected_attack = nil
            self.selected_item = nil
            self.selected_summon = nil
            self.selected_limit = nil
            self.selected_throw = nil
            self.selected_coin = nil
            self.selected_links = nil
            self.target_group = Battle.TargetGroup.ENEMIES
            self.target_type = Battle.TargetType.GROUP
            self.target_index = nil
            self:queue_character_action()
            return true
        end
        if command_id ~= 24 and command_id ~= 26 and command_id ~= 27 then return false end
        local target = nil
        local all = command_id == 24 or command_id == 26
        if not all then
            target = self:random_living(Battle.TargetGroup.ENEMIES)
            if target == nil then return true end
        end
        audio_manager:play_sound("Cursor")
        self.selected_command = command_id
        self.current_list = "none"
        self.selected_attack = nil
        self.selected_item = nil
        self.selected_summon = nil
        self.selected_limit = nil
        self.selected_throw = nil
        self.selected_coin = nil
        self.selected_links = nil
        self.target_group = Battle.TargetGroup.ENEMIES
        self.target_type = all and Battle.TargetType.GROUP or Battle.TargetType.SINGLE
        self.target_index = target
        self:queue_character_action()
        return true
    end,

    --- Double commands, with the menu of each one.
    W_COMMANDS = {[21] = Battle.Menu.W_MAGIC, [22] = Battle.Menu.W_SUMMON, [23] = Battle.Menu.W_ITEM},

    --- Gets the name of what an action uses (the spell, summon or item).
    get_w_name = function(self, action)
        if action.item_id ~= nil then return Game.Items[action.item_id].name end
        if action.attack_id ~= nil then return Game.Attacks[action.attack_id].name end
        return ""
    end,

    --- Gets the MP that the first choice of a double command will use.
    get_w_reserved_mp = function(self)
        local first = self.w_first
        if first == nil or first.attack_id == nil then return 0 end
        return self:get_spell_cost(Game.Attacks[first.attack_id].mp, first.links)
    end,

    --- Adds a party character action to the queue
    --
    -- Closes the selection windows and removes the character from the command queue.
    queue_character_action = function(self)
        if self.manip_attack ~= nil then
            self:queue_manip_action()
            return
        end
        -- The Slots of Cait Sith stop their reels first, and what they show is what is done.
        local result = self.slot_result
        self.slot_result = nil
        if result == nil and self.current_list ~= "none" and self.selected_limit ~= nil
          and self:is_slots_limit(self.selected_attack) then
            self:open_slots()
            return
        end
        -- The limit of Tifa stops its reels first, and each one that is not a miss is a technique.
        local chain = self.tifa_chain
        self.tifa_chain = nil
        if chain == nil and self.current_list ~= "none" and self.selected_limit ~= nil and self.selected_limit.chain == true then
            self:open_tifa_reels()
            return
        end
        self.tifa_direct = nil
        local action = {}
        action.actor = self.current_character_window
        action.actor_side = Battle.TargetGroup.PARTY
        action.command = self.selected_command
        if self.current_list == "none" then action.type = Battle.ActionType.COMMAND
        else action.type = Battle.ActionType.ATTACK
        end
        -- Spells, summons and items carry the attack to use. The basic attack has none.
        if self.current_list ~= "none" then
            action.attack_id = self.selected_attack
            action.item_id = self.selected_item
            action.summon = self.selected_summon
            action.limit = self.selected_limit
            action.links = self.selected_links
            action.throw_item = self.selected_throw
        elseif self.selected_command == self.party[action.actor].command[1] then
            -- The Attack command carries the links of its materia. A frog that lost a replacement of the command
            -- loses its links too.
            local member = self.party[action.actor]
            if member.command[1] == member.attack_command or member.command[1] == 20 then action.links = member.attack_links end
        end
        if self.selected_command == self.COIN_COMMAND then action.coin_gil = self.selected_coin end
        action.target_type = self.target_type
        action.target_group = self.target_group
        action.target_index = self.target_index
        if result ~= nil then self:apply_slot_result(action, result) end
        -- W-Magic, W-Summon and W-Item: the first choice waits, and the list opens again for the second one. Both
        -- are queued together, the first without resetting the ATB (that happens after the second).
        if self.W_COMMANDS[self.selected_command] ~= nil then
            if self.w_first == nil then
                action.no_atb = true
                self.w_first = action
                ui_manager:get_widget("BattleUi.Container.Bottom.Target"):set_visible(false)
                ui_manager:get_widget("BattleUi.Container.Bottom.List"):set_visible(false)
                self.current_list = "none"
                self.window_state = "command"
                self:show_message(self:get_w_name(action), false, true)
                self:show_list(self.W_COMMANDS[self.selected_command])
                return
            end
            table.insert(self.action_queue, self.w_first)
            self.w_first = nil
            self:show_message("")
        end
        if chain ~= nil then
            -- One action for each technique; only the last one ends the turn.
            for i, hit in ipairs(chain) do
                local copy = {}
                for key, value in pairs(action) do copy[key] = value end
                copy.attack_id = hit.command
                copy.limit = {level = hit.level, index = hit.index, chain = true}
                copy.limit_yeah = hit.yeah
                copy.limit_follow = i > 1 or nil
                copy.no_atb = i < #chain or nil
                self:insert_by_priority(copy)
            end
        else
            self:insert_by_priority(action)
        end
        -- The member has chosen: it doesn't choose again until the action is executed.
        self.party[action.actor].acting = true

        -- The character has chosen: remove it from the command queue and close the windows.
        for i = #self.command_queue, 1, -1 do
            if self.command_queue[i] == action.actor then table.remove(self.command_queue, i) end
        end
        ui_manager:get_widget("BattleUi.Container.Bottom.Target"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.List"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.Commands"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.Change"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.Defend"):set_visible(false)
        self.current_list = "none"
        self.window_state = "wait"
    end,

    --- Shows the time left of a timed battle, and ends the battle when there is none.
    update_countdown = function(self)
        local widget = ui_manager:get_widget("BattleUi.Container.Countdown")
        local timed = Battle.has_mode(Battle.Mode.TIMED)
        local seconds = timed and timer:get_timer() or 0
        widget:set_visible(seconds > 0)
        if seconds > 0 then
            self.timed_started = true
            ui_manager:get_widget("BattleUi.Container.Countdown.Time"):set_text(
                string.format("%02d:%02d", math.floor(seconds / 60), seconds % 60)
            )
        elseif timed and self.timed_started and self.ending ~= true and self.action_executing ~= true then
            self:check_battle_end()
        end
    end,

    --- Hides the windows with cursors while EXTRA is held, and shows them again as they were when it is
    -- released.
    --
    -- The key is polled every frame: the scripts don't get the events of released keys. Once the battle
    -- is over they are not hidden.
    update_hidden_menus = function(self)
        local hide = self.active == true and self.ending ~= true and input_manager ~= nil
          and input_manager:is_game_event_pressed(Config.ACTIONS.EXTRA)
        if not hide and not self.menus_hidden then return end
        local starting = hide and not self.menus_hidden
        for _, name in ipairs(self.HIDEABLE_MENUS) do
            local widget = ui_manager:get_widget(name)
            if hide then
                -- A window that the battle opens meanwhile (the reels) is hidden too, and shown later.
                if starting then self.hidden_menus[name] = false end
                if widget:is_visible() then
                    self.hidden_menus[name] = true
                    widget:set_visible(false)
                end
            else
                widget:set_visible(self.hidden_menus[name] == true)
            end
        end
        self.menus_hidden = hide
    end,

    --- Handles a time tick.
    --
    -- Increases the ATBs of party and enemies. If one of them gets filled, it shows tha command
    -- window
    tick = function(self)
        if System:is_paused() == true then do return end end
        self:update_hidden_menus()
        self:update_countdown()
        local now = timer:get_game_time_total()
        if self.ending == true then
            -- Nothing else advances once the battle is over, but animations (victory poses) go on.
            self:update_animations(now)
            if self.window_state == "victory" and now >= self.victory_deadline then self:show_results() end
            UiContainer.BattleResults:update(now)
            self:update_target_cursors()
            self:update_active_marker(now)
            UiContainer.BattleFx:update(now)
            self:update_deaths()
            self:update_hides(now)
            local ok, err = pcall(BattleCameraController.update, BattleCameraController, now - self.last_tick_time)
            if not ok then print("Battle camera: " .. tostring(err)) BattleCameraController:reset() end
            -- The reels of the arena spin after the battle is over.
            self:update_arena_reels(now - self.last_tick_time)
            self.last_tick_time = now
            self:update_arena_fanfare(now)
            self:update_next_wave(now)
            do return end
        end
        if self.intro == true then
            -- The battle waits for the camera of its start. The first tick can be late (loading), so
            -- the camera doesn't skip ahead.
            self:update_animations(now)
            UiContainer.BattleFx:update(now)
            local elapsed = math.min(now - self.last_tick_time, 0.2)
            self.last_tick_time = now
            local ok, going = pcall(BattleCameraController.update_intro, BattleCameraController, elapsed)
            if not ok then
                print("Battle camera: " .. tostring(going))
                BattleCameraController:reset()
                battle_manager:set_camera(0)
            end
            self.intro = ok and going
            -- The time that the ATBs are held for starts when the camera ends.
            if self.intro ~= true then self.hold_start = now end
            do return end
        end
        -- The end of the battle is only looked at after an action. If the enemies are already down when the
        -- battle starts (a script that gives them the health that they saved: none), nothing would end it.
        if self.start_checked ~= true then
            self.start_checked = true
            if self.action_executing ~= true and self:check_battle_end() then return end
        end
        local delta = now - self.last_tick_time
        self.last_tick_time = now
        -- The ATBs don't fill while the menus stop the time (the ATB setting of the config menu).
        local atb_delta = Battle.is_time_stopped() and 0 or delta
        -- The statuses that count time (Poison, Regen, Barrier, Haste...) don't count it either.
        if atb_delta == 0 and delta > 0 then self:delay_statuses(delta) end
        -- The enemies that die or flee (the Turks) finish their action with a long animation. The battle doesn't wait
        -- for it once none of them is left: a fled enemy that never finishes would keep the battle open.
        if self.action_executing == true and self.ending ~= true and self.current_action ~= nil
          and self.current_action.side == Battle.TargetGroup.ENEMIES then
            local fighting = false
            for i = 1, #self.enemies do if self:is_in_battle(i) then fighting = true end end
            if fighting then self.enemies_out_since = nil
            else
                self.enemies_out_since = self.enemies_out_since or now
                if now - self.enemies_out_since >= self.ENEMIES_OUT_DELAY then
                    self.enemies_out_since = nil
                    self.action_queue = {}
                    self.current_action = nil
                    self.action_executing = false
                    if self:check_battle_end() then return end
                end
            end
        else self.enemies_out_since = nil
        end
        if self:update_escape(now, delta) then return end
        self:update_animations(now)
        self:update_status_tints(now)
        self:update_following()
        self:update_target_cursors()
        self:update_active_marker(now)
        UiContainer.BattleFx:update(now)
        self:update_deaths()
        self:update_hides(now)
        self:update_delayed_calls(now)
        self:update_row_moves(now)
        self:update_turns(now)
        self:update_limit_flash(now)
        if self.message_until ~= nil and now >= self.message_until then self:show_message("") end
        self:update_help()
        self:update_slots(delta)
        self:update_arena_reels(delta)
        self:update_tifa_reels(delta)
        self:update_pyramids()
        self:update_action(now)
        -- The camera of the attacks.
        if self.action_executing ~= true and not BattleCameraController:is_script_running() then
            BattleCameraController:stop()
        end
        local ok, err = pcall(BattleCameraController.update, BattleCameraController, delta)
        if not ok then print("Battle camera: " .. tostring(err)) BattleCameraController:stop(false) end
        -- Held ATBs start to fill after some time.
        if (self.party_hold or self.enemy_hold) and now - self.hold_start > self.HOLD_TIME then
            self:release_hold()
        end
        self:update_statuses(now)
        -- A manipulated enemy is freed when it dies or its controller does.
        for i = 1, #self.enemies do
            local enemy = self.enemies[i]
            if enemy.manipulated_by ~= nil and (enemy.dead or self.party[enemy.manipulated_by].dead) then self:release_manipulation(i) end
        end
        -- Advance party ATBs
        for i = 1, #self.party do
            local member = self.party[i]
            if member.dead == false and self.party_hold == false then
                -- 0 if a status stops the ATB.
                local rate = self:get_atb_rate(Battle.TargetGroup.PARTY, i)
                if member.atb < 255 and rate > 0 then
                    member.atb = member.atb + self:get_atb_speed(Battle.TargetGroup.PARTY, i) * atb_delta
                    -- Fill ATB UI bar
                    -- 0   -> 0%
                    -- 255 -> 18%-6
                    local width_percent = math.min(18, 18 * member.atb / 255)
                    local width_fixed = math.max(-6, -6 * width_percent / 18)
                    ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(i) .. ".Right.AtbFill"):set_width(width_percent, width_fixed)
                end
                -- The defensive stance lasts until the ATB is full again.
                if member.defending and member.atb >= 255 then self:set_defending(i, false) end
                -- A full ATB can choose a command, unless a status stops it or it already has one.
                local queued = false
                for _, q in ipairs(self.command_queue) do if q == i then queued = true end end
                if member.atb >= 255 and rate > 0 and not member.acting and self:acts_by_itself(Battle.TargetGroup.PARTY, i) then
                    -- Berserk and confused characters don't choose.
                    self:queue_auto_action(Battle.TargetGroup.PARTY, i)
                elseif member.atb >= 255 and rate > 0 and not member.acting then
                    if not queued then
                        print(Characters[member.character].name .. " ATB full")
                        ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(i) .. ".Right.AtbFill"):set_colour(0, 1, 0)
                        table.insert(self.command_queue, i)
                    end
                elseif queued then
                    self:remove_from_command_queue(i)
                end
            end
        end
        -- Advance enemy ATBs
        for i = 1, #self.enemies do
            if self.enemies[i].dead == false and self.enemies[i].active ~= false and self.enemy_hold == false then
                local rate = self:get_atb_rate(Battle.TargetGroup.ENEMIES, i)
                if rate > 0 then
                    if self.enemies[i].atb < 255 and self.enemies[i].waiting ~= true then
                        self.enemies[i].atb = self.enemies[i].atb + self:get_atb_speed(Battle.TargetGroup.ENEMIES, i) * atb_delta
                    end
                    if self.enemies[i].atb >= 255 and self.enemies[i].waiting ~= true then
                        print("Enemy " .. self.enemies[i].name .. " ATB full")
                        self:queue_enemy_action(i)
                    end
                end
            end
        end
        -- Show a command window if required
        if self.window_state == "wait" and #self.command_queue > 0 then self:show_commands(self.command_queue[1]) end
        -- Execute an action if none is being executed
        if self.action_executing == false and #self.action_queue > 0 then
            self:execute_action()
        end
    end,

    --- Sets the initial ATBs, depending on the battle layout.
    --
    -- Layouts as in BattleManager::LAYOUT: 0 normal, 1 preemptive, 2 back attack, 3 side attack,
    -- 4 pincer attack, 5 solo, 8 locked. ATBs start random, except:
    -- preemptive: party full, enemies empty and held; back attack: party empty and held, enemies
    -- full; side attack: party full; pincer attack: enemies full.
    init_atb = function(self)
        local layout = battle_manager:get_layout()
        -- The random encounters can start with a pre-emptive attack (see Party.get_preemptive_chance).
        if layout == 0 and Encounter.preemptive and battle_manager:is_preemptive_allowed() then
            print("Pre-emptive attack")
            layout = 1
        end
        Encounter.preemptive = false
        self.party_hold = false
        self.enemy_hold = false
        self.hold_start = timer:get_game_time_total()
        self.last_tick_time = self.hold_start
        self.escape_seen = {}
        self.escape_progress = 0
        self.escape_pose = {}
        -- Average dex of the enemies (rounded up) plus 50, the divisor of the ATB speeds.
        local sum = 0
        for i = 1, #self.enemies do sum = sum + (self.enemies[i].stats.dex or 0) end
        local count = math.max(1, #self.enemies)
        self.enemy_dex_average = math.floor((sum + count - 1) / count) + 50
        local party_atb, enemy_atb = nil, nil
        -- A normal start (as in ff7.exe, 0x438365): everyone rolls a number from 0 to 0x7FFF, and the ATBs are those
        -- numbers moved so the highest roll starts at 0xE000 of the 0xFFFF steps (87.5%). Nobody starts under 37.5%.
        if layout == 0 or layout == 5 then
            local rolls, highest = {}, 0
            for _, list in ipairs({self.party, self.enemies}) do
                for i = 1, #list do
                    local roll = math.random(0, 0x7FFF)
                    rolls[list[i]] = roll
                    highest = math.max(highest, roll)
                end
            end
            for list_side, list in ipairs({self.party, self.enemies}) do
                for i = 1, #list do
                    list[i].atb = (rolls[list[i]] + 0xE000 - highest) / 257
                end
            end
        end
        if layout == 1 then
            party_atb, enemy_atb = 255, 0
            self.enemy_hold = true
        elseif layout == 2 then
            party_atb, enemy_atb = 0, 255
            self.party_hold = true
        elseif layout == 3 then party_atb = 255
        elseif layout == 4 then enemy_atb = 255
        end
        for i = 1, #self.party do
            if party_atb ~= nil then self.party[i].atb = party_atb end
            if self.party[i].atb >= 255 then
                table.insert(self.command_queue, i)
                local bar = ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(i) .. ".Right.AtbFill")
                bar:set_width(18, -6)
                bar:set_colour(0, 1, 0)
            end
        end
        for i = 1, #self.enemies do
            if enemy_atb ~= nil then self.enemies[i].atb = enemy_atb end
        end
    end,

    --- Lets held ATBs start to fill.
    release_hold = function(self)
        self.party_hold = false
        self.enemy_hold = false
    end,

    --- Handles escaping.
    --
    -- While L1 and R1 are held, the party turns its back to the enemies and runs in place. If they
    -- are held long enough, and the formation allows it, the party runs away and the battle ends.
    -- Releasing them makes the party turn back to the enemies. The time depends on the escape
    -- difficulty of the formation.
    -- @param now Current game time.
    -- @param delta Seconds since the last tick.
    -- @return True if the battle was escaped.
    update_escape = function(self, now, delta)
        local l1 = self.escape_seen[Config.ACTIONS.L1]
        local r1 = self.escape_seen[Config.ACTIONS.R1]
        -- Key repeat is not instant, so both keys are considered held for a while after the
        -- last event.
        local window = 0.8
        local held = l1 ~= nil and r1 ~= nil and now - l1 <= window and now - r1 <= window
        local difficulty = battle_manager:get_escape_difficulty()
        if not held then
            self.escape_progress = 0
            if next(self.escape_pose) ~= nil then
                print("Escape: keys released, turning back.")
                self:end_escape_pose()
            end
            return false
        end
        if difficulty < 0 or Battle.has_mode(Battle.Mode.NO_ESCAPE) then
            if self.escape_progress == 0 then print("This battle can't be escaped.") end
            self.escape_progress = delta
            return false
        end
        if self.escape_progress == 0 and next(self.escape_pose) == nil then
            print("Escape: keys held, turning around.")
            self:begin_escape_pose()
        end
        self.escape_progress = self.escape_progress + delta
        self:update_escape_pose(now)
        if self.escape_progress >= 1 + 4 * difficulty then
            print("Escaped from the battle.")
            Battle.escaped = true
            Battle.result = Battle.Result.ESCAPED
            Battle.count_escape()
            self:start_escape()
            return true
        end
        return false
    end,

    --- Gets the data of an attack.
    --
    -- @param id Attack ID. Nil for the basic attack.
    -- @return The attack data as in the attack files, nil if it doesn't exist.
    get_attack_data = function(self, id)
        if id == nil or id < 0 then return self.basic_attack end
        if self.attack_cache[id] == nil then
            local data = nil
            -- Attacks of the scenes have a file. The other ones (summons) come from the kernel.
            if battle_manager:has_attack(id) then data = battle_manager:get_attack(id)
            else data = self:kernel_attack_to_data(id)
            end
            self.attack_cache[id] = data or false
        end
        return self.attack_cache[id] or nil
    end,

    --- Converts the status effects of the kernel data (items, kernel attacks) to the format of
    -- the attack files.
    convert_kernel_effects = function(self, status)
        local effects = {}
        for _, st in ipairs(status or {}) do
            local mode = "inflict"
            if st.mode == 1 then mode = "cure" elseif st.mode == 2 then mode = "toggle" end
            table.insert(effects, {id = st.status, chance = st.chance / 63, mode = mode})
        end
        return effects
    end,

    --- Converts the target data of the kernel data to the format of the attack files.
    convert_kernel_target = function(self, target)
        local result = {}
        for key, value in pairs(target or {}) do result[key == "selectable" and "selection_enabled" or key] = value end
        return result
    end,

    --- Builds the attack data of a kernel attack, with the format of the attack files.
    --
    -- @return The attack data, nil if there is no such attack.
    kernel_attack_to_data = function(self, id)
        local k = Game.Attacks[id]
        if k == nil then return nil end
        return {
            id = id, name = k.name, mp = k.mp or 0, reflectable = false,
            -- Limits with the additional effect 0 hit as many times as the modifier says (Omnislash 15, from the
            -- attack data of ff7.exe; not verified for the other attacks).
            hits = (k.additional ~= nil and k.additional.effect == 0 and k.additional.modifier > 1 and id >= 128) and k.additional.modifier or nil,
            damage = {
                formula = k.dmg_formula, modifier = k.dmg_modifier, power = k.power,
                accuracy = (k.accuracy or 255) / 255, restore = k.restore,
            },
            target = self:convert_kernel_target(k.target), animation = {}, additional = k.additional,
            effects = self:convert_kernel_effects(k.status), elements = k.elements or {},
        }
    end,

    --- Builds attack data from an item, so it can be used as any attack.
    --
    -- Item formulas: (2, 6) restores power * 20 HP or MP, (2, 4) restores power / 32 of the
    -- maximum HP or MP, (0, 8) restores everything, (3, 7) is fixed damage of power * 20, and (2, 3)
    -- is a fraction of the current HP. Items without damage only apply statuses.
    item_to_attack = function(self, item_id)
        local item = Game.Items[item_id]
        if item == nil then return nil end
        return {
            id = -2, item = true, item_id = item_id, name = item.name, mp = 0, reflectable = false,
            damage = {
                formula = item.dmg_formula, modifier = item.dmg_modifier, power = item.power,
                accuracy = 1, restore = item.restore,
            },
            target = self:convert_kernel_target(item.target), animation = {},
            effects = self:convert_kernel_effects(item.status), elements = item.elements or {},
        }
    end,

    --- Attack of the kernel with the data of Throw.
    THROW_ATTACK = 122,

    --- Gets the attack data of an action: an item, a spell or summon, or the basic attack.
    get_action_attack = function(self, action)
        -- The second attack of a limit is one of the kernel.
        if action.follow_up then
            local data = self:kernel_attack_to_data(action.attack_id)
            if data ~= nil then
                data.name = self:clean_name(data.name)
                return data
            end
        end
        if action.item_id ~= nil then return self:item_to_attack(action.item_id) or self.basic_attack end
        -- Coin: a tenth of the gil thrown as fixed damage, divided among the enemies that are alive (rounded up).
        if action.coin_gil ~= nil then
            if action.coin_damage == nil then
                local alive = 0
                for i, enemy in ipairs(self.enemies) do
                    if not enemy.dead and self:is_targetable(Battle.TargetGroup.ENEMIES, i) then alive = alive + 1 end
                end
                action.coin_damage = math.ceil(action.coin_gil / 10 / math.max(1, alive))
            end
            return {
                id = -3, name = "Coin", mp = 0, reflectable = false,
                damage = {formula = 1, modifier = 1, power = 0, accuracy = 1, fixed_damage = action.coin_damage},
                -- It always affects all the enemies, so it doesn't need All.
                target = {short_range = 0, default_multiple = 1}, effects = {}, elements = {}, animation = {},
            }
        end
        -- Throw: a physical attack of power 16 (attack 122 of the kernel) that never misses, with the attack of the
        -- thrown weapon added to the one of the thrower (0x5c8fbd in ff7.exe).
        if action.throw_item ~= nil then
            local item = Game.Items[action.throw_item]
            local data = self:get_attack_data(self.THROW_ATTACK)
            if item ~= nil and data ~= nil then
                local copy, damage = {}, {}
                for key, value in pairs(data) do copy[key] = value end
                for key, value in pairs(data.damage) do damage[key] = value end
                damage.attack_bonus = item.type == Inventory.ITEM_TYPE.WEAPON and (item.power or 0) or 0
                copy.damage = damage
                copy.name = item.name
                copy.elements = {}
                copy.target = {short_range = 0}
                return copy
            end
        end
        if action.slot then
            -- The summons are normal attacks; the other results are the attacks of the kernel.
            local data = not self:is_slot_summon(action.attack_id) and self:kernel_attack_to_data(action.attack_id) or nil
            if data ~= nil then
                data.name = self:clean_name(data.name)
                self:roll_toy(action, data)
                return data
            end
            if self:is_slot_summon(action.attack_id) then return self:get_attack_data(action.attack_id) or self.basic_attack end
        end
        if action.limit ~= nil and action.attack_id ~= nil and action.actor_side == Battle.TargetGroup.PARTY then
            if self:is_dice(action.attack_id) then return self:get_dice_attack(action) end
        end
        -- The data of the limit techniques (ids 128 to 183) comes from a table of ff7.exe that the installer
        -- adds to the kernel attacks. The physical ones (formulas 1 and 11) are used as they are. The other
        -- ones are not done in SPECIAL_LIMITS yet (statuses, MP damage, slots, transformations...) and are
        -- a strong normal attack. TODO: Those ones.
        if action.limit ~= nil and action.attack_id ~= nil and action.actor_side == Battle.TargetGroup.PARTY then
            local kernel = Game.Attacks[action.attack_id]
            -- Mindblow (formula 2) goes through the data too, and does its damage to MP.
            if kernel ~= nil and (kernel.dmg_formula == 1 or kernel.dmg_formula == 11
              or (kernel.dmg_formula == 2 and self.LIMIT_DATA_ATTACKS[action.attack_id])) then
                local data = self:get_attack_data(action.attack_id)
                if data ~= nil then
                    if self.LIMIT_MP_DAMAGE[action.attack_id] then data.damage.mp_damage = true end
                    self:roll_toy(action, data)
                    -- A "Yeah!" of the reels of Tifa is always a critical hit.
                    if action.limit_yeah then
                        local damage = {}
                        for key, value in pairs(data.damage) do damage[key] = value end
                        damage.always_critical = 1
                        data.damage = damage
                    end
                    return data
                end
            end
            if kernel ~= nil then
                local limit = self:get_weapon_attack(action.actor)
                local damage = {}
                for key, value in pairs(limit.damage) do damage[key] = value end
                damage.power = self.LIMIT_FALLBACK_POWER
                limit.damage = damage
                limit.name = kernel.name
                -- Its effect is the one of the technique.
                limit.id = action.attack_id
                return limit
            end
        end
        if (action.attack_id == nil or action.attack_id < 0) and action.actor_side == Battle.TargetGroup.PARTY then
            if action.command == 26 then
                -- Flash: it can miss like a normal attack, with half of the accuracy of the weapon (ff7.exe,
                -- 0x5ca5c1), does no damage, and kills the enemies it hits unless they are immune to death.
                local flash = self:get_weapon_attack(action.actor)
                local damage = {}
                for key, value in pairs(flash.damage) do damage[key] = value end
                damage.power = 0
                damage.no_damage = true
                damage.critical = 0
                damage.accuracy = math.floor(math.floor((damage.accuracy or 1) * 255 + 0.5) / 2) / 255
                flash.damage = damage
                flash.name = "Flash"
                flash.elements = {}
                flash.effects = {{id = BattleStatus.DEATH, chance = self.FLASH_CHANCE, mode = "inflict"}}
                return flash
            end
            -- D.blow: an attack that is always a critical hit, or misses.
            if action.command == self.DBLOW_COMMAND then
                local attack = self:get_weapon_attack(action.actor)
                local damage = {}
                for key, value in pairs(attack.damage) do damage[key] = value end
                damage.always_critical = 1
                -- A third of the accuracy of the weapon (ff7.exe, 0x5ca610).
                damage.accuracy = math.floor(math.floor((damage.accuracy or 1) * 255 + 0.5) / 3) / 255
                attack.damage = damage
                attack.name = "D.blow"
                return attack
            end
            return self:get_weapon_attack(action.actor)
        end
        return self:get_attack_data(action.attack_id) or self.basic_attack
    end,

    --- Builds the basic attack of a party member from the weapon equipped: its accuracy, critical
    -- rate, elements and range.
    --
    -- @param index Index in the party (1 based).
    get_weapon_attack = function(self, index)
        local member = self.party[index]
        local char = member ~= nil and Characters[member.character] or nil
        local weapon = (char ~= nil and char.weapon ~= nil) and Game.Items[char.weapon.id] or nil
        if weapon == nil then return self.basic_attack end
        local elements = {}
        for element, _ in pairs(member.effects.elements.attack) do table.insert(elements, element) end
        table.sort(elements)
        -- The added statuses have the chance 5 of 63 (ff7.exe, 0x5c9c5f).
        local effects = {}
        for status, _ in pairs(member.effects.status.attack) do
            table.insert(effects, {id = status, chance = self.ADDED_EFFECT_CHANCE, mode = "inflict"})
        end
        return {
            id = -1, name = "Attack", mp = 0, weapon = true,
            -- The accuracy of weapons is a percentage.
            damage = {formula = 1, modifier = 1, power = 16, accuracy = (weapon.accuracy or 100) / 255, critical = weapon.critical or 0},
            target = {short_range = weapon.target ~= nil and weapon.target.short_range or 0},
            -- Elemental materia linked in the weapon adds elements, and Added Effect adds statuses.
            effects = effects, elements = elements,
            -- What shows and sounds when it hits.
            animation = {
                impact_effect = weapon.effect, sound = weapon.sound, sound_critical = weapon.sound_critical,
                sound_miss = weapon.sound_miss,
            },
        }
    end,

    --- Checks if an attack brings back the dead (it cures death), like Life or Phoenix Down.
    attack_revives = function(self, attack)
        for _, effect in ipairs(attack.effects or {}) do
            if effect.id == BattleStatus.DEATH and effect.mode == "cure" then return true end
        end
        return false
    end,

    --- Checks if a combatant acts on its own because of its statuses (berserk or confusion).
    acts_by_itself = function(self, side, index)
        if side == Battle.TargetGroup.PARTY and self:is_ai_member(index) then return true end
        if side == Battle.TargetGroup.PARTY and self.party[index] ~= nil and self.party[index].form ~= nil then return true end
        return self:has_status(side, index, BattleStatus.BERSERK) or self:has_status(side, index, BattleStatus.CONFUSION)
    end,

    --- Picks the random target of a confused combatant in a side: a living one (a dead one for attacks that revive),
    -- and not itself while there is another one.
    --
    -- @return The index, nil if there is nobody to target.
    get_confused_target = function(self, group, side, index, revives)
        local list = group == Battle.TargetGroup.PARTY and self.party or self.enemies
        local candidates = {}
        for i = 1, #list do
            if list[i].dead == revives and self:is_targetable(group, i) and not (group == side and i == index) then
                table.insert(candidates, i)
            end
        end
        if #candidates == 0 then
            if group == side and list[index] ~= nil and list[index].dead == revives then return index end
            return nil
        end
        return candidates[math.random(1, #candidates)]
    end,

    --- Aims an action of a confused combatant: at the side opposite to the usual one of what it uses (an ally for what
    -- is meant for enemies, and the other way round), at one random combatant or at the whole side.
    --
    -- @param multiple True to aim at the whole side.
    -- @return False if there is nobody to target.
    aim_confused = function(self, action, group, multiple, revives)
        action.target_group = group
        action.target_list = nil
        action.target_index = nil
        if multiple then
            action.target_type = Battle.TargetType.GROUP
            return true
        end
        action.target_type = Battle.TargetType.SINGLE
        action.target_index = self:get_confused_target(group, action.actor_side or Battle.TargetGroup.PARTY, action.actor, revives)
        return action.target_index ~= nil
    end,

    --- Turns around the targets of an action that was chosen before its actor got confused.
    --
    -- @param attack Attack data of the action.
    -- @return False if there is nobody to target.
    apply_confusion = function(self, action, attack)
        local side = action.actor_side or Battle.TargetGroup.PARTY
        if action.automatic or action.target_group == nil or not self:has_status(side, action.actor, BattleStatus.CONFUSION) then
            return true
        end
        local group = action.target_group == Battle.TargetGroup.PARTY and Battle.TargetGroup.ENEMIES or Battle.TargetGroup.PARTY
        local multiple = action.target_index == nil and (action.target_list == nil or #action.target_list > 1)
        return self:aim_confused(action, group, multiple, self:attack_revives(attack))
    end,

    --- Gets the spells that a confused combatant can cast: the ones it can pay and isn't stopped from casting. For an
    -- enemy, its attacks that cost MP.
    --
    -- @return A list of actions (attack_id, command and script).
    get_confused_spells = function(self, side, index)
        local spells = {}
        if self:has_status(side, index, BattleStatus.SILENCE) then return spells end
        local frog = self:has_status(side, index, BattleStatus.FROG)
        if side == Battle.TargetGroup.PARTY then
            local member = self.party[index]
            local mp = Characters[member.character].stats.mp.current
            for _, spell in ipairs(member.magic or {}) do
                if self:get_spell_cost(Game.Attacks[spell.id].mp, nil) <= mp and (not frog or spell.id == self.FROG_SPELL) then
                    table.insert(spells, {attack_id = spell.id, command = 2})
                end
            end
        elseif not frog then
            local source = battle_manager:get_enemy(index - 1)
            for slot = 0, source:get_attack_count() - 1 do
                local id = source:get_attack(slot)
                local data = self:get_attack_data(id)
                if data ~= nil and (data.mp or 0) > 0 and data.mp <= self.enemies[index].stats.mp then
                    local script = source:get_attack_animation(slot)
                    table.insert(spells, {attack_id = id, command = 1, script = script >= 0 and script or nil})
                end
            end
        end
        return spells
    end,

    --- Queues the action of a combatant that doesn't choose what to do. A berserk one attacks a random enemy. A
    -- confused one attacks or casts a random spell (half of the times each, if it can cast any), at the side opposite
    -- to the usual one. Berserk goes first.
    queue_auto_action = function(self, side, index)
        if side == Battle.TargetGroup.PARTY and self:is_ai_member(index) then
            self:queue_ai_member_action(index)
            return
        end
        if side == Battle.TargetGroup.PARTY and self.party[index].form ~= nil then
            self:queue_form_action(index)
            return
        end
        local other = side == Battle.TargetGroup.PARTY and Battle.TargetGroup.ENEMIES or Battle.TargetGroup.PARTY
        local berserk = self:has_status(side, index, BattleStatus.BERSERK)
        local action = {
            actor = index, actor_side = side, type = Battle.ActionType.COMMAND, command = 1, automatic = true,
        }
        -- The attack of an enemy is the first of the ones it has when manipulated (ff7.exe, 0x435a32 for Berserk).
        if side == Battle.TargetGroup.ENEMIES then
            local source = battle_manager:get_enemy(index - 1)
            if source:get_manip_count() > 0 then
                action.attack_id = source:get_manip_attack(0)
                for slot = 0, source:get_attack_count() - 1 do
                    if source:get_attack(slot) == action.attack_id and source:get_attack_animation(slot) >= 0 then
                        action.script = source:get_attack_animation(slot)
                        break
                    end
                end
            end
        end
        local aimed = false
        if not berserk then
            local spells = self:get_confused_spells(side, index)
            if #spells > 0 and math.random() < 0.5 then
                local spell = spells[math.random(1, #spells)]
                local cast = {
                    actor = index, actor_side = side, automatic = true, command = spell.command,
                    attack_id = spell.attack_id, script = spell.script,
                    type = side == Battle.TargetGroup.PARTY and Battle.ActionType.ATTACK or Battle.ActionType.COMMAND,
                }
                -- A spell without anybody to target (like Life with everybody alive) is left for an attack.
                if self:aim_confused_default(cast) then action, aimed = cast, true end
            end
            if not aimed then aimed = self:aim_confused_default(action) end
        else
            action.target_type = Battle.TargetType.SINGLE
            action.target_group = other
            action.target_index = self:random_living(other)
            aimed = action.target_index ~= nil
        end
        if not aimed then return end
        table.insert(self.action_queue, action)
        local combatant = self:get_combatant(side, index)
        if side == Battle.TargetGroup.PARTY then combatant.acting = true
        else
            combatant.atb = 0
            combatant.waiting = true
        end
    end,

    --- Aims an action that a confused combatant chooses itself, from the usual targets of what it uses.
    aim_confused_default = function(self, action)
        local side = action.actor_side
        local attack = self:get_action_attack(action)
        local target = attack.target or {}
        local other = side == Battle.TargetGroup.PARTY and Battle.TargetGroup.ENEMIES or Battle.TargetGroup.PARTY
        local group = target.default_enemy ~= 0 and side or other
        -- Spells that All materia can widen have both flags, and start with one target.
        local multiple = target.default_multiple == 1 and target.toggle_multiple ~= 1
        return self:aim_confused(action, group, multiple, self:attack_revives(attack))
    end,

    -- ================================================================================
    -- Enemy AI scripts (see battle_ai_vm.lua)
    -- ================================================================================

    --- Registers of the actor fields the scripts can read: field address (in bits) of each.
    AI_REGISTERS = {
        0x00, 0x20, 0x40, 0x48, 0x58, 0x60, 0x68, 0x70, 0x78, 0x80, 0x88, 0x90, 0x98, 0xA0, 0xA8,
        0xB0, 0xB8, 0xC0, 0xD0, 0xE0, 0xF0, 0x100, 0x110, 0x120, 0x130, 0x140, 0x150, 0x160, 0x180,
        0x1A0, 0x1C0, 0x1E0, 0x268, 0x270, 0x2B0, 0x2C0, 0x2E0,
    },

    --- Registers that only keep what the scripts write, which they use to send signals to each other. The fields
    -- 0x78, 0x80, 0x88 and 0x98 are not known to be anything else, and many scripts use them as their own variables
    -- (the phase of Bottomswell, the state of the arms of Carry Armor).
    AI_MEMORY_REGISTERS = {[0x78] = true, [0x80] = true, [0x88] = true, [0x98] = true, [0x1A0] = true, [0x1C0] = true, [0x1E0] = true},

    --- Gets the actor number a combatant has in the scripts: 0 to 2 are the party, 4 to 9 enemies.
    ai_actor_of = function(self, side, index)
        if side == Battle.TargetGroup.PARTY then return index - 1 end
        return index + 3
    end,

    --- Gets the combatant of an actor number.
    -- @return side and index, nil if there is no such actor.
    ai_combatant_of = function(self, actor)
        if actor >= 0 and actor <= 2 and self.party[actor + 1] ~= nil then return Battle.TargetGroup.PARTY, actor + 1 end
        if actor >= 4 and actor <= 9 and self.enemies[actor - 3] ~= nil then return Battle.TargetGroup.ENEMIES, actor - 3 end
        return nil
    end,

    --- Gets the mask of the actors of a side.
    -- @param alive_only True to only include the ones that are not dead.
    ai_mask = function(self, side, alive_only)
        local list = side == Battle.TargetGroup.PARTY and self.party or self.enemies
        local mask = 0
        for i = 1, #list do
            if not alive_only or list[i].dead == false then mask = mask + 2 ^ self:ai_actor_of(side, i) end
        end
        return mask
    end,

    --- Gets the actor mask of the ones of a side that can be targeted and are alive, or dead.
    --
    -- These are the lists that ff7.exe makes for the script that runs (0x5d95a0). The dead mask
    -- leaves out the ones that have fled.
    --
    -- @param side Battle.TargetGroup of the side.
    -- @param dead True for the dead ones.
    -- @param unpetrified True to leave out the petrified ones, as in the list of the opponents.
    ai_target_mask = function(self, side, dead, unpetrified)
        local list = side == Battle.TargetGroup.PARTY and self.party or self.enemies
        local mask = 0
        for i = 1, #list do
            local c = list[i]
            if (c.dead == true) == dead and c.targetable ~= false and not c.gone
                    and (side ~= Battle.TargetGroup.PARTY or self:is_targetable(side, i))
                    and not (unpetrified and self:has_status(side, i, BattleStatus.PETRIFY)) then
                mask = mask + 2 ^ self:ai_actor_of(side, i)
            end
        end
        return mask
    end,

    --- Gets the side of an actor number.
    ai_side_of = function(self, actor)
        if actor <= 2 then return Battle.TargetGroup.PARTY end
        return Battle.TargetGroup.ENEMIES
    end,

    --- Reads a global value of the scripts.
    ai_read_global = function(self, owner, address)
        local own = self:ai_side_of(owner)
        local other = own == Battle.TargetGroup.PARTY and Battle.TargetGroup.ENEMIES or Battle.TargetGroup.PARTY
        if self.ai_lists ~= nil and self.ai_lists[address] ~= nil then return self.ai_lists[address]
        elseif address == 0x2060 then return 2 ^ owner
        elseif address == 0x2050 then return self:ai_mask(Battle.TargetGroup.PARTY, true) + self:ai_mask(Battle.TargetGroup.ENEMIES, true)
        elseif address == 0x2070 then return self.ai_targets or 0
        elseif address == 0x2080 then return self:ai_target_mask(own, false)
        elseif address == 0x2090 then return self:ai_target_mask(own, true)
        elseif address == 0x20A0 then return self:ai_target_mask(other, false, true)
        elseif address == 0x20B0 then return self:ai_target_mask(other, true)
        elseif address == 0x20C0 then return self:ai_mask(Battle.TargetGroup.PARTY, true)
        elseif address == 0x20E0 then return self:ai_mask(Battle.TargetGroup.PARTY, false) + self:ai_mask(Battle.TargetGroup.ENEMIES, false)
        elseif address == 0x2020 then return battle_manager:get_layout()
        elseif address == 0x2140 then return battle_manager:get_formation_id()
        elseif address == 0x2000 then return self.ai_last_command or 0
        elseif address == 0x2008 or address == 0x2150 then return self.ai_last_action or 0
        elseif address == 0x2120 then return self.ai_last_elements or 0
        elseif address == 0x2010 then return self.ai_membank or 0
        elseif address >= 0x2110 and address < 0x2120 then return self.ai_end_flags or 0
        end
        return 0
    end,

    --- Writes a global value of the scripts.
    ai_write_global = function(self, owner, address, size, value)
        if address == 0x2070 then self.ai_targets = value
        elseif address == 0x2010 then self.ai_membank = value
        elseif address >= 0x2110 and address < 0x2120 then
            -- Flags of the end of the battle, one bit each: 0x2114 ends the battle.
            local bit = address - 0x2110
            if size == 0 and bit == 4 and value ~= 0 then self.ai_end_battle = true end
        end
    end,

    --- Gets the value of one of the registers of an actor (see AI_REGISTERS).
    ai_read_register = function(self, actor, base)
        local side, index = self:ai_combatant_of(actor)
        if side == nil then return 0 end
        local c = self:get_combatant(side, index)
        local stats = self:get_combat_stats(side, index)
        if base == 0x00 then
            local mask = 0
            for id, _ in pairs(c.status or {}) do mask = mask + 2 ^ id end
            if c.dead and math.floor(mask) % 2 == 0 then mask = mask + 1 end
            return mask
        elseif base == 0x20 then
            local back = false
            if side == Battle.TargetGroup.PARTY then back = self:party_back_row(index)
            else back = not battle_manager:get_enemy(index - 1):is_front() end
            local flags = 0
            if back then flags = flags + 2 ^ 6 end
            if c.dead then flags = flags + 2 ^ 13 end
            if side == Battle.TargetGroup.ENEMIES then
                if c.shown ~= false then flags = flags + 1 end
                -- A dead enemy is neither targetable nor active.
                if not c.dead and c.targetable ~= false then flags = flags + 2 ^ 3 end
                if not c.dead and c.active ~= false then flags = flags + 2 ^ 4 end
                if c.hidden then flags = flags + 2 ^ 14 end
            end
            return flags
        elseif base == 0x40 then return actor
        -- The ID of an enemy: the scripts look for their partners with it.
        elseif base == 0x120 then return side == Battle.TargetGroup.ENEMIES and c.id or actor
        elseif base == 0x48 then return stats.level
        -- Which one of the enemies with its ID it is (the letter after its name): 0, 1...
        elseif base == 0x60 then return side == Battle.TargetGroup.PARTY and (c.character + 16) or (c.instance or 0)
        elseif base == 0x68 then return stats.str
        elseif base == 0x70 then return stats.mag
        elseif base == 0xA0 then
            if side == Battle.TargetGroup.PARTY then return Characters[c.character].stats.dex.total end
            return c.stats.dex
        elseif base == 0xA8 then
            if side == Battle.TargetGroup.PARTY then return Characters[c.character].stats.lck.total end
            return c.stats.lck
        elseif base == 0x100 then return stats.def
        elseif base == 0x110 then return stats.mdef or stats.spr
        elseif base == 0x140 then return stats.mp
        elseif base == 0x150 then return stats.mp_max
        elseif base == 0x160 then return stats.hp
        elseif base == 0x180 then return stats.hp_max
        elseif base == 0x270 then
            if side == Battle.TargetGroup.PARTY then return self:party_back_row(index) and 1 or 0 end
            return c.row or 1
        elseif base == 0x2B0 then return c.ap or 0
        elseif base == 0x2C0 then return c.money or 0
        elseif base == 0x2E0 then return c.exp or 0
        elseif base == 0xC0 then return c.ai_last_targets or 0
        elseif base == 0xD0 then return c.ai_prev_attacker or 0
        elseif base == 0xE0 then return c.ai_prev_physical or 0
        elseif base == 0xF0 then return c.ai_prev_magical or 0
        elseif self.AI_MEMORY_REGISTERS[base] then return c.ai_memory ~= nil and c.ai_memory[base] or 0
        end
        return 0
    end,

    --- Brings back a defeated combatant that a script has cleared the death status of. As in
    -- ff7.exe (0x433e00), it has all its HP.
    ai_revive = function(self, side, index)
        local c = self:get_combatant(side, index)
        -- The ones that have fled don't come back.
        if c.gone then do return end end
        self:revive(side, index)
        if side == Battle.TargetGroup.PARTY then
            local stats = Characters[c.character].stats
            stats.hp.current = self:get_stat_max(stats.hp)
            self:update_party_bars(index)
        else
            c.stats.hp = c.stats.hp_max
            self.ai_revived = self.ai_revived or {}
            table.insert(self.ai_revived, index)
        end
        self:update_near_death(side, index)
    end,

    --- Copies the HP, MP and statuses of a combatant to another one, for the enemies that change
    -- form (ff7.exe, 0x5d9745).
    ai_copy_actor = function(self, source, destination)
        local source_side, source_index = self:ai_combatant_of(source)
        local side, index = self:ai_combatant_of(destination)
        -- The scripts only copy between enemies.
        if source_side ~= Battle.TargetGroup.ENEMIES or side ~= source_side or index == source_index then
            do return end
        end
        local from, to = self.enemies[source_index], self.enemies[index]
        to.stats.hp, to.stats.mp = from.stats.hp, from.stats.mp
        to.status = {}
        for id, status in pairs(from.status or {}) do to.status[id] = status end
        self:update_near_death(side, index)
    end,

    --- Reads an actor field of the scripts.
    -- @param field Field address, in bits (the address minus 0x4000).
    ai_read_actor = function(self, actor, field, size)
        local base = nil
        for _, register in ipairs(self.AI_REGISTERS) do
            if register <= field then base = register end
        end
        if base == nil then return 0 end
        local value = math.floor(self:ai_read_register(actor, base))
        local offset = field - base
        if size == 0 then return math.floor(value / 2 ^ offset) % 2 end
        return math.floor(value / 2 ^ offset) % 2 ^ (8 * BattleAI.SIZE_BYTES[size])
    end,

    --- Stats of the enemies that the scripts can change, by actor field: the name in the stats of
    -- the enemy and the number of values it can hold.
    AI_ENEMY_STATS = {
        [0x68] = {name = "str", limit = 256},
        [0x70] = {name = "mag", limit = 256},
        [0xA0] = {name = "dex", limit = 256},
        [0x100] = {name = "def", limit = 65536},
        [0x110] = {name = "spr", limit = 65536},
        -- Maximum HP.
        [0x180] = {name = "hp_max", limit = 4294967296},
    },

    --- Writes an actor field of the scripts. Only some fields do something.
    ai_write_actor = function(self, actor, field, size, value, owner)
        local side, index = self:ai_combatant_of(actor)
        if side == nil then do return end end
        local c = self:get_combatant(side, index)
        -- The flags of an enemy (shown, targetable, active...) that a script changes after it has asked for texts or
        -- attacks wait for them in the queue, as the script asks: the Chocobo that runs away says its text and runs
        -- before it is gone, and does not vanish as soon as its ATB is full.
        if owner ~= nil and field >= 0x20 and field < 0x40 and side == Battle.TargetGroup.ENEMIES
                and (self.ai_queued or 0) > 0 then
            self:ai_queue_deferred(owner, function() self:ai_write_actor(actor, field, size, value) end)
            do return end
        end
        if field < 0x20 then
            -- Statuses. A bit sets or cures one, a whole value changes all of them.
            local function change(id, on)
                if id == BattleStatus.DEATH then
                    if not on and c.dead then self:ai_revive(side, index)
                    elseif on and not c.dead then
                        local stats = self:get_combat_stats(side, index)
                        if stats.hp > 0 then self:apply_damage(side, index, stats.hp, false) end
                    end
                elseif on then self:set_status(side, index, id)
                else self:clear_status(side, index, id)
                end
            end
            if size == 0 then change(field, value ~= 0)
            else
                for id = 0, 31 do
                    local on = math.floor(value / 2 ^ id) % 2 == 1
                    local was_on = c.status[id] ~= nil or (id == BattleStatus.DEATH and c.dead == true)
                    if on ~= was_on then change(id, on) end
                end
            end
        elseif field >= 0x20 and field < 0x40 then
            local bit = field - 0x20
            if size ~= 0 then do return end end
            -- Immune to physical damage (bit 8) and to magical damage (bit 9): the hits do 0 damage.
            if bit == 8 then c.immune_physical = value ~= 0 do return end end
            if bit == 9 then c.immune_magical = value ~= 0 do return end end
            -- Only the targeting of the party members does something.
            if side == Battle.TargetGroup.PARTY then
                if bit == 3 then c.targetable = value ~= 0 end
                do return end
            end
            if bit == 14 then
                -- Invisible.
                c.hidden = value ~= 0
                self:update_enemy_visibility(index)
            elseif bit == 0 then
                c.shown = value ~= 0
                -- A dead enemy disappears with the effect of its death.
                if not c.dead then self:update_enemy_visibility(index) end
            elseif bit == 3 then
                self:set_enemy_targetable(c, value ~= 0)
                -- An enemy that can be targeted is seen. Some are never told to be shown, like the
                -- Pyramids.
                if c.targetable and not c.shown and not c.dead then
                    c.shown = true
                    self:update_enemy_visibility(index)
                end
            elseif bit == 4 then c.active = value ~= 0
            end
        elseif self.AI_MEMORY_REGISTERS[field] then
            c.ai_memory = c.ai_memory or {}
            c.ai_memory[field] = value
            -- The idle animation of an enemy: a chocobo that eats a green lowers its head until the script says
            -- otherwise. The animations that a script requests go back to it when they end.
            if side == Battle.TargetGroup.ENEMIES and field == 0x80 and size > 0 then
                local entity = self:get_entity(side, index)
                if entity ~= nil then
                    local steps = BattleAnimations.get_scripts(self:get_model_name(side, index))[math.floor(value) % 256]
                    local name = nil
                    -- The number is the one of an animation script, which holds the animation to loop.
                    for _, step in ipairs(steps or {}) do
                        if step.type == "anim" then name = self:get_animation_name(side, index, step.number) break end
                    end
                    if name ~= nil then entity:set_default_animation(name) end
                end
            end
        elseif side == Battle.TargetGroup.ENEMIES and field == 0x270 and size > 0 then
            -- The row: it changes what the melee attacks can reach.
            c.row = math.floor(value) % 256
        elseif side == Battle.TargetGroup.ENEMIES and self.AI_ENEMY_STATS[field] ~= nil and size > 0 then
            local stat = self.AI_ENEMY_STATS[field]
            c.stats[stat.name] = math.floor(value) % stat.limit
            if field == 0x180 then c.stats.hp = math.min(c.stats.hp, c.stats.hp_max) end
        elseif side == Battle.TargetGroup.ENEMIES and field == 0x160 and size == 3
            and math.floor(value) % 4294967296 > 0
        then
            -- The scripts set the HP of the enemies: it is not damage or healing that is shown.
            c.stats.hp = math.min(c.stats.hp_max, math.floor(value) % 4294967296)
            self:update_near_death(side, index)
        elseif field >= 0x160 and field < 0x180 and size == 3 then
            -- HP.
            local stats = self:get_combat_stats(side, index)
            local difference = stats.hp - math.floor(value)
            if difference ~= 0 then self:apply_damage(side, index, difference, false) end
        elseif field >= 0x140 and field < 0x150 and size == 2 then
            -- MP.
            local stats = self:get_combat_stats(side, index)
            local difference = stats.mp - math.floor(value)
            if difference ~= 0 then self:apply_damage(side, index, difference, true) end
        end
    end,

    --- Decodes a text of the FF7 encoding.
    ai_decode_text = function(self, bytes)
        local text = {}
        local i = 1
        while i <= #bytes do
            local code = bytes:byte(i)
            -- Characters are the ASCII ones minus 0x20. The other codes are control codes.
            if code == 0xEA then
                -- The name of a member of the party: 0xEA, 0x00 and the index of the member (the first
                -- of the list is 0). The two bytes are not part of the text.
                local member = (bytes:byte(i + 2) or 0) + 1
                if self.party ~= nil and self.party[member] ~= nil then
                    table.insert(text, self:get_combatant_name(Battle.TargetGroup.PARTY, member))
                end
                i = i + 2
            elseif code <= 0x5F then table.insert(text, string.char(code + 0x20))
            elseif code == 0xE0 or code == 0xE1 then table.insert(text, " ")
            end
            i = i + 1
        end
        return table.concat(text)
    end,

    --- The interface the AI scripts use to talk to the battle.
    ai_host = nil,

    --- Creates the interface of the AI interpreter, once.
    get_ai_host = function(self)
        if self.ai_host ~= nil then return self.ai_host end
        local ui = self
        local host = {}
        function host:read_global(address, size) return ui:ai_read_global(self.owner, address) end
        function host:write_global(address, size, value) ui:ai_write_global(self.owner, address, size, value) end
        function host:read_actor(actor, field, size) return ui:ai_read_actor(actor, field, size) end
        function host:write_actor(actor, field, size, value) ui:ai_write_actor(actor, field, size, value, self.owner) end
        function host:random(n) return math.random(0, n - 1) end
        function host:mp_cost(id)
            local attack = ui:get_attack_data(id)
            return attack ~= nil and attack.mp or 0
        end
        function host:text(owner, bytes)
            local text = ui:ai_decode_text(bytes)
            print("AI text: " .. text)
            -- The text is an action of the queue, shown after the actions that were requested
            -- before it in the script. Some scripts follow it with an action of type 0x24, which
            -- does nothing more.
            ui:ai_queue_text(owner, text)
        end
        function host:memory_bank(write, offset)
            -- Access to the game variables (the same addresses as Read and Write of the world map):
            -- the value at 0x2010 is stored there, or read from there. The bosses keep here, for
            -- example, that they have been defeated.
            if write then Write(offset, math.floor(ui.ai_membank or 0) % 256)
            else ui.ai_membank = Read(offset)
            end
        end
        function host:action(owner, kind, id) ui:ai_action(owner, kind, id) end
        function host:copy_actor(source, destination) ui:ai_copy_actor(source, destination) end
        self.ai_host = host
        return host
    end,

    --- Queues a text of an AI script, to be shown in its turn in the queue.
    ai_queue_text = function(self, owner, text)
        local side, index = self:ai_combatant_of(owner)
        if side == nil then return end
        local text_action = {
            actor = index, actor_side = side, text = text, no_atb = true,
            allow_dead = self.ai_counter == true, is_counter = self.ai_counter == true,
        }
        if self.ai_counter then
            local position = self.ai_counter_count + 1
            table.insert(self.action_queue, math.min(position, #self.action_queue + 1), text_action)
            self.ai_counter_count = position
        else table.insert(self.action_queue, text_action)
        end
        self.ai_queued = (self.ai_queued or 0) + 1
    end,

    --- Queues something that a script asks for after its actions, to be done in its turn in the queue.
    ai_queue_deferred = function(self, owner, call)
        local side, index = self:ai_combatant_of(owner)
        if side == nil then do return end end
        local deferred_action = {
            actor = index, actor_side = side, deferred = call, no_atb = true,
            allow_dead = self.ai_counter == true, is_counter = self.ai_counter == true,
        }
        if self.ai_counter then
            local position = self.ai_counter_count + 1
            table.insert(self.action_queue, math.min(position, #self.action_queue + 1), deferred_action)
            self.ai_counter_count = position
        else table.insert(self.action_queue, deferred_action)
        end
    end,

    --- Handles an action requested by a script.
    ai_action = function(self, owner, kind, id)
        local side, index = self:ai_combatant_of(owner)
        if side == nil then do return end end
        if side == Battle.TargetGroup.PARTY then
            self:ai_member_action(index, kind, id)
            do return end
        end
        if kind == BattleAI.ACTION.RUN_SCRIPT then
            self:ai_run(owner, id)
            do return end
        end
        if kind == BattleAI.ACTION.SHOW_TEXT then do return end end
        if kind ~= BattleAI.ACTION.ENEMY_ATTACK then do return end end
        -- Targets: the actors of the mask, all of the side of the first one.
        local mask = math.floor(self.ai_targets or 0)
        local group, list = nil, {}
        for actor = 0, 31 do
            if math.floor(mask / 2 ^ actor) % 2 == 1 then
                local target_side, target_index = self:ai_combatant_of(actor)
                if target_side ~= nil and (group == nil or group == target_side) then
                    group = target_side
                    table.insert(list, target_index)
                end
            end
        end
        if group == nil then do return end end
        -- An attack that always hits all of its targets (Matra Magic) hits all the ones that can be hit of the side,
        -- whoever the script chose.
        local multiple = false
        local attack = self:get_attack_data(id)
        if attack ~= nil and attack.target ~= nil and attack.target.default_multiple == 1 and attack.target.toggle_multiple ~= 1 then
            local members = group == Battle.TargetGroup.PARTY and self.party or self.enemies
            local widened = {}
            for i = 1, #members do
                local alive = members[i].dead == false and self:is_targetable(group, i)
                local chosen = false
                for _, picked in ipairs(list) do if picked == i then chosen = true end end
                if chosen or alive then table.insert(widened, i) end
            end
            list = widened
            multiple = true
        end
        -- The animation of the attack is the one of the enemy slot that has it.
        local script = nil
        if side == Battle.TargetGroup.ENEMIES then
            local source = battle_manager:get_enemy(index - 1)
            for slot = 0, source:get_attack_count() - 1 do
                if source:get_attack(slot) == id then
                    script = source:get_attack_animation(slot)
                    break
                end
            end
            if script ~= nil and script < 0 then script = nil end
        end
        local action = {
            actor = index, actor_side = side, type = Battle.ActionType.COMMAND, command = 1,
            attack_id = id, script = script,
            target_type = (#list == 1 and not multiple) and Battle.TargetType.SINGLE or Battle.TargetType.GROUP,
            target_group = group, target_list = list, target_index = (#list == 1 and not multiple) and list[1] or nil,
            allow_dead = self.ai_counter == true, is_counter = self.ai_counter == true,
        }
        if self.ai_counter then
            -- Counterattacks go before the other actions, but keep the order they were requested in.
            local position = self.ai_counter_count + 1
            table.insert(self.action_queue, math.min(position, #self.action_queue + 1), action)
            self.ai_counter_count = position
        else table.insert(self.action_queue, action)
        end
        self.ai_queued = (self.ai_queued or 0) + 1
    end,

    --- Runs one of the AI scripts of an actor.
    --
    -- @param slot 0 init, 1 main, 2 general counter, 3 death counter, 4 physical counter, 5 magic
    -- counter, 6 battle end, 7 pre-turn, 8 to 15 events.
    -- @return True if the actor has a script in that slot.
    ai_run = function(self, owner, slot)
        local side, index = self:ai_combatant_of(owner)
        if side ~= Battle.TargetGroup.ENEMIES then return false end
        local code = battle_manager:get_enemy(index - 1):get_ai_script(slot)
        if code == nil or code == "" then return false end
        -- Scripts set the targets before an action; they start from nothing.
        local previous_targets, previous_revived = self.ai_targets, self.ai_revived
        self.ai_targets = 0
        self.ai_revived = {}
        -- The lists of who is alive and dead are the ones of the start of the script: what it
        -- changes while it runs doesn't change them.
        local previous_lists = self.ai_lists
        self.ai_lists = nil
        local lists = {}
        for _, address in ipairs({0x2080, 0x2090, 0x20A0, 0x20B0}) do
            lists[address] = self:ai_read_global(owner, address)
        end
        -- In the script of its own death an enemy is still one of the living ones of its side: the Elfadunks that
        -- go with a Chocobo count their group with themselves in it (two is the last of them) to tell that it is caught.
        if slot == BattleAI.SLOT.COUNTER_DEATH and self.enemies[index].dead == true then
            local bit = 2 ^ owner
            if math.floor(lists[0x2090] / bit) % 2 == 1 then lists[0x2090] = lists[0x2090] - bit end
            if math.floor(lists[0x2080] / bit) % 2 == 0 then lists[0x2080] = lists[0x2080] + bit end
        end
        self.ai_lists = lists
        BattleAI.run_safe(code, owner, self:get_ai_host())
        self.ai_lists = previous_lists
        self.ai_targets = previous_targets
        -- An enemy that comes back but is left out of reach, like a broken Pyramid, is not seen.
        for _, revived in ipairs(self.ai_revived) do
            local enemy = self.enemies[revived]
            if not enemy.targetable then
                enemy.shown = false
                self:update_enemy_visibility(revived)
            end
        end
        self.ai_revived = previous_revived
        return true
    end,

    --- Number of the command of the items, as the enemy scripts see it.
    AI_ITEM_COMMAND = 4,

    --- Prepares the AI of the battle: clears the variables and runs the initialization scripts.
    ai_setup = function(self)
        BattleAI.reset()
        self.ai_targets = 0
        self.ai_queued = 0
        self.ai_counter = false
        self.ai_counter_count = 0
        self.ai_end_battle = false
        self.start_checked = false
        self.trap_kind = BattleStatus.TRAP.PYRAMID
        self.ai_end_flags = 0
        self.ai_last_action = 0
        self.ai_last_command = 0
        self.ai_last_elements = 0
        for i = 1, #self.enemies do self:ai_run(self:ai_actor_of(Battle.TargetGroup.ENEMIES, i), BattleAI.SLOT.INIT) end
        -- Which enemies have been targetable counts from here: the scripts can hide one for good
        -- before the battle starts, like the torso of one of the Bizarro Sephiroth fights.
        for _, enemy in ipairs(self.enemies) do enemy.was_targetable = enemy.targetable ~= false end
    end,

    --- Lets the AI scripts of an enemy decide its turn.
    --
    -- @return True if the enemy has AI scripts and they were used, false to use a random attack.
    ai_take_turn = function(self, index)
        local owner = self:ai_actor_of(Battle.TargetGroup.ENEMIES, index)
        local source = battle_manager:get_enemy(index - 1)
        if source:get_ai_script(BattleAI.SLOT.MAIN) == "" then return false end
        self.ai_counter = false
        self.ai_queued = 0
        self:ai_run(owner, BattleAI.SLOT.PRE_TURN)
        self:ai_run(owner, BattleAI.SLOT.MAIN)
        self.enemies[index].atb = 0
        -- Without actions, the enemy skips the turn. Otherwise it waits for them to be executed.
        if self.ai_queued > 0 then self.enemies[index].waiting = true
        -- A script can end the battle without an action: a Chocobo that is caught leaves it.
        elseif self.action_executing ~= true then self:check_battle_end()
        end
        return true
    end,

    --- Runs the counter scripts of an enemy after it's attacked.
    --
    -- @param attacker_side Side of the attacker, and attacker_index its index.
    -- @param kind The formula of the attack: 1 physical, 2 magical.
    ai_after_hit = function(self, attack, attacker_side, attacker_index, target_index, dead)
        local enemy = self.enemies[target_index]
        local owner = self:ai_actor_of(Battle.TargetGroup.ENEMIES, target_index)
        local attacker = 2 ^ self:ai_actor_of(attacker_side, attacker_index)
        local formula = math.floor(attack.damage.formula or 0)
        enemy.ai_prev_attacker = attacker
        if formula == 1 then enemy.ai_prev_physical = attacker else enemy.ai_prev_magical = attacker end
        self.ai_last_action = attack.id >= 0 and attack.id or 0
        -- The command and the item: the Chocobos look for the greens that they are given.
        self.ai_last_command = 0
        if attack.item_id ~= nil then
            self.ai_last_command, self.ai_last_action = self.AI_ITEM_COMMAND, attack.item_id
        end
        local elements = 0
        for _, element in ipairs(attack.elements or {}) do elements = elements + 2 ^ element end
        self.ai_last_elements = elements
        -- Counterattacks go before everything else in the queue.
        self.ai_counter = true
        -- An enemy doesn't counterattack while the actions of its own turn are still waiting in the
        -- queue: the Guard Scorpion would use the laser before it has raised its tail.
        local busy = false
        for _, queued in ipairs(self.action_queue) do
            if queued.actor == target_index and (queued.actor_side or Battle.TargetGroup.PARTY) == Battle.TargetGroup.ENEMIES
              and not queued.is_counter then
                busy = true
            end
        end
        -- What an enemy is given as an item (the greens of a Chocobo) is not left out: the turn that it had decided
        -- is lost, as if the decision had been made when its turn came, so a Chocobo that has just been fed does
        -- not run away with the action that it had queued before the green reached it.
        if busy and not dead and attack.item_id ~= nil then
            for i = #self.action_queue, 1, -1 do
                local queued = self.action_queue[i]
                if queued.actor == target_index and (queued.actor_side or Battle.TargetGroup.PARTY) == Battle.TargetGroup.ENEMIES
                  and not queued.is_counter then
                    table.remove(self.action_queue, i)
                end
            end
            enemy.waiting = false
            busy = false
        end
        if busy and not dead then
            self.ai_counter = false
            return
        end
        if not dead then
            self:ai_run(owner, BattleAI.SLOT.COUNTER_GENERAL)
            if formula == 1 then self:ai_run(owner, BattleAI.SLOT.COUNTER_PHYSICAL)
            else self:ai_run(owner, BattleAI.SLOT.COUNTER_MAGIC)
            end
        else
            -- The actions that the script queues are the final attacks of the enemy, not the ones it had queued.
            local before = {}
            for _, queued in ipairs(self.action_queue) do before[queued] = true end
            self:ai_run(owner, BattleAI.SLOT.COUNTER_DEATH)
            for _, queued in ipairs(self.action_queue) do
                if not before[queued] and queued.actor == target_index
                  and (queued.actor_side or Battle.TargetGroup.PARTY) == Battle.TargetGroup.ENEMIES then
                    queued.death_script = true
                end
            end
            -- The script of the death queues the final attack of the enemy: it stays until it is done.
            if self:has_queued_action(Battle.TargetGroup.ENEMIES, target_index) then enemy.final_wait = true end
        end
        self.ai_counter = false
    end,

    --- Tells if there is an action in the queue for a combatant.
    has_queued_action = function(self, side, index)
        for _, queued in ipairs(self.action_queue) do
            if queued.actor == index and (queued.actor_side or Battle.TargetGroup.PARTY) == side then return true end
        end
        return false
    end,

    --- Queues an attack for an enemy whose ATB is full.
    --
    -- The attack is picked at random between the ones of the enemy.
    -- TODO: Use the enemy AI scripts.
    -- @param index Enemy index in {@see enemies}.
    queue_enemy_action = function(self, index)
        if self:acts_by_itself(Battle.TargetGroup.ENEMIES, index) then
            self:queue_auto_action(Battle.TargetGroup.ENEMIES, index)
            do return end
        end
        -- The AI scripts of the enemy decide, if it has any.
        if self:ai_take_turn(index) then do return end end
        local source = battle_manager:get_enemy(index - 1)
        local attack_id, script = nil, nil
        local count = source:get_attack_count()
        if count > 0 then
            local slot = math.random(0, count - 1)
            attack_id = source:get_attack(slot)
            script = source:get_attack_animation(slot)
            if script < 0 then script = nil end
        end
        local attack = self:get_attack_data(attack_id) or self.basic_attack
        -- Enemy attacks aimed at "enemies" are aimed at the party, the other ones at the enemies
        -- (restoring, buffs...).
        local target_group = Battle.TargetGroup.PARTY
        if attack.target.default_enemy == 0 then target_group = Battle.TargetGroup.ENEMIES end
        local list = target_group == Battle.TargetGroup.PARTY and self.party or self.enemies
        local candidates = {}
        for i = 1, #list do
            if list[i].dead == false and self:is_targetable(target_group, i) then table.insert(candidates, i) end
        end
        if #candidates == 0 then do return end end
        local target_index = nil
        if attack.target.default_multiple ~= 1 then target_index = candidates[math.random(1, #candidates)] end
        table.insert(self.action_queue, {
            actor = index,
            actor_side = Battle.TargetGroup.ENEMIES,
            type = Battle.ActionType.COMMAND,
            command = 1,
            attack_id = attack_id,
            script = script,
            target_type = target_index == nil and Battle.TargetType.GROUP or Battle.TargetType.SINGLE,
            target_group = target_group,
            target_index = target_index,
        })
        -- Stop the enemy ATB from refilling until its action is done.
        self.enemies[index].atb = 0
        self.enemies[index].waiting = true
    end,

    --- Statuses that make a target be hit by the physical attacks (0x2404445 in ff7.exe), and by the magical ones
    -- (0x2004445, without Manipulate).
    PHYSICAL_AUTO_HIT = {BattleStatus.DEATH, BattleStatus.SLEEP, BattleStatus.CONFUSION, BattleStatus.STOP,
        BattleStatus.PETRIFY, BattleStatus.MANIPULATE, BattleStatus.PARALYSIS},
    MAGICAL_AUTO_HIT = {BattleStatus.DEATH, BattleStatus.SLEEP, BattleStatus.CONFUSION, BattleStatus.STOP,
        BattleStatus.PETRIFY, BattleStatus.PARALYSIS},

    --- Rolls if an attack hits, with the formulas of ff7.exe (0x5ddb20 physical, 0x5dddce magical).
    --
    -- Physical: the chance is the accuracy of the attack + dexterity / 4 of the attacker + the evade of the attacker
    -- - the evade of the target (see get_evade), minus 30% if the attacker has Fury, and it is rolled from 1 to
    -- 100 (it hits if the roll is lower). Darkness halves the accuracy of the attack. Luck lets attackers always
    -- hit (luck / 4 percent) and, for the attacks of enemies, lets party members always evade. Sleep, Stop,
    -- Confusion, Petrify, Paralysis, Manipulate and Death are always hit (before the luck rolls).
    -- Magical: the chance is the accuracy (minus 30% with Fury) + level of the attacker - level of the target / 2,
    -- after a roll against the magic evasion of the target (a percent). Reflect, and the statuses of
    -- the physical ones except Manipulate, make the target be hit. 255 or more of accuracy always hits.
    -- Elements: a target that nullifies or absorbs the attack, or dies by its element, is hit like the ones with
    -- those statuses. For attacks without power (the ones that only add statuses), a weakness doubles the
    -- accuracy and a resistance halves it.
    --
    -- @param formula Formula of the attack.
    -- @param accuracy Accuracy byte of the attack.
    -- @param element Element factor of the target against the attack (see get_element_factor), 1 if nil.
    -- @param power Power of the attack.
    -- @return True if the attack hits.
    roll_hit = function(self, formula, accuracy, attacker_side, attacker_index, target_side, target_index, element, power)
        if BattleFormulas.hit_kind(formula) == nil then return true end
        local a = self:get_combat_stats(attacker_side, attacker_index)
        local t = self:get_combat_stats(target_side, target_index)
        local function any(list)
            for _, id in ipairs(list) do
                if self:has_status(target_side, target_index, id) then return true end
            end
            return false
        end
        return BattleFormulas.roll_hit({
            formula = formula, accuracy = accuracy, element = element, power = power,
            attacker = {
                level = a.level, dex = a.dex, luck = self:get_luck(attacker_side, attacker_index),
                evade = self:get_evade(attacker_side, attacker_index),
                fury = self:has_status(attacker_side, attacker_index, BattleStatus.FURY),
                darkness = self:has_status(attacker_side, attacker_index, BattleStatus.DARKNESS),
                is_enemy = attacker_side == Battle.TargetGroup.ENEMIES,
            },
            target = {
                level = t.level, meva = t.meva, luck = self:get_luck(target_side, target_index),
                evade = self:get_evade(target_side, target_index),
                reflect = self:has_status(target_side, target_index, BattleStatus.REFLECT),
                auto_physical = any(self.PHYSICAL_AUTO_HIT), auto_magical = any(self.MAGICAL_AUTO_HIT),
                is_party = target_side == Battle.TargetGroup.PARTY,
            },
        })
    end,

    --- Gets the physical evade of a combatant: dexterity / 4 plus the evasion of the armor for a party member,
    -- its evade for an enemy. The evade modifier applies to the whole sum, the dexterity one doesn't count.
    get_evade = function(self, side, index)
        local stats = self:get_base_combat_stats(side, index)
        local evade = stats.eva
        if side == Battle.TargetGroup.PARTY then evade = evade + math.floor(stats.dex / 4) end
        local mods = self:get_combatant(side, index).stat_mods
        if mods ~= nil and mods.eva ~= nil then evade = evade + math.floor(evade * mods.eva / 100) end
        return evade
    end,

    --- Gets the stats a damage formula needs from a combatant.
    --
    -- @param side {@see Battle.TargetGroup.PARTY} or {@see Battle.TargetGroup.ENEMIES}.
    -- @param index Index in the party or enemy list.
    -- @return A table with level, str (attack), def, mag, mdef, hp, hp_max, mp.
    get_combat_stats = function(self, side, index)
        local stats = self:get_base_combat_stats(side, index)
        local mods = self:get_combatant(side, index).stat_mods
        if mods ~= nil then
            for kind, percent in pairs(mods) do
                if stats[kind] ~= nil then stats[kind] = stats[kind] + math.floor(stats[kind] * percent / 100) end
            end
        end
        return stats
    end,

    --- Changes a stat modifier of a combatant, a percentage (-100 to 100) of its stat as in ff7.exe (0x5c7e55).
    -- The modifiers last until the end of the battle.
    --
    -- @param kind Stat: str, mag, def, mdef, eva or dex.
    -- @param delta Percentage added to the modifier.
    change_stat_mod = function(self, side, index, kind, delta)
        local combatant = self:get_combatant(side, index)
        combatant.stat_mods = combatant.stat_mods or {}
        combatant.stat_mods[kind] = math.max(-100, math.min(100, (combatant.stat_mods[kind] or 0) + delta))
    end,

    --- Gets the stats of a combatant without the modifiers of the limits. See {@see get_combat_stats}.
    get_base_combat_stats = function(self, side, index)
        if side == Battle.TargetGroup.PARTY then
            local char = Characters[self.party[index].character]
            local stats = char.stats
            local str = stats.str.total or stats.str.base or 1
            -- The attack of the weapon is added to the strength (Characters.recalculate_stats: stats.atk).
            if stats.atk ~= nil then str = stats.atk
            elseif char.weapon ~= nil and Game.Items[char.weapon.id] ~= nil then
                str = str + (Game.Items[char.weapon.id].power or 0)
            end
            -- The weapon and the armor broken by a reel of the arena.
            local arena = self.party[index].arena or {}
            if arena.weapon_broken then str = math.floor(str / 2) end
            -- Defense, magic defense and the evasions include the armor (Characters.recalculate_stats).
            local result = {
                level = char.level or 1, str = str,
                def = math.floor((stats.def or stats.vit.total or stats.vit.base or 0) / (arena.armor_broken and 2 or 1)),
                mag = stats.mag.total or stats.mag.base or 1,
                mdef = stats.mdef or stats.spr.total or stats.spr.base or 0,
                dex = stats.dex.total or stats.dex.base or 0, eva = stats.eva or 0, meva = stats.meva or 0,
                hp = stats.hp.current, hp_max = self:get_stat_max(stats.hp),
                mp = stats.mp.current, mp_max = self:get_stat_max(stats.mp),
            }
            -- Transform has its own stats.
            for kind, value in pairs(self.party[index].merged_stats or {}) do
                if result[kind] ~= nil then result[kind] = value end
            end
            return result
        end
        local enemy = self.enemies[index]
        return {
            level = enemy.level, str = enemy.stats.str, def = enemy.stats.def, mag = enemy.stats.mag,
            mdef = enemy.stats.spr, hp = enemy.stats.hp, hp_max = enemy.stats.hp_max, mp = enemy.stats.mp,
            mp_max = enemy.stats.mp_max, dex = enemy.stats.dex or 0, eva = enemy.stats.eva or 0, meva = enemy.stats.meva or 0,
        }
    end,

    --- Gets the luck of a combatant.
    get_luck = function(self, side, index)
        if side == Battle.TargetGroup.PARTY then
            local merged = self.party[index].merged_stats
            if merged ~= nil and merged.lck ~= nil then return merged.lck end
            local stats = Characters[self.party[index].character].stats
            return stats.lck.total or stats.lck.base or 0
        end
        return self.enemies[index].stats.lck or 0
    end,

    --- Checks if a combatant has Long Range materia: its attacks don't lose power from the rows.
    has_long_range = function(self, side, index)
        return side == Battle.TargetGroup.PARTY and self.party[index].independent ~= nil and self.party[index].independent.long_range
    end,

    --- Gets the priority of an action in the queue: the higher goes first. The counters come before the
    -- limits, and the limits before everything else. This rule is not read from ff7.exe, whose
    -- queue is a plain one: it is what the game feels like (a limit is executed as soon as the
    -- action in progress ends).
    get_action_priority = function(self, action)
        if action.is_counter then return 2 end
        if action.limit ~= nil then return 1 end
        return 0
    end,

    --- Puts an action in the queue after the ones that have the same priority or a higher one.
    insert_by_priority = function(self, action)
        local priority = self:get_action_priority(action)
        local position = #self.action_queue + 1
        for i, other in ipairs(self.action_queue) do
            if self:get_action_priority(other) < priority then
                position = i
                break
            end
        end
        table.insert(self.action_queue, position, action)
    end,

    --- Takes the use of All or Mega All of an action that was widened to all the targets.
    --
    -- @return False if it can't be paid anymore.
    spend_all = function(self, action, attack)
        if action.target_type ~= Battle.TargetType.GROUP or action.is_counter or action.sneak_attack or action.ai_member then return true end
        -- Actions that always hit all the targets. The spells that All can widen have the "default multiple" flag
        -- too, together with the "toggle multiple" one.
        local natural = attack.target.default_multiple == 1
          and (attack.target.toggle_multiple ~= 1 or action.item_id ~= nil)
        if natural or (action.attack_id == nil and (action.command == 24 or action.command == 26)) then return true end
        local member = self.party[action.actor]
        if action.links ~= nil and (action.links.all or 0) > 0 and attack.target.toggle_multiple == 1 then
            -- The uses belong to the materia the All is linked to, so all its spells share them.
            local group = action.links.all_group or action.attack_id
            local used = member.all_used[group] or 0
            if used < action.links.all then
                member.all_used[group] = used + 1
                return true
            end
        end
        if self:mega_all_left(member) > 0 then
            member.mega_all_used = member.mega_all_used + 1
            return true
        end
        return false
    end,

    --- Gets the times a character can still use Mega All (All on every action) in this battle.
    mega_all_left = function(self, member)
        if member == nil or member.independent == nil then return 0 end
        return member.independent.mega_all - (member.mega_all_used or 0)
    end,

    --- Looks for a party member that covers another one that was attacked: an ally with Cover materia
    -- takes the attack, by chance, for a member with critical HP (a quarter of the maximum or less).
    --
    -- @return The index of the member that covers it, nil if nobody does.
    find_cover = function(self, target)
        local stats = self:get_combat_stats(Battle.TargetGroup.PARTY, target)
        if self.party[target].dead or stats.hp > stats.hp_max / 4 then return nil end
        for index = 1, #self.party do
            local member = self.party[index]
            if index ~= target and not member.dead and member.independent ~= nil and member.independent.cover > 0
              and not self:is_frozen(Battle.TargetGroup.PARTY, index) and math.random() * 100 < member.independent.cover then
                return index
            end
        end
        return nil
    end,

    --- Is a party member in the back row? A back attack swaps the rows for the battle.
    --
    -- @param index Index of the party member.
    party_back_row = function(self, index)
        local member = self.party[index]
        return (Characters[member.character].back_row == true) ~= (member.row_swapped == true)
    end,

    --- Checks if a combatant is in the back row.
    is_back_row = function(self, side, index)
        if side == Battle.TargetGroup.PARTY then return self:party_back_row(index) end
        return not battle_manager:get_enemy(index - 1):is_front()
    end,

    --- Gets how an enemy reacts to the elements of an attack.
    --
    -- @return The damage factor: 1 normal, 2 double, 0.5 half, 0 nullified, negative absorbed (it
    -- heals), 10 or more kills, -10 or less heals everything. Party members react as their armor,
    -- accessory and Elemental materia say (half, nullified or absorbed).
    get_element_factor = function(self, attack, side, index)
        if side == Battle.TargetGroup.PARTY then
            local defense = self.party[index].effects.elements.defense
            local factor = 1
            for _, element in ipairs(attack.elements or {}) do
                local mode = defense[element]
                if mode == Characters.ELEMENT_MODE.ABSORB then factor = factor * -1
                elseif mode == Characters.ELEMENT_MODE.NULLIFY then factor = 0
                elseif mode == Characters.ELEMENT_MODE.HALF then factor = factor * 0.5
                end
            end
            return factor
        end
        local source = battle_manager:get_enemy(index - 1)
        local factor = 1
        for _, element in ipairs(attack.elements or {}) do
            for e = 0, source:get_element_count() - 1 do
                if source:get_element(e) == element then factor = factor * source:get_element_factor(e) end
            end
        end
        return factor
    end,

    --- Calculates the result of an attack on a target.
    --
    -- Formulas as in the original game: 1 is physical, 2 is magical (modifier 5 heals, 3 takes a
    -- fraction of the current HP). Level attacks (8) only apply their effects, and some of formula 6 are done. The rest do no damage.
    -- Hit chance, criticals, rows and defending are handled.
    -- @param attack Attack data, as in {@see get_attack_data}.
    -- @param target_count Number of targets of the action (several of them reduce the damage).
    -- @return A table: hit (false if the attack misses), amount (positive damages, negative heals),
    -- mp (true if the amount is for MP).
    calculate_attack = function(self, attack, attacker_side, attacker_index, target_side, target_index, target_count)
        local data = attack.damage
        local formula, modifier, power = math.floor(data.formula or 0), math.floor(data.modifier or 0), data.power or 0
        local result = {hit = true, amount = 0, mp = (data.damage_mp or 0) == 1, extra_mp = 0}
        -- A party member that faces away (back attacks) is hit from behind by the first attack of an enemy: the
        -- physical ones always hit and do double damage (the back damage multiplier of the party is 16 / 8 in
        -- ff7.exe, 0x5cf7d1 and 0x5de6e0), and the member turns around, as the attacks do in 0x5de2c6.
        local from_behind = attacker_side == Battle.TargetGroup.ENEMIES and target_side == Battle.TargetGroup.PARTY
          and self.party[target_index] ~= nil and self.party[target_index].facing_away == true
        if from_behind then
            self.party[target_index].facing_away = false
            self:turn_to_enemies(target_index, false)
        end
        -- Fixed damage (Coin): it always hits and nothing changes it.
        if data.fixed_damage ~= nil then
            result.amount = data.fixed_damage
            return result
        end
        local is_item = attack.item == true
        -- Limit breaks (11) are physical attacks that check the hit chance but never are critical.
        local no_critical = false
        if formula == 11 then formula = 1; no_critical = (data.always_critical or 0) ~= 1 end
        -- Level attacks (L4 Suicide, L5 Death...): the accuracy holds the divisor, and they only affect
        -- the targets whose level is a multiple of it (a divisor of 0 affects all). Then they do the
        -- damage of their modifier (L4 Suicide: 31/32 of the current HP) and apply their effects.
        local level_attack = formula == 8
        if level_attack then
            local divisor = math.floor((data.accuracy or 0) * 255 + 0.5)
            local level = self:get_combat_stats(target_side, target_index).level
            if divisor > 0 and level % divisor ~= 0 then
                result.hit = false
                return result
            end
            formula = 2
            data = {formula = 2, modifier = modifier, power = power, accuracy = 1}
        end
        -- Accuracy is stored as the original byte divided by 255 (older installs stored 0 or 1, so 0 is treated
        -- as 1). Only the physical (1, 6, 10) and the magical (2, 7) formulas roll to hit, as in ff7.exe.
        local byte = (data.accuracy or 1) <= 0 and 255 or math.floor((data.accuracy or 1) * 255 + 0.5)
        local element = self:get_element_factor(attack, target_side, target_index)
        local always_hits = from_behind and BattleFormulas.hit_kind(formula) == "physical"
        if not always_hits and not self:roll_hit(formula, byte, attacker_side, attacker_index, target_side, target_index, element, data.no_damage and 1 or power) then
            result.hit = false
            return result
        end
        local a = self:get_combat_stats(attacker_side, attacker_index)
        local t = self:get_combat_stats(target_side, target_index)
        local function attacker_has(id) return self:has_status(attacker_side, attacker_index, id) end
        local function target_has(id) return self:has_status(target_side, target_index, id) end
        -- Everyone's Grudge and Aire Tam Storm read the character that is the target.
        local kills, materia_count = 0, 0
        if formula == 6 and not is_item then
            local target_char = target_side == Battle.TargetGroup.PARTY and Characters[self.party[target_index].character] or nil
            if target_char ~= nil then
                kills = target_char.kills or 0
                for _, equip in ipairs({target_char.weapon, target_char.armor}) do
                    for m = 0, 7 do
                        if equip ~= nil and equip.materia ~= nil and equip.materia[m] ~= nil then materia_count = materia_count + 1 end
                    end
                end
            end
        end
        -- Time Damage reads the time played.
        local play_time = (formula == 6 and modifier == 11) and timer:get_play_time() or 0
        local amount
        amount, result.mp, result.extra_mp = BattleFormulas.base_amount({
            formula = formula, modifier = modifier, power = power, is_item = is_item, a = a, t = t, mp = result.mp,
            restores = (data.restore or 0) == 1, mp_damage = data.mp_damage, revives = self:attack_revives(attack),
            attack_bonus = data.attack_bonus, kills = kills, materia_count = materia_count,
            escapes = Battle.get_escapes(), play_time = play_time,
            attacker_small = attacker_has(BattleStatus.SMALL), attacker_frog = attacker_has(BattleStatus.FROG),
            attacker_berserk = attacker_has(BattleStatus.BERSERK),
        })
        -- Short range attacks do half the damage from or to the back row.
        local short_range_penalty = false
        if formula == 1 and not is_item then
            short_range_penalty = (attack.target.short_range or 0) == 1
              and not self:has_long_range(attacker_side, attacker_index)
              and (self:is_back_row(attacker_side, attacker_index) or self:is_back_row(target_side, target_index))
        end
        local critical
        amount, critical = BattleFormulas.finish_amount(amount, {
            formula = formula, modifier = modifier, is_item = is_item, power_bonus = data.power_bonus,
            target_count = target_count, target = attack.target, weapon_critical = data.critical,
            -- Lucky Girl makes every hit critical.
            always_critical = attacker_has(BattleStatus.LUCKY_GIRL) and 1 or data.always_critical, no_critical = no_critical,
            luck = self:get_luck(attacker_side, attacker_index), a_level = a.level, t_level = t.level,
            target_defending = self:is_defending(target_side, target_index), short_range_penalty = short_range_penalty,
            target_barrier = target_has(BattleStatus.BARRIER), target_m_barrier = target_has(BattleStatus.M_BARRIER),
            target_sadness = target_has(BattleStatus.SADNESS), target_peerless = target_has(BattleStatus.PEERLESS),
            element = self:get_element_factor(attack, target_side, target_index), t_hp_max = t.hp_max,
        })
        if from_behind and not is_item and BattleFormulas.hit_kind(formula) == "physical" and amount > 0 then amount = amount * 2 end
        result.amount = amount
        if critical then result.critical = true end
        if result.extra_mp < 0 then result.extra_mp = math.ceil(result.extra_mp) end
        return result
    end,

    --- Checks if a party slot has a character with data, so it can fight.
    --
    -- @param id Character ID in the party slot, nil if empty.
    -- @return True if the character can be loaded into the battle.
    has_character_data = function(self, id)
        if id == nil then return false end
        if Characters[id] == nil or Characters[id].stats == nil then
            print("Battle: no data for the party character " .. tostring(id) .. ", it won't fight.")
            return false
        end
        return true
    end,

    --- Gets a combatant from its side and index.
    get_combatant = function(self, side, index)
        if side == Battle.TargetGroup.PARTY then return self.party[index] end
        return self.enemies[index]
    end,

    --- Checks if a combatant has a status.
    has_status = function(self, side, index, id)
        local combatant = self:get_combatant(side, index)
        return combatant ~= nil and combatant.status ~= nil and combatant.status[id] ~= nil
    end,

    --- Checks if a status stops the ATB of a combatant.
    is_frozen = function(self, side, index)
        for id, _ in pairs(BattleStatus.FROZEN) do
            if self:has_status(side, index, id) then return true end
        end
        return false
    end,

    --- Gets how fast the ATB of a combatant fills: 1 is normal, 0 is stopped.
    get_atb_rate = function(self, side, index)
        if self:is_frozen(side, index) then return 0 end
        -- A manipulated enemy only acts on the turns of its controller.
        if side == Battle.TargetGroup.ENEMIES and self.enemies[index] ~= nil and self.enemies[index].manipulated_by ~= nil then return 0 end
        local rate = 1
        if self:has_status(side, index, BattleStatus.HASTE) then rate = rate * 2 end
        if self:has_status(side, index, BattleStatus.SLOW) then rate = rate * 0.5 end
        return rate
    end,

    --- Gets the base step of the battle clock, from the battle speed of the configuration (0 fast to 10 slow).
    -- It is the B of {@see get_atb_speed}.
    get_battle_base = function(self)
        local speed = 5
        if MenuSettings ~= nil and MenuSettings.config ~= nil then speed = MenuSettings.config.battle_speed or 5 end
        return 65536 / (2 * (120 + (speed * 255 / 10) * 480 / 256))
    end,

    --- Gets how many time units per second a timed status of a combatant counts down.
    --
    -- As in ff7.exe (0x4351da and 0x433932): Stop uses the base step B, Paralysis, Barrier, Sleep, Regen,
    -- Shield and the others the step of the combatant (B x 2, x 4 with haste, x 1 with slow or stop), and
    -- Slow-numb and Death Sentence use 34 x the same factor, with units of 4096 instead of 8192.
    get_status_speed = function(self, side, index, id)
        local base = self:get_battle_base()
        local factor = 2
        if self:has_status(side, index, BattleStatus.SLOW) then factor = 1
        elseif self:has_status(side, index, BattleStatus.HASTE) then factor = 4
        end
        if self:has_status(side, index, BattleStatus.STOP) then factor = 1 end
        local steps = self.ATB_STEPS_PER_SECOND
        if id == BattleStatus.STOP then return steps * base / 8192 end
        if id == BattleStatus.D_SENTENCE or id == BattleStatus.SLOW_NUMB then return steps * (34 * factor) / 4096 end
        return steps * (base * factor) / 8192
    end,

    --- ATB steps per second (the speed formula of the original game is per step). Tuned by feel, not
    -- read from the exe: the old battle.lua used 30, which was too slow in game, and 72 (30 * 2.4)
    -- was confirmed as the right speed on 2026-11-17.
    ATB_STEPS_PER_SECOND = 72,

    --- Gets how much the ATB of a combatant fills per second, in the scale used here (0 to 255).
    --
    -- As in the original game (ff7.exe 0x433932 and 0x43853c). The ATB has 65535 steps, and each
    -- step adds (dex + 50 for the party, dex for enemies) * 2 * rate * base / average, where base is
    -- 65536 / (2 * (120 + battle speed * 480 / 256)) and the average is the average dex of the
    -- enemies plus 50 (so strong enemies slow the party down). The rate is 1 normally, 2 with haste
    -- and 0.5 with slow.
    get_atb_speed = function(self, side, index)
        local rate = self:get_atb_rate(side, index)
        if rate <= 0 then return 0 end
        local base = self:get_battle_base()
        local dex
        if side == Battle.TargetGroup.PARTY then
            dex = Characters[self.party[index].character].stats.dex.total + 50
        else
            dex = self.enemies[index].stats.dex
        end
        local average = self.enemy_dex_average or 50
        local per_step = dex * 2 * rate * base / average
        return per_step * self.ATB_STEPS_PER_SECOND / 257
    end,

    --- Gets the name of a combatant, for messages.
    get_combatant_name = function(self, side, index)
        if side == Battle.TargetGroup.PARTY then return Characters[self.party[index].character].name end
        return self.enemies[index].name
    end,

    --- Gives a status to a combatant, or renews it if it already has it.
    set_status = function(self, side, index, id)
        local combatant = self:get_combatant(side, index)
        local now = timer:get_game_time_total()
        local units = BattleStatus.UNITS[id]
        if combatant.status[id] == nil then
            print(self:get_combatant_name(side, index) .. " gets " .. (BattleStatus.NAME[id] or tostring(id)))
        end
        combatant.status[id] = {remaining = units, last = now, next_tick = now + BattleStatus.TICK}
        self:save_lasting_status(side, index, id, true)
        for _, other in ipairs(BattleStatus.REMOVES[id] or {}) do self:clear_status(side, index, other) end
        -- Those that can't act lose the control of who manipulates them.
        if side == Battle.TargetGroup.ENEMIES and BattleStatus.FROZEN[id] then self:release_manipulation(index) end
        self:status_changed(side, index)
    end,

    --- Keeps Fury and Sadness in the status list of the character, as they remain after the battle.
    save_lasting_status = function(self, side, index, id, present)
        if side ~= Battle.TargetGroup.PARTY or (id ~= BattleStatus.FURY and id ~= BattleStatus.SADNESS) then do return end end
        local char = Characters[self.party[index].character]
        if char.status == nil then char.status = {} end
        for key = #char.status, 1, -1 do
            if char.status[key] == id then table.remove(char.status, key) end
        end
        if present then table.insert(char.status, id) end
    end,

    --- Kernel attacks that hold the data of limits, by the technique that the character refers to. Tifa's
    -- limits (149 to 155) are the attacks 98 to 104 of the kernel. TODO: The other characters' limit data
    -- is not in the kernel (ff7.exe loads it from somewhere else when the battle starts).
    LIMIT_ATTACK_DATA = {[149] = 98, [150] = 99, [151] = 100, [152] = 101, [153] = 102, [154] = 103, [155] = 104},

    --- Animations of the party models that are empty in battle.lgp (the limit ones come from magic.lgp).
    LIMIT_MISSING_FIRST = 42,
    LIMIT_MISSING_LAST = 51,

    --- Files of magic.lgp with the animations of the limits, by the prefix of the model and the position of the
    -- technique. The installer converts them into the animations "<prefix>_<file>_00" to "_07", that the scripts
    -- of the limits refer to as the animations 44 to 51. Same table as LimitAnimationFiles in BattleDataInstaller.cpp.
    LIMIT_ANIMATION_FILES = (function()
        local cloud = {"blaver", "kyou", "limcl2", "limcl6", "limcl3", "limcl7", "limcl4"}
        local barret = {"hvshot", "limbr5", "limbr2", "limbr6", "limbr3", "limbr7", "limbr4"}
        return {
            rt = cloud, si = cloud,
            -- Tifa has all of them in one file (animations 44 to 50, one for each technique).
            ru = {"limfast", "limfast", "limfast", "limfast", "limfast", "limfast", "limfast"},
            rv = {"iyash", "limea5", "limea2", "limea6", "limea3", "kodo", "limea4"},
            rw = {"limsled", "limrd5", "limsled", "limrd6", "limrd3", "limrd7", "limrd4"},
            rx = {"limyf1", "limyf5", "limyf2", "limyf6", "limyf3", "limyf7", "limyf4"},
            ry = {"dice"},
            rz = {"limcd1", "limcd5", "limcd2", "limcd6", "limcd3", "limcd7", "limcd4"},
            sb = barret, sc = barret, sd = barret, se = barret,
        }
    end)(),

    --- Number of the first animation script of the limits in the models of the party (60 in ff7.exe).
    LIMIT_FIRST_SCRIPT = 60,

    --- Gets the animation script of a limit technique.
    --
    -- As in ff7.exe (0x5c9524), it is 60 plus the position of the technique among the ones of its character,
    -- in the order of the limit levels. The scripts only exist in the models installed with the fixed
    -- installer (before, the characters had 32 scripts and the limits are in 60 and up).
    --
    -- @param index Index in the party.
    -- @param attack_id ID of the limit technique.
    -- @return The script number, nil if the model has no script for it.
    get_limit_script = function(self, index, attack_id)
        local position = self:get_limit_position(index, attack_id)
        if position == nil then return nil end
        local number = self.LIMIT_FIRST_SCRIPT + position
        local scripts = BattleAnimations.get_scripts(self:get_model_name(Battle.TargetGroup.PARTY, index))
        local steps = scripts ~= nil and scripts[number] or nil
        if steps == nil or #steps == 0 then return nil end
        local prefix = battle_manager:get_party_animation_prefix(index - 1)
        local files = self.LIMIT_ANIMATION_FILES[prefix]
        local tag = files ~= nil and files[position + 1] or nil
        if tag ~= nil then return number, tag end
        -- The animations 42 to 51 of the models are empty: the limits of most characters keep theirs in files of
        -- magic.lgp (limcl2.a00...) that are not installed yet, so those limits use the normal attack animation
        -- (the missing animations would only print errors).
        -- TODO: Install the limit animation files (see the memory notes).
        for _, step in ipairs(steps) do
            if step.type == "anim" and step.number >= self.LIMIT_MISSING_FIRST and step.number <= self.LIMIT_MISSING_LAST then
                return nil
            end
        end
        return number
    end,

    --- Gets the position of a limit technique among the ones of its character, from 0 and in the order of the
    -- limit levels. Nil if it isn't one of them.
    get_limit_position = function(self, index, attack_id)
        local definition = Game.Characters[self.party[index].character]
        if definition == nil then return nil end
        local position = 0
        for level = 1, 4 do
            local limit = definition.limits[level]
            for _, technique in ipairs(limit ~= nil and limit.techniques or {}) do
                if technique.command == attack_id then return position end
                position = position + 1
            end
        end
        return nil
    end,

    --- Number of the effect in the data of Tifa's limits. Its routine in ff7.exe only loads the files: every
    -- technique has its own effect, which the animation scripts start when the hit lands.
    TIFA_LIMIT_EFFECT = 21,

    --- Shows the effect of the hit of a limit, if it is one of Tifa's.
    play_limit_hit = function(self, current, action)
        local attack_id = action.limit_technique or action.attack_id
        local data = Game.Attacks[attack_id]
        if data == nil or data.effect ~= self.TIFA_LIMIT_EFFECT or self.party[action.actor] == nil then return end
        local position = self:get_limit_position(action.actor, attack_id)
        local recording = position ~= nil and EffectPlayer:load(position, EffectPlayer.LIMIT_HIT_PATH) or nil
        if recording == nil then return end
        current.pending = current.pending + 1
        UiContainer.BattleFx:play_recorded(
          recording, action.target_group, current.targets, function() end,
          function() current.pending = current.pending - 1 end,
          {side = Battle.TargetGroup.PARTY, index = action.actor, attack_id = attack_id}
        )
    end,

    --- Limits of formula 2 that are attacks, and use their data.
    LIMIT_DATA_ATTACKS = {[137] = true}, -- Mindblow (Grenade Bomb, 136, is physical)

    --- Limits whose damage goes to the MP of the targets (Mindblow).
    LIMIT_MP_DAMAGE = {[137] = true},

    --- Power of the limits that have no data and are not in SPECIAL_LIMITS (a normal attack of that power).
    LIMIT_FALLBACK_POWER = 40,

    --- Limits that are not attacks and are not in the kernel data, by the ID of the technique (the Aerith
    -- ones). They always affect a whole side. TODO: The amounts are estimates, and they have no visual effects.
    --  * target: "allies" or "enemies".
    --  * heal: power of the healing, (magic + level) * 6 + power * 22 HP for each ally.
    --  * full: HP and MP of the allies are filled.
    --  * cure: statuses of the allies that are cured.
    --  * statuses: statuses given to the targets (the enemies can be immune).
    --  * limit_bar: the limit bars of the allies, except the user, are filled.
    SPECIAL_LIMITS = {
        [145] = {target = "allies", limit_bar = true}, -- Fury Brand
    },

    --- Gets the special limit (one that is not an attack) of a technique, nil if it is an attack.
    --
    -- The limits of the kernel data that only heal, restore, or give and cure statuses are built from their
    -- data (ff7.exe, ids 128 to 183): formula 2 with modifier 2 is statuses only, 2 with modifier 4 heals a
    -- fraction (power / 32) of the maximum HP, and 0 with modifier 8 restores everything. The ones in
    -- SPECIAL_LIMITS are done by hand. Additional effects 22 and 23 (Red XIII) change stat modifiers of the user.
    --
    -- @param id Attack ID of the technique.
    get_special_limit = function(self, id)
        if self.SPECIAL_LIMITS[id] ~= nil then return self.SPECIAL_LIMITS[id] end
        local form = self:get_limit_form(id)
        if form ~= nil then return {target = "allies", self_only = true, form = form, statuses = {}, cures = {}} end
        local k = id ~= nil and (id >= 128 or self:is_slot_result(id)) and Game.Attacks[id] or nil
        if k == nil then return nil end
        local f, m = k.dmg_formula, k.dmg_modifier
        if not ((f == 2 and (m == 2 or m == 4)) or (f == 0 and m == 8)) then return nil end
        if k.target == nil then return nil end
        local special = {
            target = k.target.default_enemy == 1 and "enemies" or "allies",
            self_only = k.target.selectable == 0, statuses = {}, cures = {},
        }
        if f == 2 and m == 4 then special.heal_fraction = k.power end
        if f == 0 and m == 8 then special.full = true end
        -- Additional effects 22 (evade) and 23 (strength) change a stat modifier of the user by (modifier - 100) percent.
        local additional = k.additional
        if additional ~= nil and additional.modifier ~= nil then
            local kinds = {[22] = "eva", [23] = "str"}
            if kinds[additional.effect] ~= nil then
                special.user_mods = {{kind = kinds[additional.effect], delta = additional.modifier - 100}}
            end
        end
        if additional ~= nil and additional.effect == self.MERGE_EFFECT then special.merge = true end
        for _, entry in ipairs(k.status or {}) do
            if entry.mode == 1 then table.insert(special.cures, entry.status)
            else table.insert(special.statuses, entry.status) end
        end
        return special
    end,

    --- Additional effects of the Slots and of Toy Box.
    SLOTS_EFFECT = 15,
    TOY_BOX_EFFECT = 8,

    --- The symbols of the reels of the Slots, by their number in the data (ff7.exe, table at 0x910128): 0 is
    -- Cait Sith (a third of his face in each reel), then the bar, the crown, the heart, the star and the moogle.
    -- Each one is 32x48, and the window of a reel shows one (50 high).
    SLOT_CELL_HEIGHT = 48,
    SLOT_WINDOW_HEIGHT = 50,

    --- The reels move a position at this rate, and a symbol takes 8 positions. TODO: Estimated.
    SLOT_STEPS_PER_SECOND = 30,
    SLOT_POSITIONS = 8,

    --- Positions before the first reel can be stopped (ff7.exe, 0x6d82f1), and seconds the result is shown.
    SLOT_START_DELAY = 10,
    SLOT_RESULT_TIME = 1.0,

    --- Checks if a limit stops the reels before it is used (and their data is installed).
    is_slots_limit = function(self, id)
        local kernel = id ~= nil and id >= 128 and Game.Attacks ~= nil and Game.Attacks[id] or nil
        return Game.CaitSithSlots ~= nil and kernel ~= nil and kernel.additional ~= nil
          and kernel.additional.effect == self.SLOTS_EFFECT
    end,

    --- Checks if an attack is one of the results of the reels (not counting the summons).
    is_slot_result = function(self, id)
        local data = Game.CaitSithSlots
        if data == nil then return false end
        if id == data.other then return true end
        for _, line in ipairs(data.lines) do if line.attack == id then return true end end
        return false
    end,

    --- Checks if an attack is one of the summons that the reels can call.
    is_slot_summon = function(self, id)
        local data = Game.CaitSithSlots
        return data ~= nil and id ~= nil and id >= data.first_summon and id < data.first_summon + 16
    end,

    --- Removes the marks (a null byte and a quote) that start the names of the results of the reels.
    clean_name = function(self, name)
        return (tostring(name):gsub("^[%z%s']+", ""))
    end,

    --- Creates the reels, spinning.
    new_reels = function(self)
        local data = Game.CaitSithSlots
        local reels = {positions = {}, done = {}, pressed = 0, lucky = false, wait = self.SLOT_START_DELAY, slips = {}}
        for i = 1, 3 do
            reels.positions[i] = math.random(0, #data.strips[i] - 1) * self.SLOT_POSITIONS
            reels.done[i] = false
            reels.slips[i] = data.slip
        end
        return reels
    end,

    --- Gets the symbol that a reel shows in a row: 1 is the line that counts, 0 and 2 the ones above and below.
    -- A reel between two symbols shows the one that is coming.
    get_reel_symbol = function(self, reels, reel, row)
        local strip = Game.CaitSithSlots.strips[reel]
        local step = math.ceil(reels.positions[reel] / self.SLOT_POSITIONS)
        return strip[(row - step) % #strip + 1]
    end,

    --- Stops the next reel. With the first one it is decided if the player is lucky, by the chance of its symbol.
    --
    -- @return False if no reel can be stopped now.
    press_reels = function(self, reels)
        if reels.wait > 0 or reels.pressed >= 3 then return false end
        reels.pressed = reels.pressed + 1
        if reels.pressed == 1 then
            local one_in = Game.CaitSithSlots.chances[self:get_reel_symbol(reels, 1, 1)] or 1
            reels.lucky = math.random(1, one_in) == 1
        end
        return true
    end,

    --- Moves the reels one position.
    --
    -- As ff7.exe (0x6d8330): a stopped reel goes on until a symbol is in place. When lucky, the second and third
    -- reels then slip up to some symbols to show the same as the one before. When not, the third one passes over
    -- the symbol that would complete three of a kind.
    step_reels = function(self, reels)
        if reels.wait > 0 then reels.wait = reels.wait - 1 end
        for i = 1, 3 do
            if not reels.done[i] then
                if i > reels.pressed or reels.positions[i] % self.SLOT_POSITIONS ~= 0 then
                    reels.positions[i] = reels.positions[i] + 1
                else
                    local advance = false
                    if i > 1 then
                        local mine, previous = self:get_reel_symbol(reels, i, 1), self:get_reel_symbol(reels, i - 1, 1)
                        if reels.lucky then
                            if mine ~= previous and reels.slips[i] > 0 then
                                reels.slips[i] = reels.slips[i] - 1
                                advance = true
                            end
                        elseif i == 3 then
                            advance = mine == previous and previous == self:get_reel_symbol(reels, 1, 1)
                        end
                    end
                    if advance then reels.positions[i] = reels.positions[i] + 1
                    else reels.done[i] = true
                    end
                end
            end
        end
    end,

    --- Gets what the stopped reels give.
    --
    -- @param level Level of the user, which makes the better summons more likely.
    -- @return The attack.
    get_reels_result = function(self, reels, level)
        local data = Game.CaitSithSlots
        for _, line in ipairs(data.lines) do
            local matches = true
            for i = 1, 3 do if self:get_reel_symbol(reels, i, 1) ~= line.symbols[i] then matches = false end end
            if matches then
                if not line.summon then return line.attack end
                -- The summon (ff7.exe, 0x5df45a).
                local roll = 4
                for _ = 1, 4 do roll = roll + math.random(0, 9) end
                local summon = math.floor((roll + math.floor(level / 21)) / 2) - 4
                return data.first_summon + math.max(0, math.min(15, summon))
            end
        end
        return data.other
    end,

    --- Strips of the reels of the limit of Tifa (ff7.exe, 0x910190): 16 positions for each technique (the bit
    -- of the technique among the ones of her limit levels; 2, 5 and 8 are not used). 0 is a miss, 1 a hit and
    -- 2 a "Yeah!".
    TIFA_STRIPS = {
        [0] = {1, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
        [1] = {1, 0, 2, 2, 2, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
        [2] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        [3] = {1, 1, 0, 2, 2, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
        [4] = {1, 1, 1, 0, 2, 2, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1},
        [5] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        [6] = {1, 1, 1, 0, 0, 2, 0, 2, 0, 1, 1, 1, 1, 1, 1, 1},
        [7] = {1, 1, 1, 1, 0, 0, 2, 0, 2, 0, 0, 1, 1, 1, 1, 1},
        [8] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        [9] = {1, 1, 1, 1, 0, 0, 0, 2, 0, 0, 0, 0, 1, 1, 1, 1},
    },
    --- Pictures of the symbols of the reels of Tifa: a miss, a hit and a "Yeah!". Each one is 32x16, and the
    -- window of the reels shows three (50 high).
    TIFA_SYMBOLS = {[0] = "reels/miss.png", [1] = "reels/hit.png", [2] = "reels/yeah.png"},
    TIFA_CELL_HEIGHT = 16,
    TIFA_REEL_WIDTH = 32,

    --- Gets the techniques that Tifa has learned in the levels up to her limit level, in the order of their bits
    -- (ff7.exe, 0x6d91ce): each level has three, and the third one is not used.
    get_tifa_techniques = function(self, member)
        local char = Characters[member.character]
        local definition = Game.Characters[member.character]
        local list = {}
        for level = 1, char.limit.current do
            local techniques = definition.limits[level] ~= nil and definition.limits[level].techniques or {}
            for k, technique in ipairs(techniques) do
                if char.limit.learned[level] ~= nil and char.limit.learned[level][k] == true then
                    table.insert(list, {bit = 3 * (level - 1) + k - 1, level = level, index = k, command = technique.command})
                end
            end
        end
        return list
    end,

    --- Puts the Pyramids of Reno over the party members that they hold. Their enemies are at the formation
    -- positions (behind Reno), and the one that is shown when a member is trapped goes to that member.
    update_pyramids = function(self)
        if self.trap_kind ~= BattleStatus.TRAP.PYRAMID or self.enemies == nil then return end
        local taken = {}
        for _, enemy in ipairs(self.enemies) do
            local member = enemy.pyramid_member
            if member ~= nil then
                if enemy.dead or not self:has_status(Battle.TargetGroup.PARTY, member, BattleStatus.IMPRISONED) then
                    enemy.pyramid_member = nil
                else taken[member] = true
                end
            end
        end
        for member = 1, #self.party do
            if not taken[member] and self:has_status(Battle.TargetGroup.PARTY, member, BattleStatus.IMPRISONED) then
                for i, enemy in ipairs(self.enemies) do
                    if enemy.pyramid_member == nil and not enemy.dead and enemy.shown
                      and string.find(self:get_model_name(Battle.TargetGroup.ENEMIES, i), "pyramid", 1, true) then
                        enemy.pyramid_member = member
                        enemy.pyramid_waiting = nil
                        self:update_enemy_visibility(i)
                        local entity = self:get_entity(Battle.TargetGroup.ENEMIES, i)
                        if entity ~= nil then entity:set_transparent(true) end
                        break
                    end
                end
            end
        end
        for i, enemy in ipairs(self.enemies) do
            -- A Pyramid that is shown before it holds someone waits, so it isn't seen where its enemy is.
            local pyramid = enemy.pyramid_member == nil and not enemy.dead and enemy.shown
              and string.find(self:get_model_name(Battle.TargetGroup.ENEMIES, i), "pyramid", 1, true) ~= nil
            if (pyramid or false) ~= (enemy.pyramid_waiting or false) then
                enemy.pyramid_waiting = pyramid or nil
                self:update_enemy_visibility(i)
            end
            if enemy.pyramid_member ~= nil then
                local home = self.party[enemy.pyramid_member].home
                local entity = self:get_entity(Battle.TargetGroup.ENEMIES, i)
                if home ~= nil and entity ~= nil then entity:set_position(home.x, home.y, home.z) end
            end
        end
    end,

    --- Shows the reels of the limit of Tifa, one for each technique that she has learned.
    open_tifa_reels = function(self)
        ui_manager:get_widget("BattleUi.Container.Bottom.Target"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.List"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.Commands"):set_visible(false)
        local techniques = self:get_tifa_techniques(self.party[self.current_character_window])
        local reels = {
            owner = self.current_character_window, techniques = techniques, positions = {}, stopped = {}, pressed = 0,
            wait = self.SLOT_START_DELAY, time = 0,
        }
        for i = 1, #techniques do
            reels.positions[i] = math.random(0, 63)
            reels.stopped[i] = false
        end
        self.tifa_reels = reels
        self.window_state = "tifa_reels"
        -- As in ff7.exe, the reels are centred.
        local path = "BattleUi.Container.TifaReels"
        local window = ui_manager:get_widget(path)
        local left = (window:get_width() - #techniques * self.TIFA_REEL_WIDTH) / 2
        for reel = 1, 10 do
            local widget = ui_manager:get_widget(path .. ".Reel" .. reel)
            widget:set_visible(reel <= #techniques)
            widget:set_x(0, left + (reel - 1) * self.TIFA_REEL_WIDTH)
        end
        ui_manager:get_widget(path .. ".Shade"):set_x(0, left)
        ui_manager:get_widget(path .. ".Shade"):set_width(#techniques * self.TIFA_REEL_WIDTH)
        ui_manager:get_widget(path .. ".Frame"):set_x(0, left - 8)
        ui_manager:get_widget(path .. ".Frame"):set_width(#techniques * self.TIFA_REEL_WIDTH + 16)
        window:set_visible(true)
        self:draw_tifa_reels()
    end,

    --- Gets what a reel shows in a row (0, 1 and 2 from above; 1 is the line that counts): 0 miss, 1 hit, 2 Yeah.
    get_tifa_symbol = function(self, reels, reel, row)
        local strip = self.TIFA_STRIPS[reels.techniques[reel].bit]
        return strip[(row + 1 - math.floor(reels.positions[reel] / 4)) % 16 + 1]
    end,

    --- Draws the reels of Tifa (ff7.exe, 0x6d92f5): five rows of each one, moved down 4 for each position, in
    -- a window that shows three. The middle one is the one that counts (row 1 of get_tifa_symbol).
    draw_tifa_reels = function(self)
        local reels = self.tifa_reels
        local cell = self.TIFA_CELL_HEIGHT
        for reel = 1, #reels.techniques do
            local position = reels.positions[reel]
            local offset = (position % 4) * cell / 4
            for row = 0, 4 do
                self:place_reel_cell(
                  "BattleUi.Container.TifaReels.Reel" .. reel .. ".Row" .. row, offset + (row - 1) * cell + 1, cell,
                  self.SLOT_WINDOW_HEIGHT, self.TIFA_SYMBOLS[self:get_tifa_symbol(reels, reel, row - 1)]
                )
            end
        end
    end,

    --- Places a symbol of a reel in the window of the reel, cut where the window ends.
    --
    -- @param path Path of the sprite of the symbol.
    -- @param top Position of the top of the symbol in the window, outside of it if it is negative.
    -- @param height Height of the symbol.
    -- @param window Height of the window.
    -- @param image Picture of the symbol.
    place_reel_cell = function(self, path, top, height, window, image)
        local widget = ui_manager:get_widget(path)
        local from, to = math.max(top, 0), math.min(top + height, window)
        if to <= from then
            widget:set_visible(false)
            return
        end
        -- The pictures only change when the symbol does.
        self.reel_images = self.reel_images or {}
        if self.reel_images[path] ~= image then
            widget:set_image(image)
            self.reel_images[path] = image
        end
        widget:set_y(0, from)
        widget:set_height(to - from)
        widget:set_image_region(0, (from - top) / height, 1, (to - top) / height)
        widget:set_visible(true)
    end,

    close_tifa_reels = function(self)
        self.tifa_reels = nil
        ui_manager:get_widget("BattleUi.Container.TifaReels"):set_visible(false)
    end,

    --- Stops the next reel, when the first moments are over.
    press_tifa_reels = function(self, reels)
        if reels.wait > 0 or reels.pressed >= #reels.techniques then return false end
        reels.pressed = reels.pressed + 1
        reels.stopped[reels.pressed] = true
        return true
    end,

    --- Moves the reels a position (ff7.exe, 0x6d9486): a stopped one goes on until it is in place.
    step_tifa_reels = function(self, reels)
        if reels.wait > 0 then reels.wait = reels.wait - 1 end
        for i = 1, #reels.techniques do
            if not reels.stopped[i] or reels.positions[i] % 4 ~= 0 then reels.positions[i] = reels.positions[i] + 1 end
        end
    end,

    --- Spins the reels, and does what they show a moment after the last one stops.
    update_tifa_reels = function(self, delta)
        local reels = self.tifa_reels
        if reels == nil then return end
        if self.window_state ~= "tifa_reels" or self.current_character_window ~= reels.owner then
            self:close_tifa_reels()
            return
        end
        local finished = reels.pressed >= #reels.techniques
        if finished then
            for i = 1, #reels.techniques do if reels.positions[i] % 4 ~= 0 then finished = false end end
        end
        if finished then
            reels.shown = (reels.shown or 0) + delta
            if reels.shown >= self.SLOT_RESULT_TIME then self:finish_tifa_reels() end
            return
        end
        reels.time = reels.time + math.min(delta, 0.2) * self.SLOT_STEPS_PER_SECOND
        while reels.time >= 1 do
            reels.time = reels.time - 1
            self:step_tifa_reels(reels)
        end
        self:draw_tifa_reels()
    end,

    --- Queues the techniques of the reels that are not misses (ff7.exe, 0x5dcf2c: a miss still uses up its
    -- technique). If all of them are, the first technique is done as a hit.
    finish_tifa_reels = function(self)
        local reels = self.tifa_reels
        local chain = {}
        for i, technique in ipairs(reels.techniques) do
            local result = self:get_tifa_symbol(reels, i, 1)
            if result > 0 then
                table.insert(chain, {command = technique.command, level = technique.level, index = technique.index, yeah = result == 2})
            end
        end
        if #chain == 0 then
            local first = reels.techniques[1]
            chain[1] = {command = first.command, level = first.level, index = first.index, yeah = false}
        end
        self:close_tifa_reels()
        self.tifa_chain = chain
        self:queue_character_action()
    end,

    --- Shows the reels of the Slots in place of the target window.
    open_slots = function(self)
        ui_manager:get_widget("BattleUi.Container.Bottom.Target"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.List"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.Commands"):set_visible(false)
        self.reels = self:new_reels()
        self.reels.owner = self.current_character_window
        self.reels.time = 0
        self.window_state = "slots"
        ui_manager:get_widget("BattleUi.Container.Slots"):set_visible(true)
        self:draw_reels()
    end,

    --- Writes the symbols of the reels.
    --- Draws the reels of the Slots (ff7.exe, 0x6d833e): three symbols of each one, moved down 6 for each
    -- position, in a window that shows one, the one that counts (row 1 of get_reel_symbol).
    draw_reels = function(self)
        local cell = self.SLOT_CELL_HEIGHT
        for reel = 1, 3 do
            local position = self.reels.positions[reel]
            local strip = Game.CaitSithSlots.strips[reel]
            local step = math.floor(position / self.SLOT_POSITIONS)
            local offset = (position % self.SLOT_POSITIONS) * cell / self.SLOT_POSITIONS
            for row = 0, 2 do
                local symbol = strip[(row - step) % #strip + 1]
                local image = symbol == 0 and ("reels/cait_" .. reel .. ".png") or ("reels/slot_" .. symbol .. ".png")
                self:place_reel_cell(
                  "BattleUi.Container.Slots.Reel" .. reel .. ".Row" .. row, offset + (row - 1) * cell + 1, cell,
                  self.SLOT_WINDOW_HEIGHT, image
                )
            end
        end
    end,

    close_slots = function(self)
        self.reels = nil
        ui_manager:get_widget("BattleUi.Container.Slots"):set_visible(false)
    end,

    --- Spins the reels, and uses what they show a moment after the last one stops.
    update_slots = function(self, delta)
        local reels = self.reels
        if reels == nil then return end
        -- The one choosing can't anymore.
        if self.window_state ~= "slots" or self.current_character_window ~= reels.owner then
            self:close_slots()
            return
        end
        if reels.done[1] and reels.done[2] and reels.done[3] then
            reels.shown = (reels.shown or 0) + delta
            if reels.shown >= self.SLOT_RESULT_TIME then self:finish_slots() end
            return
        end
        reels.time = reels.time + math.min(delta, 0.2) * self.SLOT_STEPS_PER_SECOND
        while reels.time >= 1 do
            reels.time = reels.time - 1
            self:step_reels(reels)
        end
        self:draw_reels()
    end,

    --- Queues the action of what the reels show.
    finish_slots = function(self)
        local level = self:get_combat_stats(Battle.TargetGroup.PARTY, self.reels.owner).level
        local result = self:get_reels_result(self.reels, level)
        self:close_slots()
        self.slot_result = result
        self:queue_character_action()
    end,

    --- Makes an action of the Slots use what the reels show, aimed as its data says.
    apply_slot_result = function(self, action, result)
        -- The limit keeps its animation, except for the summons, which are cast.
        if not self:is_slot_summon(result) then action.limit_technique = action.attack_id end
        action.attack_id = result
        action.slot = true
        self:aim_form_action(action)
    end,

    --- Gives Toy Box the power of the toy that falls, one of seven (ff7.exe, 0x5dcc40).
    roll_toy = function(self, action, data)
        local kernel = Game.Attacks[action.attack_id]
        if kernel == nil or kernel.additional == nil or kernel.additional.effect ~= self.TOY_BOX_EFFECT then return end
        action.toy = action.toy or math.random(0, 6)
        data.damage.power = (action.toy + 4) * 8
    end,

    --- Dice is the only attack of formula 6 with modifier 8.
    is_dice = function(self, id)
        local kernel = id >= 128 and Game.Attacks ~= nil and Game.Attacks[id] or nil
        return kernel ~= nil and kernel.dmg_formula == 6 and kernel.dmg_modifier == 8
    end,

    --- Rolls the dice, once for each action.
    --
    -- As ff7.exe (0x5dece3): a die for each 10 levels (2 to 6), and the damage is the sum of their faces times
    -- 100 times the number of dice that show the most repeated face.
    get_dice_attack = function(self, action)
        if action.dice == nil then
            local level = self:get_combat_stats(Battle.TargetGroup.PARTY, action.actor).level
            action.dice = {}
            for i = 1, math.max(2, math.min(6, math.floor(level / 10))) do action.dice[i] = math.random(1, 6) end
        end
        local sum, most, counts = 0, 0, {}
        for _, face in ipairs(action.dice) do
            sum = sum + face
            counts[face] = (counts[face] or 0) + 1
            most = math.max(most, counts[face])
        end
        local data = self:kernel_attack_to_data(action.attack_id)
        data.damage.fixed_damage = math.min(9999, sum * most * 100)
        data.name = data.name .. "  " .. table.concat(action.dice, " ")
        return data
    end,

    --- Additional effect of the limits that transform the user, its modifier is the form.
    TRANSFORM_EFFECT = 3,

    --- Statuses that don't affect a transformed member (ff7.exe, 0x5df8fa and 0x4344ee).
    FORM_IMMUNITIES = {BattleStatus.CONFUSION, BattleStatus.FROG, BattleStatus.BERSERK},

    --- Highest maximum HP a form gives.
    FORM_HP_LIMIT = 9999,

    --- Number of the command that the AI of the transformed members uses, and of the first attack it asks for.
    FORM_COMMAND = 20,
    FORM_AI_FIRST_ATTACK = 0x70,

    --- Global address of the AI scripts with the form.
    FORM_AI_ADDRESS = 0x2038,

    --- Animation scripts of the two attacks in the models of the forms: the physical one and the other.
    FORM_SCRIPTS = {64, 65},

    --- Gets the form that a limit turns its user into, nil if it doesn't (or the data is not installed).
    get_limit_form = function(self, id)
        local kernel = id ~= nil and id >= 128 and Game.Attacks ~= nil and Game.Attacks[id] or nil
        if kernel == nil or kernel.additional == nil or kernel.additional.effect ~= self.TRANSFORM_EFFECT then return nil end
        if Game.Transformations == nil or Game.Transformations[kernel.additional.modifier] == nil then return nil end
        return kernel.additional.modifier
    end,

    --- Turns a party member into one of the forms until the battle ends or they die.
    --
    -- As ff7.exe (0x5df8ca): the form has its own model, changes the stats and the maximum HP, which is
    -- restored completely, and acts by itself.
    transform = function(self, index, form)
        local member = self.party[index]
        local data = Game.Transformations[form]
        if member == nil or data == nil or member.dead or member.form ~= nil then return end
        local side = Battle.TargetGroup.PARTY
        for _, id in ipairs(self.FORM_IMMUNITIES) do self:clear_status(side, index, id) end
        member.form = form
        local mods = {}
        for kind, percent in pairs(member.stat_mods or {}) do mods[kind] = percent end
        member.form_saved_mods = mods
        for kind, percent in pairs(data.mods) do self:change_stat_mod(side, index, kind, percent) end
        local hp = Characters[member.character].stats.hp
        member.form_saved_hp = {max = hp.max, base = hp.base}
        hp.max = math.min(self.FORM_HP_LIMIT, math.floor(self:get_stat_max(hp) * data.hp_multiply / data.hp_divide))
        hp.current = hp.max
        self:remove_from_command_queue(index)
        self:set_party_form_model(index, data.model)
        self:update_near_death(side, index)
        self:update_party_bars(index)
        self:show_max_hp(index, hp.max)
        print(self:get_combatant_name(side, index) .. " transforms")
    end,

    --- Takes a party member out of its form.
    revert_form = function(self, index)
        local member = self.party[index]
        if member == nil or member.form == nil then return end
        member.form = nil
        member.stat_mods = member.form_saved_mods
        local hp = Characters[member.character].stats.hp
        hp.max, hp.base = member.form_saved_hp.max, member.form_saved_hp.base
        hp.current = math.min(hp.current, self:get_stat_max(hp))
        self:set_party_form_model(index, "")
        self:update_party_bars(index)
        self:show_max_hp(index, hp.base)
    end,

    --- Writes the maximum HP of a party member in the battle window.
    show_max_hp = function(self, index, value)
        local widget = ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(index) .. ".Right.Hp.HpMax")
        widget:set_text(string.format("%5d", value))
    end,

    --- Takes all the party members out of their forms: nothing of them stays after the battle.
    revert_forms = function(self)
        for i = 1, #(self.party or {}) do self:revert_form(i) end
        self:unmerge_party()
    end,

    --- Additional effect of Transform, one of the results of the reels of Cait Sith.
    MERGE_EFFECT = 16,

    --- Limits of the HP and MP that Transform adds up, and of the stats it averages.
    MERGE_HP_LIMIT = 9999,
    MERGE_MP_LIMIT = 999,
    MERGE_STAT_LIMIT = 255,

    --- Transform: the other members leave the battle, and the user gets the HP and MP of all of them added up,
    -- and their stats averaged and changed by the percents of the data (ff7.exe, 0x5df547).
    --
    -- @param index Index of the user in the party.
    merge_party = function(self, index)
        local user = self.party[index]
        local percents = Game.CaitSithSlots ~= nil and Game.CaitSithSlots.merge or nil
        if user == nil or user.dead or percents == nil or self.merged ~= nil then return end
        local side = Battle.TargetGroup.PARTY
        local sums, count = {}, 0
        local hp, mp, hp_max, mp_max = 0, 0, 0, 0
        for i = 1, #self.party do
            local stats = self:get_base_combat_stats(side, i)
            stats.lck = self:get_luck(side, i)
            for kind in pairs(percents) do sums[kind] = (sums[kind] or 0) + (stats[kind] or 0) end
            hp, mp = hp + stats.hp, mp + stats.mp
            hp_max, mp_max = hp_max + stats.hp_max, mp_max + stats.mp_max
            count = count + 1
        end
        local merged = {}
        for kind, percent in pairs(percents) do
            -- The divisions of the original round towards zero.
            local average = math.floor(sums[kind] / count)
            local bonus = average * percent / 100
            bonus = bonus < 0 and math.ceil(bonus) or math.floor(bonus)
            merged[kind] = math.min(self.MERGE_STAT_LIMIT, average + bonus)
        end
        local stats = Characters[user.character].stats
        self.merged = {
            index = index, count = count,
            hp = {max = stats.hp.max, base = stats.hp.base}, mp = {max = stats.mp.max, base = stats.mp.base},
        }
        stats.hp.max = math.min(self.MERGE_HP_LIMIT, hp_max)
        stats.hp.current = math.min(stats.hp.max, hp)
        stats.mp.max = math.min(self.MERGE_MP_LIMIT, mp_max)
        stats.mp.current = math.min(stats.mp.max, mp)
        user.merged_stats = merged
        self:grow_merged(index)
        for i = 1, #self.party do
            if i ~= index then
                local member = self.party[i]
                self:remove_from_command_queue(i)
                -- Out of the battle: it doesn't act and nothing can be aimed at it.
                member.absent, member.dead = true, true
                member.atb, member.held, member.waiting, member.acting = 0, nil, false, false
                self:set_party_present(i, false)
            end
        end
        self:update_near_death(side, index)
        self:update_party_bars(index)
        self:show_max_hp(index, stats.hp.max)
    end,

    --- Brings back the members that left with Transform. All of them get an even part of the HP and MP that the
    -- user has left (ff7.exe, 0x430e3f).
    unmerge_party = function(self)
        local merged = self.merged
        if merged == nil then return end
        self.merged = nil
        local user = self.party[merged.index]
        user.merged_stats = nil
        self:set_merged_scale(merged.index, 1)
        local stats = Characters[user.character].stats
        local hp = user.dead and 0 or math.floor(stats.hp.current / merged.count)
        local mp = math.floor(stats.mp.current / merged.count)
        stats.hp.max, stats.hp.base = merged.hp.max, merged.hp.base
        stats.mp.max, stats.mp.base = merged.mp.max, merged.mp.base
        for i = 1, #self.party do
            local member = self.party[i]
            local own = Characters[member.character].stats
            own.hp.current = math.min(hp, self:get_stat_max(own.hp))
            own.mp.current = math.min(mp, self:get_stat_max(own.mp))
            member.dead = own.hp.current <= 0
            if member.absent then
                member.absent = nil
                member.status = {}
                self:set_party_present(i, true)
            end
            self:update_party_bars(i)
            self:show_max_hp(i, self:get_stat_max(own.hp))
        end
    end,

    --- Frames per second of the battle effects.
    GROW_FRAMES_PER_SECOND = 15,

    --- The scale that is normal in the original.
    GROW_NORMAL_SCALE = 4096,

    --- The user of Transform grows, as its effect does (ff7.exe, 0x5d41b0 and 0x5bd8dd).
    grow_merged = function(self, index)
        local grow = Game.CaitSithSlots ~= nil and Game.CaitSithSlots.grow or nil
        if grow == nil then return end
        local merged = self.merged
        for frame = 1, grow.frames do
            table.insert(self.delayed_calls, {
                time = timer:get_game_time_total() + frame / self.GROW_FRAMES_PER_SECOND,
                call = function()
                    -- Not if the battle ended meanwhile.
                    if self.merged == merged then
                        self:set_merged_scale(index, 1 + grow.step * frame / self.GROW_NORMAL_SCALE)
                    end
                end,
            })
        end
    end,

    --- Sets the size of the model of a party member, 1 is its own.
    set_merged_scale = function(self, index, factor)
        local entity = self:get_entity(Battle.TargetGroup.PARTY, index)
        if entity == nil then return end
        local scale = factor * EffectPlayer.UNIT
        entity:set_scale(scale, scale, scale)
    end,

    --- Shows or hides a party member: the model and the row of the window.
    set_party_present = function(self, index, present)
        local entity = self:get_entity(Battle.TargetGroup.PARTY, index)
        if entity ~= nil then entity:set_visible(present) end
        ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(index)):set_visible(present)
    end,

    --- Changes the model of a party member and leaves it idle, an empty name goes back to its own.
    set_party_form_model = function(self, index, model)
        local side = Battle.TargetGroup.PARTY
        battle_manager:set_party_model(index - 1, model)
        -- What was being played was for the other model.
        self.animation_queues[tostring(side) .. "_" .. tostring(index)] = nil
        local entity = self:get_entity(side, index)
        local name = self:get_animation_name(side, index, 0)
        if entity ~= nil and name ~= nil then
            entity:set_animation_speed(BattleAnimations.SPEED)
            entity:play_animation(name)
        end
    end,

    --- Character that fights by itself, following the AI script of the kernel: Sephiroth in the flashbacks.
    AI_CHARACTER = 10,

    --- Checks if a member of the party fights by itself, following its AI script.
    is_ai_member = function(self, index)
        local member = self.party[index]
        return member ~= nil and member.character == self.AI_CHARACTER and Game.CharacterAi ~= nil
          and Game.CharacterAi[member.character] ~= nil and Game.CharacterAi[member.character].main ~= nil
    end,

    --- Runs a script of the AI of a member of the party.
    run_member_ai = function(self, index, which)
        local code = (Game.CharacterAi[self.party[index].character][which] or ""):gsub("%x%x", function(byte) return string.char(tonumber(byte, 16)) end)
        if code == "" then return end
        local owner = self:ai_actor_of(Battle.TargetGroup.PARTY, index)
        -- The same as the scripts of the enemies: they start with no targets, and see the lists of who is alive and
        -- dead as they were when they started.
        local previous_targets, previous_lists = self.ai_targets, self.ai_lists
        self.ai_targets = 0
        self.ai_lists = nil
        local lists = {}
        for _, address in ipairs({0x2080, 0x2090, 0x20A0, 0x20B0}) do lists[address] = self:ai_read_global(owner, address) end
        self.ai_lists = lists
        BattleAI.run_safe(code, owner, self:get_ai_host())
        self.ai_lists = previous_lists
        self.ai_targets = previous_targets
    end,

    --- Types of the actions that the AI scripts of the characters request.
    MEMBER_ACTION = {ATTACK = 1, MAGIC = 2},

    --- Handles an action requested by the script of a member of the party: an attack, or a spell by its attack number.
    ai_member_action = function(self, index, kind, id)
        local mask = math.floor(self.ai_targets or 0)
        local group, list = nil, {}
        for actor = 0, 31 do
            if math.floor(mask / 2 ^ actor) % 2 == 1 then
                local target_side, target_index = self:ai_combatant_of(actor)
                if target_side ~= nil and (group == nil or group == target_side) then
                    group = target_side
                    table.insert(list, target_index)
                end
            end
        end
        if group == nil then do return end end
        -- The spells of the script hit all the targets it aims at, with no All materia to pay.
        local action = {actor = index, actor_side = Battle.TargetGroup.PARTY, automatic = true, ai_member = true}
        if kind == self.MEMBER_ACTION.ATTACK then
            action.type, action.command = Battle.ActionType.COMMAND, 1
        elseif kind == self.MEMBER_ACTION.MAGIC then
            action.type, action.command, action.attack_id = Battle.ActionType.ATTACK, 2, id
            local attack = self:get_attack_data(id)
            -- The spells that hit everybody hit all the ones that can be hit of the side.
            if attack ~= nil and attack.target ~= nil and attack.target.default_multiple == 1 and attack.target.toggle_multiple ~= 1 then
                local members = group == Battle.TargetGroup.PARTY and self.party or self.enemies
                list = {}
                for i = 1, #members do
                    if members[i].dead == false and self:is_targetable(group, i) then table.insert(list, i) end
                end
                action.target_type = Battle.TargetType.GROUP
            end
        else
            do return end
        end
        if #list == 0 then do return end end
        action.target_group, action.target_list = group, list
        if action.target_type == nil then
            action.target_type = #list == 1 and Battle.TargetType.SINGLE or Battle.TargetType.GROUP
        end
        if action.target_type == Battle.TargetType.SINGLE then action.target_index = list[1] end
        table.insert(self.action_queue, action)
    end,

    --- Runs the init script of the AI of a member of the party, once.
    start_member_ai = function(self, index)
        local member = self.party[index]
        if not member.ai_started then
            member.ai_started = true
            self:run_member_ai(index, "init")
        end
    end,

    --- Queues the action that the AI script of a member of the party chooses.
    queue_ai_member_action = function(self, index)
        local member = self.party[index]
        self:start_member_ai(index)
        local before = #self.action_queue
        self:run_member_ai(index, "main")
        if #self.action_queue > before then member.acting = true end
    end,

    --- Runs the AI script of a transformed member.
    --
    -- @return The position (1 or 2) of the attack of the form that it chooses, nil if it chooses nothing.
    choose_form_attack = function(self, index)
        local form = self.party[index].form
        local code = (Game.TransformationAi or ""):gsub("%x%x", function(byte) return string.char(tonumber(byte, 16)) end)
        local chosen = nil
        local host = {
            read_global = function(_, address) if address == self.FORM_AI_ADDRESS then return form end return 0 end,
            write_global = function() end,
            read_actor = function() return 0 end,
            write_actor = function() end,
            random = function(_, count) return math.random(0, count - 1) end,
            action = function(_, _, kind, id)
                if kind == self.FORM_COMMAND then chosen = id - self.FORM_AI_FIRST_ATTACK - form * 2 + 1 end
            end,
        }
        BattleAI.run_safe(code, self:ai_actor_of(Battle.TargetGroup.PARTY, index), host)
        return chosen
    end,

    --- Queues the action of a transformed member: the one of the two attacks of the form that its AI chooses.
    queue_form_action = function(self, index)
        local member = self.party[index]
        local position = self:choose_form_attack(index)
        local attack_id = position ~= nil and Game.Transformations[member.form].attacks[position] or nil
        if attack_id == nil then return end
        local action = {
            actor = index, actor_side = Battle.TargetGroup.PARTY, type = Battle.ActionType.ATTACK, automatic = true,
            command = self.FORM_COMMAND, attack_id = attack_id, script = self.FORM_SCRIPTS[position],
        }
        if not self:aim_form_action(action) then return end
        table.insert(self.action_queue, action)
        member.acting = true
    end,

    --- Aims the action of a transformed member as its data says: all the enemies, or one at random.
    --
    -- @return False if there is nobody to aim at.
    aim_form_action = function(self, action)
        local target = self:get_action_attack(action).target or {}
        action.target_group = target.default_enemy ~= 0 and Battle.TargetGroup.ENEMIES or Battle.TargetGroup.PARTY
        if target.default_multiple == 1 then
            action.target_type, action.target_index = Battle.TargetType.GROUP, nil
            return true
        end
        action.target_type = Battle.TargetType.SINGLE
        action.target_index = self:random_living(action.target_group)
        return action.target_index ~= nil
    end,

    --- Additional effect of the attacks that another one follows, its modifier is the second one (Satan Slam).
    FOLLOW_UP_EFFECT = 24,

    --- Gets the action of the second attack of an attack of a transformed member.
    --
    -- @return The action, aimed, or nil if there is no second attack to do.
    get_follow_up = function(self, action)
        if action.follow_up or action.command ~= self.FORM_COMMAND or self.party[action.actor].dead then return nil end
        local first = Game.Attacks[action.attack_id]
        local additional = first ~= nil and first.additional or nil
        if additional == nil or additional.effect ~= self.FOLLOW_UP_EFFECT or Game.Attacks[additional.modifier] == nil then
            return nil
        end
        local follow = {
            actor = action.actor, actor_side = action.actor_side, type = action.type, command = action.command,
            script = action.script, attack_id = additional.modifier, automatic = true, follow_up = true, no_atb = true,
        }
        if not self:aim_form_action(follow) then return nil end
        return follow
    end,

    --- Puts the second attack next in the queue. For when the effect of the first one doesn't do it.
    queue_follow_up = function(self, action)
        local follow = self:get_follow_up(action)
        if follow ~= nil then table.insert(self.action_queue, 1, follow) end
    end,

    --- Does the second attack at the second hit of the effect of the first one, as in the original.
    apply_second_attack = function(self, current)
        if current.followed or not current.hit_done then return end
        local follow = self:get_follow_up(current.action)
        if follow == nil then return end
        current.followed = true
        -- As a repetition: the targets that the first attack killed are left out.
        self:apply_hit_pass(current, follow, self:get_action_attack(follow), 2)
    end,

    --- Statuses that Breath of the Earth and Pulse of Life don't cure (the good ones, death and Near Death).
    KEPT_STATUSES = {
        [BattleStatus.DEATH] = true, [BattleStatus.NEAR_DEATH] = true, [BattleStatus.HASTE] = true,
        [BattleStatus.REGEN] = true, [BattleStatus.BARRIER] = true, [BattleStatus.M_BARRIER] = true,
        [BattleStatus.REFLECT] = true, [BattleStatus.DUAL] = true, [BattleStatus.SHIELD] = true,
        [BattleStatus.PEERLESS] = true,
    },

    --- Runs one of the limits of SPECIAL_LIMITS: the character casts, and the effect lands at the end.
    run_special_limit = function(self, current, action)
        local special = self:get_special_limit(action.attack_id)
        local index = action.actor
        self:use_limit(action)
        self:show_message(self:clean_name(Game.Attacks[action.attack_id].name), true)
        local aura_ok, aura_error = pcall(function()
            UiContainer.BattleFx:start_aura(1, Battle.TargetGroup.PARTY, index)
        end)
        if not aura_ok then print("Battle aura: " .. tostring(aura_error)) end
        -- The effect is not a normal hit.
        current.hit_done = true
        current.pending = 1
        local applied = false
        local function apply()
            if applied then return end
            applied = true
            -- The side of the limit, or the opposite one if the caster is confused.
            local group = action.target_group
            -- Curing Death (Pulse of Life) reaches the dead allies too.
            for _, mod in ipairs(special.user_mods or {}) do
                self:change_stat_mod(Battle.TargetGroup.PARTY, index, mod.kind, mod.delta)
            end
            if special.merge then self:merge_party(index) end
            local targets = current.targets
            for _, id in ipairs(special.cures or {}) do
                if id == BattleStatus.DEATH and group == Battle.TargetGroup.PARTY then
                    targets = {}
                    for i = 1, #self.party do table.insert(targets, i) end
                end
            end
            for _, t in ipairs(targets) do
                if special.heal ~= nil then
                    local stats = self:get_combat_stats(Battle.TargetGroup.PARTY, index)
                    local amount = (stats.mag + stats.level) * 6 + special.heal * 22
                    self:apply_damage(group, t, debug_party_amount(-amount), false)
                end
                if special.heal_fraction ~= nil then
                    local stats = self:get_combat_stats(group, t)
                    self:apply_damage(group, t, debug_party_amount(-math.floor(stats.hp_max * special.heal_fraction / 32)), false)
                end
                -- Curing Death (Pulse of Life) brings the dead back.
                for _, id in ipairs(special.cures or {}) do
                    if id == BattleStatus.DEATH and self:get_combatant(group, t).dead then self:revive(group, t) end
                end
                if special.full then
                    local stats = self:get_combat_stats(group, t)
                    self:apply_damage(group, t, -(stats.hp_max - stats.hp), false)
                    self:apply_damage(group, t, -(stats.mp_max - stats.mp), true)
                end
                for _, id in ipairs(special.cures or {}) do
                    if id ~= BattleStatus.DEATH then self:clear_status(group, t, id) end
                end
                if special.cure then
                    local ids = {}
                    for id, _ in pairs(self:get_combatant(group, t).status) do table.insert(ids, id) end
                    for _, id in ipairs(ids) do
                        if not self.KEPT_STATUSES[id] then self:clear_status(group, t, id) end
                    end
                end
                if special.statuses ~= nil and #special.statuses > 0 then
                    local effects = {}
                    for _, id in ipairs(special.statuses) do table.insert(effects, {id = id, chance = 1, mode = "inflict"}) end
                    self:apply_attack_effects({effects = effects}, group, t)
                end
                if special.limit_bar and t ~= index then
                    local char = Characters[self.party[t].character]
                    if char.limit ~= nil and not self.party[t].dead then
                        char.limit.bar = 255
                        self:update_limit(t)
                    end
                end
            end
        end
        -- With a recorded effect, the limit applies when it hits.
        local recording = EffectPlayer:find({id = action.attack_id})
        if special.form ~= nil then recording = nil end
        local started = false
        local function start()
            if recording == nil then apply() return end
            if started then return end
            started = true
            current.pending = current.pending + 1
            local ended = false
            local function finish()
                if not ended then ended = true current.pending = current.pending - 1 end
            end
            local ok, err = pcall(function()
                UiContainer.BattleFx:play_recorded(
                  recording, action.target_group, current.targets, apply, finish,
                  {side = Battle.TargetGroup.PARTY, index = index}
                )
            end)
            if not ok then
                print("Battle effect: " .. tostring(err))
                apply()
                finish()
            end
        end
        local function transform()
            if special.form ~= nil then self:transform(index, special.form) end
        end
        local played = self:play_script(
          Battle.TargetGroup.PARTY, index, self:get_script_number(Battle.TargetGroup.PARTY, index, "magic"), false,
          start, function() start() current.pending = current.pending - 1 transform() end, nil
        )
        if not played then
            current.pending = 0
            start()
            transform()
        end
        self:update_action(timer:get_game_time_total())
    end,

    --- Colours of the pink windows of the limits (top-left, top-right, bottom-right and bottom-left corner).
    LIMIT_WINDOW_COLOURS = {{1, 0.55, 0.8}, {1, 0.4, 0.7}, {0.6, 0.12, 0.4}, {0.8, 0.25, 0.55}},

    --- Sets the colours of a window of the battle: the pink ones of the limits, or the normal ones of the
    -- configuration.
    --
    -- @param path Path of the window widget.
    -- @param pink True for the limit colours.
    set_window_pink = function(self, path, pink)
        local colours = {}
        if pink then
            for _, corner in ipairs(self.LIMIT_WINDOW_COLOURS) do
                for channel = 1, 3 do colours[#colours + 1] = corner[channel] end
            end
        else
            local config = MenuSettings ~= nil and MenuSettings.config ~= nil and MenuSettings.config.window_colours or nil
            config = config or {{0, 0, 178}, {0, 0, 127}, {0, 0, 32}, {0, 0, 79}}
            for _, corner in ipairs(config) do
                for channel = 1, 3 do colours[#colours + 1] = corner[channel] / 255 end
            end
        end
        ui_manager:get_widget(path .. ".Center"):set_colours(
            colours[1], colours[2], colours[3], colours[4], colours[5], colours[6],
            colours[7], colours[8], colours[9], colours[10], colours[11], colours[12]
        )
    end,

    --- Shows a text in the message window of the top of the screen.
    --
    -- @param text The message.
    -- @param pink True for the pink window of the limits.
    -- @param keep True to leave it until another message, or an empty one, replaces it. Otherwise it
    -- goes away by itself.
    show_message = function(self, text, pink, keep)
        local empty = text == nil or text == ""
        self:set_window_pink("BattleUi.Container.Message", pink == true)
        ui_manager:get_widget("BattleUi.Container.Message.Name"):set_text(empty and "" or text)
        -- The window is only there while it has something to say.
        ui_manager:get_widget("BattleUi.Container.Message"):set_visible(not empty)
        self.message_until = nil
        if not empty and keep ~= true then
            self.message_until = timer:get_game_time_total() + self:get_message_time()
        end
    end,

    --- Gets the statuses that a hit of an attack would cure on a target: the physical formulas wake up, cure
    -- Confusion and end the manipulation (ff7.exe, 0x5ddb20). Magic doesn't.
    --
    -- @return A list of status IDs, empty if the attack isn't physical.
    get_physical_cures = function(self, attack, side, index)
        local formula = attack.damage.formula
        local cures = {}
        if formula == 1 or formula == 6 or formula == 10 or formula == 11 then
            for _, id in ipairs({BattleStatus.SLEEP, BattleStatus.CONFUSION, BattleStatus.MANIPULATE}) do
                if self:has_status(side, index, id) then table.insert(cures, id) end
            end
        end
        return cures
    end,

    --- Cures the statuses that {@see get_physical_cures} gave.
    apply_physical_cures = function(self, cures, side, index)
        for _, id in ipairs(cures) do
            if id == BattleStatus.MANIPULATE and side == Battle.TargetGroup.ENEMIES then self:release_manipulation(index) end
            self:clear_status(side, index, id)
        end
    end,

    --- Queues again the actions that a combatant kept while it couldn't act, if it can now.
    release_held_actions = function(self, side, index)
        local combatant = self:get_combatant(side, index)
        if combatant == nil or combatant.held == nil or self:is_frozen(side, index) then return end
        for _, action in ipairs(combatant.held) do table.insert(self.action_queue, action) end
        combatant.held = nil
    end,

    --- Applies Berserk to the action of a party member when its turn comes: anything but a plain attack becomes
    -- one, on a random enemy.
    --
    -- @param action The action, that is changed if needed.
    -- @return False if the action is dropped (the first one of a double command).
    apply_berserk = function(self, action)
        if not self:has_status(Battle.TargetGroup.PARTY, action.actor, BattleStatus.BERSERK) then return true end
        if action.command == 1 and action.attack_id == nil and action.item_id == nil then
            action.automatic, action.links = true, nil
            return true
        end
        if action.no_atb then return false end
        action.target_index = self:random_living(Battle.TargetGroup.ENEMIES)
        if action.target_index == nil then return false end
        action.target_group = Battle.TargetGroup.ENEMIES
        action.target_type = Battle.TargetType.SINGLE
        action.type = Battle.ActionType.COMMAND
        action.command = 1
        action.automatic = true
        action.limit, action.attack_id, action.item_id, action.target_list, action.links = nil, nil, nil, nil, nil
        action.summon, action.throw_item, action.coin_gil = nil, nil, nil
        return true
    end,

    --- Commands that a silenced character can't use (ff7.exe, 0x5dbde0): Magic, Summon, E.Skill, W-Magic and
    -- W-Summon.
    SILENCED_COMMANDS = {[2] = true, [3] = true, [13] = true, [21] = true, [22] = true},

    --- Checks if Silence makes an action fail, as in ff7.exe: the commands of {@see SILENCED_COMMANDS} for a party
    -- member, and the attacks that cost MP for an enemy.
    --
    -- @param action The action, with actor, actor_side (the party if nil) and command.
    -- @param attack Attack data, as in {@see get_attack_data}.
    is_silenced_action = function(self, action, attack)
        local side = action.actor_side or Battle.TargetGroup.PARTY
        if not self:has_status(side, action.actor, BattleStatus.SILENCE) then return false end
        if side == Battle.TargetGroup.PARTY then return self.SILENCED_COMMANDS[action.command] == true end
        return attack ~= nil and (attack.mp or 0) > 0
    end,

    --- Commands that a frog can use: Attack and Item. Their replacements (Slash-All, 2x-Cut, Flash, 4x-Cut,
    -- Limit and W-Item) go back to them.
    FROG_COMMANDS = {[1] = true, [4] = true},

    --- The only spell a frog can cast (Toad, that cures it), and the commands to cast it with: Magic and
    -- W-Magic (ff7.exe, 0x5dbde0).
    FROG_SPELL = 10,
    FROG_MAGIC_COMMANDS = {[2] = true, [21] = true},

    --- Checks if a command can't be chosen because the character is a frog. Magic and W-Magic can if the
    -- character has the Toad spell.
    is_frog_blocked = function(self, index, command_id)
        -- The Item command sealed by a reel of the arena.
        if command_id == 4 and self.party[index].arena ~= nil and self.party[index].arena.item_sealed then return true end
        if self.FROG_COMMANDS[command_id] == true or not self:has_status(Battle.TargetGroup.PARTY, index, BattleStatus.FROG) then
            return false
        end
        if self.FROG_MAGIC_COMMANDS[command_id] == true then
            for _, spell in ipairs(self.party[index].magic or {}) do
                if spell.id == self.FROG_SPELL then return false end
            end
        end
        return true
    end,

    --- Applies Frog to the action of a party member when its turn comes: attacks with a replacement of the Attack
    -- command and limits become plain attacks on one enemy (the limit bar is kept), W-Item uses only the second
    -- item, and any other command but Attack, Item and the casts of Toad fails.
    --
    -- @param action The action, that is changed if needed.
    -- @return False if the action fails.
    apply_frog = function(self, action)
        if not self:has_status(Battle.TargetGroup.PARTY, action.actor, BattleStatus.FROG) then return true end
        local command = action.command
        if command == 23 then
            -- The first of the two doesn't end the turn, so it is the one that is lost.
            if action.no_atb then return false end
            action.command = 4
            return true
        end
        if action.limit ~= nil or command == 20 or (command ~= nil and command >= 24 and command <= 27) then
            if action.target_group ~= Battle.TargetGroup.ENEMIES or action.target_index == nil then
                action.target_index = self:random_living(Battle.TargetGroup.ENEMIES)
                if action.target_index == nil then return false end
            end
            action.target_group = Battle.TargetGroup.ENEMIES
            action.target_type = Battle.TargetType.SINGLE
            action.type = Battle.ActionType.COMMAND
            action.command = 1
            action.limit, action.attack_id, action.target_list, action.links = nil, nil, nil, nil
            return true
        end
        if self.FROG_MAGIC_COMMANDS[command] == true then return action.attack_id == self.FROG_SPELL end
        return self.FROG_COMMANDS[command] == true
    end,

    --- Changes the commands of a party member that depend on its state: Limit takes the place of Attack when the
    -- limit bar is full, and a frog only has the plain Attack and Item ones.
    update_commands = function(self, index)
        local member = self.party[index]
        if member.attack_command == nil then return end
        local frog = self:has_status(Battle.TargetGroup.PARTY, index, BattleStatus.FROG)
        local limit = Characters[member.character].limit
        local first = member.attack_command
        if frog then first = 1
        elseif limit ~= nil and (limit.bar or 0) >= 255 and self:has_limit_techniques(index) then first = 20
        end
        member.command[1] = first
        if member.item_slot ~= nil then member.command[member.item_slot] = frog and 4 or member.item_command end
        -- If the commands of this character are on the screen, they change on the spot.
        if self.current_character_window == index and member.manip_commands == nil
          and (self.window_state == "command" or self.window_state == "change" or self.window_state == "defend") then
            for c = 1, 12 do
                if member.command[c] ~= nil then self:set_command_widget(index, c, member.command[c]) end
            end
        end
    end,

    --- Writes a command in its place of the command window, grey if it can't be used.
    set_command_widget = function(self, index, position, command_id)
        local widget = ui_manager:get_widget("BattleUi.Container.Bottom.Commands.Cmd" .. tostring(position))
        -- The colour goes before the text. Manipulate is not available while controlling an enemy.
        if self:is_frog_blocked(index, command_id)
          or (command_id == self.MANIP_COMMAND and self.party[index].manipulating ~= nil) then
            widget:set_colour(0.5, 0.5, 0.5)
        else
            widget:set_colour(1, 1, 1)
        end
        widget:set_text(Game.Commands[command_id].name)
    end,

    --- Message of ff7.exe (battle text 91) for a character that can't pay a spell.
    NOT_ENOUGH_MP = "Not enough MP!!",

    --- Gets the seconds the messages that go away by themselves are shown, by the battle message speed
    -- of the config menu (0 fast to 10 slow), as in ff7.exe (0x5be3e5): a quarter of the speed (0 to
    -- 255) plus four frames, at 15 per second.
    get_message_time = function(self)
        local speed = 5
        if MenuSettings ~= nil and MenuSettings.config ~= nil then speed = MenuSettings.config.battle_message or 5 end
        return (math.floor(math.floor(speed * 255 / 10) / 4) + 4) / 15
    end,

    --- Shows a message that goes away by itself after a moment.
    show_timed_message = function(self, text)
        self:show_message(text)
    end,

    --- Takes from an enemy the MP of an attack, as ff7.exe does for every combatant (0x5dbde0).
    --
    -- @param index Index of the enemy.
    -- @param attack Attack data, as in {@see get_attack_data}.
    -- @return False if the enemy doesn't have enough MP: nothing is taken, and the attack fails.
    pay_enemy_mp = function(self, index, attack)
        local cost = attack.mp or 0
        if cost <= 0 then return true end
        local stats = self.enemies[index].stats
        if stats.mp < cost then return false end
        stats.mp = stats.mp - cost
        return true
    end,

    --- Damage divisor of the limit bar by limit level, only for installs without the ones of the characters
    -- (Game.Characters[id].limit_divisors). As in ff7.exe (0x5df1b0) the bar gets damage * 300 / maximum HP * 256 /
    -- divisor (x2 with Fury, half with Sadness).
    LIMIT_DIVISOR = {150, 200, 250, 300},

    --- Checks if a party member has a limit technique that it can use: one that was learned in its limit level.
    has_limit_techniques = function(self, index)
        local char = Characters[self.party[index].character]
        local learned = char.limit ~= nil and char.limit.learned ~= nil and char.limit.learned[char.limit.current] or nil
        if learned == nil then return false end
        for _, value in pairs(learned) do if value == true then return true end end
        return false
    end,

    --- Fills the limit bar of a party member with the damage it takes from the enemies.
    --
    -- @param index Index in the party.
    -- @param damage HP lost.
    add_limit = function(self, index, damage)
        local member = self.party[index]
        local char = Characters[member.character]
        if member.dead or char.limit == nil or damage <= 0 then return end
        local stats = self:get_combat_stats(Battle.TargetGroup.PARTY, index)
        local gain = math.floor(damage * 300 / math.max(1, stats.hp_max))
        local factor = 1
        if self:has_status(Battle.TargetGroup.PARTY, index, BattleStatus.FURY) then factor = 2
        elseif self:has_status(Battle.TargetGroup.PARTY, index, BattleStatus.SADNESS) then factor = 0.5
        end
        local definition = Game.Characters[member.character]
        local divisors = definition ~= nil and definition.limit_divisors or self.LIMIT_DIVISOR
        local divisor = divisors[char.limit.current] or divisors[1]
        char.limit.bar = math.min(255, (char.limit.bar or 0) + math.floor(gain * 256 * factor / divisor))
        self:update_limit(index)
    end,

    --- Shows the limit bar of a party member (blue with Sadness, red with Fury), and puts the Limit command
    -- in place of the Attack one when the bar is full and the character has a limit to use.
    update_limit = function(self, index)
        local member = self.party[index]
        local char = Characters[member.character]
        if char.limit == nil then
            self:update_commands(index)
            return
        end
        local bar = char.limit.bar or 0
        -- The message of a limit bar that has just got full (not at the start of the battle).
        local full = bar >= 255
        if member.limit_full == false and full then
            self:show_message(self:get_combatant_name(Battle.TargetGroup.PARTY, index) .. " limit break!", true)
        end
        member.limit_full = full
        local widget = ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(index) .. ".Right.LimitFill")
        local width_percent = math.min(18, 18 * bar / 255)
        widget:set_width(width_percent, math.max(-6, -6 * width_percent / 18))
        if self:has_status(Battle.TargetGroup.PARTY, index, BattleStatus.SADNESS) then widget:set_colour(0.4, 0.6, 1)
        elseif self:has_status(Battle.TargetGroup.PARTY, index, BattleStatus.FURY) then widget:set_colour(1, 0.3, 0.3)
        else widget:set_colour(1, 0, 1)
        end
        self:update_commands(index)
    end,

    --- Colours of the full limit bar, that flashes between them.
    LIMIT_FLASH_COLOURS = {{1, 0, 1}, {0.4, 0.6, 1}, {1, 0.3, 0.3}},

    --- Makes the full limit bars flash, and the "Limit" command change colours.
    --
    -- A full bar goes through its regular colour, blue and red (whatever status the character has). The
    -- "Limit" command goes through the colours of the rainbow.
    -- TODO: The fields have a rainbow with a colour for each letter in their dialogs (the installer writes it
    -- from the original text codes), but the engine can't draw it yet: here all the word has the same colour.
    update_limit_flash = function(self, now)
        local step = math.floor(now * 15)
        if step == self.limit_flash_step then return end
        self.limit_flash_step = step
        local phase = math.floor(now * 4) % 3 + 1
        for index = 1, #self.party do
            local char = Characters[self.party[index].character]
            if char.limit ~= nil and (char.limit.bar or 0) >= 255 and not self.party[index].dead then
                local colour = self.LIMIT_FLASH_COLOURS[phase]
                ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(index) .. ".Right.LimitFill"):set_colour(colour[1], colour[2], colour[3])
            end
        end
        -- The command Limit of the character that is choosing.
        local current = self.current_character_window
        if (self.window_state == "command" or self.window_state == "change" or self.window_state == "defend") and current ~= nil
          and self.party[current] ~= nil and self.party[current].manip_commands == nil then
            for c = 1, 12 do
                if self.party[current].command[c] == 20 then
                    local hue = (now * 1.5) % 1
                    local r = math.max(0, math.min(1, math.abs(hue * 6 - 3) - 1))
                    local g = math.max(0, math.min(1, 2 - math.abs(hue * 6 - 2)))
                    local b = math.max(0, math.min(1, 2 - math.abs(hue * 6 - 4)))
                    local widget = ui_manager:get_widget("BattleUi.Container.Bottom.Commands.Cmd" .. tostring(c))
                    widget:set_colour(r, g, b)
                    widget:set_text(Game.Commands[20].name)
                end
            end
        end
    end,

    --- Uses the limit bar: it is emptied, and the uses of the first technique of the level unlock the second one.
    use_limit = function(self, action)
        local member = self.party[action.actor]
        local char = Characters[member.character]
        local level, technique = action.limit.level, action.limit.index
        char.limit.bar = 0
        if technique == 1 then
            char.limit.uses[level] = (char.limit.uses[level] or 0) + 1
            local definition = Game.Characters[member.character]
            local second = definition ~= nil and definition.limits[level] ~= nil and definition.limits[level].techniques[2] or nil
            if second ~= nil and second.uses ~= nil and second.uses > 0 and char.limit.uses[level] >= second.uses
              and not char.limit.learned[level][2] then
                char.limit.learned[level][2] = true
                print(char.name .. " learns the second limit of level " .. tostring(level))
                self:announce_limit(member.character, second.command)
            end
        end
        self:update_limit(action.actor)
    end,

    --- Sets or clears Near Death in a combatant, depending on its HP: it has it with a quarter of the
    -- maximum HP or less (and some HP left), as in ff7.exe (0x5c7d37). It isn't announced, and it ends by
    -- itself when the HP is back. The HP of the party is shown in yellow while it lasts.
    update_near_death = function(self, side, index)
        local combatant = self:get_combatant(side, index)
        if combatant == nil or combatant.dead or combatant.status == nil then return end
        local stats = self:get_combat_stats(side, index)
        local critical = stats.hp > 0 and stats.hp <= stats.hp_max / 4
        local has = combatant.status[BattleStatus.NEAR_DEATH] ~= nil
        if critical and not has then
            combatant.status[BattleStatus.NEAR_DEATH] = {next_tick = timer:get_game_time_total() + BattleStatus.TICK}
            self:status_changed(side, index)
        elseif not critical and has then
            combatant.status[BattleStatus.NEAR_DEATH] = nil
            self:status_changed(side, index)
        end
    end,

    --- Cures a status of a combatant.
    clear_status = function(self, side, index, id)
        local combatant = self:get_combatant(side, index)
        if combatant.status[id] == nil then do return end end
        combatant.status[id] = nil
        self:save_lasting_status(side, index, id, false)
        print(self:get_combatant_name(side, index) .. " is cured of " .. (BattleStatus.NAME[id] or tostring(id)))
        self:status_changed(side, index)
    end,

    --- Model of a party member with Frog.
    FROG_MODEL = "rs_playable_frog",

    --- Size of a combatant with Small, 1 is its own. TODO: An estimate, ff7.exe animates the size in its effects.
    SMALL_SCALE = 0.5,

    --- Shows Frog and Small in the models: the frog one replaces the model of a party member, and the ones with Small
    -- are smaller. Models that transformed with a limit keep their form.
    update_status_visuals = function(self, side, index)
        local combatant = self:get_combatant(side, index)
        if combatant == nil or combatant.status == nil then do return end end
        local small = combatant.status[BattleStatus.SMALL] ~= nil
        local factor = small and self.SMALL_SCALE or 1
        local changed = false
        if side == Battle.TargetGroup.PARTY then
            if combatant.form ~= nil then do return end end
            local frog = combatant.status[BattleStatus.FROG] ~= nil
            if frog ~= (combatant.frog_model == true) then
                combatant.frog_model = frog
                self:set_party_form_model(index, frog and self.FROG_MODEL or "")
                -- The new entity has the normal size.
                changed = true
            end
        end
        if changed or (combatant.small_factor or 1) ~= factor then
            combatant.small_factor = factor
            local entity = self:get_entity(side, index)
            if entity ~= nil then
                local scale = factor * EffectPlayer.UNIT
                entity:set_scale(scale, scale, scale)
            end
        end
    end,

    --- Updates what depends on the statuses of a combatant after they change.
    status_changed = function(self, side, index)
        self:release_held_actions(side, index)
        self:update_status_visuals(side, index)
        if side == Battle.TargetGroup.PARTY then
            -- Someone that can't act, or that acts by itself, can't choose a command.
            if self:is_frozen(side, index) or self:acts_by_itself(side, index) then self:remove_from_command_queue(index) end
            self:update_name_colours()
            self:update_limit(index)
        end
    end,

    --- Removes a party member from the queue of members that have to choose a command.
    --
    -- If the member was choosing, the command windows are closed.
    remove_from_command_queue = function(self, index)
        for i = #self.command_queue, 1, -1 do
            if self.command_queue[i] == index then table.remove(self.command_queue, i) end
        end
        if self.current_character_window == index and self.window_state ~= "wait" and self.window_state ~= "victory" and self.window_state ~= "results" and self.window_state ~= "gameover" then
            ui_manager:get_widget("BattleUi.Container.Bottom.Target"):set_visible(false)
            ui_manager:get_widget("BattleUi.Container.Bottom.List"):set_visible(false)
            ui_manager:get_widget("BattleUi.Container.Bottom.Commands"):set_visible(false)
            ui_manager:get_widget("BattleUi.Container.Bottom.Change"):set_visible(false)
            ui_manager:get_widget("BattleUi.Container.Bottom.Defend"):set_visible(false)
            self.current_list = "none"
            self.window_state = "wait"
        end
    end,

    --- Checks if a combatant is immune to a status. Party members are protected by their
    -- accessory and by Added Effect materia linked in the armor.
    is_immune = function(self, side, index, id)
        if side == Battle.TargetGroup.PARTY then
            if self.party[index].form ~= nil then
                for _, immunity in ipairs(self.FORM_IMMUNITIES) do if immunity == id then return true end end
            end
            return self.party[index].effects.status.defense[id] == true
        end
        local source = battle_manager:get_enemy(index - 1)
        for i = 0, source:get_immunity_count() - 1 do
            if source:get_immunity(i) == id and math.random() < source:get_immunity_rate(i) then return true end
        end
        return false
    end,

    --- Rolls if the statuses of an attack work on a target, as in ff7.exe (0x5dc099). The chance of the data is
    -- a byte from 0 to 63 and it is worth 4 percent points each: 63 always works. MP Turbo raises it, and attacks
    -- split between several targets lose a third of it. Removing Frog or Small from who has it always works, and so
    -- do Haste, Shield and Berserk on party members.
    --
    -- @param attack Attack data, as in {@see get_attack_data}, with at least one effect.
    -- @param target_count Number of targets of the action, one if nil.
    -- @return True if the statuses work.
    roll_status = function(self, attack, side, index, target_count)
        local effects = attack.effects
        local points = math.floor(math.abs(effects[1].chance) * 63 + 0.5) * 4
        if #effects == 1 and (effects[1].id == BattleStatus.FROG or effects[1].id == BattleStatus.SMALL)
          and self:has_status(side, index, effects[1].id) then
            return true
        end
        if side == Battle.TargetGroup.PARTY then
            for _, effect in ipairs(effects) do
                if effect.id == BattleStatus.HASTE or effect.id == BattleStatus.SHIELD or effect.id == BattleStatus.BERSERK then
                    return true
                end
            end
        end
        if points >= 252 then return true end
        local bonus = attack.damage ~= nil and attack.damage.power_bonus or 0
        points = points + math.floor(points * bonus / 100)
        local target = attack.target or {}
        if (target_count or 1) >= 2 and target.random ~= 1
          and not (target.default_multiple == 1 and target.toggle_multiple == 0) then
            points = math.floor(points * 2 / 3)
        end
        return math.random(1, 100) < points
    end,

    --- Applies the status effects of an attack to a target.
    --
    -- Effects have a mode (inflict, cure or toggle), and a chance between 0 and 1.
    apply_attack_effects = function(self, attack, side, index, target_count)
        local effects, trap = self:get_trap_effects(attack.effects)
        -- The original rolls once for all the statuses of an attack.
        local roll = nil
        for _, effect in ipairs(effects) do
            if roll == nil then roll = self:roll_status(attack, side, index, target_count) end
            local has = self:has_status(side, index, effect.id)
            local opposite = effect.id == BattleStatus.FURY and BattleStatus.SADNESS
              or (effect.id == BattleStatus.SADNESS and BattleStatus.FURY or nil)
            if opposite ~= nil and effect.mode ~= "cure" then
                -- Hyper and Tranquilizer: they cure the opposite status if the target has it, and
                -- otherwise induce their own (nothing happens if the target already has it).
                if roll and not has then
                    if self:has_status(side, index, opposite) then self:clear_status(side, index, opposite)
                    else self:set_status(side, index, effect.id)
                    end
                end
            elseif effect.mode == "cure" or (effect.mode == "toggle" and has) then
                if has and roll then self:clear_status(side, index, effect.id) end
            elseif not self:is_immune(side, index, effect.id) and roll then
                if effect.id == BattleStatus.DEATH then
                    -- Death takes all the HP.
                    local stats = self:get_combat_stats(side, index)
                    if stats.hp > 0 then self:apply_damage(side, index, stats.hp, false) end
                elseif effect.id == BattleStatus.NEAR_DEATH then
                    -- Near Death follows the HP, see update_near_death.
                else
                    if effect.id == BattleStatus.IMPRISONED and trap ~= nil then self.trap_kind = trap end
                    self:set_status(side, index, effect.id)
                end
            end
        end
    end,

    --- Takes the kind of imprisonment out of the effects of an attack, see {@see BattleStatus.TRAP}.
    --
    -- @return The effects to apply (only the imprisonment, if the attack imprisons) and the kind, nil if it
    -- doesn't.
    get_trap_effects = function(self, effects)
        local imprison, kind = nil, 0
        for _, effect in ipairs(effects) do
            if effect.id == BattleStatus.IMPRISONED then imprison = effect
            elseif effect.id == BattleStatus.DEATH then kind = kind + 1
            elseif effect.id == BattleStatus.NEAR_DEATH then kind = kind + 2
            end
        end
        if imprison == nil then return effects, nil end
        return {{id = BattleStatus.IMPRISONED, chance = imprison.chance, mode = "inflict"}}, kind
    end,

    --- Checks if a party member can't go on fighting: dead, petrified or imprisoned in a way that counts as
    -- down. The battle is lost when all of them are.
    is_party_down = function(self, index)
        if self.party[index].dead ~= false then return true end
        if self:has_status(Battle.TargetGroup.PARTY, index, BattleStatus.PETRIFY) then return true end
        return self:has_status(Battle.TargetGroup.PARTY, index, BattleStatus.IMPRISONED)
          and self.trap_kind ~= BattleStatus.TRAP.WATER
    end,

    --- Moves the times of the statuses ahead, so they don't count a time in which the menus stopped the battle.
    --
    -- @param delta Seconds to move them.
    delay_statuses = function(self, delta)
        for _, list in ipairs({self.party, self.enemies}) do
            for _, combatant in ipairs(list) do
                if combatant.status ~= nil then
                    for _, status in pairs(combatant.status) do
                        if status.last ~= nil then status.last = status.last + delta end
                        if status.next_tick ~= nil then status.next_tick = status.next_tick + delta end
                    end
                end
            end
        end
    end,

    --- Updates the timed statuses: expiration, and the damage of poison and the healing of regen.
    update_statuses = function(self, now)
        -- Final Attacks of the characters that die of a status go at the front of the queue.
        self.ai_counter_count = 0
        for _, side in ipairs({Battle.TargetGroup.PARTY, Battle.TargetGroup.ENEMIES}) do
            local list = side == Battle.TargetGroup.PARTY and self.party or self.enemies
            for index = 1, #list do
                local combatant = list[index]
                if combatant.dead == false and combatant.status ~= nil then
                    local ids = {}
                    for id, _ in pairs(combatant.status) do table.insert(ids, id) end
                    for _, id in ipairs(ids) do
                        local status = combatant.status[id]
                        if status ~= nil then
                            -- Timed statuses count down their units, faster with haste and slower with slow.
                            local expired = false
                            if status.remaining ~= nil then
                                status.remaining = status.remaining - math.min(0.5, now - (status.last or now)) * self:get_status_speed(side, index, id)
                                status.last = now
                                expired = status.remaining <= 0
                            end
                            if expired then
                                self:clear_status(side, index, id)
                                -- Some statuses end with something worse.
                                if id == BattleStatus.D_SENTENCE then
                                    local stats = self:get_combat_stats(side, index)
                                    if stats.hp > 0 then self:apply_damage(side, index, stats.hp, false) end
                                elseif id == BattleStatus.SLOW_NUMB then
                                    self:set_status(side, index, BattleStatus.PETRIFY)
                                end
                            elseif (id == BattleStatus.POISON or id == BattleStatus.REGEN) and now >= status.next_tick then
                                status.next_tick = now + BattleStatus.TICK
                                local stats = self:get_combat_stats(side, index)
                                if id == BattleStatus.POISON then
                                    -- Poison can't kill.
                                    local damage = math.min(math.max(1, math.floor(stats.hp_max * BattleStatus.POISON_FRACTION)), stats.hp - 1)
                                    if damage > 0 then self:apply_damage(side, index, damage, false) end
                                else
                                    self:apply_damage(side, index, -math.max(1, math.floor(stats.hp_max * BattleStatus.REGEN_FRACTION)), false)
                                end
                            elseif id == BattleStatus.IMPRISONED and self.trap_kind == BattleStatus.TRAP.WATER and now >= status.next_tick then
                                -- Drowning in the water bubble, it can kill.
                                status.next_tick = now + BattleStatus.TICK
                                local stats = self:get_combat_stats(side, index)
                                self:apply_damage(side, index, math.max(1, math.floor(stats.hp_max * BattleStatus.REGEN_FRACTION)), false)
                            end
                        end
                    end
                end
            end
        end
    end,

    --- Gets the colour of the name of a party member in the battle window.
    --
    -- Yellow for the one choosing a command, red if it's dead, purple if poisoned, grey if it
    -- can't act.
    -- @return r, g, b.
    get_name_colour = function(self, index, active)
        if self.party[index].dead then return 1, 0, 0 end
        if active then return 1, 1, 0 end
        if self:has_status(Battle.TargetGroup.PARTY, index, BattleStatus.POISON) then return 0.75, 0.4, 1 end
        if self:is_frozen(Battle.TargetGroup.PARTY, index) then return 0.6, 0.6, 0.6 end
        -- Near death: less than a quarter of the HP.
        local stats = Characters[self.party[index].character].stats
        if stats.hp.current < self:get_stat_max(stats.hp) / 4 then return 1, 0.7, 0.2 end
        return 1, 1, 1
    end,

    --- Updates the colours of the party names. The colour has to be set before the text.
    update_name_colours = function(self)
        for c = 1, #self.party do
            local widget = ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(c) .. ".Left.Name")
            local active = c == self.current_character_window and self.window_state ~= "wait"
            widget:set_colour(self:get_name_colour(c, active))
            widget:set_text(Characters[Party[c]].name)
        end
    end,

    --- Gets the maximum of a character HP or MP.
    --
    -- Characters start with a max of 65535 until their stats are recalculated, so the base value is
    -- used in that case.
    -- @param stat A character stat with base and max, like stats.hp.
    get_stat_max = function(self, stat)
        if stat.max == nil or stat.max >= 65535 then return stat.base end
        return stat.max
    end,

    --- Updates the HP and MP numbers and lines of a party member.
    --
    -- @param index Index of the party member.
    update_party_bars = function(self, index)
        local stats = Characters[self.party[index].character].stats
        local base = "BattleUi.Container.Bottom.Character" .. tostring(index) .. ".Right."
        -- The HP are yellow with Near Death (the colour has to be set before the text).
        local hp_widget = ui_manager:get_widget(base .. "Hp.HpCurrent")
        if self:has_status(Battle.TargetGroup.PARTY, index, BattleStatus.NEAR_DEATH) then hp_widget:set_colour(1, 1, 0)
        else hp_widget:set_colour(1, 1, 1)
        end
        hp_widget:set_text(string.format("%5d", stats.hp.current))
        ui_manager:get_widget(base .. "Mp.MpCurrent"):set_text(string.format("%5d", stats.mp.current))
        local hp_max = self:get_stat_max(stats.hp)
        local mp_max = self:get_stat_max(stats.mp)
        -- The lines under the numbers show the proportion of HP and MP left.
        ui_manager:get_widget(base .. "Hp.HpLineCurrent"):set_width(hp_max > 0 and 100 * math.min(1, stats.hp.current / hp_max) or 0, 0)
        ui_manager:get_widget(base .. "Mp.MpLineCurrent"):set_width(mp_max > 0 and 100 * math.min(1, stats.mp.current / mp_max) or 0, 0)
        -- The name changes colour when the HP is low.
        self:update_name_colours()
    end,

    --- Applies damage or healing to a combatant, and handles its death.
    --
    -- @param amount Positive to damage, negative to heal.
    -- @param mp True to change MP instead of HP.
    apply_damage = function(self, side, index, amount, mp)
        if BattleDebug.invulnerable and side == Battle.TargetGroup.PARTY and not mp and amount > 0 then amount = 0 end
        UiContainer.BattleFx:number(side, index, amount, mp)
        if side == Battle.TargetGroup.PARTY then
            local char = Characters[self.party[index].character]
            if mp then
                char.stats.mp.current = math.max(0, math.min(self:get_stat_max(char.stats.mp), char.stats.mp.current - amount))
                self:update_party_bars(index)
                print(char.name .. (amount >= 0 and " loses " or " restores ") .. tostring(math.abs(amount)) .. " MP. MP: " .. tostring(char.stats.mp.current))
                return
            end
            char.stats.hp.current = math.max(0, math.min(self:get_stat_max(char.stats.hp), char.stats.hp.current - amount))
            print(char.name .. (amount >= 0 and " takes " .. tostring(amount) .. " damage." or " recovers " .. tostring(-amount) .. " HP.") .. " HP: " .. tostring(char.stats.hp.current))
            if char.stats.hp.current > 0 then self:update_near_death(side, index) end
            self:update_party_bars(index)
            if char.stats.hp.current == 0 then
                self:revert_form(index)
                self.party[index].dead = true
                self.party[index].atb = 0
                self.party[index].status = {}
                self.party[index].held = nil
                -- A character that dies loses its limit bar.
                if char.limit ~= nil then char.limit.bar = 0 end
                self:update_limit(index)
                self:update_name_colours()
                for i = #self.command_queue, 1, -1 do
                    if self.command_queue[i] == index then table.remove(self.command_queue, i) end
                end
                self:queue_final_attack(index)
            end
        else
            local enemy = self.enemies[index]
            if mp then
                enemy.stats.mp = math.max(0, math.min(enemy.stats.mp_max, enemy.stats.mp - amount))
                print(enemy.name .. (amount >= 0 and " loses " or " restores ") .. tostring(math.abs(amount)) .. " MP.")
                return
            end
            enemy.stats.hp = math.max(0, math.min(enemy.stats.hp_max, enemy.stats.hp - amount))
            print(enemy.name .. (amount >= 0 and " takes " .. tostring(amount) .. " damage." or " recovers " .. tostring(-amount) .. " HP.") .. " HP: " .. tostring(enemy.stats.hp))
            if enemy.stats.hp > 0 then self:update_near_death(side, index) end
            if enemy.stats.hp == 0 then
                enemy.dead = true
                enemy.status = {}
                enemy.held = nil
                -- Its death effect hasn't started, see start_enemy_death.
                enemy.death_pending = true
            end
        end
    end,

    --- Notes that a character learned a limit technique, to show it with the results of the battle.
    announce_limit = function(self, char_id, attack_id)
        local attack = Game.Attacks[attack_id]
        if attack == nil then return end
        self.limit_learned = self.limit_learned or {}
        local name = string.gsub(attack.name or "", "^[^%w]+", "")
        table.insert(self.limit_learned, {char_id = char_id, name = name})
    end,

    --- Gives the first limit technique of the next levels to the characters that have enough kills.
    --
    -- The levels need the kills of the kernel data (Game.Characters[].limits[level].kills, 0 for the ones that
    -- are not got with kills). The level that is being used does not change.
    update_limit_levels = function(self)
        for i = 1, #self.party do
            local char_id = self.party[i].character
            local char = Characters[char_id]
            local definition = Game.Characters[char_id]
            if char.limit ~= nil and definition ~= nil and definition.limits ~= nil then
                for level = 2, #definition.limits do
                    local limit = definition.limits[level]
                    local learned = char.limit.learned[level]
                    if limit ~= nil and (limit.kills or 0) > 0 and (char.kills or 0) >= limit.kills
                      and not (learned ~= nil and learned[1] == true) then
                        char.limit.learned[level] = learned or {}
                        char.limit.learned[level][1] = true
                        if limit.techniques[1] ~= nil then self:announce_limit(char_id, limit.techniques[1].command) end
                        print(char.name .. " learns the limit level " .. tostring(level))
                    end
                end
            end
        end
    end,

    --- Checks if an enemy was defeated: it is dead or petrified.
    is_defeated = function(self, index)
        return self.enemies[index].dead == true
          or self:has_status(Battle.TargetGroup.ENEMIES, index, BattleStatus.PETRIFY)
    end,

    --- Rolls the item an enemy drops, as in ff7.exe (0x5c7c1e): its items are tried in order, each with its chance
    -- out of 64, and the first one that passes is the drop.
    --
    -- @param source Enemy data.
    -- @return The item ID, nil if it drops nothing.
    roll_drop = function(self, source)
        for d = 0, source:get_drop_count() - 1 do
            local id = source:get_drop_id(d)
            if id >= 0 and math.random(0, 63) <= math.floor(source:get_drop_rate(d) * 63 + 0.5) then return id end
        end
        return nil
    end,

    --- Adds what the defeated enemies give to what the previous formations of the battle gave.
    --
    -- Only the defeated enemies (dead or petrified) give gil, EXP, AP and items, one item at most each.
    -- @return {gil, exp, ap, items = item IDs}.
    collect_spoils = function(self)
        local carried = self.carried or {gil = 0, exp = 0, ap = 0, items = {}}
        -- The battles of the arena give nothing, but the points of the reels.
        if Battle.has_mode(Battle.Mode.ARENA) then
            self.carried = carried
            return carried
        end
        for i = 1, #self.enemies do
            if self:is_defeated(i) and not self.enemies[i].gone then
                carried.gil = carried.gil + self.enemies[i].money
                carried.exp = carried.exp + self.enemies[i].exp
                carried.ap = carried.ap + self.enemies[i].ap
                local source = battle_manager:get_enemy(i - 1)
                -- A morphed enemy gives its morph item right away (Morph), and no drops.
                if source ~= nil and not self.enemies[i].morphed then
                    local id = self:roll_drop(source)
                    if id ~= nil then table.insert(carried.items, id) end
                end
            end
        end
        self.carried = carried
        return carried
    end,

    --- Calculates the rewards for winning the battle and gives them to the party.
    --
    -- As in ff7.exe, each party member that isn't dead or petrified gets all the EXP and AP, and the
    -- available characters that aren't in the party get half of the EXP.
    -- The enemies of all the formations of the battle count (see collect_spoils).
    -- @return The results, as UiContainer.BattleResults wants them (without on_done): the EXP and AP, a row
    -- for each party member with its experience before and after and its limit techniques and materia
    -- levels gained, the gil won and the one the party has now, and the items won ({name, count}).
    apply_rewards = function(self)
        local spoils = self:collect_spoils()
        local gil, exp, ap, items = spoils.gil, spoils.exp, spoils.ap, spoils.items
        self.carried = nil
        local alive = {}
        for i = 1, #self.party do
            if self.party[i].dead == false and not self:has_status(Battle.TargetGroup.PARTY, i, BattleStatus.PETRIFY) then
                table.insert(alive, i)
            end
        end
        local function give_exp(char_id, amount)
            if Characters.add_exp(char_id, amount) > 0 then
                print(Characters[char_id].name .. " Lv " .. tostring(Characters[char_id].level))
            end
        end
        -- A row of the results screen for each party member, with the experience before.
        local rows = {}
        for i = 1, #self.party do
            local char = Characters[self.party[i].character]
            if char ~= nil then
                rows[i] = {
                    char_id = self.party[i].character, exp_before = char.exp or 0, level_before = char.level,
                    popups = {}, materia = {},
                }
            end
        end
        -- Gil Plus (the best one of the party) gives more gil.
        local gil_plus = 1
        for i = 1, #self.party do
            if self.party[i].independent ~= nil then gil_plus = math.max(gil_plus, self.party[i].independent.gil_plus) end
        end
        gil = math.floor(gil * gil_plus)
        for _, i in ipairs(alive) do
            local char = Characters[self.party[i].character]
            -- EXP Plus gives more EXP to the character that has it.
            give_exp(self.party[i].character, math.floor(exp * ((self.party[i].independent or {}).exp_plus or 1)))
            -- AP goes to the materia equipped in the weapon and armor.
            for _, equip in ipairs({char.weapon, char.armor}) do
                -- The growth rate of the weapon or armor multiplies the AP (0: none, 1: normal, 2: double, 3: triple),
                -- as in ff7.exe (0x5cace0). Enemy Skill doesn't gain AP.
                local growth = ((equip ~= nil and Game.Items[equip.id]) or {}).growth
                if growth ~= 0 and growth ~= 2 and growth ~= 3 then growth = 1 end
                if equip ~= nil and equip.materia ~= nil and growth > 0 then
                    for m = 0, 7 do
                        local materia = equip.materia[m]
                        if materia ~= nil and Game.Materia[materia.id] ~= nil and materia.id ~= Materia.ENEMY_SKILL_ID then
                            local data = Game.Materia[materia.id]
                            local levels = data.levels_ap
                            local max_ap = levels ~= nil and levels[#levels] or nil
                            local level_before = self:materia_level(levels, materia.ap or 0)
                            materia.ap = (materia.ap or 0) + ap * growth
                            -- Mastered materia stops gaining AP.
                            if max_ap ~= nil and materia.ap > max_ap then materia.ap = max_ap end
                            local level = self:materia_level(levels, materia.ap)
                            -- A materia that grows and gets mastered leaves a new one of its kind, without AP, in the
                            -- inventory. The ones that have a single level (the master ones, Underwater) don't grow.
                            if level > level_before and level >= #(levels or {}) and #(levels or {}) > 1 then
                                Materia.add(materia.id, 0)
                            end
                            if level > level_before and rows[i] ~= nil then
                                local max_level = #(levels or {})
                                table.insert(rows[i].materia, {
                                    text = self:escape_text(data.name) .. (level >= max_level
                                      and "<include name=\"BattleResultsMastered\"/>" or "<include name=\"BattleResultsLevelUp\"/>"),
                                    type = data.type, level = level, max_level = max_level,
                                })
                            end
                        end
                    end
                end
            end
        end
        -- The materia may have gained a level, and the ones that change the stats do it by level.
        for _, i in ipairs(alive) do Characters.recalculate_stats(self.party[i].character) end
        -- The reserve: everybody available that didn't fight.
        local fought = {}
        for i = 1, #self.party do fought[self.party[i].character] = true end
        for char_id = 0, 8 do
            local char = Characters[char_id]
            if not fought[char_id] and IFMEMBQ(char_id) then
                local hp_base, mp_base = char.stats.hp.base, char.stats.mp.base
                give_exp(char_id, math.floor(exp / 2))
                -- Unlike the ones that fought, they get the new HP and MP right away, if alive.
                if char.stats.hp.current > 0 then
                    char.stats.hp.current = char.stats.hp.current + math.max(0, char.stats.hp.base - hp_base)
                    char.stats.mp.current = char.stats.mp.current + math.max(0, char.stats.mp.base - mp_base)
                end
            end
        end
        Inventory.add_money(gil)

        -- The items won, each one once with how many.
        local won = {}
        for _, id in ipairs(items) do
            if Game.Items[id] ~= nil then
                Inventory.add_item(id, 1)
                local found = false
                for _, entry in ipairs(won) do
                    if entry.id == id then entry.count, found = entry.count + 1, true end
                end
                if not found then table.insert(won, {id = id, name = Game.Items[id].name, count = 1}) end
            end
        end
        -- The limit techniques learned (kills and uses), in the row of their character, before the materia.
        self:update_limit_levels()
        for _, learned in ipairs(self.limit_learned or {}) do
            for i = 1, #self.party do
                if rows[i] ~= nil and rows[i].char_id == learned.char_id then
                    table.insert(rows[i].popups, {text = self:escape_text(learned.name) .. "<include name=\"BattleResultsGained\"/>"})
                end
            end
        end
        self.limit_learned = nil
        for i = 1, #self.party do
            if rows[i] ~= nil then
                rows[i].exp_after = Characters[rows[i].char_id].exp or 0
                for _, popup in ipairs(rows[i].materia) do table.insert(rows[i].popups, popup) end
                rows[i].materia = nil
            end
        end
        print("Battle rewards: " .. tostring(exp) .. " EXP, " .. tostring(ap) .. " AP, " .. tostring(gil) .. " gil, " .. tostring(#items) .. " items.")
        return {exp = exp, ap = ap, rows = rows, gil = gil, total = Inventory.money, items = won}
    end,

    --- Gets the level of a materia: how many of its levels it has the AP for.
    --
    -- @param levels AP needed for each level (Game.Materia[].levels_ap).
    -- @param ap AP of the materia.
    materia_level = function(self, levels, ap)
        local level = 0
        for _, level_ap in ipairs(levels or {}) do
            if level_ap > ap then break end
            level = level + 1
        end
        return level
    end,

    --- Escapes the characters that the text parser would take as markup (some names, like HP<->MP).
    escape_text = function(self, text)
        return (string.gsub(tostring(text or ""), "[&<>]", {["&"] = "&amp;", ["<"] = "&lt;", [">"] = "&gt;"}))
    end,

    --- Shows the results screen (UiContainer.BattleResults), which leaves the battle when it is closed.
    --
    -- It is shown once, when the victory poses end.
    show_results = function(self)
        if self.window_state ~= "victory" then return end
        self.window_state = "results"
        local results = self.results
        self.results = nil
        results.on_done = function()
            self.window_state = "wait"
            self:finish_battle()
        end
        UiContainer.BattleResults:set_results(results)
        script:request(Script.UI, "BattleResults", "show", 0)
    end,

    --- Leaves the battle.
    finish_battle = function(self)
        self:revert_forms()
        self:restore_arena_party()
        ui_manager:get_widget("BattleUi.Container.ArenaReels"):set_visible(false)
        if self.reels ~= nil then self:close_slots() end
        self.next_wave = nil
        self.carried = nil
        -- The camera of the victory stays until here: it must not go on in the next battle.
        BattleCameraController:reset()
        Battle.finish()
    end,

    --- Tells if the battle that was just won is an arena one, with another battle to go on to.
    --
    -- The chain ends after ARENA_BATTLES wins, or when the formation has no formation to follow it.
    is_arena_chain = function(self)
        if not Battle.has_mode(Battle.Mode.ARENA) or not battle_manager:is_arena() then return false end
        if self.arena_wins + 1 >= self.ARENA_BATTLES then return false end
        return #battle_manager:get_arena_candidates() > 0
    end,

    --- Gives the music of the field back when the fanfare of an arena battle has ended.
    update_arena_fanfare = function(self, now)
        if self.arena_fanfare == nil or now < self.arena_fanfare + 1 then return end
        if audio_manager:is_music_playing() then return end
        self.arena_fanfare = nil
        audio_manager:end_battle_music()
    end,

    --- Asks if the party goes on to the next arena battle ("Keep goin'?").
    ask_arena_next = function(self)
        -- It is asked once for each battle.
        if self.window_state == "arena" or self.window_state == "arena_reels" then return end
        self.arena_wins = self.arena_wins + 1
        self.arena_cursor = 1
        -- The fanfare plays when the last enemy goes down, over the music of the field, that goes on after it.
        if not Battle.has_mode(Battle.Mode.NO_VICTORY_MUSIC) then
            audio_manager:play_music_once(BattleMusic.victory)
            self.arena_fanfare = timer:get_game_time_total()
            self.arena_fanfare_done = true
        end
        self:collect_spoils()
        self.current_list = "none"
        for _, name in ipairs({"Commands", "Change", "Defend", "Coin", "List", "Target"}) do
            ui_manager:get_widget("BattleUi.Container.Bottom." .. name):set_visible(false)
        end
        self:show_message("")
        local base = "BattleUi.Container.Bottom.Arena."
        ui_manager:get_widget(base .. "Title"):set_text("Keep goin'?")
        ui_manager:get_widget(base .. "Yes"):set_text("Of course!")
        ui_manager:get_widget(base .. "No"):set_text("No way!")
        ui_manager:get_widget(base .. "Cursor"):set_default_animation("Position1")
        ui_manager:get_widget("BattleUi.Container.Bottom.Arena"):set_visible(true)
        self.window_state = "arena"
    end,

    --- Handles the buttons of the arena question.
    handle_arena_button = function(self, button)
        local cursor = ui_manager:get_widget("BattleUi.Container.Bottom.Arena.Cursor")
        if button == Config.CONTROLS.UP or button == Config.CONTROLS.DOWN then
            audio_manager:play_sound("Cursor")
            self.arena_cursor = self.arena_cursor == 1 and 2 or 1
            cursor:set_default_animation("Position" .. tostring(self.arena_cursor))
        elseif button == Config.ACTIONS.CONFIRM then
            audio_manager:play_sound("Cursor")
            ui_manager:get_widget("BattleUi.Container.Bottom.Arena"):set_visible(false)
            if self.arena_cursor == 2 then
                self.window_state = "wait"
                self:win_battle()
                return
            end
            if not self:open_arena_reels() then self:go_on_in_arena() end
        end
    end,

    --- Goes on to the next battle of the arena: one of the formations that can follow this one, at random.
    go_on_in_arena = function(self)
        local candidates = battle_manager:get_arena_candidates()
        local id = candidates[math.random(1, #candidates)]
        print("Arena battle " .. tostring(self.arena_wins + 1) .. ": formation " .. tostring(id))
        battle_manager:set_next_formation_id(id)
        self:queue_next_wave()
    end,

    --- The data of the reels of the arena (game/battle/arena.lua), or nil if it isn't installed.
    get_arena_data = function(self)
        if self.arena_data == nil then
            local chunk = loadfile("game/battle/arena.lua")
            if chunk == nil then return nil end
            chunk()
            self.arena_data = ArenaData
        end
        return self.arena_data
    end,

    --- Copies a table and the tables in it.
    copy_table = function(self, value)
        if type(value) ~= "table" then return value end
        local result = {}
        for key, entry in pairs(value) do result[key] = self:copy_table(entry) end
        return result
    end,

    --- Keeps the data of the party as it is when the arena starts: the handicaps of the reels are not
    -- for good (ff7.exe restores the party at the end).
    save_arena_party = function(self)
        if self.arena_saved ~= nil then return end
        self.arena_saved = {}
        for i = 1, #self.party do
            local id = self.party[i].character
            self.arena_saved[id] = self:copy_table(Characters[id])
        end
    end,

    --- Gives back the data of the party that the handicaps of the reels changed.
    restore_arena_party = function(self)
        if self.arena_saved == nil then return end
        for id, saved in pairs(self.arena_saved) do
            local character = Characters[id]
            for key in pairs(character) do character[key] = nil end
            for key, value in pairs(saved) do character[key] = value end
            Characters.recalculate_stats(id)
        end
        self.arena_saved = nil
        self.arena_run = nil
    end,

    --- Opens the reels that are spun after a battle of the arena (one more reel for each battle won).
    --
    -- @return False if the reels are not installed.
    open_arena_reels = function(self)
        local data = self:get_arena_data()
        if data == nil or #data.sets == 0 then return false end
        self:save_arena_party()
        -- The same set of reels for all the run, and the symbols that came up.
        if self.arena_run == nil then
            self.arena_run = {
                set = math.random(1, #data.sets), symbols = {}, battle_symbols = {}, points = 0, positions = {}
            }
        end
        local run = self.arena_run
        local count = math.min(self.arena_wins, self.ARENA_REEL_COUNT)
        run.count = count
        run.current = count
        for reel = 1, count do run.positions[reel] = run.positions[reel] or 0 end
        run.positions[count] = 0
        run.time = 0
        run.wait = self.ARENA_REEL_WAIT
        run.stopping = false
        run.result_time = nil
        self.arena_reels = run
        self.reel_images = self.reel_images or {}
        -- The reels of the battles that have been won are there, side by side, each in its place.
        for reel = 1, self.ARENA_REEL_COUNT do
            ui_manager:get_widget("BattleUi.Container.ArenaReels.Reel" .. reel):set_visible(reel <= count)
        end
        ui_manager:get_widget("BattleUi.Container.ArenaReels"):set_visible(true)
        self.window_state = "arena_reels"
        self:draw_arena_reels()
        return true
    end,

    --- The cell that a reel shows in a row (0 is the first row that is drawn, 2 is the one that counts), at
    -- a position. The strips have three symbols: ff7.exe, 0x6d9b6e.
    get_arena_cell = function(self, reel, row, position)
        local data = self:get_arena_data()
        local step = math.floor(position / 8)
        local index = math.abs(math.fmod(row - 1 - step, 3))
        return data.sets[self.arena_run.set][index + 1][reel]
    end,

    --- Draws the reels of the arena: four symbols for each reel, moved down for each position.
    draw_arena_reels = function(self)
        local run = self.arena_reels
        local cell = self.ARENA_CELL
        for reel = 1, run.count do
            local position = run.positions[reel] or 0
            local offset = (position % 8) * cell / 8
            for row = 0, 3 do
                local symbol = self:get_arena_cell(reel, row, position)[1]
                self:place_reel_cell(
                  string.format("BattleUi.Container.ArenaReels.Reel%d.Row%d", reel, row),
                  (row - 2) * cell + self.ARENA_REEL_MIDDLE + offset, cell, self.ARENA_REEL_HEIGHT,
                  string.format("arena/symbol_%02d.png", symbol)
                )
            end
        end
    end,

    --- Stops the reel that is spinning, when the first moments are over.
    press_arena_reels = function(self)
        local run = self.arena_reels
        if run == nil or run.stopping or run.wait > 0 then return false end
        run.stopping = true
        return true
    end,

    --- Spins the reel, applies what it shows when it stops, and goes on to the next battle after it.
    update_arena_reels = function(self, delta)
        local run = self.arena_reels
        if run == nil then return end
        if self.window_state ~= "arena_reels" then
            self.arena_reels = nil
            return
        end
        if run.result_time ~= nil then
            run.result_time = run.result_time + delta
            if run.result_time >= self.ARENA_RESULT_TIME then self:close_arena_reels() end
            return
        end
        run.time = run.time + math.min(delta, 0.2) * self.ARENA_STEPS_PER_SECOND
        while run.time >= 1 and run.result_time == nil do
            run.time = run.time - 1
            if run.wait > 0 then run.wait = run.wait - 1 end
            local position = run.positions[run.current]
            -- It spins until it is told to stop, and then until it is in place.
            if not run.stopping or position % 8 ~= 0 then
                run.positions[run.current] = position + 1
            else
                self:finish_arena_reel()
            end
        end
        self:draw_arena_reels()
    end,

    --- Applies the symbol that the reel stopped on: the points, and the handicap or bonus.
    finish_arena_reel = function(self)
        local run = self.arena_reels
        local data = self:get_arena_data()
        local cell = self:get_arena_cell(run.current, 2, run.positions[run.current])
        local symbol, points = cell[1], cell[2]
        run.symbols[run.current] = symbol
        run.points = math.min(run.points + points, 65535)
        self:apply_arena_symbol(symbol)
        self:show_message(data.handicaps[symbol + 1] or "", false, true)
        audio_manager:play_sound("Cursor")
        run.result_time = 0
    end,

    --- Closes the reels and goes on to the next battle.
    close_arena_reels = function(self)
        ui_manager:get_widget("BattleUi.Container.ArenaReels"):set_visible(false)
        self:show_message("")
        self.arena_reels = nil
        self.window_state = "wait"
        self:go_on_in_arena()
    end,

    --- Does what a symbol of the reels does to the party (ff7.exe, 0x6da50e). The ones that change the data of
    -- the characters are done once, when the reel stops; the others (Item sealed, weapon and armor broken, half
    -- accuracy, the statuses and the bonus) are done to the combatants in every battle, see apply_arena_battle.
    apply_arena_symbol = function(self, symbol)
        for i = 1, #self.party do
            local id = self.party[i].character
            local character = Characters[id]
            local stats = character.stats
            if symbol >= 0 and symbol <= 5 then
                -- The materia of the kind (or all of it) is broken in the weapon and in the armor.
                local kinds = {Materia.TYPE.MAGIC, Materia.TYPE.SUMMON, Materia.TYPE.SUPPORT, Materia.TYPE.INDEPENDENT, Materia.TYPE.COMMAND}
                for _, part in ipairs({"weapon", "armor"}) do
                    local equipment = character[part]
                    if equipment ~= nil and equipment.materia ~= nil then
                        for slot, materia in pairs(equipment.materia) do
                            local definition = Game.Materia[materia.id]
                            if symbol == 5 or (definition ~= nil and definition.type == kinds[symbol + 1]) then
                                equipment.materia[slot] = nil
                            end
                        end
                    end
                end
            elseif symbol == 6 then character.accessory = nil
            elseif symbol == 10 then stats.dex.base = math.floor(stats.dex.base / 2)
            elseif symbol == 15 then
                -- The hours played, 30 damage for each.
                local hours = math.min(math.floor(timer:get_play_time() / 3600), 99)
                stats.hp.current = math.max(1, stats.hp.current - hours * 30)
            elseif symbol == 16 or symbol == 17 then
                character.level = math.max(1, (character.level or 1) - (symbol == 16 and 5 or 10))
            elseif symbol == 18 or symbol == 20 then stats.hp.base = math.floor(stats.hp.base / 2)
            end
            if symbol == 19 or symbol == 20 then stats.mp.base = math.floor(stats.mp.base / 2)
            elseif symbol == 21 then stats.mp.current = 0
            end
            if symbol >= 0 and symbol <= 5 then self:load_party_materia(i) end
            Characters.recalculate_stats(id)
            stats.hp.current = math.min(stats.hp.current, self:get_stat_max(stats.hp))
            stats.mp.current = math.min(stats.mp.current, self:get_stat_max(stats.mp))
            -- What is done in the battles.
            self.party[i].arena = self.party[i].arena or {}
        end
        table.insert(self.arena_run.battle_symbols, symbol)
    end,

    --- Stops the battle once the enemies of a formation are down, until the ones of the next one come.
    queue_next_wave = function(self)
        self:collect_spoils()
        self.next_wave = {time = timer:get_game_time_total() + self.NEXT_WAVE_DELAY}
        self.window_state = "wait"
        self.current_list = "none"
        for _, name in ipairs({"Commands", "Change", "Defend", "Coin", "List", "Target"}) do
            ui_manager:get_widget("BattleUi.Container.Bottom." .. name):set_visible(false)
        end
    end,

    --- Brings the next formation into the battle, when the enemies of the previous one have finished dying.
    update_next_wave = function(self, now)
        if self.next_wave == nil or now < self.next_wave.time then return end
        if #self.pending_hides > 0 or next(DeathEffect.active) ~= nil then return end
        for _, enemy in ipairs(self.enemies) do if enemy.death_pending then return end end
        self.next_wave = nil
        local id = battle_manager:get_next_formation_id()
        print("Next formation: " .. tostring(id))
        self.enemies = {}
        if not battle_manager:continue_battle() then
            self:win_battle()
            return
        end
        self.action_queue = {}
        self.command_queue = {}
        self.action_executing = false
        self.current_action = nil
        self.animation_queues = {}
        self.delayed_calls = {}
        self.manip_attack = nil
        -- What the members had chosen is forgotten, so they choose again.
        for _, member in ipairs(self.party) do
            member.acting, member.waiting, member.held, member.manip_commands = false, false, nil, nil
        end
        self:load_enemies()
        self:ai_setup()
        self:init_atb()
        for i = 1, #self.enemies do self:update_near_death(Battle.TargetGroup.ENEMIES, i) end
        self:apply_animation_speed()
        BattleCameraController:reset()
        battle_manager:set_camera(0)
        self.start_checked = false
        self.ending = false
        self:apply_arena_battle()
    end,

    --- Applies to the party what the reels of the arena do in the battles (ff7.exe, 0x6da62f and 0x5d0410):
    -- the Item command sealed, the weapon, the armor and the accuracy, for the symbols of all the reels; and the
    -- statuses and the HP that come back, for the one of the last reel.
    apply_arena_battle = function(self)
        local run = self.arena_run
        if run == nil then return end
        for i = 1, #self.party do
            local arena = {}
            for _, symbol in ipairs(run.battle_symbols) do
                if symbol == 7 then arena.item_sealed = true
                elseif symbol == 8 then arena.armor_broken = true
                elseif symbol == 9 then arena.weapon_broken = true
                elseif symbol == 11 then arena.accuracy_broken = true
                end
            end
            self.party[i].arena = arena
            local last = run.battle_symbols[#run.battle_symbols]
            local status = ({[12] = BattleStatus.SMALL, [13] = BattleStatus.POISON, [14] = BattleStatus.FROG})[last]
            if status ~= nil then self:set_status(Battle.TargetGroup.PARTY, i, status) end
            if last == 23 then
                -- Half the maximum HP comes back.
                local stats = Characters[self.party[i].character].stats
                local maximum = self:get_stat_max(stats.hp)
                stats.hp.current = math.min(maximum, stats.hp.current + math.floor(maximum / 2))
            end
            -- The numbers and the lines of the HP and the MP show what the reels have changed.
            self:update_near_death(Battle.TargetGroup.PARTY, i)
            self:update_party_bars(i)
        end
    end,

    --- Ends the battle that the party has won, with its results.
    win_battle = function(self)
        print("Battle won.")
        Battle.won = true
        Battle.result = 0
        self:revert_forms()
        if not Battle.has_mode(Battle.Mode.NO_VICTORY_MUSIC) and self.arena_fanfare_done ~= true then
            audio_manager:play_music_once(BattleMusic.victory)
        end
        local results = self:apply_rewards()
        local spoils = battle_manager:show_spoils() and not Battle.has_mode(Battle.Mode.NO_RESULTS)
          and not Battle.has_mode(Battle.Mode.ARENA)
        -- The points of the arena go to the variable that the field script reads.
        if self.arena_run ~= nil then Banks[2][112] = self.arena_run.points end
        if spoils then
            self.results = results
            self.window_state = "victory"
            self.victory_poses = 0
            self.victory_deadline = timer:get_game_time_total() + self.VICTORY_POSE_MAX_TIME
            ui_manager:get_widget("BattleUi.Container.Bottom.Commands"):set_visible(false)
            ui_manager:get_widget("BattleUi.Container.Bottom.Target"):set_visible(false)
            ui_manager:get_widget("BattleUi.Container.Bottom.List"):set_visible(false)
            self:show_message("")
        end
        if battle_manager:show_victory_pose()
                and not Battle.has_mode(Battle.Mode.NO_VICTORY_POSE) then
            local ok, err = pcall(BattleCameraController.start_victory, BattleCameraController)
            if not ok then print("Battle camera: " .. tostring(err)) BattleCameraController:reset() end
            -- The results are shown when all the poses have ended.
            local function on_pose_done()
                self.victory_poses = self.victory_poses - 1
                if self.victory_poses <= 0 then self:show_results() end
            end
            for i = 1, #self.party do
                if self.party[i].dead == false then
                    self.victory_poses = self.victory_poses + 1
                    if not self:play_script(Battle.TargetGroup.PARTY, i,
                      self:get_script_number(Battle.TargetGroup.PARTY, i, "victory"), true, nil, on_pose_done) then
                        self.victory_poses = self.victory_poses - 1
                    end
                end
            end
        end
        if spoils then
            if self.victory_poses <= 0 then self:show_results() end
            return
        end
        self:finish_battle()
    end,

    --- Describes a unit of the battle for the debug overlay of the entities.
    --
    -- @param name Name of the entity of the unit.
    -- @return A short text with the HP, MP, ATB and statuses, an empty one if it is not a unit.
    debug_unit_info = function(self, name)
        if self.party == nil or self.enemies == nil then return "" end
        for side = 1, 2 do
            local group = (side == 1) and Battle.TargetGroup.PARTY or Battle.TargetGroup.ENEMIES
            local count = (side == 1) and #self.party or #self.enemies
            for index = 1, count do
                local entity_name
                if group == Battle.TargetGroup.PARTY then entity_name = battle_manager:get_party_entity_name(index - 1)
                else entity_name = battle_manager:get_enemy_entity_name(index - 1)
                end
                if entity_name == name then
                    local combatant = self:get_combatant(group, index)
                    local hp, hp_max, mp, side_name
                    if group == Battle.TargetGroup.PARTY then
                        local char = Characters[combatant.character]
                        hp, hp_max = char.stats.hp.current, self:get_stat_max(char.stats.hp)
                        mp = char.stats.mp.current
                        side_name = "party"
                    else
                        hp, hp_max, mp = combatant.stats.hp, combatant.stats.hp_max, combatant.stats.mp
                        side_name = "enemy"
                    end
                    local text = string.format("%s %d HP %d/%d MP %d", side_name, index, hp, hp_max, mp)
                    if type(combatant.atb) == "number" then text = text .. string.format(" ATB %d%%", math.min(100, combatant.atb * 100 / 255)) end
                    local statuses = {}
                    for id, _ in pairs(combatant.status or {}) do table.insert(statuses, BattleStatus.NAME[id] or tostring(id)) end
                    table.sort(statuses)
                    if #statuses > 0 then text = text .. " [" .. table.concat(statuses, ",") .. "]" end
                    return text
                end
            end
        end
        return ""
    end,

    --- Debug key (Ctrl+Shift+F1): ends the battle at once, without results.
    --
    -- The functions of the debug keys return the notice to show on the screen.
    debug_end_battle = function(self)
        if self.active ~= true then return "" end
        self:revert_forms()
        Battle.finish()
        return "Battle ended"
    end,

    --- Debug key (Ctrl+Shift+F2): wins the battle. Kills all the enemies, so the battle ends as a
    -- normal victory, with the rewards.
    debug_win_battle = function(self)
        if self.active ~= true or self.ending == true then return "" end
        for i = 1, #self.enemies do
            if not self.enemies[i].dead and self:is_in_battle(i) then
                self:apply_damage(Battle.TargetGroup.ENEMIES, i, self.enemies[i].stats.hp, false)
            end
        end
        return "Battle won"
    end,

    --- Debug key (Ctrl+Shift+F3): revives the dead party members and fills the HP and MP of all.
    debug_restore_party = function(self)
        if self.active ~= true or self.ending == true then return "" end
        for i = 1, #self.party do
            if self.party[i].dead then self:revive(Battle.TargetGroup.PARTY, i) end
            local stats = Characters[self.party[i].character].stats
            stats.hp.current = self:get_stat_max(stats.hp)
            stats.mp.current = self:get_stat_max(stats.mp)
            self:update_near_death(Battle.TargetGroup.PARTY, i)
            self:update_party_bars(i)
        end
        return "Party restored"
    end,

    --- Debug key (Ctrl+Shift+F4): the party loses no HP.
    debug_toggle_invulnerable = function(self)
        if self.active ~= true then return "" end
        BattleDebug.invulnerable = not BattleDebug.invulnerable
        return "Invulnerable party: " .. (BattleDebug.invulnerable and "1" or "0")
    end,

    --- Debug key (Ctrl+Shift+F5): the damage and healing of the party are always 9999.
    debug_toggle_max_damage = function(self)
        if self.active ~= true then return "" end
        BattleDebug.max_damage = not BattleDebug.max_damage
        return "9999 mode: " .. (BattleDebug.max_damage and "1" or "0")
    end,

    --- Debug key (Ctrl+Shift+F6): cycles the cameras of the formation.
    debug_next_camera = function(self)
        if self.active ~= true then return "" end
        local count = battle_manager:set_camera(0)
        if count <= 0 then return "The formation has no cameras" end
        self.camera_index = ((self.camera_index or 0) + 1) % count
        battle_manager:set_camera(self.camera_index)
        return "Camera " .. tostring(self.camera_index + 1) .. "/" .. tostring(count)
    end,

    --- Debug overlay of the scripts: the queue of actions, one per line as "entity:command:target".
    --
    -- The action that is running is the first one and starts with ">". It returns the lines, joined by new lines, or an
    -- empty text outside of the battle.
    debug_action_queue = function(self)
        if self.active ~= true then return "" end
        local function combatant_name(side, index)
            local list = side == Battle.TargetGroup.PARTY and self.party or self.enemies
            if index == nil or list[index] == nil then return "?" end
            return self:get_combatant_name(side, index)
        end
        local function describe(action)
            local side = action.actor_side or Battle.TargetGroup.PARTY
            local entity = combatant_name(side, action.actor)
            if action.text ~= nil then return entity .. ":text:" .. tostring(action.text) end
            if action.deferred ~= nil then return entity .. ":state change:-" end
            local command = ""
            if action.item_id ~= nil and Game.Items[action.item_id] ~= nil then command = Game.Items[action.item_id].name
            elseif action.attack_id ~= nil and Game.Attacks[action.attack_id] ~= nil then
                command = Game.Attacks[action.attack_id].name
            elseif action.command ~= nil and Game.Commands[action.command] ~= nil then
                command = Game.Commands[action.command].name
            else command = "?" end
            local target_side = action.target_group
            local target = "-"
            if target_side ~= nil then
                local names = {}
                if action.target_list ~= nil then
                    for _, index in ipairs(action.target_list) do table.insert(names, combatant_name(target_side, index)) end
                    target = table.concat(names, "+")
                elseif action.target_type == Battle.TargetType.GROUP or action.target_index == nil then
                    target = target_side == Battle.TargetGroup.PARTY and "all party" or "all enemies"
                else target = combatant_name(target_side, action.target_index) end
            end
            return entity .. ":" .. command .. ":" .. target
        end
        local lines = {}
        local current = self.current_action
        if self.action_executing == true and current ~= nil and current.action ~= nil then
            table.insert(lines, "> " .. describe(current.action))
        end
        for _, action in ipairs(self.action_queue) do table.insert(lines, describe(action)) end
        return table.concat(lines, "\n")
    end,

    --- Debug key (Ctrl+Shift+F7): fills the limit bar of the character whose commands are shown.
    debug_fill_limit = function(self)
        if self.active ~= true or self.ending == true then return "" end
        local index = self.current_character_window
        local state = self.window_state
        if (state ~= "command" and state ~= "change" and state ~= "defend") or self.party[index] == nil then
            return "No command window open"
        end
        local char = Characters[self.party[index].character]
        if char.limit == nil then return char.name .. " has no limit" end
        char.limit.bar = 255
        self:update_limit(index)
        return "Limit filled: " .. char.name
    end,

    --- Checks if the battle is over, and finishes it.
    --
    -- @return True if the battle ended.
    check_battle_end = function(self)
        -- Timed battles end without results when the field timer runs out.
        if Battle.has_mode(Battle.Mode.TIMED) then
            if self.timed_started == nil then self.timed_started = timer:get_timer() > 0 end
            if self.timed_started and timer:get_timer() <= 0 then
                print("Battle timer expired.")
                Battle.result = Battle.Result.TIMED_OUT
                self.ending = true
                self.action_queue = {}
                self.command_queue = {}
                -- On the world map (the Emerald Weapon) running out of time ends the game.
                if world_map_module:is_active() and not Battle.has_mode(Battle.Mode.NO_GAME_OVER) then
                    self.window_state = "gameover"
                    script:request(Script.UI, "GameOver", "show", 0)
                    return true
                end
                self:finish_battle()
                return true
            end
        end
        local enemies_alive = false
        for i = 1, #self.enemies do if self:is_in_battle(i) then enemies_alive = true end end
        -- Some scripts end the battle (a boss that leaves, for example).
        if self.ai_end_battle == true then enemies_alive = false end
        local party_alive = false
        -- Petrified and some imprisoned members can't fight, so they count as down.
        for i = 1, #self.party do
            if not self:is_party_down(i) then party_alive = true end
        end
        if enemies_alive and party_alive then return false end
        self.ending = true
        self.action_queue = {}
        self.command_queue = {}
        if self.reels ~= nil then self:close_slots() end
        if not enemies_alive and party_alive then
            -- Some battles are followed by another one, in the same place and with the same results.
            if battle_manager:get_next_formation_id() >= 0 then self:queue_next_wave()
            elseif self:is_arena_chain() then self:ask_arena_next()
            else self:win_battle()
            end
            return true
        else
            print("Battle lost.")
            self:revert_forms()
            Battle.result = Battle.Result.DEFEATED
            if Battle.has_mode(Battle.Mode.NO_GAME_OVER) then
                self:finish_battle()
                return true
            end
            -- The game over screen leaves the battle when it's dismissed.
            self.window_state = "gameover"
            script:request(Script.UI, "GameOver", "show", 0)
            return true
        end
    end,

    --- Gets the entity of a combatant.
    --
    -- @param side {@see Battle.TargetGroup.PARTY} or {@see Battle.TargetGroup.ENEMIES}.
    -- @param index Index in the party or enemy list (1 based).
    -- @return The entity, nil if it can't be found.
    get_entity = function(self, side, index)
        local name
        if side == Battle.TargetGroup.PARTY then name = battle_manager:get_party_entity_name(index - 1)
        else name = battle_manager:get_enemy_entity_name(index - 1)
        end
        if name == nil or name == "" then return nil end
        return entity_manager:get_entity(name)
    end,

    --- Gets the animation name for a number in a combatant model.
    get_animation_name = function(self, side, index, number)
        local prefix
        if side == Battle.TargetGroup.PARTY then prefix = battle_manager:get_party_animation_prefix(index - 1)
        else prefix = battle_manager:get_enemy(index - 1):get_model_prefix()
        end
        if prefix == nil or prefix == "" then return nil end
        return string.format("%s_%02d", prefix, number)
    end,

    --- Gets the name of the model of a combatant, as in "aq_mp".
    get_model_name = function(self, side, index)
        if side == Battle.TargetGroup.PARTY then return battle_manager:get_party_model_name(index - 1) end
        return battle_manager:get_enemy(index - 1):get_model()
    end,

    --- Gets the animation script number for a reaction or attack of a combatant.
    --
    -- @param type "attack", "hurt" or "death".
    -- @return The script number, nil if there is none.
    get_script_number = function(self, side, index, type)
        if side == Battle.TargetGroup.ENEMIES then
            if type == "attack" then
                local source = battle_manager:get_enemy(index - 1)
                -- TODO: Use the animation of the attack actually used.
                local count = source:get_animation_count()
                if count > 0 then return source:get_animation(math.random(0, count - 1)) end
                return nil
            end
            if type == "hurt" then return self:enemy_hurt_script(side, index) end
            return BattleAnimations.enemy[type .. "_script"]
        end
        local mapped = BattleAnimations.models[self:get_model_name(side, index)]
        if mapped ~= nil and mapped[type .. "_script"] ~= nil then return mapped[type .. "_script"] end
        return BattleAnimations.player[type .. "_script"]
    end,

    --- Gets the animation script of the reaction of a combatant to a hit. A script of an enemy can change it:
    -- a Chocobo that eats keeps its head down.
    enemy_hurt_script = function(self, side, index)
        local list = side == Battle.TargetGroup.ENEMIES and self.enemies or nil
        local memory = list ~= nil and list[index] ~= nil and list[index].ai_memory or nil
        if memory ~= nil and (memory[0x88] or 0) > 0 then return memory[0x88] end
        return BattleAnimations.enemy.hurt_script
    end,

    --- Frames per second of the waits of the animation scripts.
    SCRIPT_FPS = 15,

    --- Starts playing an animation script on a combatant.
    --
    -- Animations are played one after the other. If the script marks the moment an attack hits,
    -- on_hit is called then. The queue is advanced by {@see update_animations}.
    -- @param side {@see Battle.TargetGroup.PARTY} or {@see Battle.TargetGroup.ENEMIES}.
    -- @param index Index of the combatant.
    -- @param script Script number.
    -- @param stay True to keep the last frame when finished (deaths).
    -- @param on_hit Function to call when the attack hits, or nil.
    -- @param on_done Function to call when the script is over, or nil.
    -- @param target Combatant to run to, as {side = ..., index = ...}, or nil.
    -- @return True if there was something to play.
    play_script = function(self, side, index, script, stay, on_hit, on_done, target)
        -- Only for this script, even if there is nothing to play.
        local on_effect = self.next_effect_start
        self.next_effect_start = nil
        local on_trigger = self.next_trigger
        self.next_trigger = nil
        local show_name = self.next_name
        self.next_name = nil
        if script == nil then return false end
        -- Scripts can be given as a list of steps too, for animations that are not in the files.
        local steps = script
        if type(script) ~= "table" then steps = BattleAnimations.get_scripts(self:get_model_name(side, index))[script] end
        if steps == nil or #steps == 0 then return false end
        self:stop_spin(side, index)
        -- A new script replaces the previous one of the combatant.
        local key = tostring(side) .. "_" .. tostring(index)
        local previous = self.animation_queues[key]
        if previous ~= nil and previous.on_done ~= nil then previous.on_done() end
        local tag = self.next_animation_tag
        self.next_animation_tag = nil
        local entity = self:get_entity(side, index)
        local home = nil
        if entity ~= nil then
            local x, y, z = entity:get_position()
            home = {x = x, y = y, z = z}
            -- If a previous script left the combatant away, its home is the one to go back to.
            if previous ~= nil and previous.home ~= nil then home = previous.home end
            -- A party member always goes back to its place, even if it was covering someone.
            if side == Battle.TargetGroup.PARTY and self.party[index] ~= nil and self.party[index].home ~= nil then
                home = self.party[index].home
            end
        end
        self.animation_queues[key] = {
            side = side, index = index, steps = steps, step = 1, time = timer:get_game_time_total(),
            stay = stay, on_hit = on_hit, on_done = on_done, target = target, home = home, tag = tag,
            on_effect = on_effect, on_trigger = on_trigger, show_name = show_name,
        }
        return true
    end,

    --- Moves a combatant in a straight line, for the movement steps of a script.
    --
    -- @param q The animation queue of the combatant.
    -- @param to Destination, {x, y, z}.
    start_move = function(self, q, to)
        local entity = self:get_entity(q.side, q.index)
        if entity == nil then do return end end
        local x, y, z = entity:get_position()
        local distance = math.sqrt((to.x - x) ^ 2 + (to.y - y) ^ 2 + (to.z - z) ^ 2)
        local duration = math.max(0.2, distance / BattleAnimations.RUN_SPEED)
        -- The combatant runs facing where it goes, and turns back to its place at the end of the script.
        if q.rotation == nil then q.rotation = entity:get_rotation() end
        self:face_direction(entity, to.x - x, to.y - y)
        q.move = {from = {x = x, y = y, z = z}, to = to, start = q.time, finish = q.time + duration}
        q.time = q.time + duration
    end,

    --- Advances the animation scripts being played.
    --- Statuses that tint the model, in the order they are looked at, with the colour added at the peak (-255 to 255).
    STATUS_TINTS = {
        {id = BattleStatus.POISON, colour = {0, 90, 0}},
        {id = BattleStatus.BERSERK, colour = {110, 0, 0}},
        {id = BattleStatus.DARKNESS, colour = {-70, -70, -70}},
        {id = BattleStatus.REGEN, colour = {110, 55, 0}},
    },

    --- How the statuses change the speed of the idle animation: the first one that the combatant has counts.
    STATUS_SPEEDS = {
        {id = BattleStatus.STOP, factor = 0},
        {id = BattleStatus.PARALYSIS, factor = 0},
        {id = BattleStatus.SLOW, factor = 0.5},
        {id = BattleStatus.HASTE, factor = 2},
    },

    --- Degrees per second that a confused combatant spins at.
    CONFUSION_SPIN = 360,

    --- Puts a combatant that was spinning (confusion) facing as before, when an animation of a script starts.
    stop_spin = function(self, side, index)
        local key = tostring(side) .. "_" .. tostring(index)
        if self.spins == nil or self.spins[key] == nil then return end
        local entity = self:get_entity(side, index)
        if entity ~= nil then entity:set_rotation(self.spins[key]) end
        self.spins[key] = nil
    end,

    --- Seconds that the tint of a status takes to go up and down once.
    STATUS_TINT_PERIOD = 1.5,

    --- Makes the models of the combatants with a status tinted pulse in the colour of the status.
    update_status_tints = function(self, now)
        local phase = 0.5 - 0.5 * math.cos(2 * math.pi * now / self.STATUS_TINT_PERIOD)
        self.tinted = self.tinted or {}
        for side = 0, 1 do
            local list = side == Battle.TargetGroup.PARTY and self.party or self.enemies
            for index = 1, #list do
                local key = tostring(side) .. "_" .. tostring(index)
                local colour = nil
                if not list[index].dead then
                    -- With several statuses, each pulse has the colour of the next one.
                    local colours = {}
                    for _, tint in ipairs(self.STATUS_TINTS) do
                        if self:has_status(side, index, tint.id) then table.insert(colours, tint.colour) end
                    end
                    if #colours > 0 then
                        colour = colours[math.floor(now / self.STATUS_TINT_PERIOD) % #colours + 1]
                    end
                end
                -- The idle animation goes at the speed of the status, the ones of the scripts always at the normal one.
                local factor = 1
                if not list[index].dead and self.animation_queues[key] == nil then
                    for _, change in ipairs(self.STATUS_SPEEDS) do
                        if self:has_status(side, index, change.id) then factor = change.factor break end
                    end
                end
                self.speeds = self.speeds or {}
                if (self.speeds[key] or 1) ~= factor then
                    local entity = self:get_entity(side, index)
                    if entity ~= nil then
                        entity:set_animation_speed(BattleAnimations.SPEED * factor)
                        self.speeds[key] = factor
                    end
                end
                -- A confused combatant spins while it is idle.
                self.spins = self.spins or {}
                local spin = not list[index].dead and self.animation_queues[key] == nil
                  and self:has_status(side, index, BattleStatus.CONFUSION)
                if spin or self.spins[key] ~= nil then
                    local entity = self:get_entity(side, index)
                    if entity ~= nil then
                        if spin then
                            if self.spins[key] == nil then self.spins[key] = entity:get_rotation() end
                            entity:set_rotation(self.spins[key] + (now * self.CONFUSION_SPIN) % 360)
                        else
                            entity:set_rotation(self.spins[key])
                            self.spins[key] = nil
                        end
                    else self.spins[key] = nil
                    end
                end
                if colour ~= nil or self.tinted[key] then
                    local entity = self:get_entity(side, index)
                    if entity ~= nil then
                        if colour ~= nil then
                            entity:set_colour_offset(
                              math.floor(colour[1] * phase), math.floor(colour[2] * phase), math.floor(colour[3] * phase)
                            )
                        else entity:set_colour_offset(0, 0, 0)
                        end
                    end
                    self.tinted[key] = colour ~= nil
                end
            end
        end
    end,

    update_animations = function(self, now)
        -- Callbacks can start other scripts, so iterate over a copy of the keys.
        local keys = {}
        for key, _ in pairs(self.animation_queues) do table.insert(keys, key) end
        for _, key in ipairs(keys) do
            local q = self.animation_queues[key]
            if q ~= nil then
                local entity = self:get_entity(q.side, q.index)
                -- A step ends when the time it was scheduled to end arrives.
                while q.step <= #q.steps and now >= q.time do
                    -- A movement that just ended leaves the combatant exactly at its destination.
                    if q.move ~= nil and entity ~= nil then
                        entity:set_position(q.move.to.x, q.move.to.y, q.move.to.z)
                        if q.move.restore ~= nil then entity:set_rotation(q.move.restore) end
                        q.move = nil
                    end
                    local step = q.steps[q.step]
                    if step.type == "anim" then
                        local name = self:get_animation_name(q.side, q.index, step.number)
                        -- The animations 44 to 51 of a limit are the ones of its own file.
                        if q.tag ~= nil and step.number >= 44 and step.number <= 51 and name ~= nil then
                            name = string.format("%s_%s_%02d", battle_manager:get_party_animation_prefix(q.index - 1), q.tag, step.number - 44)
                        end
                        local length = 0
                        if entity ~= nil and name ~= nil then length = entity:get_animation_length(name) end
                        local last = true
                        for i = q.step + 1, #q.steps do if q.steps[i].type == "anim" then last = false end end
                        -- The animation of a run is played once and its last frame stays until the combatant arrives.
                        local next_step = q.steps[q.step + 1]
                        local runs = next_step ~= nil and (next_step.type == "move" or next_step.type == "return")
                        if entity ~= nil and entity:get_animation_count() > 0 then
                            if (q.stay and last) or runs then entity:play_animation_stop(name)
                            else entity:play_animation(name)
                            end
                        end
                        -- Real duration, considering the playback speed. Single frame poses last no time.
                        local duration = math.max(length / BattleAnimations.SPEED, BattleAnimations.MIN_FRAME_TIME)
                        q.last_name = name
                        q.last_duration = duration
                        q.time = q.time + duration
                    elseif step.type == "hit" then
                        if q.on_hit ~= nil then q.on_hit() end
                    -- Only the limits use these for now.
                    elseif step.type == "wait" then
                        if q.on_effect ~= nil then q.time = q.time + step.frames / self.SCRIPT_FPS end
                    elseif step.type == "name" then
                        if q.show_name ~= nil then self:show_message(q.show_name) end
                    elseif step.type == "effect" then
                        if q.on_effect ~= nil then q.on_effect()
                        elseif q.on_trigger ~= nil then q.on_trigger()
                        end
                    elseif step.type == "camera" or step.type == "view" then
                        -- Nothing replaces the camera of the victory.
                        if self.ending ~= true then
                            local start = step.type == "camera" and BattleCameraController.start_script
                              or BattleCameraController.set_view
                            local ok, err = pcall(start, BattleCameraController, step.number)
                            if not ok then print("Battle camera: " .. tostring(err)) BattleCameraController:reset() end
                            if step.type == "camera" then print("Battle camera: animation, script " .. tostring(step.number)) end
                        end
                    elseif step.type == "move" then
                        -- Run to a point in front of the target, stopping some distance before it.
                        local target_entity = q.target ~= nil and self:get_entity(q.target.side, q.target.index) or nil
                        if entity ~= nil and target_entity ~= nil then
                            local x, y, z = entity:get_position()
                            local tx, ty, tz = target_entity:get_position()
                            local dx, dy = x - tx, y - ty
                            local length = math.sqrt(dx * dx + dy * dy)
                            if length > 0 then
                                local stop = step.distance / BattleAnimations.DISTANCE_DIVISOR
                                self:start_move(q, {x = tx + dx / length * stop, y = ty + dy / length * stop, z = z})
                            end
                        end
                    elseif step.type == "return" then
                        if q.home ~= nil then
                            self:start_move(q, q.home)
                            -- Back in its place, it faces where it did before running.
                            if q.move ~= nil and not q.stay then q.move.restore = q.rotation end
                        end
                    elseif step.type == "face_away" then
                        -- Face away from the enemies.
                        if entity ~= nil then self:face_away(q.index, entity) end
                    elseif step.type == "run_away" then
                        -- Run in a straight line away from the enemies.
                        if entity ~= nil then
                            local x, y, z = entity:get_position()
                            local cx, cy = self:get_enemy_center()
                            local dx, dy = x - cx, y - cy
                            local length = math.sqrt(dx * dx + dy * dy)
                            if length == 0 then dx, dy, length = 0, 1, 1 end
                            self:start_move(q, {x = x + dx / length * step.distance, y = y + dy / length * step.distance, z = z})
                            -- Running away is a one way trip.
                            q.home = nil
                        end
                    end
                    q.step = q.step + 1
                end
                -- While running, move the combatant and keep the run animation going.
                if q.move ~= nil and entity ~= nil and now < q.move.finish then
                    local t = (now - q.move.start) / (q.move.finish - q.move.start)
                    t = math.max(0, math.min(1, t))
                    entity:set_position(
                      q.move.from.x + (q.move.to.x - q.move.from.x) * t,
                      q.move.from.y + (q.move.to.y - q.move.from.y) * t,
                      q.move.from.z + (q.move.to.z - q.move.from.z) * t
                    )
                end
                if q.step > #q.steps and now >= q.time and self.animation_queues[key] == q then
                    -- Make sure the combatant ends up where it started.
                    if q.move ~= nil and entity ~= nil then
                        entity:set_position(q.move.to.x, q.move.to.y, q.move.to.z)
                        q.move = nil
                    end
                    if entity ~= nil and q.home ~= nil and not q.stay then
                        entity:set_position(q.home.x, q.home.y, q.home.z)
                        if q.rotation ~= nil then entity:set_rotation(q.rotation) end
                    end
                    self.animation_queues[key] = nil
                    if q.on_done ~= nil then q.on_done() end
                end
            end
        end
    end,

    --- Turns an entity to face a direction.
    --
    -- Rotation 0 faces towards -Y, 180 towards +Y and 90 towards +X.
    -- @param dx X component of the direction.
    -- @param dy Y component of the direction.
    face_direction = function(self, entity, dx, dy)
        if dx == 0 and dy == 0 then do return end end
        entity:set_rotation(math.deg(math.atan2(dx, -dy)) % 360)
    end,

    --- Turns a party member that faces away (back attacks) to the enemies.
    --
    -- @param index Index of the party member.
    -- @param instant True to turn it at once, false to do it in a moment.
    turn_to_enemies = function(self, index, instant)
        local entity = self:get_entity(Battle.TargetGroup.PARTY, index)
        if entity == nil then return end
        local x, y = entity:get_position()
        local cx, cy = self:get_enemy_center()
        if x == cx and y == cy then return end
        local to = math.deg(math.atan2(cx - x, -(cy - y))) % 360
        if instant then
            entity:set_rotation(to)
            return
        end
        local now = timer:get_game_time_total()
        table.insert(self.turns, {index = index, from = entity:get_rotation(), to = to, start = now, finish = now + self.TURN_TIME})
    end,

    --- Advances the turns of the party members that face the enemies after a back attack.
    update_turns = function(self, now)
        for i = #self.turns, 1, -1 do
            local turn = self.turns[i]
            local entity = self:get_entity(Battle.TargetGroup.PARTY, turn.index)
            local t = math.min(1, (now - turn.start) / (turn.finish - turn.start))
            if entity ~= nil then
                -- The shortest way round.
                local difference = ((turn.to - turn.from + 540) % 360) - 180
                entity:set_rotation((turn.from + difference * t) % 360)
            end
            if t >= 1 then table.remove(self.turns, i) end
        end
    end,

    --- Sets the rotation of a party member for the escape run.
    --
    -- The run animation already includes a half turn (the hips are rotated 180 degrees around the
    -- vertical axis), so a character that faces the enemies must not be rotated: the animation
    -- makes it face away. One that already faces away (back attacks) has to be turned around first,
    -- or the animation would make it face the enemies.
    -- @param index Index of the party member.
    -- @param entity Entity of the party member.
    -- @return The rotation set.
    face_away = function(self, index, entity)
        local pose = self.escape_pose[index]
        local original = pose ~= nil and pose.rotation or entity:get_rotation()
        local x, y = entity:get_position()
        local cx, cy = self:get_enemy_center()
        local rotation = original
        if x ~= cx or y ~= cy then
            -- Direction away from the enemies, and how far the original facing is from it.
            local away = math.deg(math.atan2(x - cx, -(y - cy))) % 360
            local difference = ((original - away + 540) % 360) - 180
            if math.abs(difference) <= 90 then rotation = (original + 180) % 360 end
        end
        entity:set_rotation(rotation)
        return rotation
    end,

    --- Makes the party turn their back to the enemies and run in place, while L1 and R1 are held.
    begin_escape_pose = function(self)
        self.escape_pose = {}
        for i = 1, #self.party do
            local key = tostring(Battle.TargetGroup.PARTY) .. "_" .. tostring(i)
            -- Members acting or reacting keep doing it.
            if self.party[i].dead == false and self.animation_queues[key] == nil
              and not (self.current_action ~= nil and self.current_action.side == Battle.TargetGroup.PARTY and self.current_action.action.actor == i)
            then
                local entity = self:get_entity(Battle.TargetGroup.PARTY, i)
                local script = self:get_script_number(Battle.TargetGroup.PARTY, i, "escape")
                local steps = type(script) == "number" and BattleAnimations.get_scripts(self:get_model_name(Battle.TargetGroup.PARTY, i))[script] or nil
                local run = nil
                if steps ~= nil then
                    for _, step in ipairs(steps) do if step.type == "anim" then run = step.number break end end
                end
                if entity ~= nil and run ~= nil then
                    local name = self:get_animation_name(Battle.TargetGroup.PARTY, i, run)
                    self.escape_pose[i] = {rotation = entity:get_rotation(), animation = name, next_time = 0}
                    local facing = self:face_away(i, entity)
                    print(string.format("Escape: %s turns from %d to %d", entity:get_name(), self.escape_pose[i].rotation, facing))
                end
            end
        end
    end,

    --- Keeps the party running in place while the escape pose lasts.
    update_escape_pose = function(self, now)
        for i, pose in pairs(self.escape_pose) do
            local entity = self:get_entity(Battle.TargetGroup.PARTY, i)
            local key = tostring(Battle.TargetGroup.PARTY) .. "_" .. tostring(i)
            -- A member that is acting or reacting at the moment is left alone.
            if self.animation_queues[key] ~= nil then entity = nil end
            if entity ~= nil then self:face_away(i, entity) end
            if entity ~= nil and now >= pose.next_time then
                entity:play_animation(pose.animation)
                pose.next_time = now + math.max(entity:get_animation_length(pose.animation) / BattleAnimations.SPEED, 0.1)
            end
        end
    end,

    --- Makes the party go back to their original position after trying to escape.
    end_escape_pose = function(self)
        for i, pose in pairs(self.escape_pose) do
            local entity = self:get_entity(Battle.TargetGroup.PARTY, i)
            if entity ~= nil then
                entity:set_rotation(pose.rotation)
                -- Back to the idle animation (the first one of the model).
                local idle = self:get_animation_name(Battle.TargetGroup.PARTY, i, 0)
                if idle ~= nil then entity:play_animation(idle) end
            end
        end
        self.escape_pose = {}
    end,

    --- Gets the center of the enemies (X and Y), living or not.
    --
    -- @return X, Y. 0, 0 if there are no enemies.
    get_enemy_center = function(self)
        local sx, sy, count = 0, 0, 0
        for i = 1, #self.enemies do
            local entity = self:get_entity(Battle.TargetGroup.ENEMIES, i)
            if entity ~= nil then
                local x, y, z = entity:get_position()
                sx, sy, count = sx + x, sy + y, count + 1
            end
        end
        if count == 0 then return 0, 0 end
        return sx / count, sy / count
    end,

    --- Escapes from the battle.
    --
    -- Living party members turn around and run away, then the battle ends without rewards.
    start_escape = function(self)
        self.ending = true
        self.action_queue = {}
        self.command_queue = {}
        self.current_action = nil
        ui_manager:get_widget("BattleUi.Container.Bottom.Commands"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.Target"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.List"):set_visible(false)
        self.window_state = "wait"
        local running = 0
        for i = 1, #self.party do
            if self.party[i].dead == false then
                local script = self:get_script_number(Battle.TargetGroup.PARTY, i, "escape")
                local model_steps = type(script) == "number" and BattleAnimations.get_scripts(self:get_model_name(Battle.TargetGroup.PARTY, i))[script] or nil
                if model_steps ~= nil then
                    local steps = {{type = "face_away"}}
                    for _, step in ipairs(model_steps) do table.insert(steps, step) end
                    table.insert(steps, {type = "run_away", distance = BattleAnimations.ESCAPE_DISTANCE})
                    running = running + 1
                    self:play_script(Battle.TargetGroup.PARTY, i, steps, true, nil, function()
                        running = running - 1
                        if running <= 0 then self:leave_escaped() end
                    end)
                end
            end
        end
        -- Nobody has an escape animation: leave right away.
        if running == 0 then self:leave_escaped() end
    end,

    --- Leaves the battle that was escaped from: the screen fades to black, the battle ends under it, and the
    -- screen fades back in on the field or the world map. It can be called from the battle tick, which can't
    -- yield, so the fade runs in the queue of the interface.
    leave_escaped = function(self)
        script:request(Script.UI, "Fade", "battle_escape", 0)
    end,

    --- Applies the animation playback speed to every combatant.
    apply_animation_speed = function(self)
        for i = 1, #self.party do
            local entity = self:get_entity(Battle.TargetGroup.PARTY, i)
            if entity ~= nil then entity:set_animation_speed(BattleAnimations.SPEED) end
        end
        for i = 1, #self.enemies do
            local entity = self:get_entity(Battle.TargetGroup.ENEMIES, i)
            if entity ~= nil then entity:set_animation_speed(BattleAnimations.SPEED) end
        end
    end,

    --- Gets the camera IDs of an action: the ones of the item, of the limit, or of the attack, and for an enemy
    -- the one it has for that attack.
    --
    -- @return The ID for one target and the one for several, nil if the action has no camera.
    get_action_camera = function(self, side, action, attack)
        if action.item_id ~= nil then
            local item = Game.Items[action.item_id]
            if item == nil then return nil end
            return item.camera, item.camera
        end
        if action.attack_id == nil then return nil end
        -- A limit has its own, even if it takes its data from another attack of the kernel.
        local single, multiple
        local own = action.limit ~= nil and Game.Attacks[action.attack_id] or nil
        if own ~= nil and own.camera ~= nil then single, multiple = own.camera.single, own.camera.multiple
        else
            if attack.animation ~= nil then single, multiple = attack.animation.camera_single, attack.animation.camera_multiple end
            local kernel = attack.id ~= nil and Game.Attacks[attack.id] or nil
            if single == nil and kernel ~= nil and kernel.camera ~= nil then single, multiple = kernel.camera.single, kernel.camera.multiple end
        end
        -- The camera of the attack of an enemy overrides the one of the attack.
        if side == Battle.TargetGroup.ENEMIES then
            local source = battle_manager:get_enemy(action.actor - 1)
            for slot = 0, source:get_attack_count() - 1 do
                if source:get_attack(slot) == action.attack_id then
                    local camera = source:get_camera_for_attack(slot)
                    if camera ~= nil and camera >= 0 and camera < 0xffff then single, multiple = camera, camera end
                    break
                end
            end
        end
        return single, multiple
    end,

    --- Starts the camera of an action, if it has one.
    start_action_camera = function(self, side, action, attack, targets)
        local ok, err = pcall(function()
            local single, multiple = self:get_action_camera(side, action, attack)
            if single == nil and multiple == nil then return end
            BattleCameraController:start(side, action.actor, action.target_group, targets, single, multiple)
        end)
        if not ok then print("Battle camera: " .. tostring(err)) end
    end,

    --- Starts executing the first action in the queue.
    --
    -- The attacker plays its attack script. The damage is applied when the script marks the hit,
    -- (or at the end, if it doesn't) and the action is over when every animation is done.
    execute_action = function(self)
        if self.action_executing == true or #self.action_queue == 0 then do return 0 end end
        local action = table.remove(self.action_queue, 1)
        self.action_executing = true
        self.ai_counter_count = 0
        -- Once someone acts, held ATBs start to fill.
        self:release_hold()

        -- A text of an enemy script: it is shown and the next action waits until it goes away.
        if action.text ~= nil then
            self.current_action = nil
            self:show_message(action.text)
            table.insert(self.delayed_calls, {
                time = (self.message_until or timer:get_game_time_total()) + 0.2,
                call = function()
                    self.action_executing = false
                    self:check_battle_end()
                end,
            })
            return
        end

        -- A change of the state that a script asked for after its actions: it is done now, with no animation.
        if action.deferred ~= nil then
            self.current_action = nil
            action.deferred()
            self.action_executing = false
            self:check_battle_end()
            return
        end

        local actor_side = action.actor_side or Battle.TargetGroup.PARTY
        local actors = actor_side == Battle.TargetGroup.PARTY and self.party or self.enemies
        local actor = actors[action.actor]
        local current = {action = action, side = actor_side, hit_done = false, targets = {}, pending = 0}
        self.current_action = current
        -- The actor may have died while waiting.
        if actor == nil or (actor.dead == true and not action.allow_dead) then
            current.hit_done = true
            self:update_action(timer:get_game_time_total())
            return
        end
        -- Those that can't act keep their actions for later. Counterattacks and the orders to manipulated enemies
        -- are lost.
        if self:is_frozen(actor_side, action.actor) and not action.final_attack then
            if not action.is_counter and action.controller == nil then
                actor.held = actor.held or {}
                table.insert(actor.held, action)
                self.current_action = nil
                self.action_executing = false
                return
            end
            current.hit_done = true
            current.targets = {}
            self:update_action(timer:get_game_time_total())
            return
        end
        -- A party member that faces away (back attacks) turns to the enemies to act.
        if actor_side == Battle.TargetGroup.PARTY and actor.facing_away == true then
            actor.facing_away = false
            self:turn_to_enemies(action.actor, true)
        end
        -- A berserk member attacks, whatever it chose before.
        if actor_side == Battle.TargetGroup.PARTY and not self:apply_berserk(action) then
            current.hit_done = true
            current.targets = {}
            self:update_action(timer:get_game_time_total())
            return
        end
        -- A frog changes or loses the actions that it chose before.
        if actor_side == Battle.TargetGroup.PARTY and not self:apply_frog(action) then
            print(self:get_combatant_name(actor_side, action.actor) .. " can't do that as a frog")
            current.hit_done = true
            current.targets = {}
            self:update_action(timer:get_game_time_total())
            return
        end
        -- Mime repeats the last action of the party, as a copy that doesn't use MP (items are used up again).
        if actor_side == Battle.TargetGroup.PARTY and action.command == self.MIME_COMMAND and action.attack_id == nil then
            local copy, reason = self:build_mime_action(action)
            if copy == nil then
                self:show_message(reason)
                current.hit_done = true
                self:update_action(timer:get_game_time_total())
                return
            end
            action = copy
            current.action = copy
        end
        -- Change and Defend.
        if actor_side == Battle.TargetGroup.PARTY and (action.command == 18 or action.command == 19) then
            self:run_side_command(current, action)
            return
        end
        -- The last action of the party, for Mime. A mimed action leaves the one that was copied, so it can be mimed again.
        if actor_side == Battle.TargetGroup.PARTY and not action.mimed and not action.is_counter and not action.final_attack
          and not action.sneak_attack and action.controller == nil and not action.automatic then
            local last = {}
            for key, value in pairs(action) do last[key] = value end
            self.last_party_action = last
        end
        -- Each technique of the limit of Tifa hits a random enemy.
        if actor_side == Battle.TargetGroup.PARTY and action.limit ~= nil and action.limit.chain == true then
            action.target_index = self:random_living(Battle.TargetGroup.ENEMIES)
            action.target_group = Battle.TargetGroup.ENEMIES
            action.target_type = Battle.TargetType.SINGLE
            if action.target_index == nil then
                current.hit_done = true
                current.targets = {}
                self:update_action(timer:get_game_time_total())
                return
            end
        end
        local attack = self:get_action_attack(action)
        local revives = self:attack_revives(attack)
        if not self:apply_confusion(action, attack) then
            current.hit_done = true
            self:update_action(timer:get_game_time_total())
            return
        end
        -- The attacks that pick one target at random in all the rows (Roulette) hit any of the living combatants, from
        -- both sides. Only the random flag (Omnislash, Tifa's limits, Comet2...) stays among the enemies.
        if attack.target ~= nil and attack.target.random == 1 and attack.target.all_rows == 1 and not revives then
            local candidates = {}
            for _, side in ipairs({Battle.TargetGroup.PARTY, Battle.TargetGroup.ENEMIES}) do
                local group = side == Battle.TargetGroup.PARTY and self.party or self.enemies
                for i = 1, #group do
                    if group[i].dead == false and self:is_targetable(side, i) then table.insert(candidates, {side, i}) end
                end
            end
            if #candidates > 0 then
                local pick = candidates[math.random(1, #candidates)]
                action.target_group, action.target_index, action.target_list = pick[1], pick[2], nil
            end
        end
        -- Attacks that revive are for the dead, the other ones for the living.
        local target_list = action.target_group == Battle.TargetGroup.PARTY and self.party or self.enemies
        -- An enemy can always aim at itself, whether it is targetable or not.
        local function valid(i, chosen_by_ai)
            local combatant = target_list[i]
            if combatant == nil or combatant.dead ~= revives then return false end
            -- The scripts of the arms of Carry Armor make a party member untargetable when they queue the grab,
            -- which still has to reach it.
            if chosen_by_ai and actor_side == Battle.TargetGroup.ENEMIES and not combatant.absent then return true end
            return self:is_targetable(action.target_group, i) or (action.target_group == actor_side and i == action.actor)
        end
        if action.target_list ~= nil then
            -- Targets chosen by an AI script.
            for _, target in ipairs(action.target_list) do
                if valid(target, true) then table.insert(current.targets, target) end
            end
        elseif action.target_index ~= nil then
            if valid(action.target_index) then
                table.insert(current.targets, action.target_index)
            elseif not revives and not action.no_retarget then
                -- The target died: retarget to the first living one of the same group.
                for i = 1, #target_list do
                    if valid(i) then table.insert(current.targets, i) break end
                end
            end
        else
            for i = 1, #target_list do
                if valid(i) then table.insert(current.targets, i) end
            end
        end
        -- The formations keep the short range attacks from some enemies: covered and far ones.
        if not self:limit_to_reach(current, action, attack) then
            print(self:get_combatant_name(actor_side, action.actor) .. " can't reach the target")
            self:show_timed_message("Can't reach")
            current.hit_done = true
            self:update_action(timer:get_game_time_total())
            return
        end
        -- Allies with Cover materia run in front of a member with critical HP that is the target of an
        -- attack of an enemy, and take it. They go back when the action is over.
        if actor_side == Battle.TargetGroup.ENEMIES and not action.is_counter and action.target_group == Battle.TargetGroup.PARTY
          and #current.targets == 1 and (attack.damage.formula == 1 or attack.damage.formula == 2) then
            local covered = current.targets[1]
            local cover = self:find_cover(covered)
            if cover ~= nil then
                local cover_entity = self:get_entity(Battle.TargetGroup.PARTY, cover)
                local covered_entity = self:get_entity(Battle.TargetGroup.PARTY, covered)
                if cover_entity ~= nil and covered_entity ~= nil then
                    local home = self.party[cover].home
                    if home == nil then
                        local hx, hy, hz = cover_entity:get_position()
                        home = {x = hx, y = hy, z = hz}
                    end
                    local x, y, z = covered_entity:get_position()
                    local dx, dy = self:get_row_direction(x, y)
                    current.cover = {covered = covered, index = cover, home = home}
                    self:slide_party(cover, {x = x + dx * self.COVER_DISTANCE, y = y + dy * self.COVER_DISTANCE, z = z}, self.COVER_MOVE_TIME)
                else
                    current.cover = {covered = covered, index = cover}
                end
            end
        end
        -- Counterattacks that lost their target (it died before they happened) are cancelled.
        if action.no_retarget and #current.targets == 0 then
            print("The counterattack has no target anymore.")
            current.hit_done = true
            self:update_action(timer:get_game_time_total())
            return
        end
        -- What revives shows its effect on a living target too, though it does nothing to it.
        current.wasted = nil
        if revives and #current.targets == 0 then
            local chosen = action.target_list or (action.target_index ~= nil and {action.target_index}) or {}
            for _, t in ipairs(chosen) do
                if target_list[t] ~= nil and not target_list[t].dead then
                    current.wasted = current.wasted or {}
                    current.wasted[t] = true
                    table.insert(current.targets, t)
                end
            end
        end
        -- Limits that are not attacks.
        if actor_side == Battle.TargetGroup.PARTY and action.limit ~= nil and self:get_special_limit(action.attack_id) ~= nil then
            self:start_action_camera(actor_side, action, attack, current.targets)
            self:run_special_limit(current, action)
            return
        end
        local script = action.script
        if script == nil and actor_side == Battle.TargetGroup.PARTY then
            local script_type = (action.attack_id ~= nil or action.item_id ~= nil or action.coin_gil ~= nil) and "magic" or "attack"
            if action.throw_item ~= nil or action.coin_gil ~= nil then script_type = "throw" end
            if action.command == self.MANIP_COMMAND and action.attack_id == nil then script_type = "manip" end
            -- The physical limits use the animation of the attack.
            if action.limit ~= nil and (attack.damage.formula == 1 or attack.damage.formula == 11) then script_type = "attack" end
            -- The animation of the limit itself, if the model has it.
            local limit_script, limit_tag = nil, nil
            if action.limit ~= nil then
                limit_script, limit_tag = self:get_limit_script(action.actor, action.limit_technique or action.attack_id)
            end
            self.next_animation_tag = limit_tag
            -- A limit that hits several times has no hit marks in its script: the hits start with the animations of
            -- the limit itself (44 to 51) and are spread over their duration.
            if limit_script ~= nil and limit_tag ~= nil and attack.hits ~= nil then
                local steps = BattleAnimations.get_scripts(self:get_model_name(Battle.TargetGroup.PARTY, action.actor))[limit_script]
                local entity = self:get_entity(Battle.TargetGroup.PARTY, action.actor)
                local prefix = battle_manager:get_party_animation_prefix(action.actor - 1)
                local marked, span, last_length = {}, 0, 0
                for _, step in ipairs(steps) do
                    if step.type == "anim" and step.number >= 44 and step.number <= 51 then
                        if span == 0 then table.insert(marked, {type = "hit"}) end
                        local name = string.format("%s_%s_%02d", prefix, limit_tag, step.number - 44)
                        local length = entity ~= nil and entity:get_animation_length(name) or 0
                        last_length = math.max(length / BattleAnimations.SPEED, BattleAnimations.MIN_FRAME_TIME)
                        span = span + last_length
                    end
                    table.insert(marked, step)
                end
                -- The last animation of the ones that go from target to target is the way back.
                if self.FOLLOW_LIMITS[action.attack_id] then span = span - last_length end
                current.limit_span = span
                limit_script = marked
            end
            if action.command == Characters.E_SKILL_COMMAND and action.attack_id ~= nil then script_type = "eskill" end
            script = limit_script or self:get_script_number(actor_side, action.actor, script_type)
            -- The techniques of the chain of Tifa don't run to the enemy (the first one does it): she goes to
            -- the new target if it is another one, and stays in front of the enemy until the last one.
            if type(script) == "number" and action.limit ~= nil and action.limit.chain == true then
                local member = self.party[action.actor]
                if action.limit_follow and member.chain_target ~= action.target_index then
                    local steps = {{type = "anim", number = 26}, {type = "move", distance = 300}}
                    for _, step in ipairs(BattleAnimations.get_scripts(self:get_model_name(actor_side, action.actor))[script] or {}) do
                        table.insert(steps, step)
                    end
                    script = steps
                end
                member.chain_target = (action.no_atb and action.target_index) or nil
            end
        end
        -- Using things costs something. If it can't be paid anymore, the action fizzles.
        local function fizzle(message)
            print(message)
            current.hit_done = true
            current.targets = {}
            current.pending = 0
            self:update_action(timer:get_game_time_total())
        end
        -- Silence stops the actions that were chosen before it, too. Nothing is paid.
        if self:is_silenced_action(action, attack) then
            fizzle(self:get_combatant_name(actor_side, action.actor) .. " is silenced")
            return
        end
        if actor_side == Battle.TargetGroup.PARTY then
            local stats = Characters[self.party[action.actor].character].stats
            if action.item_id ~= nil then
                -- Items are used up.
                local owned = 0
                for slot = 0, MAX_INVENTORY_SLOTS do
                    if Inventory[slot] ~= nil and Inventory[slot].item == action.item_id then owned = owned + Inventory[slot].quantity end
                end
                if owned < 1 then fizzle("No more " .. attack.name) return end
                Inventory.remove_item(action.item_id, 1)
            elseif action.coin_gil ~= nil then
                -- The gil is spent.
                if (Inventory.money or 0) < action.coin_gil then fizzle("Not enough gil") return end
                Inventory.money = Inventory.money - action.coin_gil
            elseif action.throw_item ~= nil then
                -- The thrown thing is gone.
                local owned = 0
                for slot = 0, MAX_INVENTORY_SLOTS do
                    if Inventory[slot] ~= nil and Inventory[slot].item == action.throw_item then owned = owned + Inventory[slot].quantity end
                end
                if owned < 1 then fizzle("No more " .. attack.name) return end
                Inventory.remove_item(action.throw_item, 1)
            elseif action.attack_id ~= nil and not action.mimed and not action.slot then
                local cost = self:get_spell_cost(attack.mp, action.links)
                -- The scripts of the characters never check or spend MP.
                if action.ai_member then cost = 0 end
                local can_pay = stats.mp.current >= cost
                -- Quadra Magic casts the spell four times with half of its power, for the MP of one cast, a
                -- number of times per battle. TODO: Unverified: the targets of each cast.
                if action.links ~= nil and (action.links.quadra or 0) > 0 and can_pay then
                    local used = self.party[action.actor].quadra_used[action.attack_id] or 0
                    if used < action.links.quadra then
                        self.party[action.actor].quadra_used[action.attack_id] = used + 1
                        current.quadra = true
                    end
                end
                if cost > 0 then
                    if not can_pay then
                        self:show_timed_message(self.NOT_ENOUGH_MP)
                        fizzle("Not enough MP for " .. attack.name)
                        return
                    end
                    self:apply_damage(actor_side, action.actor, cost, true)
                end
                if action.summon ~= nil then
                    local used = self.party[action.actor].summon_used[action.attack_id] or 0
                    if (action.summon.times or 1) < 255 then
                        if used >= (action.summon.times or 1) then fizzle("No summons left of " .. attack.name) return end
                        self.party[action.actor].summon_used[action.attack_id] = used + 1
                    end
                end
            end
        end
        -- Enemy frogs can't use the attacks that cost MP.
        if actor_side == Battle.TargetGroup.ENEMIES and (attack.mp or 0) > 0
          and self:has_status(actor_side, action.actor, BattleStatus.FROG) then
            fizzle(self:get_combatant_name(actor_side, action.actor) .. " can't use " .. attack.name .. " as a frog")
            return
        end
        if actor_side == Battle.TargetGroup.ENEMIES and not self:pay_enemy_mp(action.actor, attack) then
            -- The window only shows the name of the attack, and nothing happens.
            self:show_timed_message(attack.name)
            fizzle(self:get_combatant_name(actor_side, action.actor) .. " doesn't have enough MP for " .. attack.name)
            return
        end
        -- Limits empty the bar.
        if actor_side == Battle.TargetGroup.PARTY and action.limit ~= nil then self:use_limit(action) end
        -- Widening an action that has one target takes a use of All (spells with the materia linked) or of
        -- Mega All.
        if actor_side == Battle.TargetGroup.PARTY and not action.mimed and not self:spend_all(action, attack) then
            fizzle("No more All left for " .. attack.name)
            return
        end
        -- Spells, summons, items and enemy attacks show their names.
        -- The scripts of the animations of the enemies say if the name is shown, and when (opcode 0xEA).
        local name_in_script = nil
        if actor_side == Battle.TargetGroup.ENEMIES and type(action.script) == "number" then
            local steps = BattleAnimations.get_scripts(self:get_model_name(actor_side, action.actor))[action.script]
            if steps ~= nil and #steps > 0 then
                name_in_script = false
                for _, step in ipairs(steps) do if step.type == "name" then name_in_script = true end end
            end
        end
        if (action.attack_id ~= nil or action.item_id ~= nil) and name_in_script == nil then
            self:show_message(attack.name, action.limit ~= nil)
        end
        -- Summons play their own sequence after the cast pose, and the hit lands during it.
        local summon = action.attack_id ~= nil and UiContainer.BattleFx:has_summon(attack.id)
        local summon_started = false
        local function start_summon()
            if summon_started then do return end end
            summon_started = true
            UiContainer.BattleFx:play_summon(
              attack, actor_side, action.actor, action.target_group, current.targets,
              function() self:apply_action_hit() end,
              function() current.pending = current.pending - 1 end
            )
        end
        -- Thrown things fly to the target, and the hit lands when they arrive.
        local throw = (action.throw_item ~= nil or action.coin_gil ~= nil) and actor_side == Battle.TargetGroup.PARTY
        local throw_started = false
        local function start_throw()
            if throw_started then do return end end
            throw_started = true
            -- The thing leaves the hand halfway through the throwing animation (21), which comes after the hit mark.
            local delay = 0
            local thrower = self:get_entity(actor_side, action.actor)
            local anim = self:get_animation_name(actor_side, action.actor, 21)
            if thrower ~= nil and anim ~= nil then
                delay = thrower:get_animation_length(anim) / BattleAnimations.SPEED / 2
            end
            local ok = pcall(function()
                UiContainer.BattleFx:play_throw(
                  actor_side, action.actor, action.target_group, current.targets, action.coin_gil ~= nil and "common_zeni" or self:get_throw_mesh(action.throw_item), delay,
                  function() self:apply_action_hit() end,
                  function() current.pending = current.pending - 1 end
                )
            end)
            if not ok then
                self:apply_action_hit()
                current.pending = current.pending - 1
            end
        end
        -- Recorded effects that hit late start after the cast pose, like summons.
        local late = not summon and not throw and action.attack_id ~= nil
          and UiContainer.BattleFx:get_late_recording(attack) or nil
        local late_started, landed = false, false
        local function land()
            if not landed then landed = true self:apply_action_hit() end
        end
        local function start_late()
            if late_started then do return end end
            late_started = true
            local ended = false
            local function finish()
                if not ended then ended = true current.pending = current.pending - 1 end
            end
            local ok, err = pcall(function()
                -- The user of a limit may have run to the target: the effect goes from its place.
                local queue = self.animation_queues[tostring(actor_side) .. "_" .. tostring(action.actor)]
                local home = queue ~= nil and queue.home or nil
                UiContainer.BattleFx:play_recorded(
                  late, action.target_group, current.targets, land, finish,
                  {
                      side = actor_side, index = action.actor, position = home, attack_id = action.attack_id,
                      on_second = actor_side == Battle.TargetGroup.PARTY and action.command == self.FORM_COMMAND
                        and function() self:apply_second_attack(current) end or nil,
                  }
                )
            end)
            if not ok then
                print("Battle effect: " .. tostring(err))
                land()
                finish()
            end
        end
        current.pending = (summon or throw or late) and 2 or 1
        -- The aura of the caster.
        -- Only the first technique of a chain has it.
        if action.attack_id ~= nil and actor_side == Battle.TargetGroup.PARTY and not action.limit_follow then
            local ok, err = pcall(function()
                local kind = action.limit ~= nil and 1 or UiContainer.BattleFx:aura_kind(action, summon)
                UiContainer.BattleFx:start_aura(kind, actor_side, action.actor)
            end)
            if not ok then print("Battle aura: " .. tostring(err)) end
        end
        -- The camera of what is used (summons have their own).
        if not summon then self:start_action_camera(actor_side, action, attack, current.targets) end
        -- The hit mark of the script. The hits of a limit that hits several times don't wait for the effect.
        local function reach_late()
            start_late()
            if action.limit ~= nil and (attack.hits or 1) > 1 then land() end
        end
        -- The effects of the limits start where their scripts say, with the animations.
        if late ~= nil and action.limit ~= nil then self.next_effect_start = start_late end
        -- The scripts of the spells and of the attacks of the enemies mark with the effect step when the effect starts
        -- and the damage lands, while the animations go on (the end of the cast, the way back). Summons and thrown
        -- things have their own timing, and the limits start their effects as said above.
        if action.limit == nil and not summon and not throw and type(script) == "number" then
            local steps = BattleAnimations.get_scripts(self:get_model_name(actor_side, action.actor))[script]
            local has_effect, has_hit = false, false
            for _, step in ipairs(steps or {}) do
                if step.type == "effect" then has_effect = true elseif step.type == "hit" then has_hit = true end
            end
            if has_effect and not has_hit then
                self.next_trigger = function()
                    if late then reach_late() else self:apply_action_hit() end
                end
            end
        end
        if name_in_script then self.next_name = attack.name end
        local played = self:play_script(
          actor_side, action.actor, script, action.no_atb == true and action.limit ~= nil and action.limit.chain == true,
          function()
              if summon then start_summon() elseif throw then start_throw() elseif late then reach_late()
              else self:apply_action_hit()
              end
          end,
          function()
              current.pending = current.pending - 1
              -- A script without a hit mark still ends with the summon.
              if summon then start_summon() end
              if throw then start_throw() end
              if late then reach_late() end
          end,
          current.targets[1] ~= nil and {side = action.target_group, index = current.targets[1]} or nil
        )
        if not played then
            if summon then
                -- Nothing to play for the attacker: the summon starts right away.
                current.pending = 1
                start_summon()
            elseif throw then
                current.pending = 1
                start_throw()
            elseif late then
                current.pending = 1
                reach_late()
            else
                -- Nothing to play for the attacker: the hit lands right away.
                current.pending = 0
            end
        end
        self:update_action(timer:get_game_time_total())
    end,

    --- Applies the damage of the current action, and starts the reactions of the targets.
    --- Brings a dead combatant back to life.
    --
    -- It comes back with 1 HP at least, the attack heals it afterwards.
    revive = function(self, side, index)
        local combatant = self:get_combatant(side, index)
        if combatant == nil or combatant.dead == false or combatant.absent then do return end end
        combatant.dead = false
        combatant.atb = 0
        combatant.status = {}
        combatant.held = nil
        combatant.waiting = false
        combatant.acting = false
        self:update_status_visuals(side, index)
        if side == Battle.TargetGroup.PARTY then
            Characters[combatant.character].stats.hp.current = 1
            self:update_party_bars(index)
            self:update_name_colours()
        else
            combatant.stats.hp = 1
            -- It may be dying, or waiting to disappear.
            combatant.death_pending = false
            DeathEffect:cancel(index)
            for i = #self.pending_hides, 1, -1 do
                local hide = self.pending_hides[i]
                if hide.index == index then
                    table.remove(self.pending_hides, i)
                    if hide.on_done ~= nil then hide.on_done() end
                end
            end
            -- As ff7.exe (0x433e00), it is targetable and active again.
            combatant.shown, combatant.active = true, true
            self:set_enemy_targetable(combatant, true)
            battle_manager:set_enemy_visible(index - 1, true)
        end
        self:update_near_death(side, index)
        -- Back to idle, it was lying on the floor.
        local entity = self:get_entity(side, index)
        local name = self:get_animation_name(side, index, 0)
        if entity ~= nil and name ~= nil then entity:play_animation(name) end
        print(self:get_combatant_name(side, index) .. " is back")
    end,

    --- Picks a random living combatant of a side, nil if there is none.
    random_living = function(self, side)
        local list = side == Battle.TargetGroup.PARTY and self.party or self.enemies
        local alive = {}
        for i = 1, #list do
            if list[i].dead == false and self:is_targetable(side, i) then table.insert(alive, i) end
        end
        if #alive == 0 then return nil end
        return alive[math.random(1, #alive)]
    end,

    --- Checks if an enemy is covered by another one, which short range attacks can't go past (ff7.exe,
    -- 0x432d00): one in a lower row that shares a cover flag with it.
    is_covered = function(self, target)
        local enemy = self.enemies[target]
        if enemy == nil or enemy.cover == nil then return false end
        for i, other in ipairs(self.enemies) do
            if i ~= target and not other.dead and other.cover ~= nil and (other.row or 1) < (enemy.row or 1)
              and self:is_targetable(Battle.TargetGroup.ENEMIES, i) then
                for flag = 1, #enemy.cover do
                    if enemy.cover:sub(flag, flag) == "1" and other.cover:sub(flag, flag) == "1" then return true end
                end
            end
        end
        return false
    end,

    --- Checks if the cover of the enemies stops an attack: a short range one, without Long Range.
    is_blocked_by_cover = function(self, attack, side, index, target_group, target)
        -- Only the party is kept from the covered enemies: a manipulated enemy (an actor of the enemies that aims at the
        -- other enemies) uses its attacks on any of them.
        return side == Battle.TargetGroup.PARTY and target_group == Battle.TargetGroup.ENEMIES
          and attack.target ~= nil and attack.target.short_range == 1
          and not self:has_long_range(side, index) and self:is_covered(target)
    end,

    --- Checks if an enemy is too far for an action of a party member (ff7.exe, 0x5da1ee): melee attacks
    -- (by their elements) and Steal don't reach the far rows without Long Range.
    is_out_of_reach = function(self, action, attack, side, index, target_group, target)
        local rules = Game.BattleRules
        if side ~= Battle.TargetGroup.PARTY or target_group ~= Battle.TargetGroup.ENEMIES
          or rules == nil or rules.far_row == nil then
            return false
        end
        local enemy = self.enemies[target]
        if enemy == nil or (enemy.row or 1) < rules.far_row or self:has_long_range(side, index) then return false end
        -- TODO: Unverified: thrown weapons reach everything.
        if action.throw_item ~= nil then return false end
        if action.command == self.STEAL_COMMAND and action.attack_id == nil and action.item_id == nil then return true end
        for _, element in ipairs(attack.elements or {}) do
            if math.floor(rules.melee_elements / 2 ^ element) % 2 == 1 then return true end
        end
        return false
    end,

    --- Picks a random living enemy that the cover of the others doesn't keep an attack from.
    random_uncovered = function(self, attack, side, index)
        local free = {}
        for i, enemy in ipairs(self.enemies) do
            if enemy.dead == false and self:is_targetable(Battle.TargetGroup.ENEMIES, i)
              and not self:is_blocked_by_cover(attack, side, index, Battle.TargetGroup.ENEMIES, i) then
                table.insert(free, i)
            end
        end
        if #free == 0 then return nil end
        return free[math.random(1, #free)]
    end,

    --- Changes the targets of an action to the ones that it can reach: a short range attack at covered
    -- enemies goes to the uncovered ones, and melee attacks lose the targets that are too far.
    --
    -- @return False if it had targets and none of them can be reached.
    limit_to_reach = function(self, current, action, attack)
        local group = action.target_group
        if #current.targets == 0 then return true end
        local free = {}
        for _, t in ipairs(current.targets) do
            if not self:is_blocked_by_cover(attack, current.side, action.actor, group, t) then table.insert(free, t) end
        end
        if #free == 0 then
            if #current.targets == 1 then
                free = {self:random_uncovered(attack, current.side, action.actor)}
            else
                for i, enemy in ipairs(self.enemies) do
                    if enemy.dead == false and self:is_targetable(group, i)
                      and not self:is_blocked_by_cover(attack, current.side, action.actor, group, i) then
                        table.insert(free, i)
                    end
                end
            end
        end
        local reached = {}
        for _, t in ipairs(free) do
            if not self:is_out_of_reach(action, attack, current.side, action.actor, group, t) then
                table.insert(reached, t)
            end
        end
        current.targets = reached
        return #reached > 0
    end,

    --- Applies the hit of the action being executed. Quadra Magic repeats it three more times.
    apply_action_hit = function(self)
        local current = self.current_action
        if current == nil or current.hit_done == true then do return end end
        current.hit_done = true
        local action = current.action
        local attack = self:apply_links(self:get_action_attack(action), action.links)
        if current.quadra then attack = self:apply_quadra(attack) end
        -- Steal and Sense do no damage.
        if current.side == Battle.TargetGroup.PARTY and action.attack_id == nil and action.item_id == nil and action.limit == nil
          and action.target_group == Battle.TargetGroup.ENEMIES and current.targets[1] ~= nil then
            if action.command == self.STEAL_COMMAND then
                self:try_steal(action.actor, current.targets[1], false)
                return
            elseif action.command == self.SENSE_COMMAND then
                self:sense(action.actor, current.targets[1])
                return
            elseif action.command == self.MANIP_COMMAND then
                self:manipulate(action.actor, current.targets[1])
                return
            end
        end
        if current.side == Battle.TargetGroup.PARTY and action.limit ~= nil then self:play_limit_hit(current, action) end
        -- The counterattacks of this hit go in front of the queue, in order.
        self.ai_counter_count = 0
        local hits = (action.limit ~= nil and current.side == Battle.TargetGroup.PARTY and attack.hits ~= nil) and attack.hits or 1
        if hits > 1 then
            -- A limit that hits several times (Omnislash...): the attack data tells if each hit goes to a random
            -- enemy, or all of them go to the targets.
            local random = (attack.target.random or 0) == 1 and action.target_group == Battle.TargetGroup.ENEMIES
            local number = 0
            -- Spread over the animation of the limit, if it is known.
            local delay = (current.limit_span or 0) > 0 and current.limit_span / hits or self.LIMIT_HIT_DELAY
            current.pending = current.pending + 1
            -- The enemies defeated stay until the limit is over (see update_action).
            current.fallen = {}
            local function one()
                number = number + 1
                local target, fallen = nil, false
                if random and number <= hits then
                    target = self:random_living(Battle.TargetGroup.ENEMIES)
                    -- Without anyone left, the rest of the hits go to the ones that are still there.
                    if target == nil then
                        local list = {}
                        for t in pairs(current.fallen) do list[#list + 1] = t end
                        table.sort(list)
                        if #list > 0 then target, fallen = list[math.random(1, #list)], true end
                    end
                end
                if number > hits or (random and target == nil) then
                    self:stop_following(current)
                    current.pending = current.pending - 1
                    return
                end
                if random and self.FOLLOW_LIMITS[action.attack_id] then self:follow_target(current, action, target) end
                local saved = current.targets
                if random then current.targets = {target} end
                self.ai_counter_count = 0
                if fallen then self:hit_fallen(current, action, attack, target)
                else self:apply_hit_pass(current, action, attack, number)
                end
                current.targets = saved
                table.insert(self.delayed_calls, {time = timer:get_game_time_total() + delay, call = one})
            end
            one()
        else
            self:apply_hit_pass(current, action, attack, 1)
        end
        -- Morph: an enemy that is defeated by it turns into its morph item.
        if current.side == Battle.TargetGroup.PARTY and action.command == self.MORPH_COMMAND and action.attack_id == nil
          and action.limit == nil and current.targets[1] ~= nil and action.target_group == Battle.TargetGroup.ENEMIES then
            local target = current.targets[1]
            local enemy = self.enemies[target]
            local source = battle_manager:get_enemy(target - 1)
            if enemy ~= nil and enemy.dead and source ~= nil and source:get_morph() >= 0 then
                -- The item goes to the inventory right away, and the enemy drops nothing else.
                enemy.morphed = true
                local item_id = source:get_morph()
                Inventory.add_item(item_id, 1)
                local item = Game.Items[item_id]
                self:show_message("Morphed into " .. (item ~= nil and item.name or "an item"))
            end
        end
        -- Mug steals while it attacks (even if the attack kills the enemy).
        if current.side == Battle.TargetGroup.PARTY and action.command == self.MUG_COMMAND and action.attack_id == nil
          and action.limit == nil and current.targets[1] ~= nil and action.target_group == Battle.TargetGroup.ENEMIES then
            self:try_steal(action.actor, current.targets[1], true, true)
        end
        -- Added Cut (Cloud attacks with his weapon after the spell) and Steal as well (a steal attempt) go
        -- after the spell, and after all the casts of Quadra Magic.
        local links = action.links
        local added_cut = links ~= nil and (links.added_cut or 0) > 0 and action.attack_id ~= nil and current.side == Battle.TargetGroup.PARTY
        local steal = links ~= nil and (links.steal_as_well or 0) > 0 and current.side == Battle.TargetGroup.PARTY
          and action.target_group == Battle.TargetGroup.ENEMIES
        -- Steal as well happens with the spell, even if it kills the enemy.
        if steal and current.targets[1] ~= nil then
            self:try_steal(action.actor, current.targets[1], true)
        end
        if added_cut then
            current.pending = current.pending + 1
            -- The first target that is still alive.
            local function first_target()
                for _, t in ipairs(current.targets) do
                    if self.enemies[t] ~= nil and not self.enemies[t].dead then return t end
                end
                return nil
            end
            local function finish() current.pending = current.pending - 1 end
            -- The attack of Added Cut waits for the animation of the spell to end, as a new animation of
            -- the character would cut it.
            local added_cut_attack
            added_cut_attack = function()
                local key = tostring(Battle.TargetGroup.PARTY) .. "_" .. tostring(action.actor)
                if self.animation_queues[key] ~= nil then
                    table.insert(self.delayed_calls, {time = timer:get_game_time_total() + 0.1, call = added_cut_attack})
                    return
                end
                local target = first_target()
                local hit_done = false
                local function hit()
                    if hit_done then return end
                    hit_done = true
                    self.ai_counter_count = 0
                    self:apply_hit_pass(current, action, self:get_weapon_attack(action.actor), 2)
                end
                local played = target ~= nil and self:play_script(
                  Battle.TargetGroup.PARTY, action.actor, self:get_script_number(Battle.TargetGroup.PARTY, action.actor, "attack"), false,
                  hit, function() hit() finish() end, {side = Battle.TargetGroup.ENEMIES, index = target}
                )
                if not played then
                    hit()
                    finish()
                end
            end
            table.insert(self.delayed_calls, {
                time = timer:get_game_time_total() + (current.quadra and 4 or 1) * self.QUADRA_DELAY,
                call = added_cut_attack,
            })
        end
        -- 2x-Cut and 4x-Cut hit again and again, with the animation of the attack each time.
        local strikes = (action.attack_id == nil and current.side == Battle.TargetGroup.PARTY) and self.COMMAND_STRIKES[action.command] or nil
        if strikes ~= nil and strikes > 1 then
            current.pending = current.pending + 1
            local list = self.enemies
            local last_target = current.targets[1]
            local function finish() current.pending = current.pending - 1 end
            local strike
            strike = function(number)
                if number > strikes then finish() return end
                local key = tostring(Battle.TargetGroup.PARTY) .. "_" .. tostring(action.actor)
                if self.animation_queues[key] ~= nil then
                    table.insert(self.delayed_calls, {time = timer:get_game_time_total() + 0.1, call = function() strike(number) end})
                    return
                end
                -- The target of each hit: a random enemy for 4x-Cut, the same one for 2x-Cut (or another if it
                -- died, unless it is a counterattack, which only hits the one that attacked).
                local target = nil
                local weapon_attack = self:get_weapon_attack(action.actor)
                if self.COMMAND_RANDOM[action.command] and not action.no_retarget then
                    target = self:random_uncovered(weapon_attack, current.side, action.actor)
                elseif last_target ~= nil and list[last_target] ~= nil and not list[last_target].dead then target = last_target
                elseif not action.no_retarget then target = self:random_uncovered(weapon_attack, current.side, action.actor)
                end
                if target == nil or current.side ~= Battle.TargetGroup.PARTY or self.party[action.actor] == nil then finish() return end
                last_target = target
                local done = false
                local function hit()
                    if done then return end
                    done = true
                    local targets = current.targets
                    current.targets = {target}
                    self.ai_counter_count = 0
                    self:apply_hit_pass(current, action, self:get_weapon_attack(action.actor), 2)
                    current.targets = targets
                end
                local played = self:play_script(
                  Battle.TargetGroup.PARTY, action.actor, self:get_script_number(Battle.TargetGroup.PARTY, action.actor, "attack"), false,
                  hit, function() hit() strike(number + 1) end, {side = Battle.TargetGroup.ENEMIES, index = target}
                )
                if not played then
                    hit()
                    strike(number + 1)
                end
            end
            table.insert(self.delayed_calls, {time = timer:get_game_time_total() + 0.1, call = function() strike(2) end})
        end
        if current.quadra then
            for pass = 2, 4 do
                current.pending = current.pending + 1
                table.insert(self.delayed_calls, {
                    time = timer:get_game_time_total() + (pass - 1) * self.QUADRA_DELAY,
                    call = function()
                        self.ai_counter_count = 0
                        self:apply_hit_pass(current, action, attack, pass)
                        current.pending = current.pending - 1
                    end,
                })
            end
        end
    end,

    --- Seconds between the hits of the limits that hit several times.
    LIMIT_HIT_DELAY = 0.15,

    --- Seconds between the casts of Quadra Magic.
    QUADRA_DELAY = 0.45,

    --- Calls waiting for their time, {time = game time, call = function}.
    delayed_calls = {},

    --- Runs the delayed calls that are due.
    update_delayed_calls = function(self, now)
        for i = #self.delayed_calls, 1, -1 do
            local delayed = self.delayed_calls[i]
            if now >= delayed.time then
                table.remove(self.delayed_calls, i)
                local ok, err = pcall(delayed.call)
                if not ok then print("Delayed call failed: " .. tostring(err)) end
            end
        end
    end,

    --- Time between the steps of the turn that a character does when it learns an enemy skill, and number of steps.
    LEARN_SPIN_STEP = 0.05,
    LEARN_SPIN_STEPS = 16,

    --- Makes the Enemy Skill materia of a party member learn the enemy skill that an attack hit it with.
    --
    -- The skill is learned by all the Enemy Skill materia of the character, but only if none of them knows
    -- it already. The character turns around once and the message "<skill> learned!" is shown.
    --
    -- @param current The action being executed (it waits for the turn).
    -- @param attack_id ID of the attack that hit.
    -- @param index Index of the party member.
    learn_enemy_skill = function(self, current, attack_id, index)
        local attack = Game.Attacks[attack_id or -1]
        if attack == nil then return end
        local skill = attack_id - Characters.FIRST_E_SKILL_ATTACK + 1
        if skill < 1 or skill > 24 then return end
        local member = self.party[index]
        local character = member ~= nil and Characters[member.character] or nil
        if character == nil then return end
        local materias = {}
        for _, part in ipairs({"weapon", "armor"}) do
            for slot = 0, 7 do
                local equipped = character[part].materia[slot]
                if equipped ~= nil and equipped.id == Materia.ENEMY_SKILL_ID then
                    if equipped.skills ~= nil and equipped.skills[skill] == true then return end
                    table.insert(materias, equipped)
                end
            end
        end
        if #materias == 0 then return end
        for _, equipped in ipairs(materias) do
            equipped.skills = equipped.skills or {}
            equipped.skills[skill] = true
        end
        print(character.name .. " learns " .. attack.name)
        local entity = self:get_entity(Battle.TargetGroup.PARTY, index)
        current.pending = current.pending + 1
        local now = timer:get_game_time_total()
        local start = entity ~= nil and entity:get_rotation() or 0
        for step = 1, self.LEARN_SPIN_STEPS do
            table.insert(self.delayed_calls, {
                time = now + step * self.LEARN_SPIN_STEP,
                call = function()
                    if entity ~= nil then entity:set_rotation((start + step * 360 / self.LEARN_SPIN_STEPS) % 360) end
                    if step == self.LEARN_SPIN_STEPS then current.pending = current.pending - 1 end
                end
            })
        end
        self:show_message(self:clean_name(attack.name) .. " learned!")
    end,

    --- Applies an attack to the targets of the action once.
    --
    -- @param pass 1 for the first time, more for the repetitions of Quadra Magic, which skip the
    -- targets that died (or go to the first one alive if all of them did).
    apply_hit_pass = function(self, current, action, attack, pass)
        local revives = self:attack_revives(attack)
        local targets = current.targets
        if pass > 1 and not revives then
            local list = action.target_group == Battle.TargetGroup.PARTY and self.party or self.enemies
            targets = {}
            for _, t in ipairs(current.targets) do
                if list[t] ~= nil and not list[t].dead and self:is_targetable(action.target_group, t) then
                    table.insert(targets, t)
                end
            end
            if #targets == 0 then
                for i = 1, #list do
                    if not list[i].dead and self:is_targetable(action.target_group, i) then table.insert(targets, i) break end
                end
            end
            -- The hits after the first one can't reach further than it.
            local near = {}
            for _, t in ipairs(targets) do
                if not self:is_out_of_reach(action, attack, current.side, action.actor, action.target_group, t) then
                    table.insert(near, t)
                end
            end
            targets = near
        end
        if current.wasted ~= nil then
            local others = {}
            for _, t in ipairs(targets) do
                if current.wasted[t] and not self:get_combatant(action.target_group, t).dead then
                    UiContainer.BattleFx:play_model_effect(attack, action.target_group, t, true)
                else others[#others + 1] = t
                end
            end
            targets = others
        end
        for _, t0 in ipairs(targets) do
            local target_group = action.target_group
            local t = t0
            -- The ally that covers the target takes the attack (decided when the action started).
            if current.cover ~= nil and target_group == Battle.TargetGroup.PARTY and t == current.cover.covered
              and not self.party[current.cover.index].dead then
                t = current.cover.index
            end
            -- Reflect bounces spells to the other side.
            if attack.reflectable and self:has_status(target_group, t, BattleStatus.REFLECT) then
                local other = target_group == Battle.TargetGroup.PARTY and Battle.TargetGroup.ENEMIES or Battle.TargetGroup.PARTY
                local bounce = self:random_living(other)
                if bounce ~= nil then
                    print(attack.name .. " is reflected")
                    target_group, t = other, bounce
                end
            end
            if revives then self:revive(target_group, t) end
            local was_dead = target_group == Battle.TargetGroup.ENEMIES and self.enemies[t].dead
            local result = self:calculate_attack(attack, current.side, action.actor, target_group, t, #targets)
            -- The ones that the scripts make immune take no damage from the physical or the magical attacks.
            if result.amount > 0 and not result.mp then
                if target_group == Battle.TargetGroup.PARTY and self:is_ai_member(t) then self:start_member_ai(t) end
                local target = self:get_combatant(target_group, t)
                local kind = BattleFormulas.hit_kind(math.floor(attack.damage.formula or 0))
                if (kind == "physical" and target.immune_physical) or (kind == "magical" and target.immune_magical) then
                    result.amount = 0
                end
            end
            if current.side == Battle.TargetGroup.PARTY then
                result.amount = debug_party_amount(result.amount)
                if result.extra_mp ~= nil then result.extra_mp = debug_party_amount(result.extra_mp) end
            end
            -- What a physical hit cures is decided before the effects of the attack.
            local physical_cures = self:get_physical_cures(attack, target_group, t)
            if not result.hit then
                print("Miss")
                UiContainer.BattleFx:miss(attack, target_group, t)
            else
                UiContainer.BattleFx:hit(attack, target_group, t, result)
                -- Status effects of the attack.
                self:apply_attack_effects(attack, target_group, t, #targets)
            end
            -- Physical hits wake up, cure Confusion and free manipulated enemies.
            if result.hit then self:apply_physical_cures(physical_cures, target_group, t) end
            if result.hit and result.amount ~= 0 then
                -- What the target has left limits what can be absorbed.
                local hp_before = self:get_combat_stats(target_group, t).hp
                self:apply_damage(target_group, t, result.amount, result.mp)
                local data = attack.damage
                if result.amount > 0 and not result.mp then
                    local absorbed = math.min(result.amount, hp_before)
                    if current.side == Battle.TargetGroup.PARTY then absorbed = debug_party_amount(absorbed) end
                    if (data.drain_hp or 0) == 1 then self:apply_damage(current.side, action.actor, -absorbed, false) end
                    if (data.drain_mp or 0) == 1 then self:apply_damage(current.side, action.actor, -absorbed, true) end
                end
            end
            -- Elixirs restore MP too.
            if result.hit and (result.extra_mp or 0) ~= 0 then self:apply_damage(target_group, t, result.extra_mp, true) end
            local dead = (target_group == Battle.TargetGroup.PARTY and self.party[t].dead)
              or (target_group == Battle.TargetGroup.ENEMIES and self.enemies[t].dead)
            -- The character whose action defeats an enemy gets the kill, that counts for the limit levels.
            if dead and not was_dead and target_group == Battle.TargetGroup.ENEMIES and current.side == Battle.TargetGroup.PARTY
              and self.party[action.actor] ~= nil then
                local killer = Characters[self.party[action.actor].character]
                killer.kills = (killer.kills or 0) + 1
            end
            -- Enemy skills are learned by the Enemy Skill materia of the character that they hit.
            if target_group == Battle.TargetGroup.PARTY and current.side == Battle.TargetGroup.ENEMIES and result.hit
              and not dead and not action.is_counter then
                self:learn_enemy_skill(current, action.attack_id, t)
            end
            -- The limit bar fills with the damage that the enemies do.
            if target_group == Battle.TargetGroup.PARTY and current.side == Battle.TargetGroup.ENEMIES and result.hit
              and result.amount > 0 and not result.mp then
                self:add_limit(t, result.amount)
            end
            -- Party members with counter materia attack back, but a counterattack never triggers another one.
            if target_group == Battle.TargetGroup.PARTY and result.hit and result.amount > 0 and not result.mp and not dead
              and current.side == Battle.TargetGroup.ENEMIES and not action.is_counter then
                local formula = attack.damage.formula
                self:party_counter(t, current.side, action.actor, formula == 1 or formula == 11)
            end
            -- The AI of enemies can counterattack, but a counterattack never triggers another one, and
            -- neither do the actions that an enemy does on itself (the Guard Scorpion raising its tail
            -- would otherwise counterattack with its own laser).
            local on_itself = current.side == target_group and action.actor == t
            if target_group == Battle.TargetGroup.ENEMIES and result.hit and attack.id ~= nil and not action.is_counter
              and not on_itself then
                self:ai_after_hit(attack, current.side, action.actor, t, dead)
            end
            -- Only damage makes the target react.
            local reaction = nil
            local held = dead and target_group == Battle.TargetGroup.ENEMIES and current.fallen ~= nil
            if held then
                current.fallen[t] = true
                self.enemies[t].death_pending = false
                self:play_script(target_group, t, self:enemy_hurt_script(target_group, t), false, nil, nil)
            elseif dead then reaction = "death"
            elseif result.hit and result.amount > 0 and not result.mp then reaction = "hurt"
            end
            if reaction ~= nil then
                current.pending = current.pending + 1
                local played = false
                if not (dead and target_group == Battle.TargetGroup.ENEMIES) then
                    played = self:play_script(
                      target_group, t, self:get_script_number(target_group, t, reaction), dead, nil,
                      function()
                          current.pending = current.pending - 1
                          self:restore_stance(target_group, t)
                      end
                    )
                end
                if not played then current.pending = current.pending - 1 end
            end
            if dead and not held and target_group == Battle.TargetGroup.ENEMIES then
                -- As in the original, the enemy reacts to the hit and then its death effect shows.
                local enemy = self.enemies[t]
                enemy.death_pending = false
                current.pending = current.pending + 1
                local function die()
                    local function done() current.pending = current.pending - 1 end
                    if enemy.dead and not enemy.final_wait then self:start_enemy_death(t, done) else done() end
                end
                if not self:play_script(target_group, t, self:enemy_hurt_script(target_group, t), false, nil, die) then die() end
            end
        end
    end,

    --- Limits whose user goes to the target of each hit (Omnislash). In ff7.exe their effect moves the user, this
    -- is done by hand.
    FOLLOW_LIMITS = {[134] = true},

    --- Distance in front of the target where the user of those limits is.
    FOLLOW_DISTANCE = 2.5,

    --- Makes the user of a limit, and its effect, go to a target.
    follow_target = function(self, current, action, target)
        local entity = self:get_entity(current.side, action.actor)
        local queue = self.animation_queues[tostring(current.side) .. "_" .. tostring(action.actor)]
        if entity == nil then return end
        if current.follow == nil then
            local home = queue ~= nil and queue.home or nil
            if home == nil then
                local x, y, z = entity:get_position()
                home = {x = x, y = y, z = z}
            end
            current.follow = {actor = action.actor, side = current.side, home = home, rotation = entity:get_rotation()}
        end
        current.follow.target = target
        self:update_following()
    end,

    --- Keeps the user of a limit in front of its target, whatever its animation moves it. Called every frame.
    update_following = function(self)
        local follow = self.current_action ~= nil and self.current_action.follow or nil
        if follow == nil then return end
        local entity = self:get_entity(follow.side, follow.actor)
        local target = self:get_entity(Battle.TargetGroup.ENEMIES, follow.target)
        if entity == nil or target == nil then return end
        local tx, ty = target:get_position()
        local dx, dy = follow.home.x - tx, follow.home.y - ty
        local length = math.sqrt(dx * dx + dy * dy)
        if length <= 0 then return end
        -- The animation moves the root of the model away from the position of the entity.
        local x, y, z = entity:get_position()
        local rx, ry = entity:get_bone_position(0)
        if rx == nil or (rx == 0 and ry == 0) then rx, ry = x, y end
        self:face_direction(entity, -dx, -dy)
        local px, py = tx + dx / length * self.FOLLOW_DISTANCE, ty + dy / length * self.FOLLOW_DISTANCE
        entity:set_position(px - (rx - x), py - (ry - y), z)
        UiContainer.BattleFx:follow_limit(px, py)
    end,

    --- Takes the user of a limit back to its place.
    stop_following = function(self, current)
        local follow = current.follow
        if follow == nil then return end
        current.follow = nil
        UiContainer.BattleFx:follow_limit(follow.home.x, follow.home.y)
        local entity = self:get_entity(follow.side, follow.actor)
        if entity == nil then return end
        entity:set_position(follow.home.x, follow.home.y, follow.home.z)
        entity:set_rotation(follow.rotation)
    end,

    --- A hit on an enemy that a limit has already defeated: it is only shown.
    hit_fallen = function(self, current, action, attack, target)
        local group = Battle.TargetGroup.ENEMIES
        local result = self:calculate_attack(attack, current.side, action.actor, group, target, 1)
        if result.hit then UiContainer.BattleFx:hit(attack, group, target, result) end
        self:play_script(group, target, BattleAnimations.enemy.hurt_script, false, nil, nil)
    end,

    --- Finishes the action being executed once all its animations are over.
    update_action = function(self, now)
        local current = self.current_action
        if current == nil then do return end end
        -- If the script didn't mark a hit, it lands when the attacker finishes.
        if current.hit_done == false and current.pending <= 0 then self:apply_action_hit() end
        if current.hit_done == false or current.pending > 0 then do return end end

        -- The enemies defeated by a limit that hits several times die now.
        if current.fallen ~= nil and next(current.fallen) ~= nil then
            local fallen = current.fallen
            current.fallen = {}
            for t in pairs(fallen) do
                if self.enemies[t].dead and not self.enemies[t].final_wait then
                    current.pending = current.pending + 1
                    self:start_enemy_death(t, function() current.pending = current.pending - 1 end)
                end
            end
            if current.pending > 0 then return end
        end

        -- An enemy that is dead dies for good once it has done its final attack.
        local doer = current.side == Battle.TargetGroup.ENEMIES and self.enemies[current.action.actor] or nil
        if doer ~= nil and current.action.death_script then doer.death_script = current.action.script end
        if doer ~= nil and doer.final_wait and not self:has_queued_action(current.side, current.action.actor) then
            doer.final_wait = nil
            if doer.dead then
                -- The script of its last final attack can have its own death: the enemy stays as it is left, with no effect.
                if doer.death_script == nil
                  or BattleAnimations.script_starts_death(self:get_model_name(Battle.TargetGroup.ENEMIES, current.action.actor), doer.death_script) then
                    current.pending = current.pending + 1
                    self:start_enemy_death(current.action.actor, function() current.pending = current.pending - 1 end)
                    return
                end
            end
        end

        local action = current.action
        -- Reset the actor ATB so it starts filling again.
        local actors = current.side == Battle.TargetGroup.PARTY and self.party or self.enemies
        local actor = actors[action.actor]
        -- Counterattacks happen outside the turn of the enemy, so they don't change its ATB.
        if actor ~= nil and not action.is_counter and not action.no_atb then
            actor.atb = 0
            actor.waiting = false
            actor.acting = false
            if current.side == Battle.TargetGroup.PARTY then
                ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(action.actor) .. ".Right.AtbFill"):set_width(0, 0)
                ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(action.actor) .. ".Right.AtbFill"):set_colour(1, 1, 0)
            end
        end
        -- The turn of a manipulated enemy is the one of its controller.
        if action.controller ~= nil and self.party[action.controller] ~= nil then
            local controller = self.party[action.controller]
            controller.atb = 0
            controller.acting = false
            ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(action.controller) .. ".Right.AtbFill"):set_width(0, 0)
            ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(action.controller) .. ".Right.AtbFill"):set_colour(1, 1, 0)
        end
        -- The one that covered goes back to its place.
        if current.cover ~= nil and current.cover.home ~= nil then
            self:return_to_place(current.cover.index, current.cover.home)
        end
        -- A dead character that attacked with Final Attack goes back to lying on the floor.
        if action.final_attack and current.side == Battle.TargetGroup.PARTY then
            self:play_script(current.side, action.actor, self:get_script_number(current.side, action.actor, "death"), true, nil, nil)
        end
        if current.side == Battle.TargetGroup.ENEMIES then
            self:leave_battle(action.actor, self:get_action_attack(action))
        elseif not current.followed then
            self:queue_follow_up(action)
        end
        self.current_action = nil
        self.action_executing = false
        self:check_battle_end()
    end,

    --- Seconds that the battle waits for the action of an enemy once all of them are defeated or gone.
    ENEMIES_OUT_DELAY = 1.5,

    --- Additional effect of the attacks with which an enemy flees.
    FLEE_ADDITIONAL = 27,

    --- Effect of the attacks with which an enemy blows itself up.
    SELF_DESTRUCT_EFFECT = 28,

    --- Type of death of the ones that blow themselves up.
    SELF_DESTRUCT_DEATH = 1,

    --- Removes an enemy from the battle if it has just fled or blown itself up. The first gives no rewards.
    --
    -- TODO: In ff7.exe the blowing up is done by the effect of the attack, here it is known by its number.
    --
    -- @param index Index of the enemy.
    -- @param attack The attack it has used.
    leave_battle = function(self, index, attack)
        local enemy = self.enemies[index]
        if enemy == nil or enemy.dead or attack == nil then return end
        local flees = attack.additional ~= nil and attack.additional.effect == self.FLEE_ADDITIONAL
        local effect = attack.animation ~= nil and tonumber(attack.animation.effect) or nil
        if not flees and effect ~= self.SELF_DESTRUCT_EFFECT then return end
        enemy.stats.hp = 0
        enemy.dead = true
        enemy.status = {}
        enemy.held = nil
        enemy.death_pending = false
        if flees then
            -- No rewards for the ones that get away.
            enemy.gone = true
            battle_manager:set_enemy_visible(index - 1, false)
        -- One that blows itself up dies like the machines (opcode 0xC3 of its animation script, 0x421414).
        elseif not DeathEffect:start(index, self.SELF_DESTRUCT_DEATH, nil) then
            battle_manager:set_enemy_visible(index - 1, false)
        end
        print(enemy.name .. (flees and " escapes" or " is destroyed"))
    end,

    --- Shows the death of an enemy, with the effect of its model.
    --
    -- The ones without effect (and the models installed before they had it) disappear after a moment.
    --
    -- @param index Index of the enemy.
    -- @param on_done Called when the enemy is gone, or nil.
    start_enemy_death = function(self, index, on_done)
        local model = EffectPlayer:get_model(Battle.TargetGroup.ENEMIES, index)
        if model ~= nil and DeathEffect:start(index, model.death, on_done) then return end
        table.insert(self.pending_hides, {
            side = Battle.TargetGroup.ENEMIES, index = index, on_done = on_done,
            time = timer:get_game_time_total() + BattleAnimations.ENEMY_DEATH_TIME,
        })
    end,

    --- Starts the deaths of the enemies that didn't die from a hit (poison, scripts...).
    update_deaths = function(self)
        for i = 1, #self.enemies do
            if self.enemies[i].death_pending then
                self.enemies[i].death_pending = false
                if self.enemies[i].dead then self:start_enemy_death(i) end
            end
            -- The final attack never came (the queue was cleared): the enemy dies now.
            local enemy = self.enemies[i]
            if enemy.final_wait and not self:has_queued_action(Battle.TargetGroup.ENEMIES, i)
              and not (self.action_executing and self.current_action ~= nil and self.current_action.side == Battle.TargetGroup.ENEMIES
                and self.current_action.action.actor == i) then
                enemy.final_wait = nil
                if enemy.dead then self:start_enemy_death(i) end
            end
        end
    end,

    --- Hides the enemies whose death time is over.
    update_hides = function(self, now)
        for i = #self.pending_hides, 1, -1 do
            local hide = self.pending_hides[i]
            if now >= hide.time then
                battle_manager:set_enemy_visible(hide.index - 1, false)
                table.remove(self.pending_hides, i)
                if hide.on_done ~= nil then hide.on_done() end
            end
        end
    end,

    --- Shows a list of actions.
    --
    -- Can be used for the windows of magic, summons, items...
    -- @param list The list to open, as in {@see Battle.Menu}
    show_list = function(self, list)
        local cursor = ui_manager:get_widget("BattleUi.Container.Bottom.List.Cursor")
        local kind = nil
        if list == Battle.Menu.MAGIC then kind = "magic"
        elseif list == Battle.Menu.SUMMON then kind = "summon"
        elseif list == Battle.Menu.E_SKILL then kind = "eskill"
        elseif list == Battle.Menu.ITEM then kind = "item"
        elseif list == Battle.Menu.LIMIT then kind = "limit"
        elseif list == Battle.Menu.THROW then kind = "throw"
        -- The double commands use the lists of magic, summons and items (twice).
        elseif list == Battle.Menu.W_MAGIC then kind = "magic"
        elseif list == Battle.Menu.W_SUMMON then kind = "summon"
        elseif list == Battle.Menu.W_ITEM then kind = "item"
        end
        if kind ~= nil then
            audio_manager:play_sound("Cursor")
            self.cursor_list = 1
            self.first_list = 1
            self.cursor_col = 1
            self.current_list = kind
            -- The window of the limits is pink.
            self:set_window_pink("BattleUi.Container.Bottom.List", kind == "limit")
            self.list_entries = self:build_list_entries(kind)
            -- The limit of Tifa goes straight to the target.
            local first = self.list_entries[1]
            if kind == "limit" and first ~= nil and first.entries[1].limit.chain == true then
                -- It affects all the enemies, and the target of each technique is chosen when it is done.
                local entry = first.entries[1]
                self.selected_attack, self.selected_limit, self.selected_item = entry.attack_id, entry.limit, nil
                self.selected_summon, self.selected_links, self.selected_throw = nil, nil, nil
                self.target_group = Battle.TargetGroup.ENEMIES
                self.target_type = Battle.TargetType.GROUP
                self.target_index = nil
                self:queue_character_action()
                return
            end
            -- The magic list is wider, with a row for each materia.
            local window = ui_manager:get_widget("BattleUi.Container.Bottom.List")
            if kind == "magic" then
                window:set_x(20, 0)
                window:set_width(0, self.MAGIC_LIST_WIDTH)
            else
                window:set_x(32, 0)
                window:set_width(0, self.LIST_WIDTH)
            end
            -- Start where the list was left, if the cursor memory is on.
            if UiContainer.cursor_memory() then
                local remembered = (self.memory_list[self.current_character_window] or {})[kind]
                if remembered ~= nil and remembered.first + remembered.cursor - 1 <= #self.list_entries then
                    self.first_list = remembered.first
                    self.cursor_list = remembered.cursor
                    self.cursor_col = remembered.col or 1
                end
                local row = self.list_entries[self.first_list + self.cursor_list - 1]
                if row ~= nil and self.cursor_col > #row.entries then self.cursor_col = #row.entries end
            end
            self:populate_list()
            self.window_state = "list"
            ui_manager:get_widget("BattleUi.Container.Bottom.List"):set_visible(true)
            self:update_list_cursor()
            cursor:set_visible(true)
        elseif (list == Battle.Menu.COIN) then
            print("Show coin list: Not implemented")
        end
    end,

    --- Remembers the position of the cursor in the current list, for the cursor memory.
    remember_list = function(self)
        local slot = self.current_character_window
        if self.current_list == "none" or slot == nil then return end
        self.memory_list[slot] = self.memory_list[slot] or {}
        self.memory_list[slot][self.current_list] = { first = self.first_list, cursor = self.cursor_list, col = self.cursor_col }
    end,

    --- Closes the currently opened list
    close_list = function(self)
        self:remember_list()
        self.current_list = "none"
        self.window_state = "command"
        ui_manager:get_widget("BattleUi.Container.Bottom.List"):set_visible(false)
        -- Cancelling the second choice of a double command goes back to the first one.
        if self.w_first ~= nil then
            local menu = self.W_COMMANDS[self.selected_command]
            self.w_first = nil
            self:show_message("")
            if menu ~= nil then self:show_list(menu) end
        end
    end,

    --- Shows the target selection window.
    --
    -- The elements displayed in the window and the navegability will depend on what is set in
    -- {@see target_options}.
    select_target = function(self)
        local entry = nil
        if self.window_state == "list" then entry = self:get_list_entry() end
        if entry == nil then do return end end
        self:remember_list()
        -- Spells, summons and items that can't be used (not enough MP, no summons left...).
        if not entry.enabled then
            audio_manager:play_sound("Error")
            do return end
        end
        local action = nil
        if entry.item_id ~= nil then action = Game.Items[entry.item_id]
        elseif entry.throw_item ~= nil then action = Game.Attacks[self.THROW_ATTACK]
        else action = Game.Attacks[entry.attack_id]
        end
        self.selected_throw = entry.throw_item
        self.selected_attack = entry.attack_id
        self.selected_item = entry.item_id
        self.selected_summon = entry.summon
        self.selected_limit = entry.limit
        self.selected_links = entry.links
        -- The special limits always affect a whole side, so there is nothing to choose.
        local special = entry.limit ~= nil and self:get_special_limit(entry.attack_id) or nil
        if special ~= nil then
            self.target_group = special.target == "enemies" and Battle.TargetGroup.ENEMIES or Battle.TargetGroup.PARTY
            if special.self_only then
                self.target_type = Battle.TargetType.SINGLE
                self.target_index = self.current_character_window
            else
                self.target_type = Battle.TargetType.GROUP
                self.target_index = nil
            end
            self:queue_character_action()
            return
        end
        -- Some attacks (the limits that are not done) have no target data: one enemy.
        local target_data = action.target or {
            selectable = 1, default_enemy = 1, default_multiple = 0, toggle_multiple = 0, fixed_row = 0, short_range = 0,
            all_rows = 0, random = 0,
        }
        if entry.throw_item ~= nil then
            target_data = {
                selectable = 1, default_enemy = 1, default_multiple = 0, toggle_multiple = 0, fixed_row = 0, short_range = 0,
                all_rows = 0, random = 0,
            }
        end
        self.target_options = target_data
        -- In the kernel data, spells that All materia can turn into multiple target ones have both
        -- "default multiple" and "toggle multiple" set, and the game clears both if the spell has no All
        -- linked (items and the other attacks don't have them). With All (and uses left) the spell starts
        -- with one target and can toggle to all of them, a number of times per battle.
        if entry.item_id == nil and target_data.toggle_multiple == 1 then
            local member = self.party[self.current_character_window]
            local all = entry.links ~= nil and (entry.links.all or 0) > 0
              and (member.all_used[entry.links.all_group or entry.attack_id] or 0) < entry.links.all
            local options = {}
            for key, value in pairs(target_data) do options[key] = value end
            options.default_multiple = 0
            options.toggle_multiple = all and 1 or 0
            self.target_options = options
        end
        -- Mega All lets any action that aims at one target hit all of them, a number of times per battle.
        if self:mega_all_left(self.party[self.current_character_window]) > 0 and self.target_options.default_multiple ~= 1
          and self.target_options.toggle_multiple ~= 1 then
            local options = {}
            for key, value in pairs(self.target_options) do options[key] = value end
            options.toggle_multiple = 1
            self.target_options = options
        end
        if self.target_options.default_multiple == 1 then self.target_type = Battle.TargetType.GROUP
        else self.target_type = Battle.TargetType.SINGLE
        end
        self.cursor_target_h = 1
        self.cursor_target_v = 1
        self.first_target = 1
        if self.target_options.default_enemy == 1 then self.cursor_target_h = 1
        else self.cursor_target_h = 2
        end
        -- TODO: if self.target_options.selectable == 0, skip this and directly queue the action.
        -- TODO: Populate options, hide and show right column and separator, and resize window
        -- according to self.target_options
        self:refresh_target_enemies()
        self:populate_target_list()
        ui_manager:get_widget("BattleUi.Container.Bottom.Target"):set_visible(true)
        self.window_state = "target"
    end,

    --- Closes the target window and activates the previous cursor.
    close_target = function(self)
        if self.tifa_direct then
            -- The list of the limit of Tifa was never shown.
            self.tifa_direct = nil
            self.current_list = "none"
            self.window_state = "command"
            ui_manager:get_widget("BattleUi.Container.Bottom.List"):set_visible(false)
        elseif self.current_list == "none" then self.window_state = "command"
        else self.window_state = "list"
        end
        ui_manager:get_widget("BattleUi.Container.Bottom.Target"):set_visible(false)
    end,

    --- Populates the target selection window.
    --
    -- The elements displayed in the window and the navegability will depend on what is set in
    -- {@see target_options}.
    populate_target_list = function(self)
        self:populate_target_list_base()
        self:update_all_cursors()
    end,

    --- Shows one hand cursor for each target when all the targets of a side are selected.
    --
    -- The target window has four of them for each side, but there can be fewer targets.
    update_all_cursors = function(self)
        if self.target_options == nil then do return end end
        local left = #self.party
        -- The left column has the enemies, unless the attack is only for the party.
        if not (self.target_options.fixed_row == 1 and self.target_options.default_enemy == 0) then
            left = math.max(0, #self.target_enemies - self.first_target + 1)
        end
        local right = #self.party
        for i = 1, 4 do
            ui_manager:get_widget("BattleUi.Container.Bottom.Target.CursorAllLeft.CursorAllLeft" .. tostring(i)):set_visible(i <= left)
            ui_manager:get_widget("BattleUi.Container.Bottom.Target.CursorAllRight.CursorAllRight" .. tostring(i)):set_visible(i <= right)
        end
    end,

    --- The marker over the character that is choosing an action: a yellow pyramid upside down that turns, made of
    -- triangles every frame (the original draws it with polygons, not with a model). Sizes are in scene units: the tip
    -- is MARKER_HEIGHT over the feet, the base is MARKER_DEPTH over the tip and MARKER_SIZE is half its side.
    MARKER_HEIGHT = 3.5,
    MARKER_DEPTH = 0.63,
    MARKER_SIZE = 0.35,

    --- Radians a second that the marker turns, and how much and how fast it floats.
    MARKER_SPEED = 3.5,
    MARKER_FLOAT = 0.06,

    --- Opacity of the marker, from 0 to 1.
    MARKER_ALPHA = 0.5,

    --- States of the window in which a character is choosing.
    MARKER_STATES = {command = true, list = true, target = true, coin = true},

    --- Draws the marker over the character that is choosing, or hides it.
    update_active_marker = function(self, now)
        local entity = nil
        if self.active == true and self.ending ~= true and self.MARKER_STATES[self.window_state] == true
          and self.current_character_window ~= nil then
            entity = self:get_entity(Battle.TargetGroup.PARTY, self.current_character_window)
        end
        if entity == nil and self.marker == nil then return end
        if self.marker == nil then
            -- No texture: the colours of the vertices make it.
            self.marker = EffectSpriteBatch.new("", 1, 1, 2)
            if self.marker == nil then return end
        end
        local marker = self.marker
        if entity ~= nil then
            local x, y, z = entity:get_position()
            local tip = z + self.MARKER_HEIGHT + math.sin(now * 4) * self.MARKER_FLOAT
            local top = tip + self.MARKER_DEPTH
            local angle = now * self.MARKER_SPEED
            local corners = {}
            for i = 0, 3 do
                local a = angle + i * math.pi / 2
                corners[i + 1] = {x + math.cos(a) * self.MARKER_SIZE, y + math.sin(a) * self.MARKER_SIZE}
            end
            for i = 1, 4 do
                -- The faces that look to one side are lighter, so the turn can be seen.
                local shade = 0.5 + 0.5 * (0.5 + 0.5 * math.cos(angle + (i - 0.5) * math.pi / 2))
                local c1, c2 = corners[i], corners[i % 4 + 1]
                marker:add_vertex(x, y, tip, 0, 0, shade, shade * 0.85, 0, self.MARKER_ALPHA)
                marker:add_vertex(c1[1], c1[2], top, 0, 0, shade, shade * 0.85, 0, self.MARKER_ALPHA)
                marker:add_vertex(c2[1], c2[2], top, 0, 0, shade, shade * 0.85, 0, self.MARKER_ALPHA)
            end
            -- The base, looking up.
            local light = 1
            for _, i in ipairs({1, 2}) do
                local c1, c2, c3 = corners[1], corners[i + 1], corners[i + 2]
                marker:add_vertex(c1[1], c1[2], top, 0, 0, light, light * 0.85, 0, self.MARKER_ALPHA)
                marker:add_vertex(c2[1], c2[2], top, 0, 0, light, light * 0.85, 0, self.MARKER_ALPHA)
                marker:add_vertex(c3[1], c3[2], top, 0, 0, light, light * 0.85, 0, self.MARKER_ALPHA)
            end
        end
        marker:flush()
    end,

    --- Height over the ground, in scene units, where the cursors of the targets point at, and how far to the left of the
    -- combatant they are (the same as the pointer of Roulette).
    TARGET_CURSOR_HEIGHT = 1.0,
    TARGET_CURSOR_LEFT = 44,

    --- Number of cursors of the BattleFx screen (Target1, Target2...).
    TARGET_CURSORS = 8,

    --- Gets the combatants that the target window has selected: a list of {side, index}.
    get_selected_targets = function(self)
        local options = self.target_options
        local list = {}
        if options == nil then return list end
        local function add_enemies()
            for _, index in ipairs(self.target_enemies or {}) do table.insert(list, {Battle.TargetGroup.ENEMIES, index}) end
        end
        local function add_party()
            for index = 1, #self.party do table.insert(list, {Battle.TargetGroup.PARTY, index}) end
        end
        local fixed = options.fixed_row == 1
        if not fixed and (options.all_rows == 1 or options.random == 1) then
            add_enemies()
            add_party()
            return list
        end
        local on_enemies = self.cursor_target_h == 1
        if fixed then on_enemies = options.default_enemy == 1 end
        if self.target_type == Battle.TargetType.GROUP then
            if on_enemies then add_enemies() else add_party() end
        elseif on_enemies then
            local index = (self.target_enemies or {})[self.cursor_target_v + self.first_target - 1]
            if index ~= nil then table.insert(list, {Battle.TargetGroup.ENEMIES, index}) end
        elseif self.party[self.cursor_target_v] ~= nil then
            table.insert(list, {Battle.TargetGroup.PARTY, self.cursor_target_v})
        end
        return list
    end,

    --- Draws a cursor over each combatant that the target window has selected, and hides them if it isn't open.
    update_target_cursors = function(self)
        local selected = {}
        if self.window_state == "target" and self.ending ~= true and not self.menus_hidden then
            selected = self:get_selected_targets()
        end
        for i = 1, self.TARGET_CURSORS do
            local widget = ui_manager:get_widget("BattleFx.Target" .. tostring(i))
            local target = selected[i]
            local entity = target ~= nil and self:get_entity(target[1], target[2]) or nil
            if entity ~= nil then
                local x, y, z = entity:get_position()
                local ux, uy = camera_manager:project_to_ui(x, y, z + self.TARGET_CURSOR_HEIGHT)
                widget:set_x(0, ux - self.TARGET_CURSOR_LEFT)
                widget:set_y(0, uy - 12)
                widget:set_visible(true)
            elseif widget:is_visible() then
                widget:set_visible(false)
            end
        end
    end,

    --- Populates the target selection window (see {@see populate_target_list}).
    populate_target_list_base = function(self)
        print("POPULATE TARGET LIST: H: " .. tostring(self.cursor_target_h) .. " V: " .. tostring(self.cursor_target_v) .. " MODE: " .. tostring(self.target_type))
        local options = self.target_options
        if options == nil then do return end end
        -- Some can only aim at one side: the other one is left empty.
        local fixed = options.fixed_row == 1
        local enemies = not fixed or options.default_enemy == 1
        local allies = not fixed or options.default_enemy ~= 1
        local base = "BattleUi.Container.Bottom.Target."
        for i = 1, 4 do
            local enemy = enemies and self.target_enemies[i + self.first_target - 1] or nil
            local left = ui_manager:get_widget(base .. "L" .. tostring(i))
            if enemy ~= nil then left:set_text(self.enemies[enemy].name) end
            left:set_visible(enemy ~= nil)
            local member = allies and self.party[i] or nil
            local right = ui_manager:get_widget(base .. "R" .. tostring(i))
            if member ~= nil then right:set_text(Characters[member.character].name) end
            right:set_visible(member ~= nil)
        end
        local all_left, all_right, single = false, false, false
        if not fixed and (options.all_rows == 1 or options.random == 1) then
            all_left, all_right = true, true
        elseif self.target_type == Battle.TargetType.GROUP then
            all_left = self.cursor_target_h == 1
            all_right = not all_left
        else
            single = true
        end
        local cursor = ui_manager:get_widget(base .. "Cursor")
        if single then
            cursor:set_default_animation("Position" .. tostring(self.cursor_target_h) .. "_" .. tostring(self.cursor_target_v))
        end
        cursor:set_visible(single)
        ui_manager:get_widget(base .. "CursorAllLeft"):set_visible(all_left)
        ui_manager:get_widget(base .. "CursorAllRight"):set_visible(all_right)
    end,

    --- Populates the magic selction window.
    --
    -- It uses the magics the current character can use.
    populate_magic_list = function(self)
        self:populate_list()
    end,

    --- Builds the entries of the list window: spells, summons or items.
    --
    -- Each entry has a name, if it can be used (enabled), and what it refers to: attack_id for
    -- spells and summons (and summon, with its data), item_id and quantity for items.
    -- @param kind "magic", "summon" or "item".
    build_list_entries = function(self, kind)
        local entries = {}
        local member = self.party[self.current_character_window]
        local stats = Characters[member.character].stats
        if kind == "magic" then
            local frog = self:has_status(Battle.TargetGroup.PARTY, self.current_character_window, BattleStatus.FROG)
            for _, spell in ipairs(member.magic) do
                local data = Game.Attacks[spell.id]
                table.insert(entries, {
                    name = data.name, attack_id = spell.id, links = spell, group = spell.group,
                    enabled = self:get_spell_cost(data.mp, spell) <= stats.mp.current - self:get_w_reserved_mp()
                      and (not frog or spell.id == self.FROG_SPELL),
                })
            end
        elseif kind == "eskill" then
            -- The enemy skills learned with the equipped materia.
            local learned = Characters.get_abilities(member.character).e_skill
            for _, id in ipairs(learned) do
                local data = Game.Attacks[id]
                if data ~= nil then
                    table.insert(entries, {name = data.name, attack_id = id, enabled = data.mp <= stats.mp.current})
                end
            end
        elseif kind == "summon" then
            for _, summon in ipairs(member.summon) do
                local data = Game.Attacks[summon.id]
                -- Summons can be used a number of times per battle. 255 times is no limit.
                local used = member.summon_used[summon.id] or 0
                local left = (summon.times or 1) - used
                table.insert(entries, {
                    name = data.name, attack_id = summon.id, summon = summon, links = summon,
                    enabled = self:get_spell_cost(data.mp, summon) <= stats.mp.current - self:get_w_reserved_mp()
                      and (left - ((self.w_first ~= nil and self.w_first.attack_id == summon.id) and 1 or 0) > 0 or (summon.times or 0) >= 255),
                })
            end
        elseif kind == "limit" then
            -- The limits learned in the limit level of the character.
            local char = Characters[member.character]
            local level = char.limit.current
            local definition = Game.Characters[member.character]
            local techniques = definition ~= nil and definition.limits[level] ~= nil and definition.limits[level].techniques or {}
            for k, technique in ipairs(techniques) do
                local attack = Game.Attacks[technique.command]
                if attack ~= nil and char.limit.learned[level] ~= nil and char.limit.learned[level][k] == true then
                    -- Some names have bytes that are not letters at the start.
                    local name = string.gsub(attack.name, "^[^%w]+", "")
                    table.insert(entries, {name = name, attack_id = technique.command, enabled = true, limit = {level = level, index = k}})
                end
            end
            -- Tifa has no list: the reels choose the techniques she does.
            if #entries > 0 and self.LIMIT_ATTACK_DATA[entries[1].attack_id] ~= nil then
                local chain = self:get_tifa_techniques(member)
                entries = {{
                    name = Game.Commands[20].name, attack_id = chain[1].command, enabled = true,
                    limit = {level = chain[1].level, index = chain[1].index, chain = true},
                }}
            end
        elseif kind == "throw" then
            -- Everything that can be thrown: items, weapons, armor and accessories.
            for slot = 0, MAX_INVENTORY_SLOTS do
                local entry = Inventory[slot]
                if entry ~= nil and entry.quantity > 0 then
                    local item = Game.Items[entry.item]
                    if item ~= nil and item.throw == 1 then
                        table.insert(entries, {name = item.name .. " " .. tostring(entry.quantity), throw_item = entry.item, enabled = true})
                    end
                end
            end
        elseif kind == "item" then
            for slot = 0, MAX_INVENTORY_SLOTS do
                local entry = Inventory[slot]
                if entry ~= nil and entry.quantity > 0 then
                    local item = Game.Items[entry.item]
                    -- Only the items that can be used in battle (weapons and armor can't).
                    if item ~= nil and item.battle == 1 then
                        -- The item of the first choice of a double command can't be used again if there is no more.
                        local left = entry.quantity - ((self.w_first ~= nil and self.w_first.item_id == entry.item) and 1 or 0)
                        table.insert(entries, {name = item.name .. " " .. tostring(entry.quantity), item_id = entry.item, enabled = left > 0})
                    end
                end
            end
        end
        return self:build_list_rows(kind, entries)
    end,

    --- Widths of the list window: the magic list has several spells in each row.
    LIST_WIDTH = 120,
    MAGIC_LIST_WIDTH = 302,

    --- Longest name shown in the magic list (the columns fit 10 characters).
    MAGIC_NAME_LENGTH = 10,

    --- Colour of the modifiers of the magic list.
    LIST_TAG_COLOUR = {0.8, 0.5, 1},

    --- Gets the description of what the cursor is on, for the help bar.
    --
    -- @return The text, empty if there is nothing to describe, or nil to leave what is shown (the
    -- targets of the command or spell chosen are being picked).
    get_help_text = function(self)
        local state, data = self.window_state, nil
        if state == "target" then return nil end
        if state == "command" then
            local list = self:get_command_list(self.current_character_window)
            data = list ~= nil and Game.Commands[list[self.cursor_command]] or nil
        elseif state == "change" then data = Game.Commands[18]
        elseif state == "defend" then data = Game.Commands[19]
        elseif state == "coin" then data = Game.Commands[self.COIN_COMMAND]
        elseif state == "list" then
            local entry = self:get_list_entry()
            if entry ~= nil then
                local item = entry.item_id or entry.throw_item
                if item ~= nil then data = Game.Items[item]
                else data = Game.Attacks[entry.attack_id or -1]
                end
            end
        end
        local text = data ~= nil and data.description or ""
        -- Some descriptions of the kernel have bytes that are not letters at the start or the end.
        return (text:gsub("^%z+'?", ""):gsub("%z", ""))
    end,

    --- Writes in the help bar what the cursor is on.
    update_help = function(self)
        if self.help_visible == false then do return end end
        local text = self:get_help_text()
        if text == nil or text == self.help_text then do return end end
        self.help_text = text
        -- The text of the widgets is XML.
        local escaped = text:gsub("&", "&amp;"):gsub("<", "&lt;"):gsub(">", "&gt;")
        ui_manager:get_widget("BattleUi.Container.Help.Text"):set_text(escaped)
    end,

    --- Gets the entry under the cursor of the list window.
    get_list_entry = function(self)
        local row = self.list_entries[self.cursor_list + self.first_list - 1]
        if row == nil then return nil end
        return row.entries[math.min(self.cursor_col, #row.entries)]
    end,

    --- Moves the cursor of the list window to its row and column.
    update_list_cursor = function(self)
        local row = self.list_entries[self.cursor_list + self.first_list - 1]
        if row ~= nil and self.cursor_col > #row.entries then self.cursor_col = #row.entries end
        local name = "Position" .. tostring(self.cursor_list)
        if self.current_list == "magic" then name = name .. "_" .. tostring(self.cursor_col) end
        ui_manager:get_widget("BattleUi.Container.Bottom.List.Cursor"):set_default_animation(name)
    end,

    --- Gets the modifiers of the materia linked to a spell, as the three letter strings of the list.
    get_spell_tags = function(self, links)
        local tags = {}
        if links == nil then return tags end
        if (links.all or 0) > 0 then table.insert(tags, "ALL") end
        if (links.mp_turbo or 0) > 0 then table.insert(tags, "MPT") end
        if (links.hp_absorb or 0) > 0 then table.insert(tags, "HPA") end
        if (links.mp_absorb or 0) > 0 then table.insert(tags, "MPA") end
        if (links.quadra or 0) > 0 then table.insert(tags, " x4") end
        return tags
    end,

    --- Groups the entries of a list in rows. The spells of the same kind of materia go in the same
    -- row, four at most, with the first modifier of the first one.
    -- The rows of the other lists have one entry.
    --
    -- @return Rows: {entries = {...}, tag = text of the modifiers}.
    build_list_rows = function(self, kind, entries)
        local rows = {}
        for _, entry in ipairs(entries) do
            local row = rows[#rows]
            if kind == "magic" and row ~= nil and row.group == entry.group and #row.entries < 4 then
                table.insert(row.entries, entry)
            else
                row = {entries = {entry}, group = entry.group}
                -- The first column only fits one modifier.
                row.tag = self:get_spell_tags(entry.links)[1] or ""
                table.insert(rows, row)
            end
        end
        return rows
    end,

    --- Populates the list window.
    --
    -- Uses the rows in {@see list_entries}, starting at {@see first_list}.
    populate_list = function(self)
        local magic = self.current_list == "magic"
        local columns = {"A", "B", "C", "D"}
        for pos = 1, 4 do
            local single = ui_manager:get_widget("BattleUi.Container.Bottom.List.List" .. tostring(pos))
            local tag = ui_manager:get_widget("BattleUi.Container.Bottom.List.ListTag" .. tostring(pos))
            local row = self.list_entries[pos + self.first_list - 1]
            -- The magic list uses the tag and spell widgets, the other ones the single widget.
            single:set_visible(false)
            tag:set_visible(false)
            for _, letter in ipairs(columns) do
                ui_manager:get_widget("BattleUi.Container.Bottom.List.List" .. letter .. tostring(pos)):set_visible(false)
            end
            if row ~= nil then
                -- Entries that can't be used are greyed out. The colour has to be set before the
                -- text, as it's applied to it when it's set.
                if magic then
                    if row.tag ~= "" then
                        tag:set_colour(self.LIST_TAG_COLOUR[1], self.LIST_TAG_COLOUR[2], self.LIST_TAG_COLOUR[3])
                        tag:set_text(row.tag)
                        tag:set_visible(true)
                    end
                    for index, entry in ipairs(row.entries) do
                        local widget = ui_manager:get_widget("BattleUi.Container.Bottom.List.List" .. columns[index] .. tostring(pos))
                        if entry.enabled then widget:set_colour(1, 1, 1) else widget:set_colour(0.5, 0.5, 0.5) end
                        widget:set_text(string.sub(entry.name, 1, self.MAGIC_NAME_LENGTH))
                        widget:set_visible(true)
                    end
                else
                    local entry = row.entries[1]
                    if entry.enabled then single:set_colour(1, 1, 1) else single:set_colour(0.5, 0.5, 0.5) end
                    single:set_text(entry.name)
                    single:set_visible(true)
                end
            end
        end
    end,

    --- Populates the summon selction window.
    --
    -- It uses the summons the current character can use.
    populate_summon_list = function(self)
        self:populate_list()
    end,

    --- Load enemies
    load_enemies = function(self)
        local total = battle_manager:get_enemy_count()
        local instances = {}
        for e = 0, total - 1 do
            local enemy_src = battle_manager:get_enemy(e)
            enemy = {}
            enemy.dead = false
            enemy.status = {}
            enemy.atb = math.random(0, 255)
            enemy.id = enemy_src:get_id()
            enemy.level = enemy_src:get_level()
            enemy.name = enemy_src:get_name()
            enemy.exp = enemy_src:get_exp()
            enemy.ap = enemy_src:get_ap()
            enemy.money = enemy_src:get_money()
            enemy.stats = {}
            enemy.stats.str = enemy_src:get_str();
            enemy.stats.def = enemy_src:get_def();
            enemy.stats.mag = enemy_src:get_mag();
            enemy.stats.spr = enemy_src:get_spr();
            enemy.stats.dex = enemy_src:get_dex();
            enemy.stats.lck = enemy_src:get_lck();
            enemy.stats.eva = enemy_src:get_eva();
            enemy.stats.meva = enemy_src:get_meva();
            enemy.stats.hp = enemy_src:get_hp();
            enemy.stats.hp_max = enemy_src:get_hp_max();
            enemy.stats.mp = enemy_src:get_mp();
            enemy.stats.mp_max = enemy_src:get_mp_max();
            -- Debug: Battle.debug_enemy_hp (set by the test menu) gives all the enemies that HP.
            if Battle.debug_enemy_hp ~= nil then
                enemy.stats.hp = Battle.debug_enemy_hp
                enemy.stats.hp_max = Battle.debug_enemy_hp
            end
            -- The row and the cover flags of the formation, for what the short range attacks can reach.
            enemy.row = enemy_src:get_row()
            enemy.cover = enemy_src:get_cover()
            enemy.instance = instances[enemy.id] or 0
            instances[enemy.id] = enemy.instance + 1
            self:set_enemy_targetable(enemy, enemy_src:is_targeteable())
            enemy.active = enemy_src:is_active()
            -- Only the ones that aren't in the battle yet start hidden: some that can be targeted are
            -- marked as not visible too (Motor Ball, Safer Sephiroth), and they are seen.
            enemy.shown = enemy_src:is_visible() or enemy.targetable
            -- TODO: Get more data
            table.insert(self.enemies, enemy)
            if not enemy.shown then battle_manager:set_enemy_visible(e, false) end
        end
    end,

    --- Bone of the skeleton that holds the weapon, by the two letter prefix of the battle model.
    --
    -- Derived from the skeleton of each model: the arm chains hang from the spine, the chains from the
    -- root are the legs. The hand of the second arm chain was chosen (the right one is a guess for all
    -- but Barret, whose gun arm is the right one). If a weapon is in the wrong hand, use the hand of the
    -- first arm chain instead: rt 7, ru 15, rv 12, rx 10, ry 19, rz 8, sb-se 7, sf-sh 41.
    WEAPON_BONES = {
        rt = 12, si = 12, ru = 22, rv = 17, rx = 18, ry = 24, rz = 16,
        sb = 11, sc = 11, sd = 11, se = 11, sf = 46, sg = 46, sh = 46,
    },

    --- Extra rotation {x, y, z} in degrees of the weapon of each battle model, around the axes of the
    -- weapon model itself, by the two letter prefix. Tune it here (no reinstall needed) until the weapons
    -- look right; models not listed use no rotation.
    WEAPON_ROTATIONS = {
        -- The Y axis is the one along the weapon (the blade, the barrel, the staff). The weapons are held
        -- rolled 45 degrees to the negative side around it. The 90 degrees of X of Cloud tilt the weapon, after the roll.
        rt = {90, -45, 0}, si = {0, -45, 0},
        ru = {0, -45, 0}, rv = {0, -45, 0}, rx = {0, -45, 0}, ry = {0, -45, 0}, rz = {0, -45, 0},
        sb = {0, -45, 0}, sc = {0, -45, 0}, sd = {0, -45, 0}, se = {0, -45, 0},
        sf = {0, -45, 0}, sg = {0, -45, 0}, sh = {0, -45, 0},
    },

    --- Battle model of the owner of each character of the kernel, to find the model of a thrown weapon.
    THROW_MODELS = {
        [0] = "rt_cloud", [1] = "sb_barret", [2] = "ru_tifa", [3] = "rv_aeris", [5] = "rx_yuffie",
        [6] = "ry_cait_sith", [7] = "sf_vincent", [8] = "rz_cid",
    },

    --- Gets the mesh of a thrown thing: the model of the weapon, of the character that can use it.
    --
    -- @return Name of the mesh without extension, nil if it isn't a weapon with a model.
    get_throw_mesh = function(self, item_id)
        local item = Game.Items[item_id]
        if item == nil or item.type ~= Inventory.ITEM_TYPE.WEAPON or item.model == nil then return nil end
        for _, user in ipairs(item.users or {}) do
            local model = self.THROW_MODELS[user]
            if model ~= nil then return string.format("characters/%s_weapon_%02d", model, item.model) end
        end
        return nil
    end,

    --- Puts the weapon a party member has equipped in the hand of its battle model.
    --
    -- Weapon models are installed as <model>_weapon_NN.mesh, where NN is the model number of the weapon
    -- (see the `model` field of the weapons). Red XIII has none.
    --
    -- @param index Index in the party (1 based).
    attach_weapon = function(self, index)
        local entity = self:get_entity(Battle.TargetGroup.PARTY, index)
        local model = self:get_model_name(Battle.TargetGroup.PARTY, index)
        if entity == nil or model == nil or model == "" then return end
        local bone = self.WEAPON_BONES[string.sub(model, 1, 2)]
        if bone == nil then return end
        local character = Characters[self.party[index].character]
        local weapon = (character ~= nil and character.weapon ~= nil) and Game.Items[character.weapon.id] or nil
        if weapon == nil or weapon.model == nil then return end
        local rot = self.WEAPON_ROTATIONS[string.sub(model, 1, 2)] or {0, 0, 0}
        entity:attach_model(
            string.format("characters/%s_weapon_%02d.mesh", model, weapon.model), bone, rot[1], rot[2], rot[3]
        )
    end,

    --- Loads party character data
    --
    --- Gets the counterattacks of a character: Counter materia paired with a command materia, and
    -- Magic Counter materia paired with a magic materia.
    --
    -- Final Attack materia are in the list too, with final = true and the times they can be used per
    -- battle in uses, and Sneak Attack ones with sneak = true.
    --
    -- @return A list of {chance = 0 to 1, command = command ID} or {chance, spells = {attack IDs, from the
    -- lowest level to the highest}}, with summon = true if they are summons. Magic Counter, Final Attack and
    -- Sneak Attack also work with summon materia (Master Summon counts as its last summon, like the highest
    -- spell of the others).
    get_counters = function(self, char)
        local counters = {}
        for _, equip in ipairs({char.weapon, char.armor}) do
            local item = Game.Items[equip.id]
            if item ~= nil and item.slots ~= nil then
                for slot = 1, #item.slots do
                    local equipped = equip.materia[slot - 1]
                    local definition = equipped ~= nil and Game.Materia[equipped.id] or nil
                    local link = definition ~= nil and definition.link or nil
                    if link ~= nil and (link.id == Materia.LINK.COMMAND_COUNTER or link.id == Materia.LINK.MAGIC_COUNTER
                      or link.id == Materia.LINK.FINAL_ATTACK or link.id == Materia.LINK.SNEAK_ATTACK) then
                        local level = Characters.get_materia_level(definition, equipped.ap or 0)
                        local param = link.param[level] or link.param[1] or 0
                        local chance = param / 100
                        -- Final Attack: the level is the times it can be used per battle.
                        local final = link.id == Materia.LINK.FINAL_ATTACK
                        -- Sneak Attack: the level is the chance of using the paired materia at the start.
                        local sneak = link.id == Materia.LINK.SNEAK_ATTACK
                        for _, partner_slot in ipairs(Characters.get_linked_slots(item, slot)) do
                            local partner = equip.materia[partner_slot - 1]
                            local partner_def = partner ~= nil and Game.Materia[partner.id] or nil
                            if partner_def ~= nil then
                                local partner_level = Characters.get_materia_level(partner_def, partner.ap or 0)
                                if (link.id == Materia.LINK.COMMAND_COUNTER or final or sneak) and partner_def.type == 3 then
                                    -- The highest command of the materia.
                                    local command = nil
                                    for lv, id in ipairs(partner_def.command or {}) do
                                        if partner_level >= lv then command = id end
                                    end
                                    if command ~= nil then table.insert(counters, {chance = chance, command = command, final = final, sneak = sneak, uses = param}) end
                                elseif (link.id == Materia.LINK.MAGIC_COUNTER or final or sneak) and partner_def.type == 1 then
                                    local spells = Characters.get_materia_spells(partner_def, partner_level)
                                    if #spells > 0 then table.insert(counters, {chance = chance, spells = spells, final = final, sneak = sneak, uses = param}) end
                                elseif (link.id == Materia.LINK.MAGIC_COUNTER or final or sneak) and partner_def.type == Materia.TYPE.SUMMON then
                                    local spells = {}
                                    for _, summon in ipairs(Characters.get_materia_summons(partner_def, partner_level)) do
                                        table.insert(spells, summon.id)
                                    end
                                    if #spells > 0 then table.insert(counters, {chance = chance, spells = spells, summon = true, final = final, sneak = sneak, uses = param}) end
                                end
                            end
                        end
                    end
                end
            end
        end
        return counters
    end,

    --- Queues the counterattacks of a party member that was hurt by an enemy.
    --
    -- Counter materia attack back with the command they are paired with (the commands that change the
    -- attack, like Slash-All, aren't done and count as a normal attack), and Magic Counter materia cast
    -- the highest spell of the paired magic materia, or the summon of a summon materia (nothing if the MP
    -- doesn't allow it; the uses of the summon aren't spent). Counter Attack materia only counter physical
    -- attacks. They only
    -- counter the enemy that attacked, and are cancelled if it died. They go in front of the queue.
    party_counter = function(self, index, attacker_side, attacker_index, physical)
        local member = self.party[index]
        if member == nil or member.dead or self:is_frozen(Battle.TargetGroup.PARTY, index) or self:acts_by_itself(Battle.TargetGroup.PARTY, index) then
            do return end
        end
        -- Only the enemy that attacked is countered. If it's gone, there is no counterattack.
        local enemy = attacker_index
        if self.enemies[enemy] == nil or self.enemies[enemy].dead
          or not self:is_targetable(Battle.TargetGroup.ENEMIES, enemy) then do return end end
        for _, counter in ipairs(member.counters or {}) do
            if not counter.final and not counter.sneak and (not counter.physical or physical) and math.random() < counter.chance then
                local action = {
                    actor = index, actor_side = Battle.TargetGroup.PARTY, is_counter = true, no_retarget = true,
                    target_type = Battle.TargetType.SINGLE, target_group = Battle.TargetGroup.ENEMIES, target_index = enemy,
                }
                if counter.command ~= nil then
                    action.type = Battle.ActionType.COMMAND
                    -- The commands that change the attack are done, the other ones count as an attack.
                    action.command = (counter.command >= 24 and counter.command <= 27) and counter.command or 1
                    -- Slash-All counters hit all the enemies, the other ones only the attacker.
                    if counter.command == 24 or counter.command == 26 then
                        action.target_type = Battle.TargetType.GROUP
                        action.target_index = nil
                        action.no_retarget = nil
                    end
                else
                    -- Always the highest spell of the materia. Without the MP for it, there is no counterattack.
                    local mp = Characters[member.character].stats.mp.current
                    local spell = counter.spells[#counter.spells]
                    local cost = Game.Attacks[spell] ~= nil and Game.Attacks[spell].mp or nil
                    if cost ~= nil and cost > mp then
                        print("Magic Counter of " .. self:get_combatant_name(Battle.TargetGroup.PARTY, index) .. ": no MP for " .. Game.Attacks[spell].name)
                        self:show_message("No MP")
                        spell = nil
                    end
                    if spell ~= nil then
                        local data = Game.Attacks[spell]
                        action.type = Battle.ActionType.ATTACK
                        action.command = counter.summon and 3 or 2
                        action.attack_id = spell
                        if data.target.default_enemy == 0 then
                            -- Restoring spells go to the one that casts them.
                            action.target_group = Battle.TargetGroup.PARTY
                            action.target_index = index
                        elseif data.target.default_multiple == 1 and data.target.toggle_multiple ~= 1 then
                            action.target_type = Battle.TargetType.GROUP
                            action.target_index = nil
                        end
                    else
                        action = nil
                    end
                end
                if action ~= nil then
                    self:show_message("Counter")
                    local position = math.min((self.ai_counter_count or 0) + 1, #self.action_queue + 1)
                    table.insert(self.action_queue, position, action)
                    self.ai_counter_count = position
                end
            end
        end
    end,

    --- Queues the Sneak Attacks at the start of the battle: each Sneak Attack materia has a chance (its
    -- level) of making the character use the paired command (an Attack replacement), the highest spell
    -- of the paired magic materia or the summon of a summon materia before anyone else acts, on a random enemy. They don't use the turn of
    -- the character. Nothing happens if the MP doesn't allow the spell.
    -- TODO: It is unknown if the original also does it in back attacks.
    queue_sneak_attacks = function(self)
        local position = 0
        for index = 1, #self.party do
            local member = self.party[index]
            for _, counter in ipairs(member.counters or {}) do
                if counter.sneak and math.random() < counter.chance then
                    local target = self:random_living(Battle.TargetGroup.ENEMIES)
                    if target == nil then do return end end
                    local action = {
                        actor = index, actor_side = Battle.TargetGroup.PARTY, no_atb = true, sneak_attack = true,
                        target_type = Battle.TargetType.SINGLE, target_group = Battle.TargetGroup.ENEMIES, target_index = target,
                    }
                    if counter.command ~= nil then
                        action.type = Battle.ActionType.COMMAND
                        action.command = (counter.command >= 24 and counter.command <= 27) and counter.command or 1
                        if counter.command == 24 or counter.command == 26 then
                            action.target_type = Battle.TargetType.GROUP
                            action.target_index = nil
                        end
                    else
                        local mp = Characters[member.character].stats.mp.current
                        local spell = counter.spells[#counter.spells]
                        local data = Game.Attacks[spell]
                        if data == nil or data.mp > mp then
                            if data ~= nil then
                                print("Sneak Attack of " .. self:get_combatant_name(Battle.TargetGroup.PARTY, index) .. ": no MP for " .. data.name)
                            end
                            action = nil
                        else
                            action.type = Battle.ActionType.ATTACK
                            action.command = counter.summon and 3 or 2
                            action.attack_id = spell
                            if data.target.default_enemy == 0 then
                                -- Restoring spells go to a random ally.
                                action.target_group = Battle.TargetGroup.PARTY
                                action.target_index = self:random_living(Battle.TargetGroup.PARTY)
                            elseif data.target.default_multiple == 1 and data.target.toggle_multiple ~= 1 then
                                action.target_type = Battle.TargetType.GROUP
                                action.target_index = nil
                            end
                        end
                    end
                    if action ~= nil then
                        position = position + 1
                        table.insert(self.action_queue, math.min(position, #self.action_queue + 1), action)
                        self:show_message("Sneak Attack")
                    end
                end
            end
        end
    end,

    --- Queues the Final Attack of a party member that just died: it uses the paired command (a normal
    -- attack), the highest spell of the paired magic materia or the summon of a summon materia once, on a
    -- random enemy, a number of times per battle. It does nothing if the MP doesn't allow the spell.
    queue_final_attack = function(self, index)
        local member = self.party[index]
        if member == nil or self.ending == true then do return end end
        member.final_used = member.final_used or {}
        for key, counter in ipairs(member.counters or {}) do
            if counter.final and (member.final_used[key] or 0) < counter.uses then
                local target = self:random_living(Battle.TargetGroup.ENEMIES)
                if target == nil then do return end end
                local action = {
                    actor = index, actor_side = Battle.TargetGroup.PARTY, is_counter = true, allow_dead = true, final_attack = true,
                    target_type = Battle.TargetType.SINGLE, target_group = Battle.TargetGroup.ENEMIES, target_index = target,
                }
                if counter.command ~= nil then
                    action.type = Battle.ActionType.COMMAND
                    action.command = (counter.command >= 24 and counter.command <= 27) and counter.command or 1
                    if counter.command == 24 or counter.command == 26 then
                        action.target_type = Battle.TargetType.GROUP
                        action.target_index = nil
                    end
                else
                    local mp = Characters[member.character].stats.mp.current
                    local spell = counter.spells[#counter.spells]
                    local data = Game.Attacks[spell]
                    if data ~= nil and data.mp > mp then
                        print("Final Attack of " .. self:get_combatant_name(Battle.TargetGroup.PARTY, index) .. ": no MP for " .. data.name)
                        self:show_message("No MP")
                        action = nil
                    elseif data ~= nil then
                        action.type = Battle.ActionType.ATTACK
                        action.command = counter.summon and 3 or 2
                        action.attack_id = spell
                        if data.target.default_enemy == 0 then
                            -- Restoring spells go to a random ally that is alive.
                            local ally = self:random_living(Battle.TargetGroup.PARTY)
                            if ally == nil then action = nil
                            else
                                action.target_group = Battle.TargetGroup.PARTY
                                action.target_index = ally
                            end
                        elseif data.target.default_multiple == 1 and data.target.toggle_multiple ~= 1 then
                            action.target_type = Battle.TargetType.GROUP
                            action.target_index = nil
                        end
                    else
                        action = nil
                    end
                end
                if action ~= nil then
                    member.final_used[key] = (member.final_used[key] or 0) + 1
                    self:show_message("Final Attack")
                    local position = math.min((self.ai_counter_count or 0) + 1, #self.action_queue + 1)
                    table.insert(self.action_queue, position, action)
                    self.ai_counter_count = position
                end
            end
        end
    end,

    --- Maximum gil that can be thrown with Coin: all the gil of the party, in tens.
    coin_limit = function(self) return math.floor((Inventory.money or 0) / 10) * 10 end,

    --- Opens the gil selection of Coin, in the message window.
    open_coin_window = function(self)
        if self:coin_limit() < 10 then
            audio_manager:play_sound("Error")
            do return end
        end
        audio_manager:play_sound("Cursor")
        self.coin = {amount = math.min(self:coin_limit(), 100), step = 10}
        self.window_state = "coin"
        self:show_coin_amount()
    end,

    --- Shows the gil chosen for Coin in its window.
    show_coin_amount = function(self)
        local base = "BattleUi.Container.Bottom.Coin."
        ui_manager:get_widget(base .. "Title"):set_text(Game.Commands[self.COIN_COMMAND].name)
        ui_manager:get_widget(base .. "Amount"):set_text(string.format("%d Gil", self.coin.amount))
        ui_manager:get_widget(base .. "Step"):set_text(string.format("+-%d", self.coin.step))
        ui_manager:get_widget("BattleUi.Container.Bottom.Coin"):set_visible(true)
    end,

    --- Closes the window of Coin.
    close_coin_window = function(self)
        ui_manager:get_widget("BattleUi.Container.Bottom.Coin"):set_visible(false)
    end,

    --- Handles a button in the gil selection of Coin: up and down change the amount by the step, left and right
    -- the step (10 to 100000). Confirm throws the gil at all the enemies.
    handle_coin_button = function(self, button)
        local coin = self.coin
        local limit = self:coin_limit()
        if button == Config.ACTIONS.CANCEL then
            audio_manager:play_sound("Cursor")
            self:close_coin_window()
            self.window_state = "command"
        elseif button == Config.ACTIONS.CONFIRM then
            audio_manager:play_sound("Cursor")
            self:close_coin_window()
            self.selected_command = self.COIN_COMMAND
            self.current_list = "none"
            self.selected_attack = nil
            self.selected_item = nil
            self.selected_summon = nil
            self.selected_limit = nil
            self.selected_links = nil
            self.selected_throw = nil
            self.selected_coin = math.min(coin.amount, limit)
            self.target_group = Battle.TargetGroup.ENEMIES
            self.target_type = Battle.TargetType.GROUP
            self.target_index = nil
            self:queue_character_action()
            return
        elseif button == Config.CONTROLS.UP then coin.amount = math.min(limit, coin.amount + coin.step)
        elseif button == Config.CONTROLS.DOWN then coin.amount = math.max(10, coin.amount - coin.step)
        elseif button == Config.CONTROLS.RIGHT then coin.step = math.min(100000, coin.step * 10)
        elseif button == Config.CONTROLS.LEFT then coin.step = math.max(10, coin.step / 10)
        else return end
        audio_manager:play_sound("Cursor")
        self:show_coin_amount()
    end,

    COIN_COMMAND = 7,

    --- IDs of the commands in Game.Commands.
    STEAL_COMMAND = 5,
    SENSE_COMMAND = 6,
    MUG_COMMAND = 17,
    MORPH_COMMAND = 9,
    --- Commands that the kernel marks as having no menu, but choose an enemy (Sense, Morph and D.blow).
    ENEMY_COMMANDS = {[6] = true, [9] = true, [10] = true, [11] = true},
    MANIP_COMMAND = 11,
    MIME_COMMAND = 12,
    DBLOW_COMMAND = 10,

    --- Chance of the statuses that Added Effect materia gives to the attacks, out of 1 (5 of 63).
    ADDED_EFFECT_CHANCE = 5 / 63,

    --- Names of the elements, by element id.
    ELEMENT_NAMES = {[0] = "Fire", "Ice", "Bolt", "Earth", "Poison", "Gravity", "Water", "Wind", "Holy",
      "Restorative", "Cut", "Hit", "Punch", "Shoot", "Shout"},

    --- Shows the information of an enemy (Sense): name, level, HP, MP, how it reacts to the elements
    -- (weak, half, nullified or absorbed) and the statuses it has now.
    sense = function(self, actor, target)
        local enemy = self.enemies[target]
        if enemy == nil then do return end end
        local source = battle_manager:get_enemy(target - 1)
        local text = string.format("%s Lv%d HP %d/%d MP %d/%d", enemy.name, source:get_level(), enemy.stats.hp,
          enemy.stats.hp_max, enemy.stats.mp, enemy.stats.mp_max)
        local groups = {weak = {}, half = {}, none = {}, absorb = {}}
        for e = 0, source:get_element_count() - 1 do
            local name = self.ELEMENT_NAMES[source:get_element(e)]
            local factor = source:get_element_factor(e)
            if name ~= nil then
                if factor < 0 then table.insert(groups.absorb, name)
                elseif factor == 0 then table.insert(groups.none, name)
                elseif factor < 1 then table.insert(groups.half, name)
                elseif factor > 1 then table.insert(groups.weak, name) end
            end
        end
        for _, entry in ipairs({{"weak", "Weak"}, {"half", "Resists"}, {"none", "Immune"}, {"absorb", "Absorbs"}}) do
            if #groups[entry[1]] > 0 then text = text .. " | " .. entry[2] .. ": " .. table.concat(groups[entry[1]], ", ") end
        end
        local statuses = {}
        for id = 0, 26 do
            if self:has_status(Battle.TargetGroup.ENEMIES, target, id) then table.insert(statuses, BattleStatus.NAME[id]) end
        end
        if #statuses > 0 then text = text .. " | Status: " .. table.concat(statuses, ", ") end
        self:show_message(text, false)
    end,

    --- Tries to steal an item from an enemy.
    --
    -- As in ff7.exe (0x5ca7d0 and the item roll 0x5c7c1e): each steal item (in order) has a rate of 0..63 that is
    -- scaled by (thief level + 40 - enemy level) percent (Mug never goes below 100%); the item is the first
    -- one with a roll of 0..63 that is less than or equal to the scaled rate. Only one item can be stolen from
    -- each enemy. With allow_dead, it can be stolen from an enemy that was just killed (Steal as well and Mug).
    try_steal = function(self, actor, target, allow_dead, mug)
        local enemy = self.enemies[target]
        if enemy == nil or (enemy.dead and not allow_dead) then do return end end
        -- The result is said in the message window of the top, not over the enemy.
        if enemy.stolen then
            self:show_message("Nothing left")
            do return end
        end
        local source = battle_manager:get_enemy(target - 1)
        local percent = self:get_combat_stats(Battle.TargetGroup.PARTY, actor).level + 40 - source:get_level()
        if mug and percent < 100 then percent = 100 end
        for i = 0, source:get_steal_count() - 1 do
            local rate = math.floor(source:get_steal_rate(i) * 63 + 0.5)
            local scaled = math.floor(rate * math.floor(percent * 512 / 100) / 256)
            if math.random(0, 63) <= scaled then
                local id = source:get_steal_id(i)
                local item = Game.Items[id]
                Inventory.add_item(id, 1)
                enemy.stolen = true
                print(self:get_combatant_name(Battle.TargetGroup.PARTY, actor) .. " steals " .. (item ~= nil and item.name or tostring(id)))
                self:show_message("Stole " .. (item ~= nil and item.name or tostring(id)))
                do return end
            end
        end
        self:show_message("Couldn't steal")
    end,

    --- Adds a spell or summon to a list, merging the links if it is already there.
    add_spell = function(self, list, spell)
        for _, other in ipairs(list) do
            if other.id == spell.id then
                -- The summons also keep the most times of both materia.
                if spell.times ~= nil then other.times = math.max(other.times or 0, spell.times) end
                -- The uses of All are the ones of the materia that gives the most.
                if (spell.all or 0) > (other.all or 0) then other.all_group = spell.all_group end
                for _, key in ipairs({"all", "mp_turbo", "hp_absorb", "mp_absorb", "quadra", "added_cut", "steal_as_well"}) do
                    other[key] = math.max(other[key] or 0, spell[key] or 0)
                end
                return
            end
        end
        table.insert(list, spell)
    end,

    --- Gets the MP an attack costs with the materia linked to it (MP Turbo adds its percent).
    get_spell_cost = function(self, mp, links)
        if links == nil or (links.mp_turbo or 0) == 0 then return mp end
        return math.ceil(mp * (100 + links.mp_turbo) / 100)
    end,

    --- Gets a copy of an attack changed by the materia linked to it: MP Turbo adds power, HP Absorb
    -- makes it heal the caster as much as it damages, and MP Absorb gives the caster that much MP.
    apply_links = function(self, attack, links)
        if links == nil then return attack end
        local damage = {}
        for key, value in pairs(attack.damage) do damage[key] = value end
        damage.power_bonus = links.mp_turbo or 0
        if (links.hp_absorb or 0) > 0 then damage.drain_hp = 1 end
        if (links.mp_absorb or 0) > 0 then damage.drain_mp = 1 end
        local copy = {}
        for key, value in pairs(attack) do copy[key] = value end
        copy.damage = damage
        return copy
    end,

    --- Gets a copy of an attack with half of its power, the one of each of the casts of Quadra Magic.
    apply_quadra = function(self, attack)
        local damage = {}
        for key, value in pairs(attack.damage) do damage[key] = value end
        damage.power = (damage.power or 0) / 2
        local copy = {}
        for key, value in pairs(attack) do copy[key] = value end
        copy.damage = damage
        return copy
    end,

    --- Reads what the materia of the weapon and the armor of a party member give: the elements and statuses,
    -- the commands, the magic, the summons, the independent materia and the counters. It is done at the start
    -- of the battle, and again in the arena when a reel breaks the materia.
    load_party_materia = function(self, i)
        -- Elements and statuses from the equipment and the linked materia.
        self.party[i].effects = Characters.get_effects(Party[i])
        self.party[i].attack_links = nil
        self.party[i].command = {}
        -- Set default "Attack" command.
        self.party[i].command[1] = 1
        self.party[i].magic = {}
        self.party[i].summon = {}
        -- What the independent materia do: Long Range, Mega All, Counter Attack, Cover, Pre-Emptive,
        -- EXP Plus and Gil Plus.
        self.party[i].independent = Characters.get_independent(Party[i])
        -- Counter materia paired with a command or a magic materia.
        self.party[i].counters = self:get_counters(Characters[Party[i]])
        -- Counter Attack counters the physical attacks with a normal attack.
        if self.party[i].independent.counter_attack > 0 then
            table.insert(self.party[i].counters, {chance = self.party[i].independent.counter_attack / 100, command = 1, physical = true})
        end
        -- Read materia
        local w_magic = false
        local w_item = false
        local w_summon = false
        for e = 1, 2 do -- Loop for weapon, armor
            local equip = nil
            if e == 1 then equip = Characters[Party[i]].weapon
            else equip = Characters[Party[i]].armor
            end

            for m = 1, 8 do -- lop for materia in weapon/armor
                if equip.materia[m - 1] ~= nil then
                    local materia = Game.Materia[equip.materia[m - 1].id]
                    local ap = equip.materia[m - 1].ap
                    local level = 0
                    for l = 1, #materia.levels_ap do if materia.levels_ap[l] <= ap then level = l end end
                    local links = Characters.get_materia_links(equip, m)
                    if materia.type == 5 then -- Summon
                        for _, given in ipairs(Characters.get_materia_summons(materia, level)) do
                            local summon = {
                                id = given.id,
                                times = given.times,
                                all = links.all,
                                all_group = e .. ":" .. m,
                                quadra = links.quadra,
                                mp_turbo = links.mp_turbo,
                                mp_absorb = links.mp_absorb,
                                hp_absorb = links.hp_absorb,
                                sneak_attack = 0,
                                final_attack = 0,
                                added_cut = links.added_cut,
                                steal_as_well = links.steal_as_well
                            }
                            self:add_spell(self.party[i].summon, summon)
                        end
                    elseif materia.type == 1 then -- Magic
                        for _, spell in ipairs(Characters.get_materia_spells(materia, level)) do
                            local magic = {
                                id = spell,
                                all = links.all,
                                all_group = e .. ":" .. m,
                                quadra = links.quadra,
                                mp_turbo = links.mp_turbo,
                                mp_absorb = links.mp_absorb,
                                hp_absorb = links.hp_absorb,
                                sneak_attack = 0,
                                final_attack = 0,
                                added_cut = links.added_cut,
                                steal_as_well = links.steal_as_well
                            }
                            self:add_spell(self.party[i].magic, magic)
                        end
                    elseif materia.type == 3 then -- Command
                        -- Pick only the highest level command available
                        local command_id = nil
                        for lv, cmd in ipairs(materia.command) do if level >= lv then command_id = cmd end end
                        if command_id ~= nil then
                            -- The links of the materia that gives the Attack command (Steal as well).
                            if command_id ~= 20 and (command_id == 1 or command_id == 24 or command_id == 25 or command_id == 26 or command_id == 27) then
                                self.party[i].attack_links = links
                            end
                            if command_id == 1 or command_id == 20 or command_id == 24 or command_id == 25 or command_id == 26 or command_id == 27 then
                                -- Attack substitutes, index 1
                                -- TODO: Handle priorities
                                -- 1: Attack, 20: Limit, 24: Slash-all,
                                -- 25: 2x-Cut, 26: Flash, 27: 4x-Cut
                                self.party[i].command[1] = command_id
                            else
                                -- A command appears once, however many materia give it.
                                local present = false
                                for _, existing in ipairs(self.party[i].command) do
                                    if existing == command_id then present = true end
                                end
                                if not present then self.party[i].command[#self.party[i].command + 1] = command_id end
                            end
                            if command_id == 21 then w_magic = true end
                            if command_id == 22 then w_summon = true end
                            if command_id == 23 then w_item = true end
                        end
                    end
                    -- TODO: Independent materia
                    -- TODO: Linked materia
                end
            end
        end

        -- Enable Item command if W-Item is disabled
        if w_item == false then self.party[i].command[#self.party[i].command + 1] = 4 end

        -- Enable Magic command if any magic is available and W-Magic is disabled.
        if #self.party[i].magic > 0 and w_magic == false then self.party[i].command[#self.party[i].command + 1] = 2 end
        -- Enable Summon command if any magic is available and W-Summon is disabled.
        if #self.party[i].summon > 0 and w_summon == false then self.party[i].command[#self.party[i].command + 1] = 3 end
        -- TODO: Sort commands/magic/summons
        table.sort(
          self.party[i].command,
          function(l, r)
              -- Attack substitutes always go first. The order has to be strict (an element is
              -- never before itself, and two substitutes don't go before each other), or the
              -- sort fails with "invalid order function".
              local function substitute(id) return id == 1 or id == 20 or (id >= 24 and id <= 27) end
              if substitute(l) ~= substitute(r) then return substitute(l) end
              return l < r
          end
        )

        -- The spells go in the groups and order of the magic menu.
        local ids, spells = {}, {}
        for _, spell in ipairs(self.party[i].magic) do
            ids[#ids + 1] = spell.id
            spells[spell.id] = spell
        end
        local sorted = {}
        for _, group in ipairs(Characters.group_magic(ids)) do
            for _, id in ipairs(group) do
                spells[id].group = Characters.magic_family(id)
                sorted[#sorted + 1] = spells[id]
            end
        end
        self.party[i].magic = sorted
        if #self.party[i].summon > 1 then table.sort(self.party[i].summon, function(l, r) return l.id < r.id end) end
        -- The first command is the Attack one (or its replacement), and the Limit one takes its place when
        -- the limit bar is full.
        self.party[i].attack_command = self.party[i].command[1]
        -- The Item command, or W-Item, that a frog turns back into Item.
        for slot, command_id in ipairs(self.party[i].command) do
            if command_id == 4 or command_id == 23 then
                self.party[i].item_slot, self.party[i].item_command = slot, command_id
            end
        end
    end,

    -- Reads materia, calculates stats, computes attacks...
    -- TODO: Move most of this code to Characters.recalculate_stats()
    load_party_members = function(self)
        for i = 1, Party.MAX do
            if self:has_character_data(Party[i]) then
                -- The stats depend on the equipment and the materia (HP<->MP swaps the HP and the MP).
                Characters.recalculate_stats(Party[i])
                self.party[i] = {}
                self.party[i].character = Party[i]
                self:attach_weapon(i)
                --math.randomseed(('' .. os.time()):reverse())
                -- TODO: Consider battle layouts.
                -- TODO: Check random seed
                self.party[i].dead = false
                self.party[i].status = {}
                -- Fury and Sadness remain after the battles.
                for _, id in ipairs(Characters[Party[i]].status or {}) do
                    if id == BattleStatus.FURY or id == BattleStatus.SADNESS then
                        self.party[i].status[id] = {next_tick = timer:get_game_time_total() + BattleStatus.TICK}
                    end
                end
                self.party[i].acting = false
                self.party[i].summon_used = {}
                self.party[i].all_used = {}
                self.party[i].quadra_used = {}
                self.party[i].atb = math.random(0, 255)
                self.party[i].defending = false
                self.party[i].targetable = true
                self.party[i].form = nil
                self.reels, self.slot_result = nil, nil
                -- Characters in the back row start a bit behind.
                local entity = self:get_entity(Battle.TargetGroup.PARTY, i)
                if entity ~= nil then
                    local hx, hy, hz = entity:get_position()
                    self.party[i].home = {x = hx, y = hy, z = hz}
                end
                -- In a back attack the rows are swapped, and the party faces away from the enemies until each
                -- member acts or is hit.
                self.party[i].row_swapped = battle_manager:get_layout() == 2
                self.party[i].facing_away = self.party[i].row_swapped
                if self:party_back_row(i) then self:move_row(i, true, true) end
                self.party[i].mega_all_used = 0
                -- Fill Limit UI bar
                -- 0   -> 0%
                -- 255 -> 18%-6
                local width_percent = math.min(18, 18 * Characters[self.party[i].character].limit.bar / 255)
                local width_fixed = math.max(-6, -6 * width_percent / 18)
                ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(i) .. ".Right.LimitFill"):set_width(width_percent, width_fixed)
                -- What the materia give: the commands, the magic, the summons and the rest.
                self:load_party_materia(i)
            end
        end
    end,

    --- Shows the battle UI.
    --
    -- Populates and updates displayed data.
    show = function(self)
        -- Reset the state of the previous battle.
        BattleDebug.invulnerable = false
        BattleDebug.max_damage = false
        self.party = {}
        self.merged = nil
        self.enemies = {}
        self.action_queue = {}
        self.command_queue = {}
        self.action_executing = false
        self.window_state = "wait"
        self.current_list = "none"
        self.ending = false
        self.timed_started = nil
        self.results = nil
        self.victory_poses = 0
        self.menus_hidden = false
        self.hidden_menus = {}
        self.next_wave = nil
        self.carried = nil
        self.arena_wins = 0
        self.arena_fanfare, self.arena_fanfare_done = nil, nil
        self.arena_run = nil
        self.arena_reels = nil
        self.current_action = nil
        self.animation_queues = {}
        self.pending_hides = {}
        self.delayed_calls = {}
        self.row_moves = {}
        self.turns = {}
        self.attack_cache = {}
        self:populate()
        ui_manager:get_widget("BattleUi"):set_visible(true)
        self.active = true;

        -- Lopad combatant data
        self:load_party_members()
        self:load_enemies()
        self.last_party_action = nil
        self.limit_learned = nil
        self:ai_setup()
        self:init_atb()
        -- Near Death and the limit bars at the start of the battle.
        for i = 1, #self.party do
            self:update_near_death(Battle.TargetGroup.PARTY, i)
            self:update_party_bars(i)
            self:update_limit(i)
        end
        for i = 1, #self.enemies do self:update_near_death(Battle.TargetGroup.ENEMIES, i) end
        self:queue_sneak_attacks()
        self:apply_animation_speed()
        UiContainer.BattleFx:show()
        -- The meshes of the battle that ended are gone.
        self.marker = nil
        local ok, intro = pcall(BattleCameraController.start_intro, BattleCameraController)
        if not ok then print("Battle camera: " .. tostring(intro)) end
        self.intro = ok and intro
        -- The transition from the field ends in white.
        UiContainer.BattleFx:flash({1, 1, 1}, 1.0, 0.7)
        -- Battle music. The music of the field continues when the battle ends.
        -- The scripts of the field choose one of the music tracks of the field for the battles
        -- (the BMUSC opcode of the original game). Without one, the default battle music plays.
        local track = BattleMusic.next
        if track == nil then
            local field_track = audio_manager:get_battle_track_id()
            if field_track >= 0 then
                local music = audio_manager:get_track_id(field_track)
                if music ~= -1 then track = tostring(music) end
            end
        end
        BattleMusic.next = nil
        if music_locked or (Battle.has_mode(Battle.Mode.ARENA) and battle_manager:is_arena()) then
            -- The field locked its music (MULCK), or the battle is in the arena: the battle goes on with the music of
            -- the field, and nothing restarts when it ends.
            audio_manager:set_resume_music("")
        else
            audio_manager:play_music(track or BattleMusic.battle)
        end
        for i = 1, #self.party do self:update_party_bars(i) end
        self:show_message("")
        ui_manager:get_widget("BattleUi.Container.Help"):set_visible(self.help_visible ~= false)
        -- Written again in the first update.
        self.help_text = nil
        ui_manager:get_widget("BattleUi.Container.Help.Text"):set_text("")

        -- Set various transparencies
        ui_manager:get_widget("BattleUi.Container.Help.Center"):set_alpha(0.5)
        ui_manager:get_widget("BattleUi.Container.Message.Center"):set_alpha(0.5)
        for i = 1, #self.party do
            ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(i) .. ".Right.AtbFill"):set_alpha(0.45)
            ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(i) .. ".Right.LimitFill"):set_alpha(0.45)
        end

        -- DEBUG:
        --ui_manager:get_widget("BattleUi.Container.Bottom.Commands.Center"):set_alpha(0.5)
        --self:show_commands(1)

        return 0;
    end,

    --- Shows the command window for a character
    --
    -- @param party_id The ID of the party member whose commands to show
    show_commands = function(self, party_id)
        self.current_character_window = party_id
        -- A member that manipulates an enemy chooses among the attacks of the enemy.
        self:update_manip_commands(party_id)
        local command_list = self:get_command_list(party_id)
        self.cursor_command = 1
        self.window_state = "command"
        -- Colour the character name
        for c = 1, #self.party do
            local widget = ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(c) .. ".Left.Name")
            widget:set_colour(self:get_name_colour(c, c == party_id))
            widget:set_text(Characters[Party[c]].name)
        end
        -- Show command names
        ui_manager:get_widget("BattleUi.Container.Bottom.Commands"):set_visible(false)
        local total_commands = 0
        for c = 1, 12 do
            if command_list[c] == nil then ui_manager:get_widget("BattleUi.Container.Bottom.Commands.Cmd" .. tostring(c)):set_visible(false)
            else
                -- The colour of the Limit command changes, so it is set again.
                if self.party[party_id].manip_commands == nil then
                    self:set_command_widget(party_id, c, command_list[c])
                else
                    -- The attacks of a manipulated enemy.
                    ui_manager:get_widget("BattleUi.Container.Bottom.Commands.Cmd" .. tostring(c)):set_colour(1, 1, 1)
                    ui_manager:get_widget("BattleUi.Container.Bottom.Commands.Cmd" .. tostring(c)):set_text(Game.Commands[command_list[c]].name)
                end
                ui_manager:get_widget("BattleUi.Container.Bottom.Commands.Cmd" .. tostring(c)):set_visible(true)
                total_commands = total_commands + 1
            end
        end
        -- Resize the window
        ui_manager:get_widget("BattleUi.Container.Bottom.Commands"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.Commands"):set_width(60 * (1 + math.floor(total_commands / 4)))
        self.commands_width = 60 * (1 + math.floor(total_commands / 4))
        ui_manager:get_widget("BattleUi.Container.Bottom.Change"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.Defend"):set_visible(false)
        ui_manager:get_widget("BattleUi.Container.Bottom.Commands"):set_visible(true)
        -- Start at the command chosen last time, if the cursor memory is on.
        if UiContainer.cursor_memory() then
            local remembered = self.memory_command[party_id]
            if remembered ~= nil and remembered <= total_commands then self.cursor_command = remembered end
        end
        -- Set and show cursor
        ui_manager:get_widget("BattleUi.Container.Bottom.Commands.Cursor"):set_default_animation("Position" .. tostring(self.cursor_command))
        ui_manager:get_widget("BattleUi.Container.Bottom.Commands.Cursor"):set_visible(true)
        self.window_state = "command"

    end,

    --- Hides the battle UI.
    --
    -- It also sets this widget to inactive.
    hide = function(self)
        UiContainer.BattleFx:hide()
        ui_manager:get_widget("BattleUi"):set_visible(false)
        self.active = false
        return 0;
    end,

    --- Populates the battle bottom left and right pannels
    populate = function(self)

        space_pad = function(val, length)
            str = tostring(val)
            while #(str) < length do str = " " .. str end
            return str
        end

        for c = 1, 3 do
            if self:has_character_data(Party[c]) then
                ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(c)):set_visible(true)
                ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(c) .. ".Left.Name"):set_text(Characters[Party[c]].name)
                ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(c) .. ".Right.Hp.HpCurrent"):set_text(space_pad(Characters[Party[c]].stats.hp.current, 5))
                ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(c) .. ".Right.Hp.HpMax"):set_text(space_pad(Characters[Party[c]].stats.hp.base, 5))
                ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(c) .. ".Right.Mp.MpCurrent"):set_text(space_pad(Characters[Party[c]].stats.mp.current, 5))
            else
                ui_manager:get_widget("BattleUi.Container.Bottom.Character" .. tostring(c)):set_visible(false)
            end
        end
        return 0
    end
}
