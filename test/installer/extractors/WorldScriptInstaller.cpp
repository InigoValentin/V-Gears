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
#include "LgpBuilder.h"
#include "TestLog.h"
#include "installer/extractors/WorldArchive.h"
#include "installer/extractors/WorldScriptInstaller.h"

namespace{

    typedef std::vector<u8> Bytes;

    // An event file with only the table of functions: the type of each one (the first of the 4 bytes of an entry).
    Bytes Events(const std::vector<std::pair<int, unsigned>>& types){
        Bytes data(256 * 4, 0);
        for (const auto& t : types){
            data[t.first * 4] = t.second & 0xFF;
            data[t.first * 4 + 1] = (t.second >> 8) & 0xFF;
        }
        return data;
    }

    std::vector<bool> Generated(const std::vector<int>& functions){
        std::vector<bool> generated(256, false);
        for (int f : functions) generated[f] = true;
        return generated;
    }

    bool Has(const std::string& text, const std::string& part){return text.find(part) != std::string::npos;}

    // A record of the table of fields: x, y, triangle, field id, direction, in the first scenario.
    void Record(Bytes& table, size_t record, size_t scenario, int x, int y, int triangle, unsigned field, unsigned direction){
        const size_t o = record * 24 + scenario * 12;
        auto put = [&table](size_t at, unsigned v){table[at] = v & 0xFF; table[at + 1] = (v >> 8) & 0xFF;};
        put(o, static_cast<unsigned>(x) & 0xFFFF);
        put(o + 2, static_cast<unsigned>(y) & 0xFFFF);
        put(o + 4, static_cast<unsigned>(triangle) & 0xFFFF);
        put(o + 6, field);
        table[o + 8] = direction;
    }

}

BOOST_AUTO_TEST_CASE(TestWorldScriptInstallerEventFileNames){
    BOOST_CHECK(WorldScriptInstaller::IsEventFile("wm0.ev"));
    BOOST_CHECK(WorldScriptInstaller::IsEventFile("wm2.ev"));
    BOOST_CHECK(WorldScriptInstaller::IsEventFile("wm10.ev"));
    BOOST_CHECK(!WorldScriptInstaller::IsEventFile("wm.ev"));
    BOOST_CHECK(!WorldScriptInstaller::IsEventFile("wmx.ev"));
    BOOST_CHECK(!WorldScriptInstaller::IsEventFile("wm0.evx"));
    BOOST_CHECK(!WorldScriptInstaller::IsEventFile("wm0.map"));
    BOOST_CHECK(!WorldScriptInstaller::IsEventFile("xx0.ev"));
    BOOST_CHECK(!WorldScriptInstaller::IsEventFile("field.tbl"));
    BOOST_CHECK(!WorldScriptInstaller::IsEventFile(""));
    // The names are in lower case.
    BOOST_CHECK(!WorldScriptInstaller::IsEventFile("WM0.EV"));
}

BOOST_AUTO_TEST_CASE(TestWorldScriptInstallerFieldTableSize){
    BOOST_CHECK_EQUAL(WorldScriptInstaller::FIELD_TABLE_SIZE, 64u * 24u);
}

BOOST_AUTO_TEST_CASE(TestWorldScriptInstallerMeshFunctions){
    // Functions whose type has the two upper bits at 2 are of a mesh: bits 4 to 13 are the mesh and the low 4 bits the
    // event.
    std::ostringstream out;
    const unsigned type = (2u << 14) | (37u << 4) | 3u;
    WorldScriptInstaller::WriteMeshFunctions(out, Events({{5, type}}), Generated({5}));
    const std::string text = out.str();
    BOOST_CHECK(Has(text, "System.WorldMap.triangle_functions[37] = System.WorldMap.triangle_functions[37] or {}"));
    BOOST_CHECK(Has(text, "System.WorldMap.triangle_functions[37][3] = 5"));
}

