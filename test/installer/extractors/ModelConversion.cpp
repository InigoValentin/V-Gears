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
#include "DataFolder.h"
#include "FieldBuilder.h"
#include "FieldsGroup.h"
#include "EngineHost.h"
#include "GameFolder.h"
#include "ImageCodec.h"
#include "InstallerManagers.h"
#include "LgpBuilder.h"
#include "ModelBuilder.h"
#include "ModelGroup.h"
#include "TestLog.h"
#include <OgreMeshManager.h>
#include <OgreSkeletonManager.h>
#include "formats/model/AFileManager.h"
#include "formats/model/HRCFileManager.h"
#include "formats/model/PFileManager.h"
#include "formats/model/RSDFileManager.h"
#include "installer/extractors/BattleEffectInstaller.h"
#include "installer/extractors/BattleMeshExporter.h"
#include "installer/extractors/BattleModelInstaller.h"
#include "installer/extractors/FieldDataInstaller.h"
#include "installer/extractors/FieldModelInstaller.h"
#include "installer/extractors/WorldArchive.h"
#include "installer/extractors/WorldModelInstaller.h"
#include "installer/extractors/SpellModelInstaller.h"

namespace{

    using ModelBuilder::Bytes;

    std::string AsText(const Bytes& data){return std::string(data.begin(), data.end());}

    void AddLgp(GameFolder& game, const std::string& path, const std::vector<std::pair<std::string, std::string>>& files){
        const LgpBuilder::Bytes lgp = LgpBuilder::Lgp(files);
        game.Add(path, std::string(lgp.begin(), lgp.end()));
    }

    void MakeModelGroup(){ModelGroup::Reset();}

}

BOOST_AUTO_TEST_CASE(TestFieldModelInstallerConvertsAModelWithItsTexturesAndAnimations){
    TestLog::Ensure();
    EngineHost::Get();
    MakeModelGroup();
    if (!ImageCodec::Load()){
        BOOST_TEST_MESSAGE("The Ogre plugin Codec_STBI is not available: the textures of the models are not tested.");
        return;
    }
    // The metadata of the models is read from the data folder of the game.
    InDataFolder data_folder;
    GameFolder game;
    // The model "aaaa" (Cloud): a skeleton with a bone that has a polygon file with a texture, and one animation. The
    // textures of its closed eyes are in the archive of the fields.
    AddLgp(game, "data/field/char.lgp", {
      {"aaaa.hrc", AsText(ModelBuilder::Hrc("SKEL", {{"bone0", "root", {"AAAA"}}}))},
      {"aaaa.rsd", AsText(ModelBuilder::Rsd("AAAA.PLY", {"AAAA.TIM"}))},
      {"aaaa.p", AsText(ModelBuilder::PolygonFile(true))},
      {"aaaa.tex", AsText(ModelBuilder::Texture())},
      {"walk.a", AsText(ModelBuilder::Animation(3, 1))}});
    AddLgp(game, "data/field/flevel.lgp", {{"c_eye2.tex", AsText(ModelBuilder::Texture())}, {"c_eye2r.tex", AsText(ModelBuilder::Texture())}});
    boost::filesystem::create_directories(game.Output() / "temp" / "char");
    boost::filesystem::create_directories(game.Output() / "game" / "field" / "models");
    ModelsAndAnimationsDb models;
    models.ModelAnimations("aaaa.hrc").insert("walk.a");
    std::vector<std::string> log;
    DiskImage disk = game.Disk();
    FieldModelInstaller installer(disk, game.OutputDir(), game.OutputDir() + "game/", models, [&log](std::string line){log.push_back(line);});
    const std::vector<std::string> used = installer.Initialize();
    BOOST_REQUIRE_EQUAL(used.size(), 1u);
    installer.ConvertModel(used[0]);
    for (const std::string& line : log) BOOST_TEST_MESSAGE(line);
    BOOST_CHECK(log.empty());
    // The mesh, the skeleton, the materials and the images of the textures are written.
    const boost::filesystem::path out = game.Output() / "game" / "field" / "models";
    std::vector<std::string> names;
    for (boost::filesystem::directory_iterator it(out); it != boost::filesystem::directory_iterator(); ++ it)
        names.push_back(it->path().filename().string());
    std::sort(names.begin(), names.end());
    std::string listing;
    for (const std::string& name : names) listing += name + " ";
    BOOST_TEST_MESSAGE(listing);
    for (const char* expected : {"cloud.mesh", "cloud.skeleton", "cloud.material", "cloud_aaaa.png", "cloud_eye_left.png", "cloud_eye_right.png"})
        BOOST_CHECK_MESSAGE(std::count(names.begin(), names.end(), expected) == 1, std::string("Missing ") + expected + ": " + listing);
}

