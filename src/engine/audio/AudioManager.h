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

#pragma once

#include <memory>
#include <vector>
#include <OgreSingleton.h>
#include <boost/thread.hpp>
#include <vorbis/vorbisfile.h>
#include "engine/Manager.h"
#include "engine/audio/AudioMix.h"

// Include OpenAL
#if (defined(__WIN32__) || defined(_WIN32)) && !(defined(__has_include) && __has_include(<AL/al.h>))
    #include <al.h>
    #include <alc.h>
#else
    #include <AL/al.h>
    #include <AL/alc.h>
#endif

/**
 * The audio manager.
 *
 * It handles all music and sounds in the application. The manager has three players: one for
 * battle music, another for music shared between fields and the world map, and a third one for
 * sounds, that can be used anytime.
 */
class AudioManager : public Manager, public Ogre::Singleton<AudioManager>{

    public:

        /**
         * Music structure.
         *
         * Defines a music entry in musics.xml.
         */
        struct Music{

            /**
             * The name of the track.
             */
            Ogre::String name;

            /**
             * Track filename
             */
            Ogre::String file;

            /**
             * Music loop location for continuous playback.
             */
            float loop;
        };

        /**
         * Music structure.
         *
         * Defines a sound entry in sound.xml.
         */
        struct Sound{

            /**
             * The name of the sound.
             */
            Ogre::String name;

            /**
             * Sound filename
             */
            Ogre::String file;

            /**
             * Time, in seconds, the sound loops from when it is played in a channel of the fields
             * and ends, or a negative number if it doesn't loop.
             */
            float loop = -1.0f;
        };

        /**
         * Constructor.
         */
        AudioManager();

        /**
         * Destructor
         */
        virtual ~AudioManager();

        /**
         * Used by boost libraries.
         */
        void operator()();

        /**
         * Handles an input event.
         *
         * @param[in] event Event to handle.
         */
        void Input(const VGears::Event& event) override;

        /**
         * Updates the audio manager with debug information.
         */
        void UpdateDebug() override;

        /**
         * Handles resizing events
         */
        void OnResize() override;

        /**
         * Clears all field information in the audio manager.
         *
         * It clears the music tracks assigned for the fields.
         */
        void ClearField() override;

        /**
         * Clears all battle information in the audio manager.
         *
         * It clears the music track assigned for the battle.
         */
        void ClearBattle() override;

        /**
         * Clears all world map information in the audio manager.
         *
         * It clears the tracks assigned for the world map.
         */
        void ClearWorld() override;

        /**
         * Plays a music track.
         *
         * To be called from Lua scripts
         *
         * @param[in] name Name of the track to play.
         */
        void ScriptPlayMusic(const char* name);

        /**
         * Plays a music track.
         *
         * If the manager is in battle mode, the field or world map player will be paused, and the
         * battle player will play. If not, the battle music player will stop and the field or
         * world map will start playing. If there is no music by the specified name, an error will
         * be printed and nothing will be done.
         *
         * @param[in] name Name of the track to play.
         */
        void MusicPlay(const Ogre::String& name);

        /**
         * Plays a sound.
         *
         * To be called from Lua scripts
         *
         * @param[in] name Name of the sound to play.
         */
        void ScriptPlaySound(const char* name);

        /**
         * Plays a sound in a channel.
         *
         * To be called from Lua scripts
         *
         * @param[in] name Name of the sound to play.
         * @param[in] channel Channel to play the sound in (1-5).
         */
        void ScriptPlaySound(const char* name, const int channel);

        /**
         * Plays up to 4 sounds, in 4 different channels.
         *
         * To be called from Lua scripts.
         *
         * @param[in] name1 Name of the first sound to play.
         * @param[in] name2 Name of the second sound to play.
         * @param[in] name3 Name of the third sound to play.
         * @param[in] name4 Name of the fourth sound to play.
         */
        void ScriptPlaySounds(
          const char* name1, const char* name2, const char* name3, const char* name4
        );

        /**
         * Plays a sound.
         *
         * @param[in] name Name of the sound to play.
         */
        void SoundPlay(const Ogre::String& name);

        /**
         * Plays the sound of a movie, in its own channel.
         *
         * @param[in] file Path to the ogg file.
         */
        void MoviePlay(const Ogre::String& file);

        /**
         * Stops the sound of the movie.
         */
        void MovieStop();

        /**
         * Stops the currently playing music.
         *
         * Playback can't be resumed. If the battle mode is active, the battle music player will be
         * the one stoped. If not, the field/world map player will be the one stopping.
         */
        void MusicStop();

