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

#include <cmath>
#include <vector>
#include <boost/test/unit_test.hpp>
#include "modules/minigame/SnowboardRide.h"

using VGears::SnowboardCourse;
using VGears::SnowboardRide;

namespace{

    /**
     * A course of one block, 1536 wide and long, going down 384 towards -z, with what the ride needs. The
     * numbers are made up for the tests: the real ones come from ff7.exe.
     */
    void MakeCourse(SnowboardCourse& course){
        const int side = SnowboardCourse::SIDE;
        std::vector<int> points, colours, triangles, measures(SnowboardCourse::POINTS, 0), ground(72, 0);
        for (int row = 0; row < side; ++ row){
            for (int column = 0; column < side; ++ column){
                points.insert(points.end(), {column * 256, row * 64, row * -256});
                colours.insert(colours.end(), {255, 255, 255});
            }
        }
        for (int row = 0; row < side - 1; ++ row){
            for (int column = 0; column < side - 1; ++ column){
                const int point = row * side + column;
                triangles.insert(triangles.end(), {point, point + 1, point + side});
                triangles.insert(triangles.end(), {point + 1, point + side + 1, point + side});
            }
        }
        // Edges across (0, middle, 1536) and along (-512, -1024, -1536), and how far to look for triangles.
        const int edges[] = {0, 768, 1536, -512, -1024, -1536, 4096};
        for (int i = 0; i < 7; ++ i) measures[i] = edges[i];
        BOOST_REQUIRE(course.AddBlock({0, 0, 0, 0}, points, colours, triangles));
        BOOST_REQUIRE(course.SetBlockRide(0, measures, ground));
        BOOST_REQUIRE(course.AddTrack(-1, 0, 0, {0}, {0, 0, 0}, {0}, {0, 0, 0, 0}));
        BOOST_REQUIRE(course.SetTrackRide(0, {0}, false));
    }

    SnowboardRide::Constants MakeConstants(){
        SnowboardRide::Constants constants;
        for (const std::string& name : SnowboardRide::Constants::Names()) BOOST_REQUIRE(constants.Set(name, 0));
        constants.Set("bounce_stride", 1);
        constants.Set("camera_height", 128);
        constants.Set("camera_distance", 320);
        constants.Set("camera_start_yaw", static_cast<float>(M_PI));
        return constants;
    }

    /** A turn of a quarter of a circle about x, as a turn of rows. */
    const Ogre::Matrix3 QUARTER_X(1, 0, 0, 0, 0, 1, 0, -1, 0);

    SnowboardRide::Tables MakeTables(){
        SnowboardRide::Tables tables;
        tables.regions.assign(16, 0);
        tables.bounces = {0xff};
        tables.camera_modes = {0};
        tables.script_buttons = {0};
        // A quarter of a turn about y (columns: x goes to -z).
        tables.base = {0, 0, 1, 0, 1, 0, -1, 0, 0};
        return tables;
    }

    /** A rider of two parts in a single pose: one in the middle, one turned and to the side. */
    SnowboardRide::Rider MakeRider(){
        SnowboardRide::Rider rider;
        rider.scripts = {{{0, 0, 0, 0}}};
        SnowboardRide::Placement middle, side;
        side.rotation = QUARTER_X;
        side.position = Ogre::Vector3(10, 0, 0);
        rider.poses = {{middle, side}};
        return rider;
    }

    bool Close(const Ogre::Matrix3& a, const Ogre::Matrix3& b){
        for (int row = 0; row < 3; ++ row)
            for (int column = 0; column < 3; ++ column) if (std::abs(a[row][column] - b[row][column]) > 0.0001f) return false;
        return true;
    }
}

BOOST_AUTO_TEST_CASE(SnowboardRideNeedsEveryConstant){
    SnowboardRide::Constants constants;
    BOOST_CHECK(!constants.Set("not_a_constant", 1));
    BOOST_CHECK(!constants.IsComplete());
    for (const std::string& name : SnowboardRide::Constants::Names()) BOOST_CHECK(constants.Set(name, 1));
    BOOST_CHECK(constants.IsComplete());
    BOOST_CHECK_EQUAL(constants.gravity, 1.0f);
}

