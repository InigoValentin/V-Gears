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
#include "modules/minigame/SnowboardCourseObjects.h"

using VGears::SnowboardCourse;
using VGears::SnowboardCourseObjects;
using VGears::SnowboardRide;

namespace{

    /**
     * A ride standing at the start of a course of one block, 1536 wide and long, going down 384 towards -z: the
     * rider is at 768, 192, -1024. The numbers are made up for the tests: the real ones come from ff7.exe.
     */
    struct Ride{

        Ride(){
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
            const int edges[] = {0, 768, 1536, -512, -1024, -1536, 4096};
            for (int i = 0; i < 7; ++ i) measures[i] = edges[i];
            BOOST_REQUIRE(course.AddBlock({0, 0, 0, 0}, points, colours, triangles));
            BOOST_REQUIRE(course.SetBlockRide(0, measures, ground));
            BOOST_REQUIRE(course.AddTrack(-1, 0, 0, {0}, {0, 0, 0}, {0}, {0, 0, 0, 0}));
            BOOST_REQUIRE(course.SetTrackRide(0, {0}, false));
            SnowboardRide::Constants constants;
            for (const std::string& name : SnowboardRide::Constants::Names()) BOOST_REQUIRE(constants.Set(name, 0));
            constants.Set("bounce_stride", 1);
            SnowboardRide::Tables tables;
            tables.regions.assign(16, 0);
            tables.bounces = {0xff};
            tables.camera_modes = {0};
            tables.script_buttons = {0};
            tables.base = {1, 0, 0, 0, 1, 0, 0, 0, 1};
            SnowboardRide::Rider rider;
            rider.scripts = {{{0, 0, 0, 0}}};
            rider.poses = {{SnowboardRide::Placement()}};
            BOOST_REQUIRE(ride.SetUp(course, tables, constants, rider, false));
            ride.Start();
        }

        SnowboardCourse course;
        SnowboardRide ride;
    };

    /** The first block of the only track is numbered 5 over all the tracks. */
    const int FIRST = 5;

    SnowboardCourseObjects::Rules MakeRules(){
        SnowboardCourseObjects::Rules rules;
        rules.recover_frames = 8;
        rules.reach = 256;
        rules.fast_speed = 256;
        rules.crash_speed = 640;
        rules.slow_crash_factor = 0.25f;
        rules.story_side_factor = 0.5f;
        rules.gold_saucer_side_factor = 0.5f;
        return rules;
    }

    /** An object right where the rider is. */
    SnowboardCourseObjects::Object AtTheRider(){
        SnowboardCourseObjects::Object object;
        object.block = FIRST;
        object.place = {768, 192, -1024};
        object.radius = 64;
        object.above = 128;
        object.below = 0;
        return object;
    }
}

BOOST_AUTO_TEST_CASE(SnowboardObjectsCountBlocksOverAllTracks){
    SnowboardCourseObjects objects;
    objects.SetTrackStarts({0, 10, 30});
    BOOST_CHECK_EQUAL(objects.GlobalBlock(1, 4), 14);
    BOOST_CHECK_EQUAL(objects.GlobalBlock(3, 0), -1);
}

BOOST_AUTO_TEST_CASE(SnowboardObjectsGoAwayBehindTheRider){
    Ride ride;
    SnowboardCourseObjects objects;
    objects.SetRules(MakeRules());
    objects.SetTrackStarts({FIRST});
    SnowboardCourseObjects::Object behind = AtTheRider(), ahead = AtTheRider(), stays = AtTheRider();
    behind.block = FIRST - 1;
    ahead.block = FIRST + 1;
    stays.block = FIRST - 1;
    stays.persistent = true;
    objects.Add(behind);
    objects.Add(ahead);
    objects.Add(stays);
    objects.Start(false);
    objects.Step(ride.ride, FIRST);
    BOOST_CHECK(!objects.IsThere(0));
    BOOST_CHECK(objects.IsThere(1));
    // The ones that stay in the Gold Saucer don't in the story.
    BOOST_CHECK(objects.IsThere(2));
    objects.Start(true);
    objects.Step(ride.ride, FIRST);
    BOOST_CHECK(!objects.IsThere(2));
}

