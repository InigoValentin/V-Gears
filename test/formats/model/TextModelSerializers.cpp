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
#include "BinaryData.h"
#include "TestLog.h"
#include "formats/model/HRCFile.h"
#include "formats/model/HRCFileSerializer.h"
#include "formats/model/PFile.h"
#include "formats/model/PFileSerializer.h"
#include "formats/model/RSDFile.h"
#include "formats/model/RSDFileSerializer.h"

namespace{

    using BinaryData::Bytes;

    Bytes Text(const std::string& text){return Bytes(text.begin(), text.end());}

    void ImportHrc(const std::string& text, VGears::HRCFile& file){
        TestLog::Ensure();
        VGears::HRCFileSerializer serializer;
        Ogre::DataStreamPtr stream = BinaryData::Stream(Text(text));
        serializer.ImportHRCFile(stream, &file);
    }

    void ImportRsd(const std::string& text, VGears::RSDFile& file){
        TestLog::Ensure();
        VGears::RSDFileSerializer serializer;
        Ogre::DataStreamPtr stream = BinaryData::Stream(Text(text));
        serializer.ImportRSDFile(stream, &file);
    }

    const char* HRC =
      ":HEADER_BLOCK 2\n:SKELETON SKEL_1\n:BONES 2\n\n"
      "root\nroot\n0.0\n1 AAAA\n\n"
      "arm\nroot\n12.5\n2 BBBB CCCC\n\n";

}

BOOST_AUTO_TEST_CASE(TestHrcReadsTheSkeleton){
    VGears::HRCFile file(nullptr, "model", 0, "test", true);
    ImportHrc(HRC, file);
    BOOST_CHECK_EQUAL(file.GetSkeletonName(), "SKEL_1");
    BOOST_REQUIRE_EQUAL(file.GetBones().size(), 2u);
    BOOST_CHECK_EQUAL(file.GetBones()[0].name, "root");
    BOOST_CHECK_EQUAL(file.GetBones()[1].name, "arm");
    BOOST_CHECK_EQUAL(file.GetBones()[1].parent, "root");
    BOOST_CHECK_CLOSE(file.GetBones()[1].length, 12.5f / VGears::HRCFile::DOWN_SCALER, 0.001);
    BOOST_REQUIRE_EQUAL(file.GetBones()[1].rsd_names.size(), 2u);
    BOOST_CHECK_EQUAL(file.GetBones()[1].rsd_names[1], "CCCC");
}

BOOST_AUTO_TEST_CASE(TestHrcEmptyFileIsAnError){
    VGears::HRCFile file(nullptr, "model", 0, "test", true);
    BOOST_CHECK_THROW(ImportHrc("", file), Ogre::InvalidParametersException);
}

BOOST_AUTO_TEST_CASE(TestHrcHeaderDirectiveWithoutValueIsAnError){
    VGears::HRCFile file(nullptr, "model", 0, "test", true);
    BOOST_CHECK_THROW(ImportHrc(":HEADER_BLOCK\n\n", file), Ogre::InvalidParametersException);
}

BOOST_AUTO_TEST_CASE(TestHrcBoneCountBiggerThanTheDataIsLimited){
    VGears::HRCFile file(nullptr, "model", 0, "test", true);
    ImportHrc(":HEADER_BLOCK 2\n:SKELETON S\n:BONES 2000000000\n\nroot\nroot\n1\n0\n\n", file);
    BOOST_CHECK(file.GetBones().size() < 100);
    VGears::HRCFile negative(nullptr, "model", 0, "test", true);
    ImportHrc(":HEADER_BLOCK 2\n:SKELETON S\n:BONES -5\n\nroot\nroot\n1\n0\n\n", negative);
    BOOST_CHECK_EQUAL(negative.GetBones().size(), 1u);
}

BOOST_AUTO_TEST_CASE(TestHrcIncompleteBonesDoNotCrash){
    // A bone with only 2, or 3, lines used to read past its block.
    for (const char* bone : {"root\nroot\n\n", "root\nroot\n1.0\n\n", "root\n\n", "\n"}){
        VGears::HRCFile file(nullptr, "model", 0, "test", true);
        ImportHrc(std::string(":HEADER_BLOCK 2\n:SKELETON S\n:BONES 1\n\n") + bone, file);
        BOOST_CHECK_EQUAL(file.GetBones().size(), 1u);
        BOOST_CHECK(file.GetBones()[0].rsd_names.empty());
    }
}

BOOST_AUTO_TEST_CASE(TestHrcTruncatedTextDoesNotCrash){
    const std::string full = HRC;
    for (size_t length = 0; length <= full.size(); ++ length){
        VGears::HRCFile file(nullptr, "model", 0, "test", true);
        try{ImportHrc(full.substr(0, length), file);}
        catch (const Ogre::Exception&){}
    }
}

