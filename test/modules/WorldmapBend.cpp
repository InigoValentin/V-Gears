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
#include "modules/worldmap/WorldmapBend.h"

using namespace VGears;

BOOST_AUTO_TEST_SUITE(WorldmapBendTests)

BOOST_AUTO_TEST_CASE(TheGroundNearTheCameraIsFlat){
    // A quarter of the depth, in units of the game, has to pass 5000: 20000 units, 4.88 world units.
    BOOST_CHECK_EQUAL(WorldmapBend::Drop(1.0f, 0.0f, 5000.0f, 800.0f), 0.0f);
    BOOST_CHECK_EQUAL(WorldmapBend::Drop(4.88f, 3.0f, 5000.0f, 800.0f), 0.0f);
}

BOOST_AUTO_TEST_CASE(TheFarGroundGoesDownAsFF7Does){
    // 10 world units ahead: d = 10240 - 5000 = 5240, (5240 / 64) squared = 6703 units of the game.
    const float expected = (5240.0f / 64.0f) * (5240.0f / 64.0f) / 4096.0f;
    BOOST_CHECK_CLOSE(WorldmapBend::Drop(10.0f, 0.0f, 5000.0f, 800.0f), expected, 0.01f);
    // To a side it goes down more: x / depth of 0.2 is 160 pixels, 5 more before the square.
    const float side = (5240.0f / 64.0f + 5.0f) * (5240.0f / 64.0f + 5.0f) / 4096.0f;
    BOOST_CHECK_CLOSE(WorldmapBend::Drop(10.0f, 2.0f, 5000.0f, 800.0f), side, 0.01f);
    BOOST_CHECK_CLOSE(WorldmapBend::Drop(10.0f, -2.0f, 5000.0f, 800.0f), side, 0.01f);
    // With the Highwind it starts closer.
    BOOST_CHECK(WorldmapBend::Drop(4.0f, 0.0f, 2500.0f, 400.0f) > 0.0f);
}

BOOST_AUTO_TEST_SUITE_END()
