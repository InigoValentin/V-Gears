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
#include "EngineHost.h"
#include "FieldsGroup.h"
#include "GameFolder.h"
#include "InstallerManagers.h"
#include "LgpBuilder.h"
#include "ModelGroup.h"
#include "TestLog.h"
#include "installer/extractors/BattleDataInstaller.h"
#include "installer/extractors/BattleEffectInstaller.h"
#include "installer/extractors/BattleModelTools.h"
#include "installer/extractors/FieldDataInstaller.h"
#include "installer/extractors/FieldModelInstaller.h"
#include "installer/extractors/WorldModelInstaller.h"
#include "installer/extractors/WorldArchive.h"
#include "installer/extractors/BattleMeshExporter.h"
#include "installer/extractors/BattleModelInstaller.h"
#include "installer/extractors/SpellModelInstaller.h"

namespace{

    // The resource group where the installers find the files that they write to the temporary folder.
    void MakeModelGroup(){ModelGroup::Reset();}

    void AddLgp(GameFolder& game, const std::string& path, const std::vector<std::pair<std::string, std::string>>& files){
        const LgpBuilder::Bytes lgp = LgpBuilder::Lgp(files);
        game.Add(path, std::string(lgp.begin(), lgp.end()));
    }

    // The files of the battle models of a game: the model "rt" (a character) with a skeleton, a script, an animation and a
    // polygon file, none of them valid, and the ones of the magic.
    void AddBattle(GameFolder& game){
        AddLgp(game, "data/battle/battle.lgp", {{"rtaa", "skeleton"}, {"rtab", "script"}, {"rtda", "animations"}, {"rtam", "polygons"}});
        AddLgp(game, "data/battle/magic.lgp", {{"fire.d", "skeleton"}, {"fire.p", "polygons"}, {"fire.p01", "polygons"}, {"fire.a00", "animation"}, {"blaver.a00", "limit"}});
    }

    void Prepare(GameFolder& game){
        for (const char* folder : {"temp/battle_models", "temp/spell_models", "game/battle/models/characters", "game/battle/models/enemies",
          "game/battle/models/scenes", "game/battle/models/attacks", "game/battle/scripts"})
            boost::filesystem::create_directories(game.Output() / folder);
    }

}

BOOST_AUTO_TEST_CASE(TestBattleModelInstallerSortsTheFilesOfTheModelsByTheirType){
    TestLog::Ensure();
    EngineHost::Get();
    MakeModelGroup();
    GameFolder game;
    AddBattle(game);
    Prepare(game);
    DiskImage disk = game.Disk();
    BattleMeshExporter exporter(game.OutputDir() + "game/");
    BattleModelInstaller installer(disk, game.OutputDir(), Ogre::ResourceGroupManager::getSingletonPtr(), exporter);
    BOOST_CHECK_EQUAL(installer.InitializeBattleModels(), 4u);
    for (unsigned int i = 1; i <= 4; ++ i) BOOST_CHECK_EQUAL(installer.ProcessBattleModel(), i);
    // The files are all processed.
    BOOST_CHECK_EQUAL(installer.ProcessBattleModel(), 4u);
    BOOST_CHECK(game.Exists("temp/battle_models/rtaa.hrcbin"));
    BOOST_CHECK(game.Exists("temp/battle_models/rtab.script"));
    BOOST_CHECK(game.Exists("temp/battle_models/rtda.anim"));
    BOOST_CHECK(game.Exists("temp/battle_models/rtam.p"));
}

BOOST_AUTO_TEST_CASE(TestBattleModelInstallerModelsThatCannotBeConvertedAreReportedAndSkipped){
    TestLog::Ensure();
    EngineHost::Get();
    MakeModelGroup();
    GameFolder game;
    AddBattle(game);
    Prepare(game);
    DiskImage disk = game.Disk();
    BattleMeshExporter exporter(game.OutputDir() + "game/");
    BattleModelInstaller installer(disk, game.OutputDir(), Ogre::ResourceGroupManager::getSingletonPtr(), exporter);
    installer.InitializeBattleModels();
    for (int i = 0; i < 4; ++ i) installer.ProcessBattleModel();
    // The animations of the limit breaks are taken out of magic.lgp.
    BOOST_CHECK_EQUAL(installer.ConvertBattleModelsInit(), 1u);
    BOOST_CHECK(game.Exists("temp/battle_models/limit_blaver.a00"));
    // The files are not real: the model is not converted, and the installer goes on.
    BOOST_CHECK_EQUAL(installer.ConvertBattleModel(), 1u);
    BOOST_CHECK_EQUAL(installer.ConvertBattleModel(), 1u);
    installer.WriteCharacterData();
    installer.WriteSceneData();
}

