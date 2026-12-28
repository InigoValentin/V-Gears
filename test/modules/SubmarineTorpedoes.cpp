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
#include "modules/minigame/SubmarineTorpedoes.h"

using namespace VGears;

namespace{
    /** The ship, 128 units deep (a cell and a half more than the surface). */
    const std::array<int, 3> ORIGIN{0, 128 * 4096, 0};
    const std::array<int, 3> RIGHT{4096, 0, 0};
    const std::array<int, 3> UP{0, -4096, 0};

    SubmarineTorpedoes MakeTorpedoes(){
        SubmarineTorpedoes torpedoes;
        torpedoes.SetUp({16, 4, 96, 49152});
        return torpedoes;
    }

    /** A sea that is deep everywhere. */
    int DeepFloor(const int, const int){return 0x300000;}

    /** An enemy that doesn't move, at a place in cells, with a health. */
    SubmarineEnemies MakeEnemies(const std::array<int, 3>& cell, const int health){
        SubmarineEnemies enemies;
        enemies.Add(0, cell, 0, 0, 0, 0, 0, health);
        return enemies;
    }
}

BOOST_AUTO_TEST_CASE(SubmarineTorpedoNeedsALockAndACharge){
    SubmarineTorpedoes torpedoes = MakeTorpedoes();
    // Nothing is locked: no shot, and the launcher stays charged.
    BOOST_CHECK(!torpedoes.Fire(ORIGIN, RIGHT, UP, 0, 0, 0, 0, -1));
    BOOST_CHECK_EQUAL(torpedoes.Charged(), 4);
    for (int shot = 0; shot < 4; ++ shot) BOOST_CHECK(torpedoes.Fire(ORIGIN, RIGHT, UP, 0, 0, 0, 0, 0));
    // All the launchers are empty until one recharges, 96 frames after.
    BOOST_CHECK_EQUAL(torpedoes.Charged(), 0);
    BOOST_CHECK(!torpedoes.Fire(ORIGIN, RIGHT, UP, 0, 0, 0, 0, 0));
    for (int frame = 0; frame < 95; ++ frame) torpedoes.Recharge();
    BOOST_CHECK(!torpedoes.Fire(ORIGIN, RIGHT, UP, 0, 0, 0, 0, 0));
    torpedoes.Recharge();
    BOOST_CHECK_EQUAL(torpedoes.Charged(), 4);
}

BOOST_AUTO_TEST_CASE(SubmarineTorpedoesStartAtTheSidesWithTheSpeedOfTheShipOrHalfTheTop){
    SubmarineTorpedoes torpedoes = MakeTorpedoes();
    BOOST_CHECK(torpedoes.Fire(ORIGIN, RIGHT, UP, 0, 0, 0, 100, 0));
    BOOST_CHECK(torpedoes.Fire(ORIGIN, RIGHT, UP, 0, 0, 0, 40000, 0));
    // The first launcher is on the right, the second on the left; both a little up (y goes down).
    BOOST_CHECK_EQUAL(torpedoes.Get()[0].position[0], 16 * 4096);
    BOOST_CHECK_EQUAL(torpedoes.Get()[1].position[0], -16 * 4096);
    BOOST_CHECK_EQUAL(torpedoes.Get()[0].position[1], 124 * 4096);
    BOOST_CHECK_EQUAL(torpedoes.Get()[0].speed, 24576);
    BOOST_CHECK_EQUAL(torpedoes.Get()[1].speed, 40000);
}

BOOST_AUTO_TEST_CASE(SubmarineTorpedoFollowsTheEnemyAndHurtsIt){
    SubmarineTorpedoes torpedoes = MakeTorpedoes();
    // An enemy 6 cells ahead (z is ahead at yaw 0) and a little to the side, with 2000 of health.
    SubmarineEnemies enemies = MakeEnemies({2, 2, 6}, 2000);
    BOOST_REQUIRE(torpedoes.Fire(ORIGIN, RIGHT, UP, 0, 0, 0, 49152, 0));
    int frames = 0;
    for (; frames < 100 && enemies.Get()[0].health == 2000; ++ frames) torpedoes.Step(enemies, DeepFloor);
    BOOST_CHECK_LT(frames, 48);
    BOOST_CHECK_EQUAL(enemies.Get()[0].health, 2000 - 0x200);
    BOOST_CHECK_EQUAL(torpedoes.Get()[0].state, SubmarineTorpedoes::HIT);
    // The explosion lasts 12 frames, and then the torpedo is free again.
    for (int frame = 0; frame < 12; ++ frame) torpedoes.Step(enemies, DeepFloor);
    BOOST_CHECK_EQUAL(torpedoes.Get()[0].state, SubmarineTorpedoes::FREE);
}

BOOST_AUTO_TEST_CASE(SubmarineEnemyIsDestroyedWhenItsHealthRunsOut){
    SubmarineTorpedoes torpedoes = MakeTorpedoes();
    SubmarineEnemies enemies = MakeEnemies({0, 2, 6}, 0x300);
    for (int shot = 0; shot < 2; ++ shot){
        BOOST_REQUIRE(torpedoes.Fire(ORIGIN, RIGHT, UP, 0, 0, 0, 49152, 0));
        for (int frame = 0; frame < 60; ++ frame) torpedoes.Step(enemies, DeepFloor);
    }
    BOOST_CHECK(enemies.Get()[0].destroyed);
    BOOST_CHECK_EQUAL(enemies.Get()[0].health, 0);
}

