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

#include <cstdlib>
#include <boost/test/unit_test.hpp>
#include "modules/minigame/SubmarineEnemies.h"

using namespace VGears;

namespace{
    /** Two points a cell apart that point at each other, as the rings of the stages do. */
    SubmarineEnemies MakeEnemies(){
        SubmarineEnemies enemies;
        SubmarineEnemies::Node a, b;
        a.cell = {0, 10, 10};
        a.radius = 128;
        a.next = 1;
        b.cell = {10, 10, 10};
        b.radius = 128;
        b.next = 0;
        enemies.SetNodes({a, b});
        return enemies;
    }
}

BOOST_AUTO_TEST_CASE(SubmarineEnemyTurnsTowardsItsPointAndGoesOnToTheNext){
    SubmarineEnemies enemies = MakeEnemies();
    // At the first point, pointing away from the second one.
    enemies.Add(0, {0, 10, 10}, 0, -1024, 0, 3000, 1, 100);
    int first_yaw = 0;
    for (int frame = 0; frame < 4000; ++ frame){
        enemies.Step();
        if (frame == 0) first_yaw = enemies.Get()[0].yaw;
        if (enemies.Get()[0].node == 0) break;
    }
    // It turns by 8 at most each frame, and it reaches the second point and aims at the first.
    BOOST_CHECK_EQUAL(first_yaw, -1024 + 8);
    BOOST_CHECK_EQUAL(enemies.Get()[0].node, 0);
    BOOST_CHECK_GT(enemies.Get()[0].position[0], 8 * 64 * 4096);
}

BOOST_AUTO_TEST_CASE(SubmarineEnemySpeedsUpByAnEighthOfTheDifference){
    SubmarineEnemies enemies = MakeEnemies();
    enemies.Add(0, {0, 10, 10}, 0, 512, 0, 8000, 1, 100);
    enemies.Step();
    BOOST_CHECK_EQUAL(enemies.Get()[0].speed, 1000);
    enemies.Step();
    BOOST_CHECK_EQUAL(enemies.Get()[0].speed, 1000 + 875);
}

BOOST_AUTO_TEST_CASE(SubmarineEnemyStopsAtTheEdgeOfTheArea){
    SubmarineEnemies enemies;
    SubmarineEnemies::Node far;
    far.cell = {1000, 10, 0};
    far.radius = 1;
    far.next = 0;
    enemies.SetNodes({far});
    enemies.Add(0, {31, 10, 0}, 0, 1024, 0x400000, 0x400000, 0, 100);
    for (int frame = 0; frame < 100; ++ frame) enemies.Step();
    BOOST_CHECK(!enemies.Get()[0].moving);
    BOOST_CHECK_LE(enemies.Get()[0].position[0], 0x800000);
}

namespace{
    /** An enemy that doesn't move, at a number of cells along x from a ship at the origin. */
    void AddStill(SubmarineEnemies& enemies, const int cells){
        enemies.Add(0, {cells, 0, 0}, 0, 0, 0, 0, 0, 100);
    }
}

BOOST_AUTO_TEST_CASE(SubmarineSonarPulseHitsAnEnemyAndLocksItAfterTwoSweeps){
    SubmarineEnemies enemies;
    enemies.SetSonar(512, 512, 16);
    // Two cells are 128 units.
    AddStill(enemies, 2);
    const std::array<int, 3> ship{0, 0, 0};
    int frame_ping = -1, frame_fading = -1, frame_locked = -1;
    for (int frame = 1; frame <= 400 && frame_locked < 0; ++ frame){
        enemies.Sonar(ship);
        const int lock = enemies.Get()[0].lock;
        if (lock == SubmarineEnemies::PING && frame_ping < 0) frame_ping = frame;
        if (lock == SubmarineEnemies::FADING && frame_fading < 0) frame_fading = frame;
        if (lock == SubmarineEnemies::LOCKED) frame_locked = frame;
    }
    // The radius is 16 (frame - 1) when the frame looks at it: 128 is reached in the frame 9.
    BOOST_CHECK_EQUAL(frame_ping, 9);
    // It fades when the window (512) has passed it, 32 frames later.
    BOOST_CHECK_EQUAL(frame_fading, 9 + 33);
    // The pulse ends past 1024 (65 frames) and starts again from 1: 128 is reached 8 frames into the second one, which
    // makes it lockable (before the 45 frames of fading are gone) and the nearest, so it is locked at once.
    BOOST_CHECK_EQUAL(frame_locked, 74);
}

