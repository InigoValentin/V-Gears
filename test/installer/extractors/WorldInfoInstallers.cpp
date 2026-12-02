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
#include <tinyxml.h>
#include "installer/extractors/WorldAreaNameInstaller.h"
#include "installer/extractors/WorldParticleInstaller.h"
#include "installer/extractors/WorldTextInstaller.h"
#include "installer/extractors/ScopedLgp.h"
#include "TestLog.h"

namespace{

    typedef std::vector<u8> Bytes;

    struct Folder{
        boost::filesystem::path dir = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
        Folder(){boost::filesystem::create_directories(dir);}
        ~Folder(){boost::filesystem::remove_all(dir);}
        std::string Data() const{return dir.string() + "/";}
        std::string Read(const std::string& file) const{
            std::ifstream in((dir / file).string().c_str());
            std::stringstream text;
            text << in.rdbuf();
            return text.str();
        }
    };

    bool Has(const std::string& text, const std::string& part){return text.find(part) != std::string::npos;}

    // The messages of the world map: the table of 16 bit offsets of the 20 areas and then the names, each ended with 0xFF.
    Bytes Messages(const std::vector<std::string>& names){
        Bytes data(2 + 40, 0);
        data[0] = static_cast<u8>(names.size());
        for (size_t i = 0; i < names.size(); ++ i){
            data[2 + i * 2] = static_cast<u8>(data.size() & 0xFF);
            data[3 + i * 2] = static_cast<u8>(data.size() >> 8);
            for (const char c : names[i]) data.push_back(static_cast<u8>(c - 0x20));
            data.push_back(0xFF);
        }
        return data;
    }

    std::vector<std::string> Areas(){
        std::vector<std::string> names;
        for (int i = 0; i < 20; ++ i) names.push_back("Area " + std::to_string(i));
        return names;
    }

    void Put(Bytes& b, size_t at, uint32_t value, int bytes){
        if (b.size() < at + bytes) b.resize(at + bytes, 0);
        for (int i = 0; i < bytes; ++ i) b[at + i] = (value >> (8 * i)) & 0xFF;
    }

    // A Windows executable with a section that has the addresses of the tables of the particles.
    Bytes Exe(const Bytes& section){
        Bytes b(0x40, 0);
        Put(b, 0, 0x5A4D, 2);
        Put(b, 0x3C, 0x40, 4);
        const size_t pe = 0x40;
        Put(b, pe, 0x00004550, 4);
        Put(b, pe + 4, 0x14C, 2);
        Put(b, pe + 6, 1, 2);
        Put(b, pe + 20, 96, 2);
        const size_t optional = pe + 24;
        Put(b, optional, 0x010B, 2);
        Put(b, optional + 28, 0x400000, 4);
        const size_t header = optional + 96;
        size_t raw = (header + 40 + 15) & ~size_t(15);
        Put(b, header + 8, static_cast<uint32_t>(section.size()), 4);
        Put(b, header + 12, 0x55E000, 4);
        Put(b, header + 16, static_cast<uint32_t>(section.size()), 4);
        Put(b, header + 20, static_cast<uint32_t>(raw), 4);
        Put(b, header + 36, 0x20, 4);                  // The section has code.
        b.resize(raw + section.size(), 0);
        std::copy(section.begin(), section.end(), b.begin() + raw);
        return b;
    }

}

BOOST_AUTO_TEST_CASE(TestWorldAreaNamesAreReadFromTheMessages){
    const std::vector<std::string> names = WorldAreaNameInstaller::ReadNames(Messages(Areas()));
    BOOST_REQUIRE_EQUAL(names.size(), 20u);
    BOOST_CHECK_EQUAL(names[0], "Area 0");
    BOOST_CHECK_EQUAL(names[19], "Area 19");
}

BOOST_AUTO_TEST_CASE(TestWorldAreaNamesFromMessagesThatAreNotValidAreNothing){
    BOOST_CHECK(WorldAreaNameInstaller::ReadNames(Bytes()).empty());
    BOOST_CHECK(WorldAreaNameInstaller::ReadNames(Bytes(10, 0)).empty());
    // The table says that there are fewer than 20 areas.
    Bytes few = Messages(Areas());
    few[0] = 5;
    BOOST_CHECK(WorldAreaNameInstaller::ReadNames(few).empty());
    // The last name has no end mark.
    Bytes unfinished = Messages(Areas());
    unfinished.pop_back();
    BOOST_CHECK(WorldAreaNameInstaller::ReadNames(unfinished).empty());
}