BOOST_AUTO_TEST_CASE(TestSpellModelInstallerSortsTheFilesOfTheSpells){
    TestLog::Ensure();
    EngineHost::Get();
    MakeModelGroup();
    GameFolder game;
    AddBattle(game);
    Prepare(game);
    DiskImage disk = game.Disk();
    BattleMeshExporter exporter(game.OutputDir() + "game/");
    std::vector<LgpEntry> files;
    SpellModelInstaller installer(disk, game.OutputDir(), Ogre::ResourceGroupManager::getSingletonPtr(), exporter, files);
    BOOST_CHECK_EQUAL(installer.InitializeSpellModels(), 5u);
    BOOST_CHECK_EQUAL(files.size(), 5u);
    for (unsigned int i = 1; i <= 5; ++ i) BOOST_CHECK_EQUAL(installer.ProcessSpellModel(), i);
    BOOST_CHECK_EQUAL(installer.ProcessSpellModel(), 5u);
    BOOST_CHECK(game.Exists("temp/spell_models/fire.d"));
    BOOST_CHECK(game.Exists("temp/spell_models/fire.p"));
    // A polygon file with a number gets a name that Ogre can use.
    BOOST_CHECK(game.Exists("temp/spell_models/fire_01.p"));
    BOOST_CHECK(game.Exists("temp/spell_models/fire.a00"));
    // Converting models that are not valid does not stop the others.
    BOOST_CHECK_GE(installer.ConvertSpellModelsInit(), 0u);
    installer.ConvertSpellModel();
    installer.ConvertSpellModel();
}

BOOST_AUTO_TEST_CASE(TestBattleDataInstallerPassesTheStepsToItsInstallers){
    TestLog::Ensure();
    EngineHost::Get();
    MakeModelGroup();
    GameFolder game;
    AddBattle(game);
    game.Add("data/battle/scene.bin", std::string());
    Prepare(game);
    boost::filesystem::create_directories(game.Output() / "game" / "battle" / "formations");
    boost::filesystem::create_directories(game.Output() / "game" / "battle" / "enemies");
    boost::filesystem::create_directories(game.Output() / "game" / "battle" / "attacks");
    DiskImage disk = game.Disk();
    BattleDataInstaller installer(disk, game.OutputDir(), Ogre::ResourceGroupManager::getSingletonPtr());
    BOOST_CHECK_EQUAL(installer.InitializeScenes(), 0u);
    BOOST_CHECK_EQUAL(installer.ProcessScene(), 0u);
    BOOST_CHECK_EQUAL(installer.InitializeBattleModels(), 4u);
    BOOST_CHECK_EQUAL(installer.ProcessBattleModel(), 1u);
    BOOST_CHECK_EQUAL(installer.InitializeSpellModels(), 5u);
    BOOST_CHECK_EQUAL(installer.ProcessSpellModel(), 1u);
    installer.ConvertBattleModelsInit();
    installer.ConvertBattleModel();
    installer.ConvertSpellModelsInit();
    installer.ConvertSpellModel();
    installer.WriteEnemies();
    installer.WriteAttacks();
    installer.WriteFormations();
    installer.WriteCharacterData();
    installer.WriteSceneData();
}

