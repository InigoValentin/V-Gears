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

#include <string>
#include <vector>
#include <boost/test/unit_test.hpp>
#include "installer/formats/ChocoboTrack.h"

namespace{

    void Text(std::vector<uint8_t>& data, const std::string& text){data.insert(data.end(), text.begin(), text.end());}

    void Put16(std::vector<uint8_t>& data, const int value){
        data.push_back(static_cast<uint8_t>(value & 0xFF));
        data.push_back(static_cast<uint8_t>((value >> 8) & 0xFF));
    }

    /** One track, with the given tag letter: a guide, a triangle followed by junk, a quad and a sprite. */
    void MakeTrack(std::vector<uint8_t>& data, const char letter){
        const std::string tag(1, letter);
        Put16(data, 1);
        for (const int v : {-5, 10, -20, 0, 7, 10, -20, 0}) Put16(data, v);
        data.insert(data.end(), 8, 0x11);
        Text(data, tag + "GUIDE");
        for (const int c : {10, 20, 30, 40, 0xfe, 2, 3, 4}) data.push_back(static_cast<uint8_t>(c));
        Text(data, tag + "MAPPOINTE");
        Put16(data, 2);
        data.insert(data.end(), 4, 0);
        Text(data, tag + "MAPTABLE");
        Put16(data, 1);
        data.insert(data.end(), 4, 0);
        Text(data, tag + "DOMEG3");
        Put16(data, 0);
        Text(data, tag + "DG3");
        Put16(data, 2);
        // A triangle, and what was in memory.
        for (int v = 0; v < 3; ++ v){
            for (const int c : {100 * v, -50, 3 * v}) Put16(data, c);
            // The bytes of colour of the vertices: 11 12, 21 22, 31 32.
            Put16(data, (11 + 10 * v) | (12 + 10 * v) << 8);
        }
        for (const int c : {10, 20, 30, 0x32}) data.push_back(static_cast<uint8_t>(c));
        data.insert(data.end(), 28, 'a');
        Text(data, tag + "DG4");
        Put16(data, 1);
        for (int v = 0; v < 4; ++ v){
            for (const int c : {v, v * 2, -v}) Put16(data, c);
            Put16(data, 0);
        }
        data.insert(data.end(), 4, 0);
        for (const int c : {200, 100, 50, 0x38}) data.push_back(static_cast<uint8_t>(c));
        Text(data, tag + "SPRITE");
        Put16(data, 1);
        data.insert(data.end(), 40, 7);
    }
}

BOOST_AUTO_TEST_CASE(TestChocoboTrackReadsBothTracks){
    std::vector<uint8_t> data;
    MakeTrack(data, 'L');
    Text(data, "SHORT");
    MakeTrack(data, 'S');
    Text(data, "END");
    const auto tracks = ChocoboTrack::Read(data);
    for (const auto& track : tracks){
        BOOST_REQUIRE_EQUAL(track.guides.size(), 1u);
        BOOST_CHECK_EQUAL(track.guides[0].left[0], -5);
        BOOST_CHECK_EQUAL(track.guides[0].right[0], 7);
        BOOST_CHECK_EQUAL(track.guides[0].left[2], -20);
        BOOST_REQUIRE_EQUAL(track.lanes.size(), 1u);
        BOOST_CHECK_EQUAL(track.lanes[0][3], 40);
        BOOST_CHECK_EQUAL(track.lanes[0][4], 0xfe);
        // The triangle, and the quad, but not the memory after the triangle.
        BOOST_REQUIRE_EQUAL(track.polygons.size(), 2u);
        BOOST_CHECK(!track.polygons[0].quad);
        BOOST_CHECK(track.polygons[0].translucent);
        BOOST_CHECK_EQUAL(static_cast<int>(track.polygons[0].colour[1]), 20);
        BOOST_CHECK_EQUAL(track.polygons[0].vertices[2][0], 200);
        // The colours of the vertices: the first from bytes 24 to 26, the second from 6, 7 and 14, the third 22, 23, 15.
        BOOST_CHECK_EQUAL(static_cast<int>(track.polygons[0].colours[0][2]), 30);
        BOOST_CHECK_EQUAL(static_cast<int>(track.polygons[0].colours[1][0]), 11);
        BOOST_CHECK_EQUAL(static_cast<int>(track.polygons[0].colours[1][1]), 12);
        BOOST_CHECK_EQUAL(static_cast<int>(track.polygons[0].colours[1][2]), 21);
        BOOST_CHECK_EQUAL(static_cast<int>(track.polygons[0].colours[2][0]), 31);
        BOOST_CHECK_EQUAL(static_cast<int>(track.polygons[0].colours[2][1]), 32);
        BOOST_CHECK_EQUAL(static_cast<int>(track.polygons[0].colours[2][2]), 22);
        BOOST_CHECK(track.polygons[1].quad);
        BOOST_CHECK(!track.polygons[1].translucent);
        BOOST_CHECK_EQUAL(static_cast<int>(track.polygons[1].colour[0]), 200);
        BOOST_CHECK_EQUAL(track.polygons[1].vertices[3][1], 6);
        BOOST_CHECK_EQUAL(track.sprites.size(), 1u);
    }
}

BOOST_AUTO_TEST_CASE(TestChocoboTrackRejectsAFileWithoutTheShortTrack){
    std::vector<uint8_t> data;
    MakeTrack(data, 'L');
    Text(data, "END");
    BOOST_CHECK_THROW(ChocoboTrack::Read(data), std::runtime_error);
}
