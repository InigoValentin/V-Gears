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

#include <stdexcept>
#include <boost/test/unit_test.hpp>
#include "installer/formats/HighwayData.h"

namespace{

    void Write16(std::vector<u8>& data, const unsigned int value){
        data.push_back(value & 0xFF);
        data.push_back(value >> 8 & 0xFF);
    }

    void Write32(std::vector<u8>& data, const unsigned int value){
        Write16(data, value & 0xFFFF);
        Write16(data, value >> 16);
    }

    /**
     * Data with the blocks 15, 17, 29 and 31, the story and the arcade the same but for the end.
     */
    void MakeData(std::vector<u8>& addresses, std::vector<u8>& data){
        std::vector<unsigned int> offsets(36, 0);
        for (const unsigned int block : {15u, 29u}){
            offsets[block] = data.size();
            // An entry of the road, with its width in the fifth number.
            for (const unsigned int value : {0u, 100u, 0u, 0u, 900u, 0u}) Write16(data, value);
            offsets[block + 1] = data.size();
            offsets[block + 2] = data.size();
            Write32(data, 1);
            Write32(data, 10);
            Write32(data, 1500);
            Write32(data, 8);
            if (block == 15){
                Write32(data, 1600);
                Write32(data, 14);
            }
            Write32(data, block == 15 ? 1900 : 1850);
            Write32(data, 20);
            Write32(data, 0xFFFF);
            Write32(data, 0);
        }
        for (const unsigned int offset : offsets) Write32(addresses, 0x80120000 + offset);
    }
}

BOOST_AUTO_TEST_CASE(HighwayDataReadsTheTimesAndTheRoad){
    std::vector<u8> addresses;
    std::vector<u8> data;
    MakeData(addresses, data);
    const HighwayData::Data result = HighwayData::Read(addresses, data, 30);
    BOOST_CHECK_EQUAL(result.story.duration, 1930);
    BOOST_CHECK_EQUAL(result.arcade.duration, 1880);
    BOOST_CHECK_EQUAL(result.story.enemies_leave, 1530);
    BOOST_CHECK_EQUAL(result.story.road_width, 900);
    BOOST_CHECK_EQUAL(result.story.motor_ball, 1630);
    BOOST_CHECK_EQUAL(result.arcade.motor_ball, 0);
    HighwayExe::Tables exe;
    exe.rules["sword_reach"] = 12;
    exe.models.push_back({"abcd", {"efgh", "ijkl"}});
    const std::string lua = HighwayData::ToLua(result, exe);
    BOOST_CHECK_NE(
      lua.find("story = {duration = 1930, enemies_leave = 1530, motor_ball = 1630, road_width = 900,"),
      std::string::npos
    );
    BOOST_CHECK_NE(lua.find("sword_reach = 12,"), std::string::npos);
    BOOST_CHECK_NE(lua.find("{name = \"abcd\", animations = {\"efgh\", \"ijkl\"}},"), std::string::npos);
}

namespace{

    /** A block of patterns: their number, their lengths, their offsets and their steps. */
    void WritePatterns(std::vector<u8>& data, const std::vector<std::vector<u8>>& patterns, const size_t step){
        const size_t start = data.size();
        data.push_back(patterns.size());
        for (const std::vector<u8>& pattern : patterns) data.push_back(pattern.size());
        size_t offset = 1 + patterns.size() * 3;
        for (const std::vector<u8>& pattern : patterns){
            Write16(data, offset);
            offset += pattern.size() * step;
        }
        BOOST_REQUIRE_EQUAL(data.size() - start, 1 + patterns.size() * 3);
        for (const std::vector<u8>& pattern : patterns){
            for (const u8 value : pattern){
                data.push_back(value);
                for (size_t i = 1; i < step; ++ i) data.push_back(0xEE);
            }
        }
    }

    /** Data with the blocks of the track of the story. */
    void MakeTrack(std::vector<u8>& addresses, std::vector<u8>& data){
        std::vector<unsigned int> offsets(36, 0);
        for (unsigned int block = 4; block <= 17; ++ block){
            offsets[block] = data.size();
            if (block == 4) WritePatterns(data, {{0}, {7, 0, 8}}, 3);
            else if (block == 5){
                // The second pattern twice: pattern, repeats, x, height, flags and angle.
                for (const unsigned int value : {1u, 2u, 0xFF9Cu, 50u, 1u, 1024u}) Write16(data, value);
                // Then nothing but the height of the road is kept.
                for (const unsigned int value : {0u, 1u, 0u, 0u, 2u, 0u}) Write16(data, value);
            }
            else if (block == 15){
                data.push_back(2);
                data.push_back(30);
                for (const unsigned int value : {100u, 0xFF00u, 40u, 900u, 1u}) Write16(data, value);
            }
            else if (block == 16) WritePatterns(data, {{3}, {4, 5}}, 1);
            else if (block == 17){
                for (const unsigned int value : {5u, 10u, 6u, 3u, 9u, 26u, 0xFFFFu, 0u}) Write32(data, value);
            }
        }
        offsets[18] = data.size();
        for (const unsigned int offset : offsets) Write32(addresses, 0x80120000 + offset);
    }
}

