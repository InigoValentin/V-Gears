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
#include "installer/formats/ArenaData.h"

namespace{

    const uint32_t DATA = 0x900000;

    /** Writes a text in the encoding of the game: the character code minus 0x20, ended with 0xFF. */
    void WriteText(ExeImage::Section& section, const uint32_t address, const std::string& text){
        uint32_t i = address - section.address;
        for (const char c : text) section.data[i ++] = static_cast<uint8_t>(c - 0x20);
        section.data[i] = 0xFF;
    }
}

BOOST_AUTO_TEST_CASE(ArenaDataReadsTheTextsAndThePalettesOfTheSymbols){
    ExeImage::Section data{DATA, std::vector<uint8_t>(0x20000, 0)};
    WriteText(data, 0x9102a8, "          Earned Battle Points");
    WriteText(data, 0x9102c8, " Then, go for it!");
    for (uint32_t symbol = 0; symbol < ArenaData::SYMBOLS; ++ symbol){
        WriteText(data, 0x9102e8 + 32 * symbol, "   Handicap " + std::to_string(symbol));
        data.data[0x910230 - DATA + symbol] = static_cast<uint8_t>(symbol % 5);
    }
    const ArenaData::Data result = ArenaData::ReadExe(ExeImage({data}));
    // The spaces that centre the texts in the window of the game are not kept.
    BOOST_CHECK_EQUAL(result.earned_points, "Earned Battle Points");
    BOOST_CHECK_EQUAL(result.go_for_it, "Then, go for it!");
    BOOST_REQUIRE_EQUAL(result.handicaps.size(), ArenaData::SYMBOLS);
    BOOST_CHECK_EQUAL(result.handicaps[0], "Handicap 0");
    BOOST_CHECK_EQUAL(result.handicaps[23], "Handicap 23");
    BOOST_REQUIRE_EQUAL(result.palettes.size(), ArenaData::SYMBOLS);
    BOOST_CHECK_EQUAL(static_cast<int>(result.palettes[7]), 2);
    BOOST_CHECK(result.reels.empty());
}

BOOST_AUTO_TEST_CASE(ArenaDataWritesTheSetsAsLua){
    ArenaData::Data data;
    data.go_for_it = "Go";
    data.earned_points = "Earned";
    data.handicaps = {"A", "B"};
    data.palettes = {0, 3};
    for (size_t i = 0; i < ArenaData::ROWS * ArenaData::REELS; ++ i){
        ArenaData::Cell cell;
        cell.symbol = static_cast<uint8_t>(i % 24);
        cell.points = static_cast<uint32_t>(100 + i);
        data.reels.push_back(cell);
    }
    const std::string lua = ArenaData::ToLua(data);
    BOOST_CHECK(lua.find("ArenaData = {") != std::string::npos);
    BOOST_CHECK(lua.find("palettes = {0, 3}") != std::string::npos);
    // The first row of the only set has the reels 0 to 6, the second one starts with the reel 7.
    BOOST_CHECK(lua.find("{{0, 100}, {1, 101}, {2, 102}, {3, 103}, {4, 104}, {5, 105}, {6, 106}}") != std::string::npos);
    BOOST_CHECK(lua.find("{{7, 107}, {8, 108}") != std::string::npos);
}
