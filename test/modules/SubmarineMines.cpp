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
#include "modules/minigame/SubmarineEnemies.h"
#include "modules/minigame/SubmarineMines.h"
#include "modules/minigame/SubmarineTorpedoes.h"

using namespace VGears;

namespace{

    /** A floor 800 units deep everywhere. */
    int Deep(int, int){return 800;}
}

BOOST_AUTO_TEST_CASE(SubmarineMinesArePlacedAwayFromTheStart){
    SubmarineMines mines;
    mines.Place(64, 64, Deep, 0, {10, 20}, 350, 1);
    BOOST_CHECK_EQUAL(mines.Get().size(), 350u);
    for (const SubmarineMines::Mine& mine : mines.Get()){
        BOOST_CHECK(std::abs(mine.column - 10) > 2 || std::abs(mine.row - 20) > 2);
        // Between 512 and 1024 units deep, but not under the floor.
        BOOST_CHECK(mine.depth >= 512 - 1 && mine.depth <= 800);
    }
}

BOOST_AUTO_TEST_CASE(SubmarineMinesNeedTheFloorUnderTheSurface){
    SubmarineMines mines;
    mines.Place(64, 64, [](int, int row){return row < 32 ? 0 : 800;}, 0, {0, 0}, 100, 2);
    BOOST_CHECK_EQUAL(mines.Get().size(), 100u);
    for (const SubmarineMines::Mine& mine : mines.Get()) BOOST_CHECK(mine.row >= 32);
}

BOOST_AUTO_TEST_CASE(SubmarineMinesHaveAtMostFiveHundred){
    SubmarineMines mines;
    mines.Place(64, 64, Deep, 0, {0, 0}, 9000, 3);
    BOOST_CHECK_EQUAL(mines.Get().size(), 500u);
}

BOOST_AUTO_TEST_CASE(SubmarineMinesBlowUpUnderTheShip){
    SubmarineMines mines;
    mines.Place(64, 64, Deep, 0, {0, 0}, 1, 4);
    BOOST_REQUIRE_EQUAL(mines.Get().size(), 1u);
    const SubmarineMines::Mine mine = mines.Get()[0];
    // The cell of a mine: the map is 64 cells across and the first row is the north.
    const int x = ((mine.column - 32) * 64 + 32) * 4096;
    const int z = ((32 - mine.row) * 64 - 32) * 4096;
    // Too high, and too deep: nothing.
    BOOST_CHECK_EQUAL(mines.Hit({x, (mine.depth - 64) * 4096, z}), -1);
    BOOST_CHECK_EQUAL(mines.Hit({x, mine.depth * 4096, z}), -1);
    // Just above it: it blows up, once.
    BOOST_CHECK_EQUAL(mines.Hit({x, (mine.depth - 10) * 4096, z}), 0);
    BOOST_CHECK(mines.Get()[0].destroyed);
    BOOST_CHECK_EQUAL(mines.Hit({x, (mine.depth - 10) * 4096, z}), -1);
}

BOOST_AUTO_TEST_CASE(SubmarineEnemyShootsAtTheShipThatItLooksAt){
    SubmarineEnemies enemies;
    enemies.SetSonar(512, 512, 16);
    enemies.SetLaunchers(96, 512);
    // An enemy 128 units ahead of the ship, looking at it (yaw 2048 looks to the south).
    enemies.Add(0, {0, 10, 2}, 0, 2048, 0, 0, -1, 2000);
    const std::array<int, 3> ship{0, 10 * 64 * 4096, 0};
    BOOST_CHECK(!enemies.Shoots(0, ship));
    // The sonar has to show it, and the launchers charge first.
    for (int frame = 0; frame < 100; ++ frame){
        enemies.Step();
        enemies.Sonar(ship);
    }
    BOOST_CHECK(enemies.Shoots(0, ship));
    enemies.Fired(0);
    // Three launchers are left.
    for (int shot = 0; shot < 3; ++ shot){
        BOOST_CHECK(enemies.Shoots(0, ship));
        enemies.Fired(0);
    }
    BOOST_CHECK(!enemies.Shoots(0, ship));
    // It doesn't shoot at a ship that is behind it.
    enemies.Add(0, {0, 10, -2}, 0, 2048, 0, 0, -1, 2000);
    BOOST_CHECK(!enemies.Shoots(1, ship));
}

BOOST_AUTO_TEST_CASE(SubmarineShotHurtsTheShip){
    SubmarineEnemies enemies;
    SubmarineTorpedoes shots;
    shots.SetUp({0, 0, 0, 0, 512});
    const std::array<int, 3> ship{0, 10 * 64 * 4096, 0};
    // A shot from 100 units, aimed at the ship, at the speed of the game.
    BOOST_REQUIRE(shots.FireShot({0, 10 * 64 * 4096, 100 * 4096}, 2048, 0, 0, 8192));
    SubmarineTorpedoes::Player player;
    player.position = ship;
    SubmarineTorpedoes::Extras extras;
    extras.player = &player;
    for (int frame = 0; frame < 48 && player.damage == 0; ++ frame)
        shots.Step(enemies, [](int, int){return 0x7fffffff;}, extras);
    BOOST_CHECK_EQUAL(player.damage, 512);
}

BOOST_AUTO_TEST_CASE(SubmarineShotBlowsUpOnAMine){
    SubmarineEnemies enemies;
    SubmarineTorpedoes shots;
    shots.SetUp({0, 0, 0, 0, 512});
    BOOST_REQUIRE(shots.FireShot({0, 10 * 64 * 4096, 100 * 4096}, 2048, 0, 0, 8192));
    SubmarineTorpedoes::Player player;
    player.position = {0, 10 * 64 * 4096, 0};
    SubmarineTorpedoes::Extras extras;
    extras.player = &player;
    extras.mines = [](const std::array<int, 3>& at){return at[2] < 60 * 4096;};
    shots.Step(enemies, [](int, int){return 0x7fffffff;}, extras);
    for (int frame = 0; frame < 20; ++ frame) shots.Step(enemies, [](int, int){return 0x7fffffff;}, extras);
    BOOST_CHECK_EQUAL(player.damage, 0);
}
