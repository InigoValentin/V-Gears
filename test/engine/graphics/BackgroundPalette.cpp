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

#include <OgreImage.h>
#include <OgreResourceGroupManager.h>
#include <OgreRoot.h>
#include <boost/filesystem.hpp>
#include <boost/test/unit_test.hpp>
#include <fstream>
#include <memory>
#include "BinaryData.h"
#include "EngineHost.h"
#include "TestLog.h"
#include "engine/graphics/BackgroundPalette.h"

namespace{

    using BinaryData::Bytes;
    using BinaryData::Put16;

    struct TileData{
        uint16_t x, y, width, height, page;
        bool first_hidden;
        Bytes indexes;
    };

    // The file that the installer writes: VGPL, the pages with their colors, and the tiles.
    Bytes PaletteFile(const std::vector<std::vector<uint16_t>>& pages, const std::vector<TileData>& tiles){
        Bytes d;
        BinaryData::PutText(d, "VGPL", 4);
        Put16(d, static_cast<uint16_t>(pages.size()));
        Put16(d, static_cast<uint16_t>(pages.empty() ? 0 : pages[0].size()));
        for (const auto& page : pages) for (uint16_t color : page) Put16(d, color);
        BinaryData::Put32(d, static_cast<uint32_t>(tiles.size()));
        for (const TileData& t : tiles){
            Put16(d, t.x); Put16(d, t.y); Put16(d, t.width); Put16(d, t.height); Put16(d, t.page);
            d.push_back(t.first_hidden ? 1 : 0);
            d.insert(d.end(), t.indexes.begin(), t.indexes.end());
        }
        return d;
    }

    // Ogre with a folder as a place to find resources, without plugins or a render system.
    struct Resources{

        boost::filesystem::path dir = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
        int counter = 0;

        Resources(){
            // The Root of Ogre is the one of the host, which is never destroyed: one made here would be destroyed when the program
            // ends, with the resources that the tests that ran after this one put in it.
            EngineHost::Get();
            boost::filesystem::create_directories(dir);
            Ogre::ResourceGroupManager::getSingleton().addResourceLocation(dir.string(), "FileSystem");
        }

        // Writes the data as a file that can be opened by its name.
        std::string Write(const Bytes& data){
            const std::string name = "palette" + std::to_string(counter ++) + ".bin";
            std::ofstream out((dir / name).string().c_str(), std::ios::binary);
            out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
            out.close();
            Ogre::ResourceGroupManager::getSingleton().removeResourceLocation(dir.string());
            Ogre::ResourceGroupManager::getSingleton().addResourceLocation(dir.string(), "FileSystem");
            return name;
        }
    };

    Resources& Files(){
        static Resources resources;
        return resources;
    }

    // 5 bits of red, green and blue, and the top bit.
    uint16_t Color(int r, int g, int b, bool top = false){return static_cast<uint16_t>(r | (g << 5) | (b << 10) | (top ? 0x8000 : 0));}

