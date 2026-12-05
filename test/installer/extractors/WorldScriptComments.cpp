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

#include <boost/filesystem.hpp>
#include <boost/test/unit_test.hpp>
#include <fstream>
#include "installer/extractors/WorldScriptComments.h"

namespace{

    // An event file with only the table of functions: the type of each one.
    std::vector<u8> Types(const std::vector<unsigned>& types){
        std::vector<u8> data(256 * 4, 0);
        for (size_t i = 0; i < types.size(); ++ i){
            data[i * 4] = types[i] & 0xFF;
            data[i * 4 + 1] = (types[i] >> 8) & 0xFF;
        }
        return data;
    }

    bool Has(const std::string& text, const std::string& part){return text.find(part) != std::string::npos;}

    unsigned Entity(unsigned type, unsigned function){return (1u << 14) | (type << 8) | function;}
}

BOOST_AUTO_TEST_CASE(TestWorldScriptCommentsHeaders){
    const WorldScriptComments comments({}, {});
    const unsigned mesh = (2u << 14) | ((5 * 36 + 7) << 4) | 3u;
    std::vector<std::string> functions = {"a\n", "b\n", "c\n", "d\n", ""};
    comments.Annotate(Types({0, Entity(3, 4), mesh, Entity(10, 28), 7}), functions, "wm0");
    BOOST_CHECK(Has(functions[0], "-- System function 0: when the map is loaded.\na\n"));
    BOOST_CHECK(Has(functions[1], "-- Highwind (type 3), function 4: when the player presses the button next to it."));
    BOOST_CHECK(Has(functions[2], "-- When the player walks on the trigger 3 of the mesh at column 7, row 5."));
    BOOST_CHECK(Has(functions[3], "-- Diamond Weapon (type 10), function 28.\n"));
    BOOST_CHECK(functions[4].empty());
}

BOOST_AUTO_TEST_CASE(TestWorldScriptCommentsCalls){
    const WorldScriptComments comments({{7, "Hello"}}, {{{2, 1}, "somewhere"}});
    std::vector<std::string> functions = {
        "    SetWindowMessage(7);\n    EnterFieldScene(2, 1);\n    CallFunction(3, 20);\n    CallFunction(65535, 0);\n"
        "    SetWindowMessage(99);\n    LoadModel(3); -- Highwind\n"
        "    if not (DistanceToEntity(10) < 5) then goto label_0x1 end\n",
        "    Wait();\n"
    };
    comments.Annotate(Types({0, Entity(3, 20)}), functions, "wm0");
    BOOST_CHECK(Has(functions[0], "SetWindowMessage(7); -- Hello\n"));
    BOOST_CHECK(Has(functions[0], "EnterFieldScene(2, 1); -- field somewhere\n"));
    BOOST_CHECK(Has(functions[0], "CallFunction(3, 20); -- Highwind, world_function_1\n"));
    BOOST_CHECK(Has(functions[0], "CallFunction(65535, 0); -- system function 0, world_function_0\n"));
    BOOST_CHECK(Has(functions[0], "SetWindowMessage(99);\n"));
    BOOST_CHECK(Has(functions[0], "LoadModel(3); -- Highwind\n"));
    BOOST_CHECK(Has(functions[0], "then goto label_0x1 end -- Diamond Weapon\n"));
    BOOST_CHECK(Has(functions[1], "-- Called by world_function_0.\n    Wait();\n"));
}

BOOST_AUTO_TEST_CASE(TestWorldScriptCommentsMessages){
    const boost::filesystem::path path
      = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path("vgears-%%%%-%%%%.xml");
    {
        std::ofstream file(path.string());
        file << "<texts>\n<dialog name=\"world_3\"><character id=\"2\" /> &quot;Hi&quot;\nthere<next_page />"
          "<colour value=\"1 1 1\">[A]</colour> <image sprite=\"ButtonX\" /></dialog>\n<dialog name=\"world_4\">"
          << std::string(80, 'a') << ' ' << std::string(80, 'b') << "</dialog>\n</texts>\n";
    }
    const WorldScriptComments::Messages messages = WorldScriptComments::ReadMessages(path.string());
    boost::filesystem::remove(path);
    BOOST_CHECK_EQUAL(messages.at(3), "{Tifa} \"Hi\" there / [A] [button]");
    BOOST_CHECK_EQUAL(messages.at(4), std::string(80, 'a') + "...");
    BOOST_CHECK(WorldScriptComments::ReadMessages(path.string()).empty());
}

BOOST_AUTO_TEST_CASE(TestWorldScriptCommentsPlaces){
    // Two destinations of the first record.
    std::vector<u8> table(24, 0);
    table[6] = 1;
    table[12 + 6] = 2;
    const WorldScriptComments::Places places = WorldScriptComments::ReadPlaces(table, {"", "first", "second"});
    BOOST_CHECK_EQUAL(places.at({1, 0}), "first");
    BOOST_CHECK_EQUAL(places.at({1, 1}), "second");
}
