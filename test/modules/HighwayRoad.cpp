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
#include "modules/minigame/HighwayRoad.h"

using VGears::HighwayRoad;

namespace{

    HighwayRoad::Stretch Stretch(
      const int turn, const int radius, const int length, const int bank, const int pitch, const int surface = 0
    ){
        HighwayRoad::Stretch stretch;
        stretch.turn = turn;
        stretch.radius = radius;
        stretch.length = length;
        stretch.bank = bank;
        stretch.pitch = pitch;
        stretch.width = 600;
        stretch.surface = surface;
        return stretch;
    }

    void CheckNear(const Ogre::Vector3& value, const Ogre::Vector3& expected, const float margin = 1.0f){
        BOOST_CHECK_SMALL(value.x - expected.x, margin);
        BOOST_CHECK_SMALL(value.y - expected.y, margin);
        BOOST_CHECK_SMALL(value.z - expected.z, margin);
    }
}

BOOST_AUTO_TEST_CASE(HighwayRoadGoesStraightAheadAndEndsWithItsStretches){
    HighwayRoad road;
    road.AddStretch(Stretch(HighwayRoad::STRAIGHT, 0, 10, 0, 0));
    road.Build(200, 50);
    BOOST_REQUIRE_EQUAL(road.GetSegments().size(), 10u);
    CheckNear(road.GetSegments()[9].position, Ogre::Vector3(0, 0, 2000));
    // Halfway between two units, and to the right of the middle.
    CheckNear(road.Place(300, Ogre::Vector3(100, 0, 0)), Ogre::Vector3(100, 0, 500));
    // Past the end it stays at the end.
    CheckNear(road.Place(100000, Ogre::Vector3::ZERO), Ogre::Vector3(0, 0, 2000));
}

BOOST_AUTO_TEST_CASE(HighwayRoadTurnsToTheSideOfItsStretch){
    // A curve of a radius of 50 units turns about 1/50 radians, 13 of 4096, in each one.
    BOOST_CHECK_EQUAL(HighwayRoad::TurnStep(50), 12);
    for (const int turn : {HighwayRoad::RIGHT, HighwayRoad::LEFT}){
        HighwayRoad road;
        road.AddStretch(Stretch(turn, 50, 40, 0, 0));
        road.Build(200, 40);
        const float x = road.GetSegments().back().position.x;
        BOOST_CHECK(turn == HighwayRoad::RIGHT ? x > 500 : x < -500);
    }
}

BOOST_AUTO_TEST_CASE(HighwayRoadChangesItsBankAndSlopeAlongAStretch){
    HighwayRoad road;
    road.AddStretch(Stretch(HighwayRoad::STRAIGHT, 0, 4, 400, 200));
    road.AddStretch(Stretch(HighwayRoad::STRAIGHT, 0, 4, 400, 0));
    road.Build(200, 8);
    BOOST_REQUIRE_EQUAL(road.GetSegments().size(), 8u);
    BOOST_CHECK_EQUAL(road.GetSegments()[0].bank, 100);
    BOOST_CHECK_EQUAL(road.GetSegments()[3].bank, 400);
    BOOST_CHECK_EQUAL(road.GetSegments()[3].pitch, 200);
    BOOST_CHECK_EQUAL(road.GetSegments()[5].pitch, 100);
    // Y is down: a positive slope goes up.
    BOOST_CHECK_LT(road.GetSegments()[3].position.y, -50);
}

BOOST_AUTO_TEST_CASE(HighwayRoadRepeatsTheAsphaltOfItsSurface){
    HighwayRoad road;
    road.AddSurface({0});
    road.AddSurface({5, 6, 7});
    road.AddStretch(Stretch(HighwayRoad::STRAIGHT, 0, 4, 0, 0, 1));
    road.Build(200, 4);
    const std::vector<int> expected = {6, 7, 5, 6};
    for (size_t i = 0; i < expected.size(); ++ i) BOOST_CHECK_EQUAL(road.GetSegments()[i].surface, expected[i]);
}

BOOST_AUTO_TEST_CASE(HighwayRoadWithoutStretchesIsEmpty){
    HighwayRoad road;
    road.Build(200, 10);
    BOOST_CHECK(road.GetSegments().empty());
    CheckNear(road.Place(500, Ogre::Vector3(100, 0, 0)), Ogre::Vector3::ZERO);
}