BOOST_AUTO_TEST_CASE(HighwayDataReadsTheCameraAndTheEnding){
    std::vector<unsigned int> offsets(36, 0);
    std::vector<u8> data;
    offsets[15] = offsets[29] = data.size();
    for (const unsigned int value : {0u, 100u, 0u, 0u, 900u, 0u}) Write16(data, value);
    offsets[17] = offsets[31] = data.size();
    // Events: the opening path, a roadside view, back to the chase, taking Cloud aside and the ending.
    for (const unsigned int value : {2u, 18u, 40u, 5u, 50u, 6u, 60u, 28u, 70u, 20u, 72u, 21u, 0xFFFFu, 0u})
        Write32(data, value);
    offsets[32] = data.size();
    // Two paths, of one and two frames, and eight empty ones.
    for (const unsigned int value : {1u, 2u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u}) Write32(data, value);
    offsets[33] = data.size();
    for (const unsigned int value : {500u, 508u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u}) Write32(data, value);
    offsets[34] = data.size();
    for (const unsigned int value : {1u, 2u, 3u, 0u, 0xFFFFu, 5u, 6u, 0u, 7u, 8u, 9u, 0u}) Write16(data, value);
    std::vector<u8> addresses;
    for (const unsigned int offset : offsets) Write32(addresses, 0x80120000 + offset);

    HighwayData::Data result = HighwayData::Read(addresses, data, 30);
    BOOST_CHECK_EQUAL(result.story.ending, 100);
    BOOST_CHECK_EQUAL(result.story.duration, 102);
    BOOST_CHECK_EQUAL(result.story.steer, 90);
    BOOST_REQUIRE_EQUAL(result.story.cameras.size(), 3u);
    BOOST_CHECK_EQUAL(result.story.cameras[0].time, 32);
    BOOST_CHECK_EQUAL(result.story.cameras[0].kind, HighwayData::CameraEvent::INTRO);
    BOOST_CHECK_EQUAL(result.story.cameras[1].kind, HighwayData::CameraEvent::ROADSIDE_FAR);
    BOOST_CHECK_EQUAL(result.story.cameras[2].kind, HighwayData::CameraEvent::CHASE);

    result.paths = HighwayData::ReadPaths(addresses, data);
    BOOST_REQUIRE_EQUAL(result.paths.size(), 10u);
    BOOST_CHECK(result.paths[0] == HighwayData::Path({1, 2, 3}));
    BOOST_CHECK(result.paths[1] == HighwayData::Path({-1, 5, 6, 7, 8, 9}));
    BOOST_CHECK(result.paths[2].empty());
    HighwayExe::Tables exe;
    exe.camera_fov = 40;
    const std::string lua = HighwayData::ToLua(result, exe);
    BOOST_CHECK_NE(lua.find("ending = 100, steer = 90,"), std::string::npos);
    BOOST_CHECK_NE(lua.find("cameras = {{32, 1}, {70, 2}, {80, 0}},"), std::string::npos);
    BOOST_CHECK_NE(lua.find("camera_fov = 40,"), std::string::npos);
    BOOST_CHECK_NE(lua.find("{-1, 5, 6, 7, 8, 9},"), std::string::npos);
}

BOOST_AUTO_TEST_CASE(HighwayDataReadsTheTrack){
    std::vector<u8> addresses;
    std::vector<u8> data;
    MakeTrack(addresses, data);
    const HighwayData::Track track = HighwayData::ReadTrack(addresses, data, false, 100, 30);

    BOOST_REQUIRE_EQUAL(track.road.size(), 1u);
    BOOST_CHECK_EQUAL(track.road[0].turn, 2);
    BOOST_CHECK_EQUAL(track.road[0].radius, 30);
    BOOST_CHECK_EQUAL(track.road[0].length, 100);
    BOOST_CHECK_EQUAL(track.road[0].bank, -256);
    BOOST_CHECK_EQUAL(track.road[0].pitch, 40);
    BOOST_CHECK_EQUAL(track.road[0].width, 900);
    BOOST_CHECK_EQUAL(track.road[0].surface, 1);
    BOOST_REQUIRE_EQUAL(track.surfaces.size(), 2u);
    BOOST_CHECK(track.surfaces[1] == std::vector<int>({4, 5}));

    // Units 0 and 2 of the pattern have a piece, both times, and the unit after keeps the height.
    BOOST_REQUIRE_EQUAL(track.pieces.size(), 5u);
    const int units[] = {0, 2, 3, 5, 6};
    const int pieces[] = {7, 8, 7, 8, 0};
    for (size_t i = 0; i < 5; ++ i){
        BOOST_CHECK_EQUAL(track.pieces[i].unit, units[i]);
        BOOST_CHECK_EQUAL(track.pieces[i].piece, pieces[i]);
        BOOST_CHECK_EQUAL(track.pieces[i].stream, 0);
    }
    BOOST_CHECK_EQUAL(track.pieces[0].x, -100);
    BOOST_CHECK_EQUAL(track.pieces[0].height, 50);
    BOOST_CHECK_EQUAL(track.pieces[0].flags, 1);
    BOOST_CHECK_EQUAL(track.pieces[0].yaw, 1024);

    // Only the events of the background.
    BOOST_REQUIRE_EQUAL(track.switches.size(), 2u);
    BOOST_CHECK_EQUAL(track.switches[0].time, 35);
    BOOST_CHECK_EQUAL(track.switches[0].layer, 0);
    BOOST_CHECK(track.switches[0].on);
    BOOST_CHECK_EQUAL(track.switches[1].layer, 3);
    BOOST_CHECK(!track.switches[1].on);
}

BOOST_AUTO_TEST_CASE(HighwayDataStopsTheSceneryAtTheUnitsAskedFor){
    std::vector<u8> addresses;
    std::vector<u8> data;
    MakeTrack(addresses, data);
    BOOST_CHECK_EQUAL(HighwayData::ReadTrack(addresses, data, false, 3, 30).pieces.size(), 2u);
}

BOOST_AUTO_TEST_CASE(HighwayDataRejectsShortData){
    BOOST_CHECK_THROW(HighwayData::Read({}, {}, 30), std::runtime_error);
}