BOOST_AUTO_TEST_CASE(TestWorldScriptInstallerMeshFunctionsSkipWhatIsNotValid){
    std::ostringstream out;
    const Bytes events = Events({
        {1, (2u << 14) | (40u << 4) | 5u},            // Event 5 doesn't exist: only 0 to 4.
        {2, (2u << 14) | (1010u << 4)},               // Mesh 1010 is outside of the 36 x 28 blocks.
        {3, (1u << 14)},                              // Not a mesh function.
        {4, (2u << 14) | (3u << 4)},                  // Valid, but the script of the function was not generated.
    });
    WorldScriptInstaller::WriteMeshFunctions(out, events, Generated({1, 2, 3}));
    BOOST_CHECK(out.str().empty());
}

BOOST_AUTO_TEST_CASE(TestWorldScriptInstallerEntityAndSystemFunctions){
    std::ostringstream out;
    // An entity function: the kind 1, the type of the entity in bits 8 to 13 and the event in the low byte.
    const unsigned entity = (1u << 14) | (9u << 8) | 4u;
    const Bytes events = Events({{7, entity}, {8, 12}, {9, (1u << 14) | (9u << 8) | 6u}});
    WorldScriptInstaller::WriteEntityFunctions(out, events, Generated({7, 8, 9}));
    const std::string text = out.str();
    BOOST_CHECK(Has(text, "System.WorldMap.entity_functions = {}"));
    BOOST_CHECK(Has(text, "System.WorldMap.system_functions = {}"));
    // The functions of the system have a type that is just a number.
    BOOST_CHECK(Has(text, "System.WorldMap.system_functions[12] = 8"));
    BOOST_CHECK(Has(text, "System.WorldMap.entity_functions[9][4] = 7"));
    BOOST_CHECK(Has(text, "System.WorldMap.entity_functions[9][6] = 9"));
    // The table of an entity is created once for each function, with "or {}" so they share it.
    BOOST_CHECK(Has(text, "System.WorldMap.entity_functions[9] = System.WorldMap.entity_functions[9] or {}"));
}

BOOST_AUTO_TEST_CASE(TestWorldScriptInstallerFunctionsThatWereNotGeneratedAreNotListed){
    std::ostringstream out;
    WorldScriptInstaller::WriteEntityFunctions(out, Events({{7, (1u << 14) | 4u}, {8, 5}}), Generated({}));
    BOOST_CHECK(!Has(out.str(), "[7]"));
    BOOST_CHECK(!Has(out.str(), "= 8"));
}

BOOST_AUTO_TEST_CASE(TestWorldScriptInstallerFieldTable){
    Bytes table(WorldScriptInstaller::FIELD_TABLE_SIZE, 0);
    Record(table, 2, 0, 256, -128, 7, 1, 64);
    Record(table, 2, 1, 0, 0, -1, 2, 128);
    std::ostringstream out;
    WorldScriptInstaller::WriteFieldTable(
      out, table, {"zero", "first", "second"}, {{1, 1.0f}, {2, 2.0f}}, {"first", "second"}
    );
    const std::string text = out.str();
    BOOST_CHECK(Has(text, "System.WorldMap.field_table = {}"));
    // The table is numbered from 1, and the position is divided by 128 times the scale of the field.
    BOOST_CHECK(Has(text, "System.WorldMap.field_table[3][0] = {field = \"first\", x = 2, y = -1, triangle = 7, direction = 90}"));
    BOOST_CHECK(Has(text, "System.WorldMap.field_table[3][1] = {field = \"second\", x = 0, y = 0, triangle = -1, direction = 180}"));
    BOOST_CHECK(Has(text, "System.WorldMap.field_table[3] = System.WorldMap.field_table[3] or {}"));
}

