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
#include <stdlib.h>
#include "EngineHost.h"
#include "OggBuilder.h"
#include "TempFile.h"
#include "engine/audio/AudioManager.h"

namespace{

    // The audio manager of the tests plays in a device that has no sound (the "null" driver of OpenAL Soft), so it can run
    // in a machine without a sound card. It is built and destroyed by each test, as it has a thread of its own.
    struct Fixture{

        Fixture(): ogg(BuildOgg(), ".ogg"){
            EngineHost::Get();
            setenv("ALSOFT_DRIVERS", "null", 1);
            audio.reset(new AudioManager());
            AudioManager::Music music;
            music.name = "theme";
            music.file = ogg.Path();
            music.loop = 0;
            audio->AddMusic(music);
            AudioManager::Sound sound;
            sound.name = "Bang|Boom";
            sound.file = ogg.Path();
            audio->AddSound(sound);
        }

        void Frame(){
            EngineHost::Get().timer->AddTime(0.1f);
            audio->Update();
        }

        TempFile ogg;
        std::unique_ptr<AudioManager> audio;
    };

}

BOOST_FIXTURE_TEST_SUITE(TestAudioManager, Fixture)

BOOST_AUTO_TEST_CASE(MusicsAndSoundsAreFoundByName){
    BOOST_CHECK(audio->GetMusic("theme") != nullptr);
    BOOST_CHECK(audio->GetMusic("other") == nullptr);
    BOOST_CHECK_EQUAL(audio->GetMusic("theme")->file, ogg.Path());
    // A name twice is refused.
    AudioManager::Music duplicate;
    duplicate.name = "theme";
    duplicate.file = "other.ogg";
    duplicate.loop = 5;
    audio->AddMusic(duplicate);
    BOOST_CHECK_EQUAL(audio->GetMusic("theme")->file, ogg.Path());
    // The sounds ignore the case and can have several names.
    BOOST_CHECK(audio->GetSound("bang") != nullptr);
    BOOST_CHECK(audio->GetSound("BOOM") == audio->GetSound("Bang"));
    BOOST_CHECK(audio->GetSound("crash") == nullptr);
    AudioManager::Sound sound;
    sound.name = "bang";
    sound.file = "other.ogg";
    audio->AddSound(sound);
    BOOST_CHECK_EQUAL(audio->GetSound("bang")->file, ogg.Path());
}

BOOST_AUTO_TEST_CASE(TracksAndBattleTrack){
    BOOST_CHECK_EQUAL(audio->ScriptGetTrack(3), -1);
    audio->AddTrack(3, 42);
    audio->AddTrack(-1, 1);
    audio->AddTrack(255, 1);
    BOOST_CHECK_EQUAL(audio->ScriptGetTrack(3), 42);
    BOOST_CHECK_EQUAL(audio->ScriptGetTrack(255), -1);
    audio->ScriptSetBattleTrack(7);
    BOOST_CHECK_EQUAL(audio->ScriptGetBattleTrack(), 7);
    audio->ClearField();
    BOOST_CHECK_EQUAL(audio->ScriptGetTrack(3), -1);
    BOOST_CHECK_EQUAL(audio->ScriptGetBattleTrack(), -1);
    audio->ScriptSetBattleTrack(7);
    audio->ClearBattle();
    BOOST_CHECK_EQUAL(audio->ScriptGetBattleTrack(), -1);
    audio->AddTrack(4, 1);
    audio->ClearWorld();
    BOOST_CHECK_EQUAL(audio->ScriptGetTrack(4), -1);
}

BOOST_AUTO_TEST_CASE(MusicPlaysUntilItIsStopped){
    BOOST_CHECK(!audio->ScriptIsMusicPlaying());
    audio->ScriptPlayMusic("theme");
    BOOST_CHECK(audio->ScriptIsMusicPlaying());
    Frame();
    BOOST_CHECK(audio->ScriptIsMusicPlaying());
    audio->MusicStop();
    BOOST_CHECK(!audio->ScriptIsMusicPlaying());
}

BOOST_AUTO_TEST_CASE(UnknownMusicAndSoundAreLogged){
    audio->ScriptPlayMusic("nothing");
    audio->ScriptPlayMusicOnce("nothing");
    audio->ScriptPlaySound("nothing");
    audio->ScriptPlayLoopSound("nothing");
    audio->ScriptPlayChannelSound("nothing", 1, 0);
    BOOST_CHECK(!audio->ScriptIsMusicPlaying());
}