BOOST_AUTO_TEST_CASE(SnowboardRideRefusesWhatItCantRide){
    SnowboardCourse course;
    MakeCourse(course);
    SnowboardRide ride;
    BOOST_CHECK(!ride.SetUp(course, MakeTables(), SnowboardRide::Constants(), MakeRider(), true));
    SnowboardRide::Rider no_poses = MakeRider();
    no_poses.poses.clear();
    BOOST_CHECK(!ride.SetUp(course, MakeTables(), MakeConstants(), no_poses, true));
    SnowboardCourse without_ride;
    BOOST_REQUIRE(without_ride.AddBlock(
      {0, 0, 0, 0}, std::vector<int>(SnowboardCourse::POINTS * 3, 0), std::vector<int>(SnowboardCourse::POINTS * 3, 0),
      std::vector<int>(72 * 3, 0)
    ));
    BOOST_REQUIRE(without_ride.AddTrack(-1, 0, 0, {0}, {0, 0, 0}, {0}, {0, 0, 0, 0}));
    BOOST_CHECK(!ride.SetUp(without_ride, MakeTables(), MakeConstants(), MakeRider(), true));
    BOOST_CHECK(ride.SetUp(course, MakeTables(), MakeConstants(), MakeRider(), true));
}

BOOST_AUTO_TEST_CASE(SnowboardRideStartsInTheMiddleOfTheFirstBlock){
    SnowboardCourse course;
    MakeCourse(course);
    SnowboardRide ride;
    BOOST_REQUIRE(ride.SetUp(course, MakeTables(), MakeConstants(), MakeRider(), true));
    ride.Start();
    const Ogre::Vector3 position = ride.GetPosition();
    BOOST_CHECK_SMALL(position.x - 768.0f, 0.01f);
    BOOST_CHECK_SMALL(position.y - 192.0f, 0.01f);
    BOOST_CHECK_SMALL(position.z + 1024.0f, 0.01f);
    BOOST_CHECK_EQUAL(ride.GetTrack(), 0);
    BOOST_CHECK_EQUAL(ride.GetBlock(), 0);
    BOOST_CHECK(!ride.IsFinished());
}

BOOST_AUTO_TEST_CASE(SnowboardRideLoopsTheSoundOfItsState){
    SnowboardCourse course;
    MakeCourse(course);
    SnowboardRide::Constants constants = MakeConstants();
    constants.Set("sound_loop_air", 8);
    constants.Set("sound_loop_shift", 3);
    constants.Set("sound_loop_cap", 127);
    SnowboardRide::Tables tables = MakeTables();
    // Two states: one with no sound and one with the sound 237.
    tables.sounds = {0, 237};
    SnowboardRide ride;
    BOOST_REQUIRE(ride.SetUp(course, tables, constants, MakeRider(), true));
    ride.Start();
    BOOST_CHECK_EQUAL(ride.GetLoopSound(), 0);
    ride.ChangeState(1);
    BOOST_CHECK_EQUAL(ride.GetLoopSound(), 237);
    // The volume is the speed over 8, up to the cap, and it is never negative.
    BOOST_CHECK_GE(ride.GetLoopVolume(), 0);
    BOOST_CHECK_LE(ride.GetLoopVolume(), 127);
    // Nothing is taken from a ride that has not bounced.
    BOOST_CHECK(ride.TakeSounds().empty());
}

