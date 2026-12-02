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
#include <cstring>
#include <tinyxml.h>
#include "GameFolder.h"
#include "KernelBuilder.h"
#include "LgpBuilder.h"
#include "TestLog.h"
#include "installer/extractors/MusicInstaller.h"
#include "installer/extractors/SfxDumpStructures.h"
#include "installer/extractors/SoundInstaller.h"

namespace{

    // The files of the sounds: a table with a sound of 4 bytes (the first one) and its data.
    void AddSounds(GameFolder& game){
        std::string fmt;
        FfWav_header header = {4, 0, 1, 0, 2, 3};
        ADPCMWAVEFORMAT format = {0};
        fmt.append(reinterpret_cast<const char*>(&header), sizeof header);
        fmt.append(reinterpret_cast<const char*>(&format), sizeof format);
        game.Add("data/sound/audio.fmt", fmt);
        game.Add("data/sound/audio.dat", std::string("\x10\x20\x30\x40", 4));
    }

    std::vector<TiXmlElement*> Children(TiXmlElement* parent){
        std::vector<TiXmlElement*> list;
        for (TiXmlElement* e = parent->FirstChildElement(); e != nullptr; e = e->NextSiblingElement()) list.push_back(e);
        return list;
    }

    std::string Attribute(TiXmlElement* element, const char* name){
        const std::string* value = element->Attribute(std::string(name));
        return value == nullptr ? "<none>" : *value;
    }

}

#ifndef _WIN32

BOOST_AUTO_TEST_CASE(TestSoundInstallerExtractsAndConvertsTheSounds){
    TestLog::Ensure();
    FakeTools tools;
    GameFolder game;
    AddSounds(game);
    boost::filesystem::create_directories(game.Output() / "audio" / "sounds");
    DiskImage disk = game.Disk();
    MediaConverter converter;
    SoundInstaller installer(disk, game.OutputDir(), false, converter);
    BOOST_CHECK_EQUAL(installer.InstallSoundsInit(), 750);
    BOOST_CHECK(game.Exists("audio/sounds/0.wav"));
    // The first one is converted (the fake program copies it), and the next ones have no file.
    BOOST_CHECK(!installer.InstallSounds());
    for (int i = 1; i < 749; ++ i) BOOST_REQUIRE(!installer.InstallSounds());
    BOOST_CHECK(installer.InstallSounds());
    converter.Wait();
    BOOST_CHECK(game.Exists("audio/sounds/0.ogg"));
    // The original is removed once it is converted.
    BOOST_CHECK(!game.Exists("audio/sounds/0.wav"));
    installer.WriteSoundIndex();
    TiXmlDocument xml((game.Output() / "audio" / "sounds" / "_sounds.xml").string());
    BOOST_REQUIRE(xml.LoadFile());
    const std::vector<TiXmlElement*> sounds = Children(xml.RootElement());
    BOOST_REQUIRE(!sounds.empty());
    BOOST_CHECK_EQUAL(Attribute(sounds[0], "file_name"), "audio/sounds/0.ogg");
    BOOST_CHECK_EQUAL(Attribute(sounds[0], "name"), "0");
    // The sound 0 also has its name.
    BOOST_CHECK_EQUAL(Attribute(sounds[1], "name"), "Cursor");
    // A sound with no file points to the invalid one.
    BOOST_CHECK_EQUAL(Attribute(sounds[2], "file_name"), "audio/sounds/INVALID.ogg");
}

BOOST_AUTO_TEST_CASE(TestSoundInstallerKeepsTheOriginalsIfAsked){
    FakeTools tools;
    GameFolder game;
    AddSounds(game);
    boost::filesystem::create_directories(game.Output() / "audio" / "sounds");
    DiskImage disk = game.Disk();
    MediaConverter converter;
    SoundInstaller installer(disk, game.OutputDir(), true, converter);
    installer.InstallSoundsInit();
    installer.InstallSounds();
    converter.Wait();
    BOOST_CHECK(game.Exists("audio/sounds/0.wav"));
    BOOST_CHECK(game.Exists("audio/sounds/0.ogg"));
}

BOOST_AUTO_TEST_CASE(TestSoundInstallerWithoutTheFilesOfTheSoundsDoesNotFail){
    TestLog::Ensure();
    FakeTools tools;
    GameFolder game;
    boost::filesystem::create_directories(game.Output() / "audio" / "sounds");
    DiskImage disk = game.Disk();
    MediaConverter converter;
    SoundInstaller installer(disk, game.OutputDir(), false, converter);
    BOOST_CHECK_EQUAL(installer.InstallSoundsInit(), 750);
    game.Add("data/sound/audio.fmt", "x");
    // Only the table: the data is missing.
    SoundInstaller second(disk, game.OutputDir(), false, converter);
    BOOST_CHECK_EQUAL(second.InstallSoundsInit(), 750);
    // The table is not valid.
    game.Add("data/sound/audio.dat", "x");
    SoundInstaller third(disk, game.OutputDir(), false, converter);
    BOOST_CHECK_EQUAL(third.InstallSoundsInit(), 750);
    BOOST_CHECK(!installer.InstallSounds());
}

namespace{