BOOST_AUTO_TEST_CASE(SnowboardObjectsGivePointsForBalloons){
    Ride ride;
    SnowboardCourseObjects objects;
    objects.SetRules(MakeRules());
    objects.SetTrackStarts({FIRST});
    SnowboardCourseObjects::Object balloon = AtTheRider();
    balloon.reactions = {SnowboardCourseObjects::ALONE, SnowboardCourseObjects::ALONE, 0, 0};
    balloon.points = 3;
    objects.Add(balloon);
    SnowboardCourseObjects::Object far = balloon;
    far.place[0] += 200;
    objects.Add(far);
    objects.Start(false);
    // The hit is in a step, the balloon goes in the next one, as ff7.exe runs the code of the balloon first.
    objects.Step(ride.ride, FIRST);
    BOOST_CHECK(objects.IsThere(0));
    BOOST_CHECK_EQUAL(objects.GetPoints(), 0);
    objects.Step(ride.ride, FIRST);
    BOOST_CHECK(!objects.IsThere(0));
    BOOST_CHECK(objects.IsThere(1));
    BOOST_CHECK_EQUAL(objects.GetPoints(), 3);
    // The rider only takes what it hits.
    BOOST_CHECK_EQUAL(ride.ride.GetState(), 0);
}

BOOST_AUTO_TEST_CASE(SnowboardObjectsChangeTheStateByHeight){
    Ride ride;
    SnowboardCourseObjects objects;
    objects.SetRules(MakeRules());
    objects.SetTrackStarts({FIRST});
    // The rider is more than 50 above the place of the object (y down): the high reaction, slow.
    SnowboardCourseObjects::Object tree = AtTheRider();
    tree.place[1] = 292;
    tree.above = 200;
    tree.below = 50;
    tree.reactions = {12, 10, 12, 12};
    objects.Add(tree);
    objects.Start(true);
    objects.Step(ride.ride, FIRST);
    BOOST_CHECK_EQUAL(ride.ride.GetState(), 10);
    // A crash doesn't hit again while the rider gets up.
    ride.ride.HitObject(12, 1);
    objects.Step(ride.ride, FIRST);
    BOOST_CHECK_EQUAL(ride.ride.GetState(), 12);
}

BOOST_AUTO_TEST_CASE(SnowboardObjectsMoveTheBalloons){
    Ride ride;
    SnowboardCourseObjects objects;
    objects.SetRules(MakeRules());
    objects.SetTrackStarts({FIRST});
    SnowboardCourseObjects::Balloons balloons;
    balloons.kind = 0x1234;
    balloons.first_model = 100;
    balloons.frame_shift = 3;
    balloons.frame_mask = 3;
    balloons.bob_shift = 5;
    objects.SetBalloons(balloons);
    SnowboardCourseObjects::Object balloon = AtTheRider();
    balloon.kind = balloons.kind;
    balloon.place[0] += 1000;
    balloon.counter = 31;
    objects.Add(balloon);
    objects.Start(false);
    BOOST_CHECK(objects.IsBalloon(0));
    BOOST_CHECK_EQUAL(objects.GetFrame(0), 3);
    BOOST_CHECK_EQUAL(objects.GetRise(0), 0.0f);
    objects.Step(ride.ride, FIRST);
    // The count was 31: frame 3, and 2 * sin(31 * 32 / 4096 of a turn).
    BOOST_CHECK_EQUAL(objects.GetFrame(0), 3);
    BOOST_CHECK_CLOSE(objects.GetRise(0), 2.0f * std::sin(31.0f * 32.0f / 4096.0f * 2.0f * static_cast<float>(M_PI)), 0.1f);
    objects.Step(ride.ride, FIRST);
    BOOST_CHECK_EQUAL(objects.GetFrame(0), 0);
}

