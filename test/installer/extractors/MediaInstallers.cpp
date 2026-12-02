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
#include "EngineHost.h"
#include "GameFolder.h"
#include "ImageCodec.h"
#include "KernelBuilder.h"
#include "LgpBuilder.h"
#include "ModelBuilder.h"
#include "TestLog.h"
#include "installer/extractors/MediaDataInstaller.h"
#include "installer/extractors/MediaImageInstaller.h"
#include "installer/formats/TexFile.h"

namespace{

    typedef KernelBuilder::Bytes Bytes;

    // A 4 bpp TIM with one palette.
    Bytes Tim(const int width, const int height){
        using KernelBuilder::Put16;
        using KernelBuilder::Put32;
        Bytes data;
        Put32(data, 0x10);
        Put32(data, 0x08);
        Put32(data, 12 + 32);
        Put16(data, 0); Put16(data, 0); Put16(data, 16); Put16(data, 1);
        for (int i = 0; i < 16; ++ i) Put16(data, 0x7FFF);
        Put32(data, 12 + width * height / 2);
        Put16(data, 0); Put16(data, 0); Put16(data, width / 4); Put16(data, height);
        for (int y = 0; y < height; ++ y)
            for (int x = 0; x < width; x += 2) data.push_back(static_cast<unsigned char>(((x + y) % 16) | (((x + 1 + y) % 16) << 4)));
        return data;
    }

    void AddImages(GameFolder& game, const bool valid_fonts){
        const LgpBuilder::Bytes menu = LgpBuilder::Lgp({{"unused_texture.tex", "not used by the game"}});
        game.Add("data/menu/menu_us.lgp", std::string(menu.begin(), menu.end()));
        const Bytes window = valid_fonts ? Tim(256, 256) : Bytes{1, 2, 3};
        const Bytes kernel = KernelBuilder::Kernel({{0, window}, {1, window}});
        game.Add("data/kernel/WINDOW.BIN", std::string(kernel.begin(), kernel.end()));
    }

}

BOOST_AUTO_TEST_CASE(TestMediaImageInstallerSkipsTheTexturesThatTheMenuDoesNotUse){
    TestLog::Ensure();
    GameFolder game;
    AddImages(game, true);
    boost::filesystem::create_directories(game.Output() / "ui" / "images");
    DiskImage disk = game.Disk();
    MediaImageInstaller installer(disk, game.OutputDir(), false);
    installer.InstallSprites();
    BOOST_CHECK(boost::filesystem::is_empty(game.Output() / "ui" / "images"));
}

namespace{

    std::string AsText(const std::vector<uint8_t>& data){return std::string(data.begin(), data.end());}

    // The menu with textures that the game uses: one with a single image, one with the fonts of the numbers, one with a
    // pair of images, and one with a palette that it doesn't have.
    void AddMenuTextures(GameFolder& game){
        const LgpBuilder::Bytes menu = LgpBuilder::Lgp({
          {"barre.tex", AsText(ModelBuilder::Palettised(100, 100, 1, 16))},
          {"btl_win_b_h.tex", AsText(ModelBuilder::Palettised(256, 256, 16, 16))},
          {"btl_win_c_l.tex", AsText(ModelBuilder::Palettised(256, 256, 5, 16))},
          {"btl_win_a_h.tex", AsText(ModelBuilder::Palettised(256, 256, 1, 16))},
          {"unused_texture.tex", "not used by the game"}});
        game.Add("data/menu/menu_us.lgp", std::string(menu.begin(), menu.end()));
        const Bytes window = Tim(256, 256);
        const Bytes kernel = KernelBuilder::Kernel({{0, window}, {1, window}});
        game.Add("data/kernel/WINDOW.BIN", std::string(kernel.begin(), kernel.end()));
        for (const char* folder : {"ui/images/characters", "ui/images/icons", "ui/images/fonts", "ui/images/reels", "ui/images/window", "ui/images/other"})
            boost::filesystem::create_directories(game.Output() / folder);
    }

}

BOOST_AUTO_TEST_CASE(TestMediaImageInstallerCutsTheImagesOfTheMenuOutOfItsTextures){
    TestLog::Ensure();
    EngineHost::Get();
    if (!ImageCodec::Load()){
        BOOST_TEST_MESSAGE("The Ogre plugin Codec_STBI is not available: the images of the menu are not tested.");
        return;
    }
    GameFolder game;
    AddMenuTextures(game);
    DiskImage disk = game.Disk();
    MediaImageInstaller installer(disk, game.OutputDir(), false);
    installer.InstallSprites();
    // A single image, the images that are a pair of regions, and the fonts of the numbers with all their palettes.
    for (const char* name : {"characters/1.png", "icons/slash.png", "icons/battle_recovery.png", "icons/battle_time.png",
      "fonts/digits.png", "fonts/digits_0.png", "fonts/digits_15.png", "fonts/timer.png", "fonts/timer_15.png"})
        BOOST_CHECK_MESSAGE(game.Exists(std::string("ui/images/") + name), name);
    // The textures are deleted after they are cut, and the ones that the game doesn't use are never written.
    BOOST_CHECK(!game.Exists("ui/images/barre.tex"));
    BOOST_CHECK(!game.Exists("ui/images/unused_texture.tex"));
}