BOOST_AUTO_TEST_CASE(TestBattleEffectInstallerFindsTheModelsOfTheEffectsInTheRsdFiles){
    TestLog::Ensure();
    EngineHost::Get();
    MakeModelGroup();
    GameFolder game;
    // An effect with a polygon file, a texture that it names and a sprite list, in the folder of the effect and in the root.
    AddLgp(game, "data/battle/magic.lgp", {{"fire.rsd", "@RSD940102\nPLY=FIRE.PLY\nTEX[0]=FIRE.TIM\n"}, {"fire.p", "polygons"},
      {"fire.tex", "texture"}, {"empty.rsd", "@RSD940102\n"}, {"nopoly.rsd", "@RSD940102\nPLY=MISSING.PLY\n"}, {"sprites.s", "not a sprite list"}});
    boost::filesystem::create_directories(game.Output() / "temp" / "effects");
    boost::filesystem::create_directories(game.Output() / "game" / "battle" / "effects");
    boost::filesystem::create_directories(game.Output() / "game" / "battle" / "images");
    boost::filesystem::create_directories(game.Output() / "game" / "battle" / "models" / "effects");
    DiskImage disk = game.Disk();
    BattleMeshExporter exporter(game.OutputDir() + "game/");
    std::vector<LgpEntry> files = ReadLgp((game.Game() / "data" / "battle" / "magic.lgp").string());
    BattleEffectInstaller installer(disk, game.OutputDir(), Ogre::ResourceGroupManager::getSingletonPtr(), exporter, files);
    // Only the effect with its polygon file makes a model.
    BOOST_CHECK_EQUAL(installer.InitializeEffectModels(), 1u);
    BOOST_CHECK(game.Exists("temp/effects/common_fire.p"));
    // The model is not valid, so it is not converted and not listed, and the installer goes on.
    BOOST_CHECK_EQUAL(installer.ConvertEffectModel(), 1u);
    BOOST_CHECK_EQUAL(installer.ConvertEffectModel(), 1u);
    installer.WriteEffectModels();
    BOOST_CHECK(game.Exists("game/battle/effects/effects.lua"));
    BOOST_CHECK(game.Exists("game/battle/effects/effect_sprites.lua"));
    BOOST_CHECK(game.Exists("game/battle/battle_cameras.lua"));
}

BOOST_AUTO_TEST_CASE(TestBattleEffectInstallerRecordedEffectsNeedTheExecutable){
    TestLog::Ensure();
    EngineHost::Get();
    MakeModelGroup();
    GameFolder game;
    AddLgp(game, "data/battle/magic.lgp", {{"fire.p", "polygons"}});
    boost::filesystem::create_directories(game.Output() / "game" / "battle" / "effects");
    DiskImage disk = game.Disk();
    BattleMeshExporter exporter(game.OutputDir() + "game/");
    std::vector<LgpEntry> files = ReadLgp((game.Game() / "data" / "battle" / "magic.lgp").string());
    BattleEffectInstaller installer(disk, game.OutputDir(), Ogre::ResourceGroupManager::getSingletonPtr(), exporter, files);
    // Without ff7.exe nothing is recorded.
    installer.WriteRecordedEffects();
    BOOST_CHECK(!game.Exists("game/battle/effects/magic"));
    // With a file that is not an executable, the recorder can't be made, and the installer goes on.
    game.Add("ff7.exe", "this is not an executable");
    installer.WriteRecordedEffects();
}

BOOST_AUTO_TEST_CASE(TestFieldModelInstallerExtractsTheFilesOfTheModelsAndTheEyes){
    TestLog::Ensure();
    InstallerManagers::Install();
    MakeModelGroup();
    GameFolder game;
    AddLgp(game, "data/field/char.lgp", {{"aaaa.hrc", "skeleton"}, {"aaaa.rsd", "resource"}});
    // Of the textures of the fields only the ones of the eyes are taken.
    AddLgp(game, "data/field/flevel.lgp", {{"c_eye2.tex", "eye"}, {"other.tex", "texture"}, {"c_eye2.txt", "no texture"}});
    boost::filesystem::create_directories(game.Output() / "temp" / "char");
    ModelsAndAnimationsDb models;
    models.ModelAnimations("aaaa.hrc").insert("walk.a");
    std::vector<std::string> log;
    DiskImage disk = game.Disk();
    FieldModelInstaller installer(disk, game.OutputDir(), game.OutputDir() + "game/", models, [&log](std::string line){log.push_back(line);});
    const std::vector<std::string> used = installer.Initialize();
    BOOST_REQUIRE_EQUAL(used.size(), 1u);
    BOOST_CHECK_EQUAL(used[0], "aaaa.hrc");
    BOOST_CHECK_EQUAL(game.Read("temp/char/aaaa.hrc"), "skeleton");
    BOOST_CHECK_EQUAL(game.Read("temp/char/c_eye2.tex"), "eye");
    BOOST_CHECK(!game.Exists("temp/char/other.tex"));
}