namespace{

    std::vector<std::string> ListFolder(const boost::filesystem::path& folder){
        std::vector<std::string> names;
        if (!boost::filesystem::exists(folder)) return names;
        for (boost::filesystem::directory_iterator it(folder); it != boost::filesystem::directory_iterator(); ++ it)
            names.push_back(it->path().filename().string());
        std::sort(names.begin(), names.end());
        return names;
    }

    std::string Join(const std::vector<std::string>& names){
        std::string text;
        for (const std::string& name : names) text += name + " ";
        return text;
    }

    void MakeFolders(GameFolder& game){
        for (const char* folder : {"temp/battle_models", "temp/spell_models", "game/battle/models/characters", "game/battle/models/enemies",
          "game/battle/models/scenes", "game/battle/models/attacks", "game/battle/scripts"})
            boost::filesystem::create_directories(game.Output() / folder);
    }

}

BOOST_AUTO_TEST_CASE(TestBattleModelInstallerConvertsAModelOfThePartyWithItsWeaponAnimationsAndScripts){
    TestLog::Ensure();
    EngineHost::Get();
    MakeModelGroup();
    if (!ImageCodec::Load()){
        BOOST_TEST_MESSAGE("The Ogre plugin Codec_STBI is not available: the textures of the models are not tested.");
        return;
    }
    InDataFolder data_folder;
    GameFolder game;
    // The model "rt" (Cloud): the skeleton with one bone, the scripts, the animations, a texture, the polygons of the bone
    // and the ones of a weapon (the files "rtck" and up).
    AddLgp(game, "data/battle/battle.lgp", {
      {"rtaa", AsText(ModelBuilder::CompiledHrc(1))},
      {"rtab", AsText(ModelBuilder::BattleScript(true))},
      {"rtda", AsText(ModelBuilder::BattleAnimations(2, 1, 3))},
      {"rtac", AsText(ModelBuilder::Texture())},
      {"rtam", AsText(ModelBuilder::PolygonFile(true))},
      {"rtck", AsText(ModelBuilder::PolygonFile(true))}});
    // The limit break animations are in magic.lgp.
    AddLgp(game, "data/battle/magic.lgp", {{"blaver.a00", AsText(ModelBuilder::BattleAnimations(1, 1, 2))}});
    MakeFolders(game);
    DiskImage disk = game.Disk();
    BattleMeshExporter exporter(game.OutputDir() + "game/");
    BattleModelInstaller installer(disk, game.OutputDir(), Ogre::ResourceGroupManager::getSingletonPtr(), exporter);
    const unsigned int files = installer.InitializeBattleModels();
    BOOST_REQUIRE_EQUAL(files, 6u);
    for (unsigned int i = 0; i < files; ++ i) installer.ProcessBattleModel();
    BOOST_CHECK_EQUAL(installer.ConvertBattleModelsInit(), 1u);
    BOOST_CHECK_EQUAL(installer.ConvertBattleModel(), 1u);
    installer.WriteCharacterData();
    const std::string characters = Join(ListFolder(game.Output() / "game" / "battle" / "models" / "characters"));
    BOOST_TEST_MESSAGE(characters);
    BOOST_CHECK_MESSAGE(characters.find(".mesh") != std::string::npos, characters);
    BOOST_CHECK_MESSAGE(characters.find(".skeleton") != std::string::npos, characters);
    BOOST_CHECK_MESSAGE(characters.find(".png") != std::string::npos, characters);
    // The weapon is a model by itself.
    BOOST_CHECK_MESSAGE(characters.find("_weapon_00.mesh") != std::string::npos, characters);
    // The scripts and the data for the cameras.
    const std::string scripts = Join(ListFolder(game.Output() / "game" / "battle" / "scripts"));
    BOOST_CHECK_MESSAGE(scripts.find("_camera.lua") != std::string::npos, scripts);
    BOOST_CHECK_MESSAGE(scripts.find(".lua") != std::string::npos, scripts);
    BOOST_CHECK(game.Exists("game/battle/models/characters.xml"));
}