BOOST_AUTO_TEST_CASE(TestTexFileImagesWithAPaletteThatTheTextureDoesNotHaveAreTransparent){
    TestLog::Ensure();
    EngineHost::Get();
    if (!ImageCodec::Load()){
        BOOST_TEST_MESSAGE("The Ogre plugin Codec_STBI is not available: the images are not tested.");
        return;
    }
    GameFolder game;
    const std::vector<uint8_t> texture = ModelBuilder::Palettised(32, 32, 2, 16);
    game.Add("texture.tex", AsText(texture));
    TexFile tex((game.Game() / "texture.tex").string());
    BOOST_CHECK_EQUAL(tex.GetPaletteCount(), 2u);
    // The palettes 0 and 1 exist. The 9 does not: that is not an error, and neither is a part that is outside of the texture.
    BOOST_CHECK_NO_THROW(tex.SavePng(game.OutputDir() + "single.png", 0, 0, 16, 16, 1));
    BOOST_CHECK_NO_THROW(tex.SavePng(game.OutputDir() + "missing.png", 0, 0, 16, 16, 9));
    BOOST_CHECK_NO_THROW(tex.SavePng(game.OutputDir() + "outside.png", 40, 40, 16, 16, 0));
    BOOST_CHECK_NO_THROW(tex.SavePng(game.OutputDir() + "pair.png", 0, 16, 0, 16, 8, 8, 8, 9));
    for (const char* name : {"single.png", "missing.png", "outside.png", "pair.png"})
        BOOST_CHECK_MESSAGE(game.Exists(name), name);
}

BOOST_AUTO_TEST_CASE(TestMediaImageInstallerKeepsTheTexturesIfAskedTo){
    TestLog::Ensure();
    EngineHost::Get();
    if (!ImageCodec::Load()){
        BOOST_TEST_MESSAGE("The Ogre plugin Codec_STBI is not available: the images of the menu are not tested.");
        return;
    }
    GameFolder game;
    AddMenuTextures(game);
    DiskImage disk = game.Disk();
    MediaImageInstaller installer(disk, game.OutputDir(), true);
    installer.InstallSprites();
    BOOST_CHECK(game.Exists("ui/images/barre.tex"));
    BOOST_CHECK(game.Exists("ui/images/characters/1.png"));
}

BOOST_AUTO_TEST_CASE(TestMediaImageInstallerWritesTheFontsOfTheWindow){
    TestLog::Ensure();
    EngineHost::Get();
    if (!ImageCodec::Load()){
        BOOST_TEST_MESSAGE("The Ogre plugin Codec_STBI is not available: the fonts are not tested.");
        return;
    }
    GameFolder game;
    AddImages(game, true);
    boost::filesystem::create_directories(game.Output() / "ui" / "fonts");
    DiskImage disk = game.Disk();
    MediaImageInstaller installer(disk, game.OutputDir(), false);
    BOOST_CHECK(installer.InstallFonts());
    for (const char* name : {"ffvii_en.png", "ffvii_menu.png", "ffvii_digits.png", "ffvii_timer.png"})
        BOOST_CHECK_MESSAGE(game.Exists(std::string("ui/fonts/") + name), name);
}

BOOST_AUTO_TEST_CASE(TestMediaImageInstallerFontsThatAreNotTimsAreNotInstalled){
    TestLog::Ensure();
    GameFolder game;
    AddImages(game, false);
    DiskImage disk = game.Disk();
    MediaImageInstaller installer(disk, game.OutputDir(), false);
    BOOST_CHECK(!installer.InstallFonts());
}

#ifndef _WIN32
BOOST_AUTO_TEST_CASE(TestMediaDataInstallerCallsTheInstallersOfTheImagesSoundsAndMusic){
    TestLog::Ensure();
    FakeTools tools;
    GameFolder game;
    AddImages(game, false);
    game.Add("data/sound/audio.fmt", std::string());
    game.Add("data/sound/audio.dat", std::string());
    const LgpBuilder::Bytes midi = LgpBuilder::Lgp({{"opening.mid", "MThd"}});
    game.Add("data/midi/midi.lgp", std::string(midi.begin(), midi.end()));
    game.Add("data/music/music.idx", "opening\nheart\nsato\nsensui\nwind\n");
    boost::filesystem::create_directories(game.Output() / "game" / "audio" / "sounds");
    boost::filesystem::create_directories(game.Output() / "game" / "audio" / "music");
    boost::filesystem::create_directories(game.Output() / "game" / "ui" / "images");
    DiskImage disk = game.Disk();
    MediaDataInstaller installer(disk, game.OutputDir(), false);
    installer.InstallSprites();
    BOOST_CHECK(!installer.InstallFonts());
    BOOST_CHECK_EQUAL(installer.InstallSoundsInit(), 750);
    BOOST_CHECK(!installer.InstallSounds());
    installer.WriteSoundIndex();
    BOOST_CHECK_EQUAL(installer.InstallMusicsInit(), 1);
    BOOST_CHECK(installer.InstallMusics());
    installer.InstallHQMusics();
    installer.WaitForConversions();
    installer.WriteMusicsIndex();
    BOOST_CHECK(game.Exists("game/audio/sounds/_sounds.xml"));
    BOOST_CHECK(game.Exists("game/audio/music/_musics.xml"));
}
#endif