BOOST_AUTO_TEST_CASE(TestRsdReadsTheNames){
    VGears::RSDFile file(nullptr, "rsd", 0, "test", true);
    ImportRsd("@RSD940102\nPLY=AAAA.PLY\nMAT=AAAA.MAT\nGRP=AAAA.GRP\nNTEX=2\nTEX[0]=AAAA.TEX\nTEX[1]=BBBB.TEX\n", file);
    BOOST_CHECK_EQUAL(file.GetPolygonName(), "AAAA.PLY");
    BOOST_REQUIRE_EQUAL(file.GetTextureNames().size(), 2u);
    BOOST_CHECK_EQUAL(file.GetTextureNames()[1], "BBBB.TEX");
}

BOOST_AUTO_TEST_CASE(TestRsdWrongHeaderIsAnError){
    VGears::RSDFile file(nullptr, "rsd", 0, "test", true);
    BOOST_CHECK_THROW(ImportRsd("PLY=x\n", file), Ogre::InvalidParametersException);
}

BOOST_AUTO_TEST_CASE(TestRsdBadLinesAreErrors){
    VGears::RSDFile a(nullptr, "rsd", 0, "test", true);
    BOOST_CHECK_THROW(ImportRsd("@RSD940102\nnothing here\n", a), Ogre::InvalidParametersException);
    VGears::RSDFile b(nullptr, "rsd", 0, "test", true);
    BOOST_CHECK_THROW(ImportRsd("@RSD940102\nTEX[0]=a.tex\n", b), Ogre::InvalidParametersException);
    VGears::RSDFile c(nullptr, "rsd", 0, "test", true);
    BOOST_CHECK_THROW(ImportRsd("@RSD940102\nNTEX=1\nNTEX=2\n", c), Ogre::InvalidParametersException);
}

BOOST_AUTO_TEST_CASE(TestRsdTextureIndexOutsideTheListIsIgnored){
    // It used to write outside of the list.
    VGears::RSDFile file(nullptr, "rsd", 0, "test", true);
    ImportRsd("@RSD940102\nNTEX=1\nTEX[5]=far.tex\nTEX[0]=ok.tex\n", file);
    BOOST_REQUIRE_EQUAL(file.GetTextureNames().size(), 1u);
    BOOST_CHECK_EQUAL(file.GetTextureNames()[0], "ok.tex");
}

BOOST_AUTO_TEST_CASE(TestRsdTextureCountThatIsTooBigIsAnError){
    VGears::RSDFile file(nullptr, "rsd", 0, "test", true);
    BOOST_CHECK_THROW(ImportRsd("@RSD940102\nNTEX=4000000000\n", file), Ogre::InvalidParametersException);
}

namespace{

    // A P file: 32 header values (version, unknown, type, the 12 counts, a flag and 16 runtime values), then lists.
    Bytes PFile(uint32_t vertices, uint32_t actual_vertices, uint32_t polygons = 0){
        Bytes d;
        const uint32_t header[32] = {
            1, 0, 0, vertices, 0, 0, 0, 0, 0, polygons, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        };
        // The counts are in this order: vertices, normals, unknown1, texture coordinates, vertex colors, edges,
        // polygons, unknown2, unknown3, materials, groups, bboxes.
        uint32_t h[32] = {};
        for (int i = 0; i < 32; ++ i) h[i] = header[i];
        h[3] = vertices;
        h[9] = polygons;
        for (int i = 0; i < 32; ++ i) BinaryData::Put32(d, h[i]);
        for (uint32_t v = 0; v < actual_vertices; ++ v){
            for (int c = 0; c < 3; ++ c){
                const float f = static_cast<float>(v * 3 + c);
                uint32_t bits;
                std::memcpy(&bits, &f, 4);
                BinaryData::Put32(d, bits);
            }
        }
        return d;
    }

    void ImportP(const Bytes& data, VGears::PFile& file){
        VGears::PFileSerializer serializer;
        Ogre::DataStreamPtr stream = BinaryData::Stream(data);
        serializer.ImportPFile(stream, &file);
    }

}

BOOST_AUTO_TEST_CASE(TestPFileHeaderIs128Bytes){
    BOOST_CHECK_EQUAL(PFile(0, 0).size(), 128u);
}

BOOST_AUTO_TEST_CASE(TestPFileReadsVertices){
    VGears::PFile file(nullptr, "p", 0, "test", true);
    ImportP(PFile(2, 2), file);
    BOOST_REQUIRE_EQUAL(file.GetVertices().size(), 2u);
    BOOST_CHECK(file.GetVertices()[1] == Ogre::Vector3(3, 4, 5));
}

BOOST_AUTO_TEST_CASE(TestPFileCountsBiggerThanTheDataAreLimited){
    VGears::PFile file(nullptr, "p", 0, "test", true);
    ImportP(PFile(0xFFFFFFFFu, 3, 0xFFFFFFFFu), file);
    BOOST_CHECK_EQUAL(file.GetVertices().size(), 3u);
    BOOST_CHECK(file.GetPolygonDefinitions().empty());
}

BOOST_AUTO_TEST_CASE(TestPFileTruncatedDataDoesNotCrash){
    const Bytes full = PFile(3, 3);
    for (size_t length = 0; length <= full.size(); ++ length){
        VGears::PFile file(nullptr, "p", 0, "test", true);
        ImportP(Bytes(full.begin(), full.begin() + length), file);
        BOOST_CHECK(file.GetVertices().size() <= 3u);
    }
}
