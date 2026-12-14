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
#include "BinaryData.h"
#include "TestLog.h"
#include "formats/FF7NameLookup.h"
#include "installer/extractors/FieldScriptInstaller.h"

namespace{

    using BinaryData::Bytes;

    // The section of triggers: no camera range, the gateway 3 goes to the field 0 and the trigger 1 changes the area 7,
    // state 2, with the given behavior. The rest is unused.
    Bytes Triggers(int behavior){
        Bytes d(56, 0);
        for (int g = 0; g < 12; ++ g){
            Bytes gateway(24, 0);
            const unsigned destination = g == 3 ? 0 : 32767;
            gateway[18] = destination & 0xFF; gateway[19] = (destination >> 8) & 0xFF;
            d.insert(d.end(), gateway.begin(), gateway.end());
        }
        for (int t = 0; t < 12; ++ t){
            Bytes trigger(16, 0);
            if (t == 1){
                trigger[0] = 1;                      // A point that is not the origin, so it is used.
                trigger[12] = 7; trigger[13] = 2; trigger[14] = static_cast<uint8_t>(behavior);
            }
            d.insert(d.end(), trigger.begin(), trigger.end());
        }
        d.insert(d.end(), 12 + 12 * 16, 0);
        return d;
    }

    // A field called "f" (the id 1 of the list), whose script has the given instructions.
    struct Fixture{

        boost::filesystem::path dir;
        boost::filesystem::path previous_folder = boost::filesystem::current_path();
        MapList map_list = {"other", "f"};
        FieldSpawnPointsMap spawn_points;
        std::vector<std::string> log;
        VGears::FLevelFilePtr field;

        Fixture(const Bytes& instructions, int behavior = 2, const Bytes& after_the_code = Bytes()){
            TestLog::Ensure();
            dir = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
            boost::filesystem::create_directories(dir / FieldData::MAPS_DIR / "f");
            // The formatter reads the metadata of the models of the fields from the folder it runs in: there are no
            // models in these fields.
            boost::filesystem::create_directories(dir / "engine" / "metadata");
            std::ofstream((dir / "engine" / "metadata" / "field_models_and_animation_metadata.xml").string().c_str())
              << "<metadata/>";
            boost::filesystem::current_path(dir);
            VGears::NameLookup::Forget();
            field = VGears::FLevelFilePtr(new VGears::FLevelFile(nullptr, "f", 0, "test", true));
            std::vector<u8> script(104, 0);
            script[0] = 0x02; script[1] = 0x05; script[2] = 1; script[9] = 2;
            script[32] = 'D'; script[33] = 'o'; script[34] = 'o'; script[35] = 'r';
            for (size_t i = 0; i < 32; ++ i) script[40 + i * 2] = 104;
            script.insert(script.end(), instructions.begin(), instructions.end());
            script.push_back(0);
            script[4] = static_cast<u8>(script.size());
            script[5] = static_cast<u8>(script.size() >> 8);
            // What comes after the code is the table of texts.
            script.insert(script.end(), after_the_code.begin(), after_the_code.end());
            field->SetRawScript(script);
            field->SetModelList(VGears::ModelListFilePtr(new VGears::ModelListFile(nullptr, "m", 0, "test", true)));
            VGears::TriggersFilePtr triggers(new VGears::TriggersFile(nullptr, "t", 0, "test", true));
            VGears::TriggerFileSerializer serializer;
            Ogre::DataStreamPtr stream = BinaryData::Stream(Triggers(behavior));
            serializer.ImportTriggerFile(stream, triggers.getPointer());
            field->SetTriggers(triggers);
        }

        ~Fixture(){
            boost::filesystem::current_path(previous_folder);
            VGears::NameLookup::Forget();
            boost::filesystem::remove_all(dir);
        }

        FieldDecompiler::DecompiledScript Install(){
            FieldScriptInstaller installer(dir.string(), map_list, spawn_points, [this](std::string l){log.push_back(l);});
            return installer.Install(field);
        }

