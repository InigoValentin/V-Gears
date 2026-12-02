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
#include "TestLog.h"
#include "formats/field/BackgroundFile.h"
#include "formats/field/BackgroundFileSerializer.h"

namespace{

    using BinaryData::Bytes;
    using BinaryData::Put16;

    const size_t SPRITE_SIZE = 52;

    void PutSprite(Bytes& d, int dst_x, int dst_y, int page){
        Put16(d, static_cast<uint16_t>(dst_x));
        Put16(d, static_cast<uint16_t>(dst_y));
        Put16(d, 1); Put16(d, 2);          // unknown_04
        Put16(d, 3); Put16(d, 4);          // src
        Put16(d, 5); Put16(d, 6);          // src2
        Put16(d, 99); Put16(d, 99);        // width, height (replaced by the layer size)
        Put16(d, static_cast<uint16_t>(page)); // palette page
        Put16(d, 7);                       // depth
        d.push_back(8); d.push_back(9);    // animation
        d.push_back(1); d.push_back(0);    // blending flags
        Put16(d, 10);                      // blending
        Put16(d, 11); Put16(d, 0);         // data pages
        Put16(d, 12);                      // colour depth
        for (int i = 0; i < 3; ++ i) BinaryData::Put32(d, 0);  // src_big
        Put16(d, 0); Put16(d, 0);          // unused
    }

    // A background where only layer 0 is enabled and has the given sprites.
    Bytes Background(const std::vector<std::pair<int, int>>& sprites, uint16_t count, bool end = true){
        Bytes d;
        Put16(d, 0); Put16(d, 1);
        d.push_back(1);                    // layer 0 enabled
        BinaryData::PutText(d, "PALETTE", 7);
        d.insert(d.end(), 20, 3);
        Put16(d, 0); Put16(d, 0);
        BinaryData::PutText(d, "BACK", 4);
        Put16(d, 320); Put16(d, 240); Put16(d, count); Put16(d, 0);
        Put16(d, 0); Put16(d, 0);
        for (const auto& s : sprites) PutSprite(d, s.first, s.second, 3);
        for (int layer = 1; layer < 4; ++ layer) d.push_back(0);   // other layers disabled
        BinaryData::PutText(d, "TEXTURE", 7);
        for (int page = 0; page < 42; ++ page) Put16(d, 0);        // pages disabled
        if (end) BinaryData::PutText(d, "END", 3);
        return d;
    }

    void Import(const Bytes& data, VGears::BackgroundFile& file){
        TestLog::Ensure();
        VGears::BackgroundFileSerializer serializer;
        Ogre::DataStreamPtr stream = BinaryData::Stream(data);
        serializer.ImportBackgroundFile(stream, &file);
    }

}

BOOST_AUTO_TEST_CASE(TestBackgroundSpriteSize){
    Bytes d;
    PutSprite(d, 0, 0, 0);
    BOOST_CHECK_EQUAL(d.size(), SPRITE_SIZE);
}

BOOST_AUTO_TEST_CASE(TestBackgroundReadsLayerAndSprites){
    VGears::BackgroundFile file(nullptr, "bg", 0, "test", true);
    Import(Background({{10, -20}, {30, 40}}, 2), file);
    const auto& layer = file.GetLayers()[0];
    BOOST_CHECK(layer.enabled);
    BOOST_CHECK_EQUAL(layer.width, 320);
    BOOST_CHECK_EQUAL(layer.height, 240);
    BOOST_REQUIRE_EQUAL(layer.sprites.size(), 2u);
    BOOST_CHECK_EQUAL(layer.sprites[0].dst.x, 10);
    BOOST_CHECK_EQUAL(layer.sprites[0].dst.y, -20);
    BOOST_CHECK_EQUAL(layer.sprites[0].src.x, 3);
    BOOST_CHECK_EQUAL(layer.sprites[0].palette_page, 3);
    BOOST_CHECK_EQUAL(layer.sprites[0].animation_id, 8);
    BOOST_CHECK_EQUAL(layer.sprites[0].animation_frame, 9);
    BOOST_CHECK(layer.sprites[0].has_blending[0]);
    BOOST_CHECK(!layer.sprites[0].has_blending[1]);
    BOOST_CHECK_EQUAL(layer.sprites[0].data_page, 11);
    // The size of the sprites comes from the layer, not from the file, and layer 0 has a fixed depth.
    BOOST_CHECK_EQUAL(layer.sprites[0].width, 16);
    BOOST_CHECK_EQUAL(layer.sprites[0].height, 16);
    BOOST_CHECK_EQUAL(layer.sprites[0].depth, 4095);
    BOOST_CHECK(!file.GetLayers()[1].enabled);
    BOOST_CHECK_EQUAL(file.GetPalette()[0], 3);
}

BOOST_AUTO_TEST_CASE(TestBackgroundDropsSpritesOutsideTheScreenRange){
    VGears::BackgroundFile file(nullptr, "bg", 0, "test", true);
    Import(Background({{10, 10}, {5000, 0}, {0, -2000}, {1024, -1024}}, 4), file);
    BOOST_CHECK_EQUAL(file.GetLayers()[0].sprites.size(), 2u);
}

BOOST_AUTO_TEST_CASE(TestBackgroundSpriteCountBiggerThanTheDataIsLimited){
    VGears::BackgroundFile file(nullptr, "bg", 0, "test", true);
    // The count takes the rest of the data as sprites, so what follows is misread: an error is fine, a crash or a
    // giant allocation is not.
    try{Import(Background({{1, 1}}, 65535), file);}
    catch (const Ogre::Exception&){}
    BOOST_CHECK(file.GetLayers()[0].sprites.size() <= 3u);
}

BOOST_AUTO_TEST_CASE(TestBackgroundTruncatedDataDoesNotCrash){
    const Bytes full = Background({{1, 2}, {3, 4}}, 2);
    for (size_t length = 0; length <= full.size(); ++ length){
        VGears::BackgroundFile file(nullptr, "bg", 0, "test", true);
        try{Import(Bytes(full.begin(), full.begin() + length), file);}
        catch (const Ogre::Exception&){}
        BOOST_CHECK(file.GetLayers()[0].sprites.size() <= 2u);
    }
}

BOOST_AUTO_TEST_CASE(TestBackgroundPageWithAnUnsupportedValueSizeIsAnError){
    Bytes d = Background({}, 0);
    // The first page is the first 2 bytes after "TEXTURE": enable it with a value size of 3.
    const size_t pos = d.size() - 3 - 42 * 2;
    d[pos] = 1; d[pos + 4] = 3;
    VGears::BackgroundFile file(nullptr, "bg", 0, "test", true);
    BOOST_CHECK_THROW(Import(d, file), Ogre::InvalidParametersException);
}
