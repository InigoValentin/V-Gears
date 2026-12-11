-- The snowboard minigame (minigame/snowboard.lua). The module only records what it is given.

local function load(refuse_blocks)
    local env = sandbox({"minigame/snowboard.lua"})
    local calls = {blocks = 0, tracks = {}, cleared = 0}
    env.snowboard_module = {
        clear = function(self) calls.cleared = calls.cleared + 1 end,
        add_block = function(self, header, points, colours, triangles)
            calls.blocks = calls.blocks + 1
            return not refuse_blocks
        end,
        add_track = function(self, previous, next_1, next_2, blocks, positions, yaws, scenery)
            table.insert(calls.tracks, {previous, next_1, next_2, #blocks})
            return true
        end,
        set_poles = function(self, model, points) calls.poles = {model, #points} end,
    }
    env.SnowboardData = {pole_points = {7, 13, 21}}
    return env, calls
end

local COURSE = {
    pole = 231,
    blocks = {{header = {3, 48, 0, 0}, points = {}, colours = {}, triangles = {}}},
    tracks = {
        {previous = -1, next = {1, 2}, blocks = {0, 0}, positions = {}, yaws = {}, scenery = {}},
        {previous = 0, next = {0, 0}, blocks = {0}, positions = {}, yaws = {}, scenery = {}},
    },
}

test("a course is given to the module with its tracks, forks and poles", function()
    local env, calls = load(false)
    eq(env.Snowboard.set_up_course(COURSE), true)
    eq(calls.cleared, 1)
    eq(calls.blocks, 1)
    eq(#calls.tracks, 2)
    eq(calls.tracks[1][1], -1)
    eq(calls.tracks[1][2], 1)
    eq(calls.tracks[1][3], 2)
    eq(calls.tracks[1][4], 2)
    eq(calls.poles[1], 231)
    eq(calls.poles[2], 3)
end)

test("a course the module refuses is not set up", function()
    local env, calls = load(true)
    eq(env.Snowboard.set_up_course(COURSE), false)
    eq(#calls.tracks, 0)
end)

test("the ride data of the blocks and tracks is given when the data has it", function()
    local env, calls = load(false)
    local ride_blocks, ride_tracks = {}, {}
    env.snowboard_module.set_block_ride = function(self, block, measures, ground)
        table.insert(ride_blocks, {block, #measures, #ground})
        return true
    end
    env.snowboard_module.set_track_ride = function(self, track, flags, closed)
        table.insert(ride_tracks, {track, #flags, closed})
        return true
    end
    local course = {
        pole = 231,
        blocks = {{header = {0, 0, 0, 0}, points = {}, colours = {}, triangles = {}, measures = {1, 2}, ground = {3}}},
        tracks = {
            {previous = -1, next = {0, 0}, blocks = {0}, positions = {}, yaws = {}, scenery = {}, flags = {0x80}},
        },
    }
    eq(env.Snowboard.set_up_course(course), true)
    eq(#ride_blocks, 1)
    eq(ride_blocks[1][1], 0)
    eq(ride_blocks[1][2], 2)
    eq(ride_blocks[1][3], 1)
    eq(#ride_tracks, 1)
    eq(ride_tracks[1][1], 0)
    eq(ride_tracks[1][2], 1)
    eq(ride_tracks[1][3], false)
end)

test("the ride is set up only when the data has the rider", function()
    local env, calls = load(false)
    local constants, rider = {}, nil
    env.snowboard_module.set_ride_constant = function(self, name, value) constants[name] = value end
    env.snowboard_module.set_ride_tables = function(self, ride) end
    env.snowboard_module.set_rider = function(self, data, recorded)
        rider = {data, recorded}
        return true
    end
    -- Data installed by an older version has no ride.
    eq(env.Snowboard.set_up_ride(1), false)
    env.SnowboardData.ride = {constants = {gravity = 4096}, riders = {{name = "first"}}}
    env.SnowboardRiders = {{parts = 2}}
    eq(env.Snowboard.set_up_ride(2), false)
    eq(rider, nil)
    eq(env.Snowboard.set_up_ride(1), true)
    eq(constants.gravity, 4096)
    eq(rider[1].name, "first")
    eq(rider[2].parts, 2)
end)
