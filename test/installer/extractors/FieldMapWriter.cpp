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
#include <tinyxml.h>
#include "BinaryData.h"
#include "DataFolder.h"
#include "TestLog.h"
#include "installer/extractors/FieldMapWriter.h"

namespace{

    using BinaryData::Bytes;

    typedef std::vector<u8> Raw;

    Raw WithTracks(const std::vector<int>& ids){
        Raw script = {1, 2, 3};
        for (int id : ids){
            script.push_back('A'); script.push_back('K'); script.push_back('A'); script.push_back('O');
            script.push_back(static_cast<u8>(id));
            script.push_back(0);
        }
        return script;
    }

    // A triggers section where every gateway is inactive, except the ones that are given, and no background trigger is
    // used. The gateway lines are 3D points: (index, 0, 0) to (index, 256, 0).
    Bytes Triggers(uint8_t control, const std::vector<int>& active_gateways){
        Bytes d;
        BinaryData::PutText(d, "test", 9);
        d.push_back(control);
        BinaryData::Put16(d, 0);
        for (int i = 0; i < 4; ++ i) BinaryData::Put16(d, 0);
        for (int i = 0; i < 4; ++ i) d.push_back(0);
        for (int i = 0; i < 4; ++ i) BinaryData::Put16(d, 0);
        d.insert(d.end(), 24, 0);
        for (int g = 0; g < 12; ++ g){
            const bool active = std::find(active_gateways.begin(), active_gateways.end(), g) != active_gateways.end();
            BinaryData::Put16(d, static_cast<uint16_t>(g * 128)); BinaryData::Put16(d, 0); BinaryData::Put16(d, 0);
            BinaryData::Put16(d, static_cast<uint16_t>(g * 128)); BinaryData::Put16(d, 256); BinaryData::Put16(d, 0);
            BinaryData::Put16(d, 0); BinaryData::Put16(d, 0); BinaryData::Put16(d, 0);   // destination
            BinaryData::Put16(d, active ? 1 : 32767);
            d.insert(d.end(), 4, 0);
        }
        d.insert(d.end(), 12 * 16, 0);   // background triggers, unused
        d.insert(d.end(), 12, 0);
        d.insert(d.end(), 12 * 16, 0);
        return d;
    }

    // Everything the writer needs, with a field called "test_field" (id 1).
    struct Fixture{

        boost::filesystem::path dir;
        MapList map_list = {"other", "test_field"};
        FieldSpawnPointsMap spawn_points;
        FieldScaleFactorMap scale_factors = {{0, 1.0f}, {1, 1.0f}};
        ModelsAndAnimationsDb models;
        std::vector<std::string> log;
        VGears::FLevelFilePtr field;

        Fixture(){
            TestLog::Ensure();
            dir = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
            boost::filesystem::create_directories(dir / FieldData::MAPS_DIR / "test_field");
            field = VGears::FLevelFilePtr(new VGears::FLevelFile(nullptr, "test_field", 0, "test", true));
            VGears::WalkmeshFilePtr walkmesh(new VGears::WalkmeshFile(nullptr, "wm", 0, "test", true));
            WalkmeshTriangle triangle;
            triangle.a = Ogre::Vector3(0, 0, 10);
            triangle.b = Ogre::Vector3(128, 0, 20);
            triangle.c = Ogre::Vector3(0, 128, 30);
            triangle.access_side[0] = 1;
            walkmesh->GetTriangles().push_back(triangle);
            field->SetWalkmesh(walkmesh);
            VGears::ModelListFilePtr model_list(new VGears::ModelListFile(nullptr, "models", 0, "test", true));
            field->SetModelList(model_list);
            SetTriggers(128, {});
        }

        ~Fixture(){boost::filesystem::remove_all(dir);}

        void SetTriggers(uint8_t control, const std::vector<int>& active){
            VGears::TriggersFilePtr triggers(new VGears::TriggersFile(nullptr, "triggers", 0, "test", true));
            VGears::TriggerFileSerializer serializer;
            Ogre::DataStreamPtr stream = BinaryData::Stream(Triggers(control, active));
            serializer.ImportTriggerFile(stream, triggers.getPointer());
            field->SetTriggers(triggers);
        }