BOOST_AUTO_TEST_CASE(SnowboardRidePlacesThePartsWithTheTransposeOfTheRider){
    // ff7.exe turns columns with the matrix of the rider and draws with the transpose of its product with the
    // parts, so the turn of rows of the rider is the transpose of the base.
    SnowboardCourse course;
    MakeCourse(course);
    SnowboardRide ride;
    const SnowboardRide::Tables tables = MakeTables();
    BOOST_REQUIRE(ride.SetUp(course, tables, MakeConstants(), MakeRider(), true));
    ride.Start();
    const std::array<float, 9>& b = tables.base;
    const Ogre::Matrix3 rows = Ogre::Matrix3(b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8]).Transpose();
    BOOST_CHECK(Close(ride.GetWorld().rotation, rows));
    const std::vector<SnowboardRide::Placement> parts = ride.GetParts();
    BOOST_REQUIRE_EQUAL(parts.size(), 2u);
    BOOST_CHECK(Close(parts[0].rotation, rows));
    BOOST_CHECK(Close(parts[1].rotation, QUARTER_X * rows));
    // The part 10 along x of the rider is 10 along -z in the world.
    const Ogre::Vector3 offset = parts[1].position - parts[0].position;
    BOOST_CHECK_SMALL(offset.x, 0.001f);
    BOOST_CHECK_SMALL(offset.y, 0.001f);
    BOOST_CHECK_SMALL(offset.z + 10.0f, 0.001f);
    BOOST_CHECK_SMALL((parts[0].position - ride.GetPosition()).length(), 0.001f);
}

BOOST_AUTO_TEST_CASE(SnowboardRidePutsTheCameraBehindAndAbove){
    SnowboardCourse course;
    MakeCourse(course);
    SnowboardRide ride;
    BOOST_REQUIRE(ride.SetUp(course, MakeTables(), MakeConstants(), MakeRider(), true));
    ride.Start();
    const Ogre::Matrix3 turn = ride.GetCameraTurn();
    const Ogre::Vector3 target = ride.GetCameraTarget();
    const Ogre::Vector3 camera = ride.GetCameraPosition();
    // view = turn * (p - target) + offset is 0 at the camera.
    BOOST_CHECK_SMALL((turn * (camera - target) + ride.GetCameraOffset()).length(), 0.01f);
    // The rows are the axes of the view: across is level, and it looks down the block (-z).
    BOOST_CHECK_SMALL(turn[0][1], 0.0001f);
    BOOST_CHECK_CLOSE(turn[2][2], -1.0f, 0.01f);
    // Behind (z is larger) and above (y is down).
    BOOST_CHECK_GT(camera.z, target.z);
    BOOST_CHECK_LT(camera.y, target.y);
}

BOOST_AUTO_TEST_CASE(SnowboardRideStopsAfterTheGoalOfTheGoldSaucer){
    // A course whose only block is the goal.
    SnowboardCourse course;
    MakeCourse(course);
    BOOST_REQUIRE(course.SetTrackRide(0, {0x80}, false));
    SnowboardRide story;
    BOOST_REQUIRE(story.SetUp(course, MakeTables(), MakeConstants(), MakeRider(), true));
    story.Start(1);
    story.Step(0);
    // In the story the rider goes on after the goal, down the course and off the end of it, and the end comes with
    // the fade: it is not over yet.
    BOOST_CHECK(!story.IsFinished());
    BOOST_CHECK(!story.IsTrackEnd());
    BOOST_CHECK(story.IsPastGoal());
    BOOST_CHECK_EQUAL(story.GetEndFade(), 0);
    // In the Gold Saucer the ride goes on after the goal, until the rider is in the state that stops (here the
    // one it starts in).
    SnowboardRide gold_saucer;
    SnowboardRide::Tables tables = MakeTables();
    tables.goal_states = {-1};
    BOOST_REQUIRE(gold_saucer.SetUp(course, tables, MakeConstants(), MakeRider(), false));
    gold_saucer.Start(1);
    gold_saucer.Step(0);
    BOOST_CHECK(!gold_saucer.IsFinished());
    BOOST_CHECK(gold_saucer.IsPastGoal());
    BOOST_CHECK(gold_saucer.IsStopped());
    gold_saucer.Start(1);
    BOOST_CHECK(!gold_saucer.IsPastGoal());
    BOOST_CHECK(!gold_saucer.IsStopped());
}