BOOST_AUTO_TEST_CASE(TestWorldScriptInstallerFieldTableSkipsFieldsThatWereNotConverted){
    Bytes table(WorldScriptInstaller::FIELD_TABLE_SIZE, 0);
    Record(table, 0, 0, 1, 1, 1, 1, 0);      // Converted, but with no scale.
    Record(table, 1, 0, 1, 1, 1, 2, 0);      // Not converted.
    Record(table, 2, 0, 1, 1, 1, 99, 0);     // A field that doesn't exist.
    Record(table, 3, 0, 1, 1, 1, 1, 0);      // With a scale that isn't positive.
    std::ostringstream out;
    WorldScriptInstaller::WriteFieldTable(out, table, {"a", "b", "c"}, {{1, 0.0f}}, {"b"});
    BOOST_CHECK(!Has(out.str(), "field_table["));
    BOOST_CHECK(Has(out.str(), "System.WorldMap.field_table = {}"));
}

namespace{

    // An event file: the table of the 256 functions (type and position of the code) and the code of the functions 1 and
    // 2. The function 1 is of the entity 3 (event 4) and waits, and the function 2 is of the system.
    std::string Events(){
        std::string data(1024, '\0');
        auto put = [&data](size_t at, unsigned v){data[at] = static_cast<char>(v & 0xFF); data[at + 1] = static_cast<char>(v >> 8);};
        put(1 * 4, (1u << 14) | (3u << 8) | 4u);
        put(1 * 4 + 2, 0);
        put(2 * 4, 12u);
        put(2 * 4 + 2, 2);
        // Words of code: 0x306 (Wait), 0x203 (return) for the first, 0x32D, 0x203 for the second.
        for (unsigned word : {0x306u, 0x203u, 0x32Du, 0x203u}){
            data.push_back(static_cast<char>(word & 0xFF));
            data.push_back(static_cast<char>(word >> 8));
        }
        return data;
    }

    std::string FieldTable(){return std::string(WorldScriptInstaller::FIELD_TABLE_SIZE, '\0');}

    struct Folder{
        boost::filesystem::path dir = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
        Folder(){boost::filesystem::create_directories(dir);}
        ~Folder(){boost::filesystem::remove_all(dir);}
        std::string Data() const{return dir.string() + "/";}
    };

    // Writes the archive and runs the installer on it.
    bool Install(
      const Folder& folder, const std::vector<std::pair<std::string, std::string>>& files, std::string& error
    ){
        TestLog::Ensure();
        const boost::filesystem::path path = folder.dir / "world.lgp";
        const LgpBuilder::Bytes lgp = LgpBuilder::Lgp(files);
        std::ofstream(path.string().c_str(), std::ios::binary).write(
          reinterpret_cast<const char*>(lgp.data()), static_cast<std::streamsize>(lgp.size())
        );
        WorldArchive archive(path.string());
        WorldScriptInstaller installer(folder.Data());
        return installer.Install(archive, {"zero", "first"}, {{1, 1.0f}}, {"first"}, error);
    }

    std::string ReadScript(const Folder& folder, const std::string& name){
        std::ifstream in((folder.dir / "world" / "scripts" / name).string().c_str());
        std::stringstream text;
        text << in.rdbuf();
        return text.str();
    }

}

BOOST_AUTO_TEST_CASE(TestWorldScriptInstallerInstallsTheScripts){
    Folder folder;
    std::string error;
    BOOST_REQUIRE_MESSAGE(Install(folder, {{"WM0.EV", Events()}, {"FIELD.TBL", FieldTable()}}, error), error);
    const std::string script = ReadScript(folder, "wm0.lua");
    BOOST_CHECK(Has(script, "-- Decompiled from the user's WM0.EV data."));
    BOOST_CHECK(Has(script, "System.WorldMap.world_function_1 = function(self)"));
    BOOST_CHECK(Has(script, "System.WorldMap.world_function_2 = function(self)"));
    BOOST_CHECK(Has(script, "Wait();"));
    BOOST_CHECK(Has(script, "WaitForWindowReady();"));
    BOOST_CHECK(Has(script, "System.WorldMap.entity_functions[3][4] = 1"));
    BOOST_CHECK(Has(script, "System.WorldMap.system_functions[12] = 2"));
    BOOST_CHECK(Has(script, "System.WorldMap.field_table = {}"));
}

