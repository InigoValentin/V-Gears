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
#include "modules/minigame/SubmarineTerrain.h"

using namespace VGears;

namespace{

    /** The numbers of ff7.exe (read by the installer in the game). */
    SubmarineTerrain MakeTerrain(){
        SubmarineTerrain terrain;
        terrain.SetUp({0x1ff000, 192, 21, 128, 4, 32, 12, 24});
        return terrain;
    }
}

BOOST_AUTO_TEST_CASE(SubmarineTerrainVertexOfTheShallowestFloor){
    const SubmarineTerrain::Vertex vertex = MakeTerrain().GetVertex(0, 20, 20);
    BOOST_CHECK_EQUAL(vertex.x, -736);
    BOOST_CHECK_EQUAL(vertex.z, 736);
    BOOST_CHECK_EQUAL(vertex.depth, 511);
    BOOST_CHECK_EQUAL(vertex.colour[0], 0);
    BOOST_CHECK_EQUAL(vertex.colour[1], 128);
    BOOST_CHECK_EQUAL(vertex.colour[2], 192);
}

BOOST_AUTO_TEST_CASE(SubmarineTerrainDeeperFloorsAreHigherAndDarker){
    const SubmarineTerrain terrain = MakeTerrain();
    const SubmarineTerrain::Vertex vertex = terrain.GetVertex(7, 0, 63);
    BOOST_CHECK_EQUAL(vertex.depth, 7 * 64 + 511);
    BOOST_CHECK_EQUAL(vertex.colour[1], 16);
    BOOST_CHECK_EQUAL(vertex.colour[2], 45);
    BOOST_CHECK_EQUAL(vertex.x, -2016);
    BOOST_CHECK_EQUAL(vertex.z, -2016);
}

BOOST_AUTO_TEST_CASE(SubmarineTerrainWindowFollowsTheShip){
    const SubmarineTerrain terrain = MakeTerrain();
    // At the middle of the map, 12 cells before the ship (the rows go against z, and the executable rounds them
    // down, so the row of the middle is the one before it).
    const SubmarineTerrain::Window middle = terrain.GetWindow(0, 0);
    BOOST_CHECK_EQUAL(middle.column, 20);
    BOOST_CHECK_EQUAL(middle.row, 19);
    // A cell to the east (the columns go with x) and a cell to the north (the rows go against z).
    const SubmarineTerrain::Window moved = terrain.GetWindow(64 * 4096, 64 * 4096);
    BOOST_CHECK_EQUAL(moved.column, 21);
    BOOST_CHECK_EQUAL(moved.row, 18);
}

BOOST_AUTO_TEST_CASE(SubmarineTerrainWindowStaysInsideTheMap){
    const SubmarineTerrain terrain = MakeTerrain();
    const SubmarineTerrain::Window start = terrain.GetWindow(-2000 * 4096, 2000 * 4096);
    BOOST_CHECK_EQUAL(start.column, 0);
    BOOST_CHECK_EQUAL(start.row, 0);
    const SubmarineTerrain::Window end = terrain.GetWindow(2000 * 4096, -2000 * 4096);
    BOOST_CHECK_EQUAL(end.column, 39);
    BOOST_CHECK_EQUAL(end.row, 39);
}

BOOST_AUTO_TEST_CASE(SubmarineTerrainTrianglesOfTheWindow){
    const SubmarineTerrain terrain = MakeTerrain();
    const auto triangles = terrain.GetTriangles();
    BOOST_CHECK_EQUAL(triangles.size(), 2u * 24 * 24);
    BOOST_CHECK((triangles[0] == std::array<int, 3>{0, 1, 25}));
    BOOST_CHECK((triangles[1] == std::array<int, 3>{25, 1, 26}));
    BOOST_CHECK((triangles[2] == std::array<int, 3>{1, 2, 26}));
}
