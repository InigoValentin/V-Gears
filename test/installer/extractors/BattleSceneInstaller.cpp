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
#include <tinyxml.h>
#include "GameFolder.h"
#include "KernelBuilder.h"
#include "TestLog.h"
#include "installer/effects/ExeImage.h"
#include "installer/extractors/BattleSceneInstaller.h"

namespace{

    typedef KernelBuilder::Bytes Bytes;

    // A scene with the size that the reader needs, with one enemy (id 100) in the header, whose record has the model 7 and the
    // level 12, and the first attack of the scene.
    Bytes Scene(){
        Bytes scene(0x0E80 + 0x200, 0);
        scene[0] = 100;
        // The enemies start after the 8 bytes of the header, 4 setups, 4 cameras and the formations.
        const size_t enemies = 8 + 4 * 20 + 4 * 48 + 4 * 6 * 16;
        scene[enemies + 0] = 'A' - 0x20;
        scene[enemies + 1] = 0xFF;
        scene[enemies + 32] = 12;                 // The level.
        return scene;
    }

    // scene.bin of one block, with the scenes at the places that the table of the block says (in units of four bytes).
    std::string SceneBin(const std::vector<Bytes>& scenes, const bool corrupt_second = false){
        std::string block(0x2000, '\0');
        size_t position = 16 * 4;
        for (size_t i = 0; i < scenes.size(); ++ i){
            Bytes compressed = KernelBuilder::GZip(scenes[i]);
            if (corrupt_second && i == 1) compressed.assign(compressed.size(), 0x55);
            const unsigned pointer = static_cast<unsigned>(position / 4);
            std::memcpy(&block[i * 4], &pointer, 4);
            std::memcpy(&block[position], compressed.data(), compressed.size());
            position += (compressed.size() + 3) & ~size_t(3);
        }
        const unsigned end = 0xFFFFFFFFu;
        std::memcpy(&block[scenes.size() * 4], &end, 4);
        return block;
    }

    std::vector<std::string> Files(const boost::filesystem::path& folder){
        std::vector<std::string> names;
        if (!boost::filesystem::exists(folder)) return names;
        for (boost::filesystem::directory_iterator it(folder); it != boost::filesystem::directory_iterator(); ++ it)
            names.push_back(it->path().filename().string());
        std::sort(names.begin(), names.end());
        return names;
    }

}

BOOST_AUTO_TEST_CASE(TestBattleSceneInstallerReadsTheScenesAndWritesFormationsEnemiesAndAttacks){
    TestLog::Ensure();
    GameFolder game;
    game.Add("data/battle/scene.bin", SceneBin({Scene(), Scene()}));
    boost::filesystem::create_directories(game.Output() / "battle" / "formations");
    boost::filesystem::create_directories(game.Output() / "battle" / "enemies");
    boost::filesystem::create_directories(game.Output() / "battle" / "attacks");
    DiskImage disk = game.Disk();
    BattleSceneInstaller installer(disk, game.OutputDir());
    BOOST_CHECK_EQUAL(installer.InitializeScenes(), 2u);
    BOOST_CHECK_EQUAL(installer.ProcessScene(), 1u);
    BOOST_CHECK_EQUAL(installer.ProcessScene(), 2u);
    // Nothing left: the total.
    BOOST_CHECK_EQUAL(installer.ProcessScene(), 2u);
    installer.WriteFormations();
    installer.WriteEnemies();
    installer.WriteAttacks();
    // Four battles for each scene, numbered with the scene.
    const std::vector<std::string> formations = Files(game.Output() / "battle" / "formations");
    BOOST_REQUIRE_EQUAL(formations.size(), 8u);
    BOOST_CHECK_EQUAL(formations.front(), "0000.xml");
    BOOST_CHECK_EQUAL(formations.back(), "0007.xml");
    TiXmlDocument formation((game.Output() / "battle" / "formations" / "0005.xml").string());
    BOOST_REQUIRE(formation.LoadFile());
    BOOST_CHECK_EQUAL(formation.RootElement()->ValueStr(), "formation");
    // The enemy of both scenes is written once.
    const std::vector<std::string> enemies = Files(game.Output() / "battle" / "enemies");
    BOOST_CHECK(std::find(enemies.begin(), enemies.end(), "0100.xml") != enemies.end());
    BOOST_CHECK(game.Exists("battle/attacks/_index.xml"));
}

BOOST_AUTO_TEST_CASE(TestBattleSceneInstallerPlacesBothSidesWithTheTableOfTheExe){
    TestLog::Ensure();
    GameFolder game;
    Bytes scene = Scene();
    // The layout of the first of the four setups, after the header.
    scene[8 + 18] = 6;
    game.Add("data/battle/scene.bin", SceneBin({scene}));
    boost::filesystem::create_directories(game.Output() / "battle" / "formations");
    DiskImage disk = game.Disk();
    BattleSceneInstaller installer(disk, game.OutputDir());
    installer.InitializeScenes();
    installer.ProcessScene();
    // The instruction that reads the table, and a table of made-up places: the layout 6 is a back attack.
    installer.ReadLayouts(ExeImage(std::vector<ExeImage::Section>{
      {0x005D1262, {0x66, 0x0F, 0xB6, 0x88, 0x00, 0x10, 0x00, 0x00}},
      {0x1000, {0, 1, 2, 3, 4, 0, 2, 0, 5, 0, 0, 0}}
    }));
    installer.WriteFormations();
    TiXmlDocument formation((game.Output() / "battle" / "formations" / "0000.xml").string());
    BOOST_REQUIRE(formation.LoadFile());
    BOOST_CHECK_EQUAL(std::string(formation.RootElement()->Attribute("layout")), "2");
}

BOOST_AUTO_TEST_CASE(TestBattleSceneInstallerKeepsTheSlotsOfTheScenesThatCannotBeRead){
    TestLog::Ensure();
    GameFolder game;
    game.Add("data/battle/scene.bin", SceneBin({Scene(), Scene(), Scene()}, true));
    boost::filesystem::create_directories(game.Output() / "battle" / "formations");
    DiskImage disk = game.Disk();
    BattleSceneInstaller installer(disk, game.OutputDir());
    BOOST_CHECK_EQUAL(installer.InitializeScenes(), 3u);
    installer.ProcessScene();
    // The second one is not a scene: it still takes its four battles, so the next scene keeps its numbers.
    BOOST_CHECK_EQUAL(installer.ProcessScene(), 2u);
    installer.ProcessScene();
    installer.WriteFormations();
    BOOST_CHECK(game.Exists("battle/formations/0004.xml"));
    BOOST_CHECK(game.Exists("battle/formations/0008.xml"));
}

BOOST_AUTO_TEST_CASE(TestBattleSceneInstallerWithAnEmptyFileHasNoScenes){
    GameFolder game;
    game.Add("data/battle/scene.bin", std::string());
    DiskImage disk = game.Disk();
    BattleSceneInstaller installer(disk, game.OutputDir());
    BOOST_CHECK_EQUAL(installer.InitializeScenes(), 0u);
    BOOST_CHECK_EQUAL(installer.ProcessScene(), 0u);
}
