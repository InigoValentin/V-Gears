-- Settings of the world map that are meant to be edited.

local BLOCK = 8182 / 4096 -- units of a mesh block (a map block is 2 of them)
-- From ff7.exe (0x744c08): the player moves a fixed number of game units each frame, 2 times a value that depends on
-- what is being moved, and a mesh is 8192 game units. The world map runs at 30 frames per second. This is the
-- value in world units per second for a step of 1 game unit each frame.
local UNIT = BLOCK / 8192 * 30

--- Movement speeds, in world units per second.
-- A name that is removed uses the default of the module (walking 0.9, the vehicles twice that).
-- The values are the steps of the exe, in game units for each frame: walking 60, Chocobo 120, Buggy 90,
-- Tiny Bronco 120, Highwind 240 and the submarine 60 (the Highwind and the submarine are the same path of the exe,
-- but they were not checked apart from it).
local speed = {
    walk = 60 * UNIT,
    chocobo = 120 * UNIT,
    buggy = 90 * UNIT,
    tiny_bronco = 120 * UNIT,
    -- The Highwind and the submarine (in WM2 and when diving) when they move forward.
    highwind = 240 * UNIT,
    submarine = 60 * UNIT,
    -- The Midgar Zolom moves 100 units each frame in the exe (faster than walking, slower than a Chocobo).
    zolom = 100 * UNIT,
}

--- How far the model of the player (walking, Chocobo, Buggy and Tiny Bronco) goes under the ground on a terrain, in game
-- units (4096 for each world unit). ff7.exe (0x758495) uses 192 in the forest and the jungle and 64 in the swamp and
-- the river crossings, but the model of the player is scaled by eye here, so these are one and a half times that.
local lowering = {
    forest = 288,
    jungle = 288,
    swamp = 96,
    river_crossing = 96,
}

WorldMapSettings = {
    speed = speed,
    lowering = lowering,

    --- World units per second for each point of SetActiveEntityMovespeed in the scenes of the Warship
    -- (the Warship sails at 10 to 40 in them). From ff7.exe: a mesh is 8192 units and the ship moves
    -- speed / 8192 of a mesh each frame, which is this value with 30 frames per second (a unit of 30 / 4096).
    scene_speed_unit = 30 / 4096,
    --- The Diamond Weapon walks less than its script says: when its counter (the word 912) reaches `at`, which is
    -- when the splash of its trail ends, `frames` are added to it, so it stops 1 second (30 frames) after that and
    -- not after 350 frames (11.7 s). Tested by hand: with the 4036 frames of the script it goes further than the
    -- user remembers. Set frames to 0 for the script's.
    diamond_walk_skip = {at = 3686, frames = 320},
    --- Frames of the scene scripts for each second. The distance does not depend on it (it is for each frame, in
    -- the exe), only how long the waits and the movement take. 15 is what the user remembers of the original.
    scene_fps = 30,

    --- The fog of the overworld, of the colour of the horizon of the sky: the distances from the camera, in
    -- world units, where it begins and where it hides everything. A mesh of the map is 2 units, and the world
    -- is repeated up to 24 units away at least, so a longer one shows its far end. finish 0 for no fog.
    fog = {start = 8, finish = 24},

    --- Camera: distance to the vehicle (world units) and angle over the ground (degrees), by vehicle. The ones
    -- that are not here use the views of ff7.exe, with its lens (WorldmapConstants.h): the high view, 2.44 units
    -- away and 48.2 degrees over the ground, the low one, 1.71 units and 21.8 degrees (L2 and R2 change between
    -- them), and the one of the Highwind, 0.98 units with a wider lens and an angle that depends on its height.
    -- The names are walk, chocobo, buggy, tiny_bronco, highwind, submarine (the one that floats in WM0),
    -- submarine_underwater (the submarine in WM2) and scene.
    camera = {
        -- The entity of a scripted scene (the Warship).
        scene = {distance = 1.25, pitch = 25},
    },

    --- Music of the world map (the logic is in world_music.lua). Numbers are the tracks of game/audio/music.
    -- The tracks and the rules are the ones of ff7.exe (its tables are at 0x95EC58, with the numbers one
    -- more than the files).
    music = {
        -- On foot, and with the vehicles that have no music of their own (Buggy, Tiny Bronco, submarine).
        default = 12, -- ta, the theme of the world map
        -- It replaces the default one from this value of the story counter (ReadWord(0)), the Meteor.
        late = 70, -- kita
        late_from_story = 1000,

        chocobo = 50, -- cinco
        -- The Highwind (WM0), except while Cloud is not in the party (cloud_away).
        highwind = 46, -- hiku
        cloud_away = function()
            return ReadWord(0) >= 1000 and ReadWord(0) < 1200
        end,

        -- WM2 (underwater) and WM3 (snow): one track that never changes.
        underwater = 84, -- sea
        snow = 76, -- snow

        -- The tracks that the scripts of the world ask for (SetWorldMusic), by their number: while one
        -- is on, the vehicles don't change the music.
        script = {
            [6] = 69, -- aseri2, while the Diamond Weapon is around
            [7] = 71, -- sid2, before the last visit to Midgar
        },
    },
}