BOOST_AUTO_TEST_CASE(MusicOnceAndTheMusicOfTheBattle){
    audio->ScriptPlayMusicOnce("theme");
    BOOST_CHECK(audio->ScriptIsMusicPlaying());
    audio->MusicStop();
    // In battle the music is another player, and the one of the field is paused.
    audio->ScriptPlayMusic("theme");
    audio->SetBattleModule();
    BOOST_CHECK(!audio->ScriptIsMusicPlaying());
    audio->ScriptPlayMusic("theme");
    BOOST_CHECK(audio->ScriptIsMusicPlaying());
    Frame();
    audio->ScriptPlayMusicOnce("theme");
    audio->EndBattleMusic();
    BOOST_CHECK(!audio->ScriptIsMusicPlaying());
    audio->SetFieldModule();
    BOOST_CHECK(audio->ScriptIsMusicPlaying());
    // With a music to resume, it starts again instead of continuing.
    audio->SetBattleModule();
    audio->ScriptSetResumeMusic("theme");
    audio->ScriptPlayMusic("theme");
    audio->EndBattleMusic();
    audio->SetFieldModule();
    audio->MusicStop();
}

BOOST_AUTO_TEST_CASE(MusicChangesWithAFade){
    TempFile other_ogg(BuildOgg(), ".ogg");
    AudioManager::Music other;
    other.name = "other";
    other.file = other_ogg.Path();
    other.loop = 0;
    audio->AddMusic(other);
    audio->ScriptChangeMusic("nothing", 1.0f);
    BOOST_CHECK(!audio->ScriptIsMusicPlaying());
    // With no music, the new one starts at once and fades in.
    audio->ScriptChangeMusic("theme", 0.5f);
    BOOST_CHECK(audio->ScriptIsMusicPlaying());
    // The same music only goes back to full volume.
    audio->ScriptChangeMusic("theme", 0.5f);
    BOOST_CHECK(audio->ScriptIsMusicPlaying());
    // Another one waits for the first to fade out, and there is music all the time.
    audio->ScriptChangeMusic("other", 0.4f);
    for (int frame = 0; frame < 6; ++ frame){
        Frame();
        BOOST_CHECK(audio->ScriptIsMusicPlaying());
    }
    // Stopping the music cancels a change that is waiting.
    audio->ScriptChangeMusic("theme", 2.0f);
    audio->MusicStop();
    for (int frame = 0; frame < 12; ++ frame) Frame();
    BOOST_CHECK(!audio->ScriptIsMusicPlaying());
}

BOOST_AUTO_TEST_CASE(SoundsPlayInTheirChannelsAndStop){
    audio->ScriptPlaySound("bang");
    audio->ScriptPlaySound("boom", 2);
    audio->ScriptPlaySounds("bang", "boom", "bang", "boom");
    audio->ScriptPlayLoopSound("bang");
    audio->ScriptPlayChannelSound("bang", 1, -50);
    audio->ScriptPlayChannelSound("bang", 1, 50);
    audio->ScriptPlayChannelSound("bang", 0, 0);
    audio->ScriptPlayChannelSound("bang", 100, 0);
    audio->ScriptSetChannelVolume(1, 100, 0.2f);
    audio->ScriptSetChannelVolume(0, 200, 0);
    audio->ScriptSetChannelPan(1, 20, 0.1f);
    audio->ScriptSetChannelPitch(0, 10, 0.1f);
    audio->ScriptSetTrackVolume(64, 0.1f);
    Frame();
    Frame();
    Frame();
    audio->ScriptStopChannel(1);
    audio->ScriptStopChannel(0);
    audio->ScriptStopLoopSound();
    audio->ScriptStopSounds();
}

BOOST_AUTO_TEST_CASE(VolumesAndScaleAreAccepted){
    audio->ScriptPlayMusic("theme");
    audio->ScriptSetMusicVolume(0.5f);
    audio->ScriptSetSoundVolume(0.25f);
    audio->ScriptSetMusicScale(2.0f);
    audio->ScriptSetMusicScale(-1.0f);
    Frame();
    audio->SetBattleModule();
    Frame();
    audio->SetWorldModule();
    Frame();
    audio->SetFieldModule();
    audio->MusicStop();
}

BOOST_AUTO_TEST_CASE(MoviesWithoutSoundAreNotAnError){
    audio->MoviePlay("/nonexistent/movie.ogg");
    audio->MoviePlay(ogg.Path());
    audio->MovieStop();
    audio->Input(VGears::Event());
    audio->UpdateDebug();
    audio->OnResize();
}

BOOST_AUTO_TEST_SUITE_END()
