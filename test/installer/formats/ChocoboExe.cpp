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

#include <cstring>
#include <boost/test/unit_test.hpp>
#include "installer/formats/ChocoboExe.h"

namespace{

    void Put32(std::vector<uint8_t>& data, const size_t at, const uint32_t value){
        for (int i = 0; i < 4; ++ i) data[at + i] = static_cast<uint8_t>(value >> (8 * i));
    }

    void Put16(std::vector<uint8_t>& data, const size_t at, const int value){
        data[at] = static_cast<uint8_t>(value & 0xff);
        data[at + 1] = static_cast<uint8_t>(value >> 8);
    }

    ExeImage MakeExe(const bool right_code){
        ExeImage::Section code{0x7684f0, std::vector<uint8_t>(0x20, 0)};
        // mov eax, 0x3de at 0x7684f9, mov eax, 0x320 at 0x768500.
        code.data[9] = right_code ? 0xb8 : 0x90;
        Put32(code.data, 10, 0x3de);
        code.data[0x10] = 0xb8;
        Put32(code.data, 0x11, 0x320);
        ExeImage::Section data{0x962800, std::vector<uint8_t>(0x9400, 0)};
        const std::string names[] = {"CD.hrc", "DB.anm", "DC.anm", "DH.hrc", "DV.anm", "EA.hrc"};
        size_t at = 8;
        for (const std::string& name : names){
            std::memcpy(&data.data[at], name.c_str(), name.size() + 1);
            at += 8;
        }
        const char* path = "C:\\FF7\\chocobo\\ch_chr.cpp";
        std::memcpy(&data.data[at], path, std::strlen(path) + 1);
        // The classes, at 0x96baa0.
        const int classes[4][4] = {{2500, 500, 1700, 200}, {3000, 600, 2200, 300}, {3500, 700, 3000, 500}, {5000, 800, 4000, 500}};
        for (int c = 0; c < 4; ++ c) for (int i = 0; i < 4; ++ i) Put16(data.data, 0x96baa0 - 0x962800 + c * 8 + i * 2, classes[c][i]);
        return ExeImage({code, data});
    }
}

BOOST_AUTO_TEST_CASE(ChocoboExeReadsTheClassesTheSprintGuidesAndTheModels){
    const ChocoboExe::Tables tables = ChocoboExe::Read(MakeExe(true));
    BOOST_REQUIRE(tables.valid);
    BOOST_CHECK_EQUAL(tables.sprint_guide[0], 0x3de);
    BOOST_CHECK_EQUAL(tables.sprint_guide[1], 0x320);
    BOOST_REQUIRE_EQUAL(tables.classes.size(), 4u);
    BOOST_CHECK_EQUAL(tables.classes[2].dash_base, 3500);
    BOOST_CHECK_EQUAL(tables.classes[2].run_range, 500);
    BOOST_REQUIRE_EQUAL(tables.models.size(), 3u);
    BOOST_CHECK_EQUAL(tables.models[0].name, "cd");
    BOOST_REQUIRE_EQUAL(tables.models[0].animations.size(), 2u);
    BOOST_CHECK_EQUAL(tables.models[0].animations[1], "dc");
    BOOST_CHECK_EQUAL(tables.models[2].name, "ea");
}

BOOST_AUTO_TEST_CASE(ChocoboExeIsNotValidForAnotherVersion){
    BOOST_CHECK(!ChocoboExe::Read(MakeExe(false)).valid);
}
