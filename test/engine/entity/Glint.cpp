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
#include "engine/entity/Glint.h"

BOOST_AUTO_TEST_CASE(TestGlintLevel){
    BOOST_CHECK_EQUAL(Glint::Level(0.0f), 0.0f);
    BOOST_CHECK_CLOSE(Glint::Level(Glint::DURATION / 2.0f), Glint::PEAK, 0.01f);
    BOOST_CHECK(Glint::Level(Glint::DURATION / 4.0f) > 0.0f);
    BOOST_CHECK(Glint::Level(Glint::DURATION / 4.0f) < Glint::PEAK);
    // Between two glints there is none, and the next one starts a period later.
    BOOST_CHECK_EQUAL(Glint::Level(Glint::DURATION + 0.1f), 0.0f);
    BOOST_CHECK_CLOSE(
      Glint::Level(Glint::PERIOD + Glint::DURATION / 2.0f), Glint::PEAK, 0.01f
    );
}