    // The image of the tiles, painted.
    struct Painted{
        std::vector<uint8_t> pixels;
        explicit Painted(int w, int h): pixels(w * h * 4, 7){}
    };

}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteMultiplyColorKeepsTheChannelsWithMultiplier64){
    // The multiplier 64 keeps the channel, 0 takes it away, and 128 doubles it (up to the maximum).
    const uint16_t color = Color(10, 20, 30);
    BOOST_CHECK_EQUAL(BackgroundPalette::MultiplyColor(color, 64, 64, 64), color);
    BOOST_CHECK_EQUAL(BackgroundPalette::MultiplyColor(color, 0, 64, 64), Color(0, 20, 30));
    BOOST_CHECK_EQUAL(BackgroundPalette::MultiplyColor(color, 64, 0, 64), Color(10, 0, 30));
    BOOST_CHECK_EQUAL(BackgroundPalette::MultiplyColor(color, 64, 64, 0), Color(10, 20, 0));
    BOOST_CHECK_EQUAL(BackgroundPalette::MultiplyColor(color, 128, 64, 64), Color(20, 20, 30));
    BOOST_CHECK_EQUAL(BackgroundPalette::MultiplyColor(color, 255, 255, 255), Color(31, 31, 31));
}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteMultiplyColorKeepsTheTopBitAndNeverGivesEmpty){
    BOOST_CHECK_EQUAL(BackgroundPalette::MultiplyColor(Color(10, 10, 10, true), 64, 64, 64), Color(10, 10, 10, true));
    // Black stays black but not empty: 0 means no color at all.
    BOOST_CHECK_EQUAL(BackgroundPalette::MultiplyColor(Color(10, 10, 10), 0, 0, 0), 0x8000);
}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteAddToColorStopsAtTheLimits){
    BOOST_CHECK_EQUAL(BackgroundPalette::AddToColor(Color(10, 10, 10), 5, 0, -3), Color(15, 10, 7));
    BOOST_CHECK_EQUAL(BackgroundPalette::AddToColor(Color(30, 1, 10), 10, -10, 0), Color(31, 0, 10));
    BOOST_CHECK_EQUAL(BackgroundPalette::AddToColor(Color(10, 10, 10, true), 1, 1, 1), Color(11, 11, 11, true));
}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteAddToColorThatBecomesBlackIsStillACol){
    // A color that goes to zero is black, but an empty color is not made a color.
    BOOST_CHECK_EQUAL(BackgroundPalette::AddToColor(Color(1, 1, 1), -5, -5, -5), 0x8000);
    BOOST_CHECK_EQUAL(BackgroundPalette::AddToColor(0, -5, -5, -5), 0);
}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteBrightFirstColor){
    BOOST_CHECK(BackgroundPalette::IsBrightFirstColor(Color(24, 0, 0)));
    BOOST_CHECK(BackgroundPalette::IsBrightFirstColor(Color(0, 31, 0)));
    BOOST_CHECK(BackgroundPalette::IsBrightFirstColor(Color(0, 0, 24)));
    BOOST_CHECK(!BackgroundPalette::IsBrightFirstColor(Color(23, 23, 23)));
    BOOST_CHECK(!BackgroundPalette::IsBrightFirstColor(0));
}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteToRgbaScalesTheChannels){
    uint8_t rgba[4];
    BackgroundPalette::ToRgba(Color(31, 0, 15), 0, 3, false, rgba);
    BOOST_CHECK_EQUAL(rgba[0], 255);
    BOOST_CHECK_EQUAL(rgba[1], 0);
    BOOST_CHECK_EQUAL(rgba[2], 123);
    BOOST_CHECK_EQUAL(rgba[3], 255);
    // A color with the top bit is half transparent, unless it's black.
    BackgroundPalette::ToRgba(Color(5, 5, 5, true), 0, 3, false, rgba);
    BOOST_CHECK_EQUAL(rgba[3], 127);
    BackgroundPalette::ToRgba(0x8000, 0, 3, false, rgba);
    BOOST_CHECK_EQUAL(rgba[3], 255);
}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteToRgbaEmptyColorsTakeTheFirstOne){
    uint8_t rgba[4];
    const uint16_t first = Color(10, 20, 30);
    BackgroundPalette::ToRgba(0, first, 4, false, rgba);
    BOOST_CHECK_EQUAL(rgba[0], 82);
    BOOST_CHECK_EQUAL(rgba[1], 164);
    BOOST_CHECK_EQUAL(rgba[2], 246);
    BOOST_CHECK_EQUAL(rgba[3], 255);
}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteToRgbaHiddenFirstColor){
    uint8_t rgba[4];
    // The first color is hidden when the flag says so, whatever it is.
    BackgroundPalette::ToRgba(Color(5, 5, 5), Color(5, 5, 5), 0, true, rgba);
    BOOST_CHECK_EQUAL(rgba[3], 0);
    // The empty ones that took a bright first color are hidden too, but not if the first color is dark.
    BackgroundPalette::ToRgba(0, Color(28, 0, 0), 3, true, rgba);
    BOOST_CHECK_EQUAL(rgba[3], 0);
    BackgroundPalette::ToRgba(0, Color(5, 5, 5), 3, true, rgba);
    BOOST_CHECK_EQUAL(rgba[3], 255);
    BackgroundPalette::ToRgba(0, Color(28, 0, 0), 3, false, rgba);
    BOOST_CHECK_EQUAL(rgba[3], 255);
    // The scripts that animate the page can make its first color dark: what the file said decides what is hidden.
    BackgroundPalette::ToRgba(0, Color(5, 5, 5), 3, true, rgba, 1);
    BOOST_CHECK_EQUAL(rgba[3], 0);
    BackgroundPalette::ToRgba(0, Color(28, 0, 0), 3, true, rgba, 0);
    BOOST_CHECK_EQUAL(rgba[3], 255);
}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteLoadsAFile){
    BackgroundPalette palette;
    const std::string name = Files().Write(PaletteFile({{1, 2, 3}, {4, 5, 6}}, {{0, 0, 2, 1, 1, false, {1, 2}}}));
    BOOST_CHECK(palette.IsEmpty());
    BOOST_REQUIRE(palette.Load(name));
    BOOST_CHECK(!palette.IsEmpty());
    palette.Clear();
    BOOST_CHECK(palette.IsEmpty());
}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteWithoutTilesIsEmpty){
    BackgroundPalette palette;
    BOOST_REQUIRE(palette.Load(Files().Write(PaletteFile({{1, 2, 3}}, {}))));
    BOOST_CHECK(palette.IsEmpty());
}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteRejectsWhatIsNotAPaletteFile){
    EngineHost::Get();      // The palette looks for its file in the resources of Ogre.
    BackgroundPalette palette;
    BOOST_CHECK(!palette.Load("a_file_that_does_not_exist.bin"));
    Bytes wrong = PaletteFile({{1}}, {});
    wrong[0] = 'X';
    BOOST_CHECK(!palette.Load(Files().Write(wrong)));
    BOOST_CHECK(!palette.Load(Files().Write(Bytes())));
    BOOST_CHECK(!palette.Load(Files().Write(Bytes{'V', 'G'})));
}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteTruncatedFilesAreRejected){
    const Bytes full = PaletteFile({{1, 2, 3}, {4, 5, 6}}, {{0, 0, 2, 2, 1, true, {1, 2, 3, 4}}});
    for (size_t length = 0; length < full.size(); length += 3){
        BackgroundPalette palette;
        BOOST_CHECK_MESSAGE(
          !palette.Load(Files().Write(Bytes(full.begin(), full.begin() + length))), "length " << length
        );
    }
}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteCountsBiggerThanTheDataAreRejected){
    // Pages and colors of 65535 each, and a tile of 65535 x 65535: the data doesn't have them. It must not try to
    // reserve gigabytes.
    Bytes pages;
    BinaryData::PutText(pages, "VGPL", 4);
    Put16(pages, 65535); Put16(pages, 65535);
    BackgroundPalette palette;
    BOOST_CHECK(!palette.Load(Files().Write(pages)));
    Bytes tile = PaletteFile({{1}}, {{0, 0, 65535, 65535, 0, false, {}}});
    BOOST_CHECK(!palette.Load(Files().Write(tile)));
}

