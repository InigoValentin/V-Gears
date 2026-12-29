if UiContainer == nil then UiContainer = {} end

--- Battle visual effects.
--
-- 3D effects and sprites made from the assets of the original game, floating
-- numbers. Everything is made with the sprites and text areas of the BattleFx screen, moved from
-- here every frame. Positions of the scene are projected to the UI with camera_manager.
UiContainer.BattleFx = {

    --- Size of the pools of the screen. Must match battle_fx.xml.
    SPRITES = 40,
    NUMBERS = 8,

    --- Height, in scene units, above the position of a combatant where effects are shown.
    BODY_HEIGHT = 1.6,

    --- Colours of the floating numbers.
    COLOUR_DAMAGE = {1, 1, 1},
    COLOUR_HEAL = {0.4, 1, 0.5},
    COLOUR_MP = {0.5, 0.7, 1},
    COLOUR_MISS = {0.7, 0.7, 0.7},

    --- Active numbers.
    numbers = {},

    --- Active screen flash.
    flash_state = nil,

    --- Game time of the last update.
    last_time = 0,

    --- Sprite sheets of the original effects: the image (in images/), its size in pixels, the
    -- frame list of the sprite file (Game.EffectSprites, from game/battle/effects/effect_sprites.lua) and
    -- the frames to play, in order.
    SHEETS = {
        -- Small star flare that grows and fades. 4 x 2 frames of 32 pixels.
        sparkle = {image = "battle_fx/common_iyashi01.png", width = 128, height = 128,
                   sprites = "common_iyashi2", frames = {1, 2, 4, 5, 6, 7, 8, 9}},
        -- Big star flare. Frames of 64 pixels.
        flare = {image = "battle_fx/common_iyashi00.png", width = 256, height = 128,
                 sprites = "common_iyashi", frames = {1, 2, 3, 4, 5, 6}},
    },

    --- Active animated sprites, by pool index.
    sprites = {},

    --- Creates an animated sprite, that plays the frames of a sheet over its life.
    --
    -- @param p Table with sheet (name in SHEETS), x, y (UI), size (UI units), life, delay, vx, vy
    -- (UI units per second) and tint (r, g, b).
    spawn_sprite = function(self, p)
        local sheet = self.SHEETS[p.sheet]
        local list = Game.EffectSprites and Game.EffectSprites[sheet.sprites]
        if list == nil then do return end end
        local slot = nil
        for i = 1, self.SPRITES do
            if self.sprites[i] == nil then slot = i break end
        end
        if slot == nil then do return end end
        -- Sprites follow the combatant they were made for, because the camera can move (see
        -- get_position).
        if p.anchor == nil and self.spawn_anchor ~= nil then
            p.anchor = self.spawn_anchor
            p.ax, p.ay = self:project(p.anchor)
        end
        p.slot = slot
        p.sheet_data = sheet
        p.list = list
        p.age = 0
        p.delay = p.delay or 0
        self.sprites[slot] = p
        local widget = ui_manager:get_widget("BattleFx.S" .. tostring(slot))
        widget:set_visible(false)
    end,

    --- Advances the animated sprites.
    update_sprites = function(self, dt)
        for slot, p in pairs(self.sprites) do
            p.age = p.age + dt
            local widget = ui_manager:get_widget("BattleFx.S" .. tostring(slot))
            local u = (p.age - p.delay) / p.life
            if u >= 1 then
                widget:set_visible(false)
                self.sprites[slot] = nil
            elseif u >= 0 then
                local sheet = p.sheet_data
                if not p.started then
                    p.started = true
                    widget:set_image(sheet.image)
                    widget:set_additive(true)
                    local tint = p.tint or {1, 1, 1}
                    widget:set_colour(tint[1], tint[2], tint[3])
                    widget:set_width(0, p.size)
                    widget:set_height(0, p.size)
                    widget:set_visible(true)
                end
                p.x = p.x + (p.vx or 0) * dt
                p.y = p.y + (p.vy or 0) * dt
                local frame = p.list[sheet.frames[math.min(#sheet.frames, math.floor(u * #sheet.frames) + 1)]]
                widget:set_image_region(
                  frame.u / sheet.width, frame.v / sheet.height,
                  (frame.u + frame.w) / sheet.width, (frame.v + frame.h) / sheet.height
                )
                local shift_x, shift_y = 0, 0
                if p.anchor ~= nil and p.ax ~= nil then
                    local nx, ny = self:project(p.anchor)
                    if nx ~= nil then shift_x, shift_y = nx - p.ax, ny - p.ay end
                end
                widget:set_x(0, p.x - p.size / 2 + shift_x)
                widget:set_y(0, p.y - p.size / 2 + shift_y)
                widget:set_alpha(1)
            end
        end
    end,

    --- Removes the animated sprites.
    clear_sprites = function(self)
        for slot, _ in pairs(self.sprites) do ui_manager:get_widget("BattleFx.S" .. tostring(slot)):set_visible(false) end
        self.sprites = {}
    end,

    --- Healing: star flares that pop up around the target and rise.
    heal_sparkles = function(self, x, y, power)
        -- A big flare on the target.
        for i = 1, 2 do
            self:spawn_sprite({sheet = "flare", x = x, y = y - 15, size = 55 + 10 * power, life = 0.7, delay = 0.25 * (i - 1), vy = -25})
        end
        -- Small sparkles around, at different times.
        for i = 1, 12 + 4 * power do
            self:spawn_sprite({
                sheet = "sparkle", x = x + (math.random() - 0.5) * 90, y = y + 20 - math.random() * 70,
                size = 10 + 8 * math.random(), life = 0.5 + 0.3 * math.random(), delay = math.random() * 0.9,
                vy = -30 - 30 * math.random(),
            })
        end
    end,

    --- Size of the effect models relative to the original ones. Must match
    -- BattleManager::ATTACK_SCALE.
    MODEL_UNIT = 0.0032,

    --- Active 3D pieces of the effects, made from the meshes extracted from magic.lgp.
    pieces = {},

    --- False if the meshes of the effects aren't installed, so they aren't asked for again.
    models_available = true,

    --- Creates a 3D piece of an effect.
    --
    -- Meshes are static parts of the original effects. Each effect animates them from the update
    -- function: scale, position and opacity. The mesh stands up with rx = 90, as the original
    -- ones are lying along the Z axis of the model.
    --
    -- @param p Table with mesh (name from game/battle/effects/effects.lua), x, y, z (scene position), life
    -- (seconds), delay (seconds before it appears), blend (Entity.BLEND_*, additive by default),
    -- rx, ry, rz (rotation of the mesh), and update, a function(piece, u, entity) called every
    -- frame with u from 0 to 1 over the life of the piece.
    spawn_piece = function(self, p)
        if not self.models_available then do return end end
        p.age = 0
        p.delay = p.delay or 0
        p.life = p.life or 1
        self.pieces[#self.pieces + 1] = p
    end,

    --- Creates the entity of a piece, when its delay ends.
    start_piece = function(self, p)
        if not self.models_available then return false end
        local name = battle_manager:add_effect_model(p.mesh, p.x, p.y, p.z, 1)
        if name == nil or name == "" then
            -- Not installed. Don't try again with any piece.
            self.models_available = false
            return false
        end
        p.entity_name = name
        p.entity = entity_manager:get_entity(name)
        p.entity:set_blend(p.blend or Entity.BLEND_ADDITIVE)
        p.entity:set_model_rotation(p.rx or 0, p.ry or 0, p.rz or 0)
        p.entity:set_alpha(0)
        return true
    end,

    --- Advances the 3D pieces and removes the finished ones.
    update_pieces = function(self, dt)
        local alive = {}
        for _, p in ipairs(self.pieces) do
            p.age = p.age + dt
            local keep = true
            if p.age >= p.delay then
                if p.entity == nil then keep = self:start_piece(p) end
                if keep then
                    local u = math.min(1, (p.age - p.delay) / p.life)
                    local ok = pcall(p.update, p, u, p.entity)
                    if not ok or u >= 1 then keep = false end
                end
            end
            if keep then alive[#alive + 1] = p
            elseif p.entity_name ~= nil then battle_manager:remove_effect_model(p.entity_name)
            end
        end
        self.pieces = alive
    end,

    --- Removes the 3D pieces.
    clear_pieces = function(self)
        for _, p in ipairs(self.pieces) do
            if p.entity_name ~= nil then battle_manager:remove_effect_model(p.entity_name) end
        end
        self.pieces = {}
    end,

    --- Fades in quickly, stays and fades out, for the opacity of a piece. u goes from 0 to 1.
    fade = function(u, fade_in, fade_out)
        if u < fade_in then return u / fade_in end
        if u > 1 - fade_out then return (1 - u) / fade_out end
        return 1
    end,

    --- Effects with meshes by the element of the attack, for the damage attacks without a recording.
    -- Each one gets the position of the target in the scene and the strength of the spell (1 for the
    -- basic ones).
    MODEL_EFFECTS = {
        -- Fire: columns of flames that grow around the target.
        [0] = function(self, x, y, z, power)
            local count = 5 + math.floor(power * 2)
            for i = 1, count do
                local angle = (i / count) * 2 * math.pi + math.random() * 0.5
                local radius = (i == 1) and 0 or (0.5 + 0.5 * math.random()) * power
                local width = 11 + 5 * power
                local height = 1 + 0.5 * power
                self:spawn_piece({
                    mesh = "magic_faira_" .. tostring((i - 1) % 8 + 1),
                    x = x + math.cos(angle) * radius, y = y + math.sin(angle) * radius, z = z,
                    rx = 90, life = 0.9 + 0.3 * math.random(), delay = 0.05 * i,
                    update = function(piece, u, entity)
                        local grow = math.min(1, u / 0.35)
                        local unit = self.MODEL_UNIT
                        entity:set_scale(
                          width * unit * (0.5 + 0.5 * grow), width * unit * (0.4 + 1.2 * grow) * height,
                          width * unit * (0.5 + 0.5 * grow)
                        )
                        entity:set_alpha(self.fade(u, 0.2, 0.5))
                    end,
                })
            end
        end,

        -- Ice: shards that rise from the ground.
        [1] = function(self, x, y, z, power)
            local count = 4 + math.floor(power * 2)
            for i = 1, count do
                local angle = (i / count) * 2 * math.pi
                local radius = (i == 1) and 0 or (0.3 + 0.5 * math.random()) * power
                local size = 12 + 6 * power * math.random()
                self:spawn_piece({
                    mesh = "magic_freeze_ice_1",
                    x = x + math.cos(angle) * radius, y = y + math.sin(angle) * radius, z = z + 0.2,
                    rx = 0, life = 1.1, delay = 0.06 * i, blend = Entity.BLEND_ADDITIVE,
                    update = function(piece, u, entity)
                        local grow = math.min(1, u / 0.25)
                        local unit = self.MODEL_UNIT
                        entity:set_scale(size * unit * grow, size * unit * grow * 1.6, size * unit * grow)
                        entity:set_alpha(self.fade(u, 0.15, 0.45))
                    end,
                })
            end
        end,

        -- Bolt: a funnel of light that falls on the target.
        [2] = function(self, x, y, z, power)
            local width = 14 + 6 * power
            for i = 1, 3 do
                self:spawn_piece({
                    mesh = "magic_thunder_thund_3",
                    x = x, y = y, z = z + 2.6,
                    rx = 90, life = 0.35, delay = 0.12 * (i - 1),
                    update = function(piece, u, entity)
                        local unit = self.MODEL_UNIT
                        local drop = 1 - math.min(1, u / 0.5)
                        entity:set_position(x, y, z + 0.2 + 2.4 * drop)
                        entity:set_scale(width * unit * (0.6 + 0.8 * u), width * unit * 4, width * unit * (0.6 + 0.8 * u))
                        entity:set_alpha(self.fade(u, 0.1, 0.5))
                    end,
                })
            end
        end,
    },

    --- Effects of specific attacks, by attack id (the position in Game.Attacks), for the spells that
    -- aren't recorded from the original game. They are used before the ones by element. Each one gets
    -- the position of the target in the scene.
    ATTACK_EFFECTS = {
        -- Slow: a pair of needles that fall on the target.
        [20] = function(self, x, y, z)
            for i = 1, 3 do
                self:spawn_piece({
                    mesh = "magic_slou_hari", x = x, y = y, z = z + 1.4, life = 0.7, delay = 0.12 * (i - 1),
                    update = function(piece, u, entity)
                        local drop = 1 - math.min(1, u / 0.5)
                        entity:set_position(x, y, z + 0.3 + 1.1 * drop)
                        entity:set_scale(0.06, 0.06, 0.06)
                        entity:set_alpha(self.fade(u, 0.1, 0.4))
                    end,
                })
            end
        end,
    },

    --- Summons, by attack id. Everything about them comes from their recordings of the original
    -- game (see EffectPlayer:find_summon): when the creature is there, where it moves, the camera,
    -- the effects, the sounds, the hit and the end. Here there is only what the recordings don't
    -- have.
    --
    -- mesh: the creature, in game/battle/models/attacks (chosen by their names).
    -- animations: list of {tick, name, loop}, the animation of the creature that starts at each
    -- tick. Without it, the ones of the model are played one after the other, from the tick the
    -- creature appears (so it is in Ifrit and Ramuh, a guess in the others).
    -- knights: name of the models of the knights, with %02d for the number of each one.
    -- polygon_lift: see EffectPlayer:play_scene.
    SUMMONS = {
        -- Choco/Mog (the moogle riding the chocobo).
        [56] = {
            mesh = "attacks/mogurida",
            -- A guess: it runs until it's moved near the camera and turned (tick 84), where the
            -- other animation starts.
            animations = {{tick = 4, name = "mogurida_00", loop = true}, {tick = 84, name = "mogurida_01"}},
        },
        [57] = {mesh = "attacks/cyvadat"}, -- Shiva
        -- Ifrit. The recorded ground is lifted over the floor, which would hide it.
        [58] = {mesh = "attacks/ifreetda", polygon_lift = {graund = 160}},
        [59] = {mesh = "attacks/lamdat"}, -- Ramuh
        [60] = {mesh = "attacks/titandat"}, -- Titan
        [61] = {mesh = "attacks/odin_zda"}, -- Odin (Zantetsuken)
        [62] = {mesh = "attacks/rivadat"}, -- Leviathan
        [63] = {mesh = "attacks/bahamdat"}, -- Bahamut
        [64] = {mesh = "attacks/kujatada"}, -- Kjata
        [65] = {mesh = "attacks/alexdat"}, -- Alexander
        [66] = {mesh = "attacks/pheonixd"}, -- Phoenix
        [67] = {mesh = "attacks/bahamrda"}, -- Neo Bahamut
        [68] = {mesh = "attacks/hadesdat"}, -- Hades
        [69] = {mesh = "attacks/tupondat"}, -- Typoon
        [70] = {mesh = "attacks/bahamzda"}, -- Bahamut ZERO
        [71] = {knights = "attacks/knight%02d"}, -- Knights of Round
    },

    --- Ticks per second of the original effects. It's the one of the battle, 15 (from forum posts
    -- about the PC version).
    SUMMON_TPS = 15,

    --- Frames per second the animations of the files are made at by the installer.
    ANIMATION_FPS = 30,

    --- Summons being played.
    timelines = {},

    --- True if the attack is a summon that can be shown.
    has_summon = function(self, id)
        if id == nil or self.SUMMONS[id] == nil or not self.models_available then return false end
        return EffectPlayer:find_summon({id = id}) ~= nil
    end,

    --- How far, along the y axis of the scene, the targets of a summon must be from the caster to
    -- say on which side they are.
    SUMMON_SIDE_DISTANCE = 5,

    --- Distance, in original units, from which two positions of consecutive ticks are a cut, and
    -- not a movement.
    SUMMON_CUT = 1500,

    --- Creates the camera of a summon from its recording: tick() advances it a tick and
    -- get(fraction) gives where it is and the point it looks at, between the last two ticks.
    --
    -- @param t The summon being played.
    recorded_camera = function(self, t)
        local ticks = {}
        for _, entry in ipairs(t.recording.camera or {}) do ticks[entry.tick] = entry end
        local fx = self
        local camera = {now = -1, started = false}
        function camera:tick()
            self.now = self.now + 1
            -- The last one stays when the effect stops moving it.
            if ticks[self.now] ~= nil then self.started, self.last = true, ticks[self.now] end
        end
        --- Gets a point of an entry, in units of the original game.
        local function point(entry, name)
            local p = entry[name]
            local y = p[2]
            -- The heights of what follows the creature are from the root of its model.
            if entry[name .. "_follows"] and t.entity ~= nil then
                local _, _, z = t.entity:get_bone_position(0)
                if z ~= nil then y = y - (z - t.origin.z) / fx.MODEL_UNIT end
            end
            return {p[1], y, p[3]}
        end
        function camera:get(fraction)
            local current = ticks[self.now] or self.last
            local previous = ticks[self.now - 1] or current
            local result = {}
            for _, name in ipairs({"position", "look"}) do
                local a, b = point(previous, name), point(current, name)
                local cut = math.abs(b[1] - a[1]) + math.abs(b[2] - a[2]) + math.abs(b[3] - a[3]) > fx.SUMMON_CUT
                local f = cut and 1 or fraction
                result[#result + 1] = {a[1] + (b[1] - a[1]) * f, a[2] + (b[2] - a[2]) * f, a[3] + (b[3] - a[3]) * f}
            end
            return result[1], result[2]
        end
        return camera
    end,

    --- Puts the creature of a summon where it is at a moment.
    update_recorded_creature = function(self, t, tick)
        local now = math.floor(tick)
        local a = t.creature_ticks[now]
        if a == nil then return end
        local b = t.creature_ticks[now + 1] or a
        local p, q = a.position, b.position
        local f = tick - now
        if math.abs(q[1] - p[1]) + math.abs(q[2] - p[2]) + math.abs(q[3] - p[3]) > self.SUMMON_CUT then f = 0 end
        local x, y, z = self:effect_to_scene(t, {
            p[1] + (q[1] - p[1]) * f, p[2] + (q[2] - p[2]) * f, p[3] + (q[3] - p[3]) * f
        })
        t.entity:set_position(x, y, z)
        t.entity:set_rotation(t.rotation + a.yaw * 360 / 4096)
    end,

    --- Plays a summon as recorded from the original game: its creature, camera, effects and
    -- sounds, and the hit when it lands.
    --
    -- @param attack Attack data.
    -- @param side Side of the caster.
    -- @param actor Index of the caster.
    -- @param target_group Side of the targets.
    -- @param targets List of indices of the targets.
    -- @param on_hit Function called when the hit lands.
    -- @param on_done Function called when the summon ends.
    play_summon = function(self, attack, side, actor, target_group, targets, on_hit, on_done)
        local recording = EffectPlayer:find_summon(attack)
        local creature = recording.creature or {}
        local t = {
            age = 0, def = self.SUMMONS[attack.id], recording = recording, on_hit = on_hit, on_done = on_done,
            hit_done = false, total = recording.ticks, hit = recording.hits[1] or recording.ticks,
            -- The creature is there in these ticks, if there is one.
            appear = creature[1] ~= nil and creature[1].tick or recording.ticks,
            leave = creature[1] ~= nil and creature[#creature].tick + 1 or recording.ticks,
            creature_ticks = {}, knights = {},
        }
        for _, entry in ipairs(creature) do t.creature_ticks[entry.tick] = entry end
        -- The summons happen in the middle of the battlefield, whoever calls them: along its
        -- center line (x = 0, as the sides face each other along the y axis). From the caster only
        -- the side is taken.
        local caster = UiContainer.BattleUi:get_entity(side, actor)
        local cx, cy, cz = 0, 0, 0
        if caster ~= nil then cx, cy, cz = caster:get_position() end
        local ty, count = 0, 0
        for _, index in ipairs(targets) do
            local entity = UiContainer.BattleUi:get_entity(target_group, index)
            if entity ~= nil then
                local _, y = entity:get_position()
                ty, count = ty + y, count + 1
            end
        end
        if count > 0 then ty = ty / count else ty = cy end
        -- Toward the targets. The party looks at the negative side, but not in back attacks. When
        -- the targets aren't clearly on a side (side and pincer attacks), the usual one is taken.
        local forward = side == Battle.TargetGroup.PARTY and -1 or 1
        if math.abs(ty - cy) > self.SUMMON_SIDE_DISTANCE then forward = ty > cy and 1 or -1 end
        -- The origin of the recordings is where the targets are, and their z goes toward them.
        t.origin = {x = 0, y = ty, z = cz}
        t.f = {x = 0, y = forward}
        -- To the right of someone looking toward the targets (with the Z axis up).
        t.lateral = {x = forward, y = 0}
        -- Faces the targets, as the party members do.
        t.rotation = forward < 0 and 0 or 180
        t.camera = self:recorded_camera(t)
        t.camera_tick = 0
        EffectPlayer:play_scene(recording, self:summon_scene(t))
        self.timelines[#self.timelines + 1] = t
    end,

    --- Where the recorded effect of a summon happens (see EffectPlayer:play_scene).
    --
    -- @param t The summon being played.
    summon_scene = function(self, t)
        return {
            origin = {t.origin.x, t.origin.y, t.origin.z}, forward = {t.f.x, t.f.y},
            lateral = {t.lateral.x, t.lateral.y}, unit = self.MODEL_UNIT, lift = t.def.polygon_lift,
            get_bone = function(bone)
                if t.entity == nil then return nil end
                local bx, by, bz = t.entity:get_bone_position(bone)
                -- All zeros if there is no such bone.
                if bx == nil or (bx == 0 and by == 0 and bz == 0) then return nil end
                return bx, by, bz
            end,
        }
    end,

    --- Creates the entity of the creature of a summon.
    start_creature = function(self, t)
        local name = battle_manager:add_effect_model(t.def.mesh, t.origin.x, t.origin.y, t.origin.z, 1)
        if name == nil or name == "" then return end
        t.entity_name = name
        t.entity = entity_manager:get_entity(name)
        t.entity:set_rotation(t.rotation)
        t.entity:set_blend(Entity.BLEND_ALPHA)
        t.entity:set_alpha(0)
        -- The animation has one frame per tick of the effect.
        t.entity:set_animation_speed(self.SUMMON_TPS / self.ANIMATION_FPS)
        t.animation_index = 0
        t.animations = t.def.animations or self:model_animations(t.entity, t.def.mesh, t.appear)
    end,

    --- Gets the animations of a model, to play one after the other from a tick.
    --
    -- @return List of {tick, name}.
    model_animations = function(self, entity, mesh, tick)
        local list = {}
        local model = string.match(mesh, "[^/]+$")
        for number = 0, 99 do
            local name = string.format("%s_%02d", model, number)
            local length = entity:get_animation_length(name)
            if length == nil or length <= 0 then break end
            list[#list + 1] = {tick = tick, name = name}
            -- A frame for every tick.
            tick = tick + math.floor(length * self.ANIMATION_FPS + 1.5)
        end
        return list
    end,

    --- Shows the knights of a summon when they appear, each one for the time of its animation.
    update_knights = function(self, t, tick)
        for number, knight in ipairs(t.recording.knights or {}) do
            local shown = t.knights[number]
            if shown == nil and tick >= knight.tick then
                local mesh = string.format(t.def.knights, knight.number)
                shown = {name = battle_manager:add_effect_model(mesh, t.origin.x, t.origin.y, t.origin.z, 1)}
                t.knights[number] = shown
                if shown.name ~= nil and shown.name ~= "" then
                    local entity = entity_manager:get_entity(shown.name)
                    entity:set_rotation(t.rotation)
                    entity:set_animation_speed(self.SUMMON_TPS / self.ANIMATION_FPS)
                    local animations = self:model_animations(entity, mesh, knight.tick)
                    if animations[1] ~= nil then
                        entity:play_animation_stop(animations[1].name)
                        shown.leave = knight.tick
                          + math.floor(entity:get_animation_length(animations[1].name) * self.ANIMATION_FPS + 1.5)
                    end
                end
            end
            if shown ~= nil and shown.leave ~= nil and tick >= shown.leave then
                battle_manager:remove_effect_model(shown.name)
                shown.name, shown.leave = nil, nil
            end
        end
    end,

    --- Removes the knights that are shown.
    remove_knights = function(self, t)
        for _, shown in pairs(t.knights or {}) do
            if shown.leave ~= nil then battle_manager:remove_effect_model(shown.name) end
        end
        t.knights = {}
    end,

    --- Starts the animations of the creature whose tick has come.
    update_animations_of_creature = function(self, t, tick)
        local animations = t.animations or {}
        while t.animation_index < #animations and tick >= animations[t.animation_index + 1].tick do
            t.animation_index = t.animation_index + 1
            local animation = animations[t.animation_index]
            if animation.loop then
                -- An animation is played once, and then the default one, over and over.
                t.entity:set_default_animation(animation.name)
                t.entity:play_animation(animation.name)
            else t.entity:play_animation_stop(animation.name)
            end
        end
    end,

    --- Calls a function of an effect and prints the first error it has (once per summon and name),
    -- so a problem isn't silent.
    safe = function(self, t, name, fn, ...)
        local ok, err = pcall(fn, ...)
        if not ok then
            t.reported = t.reported or {}
            if not t.reported[name] then
                t.reported[name] = true
                print("[BattleFx] error in " .. name .. ": " .. tostring(err))
            end
        end
    end,

    --- Converts a point of a recorded summon (units of the original game, y down, z toward the
    -- targets) to the scene.
    effect_to_scene = function(self, t, p)
        local k = self.MODEL_UNIT
        return t.origin.x + (t.f.x * p[3] + t.lateral.x * p[1]) * k,
          t.origin.y + (t.f.y * p[3] + t.lateral.y * p[1]) * k,
          t.origin.z - p[2] * k
    end,

    --- Goes back to the camera of the battle that was in use.
    restore_camera = function(self)
        local index = UiContainer.BattleUi ~= nil and UiContainer.BattleUi.camera_index or 0
        battle_manager:set_camera(index or 0)
    end,

    --- Moves the camera of a summon to where it is at this moment.
    update_camera = function(self, t, tick)
        local target = math.floor(tick)
        while t.camera_tick < target do
            t.camera:tick()
            t.camera_tick = t.camera_tick + 1
        end
        if not t.camera.started then return end
        local cam, look = t.camera:get(tick - target)
        local cx, cy, cz = self:effect_to_scene(t, cam)
        local lx, ly, lz = self:effect_to_scene(t, look)
        battle_manager:set_camera_position(cx, cy, cz, lx, ly, lz)
        t.camera_used = true
    end,

    --- Ticks the party takes to fade out when a summon starts, and to fade in when it ends.
    PARTY_FADE_OUT = 10,
    PARTY_FADE_IN = 12,

    --- Sets how visible the party members (and the weapons they hold) are.
    --
    -- Dead members stay as they are. At full opacity the normal drawing is restored.
    set_party_alpha = function(self, alpha)
        local party = UiContainer.BattleUi.party
        for i = 1, Party.MAX do
            local entity = party[i] ~= nil and UiContainer.BattleUi:get_entity(Battle.TargetGroup.PARTY, i) or nil
            if entity ~= nil then
                if alpha >= 1 or party[i].dead then
                    -- Full opacity first (it only counts while the blend is not the normal one).
                    entity:set_alpha(1)
                    entity:set_blend(Entity.BLEND_NORMAL)
                else
                    entity:set_blend(Entity.BLEND_ALPHA)
                    entity:set_alpha(alpha)
                end
            end
        end
    end,

    --- Advances the summons. The hit and the end are always called, even if the creature couldn't
    -- be shown, so the battle doesn't wait for them. Their effects are played by EffectPlayer.
    update_timelines = function(self, dt)
        local alive = {}
        for _, t in ipairs(self.timelines) do
            t.age = t.age + dt
            local tick = t.age * self.SUMMON_TPS
            -- The party fades out while the summon is on and comes back when it ends.
            if t.party_faded ~= false then
                local fade_in_start = t.total - self.PARTY_FADE_IN
                local alpha
                if tick < fade_in_start then alpha = math.max(0, 1 - tick / self.PARTY_FADE_OUT)
                else alpha = math.min(1, (tick - fade_in_start) / self.PARTY_FADE_IN) end
                local ok, err = pcall(self.set_party_alpha, self, alpha)
                if not ok then print("Party fade failed: " .. tostring(err)) end
                t.party_faded = ok
                if ok then t.party_touched = true end
            end
            -- The creature is there from appear to leave, fading in and out.
            if tick >= t.appear and tick < t.leave then
                if t.entity == nil and not t.creature_failed then
                    self:safe(t, "start", self.start_creature, self, t)
                    if t.entity == nil then t.creature_failed = true end
                end
                if t.entity ~= nil then
                    local fade = math.min(1, (tick - t.appear) / 8, (t.leave - tick) / 8)
                    pcall(function() t.entity:set_alpha(fade) end)
                    self:safe(t, "animations", self.update_animations_of_creature, self, t, tick)
                    self:safe(t, "creature", self.update_recorded_creature, self, t, tick)
                end
            elseif t.entity ~= nil then
                battle_manager:remove_effect_model(t.entity_name)
                t.entity, t.entity_name = nil, nil
            end
            self:safe(t, "camera", self.update_camera, self, t, tick)
            if t.def.knights ~= nil then self:safe(t, "knights", self.update_knights, self, t, tick) end
            if not t.hit_done and tick >= t.hit then
                t.hit_done = true
                t.on_hit()
            end
            if tick >= t.total then
                if t.party_touched then pcall(self.set_party_alpha, self, 1) end
                if not t.hit_done then t.hit_done = true t.on_hit() end
                if t.entity_name ~= nil then battle_manager:remove_effect_model(t.entity_name) end
                pcall(self.remove_knights, self, t)
                if t.camera_used then self:restore_camera() end
                t.on_done()
            else
                alive[#alive + 1] = t
            end
        end
        self.timelines = alive
    end,

    --- Removes the summons in progress, without finishing them.
    clear_timelines = function(self)
        for _, t in ipairs(self.timelines) do
            if t.party_touched then pcall(self.set_party_alpha, self, 1) end
            if t.entity_name ~= nil then battle_manager:remove_effect_model(t.entity_name) end
            pcall(self.remove_knights, self, t)
            if t.camera_used then pcall(self.restore_camera, self) end
        end
        self.timelines = {}
    end,

    --- Strength of a spell for the size of its effect: 1 for the basic one, 2 and 3 for the
    -- upgrades (named like Fire2 and Fire3).
    get_power = function(self, attack)
        local level = tonumber(string.match(attack.name or "", "(%d)%s*$"))
        if level == nil then return 1 end
        return 1 + (level - 1) * 0.5
    end,

    --- Shows the effect of a spell on a target: the one recorded from the original game if there is
    -- one. If not, the ones made from the extracted assets: the one of the attack, or the one of its
    -- element for the damage spells.
    --
    -- @return True if there is an effect for the attack.
    play_model_effect = function(self, attack, side, index, heals)
        if attack == nil or attack.id == nil or attack.id < 0 then do return false end end
        if self.SUMMONS[attack.id] ~= nil then return false end
        local recording = EffectPlayer:find(attack)
        if recording ~= nil then
            -- The limits started with their action.
            if recording.once then return true end
            -- The ones that hit late are already playing when the hit lands (see play_recorded).
            if self.recorded_targets[side .. ":" .. index] == recording then return true end
            return EffectPlayer:play(recording, side, index)
        end
        local effect = self.ATTACK_EFFECTS[attack.id]
        if effect == nil and not heals and (attack.damage.formula or 0) == 2
          and attack.elements ~= nil and #attack.elements > 0 then
            effect = self.MODEL_EFFECTS[attack.elements[1]]
        end
        if effect == nil or not self.models_available then return false end
        local entity = UiContainer.BattleUi:get_entity(side, index)
        if entity == nil then return false end
        local x, y, z = entity:get_position()
        effect(self, x, y, z, self:get_power(attack))
        return true
    end,

    --- Targets with a recorded effect started before the hit, and the recording.
    recorded_targets = {},

    --- Gets the recorded effect of an attack that has to start before the damage, nil if it has none:
    -- the ones that hit after they start, the ones that go from the caster to the target and the limits.
    get_late_recording = function(self, attack)
        local recording = EffectPlayer:find(attack)
        if recording == nil or ((recording.hits[1] or 0) <= 0 and recording.distance == nil) then return nil end
        return recording
    end,

    --- Moves the effects of the limit being played to where its user is.
    follow_limit = function(self, x, y)
        EffectPlayer:follow_caster(x, y)
    end,

    --- Limits whose effect forms at the weapon of their user (Big Shot and Mindblow), and where their recordings
    -- have it along z. This is set by hand: ff7.exe places it from the root of the body.
    WEAPON_LIMITS = {[135] = 2820, [137] = 2820},

    --- Gets the body of a caster for an effect, nil if unknown.
    get_caster_body = function(self, source)
        local ui = UiContainer.BattleUi
        local entity = source ~= nil and ui:get_entity(source.side, source.index) or nil
        if entity == nil then return nil end
        local body = {entity = entity, model = EffectPlayer:get_model(source.side, source.index)}
        local along = self.WEAPON_LIMITS[source.attack_id or -1]
        if along ~= nil and source.side == Battle.TargetGroup.PARTY then
            body.bone = ui.WEAPON_BONES[string.sub(ui:get_model_name(source.side, source.index), 1, 2)]
            body.along = along
        end
        return body
    end,

    --- Plays a recorded effect on the targets.
    --
    -- @param on_hit Called when it hits.
    -- @param on_end Called when it has finished.
    -- @param source The caster, a table with side, index, attack_id and, if it isn't where its entity is,
    -- position (x and y). Its on_second is called at the second hit of the recording, if it has one.
    play_recorded = function(self, recording, target_group, targets, on_hit, on_end, source)
        local caster = source ~= nil and UiContainer.BattleUi:get_entity(source.side, source.index) or nil
        local home = source ~= nil and source.position or nil
        if caster ~= nil and home ~= nil then
            caster = {get_position = function() return home.x, home.y, home.z end}
        end
        local hit, ended, count = false, false, 0
        local function land()
            if not hit then hit = true on_hit() end
        end
        local second = source ~= nil and source.on_second or nil
        local function land_second()
            local call = second
            second = nil
            if call ~= nil then call() end
        end
        local function finish()
            count = count - 1
            if count > 0 or ended then return end
            ended = true
            for _, index in ipairs(targets or {}) do self.recorded_targets[target_group .. ":" .. index] = nil end
            on_end()
        end
        local body = self:get_caster_body(source)
        for _, index in ipairs(targets or {}) do
            local from = caster
            -- A limit on the side of its user is placed as if the user were in front of the target.
            local target = UiContainer.BattleUi:get_entity(target_group, index)
            if recording.once and target ~= nil and source ~= nil and source.side == target_group then
                local x, y, z = target:get_position()
                local ahead = (target_group == Battle.TargetGroup.PARTY and -1 or 1) * recording.distance * EffectPlayer.UNIT
                from = {get_position = function() return x, y + ahead, z end}
            end
            -- A user that isn't where the effect comes from doesn't move it.
            local own = from == caster and body or nil
            if EffectPlayer:play(recording, target_group, index, land, finish, from, own, land_second) then
                count = count + 1
                self.recorded_targets[target_group .. ":" .. index] = recording
            end
        end
        if count == 0 then
            land()
            finish()
        end
    end,

    --- Models of the thrown things (the shuriken of the effects of magic.lgp).
    THROW_MESH = "common_shuriken01",
    THROW_TIME = 0.9,
    THROW_SIZE = 14,

    --- A thing flies from the thrower to the targets, spinning.
    --
    -- @param on_hit Called when it arrives to the first target.
    -- @param on_end Called when it has finished.
    play_throw = function(self, side, actor, target_group, targets, mesh, delay, on_hit, on_end)
        local from = UiContainer.BattleUi:get_entity(side, actor)
        local list = {}
        for _, index in ipairs(targets or {}) do
            local to = UiContainer.BattleUi:get_entity(target_group, index)
            if to ~= nil then list[#list + 1] = to end
        end
        if from == nil or #list == 0 or not self.models_available then
            on_hit()
            on_end()
            return
        end
        local x0, y0, z0 = from:get_position()
        z0 = z0 + 1.2
        local hit, arrived = false, 0
        -- Weapons are models of the characters, bigger than the ones of the effects.
        local is_weapon = mesh ~= nil and string.find(mesh, "characters/", 1, true) ~= nil
        -- One thing flies to each target.
        for _, to in ipairs(list) do
            local x1, y1, z1 = to:get_position()
            z1 = z1 + 1.0
            local landed = false
            self:spawn_piece({
                mesh = mesh or self.THROW_MESH, x = x0, y = y0, z = z0, blend = Entity.BLEND_NORMAL, rx = 90,
                life = self.THROW_TIME, delay = delay or 0,
                update = function(piece, u, entity)
                    -- A small arc.
                    local arc = math.sin(u * math.pi) * 0.6
                    entity:set_position(x0 + (x1 - x0) * u, y0 + (y1 - y0) * u, z0 + (z1 - z0) * u + arc)
                    local size = is_weapon and 0.0039 or self.THROW_SIZE * self.MODEL_UNIT
                    entity:set_scale(size, size, size)
                    -- It flies straight, without spinning.
                    if is_weapon then entity:set_model_rotation(0, 0, 0)
                    else entity:set_model_rotation(90, 90, 0) end
                    entity:set_alpha(1)
                    if u >= 1 and not landed then
                        landed = true
                        -- The hit lands when the first one arrives, it ends with the last.
                        if not hit then hit = true on_hit() end
                        arrived = arrived + 1
                        if arrived == #list then on_end() end
                    end
                end,
            })
        end
    end,

    --- Shows the effects screen and clears everything.
    show = function(self)
        self:clear()
        self.last_time = timer:get_game_time_total()
        ui_manager:get_widget("BattleFx"):set_visible(true)
    end,

    --- Hides the effects screen.
    hide = function(self)
        self:clear()
        ui_manager:get_widget("BattleFx"):set_visible(false)
    end,

    --- Auras around the caster, the light tubes that appear while a character casts.
    --
    -- The original code (ff7.exe, 0x5c01a0) has four kinds, drawn by three functions of 15 ticks
    -- that use the models JO_P01 to JO_P03: quarter cylinders (4 of them make a tube) of radius 10
    -- and height 20 (11 and a flare for JO_P01). The colours are not in the code, they were told by
    -- looking at the original game: spells green, enemy skills pink, limits yellow and orange,
    -- summons yellow and red with sparkles.
    AURA_TPS = 15,
    AURA_TICKS = 15,
    --- Size of a model unit of the aura models, in scene units (a guess).
    AURA_UNIT = 0.06,
    AURA_SEGMENTS = 16,
    --- Extra factor for the radius only (the height keeps AURA_UNIT).
    AURA_RADIUS = 2,
    --- Layers that start one after another, and ticks between them.
    AURA_LAYERS = 4,
    AURA_LAYER_GAP = 3,
    AURAS = {
        -- Spells: JO_P02, grows and pulses.
        [0] = {texture = "battle_fx/common_jo_b02.png", tint = {1, 1, 1}, radius = 10, base = 10, height = 20},
        -- Limits: JO_P01, a flare that is narrow at the bottom.
        [1] = {texture = "battle_fx/common_jo_b03.png", tint = {1, 1, 1}, radius = 10, base = 4.5, height = 28.5},
        -- Enemy skills: JO_P03, shrinks toward the caster.
        [2] = {texture = "battle_fx/common_jo_b04.png", tint = {1, 1, 1}, radius = 10, base = 10, height = 20},
        -- Summons: JO_P02 with sparkles.
        [3] = {texture = "battle_fx/common_jo_b03.png", tint = {1, 0.55, 0.45}, radius = 10, base = 10, height = 20},
    },
    --- Sound of each kind (ids of audio/sounds, from the opcodes of ff7.exe: E6 13, E0 36, A4 496,
    -- A5 489, played by 0x430ca2).
    AURA_SOUNDS = {[0] = "13", [1] = "36", [2] = "496", [3] = "489"},
    auras = {},

    --- Gets the aura kind of an action: 0 spells, 1 limits, 2 enemy skills, 3 summons.
    aura_kind = function(self, action, summon)
        if summon then return 3 end
        local command = Game.Commands ~= nil and Game.Commands[action.command or -1] or nil
        local name = command ~= nil and string.lower(command.name or "") or ""
        if string.find(name, "e.skill", 1, true) then return 2 end
        if string.find(name, "limit", 1, true) then return 1 end
        return 0
    end,

    --- Starts the aura of a combatant that is casting.
    start_aura = function(self, kind, side, index)
        local def = self.AURAS[kind]
        if def == nil then do return end end
        pcall(function() audio_manager:play_sound(self.AURA_SOUNDS[kind]) end)
        for layer = 0, self.AURA_LAYERS - 1 do
            local name = battle_manager:create_dynamic_mesh(def.texture or "", 1)
            if name ~= nil and name ~= "" then
                self.auras[#self.auras + 1] = {
                    kind = kind, def = def, name = name, side = side, index = index, tick = -1,
                    age = -layer * self.AURA_LAYER_GAP / self.AURA_TPS,
                }
            end
        end
    end,

    --- Builds the tube of an aura for a tick.
    draw_aura = function(self, a, tick)
        local def = a.def
        local entity = UiContainer.BattleUi:get_entity(a.side, a.index)
        if entity == nil then do return end end
        local cx, cy, cz = entity:get_position()
        local c = tick
        local radius_scale, height_scale
        if a.kind == 2 then
            -- Closes in on the caster (the original counts down from 14).
            radius_scale = 0.4 + (14 - c) / 14 * 1.6
            height_scale = 1 + math.sin((14 - c) * 128 / 4096 * 2 * math.pi)
        else
            -- Comes out of the body and expands.
            radius_scale = 0.4 + c / 14 * 1.6
            height_scale = 1 + math.sin(c * 128 / 4096 * 2 * math.pi)
        end
        -- Fades in at the start and out at the end.
        local alpha = math.min(1, (c + 1) / 4) * math.min(1, (self.AURA_TICKS - c) / 5)
        local unit = self.AURA_UNIT
        local r_top = def.radius * radius_scale * unit * self.AURA_RADIUS
        local r_base = def.base * radius_scale * unit * self.AURA_RADIUS
        local h = def.height * height_scale * unit
        local n = self.AURA_SEGMENTS
        local out, k = {}, 0
        local tint = def.tint
        -- The models map the whole texture over each quarter of the tube, bright part at the bottom.
        local function vertex(angle, r, z, u, v)
            out[k + 1], out[k + 2], out[k + 3] = cx + r * math.cos(angle), cy + r * math.sin(angle), cz + z
            out[k + 4], out[k + 5] = u, v
            out[k + 6], out[k + 7], out[k + 8], out[k + 9] = tint[1] * alpha, tint[2] * alpha, tint[3] * alpha, 1
            k = k + 9
        end
        for i = 0, n - 1 do
            local a0 = i / n * 2 * math.pi + c * 0.3
            local a1 = (i + 1) / n * 2 * math.pi + c * 0.3
            local u0, u1 = 0.016 + 0.953 * (i % 4) / 4, 0.016 + 0.953 * (i % 4 + 1) / 4
            -- Both sides of every strip, the tube is seen from inside and outside.
            for _, pass in ipairs({1, 2}) do
                local p0, p1, q0, q1 = a0, a1, u0, u1
                if pass == 2 then p0, p1, q0, q1 = a1, a0, u1, u0 end
                vertex(p0, r_base, 0, q0, 0.992)
                vertex(p1, r_base, 0, q1, 0.992)
                vertex(p0, r_top, h, q0, 0.008)
                vertex(p1, r_base, 0, q1, 0.992)
                vertex(p1, r_top, h, q1, 0.008)
                vertex(p0, r_top, h, q0, 0.008)
            end
        end
        battle_manager:set_dynamic_mesh(a.name, out)
    end,

    --- Advances the auras.
    update_auras = function(self, dt)
        local alive = {}
        for _, a in ipairs(self.auras) do
            a.age = a.age + dt
            local tick = math.floor(a.age * self.AURA_TPS)
            if tick < 0 then
                alive[#alive + 1] = a
            elseif tick >= self.AURA_TICKS then
                battle_manager:remove_dynamic_mesh(a.name)
            else
                if tick ~= a.tick then
                    a.tick = tick
                    pcall(self.draw_aura, self, a, tick)
                    -- Summons: sparkles around the caster (SUMMON.SPT in the original).
                    if a.kind == 3 and a.age < 0.3 then
                        local x, y = self:get_position(a.side, a.index, 0.6)
                        if x ~= nil then
                            for _ = 1, 2 do
                                self:spawn_sprite({
                                    sheet = "sparkle", x = x + (math.random() - 0.5) * 60, y = y + (math.random() - 0.3) * 50,
                                    size = 14 + 10 * math.random(), life = 0.5, vy = -30,
                                    tint = math.random() < 0.5 and {1, 0.3, 0.15} or {1, 0.9, 0.3},
                                })
                            end
                        end
                    end
                end
                alive[#alive + 1] = a
            end
        end
        self.auras = alive
    end,

    --- Removes the auras.
    clear_auras = function(self)
        for _, a in ipairs(self.auras) do battle_manager:remove_dynamic_mesh(a.name) end
        self.auras = {}
    end,

    --- Removes every effect.
    clear = function(self)
        EffectPlayer:clear()
        DeathEffect:clear()
        self.recorded_targets = {}
        self:clear_auras()
        self:clear_timelines()
        self:clear_pieces()
        self:clear_sprites()
        for _, number in pairs(self.numbers) do ui_manager:get_widget("BattleFx.N" .. tostring(number.index)):set_visible(false) end
        ui_manager:get_widget("BattleFx.Flash"):set_visible(false)
        self.numbers = {}
        self.flash_state = nil
    end,

    --- Gets the position of a combatant in the UI.
    --
    -- @param side Battle.TargetGroup.PARTY or ENEMIES.
    -- @param index Index of the combatant.
    -- @param height Height above the combatant, in scene units.
    -- @return X and Y in UI units, nil if the combatant has no entity.
    get_position = function(self, side, index, height)
        local entity = UiContainer.BattleUi:get_entity(side, index)
        if entity == nil then return nil end
        local x, y, z = entity:get_position()
        local ux, uy = camera_manager:project_to_ui(x, y, z + height)
        -- What is made right after this follows the combatant when the camera moves.
        self.spawn_anchor = {side = side, index = index, height = height}
        return ux, uy
    end,

    --- Projects the point of an anchor ({side, index, height}) again, with the camera as it is now.
    project = function(self, anchor)
        local entity = UiContainer.BattleUi:get_entity(anchor.side, anchor.index)
        if entity == nil then return nil end
        local x, y, z = entity:get_position()
        local ux, uy = camera_manager:project_to_ui(x, y, z + anchor.height)
        return ux, uy
    end,

    --- Shows a screen flash that fades out.
    --
    -- @param colour Table with r, g, b.
    -- @param strength Starting alpha.
    -- @param life Seconds it lasts.
    flash = function(self, colour, strength, life)
        self.flash_state = {colour = colour, strength = strength, life = life or 0.35, age = 0}
        local widget = ui_manager:get_widget("BattleFx.Flash")
        widget:set_colour(colour[1], colour[2], colour[3])
        widget:set_alpha(strength)
        widget:set_visible(true)
    end,

    --- Effect of an attack that hits a target: the effects made from the original assets.
    --
    -- @param attack Attack data.
    -- @param result The result of the attack, as in BattleUi.calculate_attack.
    hit = function(self, attack, side, index, result)
        local x, y = self:get_position(side, index, self.BODY_HEIGHT)
        if x == nil then do return end end
        -- The physical attacks only show their impact.
        if self:impact(attack, side, index, result.critical) then return end
        local heals = result.amount < 0
        self:play_model_effect(attack, side, index, heals)
        -- The recorded effects are complete.
        if EffectPlayer:find(attack) ~= nil then return end
        if heals and attack ~= nil and attack.id ~= nil and attack.id >= 0 then
            self:heal_sparkles(x, y, self:get_power(attack))
        end
    end,

    --- Plays a sound of the attacks.
    --
    -- @param number Number of the sound as the original game gives it, from 1 (0 is none). The
    -- installed ones are named from 0.
    play_attack_sound = function(self, number)
        number = tonumber(number)
        if number ~= nil and number > 0 then audio_manager:play_sound(tostring(number - 1)) end
    end,

    --- Shows the impact of a physical attack on a target, with its sound.
    --
    -- The weapons and the attacks of the enemies say which one they have.
    --
    -- @param critical True for a critical hit, that can sound differently.
    -- @return True if the attack has one.
    impact = function(self, attack, side, index, critical)
        local data = attack ~= nil and attack.animation or nil
        local number = data ~= nil and tonumber(data.impact_effect) or nil
        -- The recorded effects are complete.
        if number == nil or EffectPlayer:find(attack) ~= nil then return false end
        local recording = EffectPlayer:find_impact(number)
        if recording == nil or not EffectPlayer:play(recording, side, index) then return false end
        self:play_attack_sound(critical and data.sound_critical or data.sound)
        return true
    end,

    --- Plays the sound of a physical attack that misses, if it has one.
    miss = function(self, attack, side, index)
        local data = attack ~= nil and attack.animation or nil
        if data ~= nil then self:play_attack_sound(data.sound_miss) end
        -- The recorded effects of the spells and the enemy attacks are played even when they miss, only the damage
        -- is not done. The physical attacks only show their impact when they hit.
        if side ~= nil and index ~= nil and attack ~= nil and EffectPlayer:find(attack) ~= nil then
            self:play_model_effect(attack, side, index, false)
        end
    end,

    --- Shows a floating text over a combatant.
    --
    -- @param text The text to show.
    -- @param colour Table with r, g, b.
    text = function(self, side, index, text, colour)
        local x, y = self:get_position(side, index, self.BODY_HEIGHT + 0.6)
        if x == nil then do return end end
        local slot = nil
        for i = 1, self.NUMBERS do
            if self.numbers[i] == nil then slot = i break end
        end
        -- If all are used, take the one that has been there the longest.
        if slot == nil then
            local oldest = 1
            for i = 2, self.NUMBERS do
                if self.numbers[i].age > self.numbers[oldest].age then oldest = i end
            end
            slot = oldest
        end
        -- Spread the numbers of the same target a bit so they don't pile up.
        self.numbers[slot] = {
            index = slot, x = x + (math.random() - 0.5) * 40 - 7 * #text / 2, y = y - 10 * math.random(),
            age = 0, life = 1.1, text = text, colour = colour,
            anchor = self.spawn_anchor, ax = x, ay = y,
        }
        local number = self.numbers[slot]
        local widget = ui_manager:get_widget("BattleFx.N" .. tostring(slot))
        -- The colour is applied when the text is set.
        widget:set_colour(colour[1], colour[2], colour[3])
        widget:set_alpha(1)
        widget:set_text(text)
        widget:set_x(0, number.x)
        widget:set_y(0, number.y)
        widget:set_visible(true)
    end,

    --- Shows the HP or MP lost or recovered by a combatant.
    --
    -- @param amount Positive for damage, negative for recovery.
    -- @param mp True if it's MP.
    number = function(self, side, index, amount, mp)
        local colour = self.COLOUR_DAMAGE
        if amount < 0 then colour = self.COLOUR_HEAL end
        if mp then colour = self.COLOUR_MP end
        self:text(side, index, tostring(math.abs(amount)), colour)
    end,

    --- Advances the effects.
    --
    -- @param now Game time.
    update = function(self, now)
        local dt = math.max(0, math.min(0.1, now - self.last_time))
        self.last_time = now
        self:update_timelines(dt)
        self:update_pieces(dt)
        self:update_sprites(dt)
        self:update_auras(dt)
        EffectPlayer:update(dt)
        DeathEffect:update(dt)
        for i, n in pairs(self.numbers) do
            n.age = n.age + dt
            local widget = ui_manager:get_widget("BattleFx.N" .. tostring(i))
            if n.age >= n.life then
                widget:set_visible(false)
                self.numbers[i] = nil
            else
                -- Rise, and fade out in the last part. Text colour is baked when it's set, so the
                -- text is set again with the new alpha.
                local alpha = math.min(1, (n.life - n.age) / (n.life * 0.4))
                widget:set_colour(n.colour[1], n.colour[2], n.colour[3])
                widget:set_alpha(alpha)
                widget:set_text(n.text)
                local shift_x, shift_y = 0, 0
                if n.anchor ~= nil then
                    local nx, ny = self:project(n.anchor)
                    if nx ~= nil then shift_x, shift_y = nx - n.ax, ny - n.ay end
                end
                widget:set_x(0, n.x + shift_x)
                widget:set_y(0, n.y - 45 * (n.age / n.life) + shift_y)
            end
        end
        local f = self.flash_state
        if f ~= nil then
            f.age = f.age + dt
            local widget = ui_manager:get_widget("BattleFx.Flash")
            if f.age >= f.life then
                widget:set_visible(false)
                self.flash_state = nil
            else
                widget:set_alpha(f.strength * (1 - f.age / f.life))
            end
        end
    end,
}
