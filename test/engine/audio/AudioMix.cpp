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
#include "engine/audio/AudioMix.h"

BOOST_AUTO_TEST_CASE(TestAudioMixValues){
    BOOST_CHECK_EQUAL(AudioMix::Gain(0), 0.0f);
    BOOST_CHECK_EQUAL(AudioMix::Gain(127), 1.0f);
    BOOST_CHECK_CLOSE(AudioMix::Gain(64), 0.367f, 0.01f);
    BOOST_CHECK(AudioMix::Gain(72) > AudioMix::Gain(64));
    BOOST_CHECK_EQUAL(AudioMix::Pitch(0), 1.0f);
    BOOST_CHECK_EQUAL(AudioMix::Pitch(-128), 0.5f);
    BOOST_CHECK_EQUAL(AudioMix::Pitch(127), 2.0f);
    BOOST_CHECK_EQUAL(AudioMix::Pan(64), 0.0f);
    BOOST_CHECK_EQUAL(AudioMix::Pan(0), -1.0f);
    BOOST_CHECK_EQUAL(AudioMix::Pan(127), 1.0f);
}

BOOST_AUTO_TEST_CASE(TestAudioMixRamp){
    AudioMix::Ramp ramp(127.0f);
    BOOST_CHECK(!ramp.Update(1.0f));
    BOOST_CHECK(!ramp.IsMoving());
    ramp.Set(27.0f, 2.0f);
    BOOST_CHECK(ramp.IsMoving());
    BOOST_CHECK(ramp.Update(1.0f));
    BOOST_CHECK_CLOSE(ramp.Get(), 77.0f, 0.01f);
    BOOST_CHECK(ramp.Update(5.0f));
    BOOST_CHECK_EQUAL(ramp.Get(), 27.0f);
    BOOST_CHECK(!ramp.Update(1.0f));
    ramp.Set(100.0f);
    BOOST_CHECK_EQUAL(ramp.Get(), 100.0f);
}

BOOST_AUTO_TEST_CASE(TestAudioMixVolumeOverTheMaximumIsTheFullGain){
    BOOST_CHECK_EQUAL(AudioMix::Gain(127.0f), 1.0f);
    BOOST_CHECK_EQUAL(AudioMix::Gain(128.0f), 1.0f);
    BOOST_CHECK_EQUAL(AudioMix::Gain(1000.0f), 1.0f);
    // Below zero there is nothing.
    BOOST_CHECK_EQUAL(AudioMix::Gain(-5.0f), 0.0f);
}