    // The MIDI archive and the index of the music of a game with two tracks: "opening" (the track 0) and "other".
    void AddMusic(GameFolder& game){
        const LgpBuilder::Bytes lgp = LgpBuilder::Lgp({{"opening.mid", "MThd-opening"}, {"unlisted.mid", "MThd-other"}});
        game.Add("data/midi/midi.lgp", std::string(lgp.begin(), lgp.end()));
        game.Add("data/music/music.idx", "opening\r\nsecond\nheart\nsato\n");
    }

}

BOOST_AUTO_TEST_CASE(TestMusicInstallerExtractsAndConvertsTheMidiFiles){
    TestLog::Ensure();
    FakeTools tools;
    GameFolder game;
    AddMusic(game);
    boost::filesystem::create_directories(game.Output() / "audio" / "music");
    DiskImage disk = game.Disk();
    MediaConverter converter;
    MusicInstaller installer(disk, game.OutputDir(), false, converter);
    BOOST_CHECK_EQUAL(installer.InstallMusicsInit(), 2);
    BOOST_CHECK(!installer.InstallMusics());
    BOOST_CHECK(installer.InstallMusics());
    converter.Wait();
    // The track in the index has its number, and the other one has a number from 1000.
    BOOST_CHECK(game.Exists("audio/music/0.ogg"));
    BOOST_CHECK(game.Exists("audio/music/1001.ogg"));
    BOOST_CHECK(!game.Exists("audio/music/0.mid"));
}

BOOST_AUTO_TEST_CASE(TestMusicInstallerKeepsTheMidiFilesIfAsked){
    FakeTools tools;
    GameFolder game;
    AddMusic(game);
    boost::filesystem::create_directories(game.Output() / "audio" / "music");
    DiskImage disk = game.Disk();
    MediaConverter converter;
    MusicInstaller installer(disk, game.OutputDir(), true, converter);
    installer.InstallMusicsInit();
    installer.InstallMusics();
    installer.InstallMusics();
    converter.Wait();
    BOOST_CHECK(game.Exists("audio/music/0.mid"));
    BOOST_CHECK(game.Exists("audio/music/0.ogg"));
}

BOOST_AUTO_TEST_CASE(TestMusicInstallerConvertsTheHighQualityTracksAndWritesTheIndex){
    TestLog::Ensure();
    FakeTools tools;
    GameFolder game;
    AddMusic(game);
    // Two of the four wav files exist.
    game.Add("data/music/HEART.WAV", "wav-heart");
    game.Add("data/music/SATO.WAV", "wav-sato");
    boost::filesystem::create_directories(game.Output() / "audio" / "music");
    DiskImage disk = game.Disk();
    MediaConverter converter;
    MusicInstaller installer(disk, game.OutputDir(), false, converter);
    installer.InstallMusicsInit();
    installer.InstallMusics();
    installer.InstallMusics();
    installer.InstallHQMusics();
    converter.Wait();
    // The index has "heart" as the track 2 and "sato" as the track 3.
    BOOST_CHECK(game.Exists("audio/music/2.ogg"));
    BOOST_CHECK(game.Exists("audio/music/3.ogg"));
    installer.WriteMusicsIndex();
    TiXmlDocument xml((game.Output() / "audio" / "music" / "_musics.xml").string());
    BOOST_REQUIRE(xml.LoadFile());
    std::vector<std::string> names;
    for (TiXmlElement* e : Children(xml.RootElement())) names.push_back(Attribute(e, "name"));
    BOOST_CHECK(std::find(names.begin(), names.end(), "opening") != names.end());
    BOOST_CHECK(std::find(names.begin(), names.end(), "heart") != names.end());
    BOOST_CHECK(std::find(names.begin(), names.end(), "sato") != names.end());
}

BOOST_AUTO_TEST_CASE(TestMusicInstallerMarksTheDefaultTracks){
    TestLog::Ensure();
    FakeTools tools;
    GameFolder game;
    // The tracks 1, 6, 9 and 12 have a default use; the files are the ogg ones, as if they were converted.
    std::string index;
    for (int i = 0; i < 13; ++ i) index += "track" + std::to_string(i) + "\n";
    game.Add("data/music/music.idx", index);
    const LgpBuilder::Bytes lgp = LgpBuilder::Lgp({{"track0.mid", "m"}});
    game.Add("data/midi/midi.lgp", std::string(lgp.begin(), lgp.end()));
    boost::filesystem::create_directories(game.Output() / "audio" / "music");
    DiskImage disk = game.Disk();
    MediaConverter converter;
    MusicInstaller installer(disk, game.OutputDir(), false, converter);
    installer.InstallMusicsInit();
    installer.InstallMusics();
    installer.InstallHQMusics();
    for (int i = 0; i < 13; ++ i){
        std::ofstream((game.Output() / "audio" / "music" / (std::to_string(i) + ".ogg")).string()) << "ogg";
    }
    converter.Wait();
    installer.WriteMusicsIndex();
    TiXmlDocument xml((game.Output() / "audio" / "music" / "_musics.xml").string());
    BOOST_REQUIRE(xml.LoadFile());
    std::vector<std::string> defaults;
    for (TiXmlElement* e : Children(xml.RootElement())){
        if (Attribute(e, "default") != "<none>") defaults.push_back(Attribute(e, "default"));
    }
    BOOST_CHECK((std::vector<std::string>{"initial", "battle", "boss", "world_map"} == defaults));
}

#endif