BOOST_AUTO_TEST_CASE(TestSpellModelInstallerConvertsASpellWithItsPolygonsAndAnimations){
    TestLog::Ensure();
    EngineHost::Get();
    MakeModelGroup();
    InDataFolder data_folder;
    GameFolder game;
    AddLgp(game, "data/battle/magic.lgp", {
      {"fire.d", AsText(ModelBuilder::CompiledHrc(1))},
      {"fire.p01", AsText(ModelBuilder::PolygonFile(false))},
      {"fire.a00", AsText(ModelBuilder::BattleAnimations(2, 1, 3))}});
    MakeFolders(game);
    DiskImage disk = game.Disk();
    BattleMeshExporter exporter(game.OutputDir() + "game/");
    std::vector<LgpEntry> files;
    SpellModelInstaller installer(disk, game.OutputDir(), Ogre::ResourceGroupManager::getSingletonPtr(), exporter, files);
    const unsigned int count = installer.InitializeSpellModels();
    BOOST_REQUIRE_EQUAL(count, 3u);
    for (unsigned int i = 0; i < count; ++ i) installer.ProcessSpellModel();
    BOOST_CHECK_EQUAL(installer.ConvertSpellModelsInit(), 1u);
    BOOST_CHECK_EQUAL(installer.ConvertSpellModel(), 1u);
    const std::string attacks = Join(ListFolder(game.Output() / "game" / "battle" / "models" / "attacks"));
    BOOST_TEST_MESSAGE(attacks);
    BOOST_CHECK_MESSAGE(attacks.find("fire.mesh") != std::string::npos, attacks);
    BOOST_CHECK_MESSAGE(attacks.find("fire.skeleton") != std::string::npos, attacks);
}