namespace{

    // Paints a tile of 2 x 1 of the page 1 and gives its pixels.
    std::vector<uint8_t> PaintPageOne(BackgroundPalette& palette, bool& painted){
        std::vector<uint8_t> pixels(2 * 1 * 4, 9);
        Ogre::Image image;
        image.loadDynamicImage(pixels.data(), 2, 1, 1, Ogre::PF_BYTE_RGBA, false);
        painted = palette.Paint(image);
        return pixels;
    }

    BackgroundPalette Loaded(){
        BackgroundPalette palette;
        // Page 0 has the colors that will be copied into page 1, that is the one that the tile uses.
        const std::string name = Files().Write(PaletteFile(
          {{Color(31, 0, 0), Color(0, 31, 0), Color(0, 0, 31)}, {Color(1, 1, 1), Color(2, 2, 2), Color(3, 3, 3)}},
          {{0, 0, 2, 1, 1, false, {1, 2}}}
        ));
        BOOST_REQUIRE(palette.Load(name));
        return palette;
    }

}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteNothingIsPaintedUntilAPaletteChanges){
    BackgroundPalette palette = Loaded();
    bool painted = true;
    const std::vector<uint8_t> pixels = PaintPageOne(palette, painted);
    BOOST_CHECK(!painted);
    BOOST_CHECK_EQUAL(pixels[0], 9);
}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteStoreAndLoadMoveColorsBetweenPages){
    BackgroundPalette palette = Loaded();
    // The colors of the page 0 to the slot 2, and from the slot 2 to the page 1.
    palette.Store(0, 2, 3);
    palette.Load(2, 1, 3);
    bool painted = false;
    const std::vector<uint8_t> pixels = PaintPageOne(palette, painted);
    BOOST_CHECK(painted);
    // The tile has the indexes 1 and 2: green and blue now.
    BOOST_CHECK_EQUAL(pixels[0], 0);
    BOOST_CHECK_EQUAL(pixels[1], 255);
    BOOST_CHECK_EQUAL(pixels[2], 0);
    BOOST_CHECK_EQUAL(pixels[4], 0);
    BOOST_CHECK_EQUAL(pixels[5], 0);
    BOOST_CHECK_EQUAL(pixels[6], 255);
    // Painting cleans the page: the next time there is nothing to paint.
    bool again = true;
    PaintPageOne(palette, again);
    BOOST_CHECK(!again);
}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteCopyMultiplyAndAddWorkOnTheSlots){
    BackgroundPalette palette = Loaded();
    palette.Store(0, 0, 3);
    palette.Copy(0, 1, 3);
    // Multiply the colors of the slot 1 by 0: they lose the channels (black is kept as a color), except the empty ones.
    palette.Multiply(1, 3, 0, 3, 0, 0, 0);
    palette.Add(3, 4, 5, 5, 5, 3);
    palette.Load(4, 1, 3);
    bool painted = false;
    const std::vector<uint8_t> pixels = PaintPageOne(palette, painted);
    BOOST_CHECK(painted);
    // Black plus 5 in every channel: 5 / 31 of 255.
    BOOST_CHECK_EQUAL(pixels[0], 41);
    BOOST_CHECK_EQUAL(pixels[1], 41);
    BOOST_CHECK_EQUAL(pixels[2], 41);
}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteRotateAndCopyColors){
    BackgroundPalette palette = Loaded();
    palette.Store(0, 0, 3);
    // Copy the color 0 of the slot 0 to the color 1 of the slot 5 and the color 2 to the color 0, then load.
    palette.CopyColors(0, 0, 5, 1, 1);
    palette.CopyColors(0, 2, 5, 0, 1);
    palette.Load(5, 1, 3);
    bool painted = false;
    const std::vector<uint8_t> pixels = PaintPageOne(palette, painted);
    BOOST_CHECK(painted);
    // The indexes 1 and 2 are now red (from the color 0) and the color 2 of the slot 5 that was never set (empty: the
    // first color, that is blue now).
    BOOST_CHECK_EQUAL(pixels[0], 255);
    BOOST_CHECK_EQUAL(pixels[1], 0);
}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteInvalidPagesAndSlotsAreIgnored){
    BackgroundPalette palette = Loaded();
    // None of these must crash or change anything.
    palette.Store(-1, 0, 3);
    palette.Store(99, 0, 3);
    palette.Load(0, 99, 3);
    palette.Load(0, -1, 3);
    palette.Copy(-5, 1000000, 100);
    palette.Multiply(1000000, 0, 0, 100, 1, 1, 1);
    palette.Add(0, 1000000, 1, 1, 1, 100);
    palette.AddColors(0, 0, 0, 100000, 1, 1, 1);
    palette.CopyColors(0, 0, 100000, 0, 5);
    palette.Rotate(1000000, 0, 3, 4);
    bool painted = true;
    PaintPageOne(palette, painted);
    BOOST_CHECK(!painted);
}

BOOST_AUTO_TEST_CASE(TestBackgroundPaletteDoesNotPaintAnImageThatIsTooSmallOrNotRgba){
    BackgroundPalette palette = Loaded();
    palette.Load(0, 1, 3);
    std::vector<uint8_t> small(4, 9);
    Ogre::Image one_pixel;
    one_pixel.loadDynamicImage(small.data(), 1, 1, 1, Ogre::PF_BYTE_RGBA, false);
    // The tile is 2 wide: it doesn't fit and is skipped.
    palette.Paint(one_pixel);
    BOOST_CHECK_EQUAL(small[0], 9);
    std::vector<uint8_t> rgb(2 * 3, 9);
    Ogre::Image wrong_format;
    wrong_format.loadDynamicImage(rgb.data(), 2, 1, 1, Ogre::PF_BYTE_RGB, false);
    BOOST_CHECK(!palette.Paint(wrong_format));
}