        /**
         * Stops all the sound output, or starts it again where it was (the music and the effects don't advance). For
         * when the app goes to the background.
         *
         * Does nothing if the sound library can't pause the device (it needs the extension ALC_SOFT_pause_device).
         *
         * @param paused True to stop the output, false to continue.
         */
        void SetOutputPaused(bool paused);

        /**
         * Adds a music track to the audio manager.
         *
         * @param[in] music The track to add.
         */
        void AddMusic(const AudioManager::Music& music);

        /**
         * Retrieves a music track by name.
         *
         * @param[in] name The track name.
         * @return The music track, or nullptr if there is no track by that name.
         */
        AudioManager::Music* GetMusic(const Ogre::String& name);

        /**
         * Adds a sound to the audio manager.
         *
         * @param[in] sound The sound to add.
         */
        void AddSound(const AudioManager::Sound& sound);

        /**
         * Retrieves a sound by name.
         *
         * @param[in] name The sound name.
         * @return The sound track, or nullptr if there is no sound by that name.
         */
        AudioManager::Sound* GetSound(const Ogre::String& name);

        /**
         * Adds a music track ID to the list of music tracks of the field.
         *
         * @param[in] id ID of the track in the map.
         * @param[in] track_id Music track ID.
         */
        void AddTrack(const int id, const int track_id);

        /**
         * Retrieves the music ID for the specified track for a field or world map.
         *
         * @param[in] id ID of the track in the field or world map.
         * @return The music track ID, or -1 if it doesn't exist.
         */
        int ScriptGetTrack(int id);

        /**
         * Retrieves the music ID for the current or next battle.
         *
         * @return The music track ID for the current or upcoming battles.
         */
        int ScriptGetBattleTrack();

        /**
         * Sets the music track for upcoming battles.
         *
         * Must be called before entering the battle mode.
         *
         * @param[in] id ID of the track for the upcoming battles.
         */
        void ScriptSetBattleTrack(int id);

        /**
         * Plays a music track once, without looping.
         *
         * To be called from Lua scripts. Used for short tracks like the victory fanfare. In battle
         * it plays in the battle music player, replacing the battle music.
         *
         * @param[in] name Name of the track, as in the music index.
         */
        void ScriptPlayMusicOnce(const char* name);

        /**
         * Changes the music with a fade, as the AKAO operations 0x18 and 0x19 do in ff7.exe
         * (0x738dae).
         *
         * The music that plays fades out to a volume of 15 in half the time, and then the new one
         * starts at that volume and fades in to full in the other half (0x738b20). With no music,
         * the new one fades in from 15 in the whole time, and if it is the one that plays, it only
         * goes back to full volume. Other music played or stopped before the fade out ends cancels
         * the change. The scripts go on while it happens.
         *
         * @param[in] name Name of the track, as in the music index.
         * @param[in] seconds Duration of the whole change.
         */
        void ScriptChangeMusic(const char* name, const float seconds);

        /**
         * Sets the music the field goes on with after the next battle, instead of the one it was
         * playing (FMUSC). Playing music in the field forgets it.
         *
         * @param[in] name Music name.
         */
        void ScriptSetResumeMusic(const char* name);

        /**
         * Plays a sound in one of the channels of the sounds of the fields, replacing the one
         * that it was playing.
         * 
         * @param[in] name Sound name.
         * @param[in] channel Channel, from 1 to 5.
         * @param[in] pan Side, from 0 (left) to 127 (right).
         */
        void ScriptPlayChannelSound(const char* name, const int channel, const int pan);

        /**
         * Stops the sound of a channel.
         * 
         * @param[in] channel Channel, from 1 to 5.
         */
        void ScriptStopChannel(const int channel);

        /**
         * Changes the volume of a channel, which is kept for the next sounds of it.
         * 
         * @param[in] channel Channel from 1 to 5, or 0 for all of them.
         * @param[in] volume From 0 to 127.
         * @param[in] seconds Time of the change.
         */
        void ScriptSetChannelVolume(const int channel, const int volume, const float seconds);

        /**
         * Moves the sound of a channel to a side.
         * 
         * @param[in] channel Channel from 1 to 5, or 0 for all of them.
         * @param[in] pan From 0 (left) to 127 (right).
         * @param[in] seconds Time of the change.
         */
        void ScriptSetChannelPan(const int channel, const int pan, const float seconds);

        /**
         * Changes the pitch of a channel, which is kept for the next sounds of it.
         * 
         * @param[in] channel Channel from 1 to 5, or 0 for all of them.
         * @param[in] pitch From -128 to 127, see AudioMix::Pitch.
         * @param[in] seconds Time of the change.
         */
        void ScriptSetChannelPitch(const int channel, const int pitch, const float seconds);