        FieldMapWriter Writer(){
            return FieldMapWriter(
              dir.string(), map_list, spawn_points, scale_factors, models,
              [this](std::string line){log.push_back(line);}
            );
        }

        std::unique_ptr<TiXmlDocument> Load(const std::string& file){
            std::unique_ptr<TiXmlDocument> doc(new TiXmlDocument((dir / FieldData::MAPS_DIR / "test_field" / file).string()));
            BOOST_REQUIRE_MESSAGE(doc->LoadFile(), "can't read " << file);
            return doc;
        }
    };

    std::vector<TiXmlElement*> Children(TiXmlElement* parent, const std::string& name){
        std::vector<TiXmlElement*> list;
        for (TiXmlElement* e = parent->FirstChildElement(); e != nullptr; e = e->NextSiblingElement()){
            if (name.empty() || e->ValueStr() == name) list.push_back(e);
        }
        return list;
    }

    std::string Attr(TiXmlElement* e, const std::string& name){
        const std::string* value = e->Attribute(name);
        return value == nullptr ? "<none>" : *value;
    }

}

BOOST_AUTO_TEST_CASE(TestFieldMapWriterFindsTheMusicTracks){
    // The tracks are in the AKAO tags of the script, and the byte after each is the track plus 2.
    const std::vector<int> tracks = FieldMapWriter::ExtractMusicTrackIds(WithTracks({5, 2, 40}));
    BOOST_REQUIRE_EQUAL(tracks.size(), 3u);
    BOOST_CHECK_EQUAL(tracks[0], 3);
    BOOST_CHECK_EQUAL(tracks[1], 0);
    BOOST_CHECK_EQUAL(tracks[2], 38);
}

BOOST_AUTO_TEST_CASE(TestFieldMapWriterWithoutTracks){
    BOOST_CHECK(FieldMapWriter::ExtractMusicTrackIds(Raw()).empty());
    BOOST_CHECK(FieldMapWriter::ExtractMusicTrackIds(Raw{'A', 'K', 'A'}).empty());
    // A tag that ends the script has no track byte.
    BOOST_CHECK(FieldMapWriter::ExtractMusicTrackIds(Raw{'A', 'K', 'A', 'O'}).empty());
    // Other bytes before the tag, and the tag split in two.
    BOOST_CHECK(FieldMapWriter::ExtractMusicTrackIds(Raw{'A', 'K', 'x', 'A', 'O', 9, 9}).empty());
    BOOST_CHECK_EQUAL(FieldMapWriter::ExtractMusicTrackIds(Raw{'x', 'A', 'K', 'A', 'O', 7, 0}).size(), 1u);
}

BOOST_AUTO_TEST_CASE(TestFieldMapWriterWritesTheWalkmesh){
    Fixture f;
    f.Writer().WriteWalkmesh(f.field);
    std::unique_ptr<TiXmlDocument> doc = f.Load("wm.xml");
    const auto triangles = Children(doc->RootElement(), "triangle");
    BOOST_REQUIRE_EQUAL(triangles.size(), 1u);
    BOOST_CHECK_EQUAL(Attr(triangles[0], "a"), "0 0 10");
    BOOST_CHECK_EQUAL(Attr(triangles[0], "b"), "128 0 20");
    BOOST_CHECK_EQUAL(Attr(triangles[0], "a_b"), "1");
    BOOST_CHECK_EQUAL(Attr(triangles[0], "b_c"), "-1");
}

BOOST_AUTO_TEST_CASE(TestFieldMapWriterScalesTheWalkmeshWithTheField){
    Fixture f;
    f.scale_factors[1] = 2.0f;
    f.Writer().WriteWalkmesh(f.field);
    std::unique_ptr<TiXmlDocument> doc = f.Load("wm.xml");
    BOOST_CHECK_EQUAL(Attr(Children(doc->RootElement(), "triangle")[0], "b"), "64 0 10");
}

