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
#include "modules/minigame/SnowboardSky.h"

using VGears::SnowboardSky;

namespace{

    /** A panorama of eight textures of 128 pixels, in pieces of 64 by 128, with one band. */
    SnowboardSky::Settings Settings(){
        SnowboardSky::Settings settings;
        settings.panorama = {"a", "b", "c", "d", "e", "f", "g", "h"};
        settings.panorama_width = 1024;
        settings.angle_shift = 2;
        settings.panorama_top = -64;
        settings.strip_width = 64;
        settings.strip_height = 128;
        settings.band_offset = 96;
        SnowboardSky::Band band;
        band.top = -80;
        band.height = 80;
        settings.bands.push_back(band);
        return settings;
    }
}

BOOST_AUTO_TEST_CASE(SnowboardSkyPlacesTheBandsAndThePanorama){
    // Turned by half a turn: the column 512 of the panorama is at the left of the screen.
    const std::vector<SnowboardSky::Quad> quads = SnowboardSky::Layout(Settings(), 2048, 0);
    BOOST_REQUIRE_EQUAL(quads.size(), 1u + 5u);
    BOOST_CHECK_EQUAL(quads[0].texture, -1);
    BOOST_CHECK_EQUAL(quads[0].top, -64 + 96 - 80);
    BOOST_CHECK_EQUAL(quads[0].bottom, -64 + 96);
    BOOST_CHECK_EQUAL(quads[1].left, -160);
    BOOST_CHECK_EQUAL(quads[1].top, -64);
    BOOST_CHECK_EQUAL(quads[1].texture, 4);
    BOOST_CHECK_EQUAL(quads[1].u_left, 0.0f);
    BOOST_CHECK_EQUAL(quads[2].texture, 4);
    BOOST_CHECK_EQUAL(quads[2].u_left, 0.5f);
    BOOST_CHECK_EQUAL(quads[5].left, 96);
}

BOOST_AUTO_TEST_CASE(SnowboardSkyScrollsWithTheCamera){
    // Looking down by 40 moves the panorama up by 10 pixels; turning by -40 moves it left by 10 pixels.
    const std::vector<SnowboardSky::Quad> quads = SnowboardSky::Layout(Settings(), -40, 40);
    BOOST_CHECK_EQUAL(quads[1].top, -74);
    BOOST_CHECK_EQUAL(quads[1].left, -170);
    BOOST_CHECK_EQUAL(quads[1].texture, 0);
    BOOST_CHECK_EQUAL(quads[1].u_left, 0.0f);
    // The 12 bits ff7.exe keeps of the pitch make 4095 a little up, which it rounds to a pixel down.
    BOOST_CHECK_EQUAL(SnowboardSky::Layout(Settings(), 0, 4095)[1].top, -63);
    // Without a panorama, only the bands.
    SnowboardSky::Settings bands = Settings();
    bands.panorama.clear();
    BOOST_CHECK_EQUAL(SnowboardSky::Layout(bands, 0, 0).size(), 1u);
}

BOOST_AUTO_TEST_CASE(SnowboardSkyMeasuresTheCameraAsTheGame){
    int yaw = 0, pitch = 0;
    // Down the course, towards the viewer in the engine and away in the PlayStation: half a turn, as ff7.exe
    // starts.
    SnowboardSky::Angles(Ogre::Vector3(0, 0, 1), yaw, pitch);
    BOOST_CHECK_EQUAL(std::abs(yaw), 2048);
    BOOST_CHECK_EQUAL(pitch, 0);
    SnowboardSky::Angles(Ogre::Vector3(0, -1, 1), yaw, pitch);
    BOOST_CHECK_EQUAL(std::abs(yaw), 2048);
    BOOST_CHECK_EQUAL(pitch, 512);
}
