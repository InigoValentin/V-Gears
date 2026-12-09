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

#include <algorithm>
#include <stdexcept>
#include <boost/test/unit_test.hpp>
#include "installer/formats/HighwayExe.h"
#include "modules/minigame/HighwayGame.h"

namespace{

    const uint32_t CODE = 0x64f000;
    const uint32_t DATA = 0x900000;

    void Write(ExeImage::Section& section, const uint32_t address, const uint32_t value, const int size){
        for (int i = 0; i < size; ++ i) section.data[address - section.address + i] = value >> (8 * i) & 0xFF;
    }

    void WriteText(ExeImage::Section& section, const uint32_t address, const std::string& text){
        std::copy(text.begin(), text.end(), section.data.begin() + (address - section.address));
    }

    /** An executable with made up numbers (minus one for the signed ones) and one model. */
    ExeImage MakeExe(){
        ExeImage::Section code{CODE, std::vector<uint8_t>(0x12000, 0)};
        ExeImage::Section data{DATA, std::vector<uint8_t>(0x1000, 0)};
        for (const HighwayExe::Operand& operand : HighwayExe::Operands())
            Write(code, operand.address, operand.is_signed ? 0xFFFFFFFF : 7, operand.size);
        // The lists of files of the road, the pieces of the background and the numbers that aren't whole.
        ExeImage::Section files{0x8ff000, std::vector<uint8_t>(0x1000, 0)};
        ExeImage::Section numbers{0x7ad000, std::vector<uint8_t>(0x1000, 0)};
        WriteText(files, 0x8ffa00, "NONE.RSD");
        WriteText(files, 0x8ffa10, "wxyz.rsd");
        WriteText(files, 0x8ffa20, "road.tim");
        WriteText(files, 0x8ffa30, "wall.tim");
        Write(files, 0x8ff708, 0x8ffa00, 4);
        Write(files, 0x8ff70c, 0x8ffa10, 4);
        Write(files, 0x8ff548, 0x8ffa20, 4);
        Write(files, 0x8ff578, 0x8ffa30, 4);
        const uint32_t background[] = {0x65911a, 0x659140, 0x659166, 0x65918c};
        for (int i = 0; i < 4; ++ i) Write(code, background[i], 20 + i, 4);
        Write(code, 0x659c2d, 0x40800000, 4);
        Write(code, 0x659c36, 0x40400000, 4);
        Write(code, 0x652b1d, 0x40a00000, 4);
        Write(code, 0x659ffd, 0x42200000, 4);
        Write(numbers, 0x7ad8e8, 0x42c80000, 4);
        WriteText(data, DATA + 0x800, "ABCD.HRC");
        WriteText(data, DATA + 0x810, "efgh");
        Write(data, 0x900264, DATA + 0x800, 4);
        Write(data, 0x900264 + 12, DATA + 0x810, 4);
        return ExeImage({numbers, code, files, data});
    }
}

BOOST_AUTO_TEST_CASE(HighwayExeReadsTheNumbersAndTheModels){
    const HighwayExe::Tables tables = HighwayExe::ReadTables(MakeExe());
    for (const HighwayExe::Operand& operand : HighwayExe::Operands())
        BOOST_CHECK_EQUAL(tables.rules.at(operand.name), operand.is_signed ? -1 : 7);
    BOOST_REQUIRE_EQUAL(tables.models.size(), 1u);
    BOOST_CHECK_EQUAL(tables.models[0].name, "abcd");
    BOOST_REQUIRE_EQUAL(tables.models[0].animations.size(), 1u);
    BOOST_CHECK_EQUAL(tables.models[0].animations[0], "efgh");
}

BOOST_AUTO_TEST_CASE(HighwayExeReadsTheFilesOfTheRoad){
    const HighwayExe::Tables tables = HighwayExe::ReadTables(MakeExe());
    BOOST_REQUIRE_EQUAL(tables.pieces.size(), 2u);
    BOOST_CHECK_EQUAL(tables.pieces[1], "wxyz");
    BOOST_REQUIRE_EQUAL(tables.asphalt.size(), 1u);
    BOOST_CHECK_EQUAL(tables.asphalt[0], "road");
    BOOST_REQUIRE_EQUAL(tables.barriers.size(), 1u);
    BOOST_CHECK_EQUAL(tables.barriers[0], "wall");
    BOOST_REQUIRE_EQUAL(tables.background.size(), 4u);
    BOOST_CHECK_EQUAL(tables.background[3], 23);
    BOOST_CHECK_EQUAL(tables.background_scale, 4.0f);
    BOOST_CHECK_EQUAL(tables.model_scale, 5.0f);
    BOOST_CHECK_EQUAL(tables.camera_fov, 40.0f);
    BOOST_CHECK_EQUAL(tables.piece_scale, 3.0f);
    BOOST_CHECK_EQUAL(tables.background_drop, 100.0f);
}

BOOST_AUTO_TEST_CASE(HighwayExeRejectsOtherVersions){
    BOOST_CHECK(!HighwayExe::IsKnownVersion(MakeExe()));
    BOOST_CHECK_THROW(HighwayExe::Read(MakeExe()), std::runtime_error);
    BOOST_CHECK_THROW(HighwayExe::ReadTables(ExeImage(std::vector<ExeImage::Section>())), std::runtime_error);
}

BOOST_AUTO_TEST_CASE(HighwayExeHasEveryRuleOfTheGame){
    std::vector<std::string> installed;
    for (const HighwayExe::Operand& operand : HighwayExe::Operands()){
        if (std::string(operand.name) != HighwayExe::TIMELINE_DELAY) installed.push_back(operand.name);
    }
    std::vector<std::string> needed = VGears::HighwayGame::Rules::Names();
    std::sort(installed.begin(), installed.end());
    std::sort(needed.begin(), needed.end());
    BOOST_CHECK_EQUAL_COLLECTIONS(installed.begin(), installed.end(), needed.begin(), needed.end());
}
