--- Plays the battle effects recorded from the original game.
--
-- The installer runs the code of the effects of ff7.exe and writes what they draw in every tick to
-- game/battle/effects/recorded_effects.lua (Game.RecordedEffects, the format is described there).
-- Nothing here is specific to an effect.
--
-- Sprites face the camera, models don't. Both are drawn with dynamic meshes, one for every image and
-- blending, that are filled again every frame.
EffectPlayer = {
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

    --- Command of the sound system of the original that plays a sound (arguments: place, id).
    PLAY_SOUND = 32,

    --- Height, in scene units, given to the shapes that lie under the floor.
    FLOOR = 0.02,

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

--- Gets the recording of an attack.
--
-- @param attack Attack data.
-- @return The recording, nil if there is none.
function EffectPlayer:find(attack)
    local recorded = Game ~= nil and Game.RecordedEffects or nil
    if recorded == nil or attack == nil or attack.id == nil then return nil end
    -- The attacks of the kernel under 56 are the magic spells, with the number of their effect.
    local data = Game.Attacks ~= nil and Game.Attacks[attack.id] or nil
    if data == nil or attack.id > 55 or data.effect == nil then return nil end
    return recorded.magic[data.effect]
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

--- Gets the position in the scene of what is drawn.
--
-- @param item A sprite or model of a recording.
-- @param extent Size of the target.
-- @return X, Y and Z.
function EffectPlayer:get_position(effect, item, extent)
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
    -- The y of the original goes down, and its z is the y of the scene.
    return ax + x * self.UNIT, ay + z * self.UNIT, az - y * self.UNIT
end

--- Starts an effect on a target.
--
-- @param recording A recording, from EffectPlayer:find.
-- @param on_hit Called when the effect hits the target.
-- @param on_end Called when it ends.
-- @return True if it was started. If not, the functions aren't called.
function EffectPlayer:play(recording, side, index, on_hit, on_end)
    local entity = UiContainer.BattleUi:get_entity(side, index)
    if entity == nil then return false end
    -- What is drawn in every tick.
    local function by_tick(list)
        local ticks = {}
        for _, item in ipairs(list or {}) do
            if ticks[item.tick] == nil then ticks[item.tick] = {} end
            table.insert(ticks[item.tick], item)
        end
        return ticks
    end
    self.active[#self.active + 1] = {
        recording = recording, sprites = by_tick(recording.sprites), models = by_tick(recording.models),
        flashes = by_tick(recording.flashes), entity = entity, model = self:get_model(side, index),
        age = 0, next_sound = 1, anchors = {}, on_hit = on_hit, on_end = on_end,
    }
    return true
end

--- Plays the sounds of an effect up to a tick.
function EffectPlayer:play_sounds(effect, tick)
    local list = effect.recording.sounds
    while list[effect.next_sound] ~= nil and list[effect.next_sound].tick <= tick do
        local sound = list[effect.next_sound]
        effect.next_sound = effect.next_sound + 1
        if sound.command == self.PLAY_SOUND then
            local id = tostring(sound.arguments[2])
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
    -- Added (1 and 3) or mixed with what is behind (0, and 2, which should subtract: there is no
    -- such blending here).
    local mode = (blend == 1 or blend == 3) and 1 or 2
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

--- Gets how to turn what is drawn into the scene.
--
-- @param item A sprite or model of a recording.
-- @param view The camera: position, right and up, each a table with x, y and z.
-- @return A function that gets the position in the scene of a point (x, y, z) of what is drawn.
function EffectPlayer:get_transform(effect, item, view)
    local extent = effect.model ~= nil and effect.model.extent or self.DEFAULT_EXTENT
    local px, py, pz = self:get_position(effect, item, extent)
    -- Moved along the line from the camera.
    local move = (item.depth + (item.depth_extent or 0) * extent) * self.UNIT
    local ax, ay, az = px - view.position[1], py - view.position[2], pz - view.position[3]
    local distance = math.sqrt(ax * ax + ay * ay + az * az)
    if distance > 0 then
        px, py, pz = px + ax / distance * move, py + ay / distance * move, pz + az / distance * move
    end
    local m, per = {}, item.matrix_extent
    for i = 1, 9 do
        m[i] = (item.matrix[i] + (per ~= nil and per[i] or 0) * extent) / self.FULL_SCALE * self.UNIT
    end
    -- The axes of the matrix: of the camera (right, down and forward), or the ones of the scene, where
    -- the y of the original goes down and its z is the y.
    local x_axis, y_axis, z_axis = {1, 0, 0}, {0, 0, -1}, {0, 1, 0}
    if item.facing then
        local r, u = view.right, view.up
        x_axis, y_axis = r, {-u[1], -u[2], -u[3]}
        z_axis = {u[2] * r[3] - u[3] * r[2], u[3] * r[1] - u[1] * r[3], u[1] * r[2] - u[2] * r[1]}
    end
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
    local transform = self:get_transform(effect, draw, view)
    local light, alpha = blending(draw.blend)
    light = light * draw.brightness
    local mesh = recording.meshes[draw.mesh]
    -- The original draws the floor first, and what is under it shows over it (like the cracks of
    -- Quake). Here the floor would hide it: what is all under the floor is put on top of it.
    local under = true
    for _, group in ipairs(mesh) do
        local list = group.vertices
        for at = 1, #list, self.CORNER do
            local _, _, z = transform(list[at], list[at + 1], list[at + 2])
            if z > self.FLOOR then under = false break end
        end
        if not under then break end
    end
    for _, group in ipairs(mesh) do
        local image = group.image ~= nil and recording.images[group.image] or nil
        local batch = self:get_batch(image, draw.blend)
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

--- Puts the colour of a flash over the screen, or removes it.
--
-- @param flash A flash of a recording, nil for none.
function EffectPlayer:show_flash(flash)
    if flash == nil and not self.flashing then return end
    local widget = ui_manager:get_widget("BattleFx.EffectFlash")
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
end

--- Calls the function of the hit, once.
local function hit(effect)
    local on_hit = effect.on_hit
    effect.on_hit = nil
    if on_hit ~= nil then on_hit() end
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
        if tick < recording.ticks then
            for _, sprite in ipairs(effect.sprites[tick] or {}) do self:draw_sprite(effect, sprite, view) end
            for _, model in ipairs(effect.models[tick] or {}) do self:draw_model(effect, model, view) end
            for _, f in ipairs(effect.flashes[tick] or {}) do flash = f end
            alive[#alive + 1] = effect
        else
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

--- Removes every effect, without calling their functions.
function EffectPlayer:clear()
    self.active, self.sounds = {}, {}
    self:show_flash(nil)
    self:remove_meshes()
end
