/*
 * Copyright (C) 2026 The V-Gears Team
 *
 * This file is part of V-Gears
 *
 * V-Gears is free software: you can redistribute it and/or modify it under
 * terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.0 (GPLv3) of the License.
 *
 * V-Gears is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#pragma once

#include <string>
#include <vector>
#include "common/TypeDefine.h"
#include "installer/formats/HighwayExe.h"

/**
 * The data of the motorbike chase: aaaa.adr and baaa.bin of high-us.lgp.
 *
 * aaaa.adr is a table with the addresses that each block of baaa.bin had in the memory of the PSX. Blocks
 * 15 (story) and 29 (arcade) are the curves and width of the road, and blocks 17 and 31 their event
 * timelines. All the times are units of road. The enemies are not in the data: ff7.exe brings them at
 * random. The numbers of its rules, its models and the names of the scenery are in ff7.exe, see HighwayExe.
 */
namespace HighwayData{

    /** A change of the camera of the timeline. */
    struct CameraEvent{
        enum Kind{CHASE, INTRO, ROADSIDE_FAR, ROADSIDE_NEAR};

        /** Units of road gone by. */
        int time = 0;
        Kind kind = CHASE;
    };

    /** A recorded path of the camera or of a vehicle: three numbers per frame, x, y and z. */
    typedef std::vector<int> Path;

    /** One of the two versions of the chase. */
    struct Chase{
        /** Units of road the chase lasts. */
        int duration = 0;
        /** Units of road after which the enemies leave. */
        int enemies_leave = 0;
        /** Units of road after which the Motor Ball shows up, 0 if it doesn't. */
        int motor_ball = 0;
        /** Width of the road where it starts, which in the game's data never changes. */
        int road_width = 0;
        /** Units of road after which the ending starts, 0 if it has none. */
        int ending = 0;
        /** Units of road after which Cloud is taken to a side of the road, 0 if he never is. */
        int steer = 0;
        std::vector<CameraEvent> cameras;
    };

    /** A stretch of road, see modules/minigame/HighwayRoad.h. */
    struct Stretch{
        int turn = 0;
        int radius = 0;
        int length = 0;
        int bank = 0;
        int pitch = 0;
        int width = 0;
        int surface = 0;
    };

    /** A piece of scenery next to the road. */
    struct Piece{
        /** Unit of road it is next to. */
        int unit = 0;
        /** Which of the lists of scenery it is from: from the seventh on, they bank and slope with the road. */
        int stream = 0;
        /** Number of the piece, 0 to only keep the height of the road for the pieces after it. */
        int piece = 0;
        /** Offset to the right of the middle of the road. */
        int x = 0;
        /** Height over the road. */
        int height = 0;
        int flags = 0;
        /** Angle it is turned. */
        int yaw = 0;
    };

    /** A layer of the background that is shown or hidden. */
    struct Switch{
        /** Units of road gone by. */
        int time = 0;
        /** 0 skyline, 1 clouds, 2 pillars, 3 sky. */
        int layer = 0;
        bool on = false;
    };

    /** The road of one of the versions. */
    struct Track{
        std::vector<Stretch> road;
        /** Textures of the asphalt that repeat along a stretch, one per unit. */
        std::vector<std::vector<int>> surfaces;
        std::vector<Piece> pieces;
        std::vector<Switch> switches;
    };

    struct Data{
        Chase story;
        Chase arcade;
        Track story_track;
        Track arcade_track;
        std::vector<Path> paths;
    };

    /**
     * Reads the data.
     *
     * @param[in] addresses Contents of aaaa.adr.
     * @param[in] data Contents of baaa.bin.
     * @param[in] timeline_delay Units of road gone by after their time that ff7.exe runs the events, which
     * may be negative.
     * @return The two versions of the chase.
     * @throws std::runtime_error If the data is too short or doesn't have the blocks.
     */
    Data Read(
      const std::vector<u8>& addresses, const std::vector<u8>& data, const int timeline_delay
    );

    /**
     * Reads the recorded paths: block 32 says how many frames each one has, block 33 where each one starts in
     * block 34.
     *
     * @throws std::runtime_error If the data is too short or doesn't have the blocks.
     */
    std::vector<Path> ReadPaths(const std::vector<u8>& addresses, const std::vector<u8>& data);

    /**
     * Reads the road, the scenery and the background of one of the versions.
     *
     * Blocks 4 and 18 are the patterns of scenery, 5 to 14 and 19 to 28 its ten lists, 15 and 29 the road and
     * 16 and 30 the patterns of asphalt.
     *
     * @param[in] addresses Contents of aaaa.adr.
     * @param[in] data Contents of baaa.bin.
     * @param[in] arcade True for the arcade version.
     * @param[in] units Units of road to put the scenery on.
     * @param[in] timeline_delay Units of road after their time that ff7.exe runs the events.
     * @throws std::runtime_error If the data is too short or doesn't have the blocks.
     */
    Track ReadTrack(
      const std::vector<u8>& addresses, const std::vector<u8>& data, const bool arcade, const int units,
      const int timeline_delay
    );

    /**
     * Writes the data, and what is taken from ff7.exe, as the Lua table HighwayData.
     */
    std::string ToLua(const Data& data, const HighwayExe::Tables& exe);
}
