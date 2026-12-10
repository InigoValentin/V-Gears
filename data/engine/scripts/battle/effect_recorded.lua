--- Plays the battle effects recorded from the original game.
--
-- The installer runs the code of the effects of ff7.exe and writes what they draw in every tick to a
-- file for each effect in game/battle/effects/magic (the format is described in them). They are big, so
-- each one is loaded the first time it's used in a battle. Nothing here is specific to an effect.
--
-- Sprites face the camera, models don't. Both are drawn with dynamic meshes, one for every image and
-- blending, that are filled again every frame.
EffectPlayer = {
    --- Directory of the files of the magic spells.
    PATH = "./game/battle/effects/magic/",

    --- Directory of the files of the summons.
    SUMMON_PATH = "./game/battle/effects/summon/",

    --- Directory of the files of the impacts of the physical attacks.
    IMPACT_PATH = "./game/battle/effects/impact/",

    --- Directory of the files of the enemy skills.
    SKILL_PATH = "./game/battle/effects/enemy_skill/",

    --- Directory of the files of the enemy attacks.
    ENEMY_ATTACK_PATH = "./game/battle/effects/enemy_attack/",

    --- Directory of the files of the limit breaks.
    LIMIT_PATH = "./game/battle/effects/limit/",

    --- Directory of the files of the hits of Tifa's limits, one for each technique.
    LIMIT_HIT_PATH = "./game/battle/effects/limit_hit/",

    --- Effect of the enemy skill Roulette, which shows a pointer that jumps from one combatant to the next.
    ROULETTE_EFFECT = 21,

    --- Ticks that the pointer of Roulette waits at each jump (0x89EC40), and at the ones after those.
    ROULETTE_DELAYS = {
      1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
      2, 2, 3, 3, 4, 4, 6, 6,
    },
    ROULETTE_JUMPS = 48,

    --- Where the pointer is, from the left of the combatant, and the height over the ground it points at.
    POINTER_LEFT = 44,
    POINTER_HEIGHT = 1.0,

    --- The blending of the models of some images, when the one that was recorded is not right (see draw_model): the
    -- blending, and how much of the colours is used.
    MODEL_BLENDS = {["battle_fx/common_slou_p0.png"] = {0, 0.35}},

    --- Ids of the kernel attacks of the limit breaks: Tifa's data and the ones of Cait Sith and
    -- Vincent, and then the techniques.
    FIRST_LIMIT_DATA = 98,
    END_LIMIT_DATA = 122,
    FIRST_LIMIT = 128,
    LAST_LIMIT = 183,

    --- Ids of the attacks of the forms of Vincent, after the techniques.
    FIRST_FORM_ATTACK = 190,
    LAST_FORM_ATTACK = 197,

    --- The attacks of the battle scenes (the ones of the enemies) start at this id.
    FIRST_ENEMY_ATTACK = 256,

    --- The recordings loaded, by number of the effect. False for the ones without file.
    recordings = {},

    --- Ticks per second of the effects, the ones of the original battles.
    TPS = 15,

    --- Scene units of a unit of the original game (see BattleCamera.UNIT).
    UNIT = 1 / 255,

    --- A value of 4096 in the matrices of the recordings is the original size.
    FULL_SCALE = 4096,

    --- Size, in original units, of the targets with no data of their model. A common one.
    DEFAULT_EXTENT = 400,

    --- Height of the sprites, in scene units, over the targets with no data of their model.
    DEFAULT_HEIGHT = 1.6,

    --- Seconds in which a sound is not played again: an effect on several targets is heard once.
    SOUND_GAP = 0.1,

    --- Height, in scene units, given to the shapes that lie under the floor.
    FLOOR = 0.02,

    --- In the summons, how far under the floor, in scene units, a shape can be to be raised. The
    -- ones further below, like the clouds under a creature in the sky, stay there.
    SUMMON_RAISE_DEPTH = 1,

    --- Half the size, in original units, of the dots (single pixels in the original; chosen by eye).
    DOT = 8,

    --- Numbers of values in a corner of the meshes of the recordings: x, y, z, u, v, r, g, b.
    CORNER = 8,

    --- Effects being played.
    active = {},

    --- Meshes in use, by image and blending.
    batches = {},

    --- When each sound was played last, and the time of the player.
    sounds = {},
    time = 0,
}

--- Gets the recording of a magic effect, loading its file if needed.
--
-- @param number Number of the effect.
-- @param directory Where its file is, the one of the magic spells if not given.
-- @return The recording, nil if there is none.
function EffectPlayer:load(number, directory)
    local path = (directory or self.PATH) .. tostring(number) .. ".lua"
    local recording = self.recordings[path]
    if recording == nil then
        recording = false
        local file = io.open(path, "r")
        -- Not all the spells have one.
        if file ~= nil then
            file:close()
            local chunk, message = loadfile(path)
            local ok, result = false, message
            if chunk ~= nil then ok, result = pcall(chunk) end
            if ok then recording = result
            else print("Battle effect " .. path .. ": " .. tostring(result))
            end
        end
        self.recordings[path] = recording
    end
    return recording or nil
end

--- Gets the recording of an attack.
--
-- @param attack Attack data.
-- @return The recording, nil if there is none.
function EffectPlayer:find(attack)
    if attack == nil or attack.id == nil then return nil end
    local recording = self:find_recording(attack)
    if recording ~= nil and attack.id < self.FIRST_ENEMY_ATTACK then
        local data = Game ~= nil and Game.Attacks ~= nil and Game.Attacks[attack.id] or nil
        local effect = data ~= nil and data.effect or nil
        if attack.id <= 55 then recording.turns = self.TURNING_SPELLS[effect]
        elseif attack.id >= 72 and attack.id <= 95 then recording.turns = self.TURNING_SKILLS[effect]
        end
    end
    if recording ~= nil then recording.creature_def = self.CREATURES[attack.id] end
    return recording