BOOST_AUTO_TEST_CASE(SnowboardObjectsTimeAttackLeavesOnlyItsObjects){
    Ride ride;
    SnowboardCourseObjects objects;
    objects.SetRules(MakeRules());
    objects.SetTrackStarts({FIRST});
    SnowboardCourseObjects::Object start = AtTheRider();
    start.reactions = {SnowboardCourseObjects::ALONE, SnowboardCourseObjects::ALONE, 0, 0};
    start.special = SnowboardCourseObjects::TIME_ATTACK;
    objects.Add(start);
    SnowboardCourseObjects::Object made = AtTheRider(), later = AtTheRider(), kept = AtTheRider();
    made.block = FIRST + 1;
    later.block = FIRST + 3;
    kept.block = FIRST + 3;
    kept.time_attack = true;
    objects.Add(made);
    objects.Add(later);
    objects.Add(kept);
    objects.Start(false);
    objects.Step(ride.ride, FIRST + 1);
    objects.Step(ride.ride, FIRST + 1);
    BOOST_CHECK(objects.IsTimeAttack());
    BOOST_CHECK(!objects.IsThere(0));
    // Made already, as ff7.exe draws its block.
    BOOST_CHECK(objects.IsThere(1));
    BOOST_CHECK(!objects.IsThere(2));
    BOOST_CHECK(objects.IsThere(3));
}

BOOST_AUTO_TEST_CASE(SnowboardObjectsKnowTheGates){
    SnowboardCourseObjects objects;
    objects.SetGates({{12, 1}, {40, 3}});
    BOOST_CHECK_EQUAL(objects.GetGate(12), 1);
    BOOST_CHECK_EQUAL(objects.GetGate(40), 3);
    BOOST_CHECK_EQUAL(objects.GetGate(13), 0);
    objects.Clear();
    BOOST_CHECK_EQUAL(objects.GetGate(12), 0);
}

namespace{

    /** A track of a few frames that moves 4096 (one unit) along x each frame and turns 16 around x. */
    SnowboardCourseObjects::Track MakeTrack(const int frames){
        SnowboardCourseObjects::Track track;
        for (int i = 1; i <= frames; ++ i){
            track.angles.insert(track.angles.end(), {16 * i, 0, 0});
            track.position.insert(track.position.end(), {4096 * i, 0, 0});
            track.radius.push_back(0);
            track.follows.push_back(0);
            track.visible.push_back(1);
            track.by_x.insert(track.by_x.end(), {0.0f, 0.0f, 0.0f});
            track.by_z.insert(track.by_z.end(), {0.0f, 0.0f, 0.0f});
        }
        return track;
    }

    SnowboardCourseObjects::Object Mover(){
        SnowboardCourseObjects::Object object = AtTheRider();
        object.reactions = {SnowboardCourseObjects::ALONE, SnowboardCourseObjects::ALONE,
            SnowboardCourseObjects::ALONE, SnowboardCourseObjects::ALONE};
        object.motion = 0;
        return object;
    }
}

BOOST_AUTO_TEST_CASE(SnowboardObjectsPlayTheTrackOfAHitAndGoAwayAtItsEnd){
    Ride ride;
    SnowboardCourseObjects objects;
    objects.SetRules(MakeRules());
    objects.SetTrackStarts({FIRST});
    SnowboardCourseObjects::Motion motion;
    motion.soft = MakeTrack(3);
    objects.SetMotions({motion});
    objects.Add(Mover());
    objects.Start(false);
    BOOST_CHECK(!objects.HasMoved(0));
    bool moved = false;
    int steps = 0;
    while (objects.IsThere(0) && steps < 20){
        objects.Step(ride.ride, FIRST);
        ++ steps;
        if (objects.HasMoved(0)){
            moved = true;
            BOOST_CHECK_GT(objects.GetPosition(0).x, objects.GetObjects()[0].position.x);
        }
    }
    BOOST_CHECK(moved);
    BOOST_CHECK(!objects.IsThere(0));
    BOOST_CHECK_LT(steps, 20);
}

