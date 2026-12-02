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
#include <OgreException.h>
#include <cstring>
#include "BinaryData.h"
#include "formats/model/AFile.h"
#include "formats/model/AFileSerializer.h"
#include "formats/model/HRCFile.h"

namespace{

    using BinaryData::Bytes;

    void PutFloat(Bytes& data, float value){
        uint32_t bits;
        std::memcpy(&bits, &value, 4);
        BinaryData::Put32(data, bits);
    }

    // An animation: version, frame count, bone count, rotation order and 5 runtime values, then each frame has the
    // rotation and the translation of the root, and the rotation of each bone.
    Bytes Animation(uint32_t version, uint32_t frames_in_header, uint32_t bones, uint32_t frames_in_data){
        Bytes data;
        BinaryData::Put32(data, version);
        BinaryData::Put32(data, frames_in_header);
        BinaryData::Put32(data, bones);
        BinaryData::Put32(data, 0);
        for (int i = 0; i < 5; ++ i) BinaryData::Put32(data, 0);
        for (uint32_t frame = 0; frame < frames_in_data; ++ frame){
            for (int i = 0; i < 3; ++ i) PutFloat(data, static_cast<float>(frame * 10 + i));
            for (int i = 0; i < 3; ++ i) PutFloat(data, static_cast<float>(frame * 100 + i + 1));
            for (uint32_t bone = 0; bone < bones; ++ bone){
                for (int i = 0; i < 3; ++ i) PutFloat(data, static_cast<float>(frame * 1000 + bone * 10 + i));
            }
        }
        return data;
    }

    void Import(const Bytes& data, VGears::AFile& file){
        VGears::AFileSerializer serializer;
        Ogre::DataStreamPtr stream = BinaryData::Stream(data);
        serializer.ImportAFile(stream, &file);
    }

}

BOOST_AUTO_TEST_CASE(TestAFileSerializerReadsFramesAndBones){
    VGears::AFile file(nullptr, "animation", 0, "test", true);
    Import(Animation(1, 3, 2, 3), file);
    VGears::AFile::FrameList& frames = file.GetFrames();
    BOOST_REQUIRE_EQUAL(frames.size(), 3u);
    for (size_t frame = 0; frame < 3; ++ frame){
        BOOST_CHECK(frames[frame].root_rotation == Ogre::Vector3(frame * 10 + 0.0f, frame * 10 + 1.0f, frame * 10 + 2.0f));
        // The translation is scaled down.
        const Ogre::Vector3 translation(frame * 100 + 1.0f, frame * 100 + 2.0f, frame * 100 + 3.0f);
        BOOST_CHECK(frames[frame].root_translation.positionEquals(translation / VGears::HRCFile::DOWN_SCALER, 0.0001f));
        BOOST_REQUIRE_EQUAL(frames[frame].bone_rotations.size(), 2u);
        BOOST_CHECK(frames[frame].bone_rotations[1] == Ogre::Vector3(frame * 1000 + 10.0f, frame * 1000 + 11.0f, frame * 1000 + 12.0f));
    }
}

BOOST_AUTO_TEST_CASE(TestAFileSerializerOnlyVersion1){
    for (uint32_t version : {0u, 2u, 0x01000000u}){
        VGears::AFile file(nullptr, "animation", 0, "test", true);
        BOOST_CHECK_THROW(Import(Animation(version, 1, 1, 1), file), Ogre::InvalidParametersException);
    }
}

BOOST_AUTO_TEST_CASE(TestAFileSerializerWithoutFrames){
    VGears::AFile file(nullptr, "animation", 0, "test", true);
    Import(Animation(1, 0, 5, 0), file);
    BOOST_CHECK(file.GetFrames().empty());
}

BOOST_AUTO_TEST_CASE(TestAFileSerializerFrameCountBiggerThanTheData){
    // The header says 4 billion frames of 4 billion bones. Only the frames that are there are read.
    VGears::AFile huge(nullptr, "animation", 0, "test", true);
    Import(Animation(1, 0xFFFFFFFFu, 0xFFFFFFFFu, 0), huge);
    BOOST_CHECK(huge.GetFrames().empty());
    VGears::AFile few(nullptr, "animation", 0, "test", true);
    Import(Animation(1, 1000000, 2, 2), few);
    BOOST_CHECK_EQUAL(few.GetFrames().size(), 2u);
}

BOOST_AUTO_TEST_CASE(TestAFileSerializerLastFrameCutShortIsReadWithZeros){
    // Some original animations are truncated: the last frame is kept, with zeros for what is missing.
    Bytes data = Animation(1, 2, 1, 2);
    data.resize(data.size() - 5);
    VGears::AFile file(nullptr, "animation", 0, "test", true);
    Import(data, file);
    BOOST_REQUIRE_EQUAL(file.GetFrames().size(), 2u);
    // The frame has 1 bone: 2 vectors of the root and the rotation of the bone. 5 bytes are missing from the end: the
    // last float (z) is gone, and the one before is cut short, so z is zero.
    BOOST_CHECK_EQUAL(file.GetFrames()[1].bone_rotations[0].z, 0.0f);
    BOOST_CHECK(file.GetFrames()[1].root_rotation == Ogre::Vector3(10, 11, 12));
    BOOST_CHECK(file.GetFrames()[0].bone_rotations[0] == Ogre::Vector3(0, 1, 2));
}

BOOST_AUTO_TEST_CASE(TestAFileSerializerTruncatedDataDoesNotCrash){
    const Bytes full = Animation(1, 2, 2, 2);
    for (size_t length = 0; length <= full.size(); ++ length){
        VGears::AFile file(nullptr, "animation", 0, "test", true);
        try{Import(Bytes(full.begin(), full.begin() + length), file);}
        catch (const Ogre::InvalidParametersException&){}
        BOOST_CHECK(file.GetFrames().size() <= 2u);
    }
}