BOOST_AUTO_TEST_CASE(TestWorldScriptInstallerWritesAScriptForEachEventFile){
    Folder folder;
    std::string error;
    BOOST_REQUIRE(Install(folder, {{"WM0.EV", Events()}, {"wm2.ev", Events()}, {"FIELD.TBL", FieldTable()}}, error));
    BOOST_CHECK(boost::filesystem::exists(folder.dir / "world" / "scripts" / "wm0.lua"));
    BOOST_CHECK(boost::filesystem::exists(folder.dir / "world" / "scripts" / "wm2.lua"));
}

BOOST_AUTO_TEST_CASE(TestWorldScriptInstallerNeedsTheMainEventsAndTheFieldTable){
    Folder folder;
    std::string error;
    BOOST_CHECK(!Install(folder, {{"FIELD.TBL", FieldTable()}}, error));
    BOOST_CHECK(Has(error, "were not found"));
    BOOST_CHECK(!Install(folder, {{"WM2.EV", Events()}, {"FIELD.TBL", FieldTable()}}, error));
    BOOST_CHECK(Has(error, "were not found"));
    BOOST_CHECK(!Install(folder, {{"WM0.EV", Events()}}, error));
    BOOST_CHECK(Has(error, "were not found"));
}

BOOST_AUTO_TEST_CASE(TestWorldScriptInstallerFieldTableMustHaveTheRightSize){
    Folder folder;
    std::string error;
    BOOST_CHECK(!Install(folder, {{"WM0.EV", Events()}, {"FIELD.TBL", "short"}}, error));
    BOOST_CHECK_EQUAL(error, "FIELD.TBL has an unexpected size.");
}

BOOST_AUTO_TEST_CASE(TestWorldScriptInstallerEmptyEventFileIsAnError){
    Folder folder;
    std::string error;
    BOOST_CHECK(!Install(folder, {{"WM0.EV", ""}, {"FIELD.TBL", FieldTable()}}, error));
    BOOST_CHECK(Has(error, "is empty"));
}

BOOST_AUTO_TEST_CASE(TestWorldScriptInstallerEventFileWithoutScriptsIsAnError){
    Folder folder;
    std::string error;
    BOOST_CHECK(!Install(folder, {{"WM0.EV", std::string(1024, '\0')}, {"FIELD.TBL", FieldTable()}}, error));
    BOOST_CHECK(Has(error, "No functions in WM0.EV could be decompiled."));
}

BOOST_AUTO_TEST_CASE(TestWorldScriptInstallerFunctionsThatFailAreCommentsAndTheRestGoOn){
    // The function 3 has an opcode that doesn't exist.
    std::string events = Events();
    events[3 * 4 + 2] = 4;
    events.push_back(static_cast<char>(0xFF));
    events.push_back(0x7F);
    Folder folder;
    std::string error;
    BOOST_REQUIRE(Install(folder, {{"WM0.EV", events}, {"FIELD.TBL", FieldTable()}}, error));
    const std::string script = ReadScript(folder, "wm0.lua");
    BOOST_CHECK(Has(script, "-- world function 3 could not be decompiled."));
    BOOST_CHECK(Has(script, "System.WorldMap.world_function_1 = function(self)"));
}

BOOST_AUTO_TEST_CASE(TestWorldScriptInstallerOutputThatCannotBeCreatedIsAnError){
    Folder folder;
    // A folder where the script has to be written.
    boost::filesystem::create_directories(folder.dir / "world" / "scripts" / "wm0.lua");
    std::string error;
    BOOST_CHECK(!Install(folder, {{"WM0.EV", Events()}, {"FIELD.TBL", FieldTable()}}, error));
    BOOST_CHECK(Has(error, "Cannot create script output"));
}