BOOST_AUTO_TEST_CASE(TestFieldMapWriterNeedsTheScaleFactorOfTheField){
    Fixture f;
    f.scale_factors.clear();
    BOOST_CHECK_THROW(f.Writer().WriteWalkmesh(f.field), std::runtime_error);
}

BOOST_AUTO_TEST_CASE(TestFieldMapWriterMapHasTheLinksAndTheRotation){
    Fixture f;
    f.field->SetRawEncounter(Raw());
    f.Writer().WriteMap(f.field, FieldDecompiler::DecompiledScript());
    std::unique_ptr<TiXmlDocument> doc = f.Load("map.xml");
    TiXmlElement* map = doc->RootElement();
    BOOST_CHECK_EQUAL(map->ValueStr(), "map");
    BOOST_CHECK_EQUAL(Attr(Children(map, "script")[0], "file_name"), "test_field/script.lua");
    BOOST_CHECK_EQUAL(Attr(Children(map, "background2d")[0], "file_name"), "test_field/bg.xml");
    BOOST_CHECK_EQUAL(Attr(Children(map, "texts")[0], "file_name"), "test_field/text.xml");
    BOOST_CHECK_EQUAL(Attr(Children(map, "walkmesh")[0], "file_name"), "test_field/wm.xml");
    BOOST_REQUIRE_EQUAL(Children(map, "movement_rotation").size(), 1u);
    BOOST_CHECK_EQUAL(Children(map, "encounters").size(), 0u);
}

BOOST_AUTO_TEST_CASE(TestFieldMapWriterEncounterTables){
    Fixture f;
    Raw encounters(48, 0);
    encounters[0] = 1;                // The first table is used,
    encounters[1] = 5;                // with this rate.
    const uint16_t battle = 12 | (3 << 10);
    encounters[2] = battle & 0xFF; encounters[3] = battle >> 8;                          // Battle 12, probability 3.
    const uint16_t special = 40 | (2 << 10);
    encounters[2 + 12] = special & 0xFF; encounters[3 + 12] = special >> 8;               // The 7th entry is special.
    f.field->SetRawEncounter(encounters);
    f.Writer().WriteMap(f.field, FieldDecompiler::DecompiledScript());
    std::unique_ptr<TiXmlDocument> doc = f.Load("map.xml");
    const auto tables = Children(Children(doc->RootElement(), "encounters")[0], "table");
    BOOST_REQUIRE_EQUAL(tables.size(), 1u);
    BOOST_CHECK_EQUAL(Attr(tables[0], "id"), "1");
    BOOST_CHECK_EQUAL(Attr(tables[0], "rate"), "5");
    const auto entries = Children(tables[0], "");
    BOOST_REQUIRE_EQUAL(entries.size(), 2u);
    BOOST_CHECK_EQUAL(entries[0]->ValueStr(), "battle");
    BOOST_CHECK_EQUAL(Attr(entries[0], "id"), "12");
    BOOST_CHECK_EQUAL(Attr(entries[0], "probability"), "3");
    BOOST_CHECK_EQUAL(entries[1]->ValueStr(), "special");
    BOOST_CHECK_EQUAL(Attr(entries[1], "id"), "40");
}

BOOST_AUTO_TEST_CASE(TestFieldMapWriterEncounterDataTooShortWritesNothing){
    Fixture f;
    f.field->SetRawEncounter(Raw(10, 1));
    f.Writer().WriteMap(f.field, FieldDecompiler::DecompiledScript());
    std::unique_ptr<TiXmlDocument> doc = f.Load("map.xml");
    BOOST_CHECK_EQUAL(Children(doc->RootElement(), "encounters").size(), 0u);
}

