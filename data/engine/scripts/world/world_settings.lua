-- Settings of the world map that are meant to be edited.

local BLOCK = 8182 / 4096 -- units of a mesh block (a map block is 2 of them)
local BASE = BLOCK * 0.45 -- the speed that the game has by default for walking

--- Movement speeds, in world units per second (about 0.9 is the default walking speed).
-- A name that is removed uses the default of the module (walking 0.9, the vehicles twice that).
local speed = {
    walk = BASE,
    chocobo = BASE * 1.5,
    buggy = BASE * 1.2,
    tiny_bronco = BASE * 1.2,
    -- The Highwind and the submarine (in WM2 and when diving) when they move forward.
    highwind = BASE * 2,
    submarine = BASE * 1.2,
    -- The Midgar Zolom: faster than walking, slower than a Chocobo.
    zolom = BASE * 1.25,
}

-- The camera that the module had: 2.7 units from the vehicle, 33.7 degrees over the ground (the offset
-- 1.5 up and 2.25 back). It is the distance that was good for the fastest vehicle.
local DISTANCE = 2.0
local PITCH = 33.7
-- A bit more parallel to the ground, for the vehicles that fly.
local FLIGHT_PITCH = 20
WorldMapSettings = {
    speed = speed,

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

    --- Camera: distance to the vehicle (world units) and angle over the ground (degrees), by vehicle.
    -- submarine_underwater is the submarine in WM2 and submarine the one that floats in WM0.
    camera = {
        walk = {distance = 1.35, pitch = PITCH},
        chocobo = {distance = DISTANCE, pitch = PITCH},
        buggy = {distance = DISTANCE, pitch = PITCH},
        tiny_bronco = {distance = DISTANCE, pitch = PITCH},
        highwind = {distance = DISTANCE, pitch = FLIGHT_PITCH},
        submarine = {distance = DISTANCE, pitch = PITCH},
        submarine_underwater = {distance = DISTANCE, pitch = FLIGHT_PITCH},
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
