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
#include <sstream>
#include "installer/extractors/WorldEncounterInstaller.h"

namespace{

    typedef std::vector<u8> Bytes;

    const size_t HEADER = 0xA0;
    const size_t RECORD = 32;
    const size_t SIZE = HEADER + 64 * RECORD;

    void Put16(Bytes& b, size_t at, unsigned v){b[at] = v & 0xFF; b[at + 1] = (v >> 8) & 0xFF;}

    std::string Attr(TiXmlElement* e, const std::string& name){
        const std::string* v = e->Attribute(name);
        return v == nullptr ? "<none>" : *v;
    }

    std::vector<TiXmlElement*> Children(TiXmlElement* parent, const std::string& name){
        std::vector<TiXmlElement*> list;
        for (TiXmlElement* e = parent->FirstChildElement(name); e != nullptr; e = e->NextSiblingElement(name)) list.push_back(e);
        return list;
    }

}

BOOST_AUTO_TEST_CASE(TestWorldEncountersTooShortGiveNothing){
    BOOST_CHECK(WorldEncounterInstaller::CreateEncounters(Bytes()) == nullptr);
    BOOST_CHECK(WorldEncounterInstaller::CreateEncounters(Bytes(SIZE - 1, 0)) == nullptr);
    BOOST_CHECK(WorldEncounterInstaller::CreateEncounters(Bytes(SIZE, 0)) != nullptr);
}

BOOST_AUTO_TEST_CASE(TestWorldEncountersHave64Records){
    std::unique_ptr<TiXmlElement> root = WorldEncounterInstaller::CreateEncounters(Bytes(SIZE, 0));
    BOOST_CHECK_EQUAL(root->ValueStr(), "world_encounters");
    const auto records = Children(root.get(), "record");
    BOOST_REQUIRE_EQUAL(records.size(), 64u);
    // 16 regions of 4 groups.
    BOOST_CHECK_EQUAL(Attr(records[0], "region"), "0");
    BOOST_CHECK_EQUAL(Attr(records[63], "region"), "15");
    // The walkability of each group of the region comes from a table of the executable.
    BOOST_CHECK_EQUAL(Attr(records[1], "terrain"), "9");
    BOOST_CHECK_EQUAL(Attr(records[3], "terrain"), "17");
    BOOST_CHECK_EQUAL(Attr(records[63], "terrain"), "0");
}

BOOST_AUTO_TEST_CASE(TestWorldEncountersRecordFields){
    Bytes data(SIZE, 0);
    // The record of the region 2, group 3.
    const size_t offset = HEADER + (2 * 4 + 3) * RECORD;
    data[offset] = 0x03;              // Enabled is the first bit only.
    data[offset + 1] = 40;            // Rate.
    Put16(data, offset + 2, 111);     // The first word.
    Put16(data, offset + 2 * 15, 0xFFFF);
    std::unique_ptr<TiXmlElement> root = WorldEncounterInstaller::CreateEncounters(data);
    TiXmlElement* record = Children(root.get(), "record")[2 * 4 + 3];
    BOOST_CHECK_EQUAL(Attr(record, "region"), "2");
    BOOST_CHECK_EQUAL(Attr(record, "enabled"), "1");
    BOOST_CHECK_EQUAL(Attr(record, "rate"), "40");
    // 15 words: from the 2nd to the 16th.
    const std::string words = Attr(record, "words");
    BOOST_CHECK_EQUAL(words.substr(0, 3), "111");
    BOOST_CHECK_EQUAL(words.substr(words.size() - 5), "65535");
    BOOST_CHECK_EQUAL(std::count(words.begin(), words.end(), ' '), 14);
}

BOOST_AUTO_TEST_CASE(TestWorldEncountersEnabledIsOnlyTheFirstBit){
    Bytes data(SIZE, 0);
    data[HEADER] = 0x02;
    data[HEADER + RECORD] = 0x01;
    std::unique_ptr<TiXmlElement> root = WorldEncounterInstaller::CreateEncounters(data);
    const auto records = Children(root.get(), "record");
    BOOST_CHECK_EQUAL(Attr(records[0], "enabled"), "0");
    BOOST_CHECK_EQUAL(Attr(records[1], "enabled"), "1");
}

BOOST_AUTO_TEST_CASE(TestWorldEncountersYuffieBattles){
    Bytes data(SIZE, 0);
    Put16(data, 4 * 2, 30);                 // The level of the third entry,
    Put16(data, 4 * 2 + 2, 0x0400 | 321);   // and its battle, with bits over the 10 of the battle that don't count.
    std::unique_ptr<TiXmlElement> root = WorldEncounterInstaller::CreateEncounters(data);
    const auto yuffie = Children(root.get(), "yuffie");
    BOOST_REQUIRE_EQUAL(yuffie.size(), 8u);
    BOOST_CHECK_EQUAL(Attr(yuffie[2], "level"), "30");
    BOOST_CHECK_EQUAL(Attr(yuffie[2], "battle"), "321");
}

BOOST_AUTO_TEST_CASE(TestWorldEncountersChocoboRatings){
    Bytes data(SIZE, 0);
    // The table starts at 0x20: a battle and a rating for each. A battle of 0, or of 1024 or more, is no entry.
    Put16(data, 0x20, 100); Put16(data, 0x22, 7);
    Put16(data, 0x24, 0);   Put16(data, 0x26, 9);
    Put16(data, 0x28, 1024); Put16(data, 0x2A, 9);
    Put16(data, 0x2C, 1023); Put16(data, 0x2E, 600);
    std::unique_ptr<TiXmlElement> root = WorldEncounterInstaller::CreateEncounters(data);
    const auto chocobos = Children(root.get(), "chocobo");
    BOOST_REQUIRE_EQUAL(chocobos.size(), 2u);
    BOOST_CHECK_EQUAL(Attr(chocobos[0], "battle"), "100");
    BOOST_CHECK_EQUAL(Attr(chocobos[0], "rating"), "7");
    BOOST_CHECK_EQUAL(Attr(chocobos[1], "battle"), "1023");
    BOOST_CHECK_EQUAL(Attr(chocobos[1], "rating"), "600");
}

BOOST_AUTO_TEST_CASE(TestWorldEncountersInstallWritesTheFile){
    const boost::filesystem::path dir = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
    boost::filesystem::create_directories(dir);
    WorldEncounterInstaller installer(dir.string() + "/");
    installer.Install(Bytes(SIZE, 0));
    const boost::filesystem::path file = dir / "world" / "world_encounters.xml";
    BOOST_REQUIRE(boost::filesystem::exists(file));
    std::ifstream in(file.string().c_str());
    std::stringstream text;
    text << in.rdbuf();
    BOOST_CHECK(text.str().find("<world_encounters>") != std::string::npos);
    // Data that is too short writes nothing.
    const boost::filesystem::path other = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
    boost::filesystem::create_directories(other);
    WorldEncounterInstaller(other.string() + "/").Install(Bytes(10, 0));
    BOOST_CHECK(!boost::filesystem::exists(other / "world" / "world_encounters.xml"));
    boost::filesystem::remove_all(dir);
    boost::filesystem::remove_all(other);
}
