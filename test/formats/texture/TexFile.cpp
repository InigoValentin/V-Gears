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
#include <OgreDataStream.h>
#include <OgreException.h>
#include <cstring>
#include <limits>
#include <vector>
#include "TestLog.h"
#include "formats/texture/TexCodec.h"
#include "formats/texture/TexFile.h"

namespace{

    typedef std::vector<VGears::uint8> Bytes;

    struct Color{VGears::uint8 b, g, r, a;};

    // A TEX file with a palette: the header, the colors of the palette, and an index for each pixel.
    Bytes Tex(
      int width, int height, const std::vector<Color>& palette, const Bytes& indices, int version = 1,
      bool paletted = true, int header_colors = std::numeric_limits<int>::min()
    ){
        VGears::TexFile::Header header;
        std::memset(&header, 0, sizeof(header));
        header.version = version;
        header.image_data.width = width;
        header.image_data.height = height;
        header.palette_data.flag = paletted ? 1 : 0;
        header.palette_data.total_color_count
          = header_colors != std::numeric_limits<int>::min() ? header_colors : static_cast<int>(palette.size());
        Bytes data(sizeof(header));
        std::memcpy(data.data(), &header, sizeof(header));
        for (size_t i = 0; i < palette.size(); ++ i){
            data.push_back(palette[i].b);
            data.push_back(palette[i].g);
            data.push_back(palette[i].r);
            data.push_back(palette[i].a);
        }
        data.insert(data.end(), indices.begin(), indices.end());
        return data;
    }

    Ogre::DataStreamPtr Stream(const Bytes& data){
        Ogre::MemoryDataStream* stream = new Ogre::MemoryDataStream(data.size());
        if (!data.empty()) std::memcpy(stream->getPtr(), data.data(), data.size());
        return Ogre::DataStreamPtr(stream);
    }

    const std::vector<Color> PALETTE = {{1, 2, 3, 255}, {10, 20, 30, 128}, {100, 110, 120, 0}};

}

BOOST_AUTO_TEST_CASE(TestTexHeaderIs0xECBytes){
    // The header of the TEX files is 0xEC bytes of 4 byte values: the reading code depends on the packing.
    BOOST_CHECK_EQUAL(sizeof(VGears::TexFile::Header) % 4, 0u);
    BOOST_CHECK_EQUAL(sizeof(VGears::TexFile::Header), 0xECu);
}

BOOST_AUTO_TEST_CASE(TestTexReadsAPalettedImage){
    Ogre::DataStreamPtr stream = Stream(Tex(2, 2, PALETTE, {0, 1, 2, 1}));
    VGears::TexFile tex;
    tex.Read(stream);
    BOOST_REQUIRE_EQUAL(tex.image_data_.size(), 4u);
    // The pixels are the colors of the palette that the indices point to.
    const std::vector<Color> expected = {PALETTE[0], PALETTE[1], PALETTE[2], PALETTE[1]};
    for (size_t i = 0; i < 4; ++ i){
        VGears::TexFile::Color pixel = tex.image_data_[i];
        BOOST_CHECK_EQUAL(std::memcmp(&pixel, &expected[i], 4), 0);
    }
    BOOST_CHECK_EQUAL(tex.palette.size(), 3u);
}

BOOST_AUTO_TEST_CASE(TestTexPixelDataAndImageData){
    Ogre::DataStreamPtr stream = Stream(Tex(3, 1, PALETTE, {2, 0, 1}));
    VGears::TexFile tex;
    tex.Read(stream);
    std::unique_ptr<Ogre::MemoryDataStream> pixels(tex.GetPixelData());
    BOOST_REQUIRE_EQUAL(pixels->size(), 12u);
    BOOST_CHECK_EQUAL(std::memcmp(pixels->getPtr(), &PALETTE[2], 4), 0);
    BOOST_CHECK_EQUAL(std::memcmp(pixels->getPtr() + 4, &PALETTE[0], 4), 0);
    std::unique_ptr<Ogre::ImageCodec::ImageData> info(tex.GetImageData());
    BOOST_CHECK_EQUAL(info->width, 3u);
    BOOST_CHECK_EQUAL(info->height, 1u);
    BOOST_CHECK_EQUAL(info->size, 12u);
    BOOST_CHECK_EQUAL(info->depth, 1u);
    BOOST_CHECK_EQUAL(info->num_mipmaps, 0);
    BOOST_CHECK_EQUAL(info->format, Ogre::PF_A8R8G8B8);
}

BOOST_AUTO_TEST_CASE(TestTexUsesTheColorCountOfTheHeaderWhenThePaletteHasNone){
    // The count of the palette data is 0: the count of the header is used.
    Bytes data = Tex(1, 1, PALETTE, {2}, 1, true, 0);
    VGears::TexFile::Header header;
    std::memcpy(&header, data.data(), sizeof(header));
    header.palette_total_color_count = 3;
    std::memcpy(data.data(), &header, sizeof(header));
    Ogre::DataStreamPtr stream = Stream(data);
    VGears::TexFile tex;
    tex.Read(stream);
    BOOST_CHECK_EQUAL(tex.palette.size(), 3u);
    VGears::TexFile::Color pixel = tex.image_data_[0];
    BOOST_CHECK_EQUAL(std::memcmp(&pixel, &PALETTE[2], 4), 0);
}