end

--- Creatures that some effects show, by attack ID: Chocobuckle. The effect says where it is in every tick. The
-- model (a chocobo of the battles) and its animations are chosen by hand: scale is the one of the enemy models
-- over the one of the effect models, and every animation plays again and again from its tick.
EffectPlayer.CREATURES = {
    [90] = {
        mesh = "enemies/nb_chocobo", scale = 1 / 255 / 0.0032,
        animations = {{tick = 0, name = "nb_00"}, {tick = 15, name = "nb_03"}, {tick = 55, name = "nb_04"}},
    },
}

--- Effects that go the way the target faces: they are recorded on an enemy, and on the party they are turned half
-- a turn. "shapes" turns their models and polygons, "all" the sprites too. The spells are Silence, Barrier,
-- MBarrier, Reflect, Wall, Stop, DeBarrier and Death, and the enemy skills Magic Hammer and Big Guard: the ones
-- whose recordings change with the way the target faces.
EffectPlayer.TURNING_SPELLS = {
    [13] = "shapes", [15] = "shapes", [16] = "shapes", [17] = "shapes", [18] = "shapes", [21] = "shapes",
    [22] = "shapes", [24] = "all",
}
EffectPlayer.TURNING_SKILLS = {[2] = "shapes", [4] = "shapes"}

--- Gets the recording of an attack, see {@see EffectPlayer:find}.
function EffectPlayer:find_recording(attack)
    -- The attacks of the enemies have their own effects, and a negative number if they have none.
    if attack.id >= self.FIRST_ENEMY_ATTACK then
        local number = attack.animation ~= nil and tonumber(attack.animation.effect) or nil
        if number == nil or number < 0 then return nil end
        return self:load(math.floor(number), self.ENEMY_ATTACK_PATH)
    end
    -- The attacks of the kernel under 56 are the magic spells, and the ones from 72 to 95 the enemy
    -- skills, with the number of their effect.
    local data = Game ~= nil and Game.Attacks ~= nil and Game.Attacks[attack.id] or nil
    if data == nil or data.effect == nil then return nil end
    if attack.id <= 55 then return self:load(data.effect) end
    if attack.id >= 72 and attack.id <= 95 then
        local recording = self:load(data.effect, self.SKILL_PATH)
        if recording ~= nil and data.effect == self.ROULETTE_EFFECT then recording.roulette = true end
        return recording
    end
    local data_of_limit = attack.id >= self.FIRST_LIMIT_DATA and attack.id < self.END_LIMIT_DATA
    local form = attack.id >= self.FIRST_FORM_ATTACK and attack.id <= self.LAST_FORM_ATTACK
    if data_of_limit or form or (attack.id >= self.FIRST_LIMIT and attack.id <= self.LAST_LIMIT) then
        local recording = self:load(data.effect, self.LIMIT_PATH)
        -- A limit shows its effect once, when it starts, however many times it hits.
        if recording ~= nil then recording.once = true end
        return recording
    end
    return nil
end

--- Gets the recording of the effect of a summon.
--
-- @param attack Attack data.
-- @return The recording, nil if there is none.
function EffectPlayer:find_summon(attack)
    if attack == nil or attack.id == nil then return nil end
    -- The attacks of the kernel from 56 to 71 are the summons, with the number of their effect.
    local data = Game ~= nil and Game.Attacks ~= nil and Game.Attacks[attack.id] or nil
    if data == nil or attack.id < 56 or attack.id > 71 or data.effect == nil then return nil end
    return self:load(data.effect, self.SUMMON_PATH)
end

--- Gets the recording of an impact: what is shown on a target when a physical attack hits it.
--
-- @param number Number of the impact, as the weapons and the attacks have it.
-- @return The recording, nil if there is none.
function EffectPlayer:find_impact(number)
    if number == nil or number < 0 then return nil end
    return self:load(number, self.IMPACT_PATH)
end

--- Gets the data of the model of a combatant, nil if there is none.
function EffectPlayer:get_model(side, index)
    if BattleCameraController == nil or BattleCameraController.model_data == nil then return nil end
    return BattleCameraController.model_data(UiContainer.BattleUi:get_model_name(side, index))
end

--- Gets the position in the scene of a point of the model of a target.
--
-- A point is the root of the skeleton (0) or the end of the bone with the number of the point minus
-- one. The number is taken modulo the number of points of the model.
--
-- @return X, Y and Z.
function EffectPlayer:get_point(effect, number)
    local entity, model = effect.entity, effect.model
    local lengths = model ~= nil and model.lengths or nil
    if lengths ~= nil and lengths[0] ~= nil then
        local bones = 0
        while lengths[bones] ~= nil do bones = bones + 1 end
        local point = number % (bones + 1)
        local x, y, z
        if point == 0 then x, y, z = entity:get_bone_position(0)
        else x, y, z = entity:get_bone_end(point - 1, lengths[point - 1])
        end
        -- All zeros if there is no such bone.
        if x ~= nil and (x ~= 0 or y ~= 0 or z ~= 0) then return x, y, z end
    end
    local x, y, z = entity:get_position()
    return x, y, z + self.DEFAULT_HEIGHT
end