BOOST_AUTO_TEST_CASE(SubmarineTorpedoLosesAnEnemyBehindIt){
    SubmarineTorpedoes torpedoes = MakeTorpedoes();
    // The enemy is behind the ship: more than 60 degrees from the heading, so the torpedo goes straight.
    SubmarineEnemies enemies = MakeEnemies({0, 2, -6}, 2000);
    BOOST_REQUIRE(torpedoes.Fire(ORIGIN, RIGHT, UP, 0, 0, 0, 49152, 0));
    torpedoes.Step(enemies, DeepFloor);
    BOOST_CHECK_EQUAL(torpedoes.Get()[0].state, SubmarineTorpedoes::STRAIGHT);
    BOOST_CHECK_EQUAL(torpedoes.Get()[0].target, -1);
    for (int frame = 0; frame < 100; ++ frame) torpedoes.Step(enemies, DeepFloor);
    BOOST_CHECK_EQUAL(torpedoes.Get()[0].state, SubmarineTorpedoes::FREE);
    BOOST_CHECK_EQUAL(enemies.Get()[0].health, 2000);
}

BOOST_AUTO_TEST_CASE(SubmarineTorpedoExplodesOnTheFloor){
    SubmarineTorpedoes torpedoes = MakeTorpedoes();
    SubmarineEnemies enemies = MakeEnemies({0, 2, 30}, 2000);
    BOOST_REQUIRE(torpedoes.Fire(ORIGIN, RIGHT, UP, 0, 0, 0, 49152, 0));
    // A floor that is above the torpedo (at depth 0).
    torpedoes.Step(enemies, [](const int, const int){return -0x100000;});
    BOOST_CHECK_EQUAL(torpedoes.Get()[0].state, SubmarineTorpedoes::MINE);
}

BOOST_AUTO_TEST_CASE(SubmarineTorpedoSpeedsUpByAQuarterOfTheDifferenceToTheTopSpeed){
    SubmarineTorpedoes torpedoes = MakeTorpedoes();
    SubmarineEnemies enemies = MakeEnemies({0, 2, 40}, 2000);
    // Fired with the ship stopped: half of the top speed.
    BOOST_REQUIRE(torpedoes.Fire(ORIGIN, RIGHT, UP, 0, 0, 0, 0, 0));
    BOOST_CHECK_EQUAL(torpedoes.Get()[0].speed, 24576);
    torpedoes.Step(enemies, DeepFloor);
    BOOST_CHECK_EQUAL(torpedoes.Get()[0].speed, 24576 + 24576 / 4);
    for (int frame = 0; frame < 40; ++ frame) torpedoes.Step(enemies, DeepFloor);
    // It reaches the top one, and doesn't go past it.
    BOOST_CHECK_EQUAL(torpedoes.Get()[0].speed, 49152);
}

BOOST_AUTO_TEST_CASE(SubmarineTorpedoFiredWhileStoppedReachesAnEnemySevenCellsAway){
    SubmarineTorpedoes torpedoes = MakeTorpedoes();
    // 448 units ahead: a torpedo that flew at half speed all the time (288 units in 48 frames) would not get there.
    SubmarineEnemies enemies = MakeEnemies({0, 2, 7}, 2000);
    BOOST_REQUIRE(torpedoes.Fire(ORIGIN, RIGHT, UP, 0, 0, 0, 0, 0));
    for (int frame = 0; frame < 60; ++ frame) torpedoes.Step(enemies, DeepFloor);
    BOOST_CHECK_EQUAL(enemies.Get()[0].health, 2000 - 0x200);
}

BOOST_AUTO_TEST_CASE(SubmarineTorpedoTrailRemembersAPlaceEverySixteenFrames){
    SubmarineEnemies enemies;
    SubmarineTorpedoes shots;
    shots.SetUp({0, 0, 0, 0, 512, 16});
    const std::array<int, 3> start{0, 10 * 64 * 4096, 100 * 4096};
    BOOST_REQUIRE(shots.FireShot(start, 2048, 0, 0, 8192));
    SubmarineTorpedoes::Player player;
    player.position = {0, 10 * 64 * 4096, -4000 * 4096};
    SubmarineTorpedoes::Extras extras;
    extras.player = &player;
    // The trail starts as the place of the launch five times.
    for (const auto& place : shots.Get()[0].history) BOOST_CHECK((place == start));
    for (int frame = 0; frame < 15; ++ frame) shots.Step(enemies, [](int, int){return 0x7fffffff;}, extras);
    BOOST_CHECK((shots.Get()[0].history[0] == start));
    shots.Step(enemies, [](int, int){return 0x7fffffff;}, extras);
    // At the sixteenth frame the place of the torpedo is the newest one, and the launch one was pushed back.
    BOOST_CHECK((shots.Get()[0].history[0] == shots.Get()[0].position));
    BOOST_CHECK((shots.Get()[0].history[1] == start));
    BOOST_CHECK(shots.Get()[0].position[2] != start[2]);
}

BOOST_AUTO_TEST_CASE(SubmarineTorpedoesThatLoseTheirTargetOrRunOutOfTimeAreMisses){
    SubmarineTorpedoes torpedoes = MakeTorpedoes();
    // A target behind the torpedo: it loses it at once (one miss), and later runs out of time (another).
    SubmarineEnemies enemies = MakeEnemies({0, 2, -6}, 2000);
    BOOST_CHECK_EQUAL(torpedoes.Misses(), 0);
    BOOST_REQUIRE(torpedoes.Fire(ORIGIN, RIGHT, UP, 0, 0, 0, 49152, 0));
    torpedoes.Step(enemies, DeepFloor);
    BOOST_CHECK_EQUAL(torpedoes.Misses(), 1);
    for (int frame = 0; frame < 100; ++ frame) torpedoes.Step(enemies, DeepFloor);
    BOOST_CHECK_EQUAL(torpedoes.Misses(), 2);
    torpedoes.Clear();
    BOOST_CHECK_EQUAL(torpedoes.Misses(), 0);
}
