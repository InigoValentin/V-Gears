--- How the enemies disappear when they die, as ff7.exe does it (0x425800).
--
-- Every enemy model says which way it dies (death in its _camera.lua file). The enemy turns into a
-- red shape that is added to what is behind and fades out, and some of them also move:
--  * 0: only fades (most of them, 0x5bbc94).
--  * 1: the parts spin while it rises (machines, 0x5bbea1).
--  * 2: it gets wider and flatter (0x5bc18f).
--  * 3: the parts spin around the vertical axis (0x5bb9f2).
--  * 17 and 18: bosses shake and fade slowly, with two white flashes (0x5bc3fc).
-- The others (16: the Turks, the Weapons...) have no effect.
DeathEffect = {
    --- Ticks per second.
    RATE = 15,

    --- Scene units per unit of the original game, which is also the scale of the enemy models.
    UNIT = 1 / 255,

    --- What each type does. ticks is the number of ticks with a model, sound the one it starts with,
    -- red the colour at the start and fade what it loses each tick (0 to 255), twist which angles of
    -- the bones turn.
    TYPES = {
        [0] = {ticks = 14, sound = "21", red = 248, fade = 16},
        [1] = {ticks = 14, sound = "21", red = 248, fade = 16, twist = {1, 1, 1}, rise = true},
        [2] = {ticks = 14, sound = "21", red = 248, fade = 16, squash = true},
        [3] = {ticks = 14, sound = "21", red = 248, fade = 16, twist = {0, 1, 0}},
        [17] = {ticks = 63, sound = "447", red = 255, fade = 4, boss = true},
        [18] = {ticks = 63, sound = "447", red = 255, fade = 4, boss = true},
    },

    --- Degrees the bones turn each tick.
    TWIST = 22.5,

    --- Units the rising ones go up in each tick (the table at 0x8f41f6, read backwards).
    RISE = {100, 110, 120, 130, 130, 140, 140, 140, 150, 150, 150, 160, 160, 160},

    --- How far to each side the bosses shake, in units.
    SHAKE = 64,

    --- Ticks in which the bosses flash the screen.
    FLASHES = {[1] = true, [7] = true},

    --- The enemies dying, by their index.
    active = {},
}

--- Starts the death of an enemy. When it ends the enemy is hidden.
--
-- @param index Index of the enemy.
-- @param kind Type of death, as the model says.
-- @param on_done Called when it ends, or nil.
-- @return False if there is nothing to show: on_done isn't called then.
function DeathEffect:start(index, kind, on_done)
    local data = self.TYPES[kind]
    local entity = UiContainer.BattleUi:get_entity(Battle.TargetGroup.ENEMIES, index)
    if data == nil or entity == nil then return false end
    self:cancel(index)
    local x, y, z = entity:get_position()
    local death = {index = index, data = data, entity = entity, x = x, y = y, z = z, age = 0, tick = 0, on_done = on_done}
    self.active[index] = death
    entity:set_blend(Entity.BLEND_ADDITIVE)
    audio_manager:play_sound(data.sound)
    self:apply(death, 1)
    return true
end

--- Shows a tick of a death (the first one is 1).
function DeathEffect:apply(death, tick)
    local data, entity = death.data, death.entity
    -- Ticks can be skipped, their flashes can't.
    for t = death.tick + 1, tick do
        if data.boss and self.FLASHES[t] then UiContainer.BattleFx:flash({1, 1, 1}, 250 / 255, 1 / self.RATE) end
    end
    death.tick = tick
    entity:set_tint(math.max(0, data.red - data.fade * tick) / 255, 0, 0)
    if data.twist ~= nil then
        local angle = self.TWIST * tick
        entity:twist_bones(angle * data.twist[1], angle * data.twist[2], angle * data.twist[3])
    end
    if data.rise then
        local height = 0
        for t = 1, tick do height = height + (self.RISE[t] or 0) end
        entity:set_position(death.x, death.y, death.z + height * self.UNIT)
    end
    if data.squash then
        -- The vertical axis of the battle models is Y.
        local wide, high = (1 + tick / 16) * self.UNIT, (1 - tick / 16) * self.UNIT
        entity:set_scale(wide, high, wide)
    end
    if data.boss then
        -- Along the depth of the battlefield, to one side in the odd ticks and to the other in the even.
        local side = (tick % 2 == 1) and -1 or 1
        entity:set_position(death.x, death.y + side * self.SHAKE * self.UNIT, death.z)
    end
end

--- Puts the model of a death back as it was.
function DeathEffect:restore(death)
    death.entity:reset_look()
    death.entity:set_scale(self.UNIT, self.UNIT, self.UNIT)
    death.entity:set_position(death.x, death.y, death.z)
end

--- Stops the death of an enemy, if it's dying, and leaves its model as it was.
function DeathEffect:cancel(index)
    local death = self.active[index]
    if death == nil then return end
    self.active[index] = nil
    self:restore(death)
    if death.on_done ~= nil then death.on_done() end
end

--- Advances the deaths.
function DeathEffect:update(dt)
    local ended = {}
    for index, death in pairs(self.active) do
        death.age = death.age + dt
        local tick = math.floor(death.age * self.RATE) + 1
        if tick > death.data.ticks then table.insert(ended, index)
        elseif tick > death.tick then self:apply(death, tick)
        end
    end
    for _, index in ipairs(ended) do
        -- Hidden before the model is restored, so it isn't seen again.
        battle_manager:set_enemy_visible(index - 1, false)
        self:cancel(index)
    end
end

--- Forgets every death, when the battle and its models are gone.
function DeathEffect:clear()
    self.active = {}
end
