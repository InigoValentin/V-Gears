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

#include <cstdlib>
#include <boost/test/unit_test.hpp>
#include "modules/minigame/SubmarineShake.h"

using namespace VGears;

namespace{
    SubmarineShake MakeShake(){
        SubmarineShake shake;
        BOOST_REQUIRE(shake.SetUp({
          {"shake", 512}, {"shake_mine", 6}, {"shake_end", 2}, {"shake_decay", -128}, {"shake_end_decay", -16},
          {"shake_step_x", 1651}, {"shake_step_y", 1571}, {"shake_shift", 8}
        }));
        return shake;
    }

    int Largest(SubmarineShake& shake, const int frames){
        int largest = 0;
        for (int i = 0; i < frames; ++ i){
            shake.Step();
            largest = std::max(largest, std::max(std::abs(shake.GetOffset()[0]), std::abs(shake.GetOffset()[1])));
        }
        return largest;
    }
}

BOOST_AUTO_TEST_CASE(SubmarineShakeNeedsItsNumbers){
    SubmarineShake shake;
    BOOST_CHECK(!shake.SetUp({{"shake", 512}}));
}

BOOST_AUTO_TEST_CASE(SubmarineShakeIsStillWithoutAHit){
    SubmarineShake shake = MakeShake();
    BOOST_CHECK_EQUAL(Largest(shake, 30), 0);
}

BOOST_AUTO_TEST_CASE(SubmarineShakeOfAShotIsSmallAndShort){
    SubmarineShake shake = MakeShake();
    shake.Hit();
    BOOST_CHECK_EQUAL(shake.GetAmplitude(), 512);
    // 512 times a sine and scaled by 256 is two pixels at most.
    const int largest = Largest(shake, 4);
    BOOST_CHECK_GE(largest, 1);
    BOOST_CHECK_LE(largest, 2);
    // It goes down by 128 a frame, so in 4 frames the amplitude is gone.
    BOOST_CHECK_EQUAL(shake.GetAmplitude(), 0);
    BOOST_CHECK_EQUAL(Largest(shake, 10), 0);
}

BOOST_AUTO_TEST_CASE(SubmarineShakeOfAMineIsLargerAndLongerThanOfAShot){
    SubmarineShake shake = MakeShake();
    shake.Hit(shake.GetMine());
    BOOST_CHECK_EQUAL(shake.GetAmplitude(), 3072);
    const int largest = Largest(shake, 6);
    BOOST_CHECK_GE(largest, 8);
    BOOST_CHECK_LE(largest, 12);
    int frames = 6;
    while (shake.GetAmplitude() > 0 && frames < 100){
        shake.Step();
        ++ frames;
    }
    // 3072 in steps of 128 is 24 frames.
    BOOST_CHECK_EQUAL(frames, 24);
}

BOOST_AUTO_TEST_CASE(SubmarineShakeTurnsInBothDirections){
    SubmarineShake shake = MakeShake();
    shake.Hit(6);
    bool left = false;
    bool right = false;
    bool up = false;
    bool down = false;
    for (int i = 0; i < 10; ++ i){
        shake.Step();
        left = left || shake.GetOffset()[0] < 0;
        right = right || shake.GetOffset()[0] > 0;
        up = up || shake.GetOffset()[1] < 0;
        down = down || shake.GetOffset()[1] > 0;
    }
    BOOST_CHECK(left && right && up && down);
}

BOOST_AUTO_TEST_CASE(SubmarineShakeOfAWreckGoesDownSlowly){
    SubmarineShake shake = MakeShake();
    shake.Destroyed();
    BOOST_CHECK_EQUAL(shake.GetAmplitude(), 1024);
    int frames = 0;
    while (shake.GetAmplitude() > 0 && frames < 1000){
        shake.Step();
        ++ frames;
    }
    // 1024 in steps of 16.
    BOOST_CHECK_EQUAL(frames, 64);
}

BOOST_AUTO_TEST_CASE(SubmarineShakeCanBeStopped){
    SubmarineShake shake = MakeShake();
    shake.Hit(6);
    shake.Step();
    shake.Reset();
    BOOST_CHECK_EQUAL(shake.GetAmplitude(), 0);
    BOOST_CHECK_EQUAL(shake.GetOffset()[0], 0);
    BOOST_CHECK_EQUAL(shake.GetOffset()[1], 0);
}