--- Gets a place of the target in the scene: its position on the ground, or a point of its model.
--
-- @param number Number of the point.
-- @param model_point Position of the point in the list of the model, instead of its number. Without
-- both, the target.
-- @return A table with x, y and z.
function EffectPlayer:get_anchor(effect, number, model_point)
    if model_point ~= nil then
        local points = effect.model ~= nil and effect.model.points or nil
        number = points ~= nil and points[model_point] or nil
        -- Without data of the model, the middle of its body.
        if number == nil then number = -1 end
    end
    local key = number or "target"
    -- A place stays where it was when it was first used, as in the original.
    local anchor = effect.anchors[key]
    if anchor == nil then
        if number == nil then
            -- On the ground, where the original has the height 0.
            local x, y = effect.entity:get_position()
            anchor = {x, y, 0}
        elseif number < 0 then
            local x, y, z = effect.entity:get_position()
            anchor = {x, y, z + self.DEFAULT_HEIGHT}
        else anchor = {self:get_point(effect, number)}
        end
        effect.anchors[key] = anchor
    end
    return anchor
end

--- Gets how far what is at the caster has to be moved to be on its body, in an effect from the caster to the
-- target: what the recording has at the caster goes to the point of its model that the original uses, or to the
-- bone given.
--
-- @return A table with x, y, z (the movement) and length (the position along z where all of it applies), nil if
-- there is nothing to move.
function EffectPlayer:get_lift(effect)
    local body, scene, recording = effect.body, effect.scene, effect.recording
    if body == nil or scene == nil or recording.distance == nil then return nil end
    -- Where it was recorded: on the ground the caster stands on, and in front of it.
    local x, y, z, length
    local lengths = body.model ~= nil and body.model.lengths or nil
    if body.bone ~= nil then
        if lengths == nil or lengths[body.bone] == nil then return nil end
        x, y, z = body.entity:get_bone_end(body.bone, lengths[body.bone])
        length = body.along
    else
        local number = recording.caster_point
        if recording.caster_model_point ~= nil then
            local points = body.model ~= nil and body.model.points or nil
            number = points ~= nil and points[recording.caster_model_point] or nil
        end
        if number == nil or lengths == nil then return nil end
        x, y, z = self:get_point({entity = body.entity, model = body.model}, number)
        length = recording.distance
    end
    -- All zeros if there is no such bone.
    if x == nil or (x == 0 and y == 0 and z == 0) then return nil end
    local k = length * (scene.stretch or 1) * effect.unit
    local nx, ny = scene.origin[1] + scene.forward[1] * k, scene.origin[2] + scene.forward[2] * k
    return {x = x - nx, y = y - ny, z = z - self.CASTER_HEIGHT * effect.unit, length = length}
end

--- Height of the points of the caster in the recordings, in units of the original.
EffectPlayer.CASTER_HEIGHT = 400

--- Moves a position by the part of the movement to the body of the caster that applies at z of the recording: all
-- at the caster, nothing at the target.
local function lifted(effect, z, x, y, height)
    local lift = effect.lift
    if lift == nil then return x, y, height end
    local weight = math.max(0, math.min(1, z / lift.length))
    return x + lift.x * weight, y + lift.y * weight, height + lift.z * weight
end

--- Moves a position in the scene toward the body of the caster, as much as its place between the target and the
-- caster says: for the things that reach from one to the other, like the beams, only their start moves all the way.
function EffectPlayer:lift_position(effect, x, y, z)
    local scene = effect.scene
    local along = ((x - scene.origin[1]) * scene.forward[1] + (y - scene.origin[2]) * scene.forward[2])
      / ((scene.stretch or 1) * effect.unit)
    return lifted(effect, along, x, y, z)
end

--- Gets the directions in the scene of the axes of what faces the camera: right, down and forward.
local function camera_axes(view)
    local r, u = view.right, view.up
    return r, {-u[1], -u[2], -u[3]},
      {u[2] * r[3] - u[3] * r[2], u[3] * r[1] - u[1] * r[3], u[1] * r[2] - u[2] * r[1]}
end

--- Gets the position in the scene of what is placed from the camera: its offset is to the right, down and
-- forward from it, in units of the original, so it stays in the same place of the screen.
--
-- @return X, Y and Z.
function EffectPlayer:get_view_position(effect, item, view, extent)
    local x, y, z = 0, 0, 0
    if item.offset ~= nil then x, y, z = item.offset[1], item.offset[2], item.offset[3] end
    local per = item.offset_extent
    if per ~= nil then x, y, z = x + per[1] * extent, y + per[2] * extent, z + per[3] * extent end
    x, y, z = x * effect.unit, y * effect.unit, z * effect.unit
    local right, down, forward = camera_axes(view)
    local p = view.position
    return p[1] + right[1] * x + down[1] * y + forward[1] * z,
      p[2] + right[2] * x + down[2] * y + forward[2] * z,
      p[3] + right[3] * x + down[3] * y + forward[3] * z
end

--- Gets the position in the scene of what is drawn.
--
-- @param item A sprite or model of a recording.
-- @param extent Size of the target.
-- @return X, Y and Z.
function EffectPlayer:get_position(effect, item, extent)
    if effect.scene ~= nil then return self:get_scene_position(effect, item) end
    local ground = self:get_anchor(effect, item.point, item.model_point)
    local ax, ay, az = ground[1], ground[2], ground[3]
    -- The height can come from somewhere else.
    if item.on_ground then az = 0
    elseif item.height_point ~= nil or item.height_model_point ~= nil then
        az = self:get_anchor(effect, item.height_point, item.height_model_point)[3]
          * (item.height_weight or 1)
    end
    local x, y, z = 0, 0, 0
    if item.offset ~= nil then x, y, z = item.offset[1], item.offset[2], item.offset[3] end
    local per = item.offset_extent
    if per ~= nil then x, y, z = x + per[1] * extent, y + per[2] * extent, z + per[3] * extent end
    if effect.turned then x, z = -x, -z end
    -- The y of the original goes down, and its z is the y of the scene.
    return ax + x * self.UNIT, ay + z * self.UNIT, az - y * self.UNIT
