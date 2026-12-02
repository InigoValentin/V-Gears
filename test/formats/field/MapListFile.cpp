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
#include "BinaryData.h"
#include "formats/field/MapListFile.h"

namespace{

    using BinaryData::Bytes;

    // The list of maps: the number of them, then the names, in 32 bytes each.
    Bytes MapList(const std::vector<std::string>& names, uint16_t count){
        Bytes data;
        BinaryData::Put16(data, count);
        for (const std::string& name : names) BinaryData::PutText(data, name, 32);
        return data;
    }

    std::vector<std::string> Import(const Bytes& data){
        VGears::MapListFile file(nullptr, "maps", 0, "test", true);
        VGears::MapListFileSerializer serializer;
        Ogre::DataStreamPtr stream = BinaryData::Stream(data);
        serializer.ImportMapListFile(stream, file);
        return file.GetMapList();
    }

}

BOOST_AUTO_TEST_CASE(TestMapListReadsTheNames){
    const std::vector<std::string> names = {"blackbg1", "startmap", "nrthmk"};
    BOOST_CHECK(Import(MapList(names, 3)) == names);
}

BOOST_AUTO_TEST_CASE(TestMapListSkipsEmptyNames){
    const std::vector<std::string> expected = {"first", "third"};
    BOOST_CHECK(Import(MapList({"first", "", "third"}, 3)) == expected);
}

BOOST_AUTO_TEST_CASE(TestMapListNameOf32CharactersIsKept){
    const std::string name(32, 'a');
    const std::vector<std::string> maps = Import(MapList({name}, 1));
    BOOST_REQUIRE_EQUAL(maps.size(), 1u);
    BOOST_CHECK_EQUAL(maps[0], name);
}

BOOST_AUTO_TEST_CASE(TestMapListWithoutMaps){
    BOOST_CHECK(Import(MapList({}, 0)).empty());
}

BOOST_AUTO_TEST_CASE(TestMapListCountBiggerThanTheDataGivesOnlyTheNamesThere){
    // The names that aren't in the data are empty, so they are skipped.
    const std::vector<std::string> expected = {"only"};
    BOOST_CHECK(Import(MapList({"only"}, 500)) == expected);
}

BOOST_AUTO_TEST_CASE(TestMapListEmptyData){
    BOOST_CHECK(Import(Bytes()).empty());
}