BOOST_AUTO_TEST_CASE(TestFieldMapWriterTracksAndTriggerLines){
    Fixture f;
    f.field->SetRawScript(WithTracks({4, 9}));
    f.field->SetRawEncounter(Raw());
    f.SetTriggers(128, {2, 5});
    f.Writer().WriteMap(f.field, FieldDecompiler::DecompiledScript());
    std::unique_ptr<TiXmlDocument> doc = f.Load("map.xml");
    const auto tracks = Children(Children(doc->RootElement(), "tracks")[0], "track");
    BOOST_REQUIRE_EQUAL(tracks.size(), 2u);
    BOOST_CHECK_EQUAL(Attr(tracks[1], "id"), "1");
    BOOST_CHECK_EQUAL(Attr(tracks[1], "track_id"), "7");
    // Only the gateways with a destination get a line, named after their index.
    const auto lines = Children(doc->RootElement(), "entity_trigger");
    BOOST_REQUIRE_EQUAL(lines.size(), 2u);
    BOOST_CHECK_EQUAL(Attr(lines[0], "name"), "Gateway2");
    BOOST_CHECK_EQUAL(Attr(lines[1], "name"), "Gateway5");
    BOOST_CHECK_EQUAL(Attr(lines[0], "enabled"), "true");
    // The vertices are divided by 128 times the scale of the field: (256, 0, 0) to (256, 256, 0) is (2, 0, 0) to (2, 2, 0).
    BOOST_CHECK_EQUAL(Attr(lines[0], "point1"), "2 0 0");
    BOOST_CHECK_EQUAL(Attr(lines[0], "point2"), "2 2 0");
}

BOOST_AUTO_TEST_CASE(TestFieldMapWriterEntitiesAreWrittenInTheOrderOfTheirIndex){
    Fixture f;
    f.field->SetRawEncounter(Raw());
    FieldDecompiler::DecompiledScript script;
    FieldDecompiler::FieldEntity second;
    second.name = "Second";
    second.char_id = static_cast<uint>(-1);
    second.index = 7;
    FieldDecompiler::FieldEntity first;
    first.name = "First";
    first.char_id = static_cast<uint>(-1);
    first.index = 2;
    script.entities = {second, first};
    f.Writer().WriteMap(f.field, script);
    std::unique_ptr<TiXmlDocument> doc = f.Load("map.xml");
    const auto scripts = Children(doc->RootElement(), "entity_script");
    BOOST_REQUIRE_EQUAL(scripts.size(), 2u);
    BOOST_CHECK_EQUAL(Attr(scripts[0], "name"), "First");
    BOOST_CHECK_EQUAL(Attr(scripts[1], "name"), "Second");
}

BOOST_AUTO_TEST_CASE(TestFieldMapWriterScriptLinesBecomeTriggersNotScripts){
    Fixture f;
    f.field->SetRawEncounter(Raw());
    FieldDecompiler::DecompiledScript script;
    FieldDecompiler::Line line;
    line.name = "Line1";
    line.index = 1;
    line.point_a = {128.0f, 0.0f, 0.0f};
    line.point_b = {0.0f, 128.0f, 0.0f};
    script.lines.push_back(line);
    FieldDecompiler::FieldEntity entity;
    entity.name = "Line1";
    entity.char_id = static_cast<uint>(-1);
    entity.index = 1;
    script.entities.push_back(entity);
    f.Writer().WriteMap(f.field, script);
    std::unique_ptr<TiXmlDocument> doc = f.Load("map.xml");
    BOOST_CHECK_EQUAL(Children(doc->RootElement(), "entity_script").size(), 0u);
    BOOST_REQUIRE_EQUAL(Children(doc->RootElement(), "entity_trigger").size(), 1u);
    BOOST_CHECK_EQUAL(Attr(Children(doc->RootElement(), "entity_trigger")[0], "name"), "Line1");
}

namespace{

    SpawnPointDb::Record Entrance(const u16 from_field, const u32 index, const s16 x, const s16 y, const s16 z, const u8 dir){
        SpawnPointDb::Record record;
        record.field_id = from_field;
        record.gateway_index_or_map_jump_address = index;
        record.gateway.destination.x = x;
        record.gateway.destination.y = y;
        record.gateway.destination.z = z;
        record.gateway.destination_field_id = 1;
        record.gateway.dir = dir;
        return record;
    }

}