BOOST_AUTO_TEST_CASE(TestTexOtherVersionsAreRejected){
    for (int version : {0, 2, 0x100}){
        Ogre::DataStreamPtr stream = Stream(Tex(1, 1, PALETTE, {0}, version));
        VGears::TexFile tex;
        BOOST_CHECK_THROW(tex.Read(stream), Ogre::UnimplementedException);
    }
}

BOOST_AUTO_TEST_CASE(TestTexWithoutPaletteIsNotImplemented){
    Ogre::DataStreamPtr stream = Stream(Tex(1, 1, {}, {0}, 1, false));
    VGears::TexFile tex;
    BOOST_CHECK_THROW(tex.Read(stream), Ogre::UnimplementedException);
}

BOOST_AUTO_TEST_CASE(TestTexIndexOutsideThePaletteIsAnError){
    Ogre::DataStreamPtr stream = Stream(Tex(2, 1, PALETTE, {0, 3}));
    VGears::TexFile tex;
    BOOST_CHECK_THROW(tex.Read(stream), Ogre::InvalidParametersException);
}

BOOST_AUTO_TEST_CASE(TestTexTruncatedFilesDoNotCrash){
    // The data is cut at every length: it must raise an error or give an image, not read outside.
    const Bytes full = Tex(4, 4, PALETTE, Bytes(16, 1));
    for (size_t length = 0; length <= full.size(); length += 5){
        Ogre::DataStreamPtr stream = Stream(Bytes(full.begin(), full.begin() + length));
        VGears::TexFile tex;
        try{tex.Read(stream);}
        catch (const Ogre::Exception&){}
    }
}

BOOST_AUTO_TEST_CASE(TestTexEmptyImage){
    Ogre::DataStreamPtr stream = Stream(Tex(0, 0, PALETTE, {}));
    VGears::TexFile tex;
    tex.Read(stream);
    BOOST_CHECK(tex.image_data_.empty());
}

BOOST_AUTO_TEST_CASE(TestTexImpossibleSizesAreRejected){
    // A damaged header must raise an error and not try to allocate what it says.
    for (int size : {-1, -100000, 0x7FFFFFFF}){
        Ogre::DataStreamPtr wide = Stream(Tex(size, 2, PALETTE, {0, 0}));
        VGears::TexFile a;
        BOOST_CHECK_THROW(a.Read(wide), Ogre::InvalidParametersException);
        Ogre::DataStreamPtr tall = Stream(Tex(2, size, PALETTE, {0, 0}));
        VGears::TexFile b;
        BOOST_CHECK_THROW(b.Read(tall), Ogre::InvalidParametersException);
    }
    // Each side is fine, the product is not.
    Ogre::DataStreamPtr both = Stream(Tex(100000, 100000, PALETTE, {0}));
    VGears::TexFile c;
    BOOST_CHECK_THROW(c.Read(both), Ogre::InvalidParametersException);
}

BOOST_AUTO_TEST_CASE(TestTexImpossiblePaletteSizesAreRejected){
    for (int count : {-1, 0x7FFFFFFF}){
        Ogre::DataStreamPtr stream = Stream(Tex(1, 1, PALETTE, {0}, 1, true, count));
        VGears::TexFile tex;
        BOOST_CHECK_THROW(tex.Read(stream), Ogre::InvalidParametersException);
    }
}

BOOST_AUTO_TEST_CASE(TestTexWithAnEmptyPaletteAndPixelsIsAnError){
    // Every pixel points to a color that doesn't exist.
    Ogre::DataStreamPtr stream = Stream(Tex(1, 1, {}, {0}, 1, true, 0));
    VGears::TexFile tex;
    BOOST_CHECK_THROW(tex.Read(stream), Ogre::InvalidParametersException);
}

BOOST_AUTO_TEST_CASE(TestTexCodecDecodes){
    TestLog::Ensure();
    VGears::TexCodec codec;
    BOOST_CHECK_EQUAL(codec.getType(), "tex");
    Ogre::DataStreamPtr stream = Stream(Tex(2, 1, PALETTE, {1, 2}));
    Ogre::Codec::DecodeResult result = codec.decode(stream);
    BOOST_REQUIRE(result.first != nullptr);
    BOOST_CHECK_EQUAL(result.first->size(), 8u);
    Ogre::ImageCodec::ImageData* info = static_cast<Ogre::ImageCodec::ImageData*>(result.second.get());
    BOOST_CHECK_EQUAL(info->width, 2u);
    BOOST_CHECK_EQUAL(info->height, 1u);
}

BOOST_AUTO_TEST_CASE(TestTexCodecDoesNotEncode){
    TestLog::Ensure();
    VGears::TexCodec codec;
    Ogre::MemoryDataStreamPtr input(new Ogre::MemoryDataStream(4));
    Ogre::Codec::CodecDataPtr extra;
    BOOST_CHECK_THROW(codec.encode(input, extra), Ogre::UnimplementedException);
    BOOST_CHECK_THROW(codec.encodeToFile(input, "out.tex", extra), Ogre::UnimplementedException);
    // There is no magic number to tell the type of the file.
    BOOST_CHECK(codec.magicNumberToFileExt("TEX", 3).empty());
}