        std::string Read(const std::string& file){
            std::ifstream in((dir / FieldData::MAPS_DIR / "f" / file).string().c_str());
            std::stringstream text;
            text << in.rdbuf();
            return text.str();
        }
    };

    bool Has(const std::string& text, const std::string& part){return text.find(part) != std::string::npos;}

}

BOOST_AUTO_TEST_CASE(TestFieldScriptHeaderWithoutAFieldHasNoIds){
    const std::string header = FieldScriptInstaller::FieldScriptHeader();
    BOOST_CHECK(header.find("EntityContainer = {}") == 0);
    BOOST_CHECK(!Has(header, "Data.FieldId"));
    // The temporary variables are cleared in every field.
    BOOST_CHECK(Has(header, "Banks[5][address] = 0"));
    BOOST_CHECK(Has(header, "Banks[6][address] = 0"));
}

BOOST_AUTO_TEST_CASE(TestFieldScriptHeaderKeepsThePreviousFieldForLSTMP){
    const std::string header = FieldScriptInstaller::FieldScriptHeader(42);
    BOOST_CHECK(Has(header, "if Data.FieldId ~= 42 then"));
    BOOST_CHECK(Has(header, "Data.PreviousFieldId = Data.FieldId or 0"));
    BOOST_CHECK(Has(header, "Data.FieldId = 42"));
}

BOOST_AUTO_TEST_CASE(TestFieldScriptInstallWritesTheScriptAndTheTexts){
    Fixture f(Bytes{});
    const FieldDecompiler::DecompiledScript decompiled = f.Install();
    BOOST_CHECK(f.log.empty());
    const std::string script = f.Read("script.lua");
    BOOST_CHECK_EQUAL(script, decompiled.luaScript);
    BOOST_CHECK(Has(script, "Data.FieldId = 1"));
    BOOST_CHECK(Has(script, "EntityContainer[\"Door\"]"));
    BOOST_CHECK(Has(f.Read("text.xml"), "<texts>"));
}

BOOST_AUTO_TEST_CASE(TestFieldScriptInstallWritesGatewayScripts){
    Fixture f(Bytes{});
    f.Install();
    const std::string script = f.Read("script.lua");
    // Only the gateway with a destination, that is the field 0. The spawn point is named after this field and the
    // gateway.
    BOOST_CHECK(Has(script, "EntityContainer[ \"Gateway3\" ]"));
    BOOST_CHECK(Has(script, "load_field_map_request(\"other\", \"Spawn_f_3\")"));
    BOOST_CHECK(!Has(script, "Gateway2"));
    BOOST_CHECK(!Has(script, "Gateway4"));
}

BOOST_AUTO_TEST_CASE(TestFieldScriptBackgroundTriggerBehaviors){
    // 0 turns the state on when entering, 1 turns it off, 2 and 4 on and off when leaving, 3 and 5 the opposite.
    struct Case{int behavior; const char* enter; const char* leave;};
    const Case cases[] = {
        {0, "if entity ~= nil then background2d:area_on(7, 2) end", "on_leave = function(self, entity)\n        if entity ~= nil then  end"},
        {1, "if entity ~= nil then background2d:area_off(7, 2) end", "on_leave = function(self, entity)\n        if entity ~= nil then  end"},
        {2, "if entity ~= nil then background2d:area_on(7, 2) end", "if entity ~= nil then background2d:area_off(7, 2) end"},
        {3, "if entity ~= nil then background2d:area_off(7, 2) end", "if entity ~= nil then background2d:area_on(7, 2) end"},
        {4, "if entity ~= nil then background2d:area_on(7, 2) end", "if entity ~= nil then background2d:area_off(7, 2) end"},
        {5, "if entity ~= nil then background2d:area_off(7, 2) end", "if entity ~= nil then background2d:area_on(7, 2) end"},
    };
    for (const Case& c : cases){
        Fixture f(Bytes{}, c.behavior);
        f.Install();
        const std::string script = f.Read("script.lua");
        BOOST_CHECK_MESSAGE(Has(script, "EntityContainer[ \"BgTrigger1\" ]"), "behavior " << c.behavior);
        BOOST_CHECK_MESSAGE(Has(script, c.enter), "enter of behavior " << c.behavior);
        BOOST_CHECK_MESSAGE(Has(script, c.leave), "leave of behavior " << c.behavior);
    }
}