end

--- Gets the position in the scene of what a summon draws: in its scene, or from a bone of its
-- creature.
--
-- @return X, Y and Z.
function EffectPlayer:get_scene_position(effect, item)
    local scene, o = effect.scene, item.offset
    local x, y, z = 0, 0, 0
    if o ~= nil then x, y, z = o[1], o[2], o[3] end
    -- Some follow a target, or a point of its model. There is no single one in a summon: they go to
    -- the centre of the targets, the points half the usual size over the ground.
    if item.scene == nil and item.bone == nil then
        local per = item.offset_extent
        if per ~= nil then
            local extent = self.DEFAULT_EXTENT
            x, y, z = x + per[1] * extent, y + per[2] * extent, z + per[3] * extent
        end
        if not item.on_ground and (item.point ~= nil or item.model_point ~= nil) then
            y = y - self.DEFAULT_EXTENT / 2
        end
    end
    local ax, ay, az = scene.origin[1], scene.origin[2], scene.origin[3]
    if item.bone ~= nil then
        local bx, by, bz = scene.get_bone(item.bone)
        if bx ~= nil then ax, ay, az = bx, by, bz end
    end
    local f, l, unit = scene.forward, scene.lateral, effect.unit
    local along = z
    z = z * (scene.stretch or 1)
    local px, py, pz = ax + (l[1] * x + f[1] * z) * unit, ay + (l[2] * x + f[2] * z) * unit, az - y * unit
    -- The polygons that are in the scene move each corner by itself.
    if effect.corners_lifted then return px, py, pz end
    return lifted(effect, along, px, py, pz)
end

--- Gets where an effect that goes from the caster to the target happens: a scene with its origin at
-- the target, its z toward the caster, and stretched to reach it.
--
-- @param recording The recording, with the distance to the caster it was made with.
-- @param target Entity of the target.
-- @param source Entity of the caster, nil if unknown.
function EffectPlayer:get_path(recording, target, source)
    local x, y = target:get_position()
    local length = recording.distance * self.UNIT
    local fx, fy, distance = 0, 1, length
    if source ~= nil then
        local sx, sy = source:get_position()
        local dx, dy = sx - x, sy - y
        local d = math.sqrt(dx * dx + dy * dy)
        -- Cast on itself, there is no direction.
        if d > 0.01 then fx, fy, distance = dx / d, dy / d, d end
    end
    return {
        origin = {x, y, 0}, forward = {fx, fy}, lateral = {fy, -fx}, stretch = distance / length,
        get_bone = function() return nil end,
    }
end

--- Gets what is drawn in every tick.
local function by_tick(list)
    local ticks = {}
    for _, item in ipairs(list or {}) do
        if ticks[item.tick] == nil then ticks[item.tick] = {} end
        table.insert(ticks[item.tick], item)
    end
    return ticks
end

--- Projection distance of the battle camera when no effect changes it (the H of the original, for a screen 240
-- high).
EffectPlayer.DEFAULT_PROJECTION = 512