BOOST_AUTO_TEST_CASE(TestFieldMapWriterEntrancesAreEntityPointsWithTheDirectionOfTheGateway){
    Fixture f;
    f.field->SetRawEncounter(Raw());
    // From the door 3 of the field "other": the destination is (256, 128) of the units of the gateways, on the triangle 0.
    FieldData::AddSpawnPoint(f.spawn_points, Entrance(0, 3, 256, 128, 0, 64));
    f.Writer().WriteMap(f.field, FieldDecompiler::DecompiledScript());
    std::unique_ptr<TiXmlDocument> doc = f.Load("map.xml");
    const auto points = Children(doc->RootElement(), "entity_point");
    BOOST_REQUIRE_EQUAL(points.size(), 1u);
    BOOST_CHECK_EQUAL(Attr(points[0], "name"), "Spawn_other_3");
    // The height is the one of the floor of the triangle at that point, not the one of its first vertex (10).
    BOOST_CHECK_EQUAL(Attr(points[0], "position"), "2 1 10.3125");
    BOOST_CHECK_CLOSE(std::stof(Attr(points[0], "rotation")), 90.0f, 0.01f);
}

BOOST_AUTO_TEST_CASE(TestFieldMapWriterEntrancesFromScriptsAreNamedAfterTheScript){
    Fixture f;
    f.field->SetRawEncounter(Raw());
    SpawnPointDb::Record record = Entrance(0, 77, 128, 128, 0, 0);
    record.from_script = true;
    record.entity_name = "Door";
    record.script_function_name = "script_1";
    FieldData::AddSpawnPoint(f.spawn_points, record);
    f.Writer().WriteMap(f.field, FieldDecompiler::DecompiledScript());
    std::unique_ptr<TiXmlDocument> doc = f.Load("map.xml");
    BOOST_CHECK_EQUAL(Attr(Children(doc->RootElement(), "entity_point")[0], "name"), "other_Door_script_1_addr_77");
}

BOOST_AUTO_TEST_CASE(TestFieldMapWriterLooksForTheTriangleOfAnEntranceThatHasNone){
    Fixture f;
    f.field->SetRawEncounter(Raw());
    // The triangle 9 does not exist: the entrance is placed on the triangle that has its position (0.5, 0.5), the first.
    FieldData::AddSpawnPoint(f.spawn_points, Entrance(0, 1, 64, 64, 9, 0));
    f.Writer().WriteMap(f.field, FieldDecompiler::DecompiledScript());
    BOOST_CHECK(f.log.empty());
    std::unique_ptr<TiXmlDocument> doc = f.Load("map.xml");
    BOOST_CHECK_EQUAL(Attr(Children(doc->RootElement(), "entity_point")[0], "position"), "0.5 0.5 10.1172");
}

BOOST_AUTO_TEST_CASE(TestFieldMapWriterWarnsOfAnEntranceThatIsNotOnTheWalkmesh){
    Fixture f;
    f.field->SetRawEncounter(Raw());
    // Neither the triangle nor the position are on the walkmesh: it is placed on the first triangle, and it is reported.
    FieldData::AddSpawnPoint(f.spawn_points, Entrance(0, 1, 30000, 30000, 9, 0));
    f.Writer().WriteMap(f.field, FieldDecompiler::DecompiledScript());
    BOOST_REQUIRE_EQUAL(f.log.size(), 1u);
    BOOST_CHECK(f.log[0].find("[WARNING] In field test_field") != std::string::npos);
    BOOST_CHECK(f.log[0].find("the door 1") != std::string::npos);
    // The same from a script.
    f.log.clear();
    SpawnPointDb::Record record = Entrance(0, 5, 30000, 30000, 9, 0);
    record.from_script = true;
    record.entity_name = "Guard";
    record.script_function_name = "on_start";
    FieldData::AddSpawnPoint(f.spawn_points, record);
    f.Writer().WriteMap(f.field, FieldDecompiler::DecompiledScript());
    BOOST_CHECK(std::any_of(f.log.begin(), f.log.end(), [](const std::string& line){return line.find("the script Guard:on_start") != std::string::npos;}));
}

