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
#include "installer/extractors/TutorialConverter.h"

BOOST_AUTO_TEST_SUITE(TutorialConverterSuite)

BOOST_AUTO_TEST_CASE(ConvertsTheCommands){
    // One tutorial that starts at 2: window, text "Aa", down, wait 30, confirm, end.
    const std::vector<uint8_t> data = {
      0x02, 0x00,
      0x12, 0x0A, 0x00, 0x14, 0x00,
      0x10, 0x21, 0x41, 0xE7, 0x41, 0xFF,
      0x03,
      0x00, 0x1E, 0x00,
      0x09,
      0x11
    };
    const std::string lua = TutorialConverter::Convert(data);
    BOOST_CHECK(lua.find("{\"window\", 10, 20}") != std::string::npos);
    BOOST_CHECK(lua.find("{\"text\", \"Aa\\na\"}") != std::string::npos);
    BOOST_CHECK(lua.find("{\"key\", \"DOWN\"}") != std::string::npos);
    BOOST_CHECK(lua.find("{\"wait\", 30}") != std::string::npos);
    BOOST_CHECK(lua.find("{\"key\", \"CONFIRM\"}") != std::string::npos);
    BOOST_CHECK(lua.find("{\"end\"}") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(RejectsTruncatedData){
    BOOST_CHECK(TutorialConverter::Convert({}).empty());
    BOOST_CHECK(TutorialConverter::Convert({0x02, 0x00, 0x10, 0x21}).empty());
}

BOOST_AUTO_TEST_CASE(NamesTheFileOfTheFields){
    BOOST_CHECK_EQUAL(TutorialConverter::FileOfField("junpb_2"), "junpb");
    BOOST_CHECK_EQUAL(TutorialConverter::FileOfField("mds7pb_2"), "mds7pb");
    BOOST_CHECK(TutorialConverter::FileOfField("md1stin").empty());
}

BOOST_AUTO_TEST_SUITE_END()