BOOST_AUTO_TEST_CASE(TestWorldAreaNamesAreWrittenAsALuaTable){
    TestLog::Ensure();
    Folder folder;
    std::vector<std::string> names = Areas();
    names[3] = "The \"Cave\"";
    WorldAreaNameInstaller(folder.Data()).Install(Messages(names));
    const std::string lua = folder.Read("world/scripts/world_area_names.lua");
    BOOST_CHECK(Has(lua, "WorldAreaNames = {"));
    BOOST_CHECK(Has(lua, "[0] = \"Area 0\","));
    BOOST_CHECK(Has(lua, "[3] = \"The \\\"Cave\\\"\","));
}

BOOST_AUTO_TEST_CASE(TestWorldAreaNamesThatCannotBeReadAreNotWritten){
    Folder folder;
    WorldAreaNameInstaller(folder.Data()).Install(Bytes(3, 0));
    BOOST_CHECK(!boost::filesystem::exists(folder.dir / "world" / "scripts" / "world_area_names.lua"));
}

BOOST_AUTO_TEST_CASE(TestWorldTextsAreWrittenLikeTheTextsOfAField){
    TestLog::Ensure();
    Folder folder;
    // Messages: the table (one text at 4) and the text "Hi".
    Bytes messages = {1, 0, 4, 0, static_cast<u8>('H' - 0x20), static_cast<u8>('i' - 0x20), 0xFF};
    WorldTextInstaller(folder.Data()).Install(messages);
    const std::string xml = folder.Read("world/texts.xml");
    BOOST_CHECK(Has(xml, "<dialog name=\"world_0\">Hi</dialog>"));
}

BOOST_AUTO_TEST_CASE(TestWorldTextsTooShortAreNotWritten){
    Folder folder;
    WorldTextInstaller(folder.Data()).Install(Bytes{1});
    BOOST_CHECK(!boost::filesystem::exists(folder.dir / "world" / "texts.xml"));
}

BOOST_AUTO_TEST_CASE(TestWorldParticlesAreReadFromTheTablesOfTheExecutable){
    TestLog::Ensure();
    Folder folder;
    Bytes section(0x2000, 0);
    // The type 2 has the frame 9 and is flat; the frame 1 has the values 1 to 9.
    section[0x95EC78 - 0x95E000 + 2 * 4] = 9;
    section[0x95EC78 - 0x95E000 + 2 * 4 + 1] = 1;
    for (int v = 0; v < 9; ++ v) section[0x95ED68 - 0x95E000 + 12 + v] = static_cast<u8>(v + 1);
    const Bytes exe = Exe(section);
    const std::string exe_path = (folder.dir / "ff7.exe").string();
    std::ofstream(exe_path.c_str(), std::ios::binary).write(reinterpret_cast<const char*>(exe.data()), static_cast<std::streamsize>(exe.size()));
    WorldParticleInstaller(folder.Data()).Install(exe_path);
    TiXmlDocument doc((folder.dir / "world" / "particles.xml").string());
    BOOST_REQUIRE(doc.LoadFile());
    TiXmlElement* root = doc.RootElement();
    BOOST_REQUIRE(root != nullptr);
    BOOST_CHECK_EQUAL(root->ValueStr(), "particles");
    int types = 0, frames = 0;
    TiXmlElement* flat_type = nullptr;
    TiXmlElement* second_frame = nullptr;
    for (TiXmlElement* e = root->FirstChildElement(); e != nullptr; e = e->NextSiblingElement()){
        if (e->ValueStr() == "type"){
            if (types ++ == 2) flat_type = e;
        }
        else if (frames ++ == 1) second_frame = e;
    }
    BOOST_CHECK_EQUAL(types, 60);
    BOOST_CHECK_EQUAL(frames, 145);
    BOOST_REQUIRE(flat_type != nullptr && second_frame != nullptr);
    BOOST_CHECK_EQUAL(*flat_type->Attribute(std::string("frame")), "9");
    BOOST_CHECK_EQUAL(*flat_type->Attribute(std::string("flat")), "1");
    BOOST_CHECK_EQUAL(*second_frame->Attribute(std::string("values")), "1 2 3 4 5 6 7 8 9");
}

BOOST_AUTO_TEST_CASE(TestWorldParticlesWithoutAnExecutableAreNotWritten){
    TestLog::Ensure();
    Folder folder;
    WorldParticleInstaller(folder.Data()).Install((folder.dir / "missing.exe").string());
    BOOST_CHECK(!boost::filesystem::exists(folder.dir / "world" / "particles.xml"));
    // An executable whose code is too small to be the one of the game.
    const Bytes exe = Exe(Bytes(0x100, 0));
    const std::string exe_path = (folder.dir / "small.exe").string();
    std::ofstream(exe_path.c_str(), std::ios::binary).write(reinterpret_cast<const char*>(exe.data()), static_cast<std::streamsize>(exe.size()));
    WorldParticleInstaller(folder.Data()).Install(exe_path);
    BOOST_CHECK(!boost::filesystem::exists(folder.dir / "world" / "particles.xml"));
}
