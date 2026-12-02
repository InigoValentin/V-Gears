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

#include <boost/filesystem.hpp>
#include <boost/test/unit_test.hpp>
#include <cstring>
#include <fstream>
#include <stdlib.h>
#include <OgreCodec.h>
#include <OgreImage.h>
#include "EngineHost.h"
#include "engine/audio/AudioManager.h"
#include "engine/entity/EntityManager.h"
#include "engine/graphics/MovieCameraFrame.h"
#include "engine/graphics/MoviePlayer.h"

namespace{

    // A folder with the movie "mv" in ./game/video, as the installer leaves it, as the current folder. The movie has a few
    // frames, a camera for each one and no sound.
    struct Fixture{

        Fixture(bool with_camera = true, bool with_frames = true):
          previous(boost::filesystem::current_path()),
          folder(boost::filesystem::temp_directory_path() / boost::filesystem::unique_path()),
          host(EngineHost::Get()), player(*host.entities->GetMoviePlayer()){
            setenv("ALSOFT_DRIVERS", "null", 1);
            audio.reset(new AudioManager());
            const boost::filesystem::path movie = folder / "game" / "video" / "mv";
            boost::filesystem::create_directories(movie);
            std::ofstream(( movie / "movie.xml").string()) << "<movie frames=\"10\" fps=\"10\" release_frame=\"4\" camera_frame=\"0\"/>";
            if (with_camera){
                std::vector<uint8_t> data(10 * MovieCameraFrame::SIZE, 0);
                const int16_t one = 4096;
                const uint16_t focal = 386;
                // The camera of the frames from the 2nd one, so that the first one has none.
                for (int frame = 1; frame < 10; ++ frame){
                    uint8_t* bytes = data.data() + frame * MovieCameraFrame::SIZE;
                    for (int i = 0; i < 3; ++ i) std::memcpy(bytes + (i * 3 + i) * 2, &one, 2);
                    std::memcpy(bytes + 36, &focal, 2);
                }
                std::ofstream((movie / "camera.cam").string(), std::ios::binary).write(reinterpret_cast<char*>(data.data()), data.size());
            }
            if (with_frames){
                // The first frame is an image, and the others are not (they are only text).
                Ogre::Image image;
                image.loadDynamicImage(pixels, 8, 8, 1, Ogre::PF_BYTE_RGB, false);
                try{
                    Ogre::DataStreamPtr jpeg = image.encode("jpg");
                    std::ofstream out((movie / "00000.jpg").string(), std::ios::binary);
                    std::vector<char> buffer(jpeg->size());
                    jpeg->read(buffer.data(), buffer.size());
                    out.write(buffer.data(), buffer.size());
                }
                catch (const Ogre::Exception&){}
                std::ofstream((movie / "00001.jpg").string()) << "not an image";
            }
            boost::filesystem::current_path(folder);
        }

        ~Fixture(){
            player.ScriptStop();
            player.ScriptUseMovieCamera(false);
            player.ScriptSetLock(false);
            host.entities->SetFieldModule();
            audio.reset();
            boost::filesystem::current_path(previous);
            boost::filesystem::remove_all(folder);
        }

        void Draw(const Ogre::uint8 queue){
            bool skip = false;
            player.renderQueueStarted(queue, "", skip);
        }

        boost::filesystem::path previous;
        boost::filesystem::path folder;
        EngineHost::Host& host;
        MoviePlayer& player;
        std::unique_ptr<AudioManager> audio;
        unsigned char pixels[8 * 8 * 3] = {};
    };

}

BOOST_FIXTURE_TEST_SUITE(TestMoviePlayer, Fixture)

BOOST_AUTO_TEST_CASE(ANotInstalledMovieEndsAtOnce){
    player.ScriptSet("missing", 1.0f);
    BOOST_CHECK_EQUAL(player.ScriptPlay(), 1);
    BOOST_CHECK(!player.ScriptIsPlaying());
    BOOST_CHECK(!player.IsDrawnBehind());
    BOOST_CHECK(!player.IsDrawnOver());
}

BOOST_AUTO_TEST_CASE(ALockedPlayerDoesNotPlay){
    player.ScriptSetLock(true);
    player.ScriptSet("mv", 1.0f);
    BOOST_CHECK_EQUAL(player.ScriptPlay(), 1);
    BOOST_CHECK(!player.ScriptIsPlaying());
}

