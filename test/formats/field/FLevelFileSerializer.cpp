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

#include <OgreResourceGroupManager.h>
#include <OgreRoot.h>
#include <boost/test/unit_test.hpp>
#include <memory>
#include "BinaryData.h"
#include "InstallerManagers.h"
#include "TestLog.h"
#include "formats/field/BackgroundFileManager.h"
#include "formats/field/CameraMatrixFileManager.h"
#include "formats/field/FLevelFile.h"
#include "formats/field/FLevelFileSerializer.h"
#include "formats/field/PaletteFileManager.h"
#include "formats/field/TriggersFile.h"
#include "formats/field/WalkmeshFileManager.h"
#include "formats/model/FF7ModelListFileManager.h"

namespace{

    using BinaryData::Bytes;
    using BinaryData::Put16;
    using BinaryData::Put32;

    // The resource managers that the reader of a field uses to make the parts of it, and the group of their resources. They are
    // the ones that all the tests of the program share (a program can have only one of each), and live until its end.
    void Ogre3DInstance(){
        InstallerManagers::Install();
        Ogre::ResourceGroupManager& groups = Ogre::ResourceGroupManager::getSingleton();
        if (!groups.resourceGroupExists("fields")) groups.createResourceGroup("fields");
    }

    // The background section of a field with one enabled layer and no sprites.
    Bytes Background(){
        Bytes d;
        Put16(d, 0); Put16(d, 1);
        d.push_back(1);
        BinaryData::PutText(d, "PALETTE", 7);
        d.insert(d.end(), 20, 0);
        Put16(d, 0); Put16(d, 0);
        BinaryData::PutText(d, "BACK", 4);
        Put16(d, 320); Put16(d, 240); Put16(d, 0); Put16(d, 0);
        Put16(d, 0); Put16(d, 0);
        for (int layer = 1; layer < 4; ++ layer) d.push_back(0);
        BinaryData::PutText(d, "TEXTURE", 7);
        for (int page = 0; page < 42; ++ page) Put16(d, 0);
        BinaryData::PutText(d, "END", 3);
        return d;
    }

    // A field file with the nine sections.
    Bytes Field(const Bytes& script, const Bytes& encounters, const Bytes& walkmesh){
        Bytes camera(0x26, 0);
        Bytes models;
        Put16(models, 0); Put16(models, 0); Put16(models, 512);
        Bytes palette;
        Put32(palette, 10); Put16(palette, 0); Put16(palette, 0); Put16(palette, 0); Put16(palette, 0);
        const std::vector<Bytes> sections = {
            script, camera, models, palette, walkmesh, Bytes(), encounters, Bytes(56 + 12 * 24 + 12 * 16 + 12 + 12 * 16, 0),
            Background()
        };
        Bytes file;
        Put16(file, 0);
        Put32(file, 9);
        size_t offset = 2 + 4 + 9 * 4;
        for (const Bytes& section : sections){
            Put32(file, static_cast<uint32_t>(offset));
            offset += 4 + section.size();
        }
        for (const Bytes& section : sections){
            Put32(file, static_cast<uint32_t>(section.size()));
            file.insert(file.end(), section.begin(), section.end());
        }
        BinaryData::PutText(file, "FINAL FANTASY7", 14);
        return file;
    }

    Bytes WalkmeshSection(int x){
        Bytes d;
        Put32(d, 1);
        const int vertices[9] = {x, 0, 0, 0, x, 0, 0, 0, x};
        for (int v = 0; v < 3; ++ v){
            for (int c = 0; c < 3; ++ c) Put16(d, static_cast<uint16_t>(vertices[v * 3 + c]));
            Put16(d, 0);
        }
        Put16(d, 1); Put16(d, 2); Put16(d, 3);
        return d;
    }

    // A stream of data that is bigger than what its size says, like the one of a compressed file (LZSDataStream): its size
    // is the one of the compressed data, and the readers can't use it as the size of what is left to read.
    class ShortSizeStream: public Ogre::MemoryDataStream{
        public:
            ShortSizeStream(const Bytes& data, size_t reported_size): Ogre::MemoryDataStream(data.size()){
                std::memcpy(getPtr(), data.data(), data.size());
                mSize = reported_size;
            }
    };

    VGears::FLevelFilePtr Import(const Bytes& data){
        TestLog::Ensure();
        Ogre3DInstance();
        static int counter = 0;
        VGears::FLevelFilePtr field(
          new VGears::FLevelFile(nullptr, "field" + std::to_string(counter ++) + ".lgp", 0, "fields", true)
        );
        VGears::FLevelFileSerializer serializer;
        Ogre::DataStreamPtr stream = BinaryData::Stream(data);
        serializer.ImportFLevelFile(stream, field.getPointer());
        return field;
    }

}

