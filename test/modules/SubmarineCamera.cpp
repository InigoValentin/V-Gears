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
#include "modules/minigame/SubmarineCamera.h"

using namespace VGears;

namespace{
    /** Numbers in the shape that the installer writes them: five views and the numbers of the moves. */
    SubmarineCamera MakeCamera(){
        std::map<std::string, int> constants = {
            {"view_step", 256}, {"intro_pitch", 512}, {"intro_start", 2048}, {"intro_lens_start", 2048}, {"intro_step", 32},
            {"end_pitch", -512}, {"end_distance", 10240}, {"end_lens", 512}, {"end_step", 16}, {"lag_pitch_limit", -128},
            {"lag_yaw_limit", -256}, {"lag_target_limit", 1008}, {"lag_pitch_step", 4}, {"lag_yaw_step", 8},
            {"lag_pitch_return", 4}, {"lag_yaw_return", 8}, {"lag_yaw_wrap", 512}
        };
        // View, pitch, distance, lens, tilts, lags.
        const int views[5][6] = {{-341, 256, 128, 1, 0, 0}, {-170, 128, 144, 1, 0, 0}, {-910, 128, 80, 0, 1, 0}, {-113, 0, 144, 0, 0, 0},
          {-967, 1536, 128, 0, 1, 0}};
        for (int view = 0; view < 5; ++ view){
            const std::string name = "view" + std::to_string(view) + "_";
            constants[name + "pitch"] = views[view][0];
            constants[name + "yaw"] = 0;
            constants[name + "roll"] = 0;
            constants[name + "distance"] = views[view][1];
            constants[name + "lens"] = views[view][2];
            constants[name + "tilts"] = views[view][3];
            constants[name + "lags"] = views[view][4];
        }
        SubmarineCamera camera;
        BOOST_REQUIRE(camera.SetUp(constants));
        return camera;
    }

    const std::array<int, 3> NO_TILT = {0, 0, 0};

    /** Frames until the move that is going on ends. */
    int Settle(SubmarineCamera& camera, const int pitch = 0, const int yaw = 0){
        int frames = 0;
        while (camera.IsMoving() && frames < 1000){
            camera.Step(0, 0, pitch, yaw, NO_TILT);
            ++ frames;
        }
        return frames;
    }
}

BOOST_AUTO_TEST_CASE(SubmarineCameraNeedsItsNumbers){
    SubmarineCamera camera;
    BOOST_CHECK(!camera.SetUp({{"view_step", 256}}));
}

BOOST_AUTO_TEST_CASE(SubmarineCameraStartsWithASwoopToTheView){
    SubmarineCamera camera = MakeCamera();
    camera.Start(1, 0, 0);
    camera.Step(0, 0, 0, 0, NO_TILT);
    // It starts far away, with the narrow projection, a quarter of a turn... above the view.
    BOOST_CHECK_EQUAL(camera.GetDistance(), 2048);
    BOOST_CHECK_EQUAL(camera.GetLens(), 2048);
    BOOST_CHECK_EQUAL(camera.GetAngles()[0], -170 - 512);
    BOOST_CHECK(camera.IsMoving());
    // 0x1000 in steps of 0x20 is 128 frames, and a last one that sets the view.
    const int frames = Settle(camera);
    BOOST_CHECK_EQUAL(frames, 128);
    BOOST_CHECK_EQUAL(camera.GetDistance(), 128);
    BOOST_CHECK_EQUAL(camera.GetLens(), 144);
    BOOST_CHECK_EQUAL(camera.GetAngles()[0], -170);
    BOOST_CHECK_EQUAL(camera.GetAngles()[1], 0);
}

BOOST_AUTO_TEST_CASE(SubmarineCameraTurnsOnceInTheSwoop){
    SubmarineCamera camera = MakeCamera();
    camera.Start(1, 0, 0);
    camera.Step(0, 0, 0, 0, NO_TILT);
    int highest = 0;
    for (int i = 0; i < 40; ++ i){
        camera.Step(0, 0, 0, 0, NO_TILT);
        highest = std::max(highest, camera.GetAngles()[1]);
    }
    // After 40 frames of 128 it has turned 40 / 128 of a turn.
    BOOST_CHECK_GT(highest, 1000);
    BOOST_CHECK_LT(highest, 1400);
}

BOOST_AUTO_TEST_CASE(SubmarineCameraGoesThroughTheViewsWithR2){
    SubmarineCamera camera = MakeCamera();
    camera.Start(1, 0, 0);
    Settle(camera);
    camera.Step(SubmarineCamera::R2, 0, 0, 0, NO_TILT);
    BOOST_CHECK_EQUAL(camera.GetView(), 2);
    // A change takes 16 frames.
    BOOST_CHECK_EQUAL(1 + Settle(camera), 17);
    BOOST_CHECK_EQUAL(camera.GetAngles()[0], -910);
    BOOST_CHECK_EQUAL(camera.GetDistance(), 128);
    BOOST_CHECK_EQUAL(camera.GetLens(), 80);
    camera.Step(SubmarineCamera::R2, 0, 0, 0, NO_TILT);
    camera.Step(SubmarineCamera::R2, 0, 0, 0, NO_TILT);
    BOOST_CHECK_EQUAL(camera.GetView(), 0);
    Settle(camera);
    BOOST_CHECK_EQUAL(camera.GetAngles()[0], -341);
    BOOST_CHECK_EQUAL(camera.GetDistance(), 256);
}