BOOST_AUTO_TEST_CASE(SnowboardObjectsDontMoveWithoutAHit){
    Ride ride;
    SnowboardCourseObjects objects;
    objects.SetRules(MakeRules());
    objects.SetTrackStarts({FIRST});
    SnowboardCourseObjects::Motion motion;
    motion.soft = MakeTrack(3);
    objects.SetMotions({motion});
    SnowboardCourseObjects::Object far = Mover();
    far.place = {0, 192, -1024};
    objects.Add(far);
    objects.Start(false);
    for (int i = 0; i < 5; ++ i) objects.Step(ride.ride, FIRST);
    BOOST_CHECK(objects.IsThere(0));
    BOOST_CHECK(!objects.HasMoved(0));
}

BOOST_AUTO_TEST_CASE(SnowboardObjectsStartWhenTheRiderComesNearBySpeed){
    Ride ride;
    SnowboardCourseObjects objects;
    objects.SetRules(MakeRules());
    objects.SetTrackStarts({FIRST});
    SnowboardCourseObjects::Motion motion;
    motion.near_track = MakeTrack(30);
    motion.near_base = 100;
    motion.near_speed = 0;
    SnowboardCourseObjects::Motion fast = motion;
    // The distance grows with the speed of the rider.
    fast.near_speed = 1000;
    objects.SetMotions({motion, fast});
    SnowboardCourseObjects::Object far = Mover(), also_far = Mover();
    far.origin = {768 * 4096, 192 * 4096, (-1024 + 300) * 4096};
    far.place = {768, 192, -1024 + 300};
    SnowboardCourseObjects::Object close = far;
    close.origin = {768 * 4096, 192 * 4096, -1024 * 4096 + 50 * 4096};
    close.place = {768, 192, -1024 + 50};
    far.motion = 0;
    also_far = far;
    also_far.motion = 1;
    objects.Add(far);
    objects.Add(also_far);
    objects.Add(close);
    objects.Start(false);
    objects.Step(ride.ride, FIRST);
    // The rider is 300 units away and still: both stay where they are, the distance is 100 plus the speed.
    BOOST_CHECK_EQUAL(ride.ride.GetSpeed(), 0);
    BOOST_CHECK(!objects.HasMoved(0));
    BOOST_CHECK(!objects.HasMoved(1));    // The one 50 units away has started.
    BOOST_CHECK(objects.HasMoved(2));
}

BOOST_AUTO_TEST_CASE(SnowboardObjectsMakePiecesWhenTheirTrackSaysSo){
    Ride ride;
    SnowboardCourseObjects objects;
    objects.SetRules(MakeRules());
    objects.SetTrackStarts({FIRST});
    SnowboardCourseObjects::Motion motion;
    motion.soft = MakeTrack(6);
    SnowboardCourseObjects::Piece piece;
    piece.spawn = 2;
    piece.models = {7, 8};
    piece.offset = {4096, 0, 0};
    piece.track = MakeTrack(3);
    for (int i = 0; i < 3; ++ i) piece.track.models.insert(piece.track.models.end(), {7, 8});
    motion.soft.pieces.push_back(piece);
    objects.SetMotions({motion});
    objects.Add(Mover());
    objects.MakePieces();
    BOOST_REQUIRE_EQUAL(objects.GetObjects().size(), 2u);
    BOOST_CHECK_EQUAL(objects.GetObjects()[1].parent, 0);
    objects.Start(false);
    BOOST_CHECK(!objects.IsThere(1));
    bool made = false;
    for (int i = 0; i < 20 && !made; ++ i){
        objects.Step(ride.ride, FIRST);
        made = objects.IsThere(1);
    }
    BOOST_CHECK(made);
    BOOST_CHECK_EQUAL(objects.GetModels(1)[0], 7);
    for (int i = 0; i < 20; ++ i) objects.Step(ride.ride, FIRST);
    // The piece goes away when its track ends, even if the object is gone already.
    BOOST_CHECK(!objects.IsThere(0));
    BOOST_CHECK(!objects.IsThere(1));
}
