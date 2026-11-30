--- Shapes of the battle effects, drawn with dynamic meshes: one for every texture and blending, that
-- are filled again every frame (see EffectPlayer).
EffectSpriteBatch = {}
EffectSpriteBatch.__index = EffectSpriteBatch

--- Creates a batch of quads that share a texture.
--
-- @param texture Name of the image.
-- @param width Width of the texture of the original game, in pixels.
-- @param height Height of the texture.
-- @param blend 1 for additive, 2 for alpha blending, 3 for subtractive, 0 for opaque.
function EffectSpriteBatch.new(texture, width, height, blend)
    local name = battle_manager:create_dynamic_mesh(texture, blend or 1)
    if name == nil or name == "" then return nil end
    local self = setmetatable({}, EffectSpriteBatch)
    self.name, self.width, self.height = name, width, height
    self.list, self.count = {}, 0
    return self
end

--- Adds a quad.
--
-- @param c1 Corner of the top left, a table with x, y, z in the scene.
-- @param c2 Top right, c3 bottom left and c4 bottom right.
-- @param u0 Position in the texture (pixels): left, v0 top, u1 right and v1 bottom.
-- @param colour Table with r, g, b, a (0 to 1).
function EffectSpriteBatch:add_quad(c1, c2, c3, c4, u0, v0, u1, v1, colour)
    local list, n = self.list, self.count
    local w, h = self.width, self.height
    local function vertex(c, u, v)
        list[n + 1], list[n + 2], list[n + 3] = c[1], c[2], c[3]
        list[n + 4], list[n + 5] = u / w, v / h
        list[n + 6], list[n + 7], list[n + 8], list[n + 9] = colour[1], colour[2], colour[3], colour[4]
        n = n + 9
    end
    vertex(c1, u0, v0) vertex(c2, u1, v0) vertex(c3, u0, v1)
    vertex(c2, u1, v0) vertex(c4, u1, v1) vertex(c3, u0, v1)
    self.count = n
end

--- Adds a corner of a triangle: three of them make one.
--
-- @param x Position in the scene, with y and z.
-- @param u Position in the texture, from 0 to 1, with v.
-- @param r Colour, with g, b and a (0 to 1).
function EffectSpriteBatch:add_vertex(x, y, z, u, v, r, g, b, a)
    local list, n = self.list, self.count
    list[n + 1], list[n + 2], list[n + 3] = x, y, z
    list[n + 4], list[n + 5] = u, v
    list[n + 6], list[n + 7], list[n + 8], list[n + 9] = r, g, b, a
    self.count = n + 9
end

--- Shows the quads added since the last time, and starts again.
function EffectSpriteBatch:flush()
    -- The list can have vertices of a previous frame at the end.
    for i = self.count + 1, #self.list do self.list[i] = nil end
    battle_manager:set_dynamic_mesh(self.name, self.list)
    self.count = 0
end

--- Removes the mesh of the batch.
function EffectSpriteBatch:remove()
    if self.name ~= nil then battle_manager:remove_dynamic_mesh(self.name) end
    self.name = nil
end