BOOST_AUTO_TEST_CASE(SubmarineCameraTogglesTheMapWithR1){
    SubmarineCamera camera = MakeCamera();
    camera.Start(1, 0, 0);
    Settle(camera);
    camera.Step(SubmarineCamera::R1, 0, 0, 0, NO_TILT);
    BOOST_CHECK(camera.IsMap());
    Settle(camera);
    BOOST_CHECK_EQUAL(camera.GetAngles()[0], -967);
    BOOST_CHECK_EQUAL(camera.GetDistance(), 1536);
    camera.Step(SubmarineCamera::R1, 0, 0, 0, NO_TILT);
    BOOST_CHECK(!camera.IsMap());
    Settle(camera);
    BOOST_CHECK_EQUAL(camera.GetAngles()[0], -170);
    BOOST_CHECK_EQUAL(camera.GetView(), 1);
}

BOOST_AUTO_TEST_CASE(SubmarineCameraFlagsChangeAtOnce){
    SubmarineCamera camera = MakeCamera();
    camera.Start(1, 0, 0);
    Settle(camera);
    BOOST_CHECK(camera.Tilts());
    camera.Step(SubmarineCamera::R2, 0, 0, 0, NO_TILT);
    BOOST_CHECK(!camera.Tilts());
}

BOOST_AUTO_TEST_CASE(SubmarineCameraFollowsTheShipWithALag){
    SubmarineCamera camera = MakeCamera();
    camera.Start(1, 0, 0);
    Settle(camera);
    // The ship turns right 200 units of angle: the camera comes after it, 8 a frame.
    int frames = 0;
    while (camera.GetLagYaw() < 200 && frames < 100){
        camera.Step(0, 0, 0, 200, NO_TILT);
        ++ frames;
    }
    BOOST_CHECK_EQUAL(frames, 25);
    BOOST_CHECK_EQUAL(camera.GetAngles()[1], 200);
    // The pitch is followed with 4 a frame, and it is in the angle of the view that lags.
    int pitch_frames = 0;
    while (camera.GetLagPitch() > -100 && pitch_frames < 100){
        camera.Step(0, 0, -100, 0, NO_TILT);
        ++ pitch_frames;
    }
    BOOST_CHECK_EQUAL(pitch_frames, 25);
    BOOST_CHECK_EQUAL(camera.GetAngles()[0], -170 - 100);
}

BOOST_AUTO_TEST_CASE(SubmarineCameraTopViewDoesNotFollowThePitch){
    SubmarineCamera camera = MakeCamera();
    camera.Start(1, 0, 0);
    Settle(camera);
    camera.Step(SubmarineCamera::R2, 0, 0, 0, NO_TILT);
    Settle(camera);
    for (int i = 0; i < 30; ++ i) camera.Step(0, 0, -300, 0, NO_TILT);
    // The view looks where the arrows ask, and it has no lag in the pitch.
    BOOST_CHECK_EQUAL(camera.GetAngles()[0], -910);
    camera.Step(0, SubmarineCamera::RIGHT, 0, 0, NO_TILT);
    BOOST_CHECK_EQUAL(camera.GetAngles()[1], 8);
}

BOOST_AUTO_TEST_CASE(SubmarineCameraAddsTheTilt){
    SubmarineCamera camera = MakeCamera();
    camera.Start(1, 0, 0);
    Settle(camera);
    camera.Step(0, 0, 0, 0, {10, 20, 30});
    BOOST_CHECK_EQUAL(camera.GetAngles()[0], -170 + 10);
    BOOST_CHECK_EQUAL(camera.GetAngles()[1], 20);
    BOOST_CHECK_EQUAL(camera.GetAngles()[2], 30);
}

BOOST_AUTO_TEST_CASE(SubmarineCameraKeepsTheLookWhenTheLagStopsCounting){
    SubmarineCamera camera = MakeCamera();
    camera.Start(1, 0, 0);
    Settle(camera);
    // The ship pitched up and the camera followed: 100 units of lag.
    for (int i = 0; i < 30; ++ i) camera.Step(0, 0, 100, 0, NO_TILT);
    BOOST_CHECK_EQUAL(camera.GetLagPitch(), 100);
    const int before = camera.GetAngles()[0];
    // The top view ignores the lag, so the move starts where the camera was looking, and the move goes on from there.
    camera.Step(SubmarineCamera::R2, 0, 100, 0, NO_TILT);
    BOOST_CHECK_EQUAL(camera.GetView(), 2);
    BOOST_CHECK_LE(std::abs(camera.GetAngles()[0] - before), 2);
}

BOOST_AUTO_TEST_CASE(SubmarineCameraEndsWithASwoop){
    SubmarineCamera camera = MakeCamera();
    camera.Start(1, 0, 0);
    Settle(camera);
    camera.End();
    // 0x1000 in steps of 16 is 256 frames, and a last one that sets the end.
    BOOST_CHECK_EQUAL(Settle(camera), 257);
    BOOST_CHECK_EQUAL(camera.GetDistance(), 10240);
    BOOST_CHECK_EQUAL(camera.GetLens(), 512);
    BOOST_CHECK_EQUAL(camera.GetAngles()[0], -512);
}

BOOST_AUTO_TEST_CASE(SubmarineCameraFollowsTheShipWhenItLiftsItsNose){
    SubmarineCamera camera = MakeCamera();
    camera.Start(1, -50, 0);
    Settle(camera, -50);
    camera.Nudge(16, false, -34);
    BOOST_CHECK_EQUAL(camera.GetLagPitch(), -34);
    camera.Nudge(0, true, 0);
    BOOST_CHECK_EQUAL(camera.GetLagPitch(), 0);
}
