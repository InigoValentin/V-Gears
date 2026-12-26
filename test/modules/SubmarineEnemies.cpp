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