BOOST_AUTO_TEST_CASE(TestBattleEffectInstallerConvertsTheModelOfAnEffectWithItsTexture){
    TestLog::Ensure();
    EngineHost::Get();
    MakeModelGroup();
    if (!ImageCodec::Load()){
        BOOST_TEST_MESSAGE("The Ogre plugin Codec_STBI is not available: the textures of the models are not tested.");
        return;
    }
    InDataFolder data_folder;
    GameFolder game;
    AddLgp(game, "data/battle/magic.lgp", {{"fire.rsd", "@RSD940102\nPLY=FIRE.PLY\nTEX[0]=FIRE.TIM\n"},
      {"fire.p", AsText(ModelBuilder::PolygonFile(true))}, {"fire.tex", AsText(ModelBuilder::Texture())}});
    for (const char* folder : {"temp/effects", "game/battle/effects", "game/battle/images", "game/battle/models/effects"})
        boost::filesystem::create_directories(game.Output() / folder);
    DiskImage disk = game.Disk();
    BattleMeshExporter exporter(game.OutputDir() + "game/");
    std::vector<LgpEntry> files = ReadLgp((game.Game() / "data" / "battle" / "magic.lgp").string());
    BattleEffectInstaller installer(disk, game.OutputDir(), Ogre::ResourceGroupManager::getSingletonPtr(), exporter, files);
    BOOST_REQUIRE_EQUAL(installer.InitializeEffectModels(), 1u);
    BOOST_CHECK_EQUAL(installer.ConvertEffectModel(), 1u);
    installer.WriteEffectModels();
    const std::string models = Join(ListFolder(game.Output() / "game" / "battle" / "models" / "effects"));
    BOOST_TEST_MESSAGE(models);
    BOOST_CHECK_MESSAGE(models.find("common_fire.mesh") != std::string::npos, models);
    BOOST_CHECK_MESSAGE(models.find("common_fire.png") != std::string::npos, models);
    // The converted model is the one that is listed.
    BOOST_CHECK(game.Read("game/battle/effects/effects.lua").find("\"common_fire\"") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestWorldModelInstallerConvertsAModelWithItsAnimation){
    TestLog::Ensure();
    EngineHost::Get();
    MakeModelGroup();
    if (!ImageCodec::Load()){
        BOOST_TEST_MESSAGE("The Ogre plugin Codec_STBI is not available: the textures of the models are not tested.");
        return;
    }
    InDataFolder data_folder;
    GameFolder game;
    // The model "aaa" (the barrier) has the animation "aae".
    AddLgp(game, "data/wm/world_us.lgp", {
      {"aaa.hrc", AsText(ModelBuilder::Hrc("SKEL", {{"bone0", "root", {"AAA"}}}))},
      {"aaa.rsd", AsText(ModelBuilder::Rsd("AAA.PLY", {"AAA.TIM"}))},
      {"aaa.p", AsText(ModelBuilder::PolygonFile(true))},
      {"aaa.tex", AsText(ModelBuilder::Texture())},
      {"aae.a", AsText(ModelBuilder::Animation(3, 1))}});
    WorldModelInstaller installer(game.OutputDir(), game.OutputDir() + "game/", Ogre::ResourceGroupManager::getSingletonPtr());
    WorldArchive archive((game.Game() / "data" / "wm" / "world_us.lgp").string());
    installer.Install(archive);
    const std::string models = Join(ListFolder(game.Output() / "game" / "world" / "models"));
    BOOST_TEST_MESSAGE(models);
    BOOST_CHECK_MESSAGE(models.find(".mesh") != std::string::npos, models);
    BOOST_CHECK_MESSAGE(models.find(".skeleton") != std::string::npos, models);
    BOOST_CHECK_MESSAGE(models.find(".material") != std::string::npos, models);
    BOOST_CHECK_MESSAGE(models.find("aaa_aaa.png") != std::string::npos, models);
}

namespace{

    // The list of the fields: the number of them, and their names in 32 bytes each.
    std::string MapListData(const std::vector<std::string>& names){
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

}

BOOST_AUTO_TEST_CASE(TestFieldDataInstallerConvertsAField){
    TestLog::Ensure();
    EngineHost::Get();
    MakeModelGroup();
    if (!ImageCodec::Load()){
        BOOST_TEST_MESSAGE("The Ogre plugin Codec_STBI is not available: the backgrounds of the fields are not tested.");
        return;
    }
    InDataFolder data_folder;
    GameFolder game;
    // The field "valid_field" has a gateway to the field "second".
    AddLgp(game, "data/field/flevel.lgp", {{"maplist", MapListData({"valid_field", "second"})},
      {"valid_field", AsText(FieldBuilder::Lzs(FieldBuilder::Field(FieldBuilder::Script(), FieldBuilder::Triggers(1))))}});
    FieldsGroup::Use(game, {"maplist", "valid_field"});
    std::vector<std::string> log;
    DiskImage disk = game.Disk();
    FieldDataInstaller installer(disk, game.OutputDir(), [&log](std::string line){log.push_back(line);});
    const int count = installer.CollectSpawnAndScaleFactorsInit(Ogre::ResourceGroupManager::getSingletonPtr());
    BOOST_REQUIRE_EQUAL(count, 2);
    for (int i = 0; i < count; ++ i) installer.CollectSpawnAndScaleFactors(i);
    for (int i = 0; i < count; ++ i) installer.Convert(i);
    for (const std::string& line : log) BOOST_TEST_MESSAGE(line);
    const std::string folder = Join(ListFolder(game.Output() / "game" / "field" / "maps" / "valid_field"));
    BOOST_TEST_MESSAGE(folder);
    for (const char* file : {"map.xml", "script.lua", "bg.xml", "tiles.png", "wm.xml", "text.xml"})
        BOOST_CHECK_MESSAGE(game.Exists(std::string("game/field/maps/valid_field/") + file), std::string("Missing ") + file + ": " + folder);
    // The list of the maps has the converted field.
    installer.LoadInstalledFields();
    BOOST_CHECK_EQUAL(installer.WriteInit(), 1);
    installer.Write(0);
    installer.WriteEnd();
    BOOST_CHECK(game.Read("game/field/maps/_fields.xml").find("name=\"valid_field\"") != std::string::npos);
}