BOOST_AUTO_TEST_CASE(SubmarineSonarIgnoresEnemiesOutOfRangeAndLocksTheNearest){
    SubmarineEnemies enemies;
    enemies.SetSonar(512, 512, 16);
    AddStill(enemies, 10);
    AddStill(enemies, 5);
    AddStill(enemies, 3);
    const std::array<int, 3> ship{0, 0, 0};
    for (int frame = 0; frame < 300; ++ frame) enemies.Sonar(ship);
    BOOST_CHECK_EQUAL(enemies.Get()[0].lock, 0);
    BOOST_CHECK(!enemies.Get()[0].in_range);
    BOOST_CHECK_EQUAL(enemies.Locked(), 2);
    // It stays locked while it is in range, and it is lost when the ship goes away.
    for (int frame = 0; frame < 300; ++ frame) enemies.Sonar(ship);
    BOOST_CHECK_EQUAL(enemies.Locked(), 2);
    for (int frame = 0; frame < 5; ++ frame) enemies.Sonar({-1000 * 4096, 0, 0});
    BOOST_CHECK_EQUAL(enemies.Locked(), -1);
}

BOOST_AUTO_TEST_CASE(SubmarineSonarDoesNothingWithoutNumbers){
    SubmarineEnemies enemies;
    AddStill(enemies, 2);
    for (int frame = 0; frame < 200; ++ frame) enemies.Sonar({0, 0, 0});
    BOOST_CHECK_EQUAL(enemies.Get()[0].lock, 0);
}

namespace{
    /** A floor that is 20 cells deep everywhere. */
    int SeaFloor(const int, const int){return 20 * 64 * 4096;}
}

BOOST_AUTO_TEST_CASE(SubmarineEnemyWithoutHealthSinksTiltingItsNoseAndRolling){
    SubmarineEnemies enemies = MakeEnemies();
    // It points to +z (yaw 0) and has one step of movement, so it has a direction.
    enemies.Add(0, {0, 2, 0}, 0, 0, 0, 0, 0, 0x200);
    enemies.Step(SeaFloor);
    const SubmarineEnemies::Enemy before = enemies.Get()[0];
    enemies.Damage(0, 0x200);
    BOOST_CHECK(enemies.Get()[0].destroyed);
    BOOST_CHECK(enemies.Get()[0].sinking);
    BOOST_CHECK(!enemies.Get()[0].gone);
    enemies.Step(SeaFloor);
    const SubmarineEnemies::Enemy& after = enemies.Get()[0];
    // Half a unit down, 4 of pitch and of roll, and a quarter of the direction forward.
    BOOST_CHECK_EQUAL(after.position[1], before.position[1] + 0x800);
    BOOST_CHECK_EQUAL(after.pitch, before.pitch - 4);
    BOOST_CHECK_EQUAL(after.roll, -4);
    BOOST_CHECK_EQUAL(after.position[2], before.position[2] + 1024);
    // The turn stops at 0x300 and then the drift stops too.
    for (int frame = 0; frame < 300; ++ frame) enemies.Step(SeaFloor);
    BOOST_CHECK_EQUAL(enemies.Get()[0].pitch, -0x300);
    BOOST_CHECK_EQUAL(enemies.Get()[0].roll, -0x300);
    BOOST_CHECK_EQUAL(enemies.Get()[0].position[2], before.position[2] + 192 * 1024);
}

BOOST_AUTO_TEST_CASE(SubmarineEnemyThatSinksIsGoneWhenItReachesTheFloor){
    SubmarineEnemies enemies;
    enemies.Add(0, {0, 2, 0}, 0, 0, 0, 0, 0, 0x200);
    enemies.Damage(0, 0x200);
    const int depth = enemies.Get()[0].position[1];
    // The floor is ten steps down: it sinks while it is above it.
    const auto floor = [depth](int, int){return depth + 10 * 0x800;};
    for (int frame = 0; frame < 10; ++ frame) enemies.Step(floor);
    BOOST_CHECK(enemies.Get()[0].sinking);
    BOOST_CHECK(!enemies.Get()[0].gone);
    enemies.Step(floor);
    BOOST_CHECK(!enemies.Get()[0].sinking);
    BOOST_CHECK(enemies.Get()[0].gone);
    BOOST_CHECK_EQUAL(enemies.Get()[0].position[1], depth + 10 * 0x800);
}

BOOST_AUTO_TEST_CASE(SubmarineEnemyThatSinksIsNotALockOrAShooter){
    SubmarineEnemies enemies = MakeEnemies();
    enemies.SetSonar(512, 512, 16);
    enemies.SetLaunchers(96, 512);
    enemies.Add(0, {0, 2, 2}, 0, 0, 0, 0, 0, 0x200);
    enemies.Damage(0, 0x200);
    const std::array<int, 3> ship{0, 2 * 64 * 4096, 0};
    for (int frame = 0; frame < 200; ++ frame){
        enemies.Step(SeaFloor);
        enemies.Sonar(ship);
    }
    BOOST_CHECK_EQUAL(enemies.Locked(), -1);
    BOOST_CHECK(!enemies.Shoots(0, ship));
}