BOOST_AUTO_TEST_CASE(TestFLevelReadsTheRawSections){
    const Bytes script = {1, 2, 3, 4, 5};
    const Bytes encounters = {9, 8, 7};
    VGears::FLevelFilePtr field = Import(Field(script, encounters, WalkmeshSection(256)));
    BOOST_CHECK(field->GetRawScript() == std::vector<u8>(script.begin(), script.end()));
    BOOST_CHECK(field->GetRawEncounter() == std::vector<u8>(encounters.begin(), encounters.end()));
}

BOOST_AUTO_TEST_CASE(TestFLevelMakesTheOtherPartsAsResources){
    VGears::FLevelFilePtr field = Import(Field({1}, {2}, WalkmeshSection(256)));
    BOOST_CHECK(!field->GetCameraMatrix().isNull());
    BOOST_CHECK(!field->GetModelList().isNull());
    BOOST_CHECK(!field->GetPalette().isNull());
    BOOST_CHECK(!field->GetWalkmesh().isNull());
    BOOST_CHECK(!field->GetTriggers().isNull());
    BOOST_CHECK(!field->GetBackground().isNull());
    // The camera and the model list were read.
    BOOST_CHECK_EQUAL(field->GetCameraMatrix()->GetCount(), 1u);
    BOOST_CHECK(field->GetModelList()->GetModels().empty());
    BOOST_CHECK(field->GetBackground()->GetLayers()[0].enabled);
}

BOOST_AUTO_TEST_CASE(TestFLevelWalkmeshIsScaledByTheUnitsOfTheField){
    // The coordinates of the walkmesh are divided by 128 (the units of the field).
    VGears::FLevelFilePtr field = Import(Field({1}, {2}, WalkmeshSection(256)));
    const auto& triangles = field->GetWalkmesh()->GetTriangles();
    BOOST_REQUIRE_EQUAL(triangles.size(), 1u);
    BOOST_CHECK(triangles[0].a == Ogre::Vector3(2, 0, 0));
    BOOST_CHECK(triangles[0].b == Ogre::Vector3(0, 2, 0));
    BOOST_CHECK(triangles[0].c == Ogre::Vector3(0, 0, 2));
    BOOST_CHECK_EQUAL(triangles[0].access_side[1], 2);
}

BOOST_AUTO_TEST_CASE(TestFLevelEmptyScriptAndEncounterSections){
    VGears::FLevelFilePtr field = Import(Field({}, {}, WalkmeshSection(128)));
    BOOST_CHECK(field->GetRawScript().empty());
    BOOST_CHECK(field->GetRawEncounter().empty());
}

BOOST_AUTO_TEST_CASE(TestFLevelOnlyVersionZero){
    TestLog::Ensure();
    Bytes data = Field({1}, {2}, WalkmeshSection(128));
    data[0] = 1;
    BOOST_CHECK_THROW(Import(data), Ogre::InvalidParametersException);
}

BOOST_AUTO_TEST_CASE(TestFLevelSectionsThatOverlapAreAnError){
    Bytes data = Field({1, 2, 3, 4, 5}, {2}, WalkmeshSection(128));
    // The second section starts inside the first one.
    data[6 + 4] = static_cast<uint8_t>(data[6] + 1);
    BOOST_CHECK_THROW(Import(data), Ogre::InvalidParametersException);
}

BOOST_AUTO_TEST_CASE(TestFLevelTruncatedFilesDoNotCrash){
    const Bytes full = Field({1, 2, 3}, {4, 5}, WalkmeshSection(128));
    for (size_t length = 0; length <= full.size(); length += 9){
        try{Import(Bytes(full.begin(), full.begin() + length));}
        catch (const Ogre::Exception&){}
        catch (const std::exception&){}
    }
}

BOOST_AUTO_TEST_CASE(TestFLevelReadsAllTheSectionsOfAStreamWithASmallerSize){
    // The sections have more data than the size of the stream says: none of them can be cut (the fields lost the pages of
    // their backgrounds like that).
    Bytes script(5000);
    for (size_t i = 0; i < script.size(); ++ i) script[i] = static_cast<uint8_t>(i * 7);
    const Bytes encounters = {9, 8, 7};
    const Bytes data = Field(script, encounters, WalkmeshSection(256));
    TestLog::Ensure();
    Ogre3DInstance();
    VGears::FLevelFilePtr field(new VGears::FLevelFile(nullptr, "short_size.lgp", 0, "fields", true));
    VGears::FLevelFileSerializer serializer;
    Ogre::DataStreamPtr stream(new ShortSizeStream(data, data.size() / 2));
    serializer.ImportFLevelFile(stream, field.getPointer());
    BOOST_CHECK(field->GetRawScript() == std::vector<u8>(script.begin(), script.end()));
    BOOST_CHECK(field->GetRawEncounter() == std::vector<u8>(encounters.begin(), encounters.end()));
}