BOOST_AUTO_TEST_CASE(TestFieldMapWriterModelsWithTheirOwnScaleAreDrawnSmallerOrBigger){
    InDataFolder data;
    Fixture f;
    f.field->SetRawEncounter(Raw());
    f.field->GetModelList()->SetScale(512);
    VGears::ModelListFile::ModelDescription normal;
    normal.name = "Normal";
    normal.type = VGears::ModelListFile::NPC;
    normal.hrc_name = "AAAA.HRC";
    normal.scale = "512";
    VGears::ModelListFile::ModelDescription small = normal;
    small.name = "Small";
    small.hrc_name = "BBBB.HRC";
    small.scale = "200";
    f.field->GetModelList()->GetModels() = {normal, small};
    FieldDecompiler::DecompiledScript script;
    FieldDecompiler::FieldEntity a;
    a.name = "Normal";
    a.char_id = 0;
    a.index = 1;
    FieldDecompiler::FieldEntity b;
    b.name = "Small";
    b.char_id = 1;
    b.index = 2;
    script.entities = {a, b};
    f.Writer().WriteMap(f.field, script);
    std::unique_ptr<TiXmlDocument> doc = f.Load("map.xml");
    const auto models = Children(doc->RootElement(), "entity_model");
    BOOST_REQUIRE_EQUAL(models.size(), 2u);
    BOOST_CHECK_EQUAL(Attr(models[0], "scale"), "0.03125 0.03125 0.03125");
    BOOST_CHECK_CLOSE(std::stof(Attr(models[1], "scale")), 0.03125f * 200.0f / 512.0f, 0.01);
}

BOOST_AUTO_TEST_CASE(TestFieldMapWriterModelsOfTheFieldAreEntitiesWithTheirAnimations){
    InDataFolder data;
    Fixture f;
    f.field->SetRawEncounter(Raw());
    VGears::ModelListFile::ModelDescription player;
    player.name = "Cloud";
    player.type = VGears::ModelListFile::PLAYER;
    player.hrc_name = "AAAA.HRC";
    player.animations.push_back({"WALK.A", 0});
    player.animations.push_back({"RUN.A", 0});
    VGears::ModelListFile::ModelDescription npc;
    npc.name = "Guard";
    npc.type = VGears::ModelListFile::NPC;
    npc.hrc_name = "BBBB.HRC";
    f.field->GetModelList()->GetModels() = {player, npc};
    // The player is placed at the first entrance.
    FieldData::AddSpawnPoint(f.spawn_points, Entrance(0, 1, 256, 128, 0, 0));
    FieldDecompiler::DecompiledScript script;
    FieldDecompiler::FieldEntity cloud;
    cloud.name = "Cloud";
    cloud.char_id = 0;
    cloud.index = 1;
    FieldDecompiler::FieldEntity guard;
    guard.name = "Guard";
    guard.char_id = 1;
    guard.index = 2;
    script.entities = {guard, cloud};
    f.Writer().WriteMap(f.field, script);
    std::unique_ptr<TiXmlDocument> doc = f.Load("map.xml");
    const auto models = Children(doc->RootElement(), "entity_model");
    BOOST_REQUIRE_EQUAL(models.size(), 2u);
    BOOST_CHECK_EQUAL(Attr(models[0], "name"), "Cloud");
    BOOST_CHECK_EQUAL(Attr(models[0], "index"), "1");
    BOOST_CHECK_EQUAL(Attr(models[0], "position"), "2 1 10.3125");
    BOOST_CHECK_EQUAL(Attr(models[0], "scale"), "0.03125 0.03125 0.03125");
    BOOST_CHECK_EQUAL(Attr(models[1], "name"), "Guard");
    BOOST_CHECK_EQUAL(Attr(models[1], "position"), "0 0 0");
    BOOST_CHECK(Attr(models[0], "file_name") != "<none>");
    // The animations of the model are remembered to be installed.
    BOOST_CHECK(!f.models.ModelAnimations("AAAA.HRC").empty());
    BOOST_CHECK_EQUAL(f.models.ModelAnimations("AAAA.HRC").size(), 2u);
}
