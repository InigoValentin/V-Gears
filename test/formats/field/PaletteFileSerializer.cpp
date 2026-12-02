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
#include "formats/field/PaletteFile.h"
#include "formats/field/PaletteFileSerializer.h"

namespace{

    using BinaryData::Bytes;

    // A palette file: the size of the file, the position of the palette, colors per page and number of pages, then
    // the colors of each page.
    Bytes Palette(uint16_t colors_per_page, uint16_t page_count, const std::vector<uint16_t>& colors){
        Bytes data;
        BinaryData::Put32(data, static_cast<uint32_t>(10 + colors.size() * 2));
        BinaryData::Put16(data, 0);
        BinaryData::Put16(data, 0);
        BinaryData::Put16(data, colors_per_page);
        BinaryData::Put16(data, page_count);
        for (uint16_t color : colors) BinaryData::Put16(data, color);
        return data;
    }

    VGears::PaletteFile::PageList Import(const Bytes& data){
        VGears::PaletteFile file(nullptr, "palette", 0, "test", true);
        VGears::PaletteFileSerializer serializer;
        Ogre::DataStreamPtr stream = BinaryData::Stream(data);
        serializer.ImportPaletteFile(stream, &file);
        return file.GetPages();
    }

}

BOOST_AUTO_TEST_CASE(TestPaletteReadsPagesOfColors){
    const VGears::PaletteFile::PageList pages = Import(Palette(2, 3, {1, 2, 3, 4, 5, 6}));
    BOOST_REQUIRE_EQUAL(pages.size(), 3u);
    for (const auto& page : pages) BOOST_CHECK_EQUAL(page.size(), 2u);
}

BOOST_AUTO_TEST_CASE(TestPaletteColorComponents){
    // 5 bits for each of red (low), green and blue (high), and the top bit is the alpha.
    const VGears::PaletteFile::PageList pages = Import(Palette(6, 1, {0x0000, 0x001F, 0x03E0, 0x7C00, 0x7FFF, 0xFFFF}));
    BOOST_REQUIRE_EQUAL(pages.size(), 1u);
    const auto& page = pages[0];
    BOOST_CHECK(page[0] == Ogre::ColourValue(0, 0, 0, 0));
    BOOST_CHECK(page[1] == Ogre::ColourValue(1, 0, 0, 0));
    BOOST_CHECK(page[2] == Ogre::ColourValue(0, 1, 0, 0));
    BOOST_CHECK(page[3] == Ogre::ColourValue(0, 0, 1, 0));
    BOOST_CHECK(page[4] == Ogre::ColourValue(1, 1, 1, 0));
    BOOST_CHECK(page[5] == Ogre::ColourValue(1, 1, 1, 1));
}

BOOST_AUTO_TEST_CASE(TestPaletteIntermediateColors){
    // 16 of 31 is a bit over a half.
    const VGears::PaletteFile::PageList pages = Import(Palette(1, 1, {0x0010}));
    BOOST_CHECK_CLOSE(pages[0][0].r, 16.0f / 31.0f, 0.001);
}

BOOST_AUTO_TEST_CASE(TestPaletteWithoutPages){
    BOOST_CHECK(Import(Palette(16, 0, {})).empty());
}

BOOST_AUTO_TEST_CASE(TestPaletteWithoutColorsInThePages){
    const VGears::PaletteFile::PageList pages = Import(Palette(0, 4, {}));
    BOOST_CHECK_EQUAL(pages.size(), 4u);
    BOOST_CHECK(pages[0].empty());
}

BOOST_AUTO_TEST_CASE(TestPaletteCountsBiggerThanTheDataAreLimited){
    // 65535 pages of 65535 colors would be gigabytes: only the pages that fit in the data are read.
    BOOST_CHECK_EQUAL(Import(Palette(65535, 65535, {1, 2, 3})).size(), 0u);
    BOOST_CHECK_EQUAL(Import(Palette(2, 65535, {1, 2, 3, 4, 5, 6})).size(), 3u);
}

BOOST_AUTO_TEST_CASE(TestPaletteTruncatedDataDoesNotCrash){
    const Bytes full = Palette(4, 2, {1, 2, 3, 4, 5, 6, 7, 8});
    for (size_t length = 0; length <= full.size(); ++ length){
        const VGears::PaletteFile::PageList pages = Import(Bytes(full.begin(), full.begin() + length));
        BOOST_CHECK(pages.size() <= 2u);
    }
}
