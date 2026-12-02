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
#include "GameFolder.h"
#include "EngineHost.h"
#include "LgpBuilder.h"
#include "TestLog.h"
#include "installer/extractors/WorldInstaller.h"
#include "installer/extractors/WorldScriptInstaller.h"

namespace{

    // An event file with two functions, as the ones of the tests of the script installer.
    std::string Events(){
        std::string data(1024, '\0');
        auto put = [&data](size_t at, unsigned v){data[at] = static_cast<char>(v & 0xFF); data[at + 1] = static_cast<char>(v >> 8);};
        put(1 * 4, (1u << 14) | (3u << 8) | 4u);
        put(2 * 4, 12u);
        put(2 * 4 + 2, 2);
        for (unsigned word : {0x306u, 0x203u, 0x32Du, 0x203u}){
            data.push_back(static_cast<char>(word & 0xFF));
            data.push_back(static_cast<char>(word >> 8));
        }
        return data;
    }

    // The messages with 20 areas.
    std::string Messages(){
        std::string data(2 + 40, '\0');
        data[0] = 20;
        for (int i = 0; i < 20; ++ i){
            data[2 + i * 2] = static_cast<char>(data.size() & 0xFF);
            data[3 + i * 2] = static_cast<char>(data.size() >> 8);
            data += "A";
            data[data.size() - 1] = static_cast<char>('A' - 0x20);
            data.push_back(static_cast<char>(0xFF));
        }
        return data;
    }

    void AddWorld(GameFolder& game, const bool with_scripts){
        for (const char* map : {"WM0.MAP", "WM2.MAP", "WM3.MAP"}) game.Add(std::string("data/wm/") + map, std::string("map ") + map);
        std::vector<std::pair<std::string, std::string>> files = {{"tex1.tex", "texture one"}, {"readme.txt", "not a texture"}};
        if (with_scripts){
            files.push_back({"enc_w.bin", std::string(10, '\0')});
            files.push_back({"mes", Messages()});
            files.push_back({"wm0.ev", Events()});
            files.push_back({"field.tbl", std::string(WorldScriptInstaller::FIELD_TABLE_SIZE, '\0')});
        }
        const LgpBuilder::Bytes lgp = LgpBuilder::Lgp(files);
        game.Add("data/wm/world_us.lgp", std::string(lgp.begin(), lgp.end()));
    }

}

BOOST_AUTO_TEST_CASE(TestWorldInstallerCopiesTheMapsAndTheTextures){
    TestLog::Ensure();
    GameFolder game;
    AddWorld(game, false);
    DiskImage disk = game.Disk();
    WorldInstaller installer(disk, game.OutputDir(), Ogre::ResourceGroupManager::getSingletonPtr());
    installer.InstallMaps();
    BOOST_CHECK_EQUAL(game.Read("game/world/maps/WM0.MAP"), "map WM0.MAP");
    BOOST_CHECK(game.Exists("game/world/maps/WM3.MAP"));
    BOOST_CHECK_EQUAL(game.Read("game/world/textures/tex1.tex"), "texture one");
    BOOST_CHECK(!game.Exists("game/world/textures/readme.txt"));
    // There is no executable: the particles are not written.
    BOOST_CHECK(!game.Exists("game/world/particles.xml"));
}

BOOST_AUTO_TEST_CASE(TestWorldInstallerGeneratesTheEncountersTextsAndScripts){
    TestLog::Ensure();
    GameFolder game;
    AddWorld(game, true);
    DiskImage disk = game.Disk();
    WorldInstaller installer(disk, game.OutputDir(), Ogre::ResourceGroupManager::getSingletonPtr());
    std::string error;
    BOOST_REQUIRE_MESSAGE(installer.GenerateScripts({"zero", "first"}, {{1, 1.0f}}, {"first"}, error), error);
    BOOST_CHECK(game.Exists("game/world/scripts/wm0.lua"));
    BOOST_CHECK(game.Exists("game/world/scripts/world_area_names.lua"));
    BOOST_CHECK(game.Exists("game/world/texts.xml"));
}

BOOST_AUTO_TEST_CASE(TestWorldInstallerNeedsTheFieldsAndTheArchiveToGenerateScripts){
    TestLog::Ensure();
    GameFolder game;
    DiskImage disk = game.Disk();
    WorldInstaller installer(disk, game.OutputDir(), Ogre::ResourceGroupManager::getSingletonPtr());
    std::string error;
    BOOST_CHECK(!installer.GenerateScripts({}, {}, {}, error));
    BOOST_CHECK(error.find("Field maps were not installed") != std::string::npos);
    BOOST_CHECK(!installer.GenerateScripts({"zero"}, {}, {"zero"}, error));
    BOOST_CHECK(error.find("WORLD_US.LGP was not found") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestWorldInstallerExtractsTheFilesOfTheModels){
    EngineHost::Get();
    GameFolder game;
    AddWorld(game, false);
    DiskImage disk = game.Disk();
    WorldInstaller installer(disk, game.OutputDir(), Ogre::ResourceGroupManager::getSingletonPtr());
    // No file of the archive is a model, so they are only extracted.
    installer.ProcessModels();
    BOOST_CHECK_EQUAL(game.Read("temp/world_models/tex1.tex"), "texture one");
    BOOST_CHECK(game.Exists("temp/world_models/readme.txt"));
    BOOST_CHECK(game.Exists("game/world/models"));
}
