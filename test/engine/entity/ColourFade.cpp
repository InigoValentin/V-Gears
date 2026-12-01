/*
 * Copyright (C) 2022 The V-Gears Team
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
#include "engine/entity/ColourFade.h"

BOOST_AUTO_TEST_CASE(TestColourFade){
    ColourFade fade;
    // To a negative value with a positive step, which is taken as negative.
    fade.Set({0, 10, 0}, {-3, 10, 2}, {2, 0, 1});
    int colour[3];
    BOOST_CHECK(!fade.Step(colour));
    BOOST_CHECK_EQUAL(colour[0], 0);
    BOOST_CHECK(!fade.Step(colour));
    BOOST_CHECK_EQUAL(colour[0], -2);
    BOOST_CHECK_EQUAL(colour[2], 1);
    BOOST_CHECK(fade.Step(colour));
    BOOST_CHECK_EQUAL(colour[0], -3);
    BOOST_CHECK_EQUAL(colour[1], 10);
    BOOST_CHECK_EQUAL(colour[2], 2);
}
