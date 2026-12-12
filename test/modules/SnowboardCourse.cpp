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

#include <vector>
#include <boost/test/unit_test.hpp>
#include "modules/minigame/SnowboardCourse.h"

using VGears::SnowboardCourse;

namespace{

    /**
     * A block 1536 long and 1536 wide, going down 384, with the colour of each point being the number of its row
     * in red.
     */
    void AddBlock(SnowboardCourse& course){
        std::vector<int> points, colours, triangles;
        for (int row = 0; row < SnowboardCourse::SIDE; ++ row){
            for (int column = 0; column < SnowboardCourse::SIDE; ++ column){
                points.insert(points.end(), {column * 256, row * 64, row * -256});
                colours.insert(colours.end(), {row, 0, 0});
            }
        }
        for (int i = 0; i < 72; ++ i) triangles.insert(triangles.end(), {0, 1, 7});
        BOOST_REQUIRE(course.AddBlock({0, 0, 0, 0}, points, colours, triangles));
    }
}

BOOST_AUTO_TEST_CASE(SnowboardCourseRefusesWhatIsNotABlockOrATrack){
    SnowboardCourse course;
    BOOST_CHECK(!course.AddBlock({}, {1, 2, 3}, {}, {}));
    AddBlock(course);
    BOOST_CHECK(!course.AddTrack(-1, 0, 0, {1}, {0, 0, 0}, {0}, {0, 0, 0, 0}));
    BOOST_CHECK(!course.AddTrack(-1, 0, 0, {0}, {0, 0}, {0}, {0, 0, 0, 0}));
    BOOST_CHECK(!course.IsComplete());
    BOOST_CHECK(course.AddTrack(-1, 0, 0, {0}, {0, 0, 0}, {0}, {0, 0, 0, 0}));
    BOOST_CHECK(course.IsComplete());
    BOOST_CHECK(course.AddTrack(0, 0, 2, {0}, {0, 0, 0}, {0}, {0, 0, 0, 0}));
    BOOST_CHECK(!course.IsComplete());
}

BOOST_AUTO_TEST_CASE(SnowboardCoursePlacesTheBlocksAsTheGame){
    SnowboardCourse course;
    AddBlock(course);
    // The second block is turned by 1024, a quarter of a turn.
    BOOST_REQUIRE(course.AddTrack(-1, 0, 0, {0, 0}, {0, 0, 0, 100, 384, -1536}, {0, 1024}, {0, 0, 0, 0, 0, 0, 0, 0}));
    // With y up and z turned.
    const Ogre::Vector3 last = course.GetPoint(0, 0, SnowboardCourse::POINTS - 1);
    BOOST_CHECK_CLOSE(last.x, 1536.0f, 0.01f);
    BOOST_CHECK_CLOSE(last.y, -384.0f, 0.01f);
    BOOST_CHECK_CLOSE(last.z, 1536.0f, 0.01f);
    // ff7.exe turns the point (256, 0, 0) to (256 cos, 0, -256 sin), which is (0, 0, -256) and z 256 here.
    const Ogre::Vector3 turned = course.GetPoint(0, 1, 1);
    BOOST_CHECK_SMALL(turned.x - 100.0f, 0.01f);
    BOOST_CHECK_SMALL(turned.y + 384.0f, 0.01f);
    BOOST_CHECK_SMALL(turned.z - (1536.0f + 256.0f), 0.01f);
}

BOOST_AUTO_TEST_CASE(SnowboardCourseJoinsTheColoursOfTheBlocks){
    SnowboardCourse course;
    AddBlock(course);
    BOOST_REQUIRE(course.AddTrack(-1, 1, 1, {0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0}, {0, 0, 0, 0, 0, 0, 0, 0}));
    BOOST_REQUIRE(course.AddTrack(0, 0, 0, {0}, {0, 0, 0}, {0}, {0, 0, 0, 0}));
    const float last_row = 6 / 255.0f;
    // The first block of the course keeps its own colours.
    BOOST_CHECK_SMALL(course.GetColour(0, 0, 3).r, 0.0001f);
    // The others take the last row of the block before, in their track or in the track before it.
    BOOST_CHECK_CLOSE(course.GetColour(0, 1, 3).r, last_row, 0.01f);
    BOOST_CHECK_CLOSE(course.GetColour(1, 0, 3).r, last_row, 0.01f);
    BOOST_CHECK_CLOSE(course.GetColour(1, 0, 10).r, 1 / 255.0f, 0.01f);
}