BOOST_AUTO_TEST_CASE(TestFieldScriptBackgroundTriggerWithAnUnknownBehaviorDoesNothing){
    Fixture f(Bytes{}, 9);
    f.Install();
    const std::string script = f.Read("script.lua");
    BOOST_CHECK(Has(script, "EntityContainer[ \"BgTrigger1\" ]"));
    BOOST_CHECK(!Has(script, "area_on"));
    BOOST_CHECK(!Has(script, "area_off"));
}

BOOST_AUTO_TEST_CASE(TestFieldScriptDecompilerErrorsAreLoggedNotThrown){
    // A comparison with an operator that doesn't exist (11).
    Fixture f(Bytes{0x14, 0x00, 0x10, 0x05, 0x0B, 0x03, 0x5F});
    BOOST_CHECK_NO_THROW(f.Install());
    BOOST_REQUIRE_EQUAL(f.log.size(), 1u);
    BOOST_CHECK(Has(f.log[0], "[ERROR] Internal decompiler error in field f"));
    BOOST_CHECK(!boost::filesystem::exists(f.dir / FieldData::MAPS_DIR / "f" / "script.lua"));
}

BOOST_AUTO_TEST_CASE(TestFieldScriptInstallWithoutAFolderLogsTheError){
    Fixture f(Bytes{});
    boost::filesystem::remove_all(f.dir / FieldData::MAPS_DIR / "f");
    f.Install();
    BOOST_REQUIRE_EQUAL(f.log.size(), 1u);
    BOOST_CHECK(Has(f.log[0], "[ERROR] Failed to open script file from field f for writing."));
}

BOOST_AUTO_TEST_CASE(TestFieldScriptTextsThatCannotBeReadAreLoggedAndTheScriptIsStillWritten){
    // The table has one text whose first code (0xFE) needs a second byte that the section does not have.
    Fixture f(Bytes{}, 2, Bytes{0x01, 0x00, 0x04, 0x00, 0xFE});
    BOOST_CHECK_NO_THROW(f.Install());
    BOOST_REQUIRE_EQUAL(f.log.size(), 1u);
    BOOST_CHECK(Has(f.log[0], "[ERROR] Failed to read texts from field f"));
    BOOST_CHECK(Has(f.Read("script.lua"), "Data.FieldId = 1"));
    BOOST_CHECK(Has(f.Read("text.xml"), "</texts>"));
}

BOOST_AUTO_TEST_CASE(TestFieldScriptTintsTheFarmChocobosWithTheTintOfTheOtherMap){
    const boost::filesystem::path dir = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
    boost::filesystem::create_directories(dir / "field" / "maps" / "farm");
    // Without the other map there is nothing to copy.
    std::ofstream((dir / "field" / "maps" / "farm" / "script.lua").string()) << "EntityContainer = {}\n";
    BOOST_CHECK(!FieldScriptInstaller::TintFarmChocobos(dir.string()));
    boost::filesystem::create_directories(dir / "field" / "maps" / "frcyo");
    // A made-up tint.
    std::ofstream((dir / "field" / "maps" / "frcyo" / "script.lua").string())
      << "self.chokobo:set_colour_fade(1, 2, 3, 4, 5, 6, 7, 8, 9)\n";
    BOOST_CHECK(FieldScriptInstaller::TintFarmChocobos(dir.string()));
    std::ifstream file((dir / "field" / "maps" / "farm" / "script.lua").string());
    const std::string script((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    BOOST_CHECK(script.find("local yellow = { 1, 2, 3, 4, 5, 6, 7, 8, 9 }") != std::string::npos);
    BOOST_CHECK(script.find("entity:set_colour_fade(unpack(yellow))") != std::string::npos);
    boost::filesystem::remove_all(dir);
}