        /**
         * Changes the volume the scripts give to the music. A new track of the field has the full
         * one again.
         * 
         * @param[in] volume From 0 to 127.
         * @param[in] seconds Time of the change.
         */
        void ScriptSetTrackVolume(const int volume, const float seconds);

        /**
         * Stops the sounds of all the channels.
         */
        void ScriptStopSounds();

        /**
         * Checks if the music of the current module is playing.
         *
         * It is false when there is no music, or when a track that was played once has ended.
         *
         * @return True if music is playing.
         */
        bool ScriptIsMusicPlaying();

        /**
         * Sets the volume of the music (field, battle and world tracks) and of the audio of the
         * movies.
         *
         * It applies right away to the track that is playing and to the ones that start later. To
         * be called from Lua scripts.
         *
         * @param[in] volume Volume, from 0 (muted) to 1 (maximum).
         */
        void ScriptSetMusicVolume(const float volume);

        /**
         * Sets the volume of the sound effects.
         *
         * It applies right away to the sound that is playing and to the ones that start later. To
         * be called from Lua scripts.
         *
         * @param[in] volume Volume, from 0 (muted) to 1 (maximum).
         */
        void ScriptSetSoundVolume(const float volume);

        /**
         * Plays a sound effect that repeats until it's stopped, like the engine of a vehicle. There is one
         * at a time.
         *
         * @param[in] name Name of the sound.
         */
        void ScriptPlayLoopSound(const char* name);

        /// Stops the sound that repeats.
        void ScriptStopLoopSound();

        /**
         * Lowers the music for a while, over the volume that the player chose.
         *
         * @param[in] scale From 0 (muted) to 1 (the chosen volume).
         */
        void ScriptSetMusicScale(const float scale);

        /**
         * Stops the battle music and lets the field or world map music continue.
         *
         * To be called when a battle ends, before going back to the previous module.
         */
        void EndBattleMusic();

    private:

        /**
         * Music to play when the next battle ends, empty to go on with the one of the field.
         */
        Ogre::String resume_music_;

        /**
         * Music that starts when the music that plays has faded out (see ScriptChangeMusic), empty
         * if there is none.
         */
        Ogre::String pending_music_;

        /**
         * Seconds the pending music takes to fade in.
         */
        float pending_music_seconds_ = 0.0f;

        /**
         * Volume the music fades from and to when it changes with a fade (ScriptChangeMusic).
         */
        static constexpr float CHANGE_MUSIC_LOW_VOLUME = 15.0f;

        /**
         * An audio player
         */
        class Player{

            public:
                /**
                 * Constructor.
                 *
                 * @param[in] mutex Mutex to handle concurrent updates.
                 */
                Player(boost::recursive_mutex* mutex);

                /**
                 * Destructor.
                 */
                ~Player();

                /**
                 * Pauses the player.
                 */
                void Pause();

                /**
                 * Plays an audio file.
                 *
                 * @param[in] file Path to the file to play
                 */
                void Play(const Ogre::String& file);

                /**
                 * Resumes the playback of a paused player.
                 *
                 * If no track was paused, an error wilt be printed and nothing will be done.
                 */
                void Resume();

                /**
                 * Stops the audio player.
                 */
                void Stop();

                /**
                 * Sets the loop for the current track.
                 *
                 * @param[in] loop Loop point
                 */
                void SetLoop(const float loop);

                /**
                 * Sets the volume of the player.
                 *
                 * Applies to the track that is playing, and is kept for the ones that start later.
                 *
                 * @param[in] gain Volume, from 0 (muted) to 1 (maximum).
                 */
                void SetGain(const float gain);

                /**
                 * Sets the pitch and the side of the sound.
                 *
                 * @param[in] pitch Factor of the frequency.
                 * @param[in] pan From -1 (left) to 1 (right). Only heard in mono sounds.
                 */
                void SetPitchAndPan(const float pitch, const float pan);

                /**
                 * Updates the audio player.
                 *
                 * @todo Understand and document.
                 */
                void Update();

                /**
                 * Get the playing position of the current track.
                 *
                 * @return Playing position.
                 * @todo Is this in seconds?
                 */
                float GetPosition();

                /**
                 * Checks if the player has a track that has not ended.
                 *
                 * @return True if it is playing (or paused).
                 */
                bool IsPlaying();

                /**
                 * @param[in] file Path of a sound.
                 * @return True if it is the one being played.
                 */
                bool IsFile(const Ogre::String& file) const{return file_ == file;}

            private:

                /**
                 * Mutex to handle concurrent update on the player.
                 */
                boost::recursive_mutex* update_mutex_;

