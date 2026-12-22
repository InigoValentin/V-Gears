-- The disk of the game (DSKCG): it is remembered, and the movie player is told, as it chooses the version of the movies
-- that differ between disks. system.lua needs the whole engine to load, so the function is taken from its text.

local function disk_env(with_player)
    local f = assert(io.open(SCRIPTS .. "/core/system.lua", "r"))
    local text = f:read("*a")
    f:close()
    local env = setmetatable({}, {__index = _G})
    env.told = nil
    if with_player then env.movie_player = {set_disk = function(_, disk) env.told = disk end} end
    local source = text:match("\nDisk = 1\n.-\nset_disk = function%(.-\nend\n")
    assert(source, "can't find set_disk")
    local chunk = assert(loadstring(source))
    setfenv(chunk, env)
    chunk()
    return env
end

test("the game starts in the first disk", function()
    eq(disk_env(true).Disk, 1)
end)

test("changing the disk is remembered and told to the movie player", function()
    local env = disk_env(true)
    env.set_disk(3)
    eq(env.Disk, 3)
    eq(env.told, 3)
end)

test("the disk can be changed without a movie player", function()
    local env = disk_env(false)
    env.set_disk(2)
    eq(env.Disk, 2)
end)