BOOST_AUTO_TEST_CASE(SubmarineMissionIsWonWhenAllEnemiesAreDownOrTheFirstOneIsInTheStory){
    SubmarineEnemies enemies;
    // Nothing to win against: not won.
    BOOST_CHECK(!enemies.AllDown());
    BOOST_CHECK(!enemies.FirstDown());
    enemies.Add(0, {0, 2, 0}, 0, 0, 0, 0, 0, 0x200);
    enemies.Add(0, {0, 2, 2}, 0, 0, 0, 0, 0, 0x200);
    BOOST_CHECK(!enemies.AllDown());
    BOOST_CHECK(!enemies.FirstDown());
    // The second one is down: nothing yet.
    enemies.Damage(1, 0x200);
    BOOST_CHECK(!enemies.AllDown());
    BOOST_CHECK(!enemies.FirstDown());
    // The first one: the story is won, but not the arcade until the rest are down too.
    enemies.Damage(0, 0x200);
    BOOST_CHECK(enemies.FirstDown());
    BOOST_CHECK(enemies.AllDown());
}

BOOST_AUTO_TEST_CASE(SubmarineMissionIsWonByTheFirstEnemyAloneInTheStory){
    SubmarineEnemies enemies;
    enemies.Add(0, {0, 2, 0}, 0, 0, 0, 0, 0, 0x200);
    enemies.Add(0, {0, 2, 2}, 0, 0, 0, 0, 0, 0x200);
    enemies.Damage(0, 0x200);
    BOOST_CHECK(enemies.FirstDown());
    BOOST_CHECK(!enemies.AllDown());
}

BOOST_AUTO_TEST_CASE(SubmarineEnemiesGiveTheHealthAndTheCountsThatTheScoreAndTheTargetUse){
    SubmarineEnemies enemies;
    enemies.Add(0, {0, 2, 0}, 0, 0, 0, 0, 0, 1000);
    enemies.Add(0, {0, 2, 2}, 0, 0, 0, 0, 0, 2000);
    BOOST_CHECK_EQUAL(enemies.Count(), 2);
    BOOST_CHECK_EQUAL(enemies.CountDown(), 0);
    BOOST_CHECK_EQUAL(enemies.TotalHealth(), 3000);
    BOOST_CHECK_EQUAL(enemies.RemainingHealth(), 3000);
    // The health goes under zero for the score (0x79343f), but not in the record.
    enemies.Damage(0, 0x200);
    enemies.Damage(0, 0x200);
    BOOST_CHECK_EQUAL(enemies.Get()[0].health, 0);
    BOOST_CHECK_EQUAL(enemies.CountDown(), 1);
    BOOST_CHECK_EQUAL(enemies.RemainingHealth(), 1000 - 0x400 + 2000);
    // One that has sunk to the floor has no health at all to the score.
    const int depth = enemies.Get()[0].position[1];
    for (int frame = 0; frame < 40; ++ frame) enemies.Step([depth](int, int){return depth + 4 * 0x800;});
    BOOST_REQUIRE(enemies.Get()[0].gone);
    BOOST_CHECK_EQUAL(enemies.RemainingHealth(), 2000);
    BOOST_CHECK_EQUAL(enemies.TotalHealth(), 3000);
}

BOOST_AUTO_TEST_CASE(SubmarineLockNeedsTheEnemyInFrontOfTheShip){
    SubmarineEnemies enemies;
    enemies.SetSonar(512, 512, 16);
    // The cone of the lock is 2560 of 4096 (51 degrees).
    enemies.SetCones(2560, 2896);
    // One enemy ahead of the ship (along z) and one behind it, at the same distance (two cells, 128 units).
    enemies.Add(0, {0, 0, 2}, 0, 0, 0, 0, 0, 100);
    enemies.Add(0, {0, 0, -2}, 0, 0, 0, 0, 0, 100);
    const std::array<int, 3> ship{0, 0, 0};
    const std::array<int, 3> front{0, 0, 4096};
    for (int frame = 0; frame < 300; ++ frame) enemies.Sonar(ship, &front);
    BOOST_CHECK(enemies.Get()[0].in_front);
    BOOST_CHECK(!enemies.Get()[1].in_front);
    BOOST_CHECK_EQUAL(enemies.Locked(), 0);
    // The ship turns round: the lock is lost and goes to the other one.
    const std::array<int, 3> back{0, 0, -4096};
    for (int frame = 0; frame < 300; ++ frame) enemies.Sonar(ship, &back);
    BOOST_CHECK_EQUAL(enemies.Locked(), 1);
}

BOOST_AUTO_TEST_CASE(SubmarineEveryEnemyIsInFrontWithoutTheDirection){
    SubmarineEnemies enemies;
    enemies.SetSonar(512, 512, 16);
    enemies.Add(0, {0, 0, -2}, 0, 0, 0, 0, 0, 100);
    for (int frame = 0; frame < 300; ++ frame) enemies.Sonar({0, 0, 0});
    BOOST_CHECK(enemies.Get()[0].in_front);
    BOOST_CHECK_EQUAL(enemies.Locked(), 0);
}