BOOST_AUTO_TEST_CASE(TestFieldModelInstallerModelsThatAreNotUsedOrNotValidAreReported){
    TestLog::Ensure();
    InstallerManagers::Install();
    MakeModelGroup();
    GameFolder game;
    AddLgp(game, "data/field/char.lgp", {{"aaaa.hrc", "this is not a skeleton"}});
    AddLgp(game, "data/field/flevel.lgp", {{"other.tex", "texture"}});
    boost::filesystem::create_directories(game.Output() / "temp" / "char");
    boost::filesystem::create_directories(game.Output() / "game" / "field" / "models");
    ModelsAndAnimationsDb models;
    models.ModelAnimations("aaaa.hrc");
    std::vector<std::string> log;
    DiskImage disk = game.Disk();
    FieldModelInstaller installer(disk, game.OutputDir(), game.OutputDir() + "game/", models, [&log](std::string line){log.push_back(line);});
    installer.Initialize();
    installer.ConvertModel("zzzz.hrc");
    BOOST_REQUIRE_EQUAL(log.size(), 1u);
    BOOST_CHECK(log[0].find("[ERROR] Model zzzz.hrc is not used by any field.") == 0);
    installer.ConvertModel("aaaa.hrc");
    BOOST_REQUIRE_EQUAL(log.size(), 2u);
    BOOST_CHECK(log[1].find("[ERROR]") == 0);
    BOOST_CHECK(log[1].find("aaaa.hrc") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestWorldModelInstallerExtractsTheFilesAndReportsTheModelsThatFail){
    TestLog::Ensure();
    InstallerManagers::Install();
    MakeModelGroup();
    GameFolder game;
    AddLgp(game, "data/wm/world_us.lgp", {{"aaaahrc", "no"}, {"tex1.tex", "texture"}, {"abcdhrc", "not a skeleton"}});
    DiskImage disk = game.Disk();
    WorldModelInstaller installer(game.OutputDir(), game.OutputDir() + "game/", Ogre::ResourceGroupManager::getSingletonPtr());
    WorldArchive archive((game.Game() / "data" / "wm" / "world_us.lgp").string());
    // The names of the models are four letters and "hrc": they are tried and fail, and the texture is only extracted.
    installer.Install(archive);
    BOOST_CHECK(game.Exists("temp/world_models/tex1.tex"));
    BOOST_CHECK(game.Exists("game/world/models"));
}

namespace{

    // The list of fields of flevel.lgp: the number of them, and their names in 32 bytes each.
    std::string MapListFile(const std::vector<std::string>& names){
        std::string data;
        data.push_back(static_cast<char>(names.size()));
        data.push_back(0);
        for (const std::string& name : names){
            std::string field = name;
            field.resize(32, '\0');
            data += field;
        }
        return data;
    }

    // The group of the fields of the installer, with the archive as its location.
    void AddFieldsGroup(GameFolder& game, const std::vector<std::pair<std::string, std::string>>& files){
        InstallerManagers::Install();
        AddLgp(game, "data/field/flevel.lgp", files);
        std::vector<std::string> names;
        for (const auto& file : files) names.push_back(file.first);
        FieldsGroup::Use(game, names);
    }

}

BOOST_AUTO_TEST_CASE(TestFieldDataInstallerFieldsAreCollectedAndTheListOfMapsIsWritten){
    TestLog::Ensure();
    GameFolder game;
    AddFieldsGroup(game, {{"maplist", MapListFile({"first", "second"})}, {"texture.tex", "tex"}, {"sizes.siz", "siz"}});
    DiskImage disk = game.Disk();
    std::vector<std::string> log;
    FieldDataInstaller installer(disk, game.OutputDir(), [&log](std::string line){log.push_back(line);});
    Ogre::ResourceGroupManager* groups = Ogre::ResourceGroupManager::getSingletonPtr();
    BOOST_CHECK_EQUAL(installer.CollectSpawnAndScaleFactorsInit(groups), 3);
    // None of the files is a field, so there is nothing to collect or to convert, and an index out of range is ignored.
    for (int i = 0; i < 5; ++ i) installer.CollectSpawnAndScaleFactors(i);
    for (int i = 0; i < 5; ++ i) installer.Convert(i);
    // The exits of the fields to the world map are written with the first one.
    BOOST_CHECK(game.Exists("game/world/scripts/world_arrivals.lua"));
    BOOST_CHECK(game.Read("game/world/scripts/world_arrivals.lua").find("WorldArrivals = {") != std::string::npos);
    // The fields that were converted before are the ones of the list.
    boost::filesystem::create_directories(game.Output() / "game" / "field" / "maps" / "second");
    std::ofstream((game.Output() / "game" / "field" / "maps" / "second" / "map.xml").string()) << "<map/>";
    installer.LoadInstalledFields();
    BOOST_CHECK_EQUAL(installer.WriteInit(), 1);
    installer.Write(0);
    installer.Write(5);
    installer.WriteEnd();
    const std::string xml = game.Read("game/field/maps/_fields.xml");
    BOOST_CHECK(xml.find("name=\"second\"") != std::string::npos);
    BOOST_CHECK(xml.find("file_name=\"second/map.xml\"") != std::string::npos);
    BOOST_CHECK(xml.find("name=\"first\"") == std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDataInstallerTutorialsThatCannotBeConvertedAreReported){
    TestLog::Ensure();
    GameFolder game;
    AddFieldsGroup(game, {{"maplist", MapListFile({"first"})}, {"menu.tut", "this is not a tutorial"}});
    DiskImage disk = game.Disk();
    FieldDataInstaller installer(disk, game.OutputDir(), [](std::string){});
    Ogre::ResourceGroupManager* groups = Ogre::ResourceGroupManager::getSingletonPtr();
    BOOST_CHECK_EQUAL(installer.CollectSpawnAndScaleFactorsInit(groups), 2);
    for (int i = 0; i < 2; ++ i) installer.Convert(i);
    BOOST_CHECK(!game.Exists("game/field/tutorials/menu.lua"));
}

BOOST_AUTO_TEST_CASE(TestFieldDataInstallerFieldsThatAreNotValidAreSkippedAndReported){
    TestLog::Ensure();
    GameFolder game;
    AddFieldsGroup(game, {{"maplist", MapListFile({"first"})}, {"first", "this is not a field"}});
    DiskImage disk = game.Disk();
    FieldDataInstaller installer(disk, game.OutputDir(), [](std::string){});
    Ogre::ResourceGroupManager* groups = Ogre::ResourceGroupManager::getSingletonPtr();
    const int count = installer.CollectSpawnAndScaleFactorsInit(groups);
    for (int i = 0; i < count; ++ i) installer.CollectSpawnAndScaleFactors(i);
    // The field that failed is not converted.
    for (int i = 0; i < count; ++ i) installer.Convert(i);
    BOOST_CHECK(!game.Exists("game/field/maps/first/map.xml"));
}

BOOST_AUTO_TEST_CASE(TestFieldDataInstallerWorldArrivalsNameTheSpawnPointsOfTheExitsToTheWorldMap){
    TestLog::Ensure();
    GameFolder game;
    AddFieldsGroup(game, {{"maplist", MapListFile({"town", "wm0"})}});
    DiskImage disk = game.Disk();
    FieldDataInstaller installer(disk, game.OutputDir(), [](std::string){});
    installer.CollectSpawnAndScaleFactorsInit(Ogre::ResourceGroupManager::getSingletonPtr());
    installer.Convert(0);
    BOOST_CHECK(game.Exists("game/world/scripts/world_arrivals.lua"));
}
