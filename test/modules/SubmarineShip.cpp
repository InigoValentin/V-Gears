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

#include <boost/test/unit_test.hpp>
#include "modules/minigame/SubmarineShip.h"

using namespace VGears;

namespace{

    /** Numbers like the ones of the game, made up for the test. */
    SubmarineShip::Settings MakeSettings(){
        SubmarineShip::Settings settings;
        for (int i = 0; i < 19; ++ i) settings.speeds.push_back(i - 9);
        for (size_t table = 0; table < 4; ++ table)
            for (int i = -16; i <= 16; ++ i) settings.responses[table].push_back(i * 2);
        settings.constants = {
            {"gear_max", 17}, {"gear_min", 1}, {"depth_step", 4096}, {"depth_limit", 0x400000}, {"pitch_step", 4},
            {"yaw_step", 8}, {"pitch_limit", 1008}, {"yaw_limit", 2048}, {"yaw_wrap", 4096}, {"control_limit", -16},
            {"pitch_recovery", 16}, {"world_limit", 0x800000}, {"floor_shift", 6}, {"surface", 0},
            {"speed_factor", 4096}, {"speed_shift", 4}, {"start_x", -27}, {"start_depth", 8}, {"start_z", 3}, {"start_pitch", 0},
            {"start_yaw", 512}, {"start_roll", 0}
        };
        return settings;
    }

    /** A sea of digit 7 everywhere. */
    int DeepSea(int, int){return 7;}

    SubmarineShip MakeShip(){
        SubmarineShip ship;
        BOOST_REQUIRE(ship.SetUp(MakeSettings()));
        ship.Start(0, 100, 0);
        return ship;
    }
}

BOOST_AUTO_TEST_CASE(SubmarineShipNeedsAllTheNumbers){
    SubmarineShip ship;
    SubmarineShip::Settings settings = MakeSettings();
    settings.constants.erase("pitch_limit");
    BOOST_CHECK(!ship.SetUp(settings));
    BOOST_CHECK(ship.SetUp(MakeSettings()));
}

BOOST_AUTO_TEST_CASE(SubmarineShipChangesGearWhileTheButtonIsHeld){
    SubmarineShip ship = MakeShip();
    BOOST_CHECK_EQUAL(ship.GetGear(), 9);
    for (int i = 0; i < 3; ++ i) ship.Step(SubmarineShip::TRIANGLE, DeepSea);
    BOOST_CHECK_EQUAL(ship.GetGear(), 12);
    // Past the last gear, the extra speed of the end, that is lost when the button is released.
    for (int i = 0; i < 10; ++ i) ship.Step(SubmarineShip::TRIANGLE, DeepSea);
    BOOST_CHECK_EQUAL(ship.GetGear(), 18);
    ship.Step(0, DeepSea);
    BOOST_CHECK_EQUAL(ship.GetGear(), 17);
    for (int i = 0; i < 30; ++ i) ship.Step(SubmarineShip::CROSS, DeepSea);
    BOOST_CHECK_EQUAL(ship.GetGear(), 0);
}

BOOST_AUTO_TEST_CASE(SubmarineShipMovesAheadAlongItsYaw){
    SubmarineShip ship = MakeShip();
    for (int i = 0; i < 8; ++ i) ship.Step(SubmarineShip::TRIANGLE, DeepSea);
    // The last frame with the button was the extra speed; without it, the last gear.
    BOOST_REQUIRE_EQUAL(ship.GetGear(), 18);
    const int start = ship.GetPosition()[2];
    ship.Step(0, DeepSea);
    BOOST_REQUIRE_EQUAL(ship.GetGear(), 17);
    // Gear 17 is the speed 8 in this table, and the direction at yaw 0 is +z.
    BOOST_CHECK_EQUAL(ship.GetPosition()[2] - start, 8 * 256);
    BOOST_CHECK_EQUAL(ship.GetPosition()[0], 0);
    // A quarter of a turn to the right goes along +x.
    SubmarineShip turned = MakeShip();
    for (int i = 0; i < 128; ++ i) turned.Step(SubmarineShip::RIGHT, DeepSea);
    BOOST_CHECK_EQUAL(turned.GetAngles()[1], 1024);
}

BOOST_AUTO_TEST_CASE(SubmarineShipStartsAtTheRecordAndScalesTheSpeeds){
    SubmarineShip ship = MakeShip();
    ship.StartAtRecord();
    // The record has cells of 64 units and the angles as they are.
    BOOST_CHECK_EQUAL(ship.GetPosition()[0], -27 * 64 * 4096);
    BOOST_CHECK_EQUAL(ship.GetPosition()[1], 8 * 64 * 4096);
    BOOST_CHECK_EQUAL(ship.GetPosition()[2], 3 * 64 * 4096);
    BOOST_CHECK_EQUAL(ship.GetAngles()[1], 512);
    // The factor 4096 over 16 scales the speeds by 256, and the negative ones round towards zero.
    SubmarineShip::Settings settings = MakeSettings();
    settings.constants["speed_factor"] = 12288;
    SubmarineShip scaled;
    BOOST_REQUIRE(scaled.SetUp(settings));
    BOOST_CHECK_EQUAL(scaled.Constant("speed_factor"), 12288);
}

BOOST_AUTO_TEST_CASE(SubmarineShipStopsAtTheFloor){
    SubmarineShip ship;
    BOOST_REQUIRE(ship.SetUp(MakeSettings()));
    // The floor is 64 units deep, and the ship is at 63.
    ship.Start(0, 63, 0);
    const auto shallow = [](int, int){return 1;};
    for (int i = 0; i < 40; ++ i) ship.Step(SubmarineShip::L2, shallow);
    BOOST_CHECK_LT(ship.GetPosition()[1], 64 * 4096);
    // The depth is kept above the surface as well.
    for (int i = 0; i < 200; ++ i) ship.Step(SubmarineShip::L1, shallow);
    BOOST_CHECK_EQUAL(ship.GetPosition()[1], 0);
}

BOOST_AUTO_TEST_CASE(SubmarineShipDoesNotLeaveTheMap){
    SubmarineShip ship = MakeShip();
    ship.Start(0, 100, 2040);
    for (int i = 0; i < 8; ++ i) ship.Step(SubmarineShip::TRIANGLE, DeepSea);
    for (int i = 0; i < 100; ++ i) ship.Step(0, DeepSea);
    // Turned to +z, it ends at the limit in z, and not past it.
    BOOST_CHECK_LE(ship.GetPosition()[2], 0x800000);
    BOOST_CHECK(ship.IsBlocked());
}

BOOST_AUTO_TEST_CASE(SubmarineShipFindsTheCellOfAPosition){
    // The centre of the map is the cell 32, 32; the rows go against z.
    BOOST_CHECK_EQUAL(SubmarineShip::Cell(0, 0)[0], 32);
    BOOST_CHECK_EQUAL(SubmarineShip::Cell(0, 0)[1], 32);
    BOOST_CHECK_EQUAL(SubmarineShip::Cell(-2040 * 4096, 2040 * 4096)[0], 0);
    BOOST_CHECK_EQUAL(SubmarineShip::Cell(-2040 * 4096, 2040 * 4096)[1], 0);
}