                /**
                 * Loop point for the current track.
                 */
                float loop_;

                /**
                 * Name of the file currently being played.
                 */
                Ogre::String file_;

                /**
                 * File played or to play.
                 */
                OggVorbis_File vorbis_file_;

                /**
                 * Info about the track.
                 */
                vorbis_info* vorbis_info_;

                /**
                 * Section of the track.
                 */
                int vorbis_section_;

                /**
                 * Indicates if the stream is finished.
                 */
                bool stream_finished_;

                /**
                 * Audio buffer.
                 */
                char* buffer_;

                /**
                 * Audio source.
                 */
                ALuint source_;

                /**
                 * Volume of the player, from 0 to 1.
                 */
                float gain_ = 1.0f;

                float pitch_ = 1.0f;

                float pan_ = 0.0f;

                /**
                 * Applies the pitch and the side to the source.
                 */
                void ApplyPitchAndPan();

                /**
                 * Fills the audio buffer.
                 *
                 * @return Size of the data added to the buffer.
                 */
                ALsizei FillBuffer();
        };

        /**
         * Initializes the audio manager.
         *
         * @todo Verify this comment.
         */
        const bool Init();

        /**
         * Updates the audio manager while on the field.
         */
        void UpdateField() override;

        /**
         * Updates the audio manager while on a battle.
         */
        void UpdateBattle() override;

        /**
         * Updates the audio manager while on the world map.
         */
        void UpdateWorld() override;

        /**
         * Indicates if the audio manager has been initialized.
         */
        bool initialized_;

        /**
         * Audio output device.
         */
        ALCdevice* al_device_;

        /**
         * Audio context.
         */
        ALCcontext* al_context_;

        /**
         * Audio buffer.
         *
         * TODO: Unused? Not there are buffers per player. Remove.
         */
        char* buffer_;

        /**
         * Mutex to handle concurrent operations.
         */
        boost::recursive_mutex update_mutex_;

        /**
         * Thread to handle concurrent operations.
         */
        boost::thread* update_thread_;

        /**
         * Flag to indicate if the playback must continue.
         */
        bool thread_continue_;

        /**
         * Music player for either fields or world map.
         */
        AudioManager::Player music_;

        /**
         * Music player for battles.
         */
        AudioManager::Player battle_music_;

        /**
         * Sound effect player.
         */
        AudioManager::Player fx_;

        /**
         * Player of the sound of movies.
         */
        AudioManager::Player movie_;

        /**
         * Player of the sound effect that repeats.
         */
        AudioManager::Player loop_fx_;

        /**
         * Number of channels of the sounds of the fields.
         */
        static const int CHANNELS = 5;

        /**
         * A channel of the sounds of the fields.
         */
        struct Channel{

            explicit Channel(boost::recursive_mutex* mutex): player(mutex){}

            AudioManager::Player player;

            AudioMix::Ramp volume{127.0f};

            AudioMix::Ramp pan{64.0f};

            AudioMix::Ramp pitch{0.0f};
        };

        /**
         * Gives a channel its volume, side and pitch.
         *
         * @param[in,out] channel The channel.
         */
        void ApplyChannel(Channel& channel);

        /**
         * Gives the music of the field its volume.
         */
        void ApplyMusicVolume();

        /**
         * Advances the changes of the volumes, sides and pitches.
         */
        void UpdateRamps();

        /**
         * Updates the players of the channels.
         */
        void UpdateChannels();

        std::vector<std::unique_ptr<Channel>> channels_;

        /**
         * Volume the scripts give to the music of the field, from 0 to 127.
         */
        AudioMix::Ramp track_volume_{127.0f};

        /**
         * Volume of the sounds that the player chose.
         */
        float sound_volume_ = 1.0f;

        /// Volume of the music that the player chose, and what the scripts leave of it.
        float music_volume_ = 1.0f;
        float music_scale_ = 1.0f;

        /**
         * List of music.
         */
        std::list<AudioManager::Music> music_list_;

        /**
         * IDs of the music tracks of the current content (field or world map).
         */
        std::unordered_map<unsigned int, unsigned int> tracks_;

        /**
         * ID of the track for the current battle.
         */
        int battle_track_;

        /**
         * List of music.
         */
        std::list<AudioManager::Sound> sound_list_;

        /**
         * Size of a channel buffer.
         *
         * 96Kb are allocated for each channel. ~0.5 seconds of 44100Hz stereo
         * 16-bit data can be allocated in each channel. This way, 250ms can
         * pass between buffer updates.
         */
        static ALsizei channel_buffer_size_;

        /**
         * Number of buffers.
         *
         * 2 channels.
         */
        static int channel_buffer_number_;
};