BOOST_AUTO_TEST_CASE(TheMoviePlaysWithItsCameraAndWakesTheScriptAtTheReleaseFrame){
    player.ScriptSet("mv", 2.0f);
    BOOST_CHECK_EQUAL(player.ScriptPlay(), -1);
    BOOST_CHECK(player.ScriptIsPlaying());
    BOOST_CHECK_EQUAL(player.ScriptGetFrame(), 0);
    // It has a camera, so it is drawn behind the models, in the main queue.
    BOOST_CHECK(player.IsDrawnBehind());
    BOOST_CHECK(!player.IsDrawnOver());
    Draw(Ogre::RENDER_QUEUE_MAIN);
    Draw(Ogre::RENDER_QUEUE_OVERLAY);
    // The frame 0 has no camera and the next ones have: the camera of the movie is used.
    player.Update(0.15f);
    BOOST_CHECK_EQUAL(player.ScriptGetFrame(), 1);
    BOOST_CHECK(host.camera->GetCurrentCamera()->getFOVy().valueDegrees() > 30.0f);
    Draw(Ogre::RENDER_QUEUE_MAIN);
    for (int i = 0; i < 12; ++ i){
        player.Update(0.1f);
        Draw(Ogre::RENDER_QUEUE_MAIN);
    }
    BOOST_CHECK(!player.ScriptIsPlaying());
    BOOST_CHECK(!player.IsDrawnBehind());
}

BOOST_AUTO_TEST_CASE(ItStopsWhenAScriptSaysSo){
    player.ScriptSet("mv", 1.0f);
    player.ScriptPlay();
    player.Update(0.3f);
    player.ScriptStop();
    BOOST_CHECK(!player.ScriptIsPlaying());
    // Stopping again, or when nothing plays, does nothing.
    player.ScriptStop();
}

BOOST_AUTO_TEST_CASE(AMovieThatIsPlayingIsNotInterruptedByChoosingAnother){
    player.ScriptSet("mv", 1.0f);
    player.ScriptPlay();
    player.ScriptSet("other", 1.0f);
    BOOST_CHECK(player.ScriptIsPlaying());
}

BOOST_AUTO_TEST_CASE(AMovieCameraCanBeAskedForByTheScripts){
    player.ScriptSet("mv", 1.0f);
    player.ScriptUseMovieCamera(true);
    player.ScriptPlay();
    BOOST_CHECK(player.IsDrawnBehind());
    Draw(Ogre::RENDER_QUEUE_MAIN);
    player.ScriptUseMovieCamera(false);
}

BOOST_AUTO_TEST_CASE(NothingIsDrawnOutsideTheFieldOrWithoutAMovie){
    Draw(Ogre::RENDER_QUEUE_MAIN);
    player.ScriptSet("mv", 1.0f);
    player.ScriptPlay();
    host.entities->SetBattleModule();
    Draw(Ogre::RENDER_QUEUE_MAIN);
    Draw(Ogre::RENDER_QUEUE_OVERLAY);
    host.entities->SetFieldModule();
}

BOOST_AUTO_TEST_SUITE_END()

namespace{

    struct NoCameraFixture : Fixture{NoCameraFixture(): Fixture(false, true){}};

}

BOOST_FIXTURE_TEST_SUITE(TestMoviePlayerWithoutCamera, NoCameraFixture)

BOOST_AUTO_TEST_CASE(AMovieWithoutCameraIsDrawnOverTheField){
    player.ScriptSet("mv", 1.0f);
    BOOST_CHECK_EQUAL(player.ScriptPlay(), -1);
    BOOST_CHECK(player.IsDrawnOver());
    BOOST_CHECK(!player.IsDrawnBehind());
    // It is drawn in the overlay: the first frame is an image and the second one is not.
    Draw(Ogre::RENDER_QUEUE_MAIN);
    Draw(Ogre::RENDER_QUEUE_OVERLAY);
    player.Update(0.15f);
    Draw(Ogre::RENDER_QUEUE_OVERLAY);
    for (int i = 0; i < 15; ++ i) player.Update(0.1f);
    BOOST_CHECK(!player.ScriptIsPlaying());
}

BOOST_AUTO_TEST_SUITE_END()
