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
#include "BinaryData.h"
#include "formats/field/FF7WalkmeshFileSerializer.h"
#include "formats/field/WalkmeshFile.h"

namespace{

    using BinaryData::Bytes;

    struct Tri{
        int16_t v[9];
        int16_t access[3];
    };

    // A walkmesh: the number of triangles, the vertices of all of them, then the access of all of them.
    Bytes Walkmesh(const std::vector<Tri>& triangles, uint32_t count){
        Bytes data;
        BinaryData::Put32(data, count);
        // Each vertex has 3 coordinates and a padding value.
        for (const Tri& t : triangles){
            for (int vertex = 0; vertex < 3; ++ vertex){
                for (int i = 0; i < 3; ++ i) BinaryData::Put16(data, static_cast<uint16_t>(t.v[vertex * 3 + i]));
                BinaryData::Put16(data, 0xABCD);
            }
        }
        for (const Tri& t : triangles) for (int i = 0; i < 3; ++ i) BinaryData::Put16(data, static_cast<uint16_t>(t.access[i]));
        return data;
    }

    Bytes Walkmesh(const std::vector<Tri>& triangles){return Walkmesh(triangles, static_cast<uint32_t>(triangles.size()));}

    VGears::WalkmeshFile::TriangleList Import(const Bytes& data){
        VGears::WalkmeshFile file(nullptr, "walkmesh", 0, "test", true);
        VGears::WalkmeshFileSerializer serializer;
        Ogre::DataStreamPtr stream = BinaryData::Stream(data);
        serializer.ImportWalkmeshFile(stream, &file);
        return file.GetTriangles();
    }

}

BOOST_AUTO_TEST_CASE(TestWalkmeshReadsTrianglesAndAccess){
    const std::vector<Tri> input = {
        {{0, 0, 0, 100, 0, 0, 0, 100, 0}, {1, -1, 2}},
        {{-5, 6, -7, 8, -9, 10, 32767, -32768, 0}, {-1, 0, -1}},
    };
    const VGears::WalkmeshFile::TriangleList triangles = Import(Walkmesh(input));
    BOOST_REQUIRE_EQUAL(triangles.size(), 2u);
    BOOST_CHECK(triangles[0].a == Ogre::Vector3(0, 0, 0));
    BOOST_CHECK(triangles[0].b == Ogre::Vector3(100, 0, 0));
    BOOST_CHECK(triangles[0].c == Ogre::Vector3(0, 100, 0));
    BOOST_CHECK_EQUAL(triangles[0].access_side[0], 1);
    BOOST_CHECK_EQUAL(triangles[0].access_side[1], -1);
    BOOST_CHECK_EQUAL(triangles[0].access_side[2], 2);
    // The coordinates are signed.
    BOOST_CHECK(triangles[1].a == Ogre::Vector3(-5, 6, -7));
    BOOST_CHECK(triangles[1].b == Ogre::Vector3(8, -9, 10));
    BOOST_CHECK(triangles[1].c == Ogre::Vector3(32767, -32768, 0));
    BOOST_CHECK_EQUAL(triangles[1].access_side[0], -1);
    BOOST_CHECK_EQUAL(triangles[1].access_side[1], 0);
    BOOST_CHECK(!triangles[1].locked);
}

BOOST_AUTO_TEST_CASE(TestWalkmeshWithoutTriangles){
    BOOST_CHECK(Import(Walkmesh({})).empty());
}

BOOST_AUTO_TEST_CASE(TestWalkmeshImportReplacesWhatWasThere){
    VGears::WalkmeshFile file(nullptr, "walkmesh", 0, "test", true);
    VGears::WalkmeshFileSerializer serializer;
    Ogre::DataStreamPtr first = BinaryData::Stream(Walkmesh({{{1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 0, 0}}}));
    serializer.ImportWalkmeshFile(first, &file);
    Ogre::DataStreamPtr second = BinaryData::Stream(Walkmesh({}));
    serializer.ImportWalkmeshFile(second, &file);
    BOOST_CHECK(file.GetTriangles().empty());
}

BOOST_AUTO_TEST_CASE(TestWalkmeshCountBiggerThanTheDataIsLimited){
    // A damaged file can say that it has billions of triangles. Only the ones that fit in the data are read, and it
    // doesn't try to reserve memory for the others.
    Bytes data = Walkmesh({{{1, 2, 3, 4, 5, 6, 7, 8, 9}, {1, 2, 3}}}, 0xFFFFFFFFu);
    const VGears::WalkmeshFile::TriangleList triangles = Import(data);
    BOOST_CHECK_EQUAL(triangles.size(), 1u);
    BOOST_CHECK_EQUAL(Import(Walkmesh({}, 1000000)).size(), 0u);
}

BOOST_AUTO_TEST_CASE(TestWalkmeshTruncatedDataGivesZerosNotGarbage){
    // Every prefix must load. What is missing is read as zeros.
    const Bytes full = Walkmesh({{{1, 2, 3, 4, 5, 6, 7, 8, 9}, {1, 2, 3}}, {{9, 8, 7, 6, 5, 4, 3, 2, 1}, {3, 2, 1}}});
    for (size_t length = 0; length <= full.size(); ++ length){
        const VGears::WalkmeshFile::TriangleList triangles = Import(Bytes(full.begin(), full.begin() + length));
        BOOST_CHECK(triangles.size() <= 2u);
        for (const auto& triangle : triangles){
            BOOST_CHECK(std::abs(triangle.a.x) <= 9 && std::abs(triangle.c.z) <= 9);
        }
    }
}
