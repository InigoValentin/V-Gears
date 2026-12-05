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
#include "modules/minigame/HighwayCamera.h"

using VGears::HighwayCamera;
using VGears::HighwayGame;

namespace{

    /** Made up numbers: those of ff7.exe are only in the installed data. */
    HighwayGame::Rules CameraRules(){
        const std::pair<const char*, int> values[] = {
            {"eye_height", 90}, {"target_height", 100}, {"lateral_times", 3}, {"lateral_over", 2},
            {"lift_distance", 400}, {"rear_z", 512000}, {"roadside_x", 70}, {"roadside_height", 150},
            {"roadside_far", 6000}, {"roadside_near", 3000}, {"intro_path", 0}, {"intro_speed", 32768},
            {"rider_ahead", 1000},
        };
        HighwayGame::Rules rules;
        for (const auto& value : values) rules.Set(value.first, value.second);
        return rules;
    }

    HighwayGame::Body Cloud(const float x, const float z){
        HighwayGame::Body cloud;
        cloud.x = x;
        cloud.z = z;
        return cloud;
    }

    /** A camera with one path of three frames. */
    HighwayCamera Camera(){
        HighwayCamera camera;
        camera.Start(CameraRules(), {{10, 20, 30, 30, 40, 50, 0, 0, 0}});
        return camera;
    }
}

BOOST_AUTO_TEST_CASE(HighwayCameraFollowsCloud){
    const HighwayCamera camera = Camera();
    const HighwayCamera::View view = camera.GetView(0, Cloud(100, 1200), 1000);
    BOOST_CHECK_EQUAL(view.eye.x, -75);
    BOOST_CHECK_EQUAL(view.eye.z, 600);
    BOOST_CHECK_EQUAL(view.eye.height, 90);
    BOOST_CHECK_EQUAL(view.target.x, 100);
    BOOST_CHECK_EQUAL(view.target.z, 1200);
    BOOST_CHECK_EQUAL(view.target.height, 100);
    BOOST_CHECK_EQUAL(view.lift, 0);
}

BOOST_AUTO_TEST_CASE(HighwayCameraRisesOverWhatIsCloseAndWhenCloudFallsBehind){
    const HighwayCamera camera = Camera();
    BOOST_CHECK_EQUAL(camera.GetView(0, Cloud(0, 1200), 200).lift, 50);
    // 48 units ahead of where it starts to.
    const HighwayCamera::View view = camera.GetView(0, Cloud(0, 6000), 1000);
    BOOST_CHECK_EQUAL(view.lift, (6000 * 256 - 512000) / 2048.0f);
    BOOST_CHECK_EQUAL(view.target.height, 100 - 2 * view.lift);
}

BOOST_AUTO_TEST_CASE(HighwayCameraPlaysAPathAroundWhereItWouldBe){
    HighwayCamera camera = Camera();
    camera.Do(HighwayCamera::INTRO, 0);
    BOOST_CHECK_EQUAL(camera.GetMode(), HighwayCamera::PATH);
    HighwayCamera::View view = camera.GetView(0, Cloud(100, 1200), 1000);
    BOOST_CHECK_EQUAL(view.eye.x, -85);
    BOOST_CHECK_EQUAL(view.eye.height, 110);
    BOOST_CHECK_EQUAL(view.eye.z, 630);
    BOOST_CHECK_EQUAL(view.target.x, 100);
    // Half a frame of the path each frame of the game.
    camera.Advance();
    view = camera.GetView(0, Cloud(100, 1200), 1000);
    BOOST_CHECK_EQUAL(view.eye.height, 120);
    BOOST_CHECK_EQUAL(view.eye.z, 640);
    camera.Advance();
    camera.Advance();
    BOOST_CHECK_EQUAL(camera.GetMode(), HighwayCamera::PATH);
    camera.Advance();
    BOOST_CHECK_EQUAL(camera.GetMode(), HighwayCamera::CHASE);
}

BOOST_AUTO_TEST_CASE(HighwayCameraWatchesFromTheSideOfTheRoad){
    HighwayCamera camera = Camera();
    camera.Do(HighwayCamera::ROADSIDE_NEAR, 5000);
    // It stays where it is while the road goes by.
    HighwayCamera::View view = camera.GetView(5000, Cloud(100, 1200), 1000);
    BOOST_CHECK_EQUAL(view.eye.x, 70);
    BOOST_CHECK_EQUAL(view.eye.z, 3000);
    BOOST_CHECK_EQUAL(view.eye.height, 150);
    BOOST_CHECK_EQUAL(view.target.height, 0);
    view = camera.GetView(7000, Cloud(100, 1200), 1000);
    BOOST_CHECK_EQUAL(view.eye.z, 1000);
    camera.Do(HighwayCamera::BACK_TO_CHASE, 7000);
    BOOST_CHECK_EQUAL(camera.GetMode(), HighwayCamera::CHASE);
}

BOOST_AUTO_TEST_CASE(HighwayCameraIgnoresAPathThatIsNotThere){
    HighwayCamera camera = Camera();
    camera.PlayPath(5, 65536);
    BOOST_CHECK_EQUAL(camera.GetMode(), HighwayCamera::CHASE);
}