--- Sets the projection distance of the battle camera, if the engine can (older ones can't, and keep 512).
local function set_projection(distance)
    local ok, setter = pcall(function() return camera_manager.set_battle_projection end)
    if ok and setter ~= nil then setter(camera_manager, distance) end
end

--- Changes the projection distance of the camera as the effect does, up to a tick (summons zoom with it).
local function update_projection(effect, tick)
    local changes = effect.recording.projection
    if changes == nil then return end
    while changes[effect.next_projection] ~= nil and changes[effect.next_projection].tick <= tick do
        set_projection(changes[effect.next_projection].distance)
        effect.next_projection = effect.next_projection + 1
        effect.projection_changed = true
    end
end

--- Gives the camera back the projection distance of the battle, if the effect changed it.
local function restore_projection(effect)
    if not effect.projection_changed then return end
    effect.projection_changed = nil
    set_projection(EffectPlayer.DEFAULT_PROJECTION)
end

--- Adds an effect to the ones being played.
function EffectPlayer:start(recording, effect)
    effect.recording = recording
    effect.sprites, effect.models = by_tick(recording.sprites), by_tick(recording.models)
    effect.flashes, effect.polygons = by_tick(recording.flashes), by_tick(recording.polygons)
    effect.age, effect.next_sound, effect.anchors, effect.next_projection = 0, 1, {}, 1
    if recording.creature_def ~= nil and effect.scene ~= nil and recording.creature ~= nil then
        effect.creature_ticks = {}
        for _, state in ipairs(recording.creature) do effect.creature_ticks[state.tick] = state end
    end
    self.active[#self.active + 1] = effect
end

--- Starts the effect of a summon.
--
-- @param recording A recording, from EffectPlayer:find_summon.
-- @param scene Where it happens: origin (where the targets are, x, y and z), forward and lateral
-- (x and y of the directions of the z and x of the original), unit (scene units of an original
-- one), get_bone (a function with the number of a bone of the creature that gets its position, or
-- nil) and lift (how far up, in original units, to put the polygons of an image, by a part of its
-- name).
function EffectPlayer:play_scene(recording, scene)
    self:start(recording, {scene = scene, unit = scene.unit})
end

--- Gets the combatants that the pointer of Roulette goes through: the living ones, the party first.
function EffectPlayer:get_roulette_list(roulette)
    local ui = UiContainer.BattleUi
    local list = {}
    for _, side in ipairs({Battle.TargetGroup.PARTY, Battle.TargetGroup.ENEMIES}) do
        local group = side == Battle.TargetGroup.PARTY and ui.party or ui.enemies
        for i = 1, #group do
            local chosen = side == roulette.side and i == roulette.index
            if chosen or (group[i].dead == false and ui:is_targetable(side, i)) then
                table.insert(list, {side = side, index = i})
                if chosen then roulette.chosen = #list - 1 end
            end
        end
    end
    roulette.list = list
    -- The tick of each jump.
    roulette.ticks = {}
    local tick = 0
    for jump = 1, self.ROULETTE_JUMPS do
        roulette.ticks[jump] = tick
        tick = tick + (self.ROULETTE_DELAYS[jump] or 6)
    end
end

--- Puts the pointer of Roulette over the combatant it is at in a tick: it lands on the target in the last jump.
function EffectPlayer:draw_roulette(effect, tick)
    local roulette = effect.roulette
    if roulette.list == nil then self:get_roulette_list(roulette) end
    local jumps = 0
    for jump = 1, self.ROULETTE_JUMPS do
        if roulette.ticks[jump] <= tick then jumps = jump end
    end
    local list = roulette.list
    local position = (roulette.chosen - self.ROULETTE_JUMPS + jumps) % #list
    local at = list[position + 1]
    local entity = UiContainer.BattleUi:get_entity(at.side, at.index)
    local widget = ui_manager:get_widget("BattleFx.Pointer")
    if entity == nil then
        widget:set_visible(false)
        return
    end
    local x, y, z = entity:get_position()
    local ux, uy = camera_manager:project_to_ui(x, y, z + self.POINTER_HEIGHT)
    widget:set_x(0, ux - self.POINTER_LEFT)
    widget:set_y(0, uy - 12)
    widget:set_visible(true)
end

--- Hides the pointer of Roulette.
function EffectPlayer:hide_pointer()
    ui_manager:get_widget("BattleFx.Pointer"):set_visible(false)
end

--- Starts an effect on a target.
--
-- @param recording A recording, from EffectPlayer:find.
-- @param on_hit Called when the effect hits the target.
-- @param on_end Called when it ends.
-- @param body The body of the caster, for the effects that come from it: entity, model (its data) and, for the
-- ones that come from a bone, bone and along (where the recording has it, along z).
-- @param on_second Called at the second hit, for the recordings that have one.
-- @return True if it was started. If not, the functions aren't called.
function EffectPlayer:play(recording, side, index, on_hit, on_end, source, body, on_second)
    local entity = UiContainer.BattleUi:get_entity(side, index)
    if entity == nil then return false end
    self:start(recording, {
        entity = entity, model = self:get_model(side, index), unit = self.UNIT, on_hit = on_hit, on_second = on_second,
        on_end = on_end, scene = recording.distance ~= nil and self:get_path(recording, entity, source) or nil,
        body = body, turns = side == Battle.TargetGroup.PARTY and recording.turns or nil, source = source,
        roulette = recording.roulette and {side = side, index = index} or nil,
    })
    return true
end

--- Plays the sounds of an effect up to a tick.
function EffectPlayer:play_sounds(effect, tick)
    local list = effect.recording.sounds
    while list[effect.next_sound] ~= nil and list[effect.next_sound].tick <= tick do
        local sound = list[effect.next_sound]
        effect.next_sound = effect.next_sound + 1
        for _, number in ipairs(sound.ids or {}) do
            local id = tostring(number)
            if self.sounds[id] == nil or self.time - self.sounds[id] >= self.SOUND_GAP then
                self.sounds[id] = self.time
                audio_manager:play_sound(id)
            end
        end
    end
end

--- Gets the mesh for an image and a blending of the original, nil if it can't be made.
--
-- @param image An image of a recording, nil for no texture.
function EffectPlayer:get_batch(image, blend)
    -- Added (1 and 3), subtracted from what is behind (2) or mixed with it (0). -1 is opaque.
    local mode = 2
    if blend == 1 or blend == 3 then mode = 1 end
    if blend == 2 then mode = 3 end
    if blend == -1 then mode = 0 end
    local name = image ~= nil and image.name or ""
    local key = mode .. name
    if self.batches[key] == nil then
        self.batches[key] = EffectSpriteBatch.new(
          name, image ~= nil and image.width or 1, image ~= nil and image.height or 1, mode
        ) or false
    end
    return self.batches[key] or nil
end

--- Brightness and opacity of a blending of the original.
local function blending(blend)
    return blend == 3 and 0.25 or 1, blend == 0 and 0.5 or 1
end

--- Gets the position in the scene of what faces the camera or is drawn as a matrix says: its place,
-- moved along the line from the camera.
--
-- @return X, Y and Z.
function EffectPlayer:get_moved_position(effect, item, view, extent)
    if item.view then return self:get_view_position(effect, item, view, extent) end
    local px, py, pz = self:get_position(effect, item, extent)
    local move = ((item.depth or 0) + (item.depth_extent or 0) * extent) * effect.unit
    local ax, ay, az = px - view.position[1], py - view.position[2], pz - view.position[3]
    local distance = math.sqrt(ax * ax + ay * ay + az * az)
    if distance > 0 then
        px, py, pz = px + ax / distance * move, py + ay / distance * move, pz + az / distance * move
    end
    -- Some are also moved to the right of the screen.
    local side = ((item.side or 0) + (item.side_extent or 0) * extent) * effect.unit
    if side ~= 0 then
        local right = view.right
        px, py, pz = px + right[1] * side, py + right[2] * side, pz + right[3] * side
    end
    return px, py, pz
end


--- Gets the directions in the scene of the axes of what doesn't face the camera: the ones of x, y
-- (that goes down) and z of the original.
local function world_axes(effect)
    local scene = effect.scene
    if scene == nil then
        if effect.turned then return {-1, 0, 0}, {0, 0, -1}, {0, -1, 0} end
        return {1, 0, 0}, {0, 0, -1}, {0, 1, 0}
    end
    local f, l = scene.forward, scene.lateral
    return {l[1], l[2], 0}, {0, 0, -1}, {f[1], f[2], 0}
end

--- Gets how to turn what is drawn into the scene.
--
-- @param item A sprite or model of a recording.
-- @param view The camera: position, right and up, each a table with x, y and z.
-- @return A function that gets the position in the scene of a point (x, y, z) of what is drawn.
function EffectPlayer:get_transform(effect, item, view)
    local extent = effect.model ~= nil and effect.model.extent or self.DEFAULT_EXTENT
    local px, py, pz = self:get_moved_position(effect, item, view, extent)
    local m, per = {}, item.matrix_extent
    for i = 1, 9 do
        m[i] = (item.matrix[i] + (per ~= nil and per[i] or 0) * extent) / self.FULL_SCALE * effect.unit
    end
    -- The axes of the matrix: of the camera (right, down and forward), or the ones of the scene, where
    -- the y of the original goes down and its z is the y.
    local x_axis, y_axis, z_axis = world_axes(effect)
    if item.facing then x_axis, y_axis, z_axis = camera_axes(view) end
    return function(x, y, z)
        local a = m[1] * x + m[2] * y + m[3] * z
        local b = m[4] * x + m[5] * y + m[6] * z
        local c = m[7] * x + m[8] * y + m[9] * z
        return px + x_axis[1] * a + y_axis[1] * b + z_axis[1] * c,
          py + x_axis[2] * a + y_axis[2] * b + z_axis[2] * c,
          pz + x_axis[3] * a + y_axis[3] * b + z_axis[3] * c
    end
end

--- Adds the quads of a sprite to the meshes.
function EffectPlayer:draw_sprite(effect, sprite, view)
    local recording = effect.recording
    local transform = self:get_transform(effect, sprite, view)
    -- The corners are in units of 8.
    local function corner(x, y) return {transform(8 * x, 8 * y, 0)} end
    for _, q in ipairs(recording.animations[sprite.animation][sprite.frame]) do
        local batch = self:get_batch(recording.images[q.image], q.blend)
        if batch ~= nil then
            -- Half a pixel inside, so the pixels around the part of the image don't show.
            local u0, u1 = q.u + 0.5, q.u + q.w - 0.5
            local v0, v1 = q.v + 0.5, q.v + q.h - 0.5
            if q.flip_x then u0, u1 = u1, u0 end
            if q.flip_y then v0, v1 = v1, v0 end
            local light, alpha = blending(q.blend)
            local c = sprite.colour
            batch:add_quad(
              corner(q.x, q.y), corner(q.x + q.w, q.y), corner(q.x, q.y + q.h), corner(q.x + q.w, q.y + q.h),
              u0, v0, u1, v1, {c[1] * light, c[2] * light, c[3] * light, alpha}
            )
        end
    end
end

--- Adds the triangles of a model to the meshes.
function EffectPlayer:draw_model(effect, draw, view)
    local recording = effect.recording
    -- The models that are in the scene move each vertex by itself.
    local per_vertex = effect.lift ~= nil and effect.scene ~= nil and not draw.facing
    effect.corners_lifted = per_vertex
    local transform = self:get_transform(effect, draw, view)
    effect.corners_lifted = false
    if per_vertex then
        local placed = transform
        transform = function(x, y, z) return self:lift_position(effect, placed(x, y, z)) end
    end
    local mesh = recording.meshes[draw.mesh]
    -- The blending of a model is not known from the original (its page says how the textures are chosen), so a few
    -- are set by hand.
    local blend, strength = draw.blend, 1
    for _, group in ipairs(mesh) do
        local image = group.image ~= nil and recording.images[group.image] or nil
        local set = image ~= nil and self.MODEL_BLENDS[image.name] or nil
        if set ~= nil then blend, strength = set[1], set[2] end
    end
    local light, alpha = blending(blend)
    light = light * draw.brightness * strength
    -- The original draws the floor first, and what is under it shows over it (like the cracks of
    -- Quake). Here the floor would hide it: what is all under the floor is put on top of it.
    local under = not draw.view
    for _, group in ipairs(mesh) do
        local list = group.vertices
        for at = 1, #list, self.CORNER do
            local _, _, z = transform(list[at], list[at + 1], list[at + 2])
            if z > self.FLOOR or (effect.scene ~= nil and z < -self.SUMMON_RAISE_DEPTH) then
                under = false
                break
            end
        end
        if not under then break end
    end
    for _, group in ipairs(mesh) do
        local image = group.image ~= nil and recording.images[group.image] or nil
        local batch = self:get_batch(image, blend)
        if batch ~= nil then
            local list = group.vertices
            for at = 1, #list, self.CORNER do
                local x, y, z = transform(list[at], list[at + 1], list[at + 2])
                if under then z = self.FLOOR end
                batch:add_vertex(
                  x, y, z, list[at + 3] + draw.u, list[at + 4] + draw.v,
                  list[at + 5] * light, list[at + 6] * light, list[at + 7] * light, alpha
                )
            end
        end
    end
end

--- Adds a polygon (or a dot, or a line) to the meshes.
function EffectPlayer:draw_polygon(effect, polygon, view)
    local recording = effect.recording
    local image = polygon.image ~= nil and recording.images[polygon.image] or nil
    local batch = self:get_batch(image, polygon.blend)
    if batch == nil then return end
    local extent = effect.model ~= nil and effect.model.extent or self.DEFAULT_EXTENT
    local in_scene = effect.scene ~= nil and not polygon.facing
    effect.corners_lifted = in_scene
    local px, py, pz = self:get_moved_position(effect, polygon, view, extent)
    effect.corners_lifted = false
    local x_axis, y_axis, z_axis = world_axes(effect)
    if polygon.facing then x_axis, y_axis, z_axis = camera_axes(view) end
    local corners, per, colours, uv = polygon.corners, polygon.corners_extent, polygon.colours, polygon.uv
    local light, alpha = blending(polygon.blend)
    -- Some summons draw over the floor of the original what here would be hidden by it.
    local lift = effect.scene ~= nil and effect.scene.lift or nil
    if lift ~= nil and image ~= nil and not polygon.view then
        for part, height in pairs(lift) do
            if string.find(image.name, part, 1, true) then pz = pz + height * effect.unit end
        end
    end
    -- The position in the scene of a corner, from 0.
    local function position(number)
        local at = 3 * number
        local x, y, z = corners[at + 1], corners[at + 2], corners[at + 3]
        if per ~= nil then
            x, y, z = x + per[at + 1] * extent, y + per[at + 2] * extent, z + per[at + 3] * extent
        end
        local along = z + (polygon.offset ~= nil and polygon.offset[3] or 0)
        x, y, z = x * effect.unit, y * effect.unit, z * effect.unit
        local sx = px + x_axis[1] * x + y_axis[1] * y + z_axis[1] * z
        local sy = py + x_axis[2] * x + y_axis[2] * y + z_axis[2] * z
        local sz = pz + x_axis[3] * x + y_axis[3] * y + z_axis[3] * z
        if in_scene then return lifted(effect, along, sx, sy, sz) end
        return sx, sy, sz
    end
    local function vertex(number, x, y, z)
        local at = 3 * number
        local u, v = 0, 0
        if uv ~= nil then u, v = uv[2 * number + 1], uv[2 * number + 2] end
        batch:add_vertex(
          x, y, z, u, v, colours[at + 1] * light, colours[at + 2] * light, colours[at + 3] * light, alpha
        )
    end
    local function corner(number) vertex(number, position(number)) end
    if #corners == 3 then
        -- A dot: a small square that faces the camera.
        local x, y, z = position(0)
        local r, up, k = view.right, view.up, self.DOT * effect.unit
        local function at(dx, dy)
            vertex(0, x + (r[1] * dx + up[1] * dy) * k, y + (r[2] * dx + up[2] * dy) * k,
              z + (r[3] * dx + up[3] * dy) * k)
        end
        at(-1, 1) at(1, 1) at(-1, -1)
        at(1, 1) at(1, -1) at(-1, -1)
        return
    end
    if #corners == 6 then
        -- A line: a thin strip that faces the camera.
        local ax, ay, az = position(0)
        local bx, by, bz = position(1)
        local dx, dy, dz = bx - ax, by - ay, bz - az
        local ex, ey, ez = ax - view.position[1], ay - view.position[2], az - view.position[3]
        local sx, sy, sz = dy * ez - dz * ey, dz * ex - dx * ez, dx * ey - dy * ex
        local length = math.sqrt(sx * sx + sy * sy + sz * sz)
        if length <= 0 then return end
        local k = self.DOT * effect.unit / length
        sx, sy, sz = sx * k, sy * k, sz * k
        vertex(0, ax + sx, ay + sy, az + sz) vertex(1, bx + sx, by + sy, bz + sz) vertex(0, ax - sx, ay - sy, az - sz)
        vertex(1, bx + sx, by + sy, bz + sz) vertex(1, bx - sx, by - sy, bz - sz) vertex(0, ax - sx, ay - sy, az - sz)
        return
    end
    corner(0) corner(1) corner(2)
    if #corners == 12 then corner(1) corner(3) corner(2) end
end

--- Puts the colour of a flash over the screen, or removes it.
--
-- @param flash A flash of a recording, nil for none.
function EffectPlayer:show_flash(flash)
    if flash == nil and not self.flashing then return end
    local widget = ui_manager:get_widget("BattleFlash.EffectFlash")
    self.flashing = flash ~= nil
    if flash ~= nil then
        local c = flash.colour
        if flash.blend == 1 then
            widget:set_additive(true)
            widget:set_colour(c[1], c[2], c[3])
            widget:set_alpha(1)
        else
            -- There is no subtracting here: darken instead.
            widget:set_additive(false)
            widget:set_colour(0, 0, 0)
            widget:set_alpha(math.max(c[1], c[2], c[3]))
        end
    end
    widget:set_visible(flash ~= nil)
    ui_manager:get_widget("BattleFlash"):set_visible(flash ~= nil)
end

--- Calls the function of the hit, once.
local function hit(effect)
    local on_hit = effect.on_hit
    effect.on_hit = nil
    if on_hit ~= nil then on_hit() end
end

--- Moves the effects of the limits being played to where their user is: for the ones drawn around it, like
-- Omnislash.
--
-- @param x Position of the user, with y.
function EffectPlayer:follow_caster(x, y)
    for _, effect in ipairs(self.active) do
        local scene, distance = effect.scene, effect.recording.distance
        if effect.recording.once and scene ~= nil and distance ~= nil then
            -- The scene has the user that far from its origin, toward its forward direction.
            local length = distance * (scene.stretch or 1) * effect.unit
            scene.origin = {x - scene.forward[1] * length, y - scene.forward[2] * length, 0}
            -- What was moved to the body of the user stays like that.
            effect.body = nil
        end
    end
end

--- Shows the creature of an effect in a tick, or removes it.
function EffectPlayer:update_creature(effect, tick)
    local def, state = effect.recording.creature_def, effect.creature_ticks[tick]
    if state == nil then
        self:remove_creature(effect)
        return
    end
    effect.corners_lifted = true
    local x, y, z = self:get_scene_position(effect, {scene = true, offset = state.position})
    effect.corners_lifted = false
    if effect.creature == nil then
        local name = battle_manager:add_effect_model(def.mesh, x, y, z, def.scale)
        if name == nil or name == "" then return end
        effect.creature = {name = name, entity = entity_manager:get_entity(name)}
    end
    local creature = effect.creature
    if creature.entity == nil then return end
    creature.entity:set_position(x, y, z)
    -- It faces the target when its turn in the recording is half a turn from facing the targets.
    local forward = effect.scene.forward
    local turn = (state.yaw + 2048) * 360 / 4096
    creature.entity:set_rotation((math.deg(math.atan2(-forward[1], forward[2])) + turn) % 360)
    local animation = nil
    for _, entry in ipairs(def.animations) do if tick >= entry.tick then animation = entry.name end end
    local length = animation ~= nil and creature.entity:get_animation_length(animation) or 0
    if length > 0 and (creature.animation ~= animation or self.time >= creature.again) then
        creature.entity:set_default_animation(animation)
        creature.entity:play_animation(animation)
        creature.animation, creature.again = animation, self.time + math.max(length, 0.1)
    end
end

--- Removes the creature of an effect.
function EffectPlayer:remove_creature(effect)
    if effect.creature == nil then return end
    battle_manager:remove_effect_model(effect.creature.name)
    effect.creature = nil
end

--- Advances and draws the effects.
--
-- @param dt Seconds since the last time.
function EffectPlayer:update(dt)
    self.time = self.time + dt
    if #self.active == 0 then return end
    local px, py, pz, rx, ry, rz, ux, uy, uz = camera_manager:get_view()
    local view = {position = {px, py, pz}, right = {rx, ry, rz}, up = {ux, uy, uz}}
    local alive, finished, flash = {}, {}, nil
    -- The functions of the effects can start other ones.
    local playing = self.active
    self.active = {}
    for _, effect in ipairs(playing) do
        local recording = effect.recording
        local tick = math.floor(effect.age * self.TPS)
        self:play_sounds(effect, tick)
        local hit_tick = recording.hits[1] or 0
        if tick >= hit_tick or tick >= recording.ticks then hit(effect) end
        local second = recording.hits[2]
        if effect.on_second ~= nil and second ~= nil and (tick >= second or tick >= recording.ticks) then
            local call = effect.on_second
            effect.on_second = nil
            call()
        end
        -- The caster moves until the hit, then what comes from it stays where it was.
        if effect.body ~= nil and (effect.lift == nil or tick < hit_tick) then effect.lift = self:get_lift(effect) end
        if tick < recording.ticks then
            update_projection(effect, tick)
            effect.turned = effect.turns == "all"
            for _, sprite in ipairs(effect.sprites[tick] or {}) do self:draw_sprite(effect, sprite, view) end
            effect.turned = effect.turns ~= nil
            for _, model in ipairs(effect.models[tick] or {}) do self:draw_model(effect, model, view) end
            for _, polygon in ipairs(effect.polygons[tick] or {}) do self:draw_polygon(effect, polygon, view) end
            for _, f in ipairs(effect.flashes[tick] or {}) do flash = f end
            if effect.roulette ~= nil then self:draw_roulette(effect, tick) end
            if effect.creature_ticks ~= nil then
                local ok, err = pcall(self.update_creature, self, effect, tick)
                if not ok then
                    print("Effect creature: " .. tostring(err))
                    effect.creature_ticks = nil
                end
            end
            alive[#alive + 1] = effect
        else
            self:remove_creature(effect)
            restore_projection(effect)
            if effect.roulette ~= nil then self:hide_pointer() end
            finished[#finished + 1] = effect
        end
        effect.age = effect.age + dt
    end
    for _, effect in ipairs(self.active) do alive[#alive + 1] = effect end
    self.active = alive
    self:show_flash(flash)
    if #alive == 0 then self:remove_meshes()
    else for _, batch in pairs(self.batches) do if batch then batch:flush() end end
    end
    for _, effect in ipairs(finished) do
        if effect.on_end ~= nil then effect.on_end() end
    end
end

--- Removes the meshes.
function EffectPlayer:remove_meshes()
    for _, batch in pairs(self.batches) do if batch then batch:remove() end end
    self.batches = {}
end

--- Removes every effect, without calling their functions, and forgets the recordings loaded: it's
-- done when a battle starts and ends.
function EffectPlayer:clear()
    for _, effect in ipairs(self.active) do
        pcall(self.remove_creature, self, effect)
        restore_projection(effect)
    end
    self.active, self.sounds, self.recordings = {}, {}, {}
    self:show_flash(nil)
    self:hide_pointer()
    self:remove_meshes()
end
