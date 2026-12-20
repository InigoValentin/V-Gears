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
#include <algorithm>
#include <cmath>
#include <iostream>
#include <list>
#include <boost/thread.hpp>
#include <boost/algorithm/string.hpp>
#include <boost/algorithm/string/split.hpp>
#include "engine/audio/AudioManager.h"
#include "engine/Event.h"
#include "engine/Timer.h"
#include "engine/xml/XmlMusicsFile.h"
#include "engine/xml/XmlSoundsFile.h"
#include "common/Logger.h"

/**
 * Audio manager singleton.
 */
template<>AudioManager *Ogre::Singleton<AudioManager>::msSingleton = nullptr;

ALsizei AudioManager::channel_buffer_number_ = 2;
int AudioManager::channel_buffer_size_ = 96 * 1024;

AudioManager::AudioManager():
  initialized_(false), thread_continue_(true), update_mutex_(), music_(&update_mutex_),
  battle_music_(&update_mutex_), fx_(&update_mutex_), movie_(&update_mutex_), loop_fx_(&update_mutex_)
{
    for (int i = 0; i < CHANNELS; ++ i)
        channels_.emplace_back(new Channel(&update_mutex_));
    al_device_ = alcOpenDevice(nullptr);
    if (al_device_ != nullptr){
        al_context_ = alcCreateContext(al_device_, nullptr);
        if (al_context_ != nullptr){
            alcMakeContextCurrent(al_context_);
            // Listeners
            ALfloat position[3] = {0.0f, 0.0f, 0.0f};
            ALfloat velocity[3] = {0.0f, 0.0f, 0.0f};
            ALfloat orientation[6] = {0.0f, 0.0f, -1.0f,  0.0f, 1.0f, 0.0f};
            alListenerfv(AL_POSITION, position);
            alListenerfv(AL_VELOCITY, velocity);
            alListenerfv(AL_ORIENTATION, orientation);
            initialized_ = true;
            buffer_ = new char[channel_buffer_size_];
            update_thread_ = new boost::thread(boost::ref(*this));
            LOG_TRIVIAL("AudioManager initialised.");
        }
        else{
            LOG_ERROR(
              "AudioManager failed to initialised. Could not create context for sound device."
            );
        }
    }
    else LOG_ERROR("AudioManager failed to initialised. There's no default sound device.");

    // Load musics.
    XmlMusicsFile musics("./game/audio/music/_musics.xml");
    musics.LoadMusics();

    // Load sounds.
    XmlSoundsFile sounds("./game/audio/sounds/_sounds.xml");
    sounds.LoadSounds();
}

AudioManager::~AudioManager(){
    MusicStop();
    if (initialized_){
        thread_continue_ = false;
        update_thread_->join();
        delete update_thread_;
        delete[] buffer_;
        alcMakeContextCurrent(nullptr);
        alcDestroyContext(al_context_);
        alcCloseDevice(al_device_);
        LOG_TRIVIAL("AudioManager destroyed.");
    }
}

void AudioManager::SetOutputPaused(const bool paused){
    if (!initialized_ || al_device_ == nullptr) return;
    if (alcIsExtensionPresent(al_device_, "ALC_SOFT_pause_device") != ALC_TRUE) return;
    using PauseFunction = void (ALC_APIENTRY*)(ALCdevice*);
    const auto function = reinterpret_cast<PauseFunction>(
      alcGetProcAddress(al_device_, paused ? "alcDevicePauseSOFT" : "alcDeviceResumeSOFT")
    );
    if (function != nullptr) function(al_device_);
}

void AudioManager::operator()(){
    while(thread_continue_){
        Update();
        boost::xtime xt;
        boost::xtime_get(&xt, boost::TIME_UTC_);
        xt.nsec += 250000000; // sleep for 250 ms
        boost::thread::sleep(xt);
        update_thread_->yield();
    }
}

void AudioManager::Input(const VGears::Event& event){}

void AudioManager::UpdateDebug(){}

void AudioManager::OnResize(){}

void AudioManager::ClearField(){
    tracks_.clear();
    // The battle music is set by the scripts of each field.
    battle_track_ = -1;
}

void AudioManager::ClearBattle(){battle_track_ = -1;}

void AudioManager::ClearWorld(){tracks_.clear();}

void AudioManager::ScriptPlayMusic(const char* name){
    const Ogre::String name_str = Ogre::String(name);
    MusicPlay(name_str);
}

void AudioManager::MusicPlay(const Ogre::String& name){
    if (initialized_){
        boost::recursive_mutex::scoped_lock lock(update_mutex_);
        pending_music_.clear();
        AudioManager::Music* music = GetMusic(name);
        if (music == nullptr){
            LOG_ERROR("No music found with name \"" + name + "\".");
            return;
        }
        if (module_ == Module::BATTLE){
            music_.Pause();
            battle_music_.SetLoop(music->loop);
            battle_music_.Play(music->file);
        }
        else{
            battle_music_.Stop();
            resume_music_.clear();
            if (!music_.IsFile(music->file)){
                track_volume_.Set(127.0f);
                ApplyMusicVolume();
            }
            LOG_TRIVIAL("Music '" + name + "' plays '" + music->file + "'.");
            music_.SetLoop(music->loop);
            music_.Play(music->file);
        }
    }
}

void AudioManager::ScriptPlayMusicOnce(const char* name){
    if (!initialized_) return;
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    pending_music_.clear();
    AudioManager::Music* music = GetMusic(Ogre::String(name));
    if (music == nullptr){
        LOG_ERROR("No music found with name \"" + Ogre::String(name) + "\".");
        return;
    }
    // A negative loop point means no loop: the player stops at the end of the track.
    if (module_ == Module::BATTLE){
        music_.Pause();
        battle_music_.SetLoop(-1);
        battle_music_.Play(music->file);
    }
    else{
        battle_music_.Stop();
        if (!music_.IsFile(music->file)){
            track_volume_.Set(127.0f);
            ApplyMusicVolume();
        }
        music_.SetLoop(-1);
        music_.Play(music->file);
    }
}

bool AudioManager::ScriptIsMusicPlaying(){
    if (!initialized_) return false;
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    return (module_ == Module::BATTLE ? battle_music_ : music_).IsPlaying();
}

void AudioManager::EndBattleMusic(){
    if (!initialized_) return;
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    battle_music_.Stop();
    AudioManager::Music* music
      = resume_music_.empty() ? nullptr : GetMusic(resume_music_);
    resume_music_.clear();
    if (music == nullptr) music_.Resume();
    else{
        music_.Stop();
        track_volume_.Set(127.0f);
        ApplyMusicVolume();
        music_.SetLoop(music->loop);
        music_.Play(music->file);
    }
}

void AudioManager::ScriptSetResumeMusic(const char* name){
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    resume_music_ = name;
}

void AudioManager::SoundPlay(const Ogre::String& name){
    if (initialized_){
        boost::recursive_mutex::scoped_lock lock(update_mutex_);
        AudioManager::Sound* fx = GetSound(name);
        if (fx == nullptr){
            LOG_ERROR("No sound found with name \"" + name + "\".");
            return;
        }
        fx_.SetLoop(-1);
        fx_.Play(fx->file);
    }
}

void AudioManager::MoviePlay(const Ogre::String& file){
    if (!initialized_) return;
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    // Some movies have no sound: nothing to play, and it is not an error.
    if (!boost::filesystem::exists(file.c_str())){
        LOG_TRIVIAL("The movie \"" + file + "\" has no sound.");
        return;
    }
    movie_.SetLoop(-1);
    movie_.Play(file);
}

void AudioManager::MovieStop(){
    if (!initialized_) return;
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    movie_.Stop();
}

void AudioManager::ScriptPlaySound(const char* name){
    const Ogre::String name_str = Ogre::String(name);
    SoundPlay(name_str);
}

void AudioManager::ScriptPlaySound(const char* name, const int channel){ScriptPlaySound(name);}

void AudioManager::ScriptPlaySounds(
  const char* name1, const char* name2, const char* name3, const char* name4
){
    // TODO: Playing only name1, implement the rest.
    ScriptPlaySound(name1);
}

void AudioManager::ScriptSetMusicVolume(const float volume){
    if (!initialized_) return;
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    music_volume_ = volume;
    ApplyMusicVolume();
    battle_music_.SetGain(volume);
    // The audio of the movies follows the music volume.
    movie_.SetGain(volume);
}

void AudioManager::ScriptSetSoundVolume(const float volume){
    if (!initialized_) return;
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    sound_volume_ = volume;
    fx_.SetGain(volume);
    loop_fx_.SetGain(volume);
    for (auto& channel : channels_) ApplyChannel(*channel);
}

void AudioManager::ScriptSetMusicScale(const float scale){
    if (!initialized_) return;
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    music_scale_ = std::max(0.0f, std::min(1.0f, scale));
    ApplyMusicVolume();
}

void AudioManager::ScriptPlayLoopSound(const char* name){
    if (!initialized_) return;
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    AudioManager::Sound* fx = GetSound(Ogre::String(name));
    if (fx == nullptr){
        LOG_ERROR("No sound found with name \"" + Ogre::String(name) + "\".");
        return;
    }
    loop_fx_.SetLoop(0);
    loop_fx_.Play(fx->file);
}

void AudioManager::ScriptStopLoopSound(){
    if (!initialized_) return;
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    loop_fx_.Stop();
}

void AudioManager::MusicStop(){
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    pending_music_.clear();
    music_.Stop();
}

void AudioManager::ScriptChangeMusic(const char* name, const float seconds){
    if (!initialized_) return;
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    AudioManager::Music* music = GetMusic(Ogre::String(name));
    if (music == nullptr){
        LOG_ERROR("No music found with name \"" + Ogre::String(name) + "\".");
        return;
    }
    if (module_ == Module::BATTLE){
        MusicPlay(name);
        return;
    }
    battle_music_.Stop();
    resume_music_.clear();
    pending_music_.clear();
    if (music_.IsPlaying() && music_.IsFile(music->file)){
        track_volume_.Set(127.0f, seconds);
    }
    else if (music_.IsPlaying()){
        // The new music starts when this one has faded out (UpdateRamps).
        track_volume_.Set(CHANGE_MUSIC_LOW_VOLUME, seconds / 2.0f);
        pending_music_ = name;
        pending_music_seconds_ = seconds / 2.0f;
    }
    else{
        track_volume_.Set(CHANGE_MUSIC_LOW_VOLUME);
        LOG_TRIVIAL("Music '" + Ogre::String(name) + "' fades in, '" + music->file + "'.");
        music_.SetLoop(music->loop);
        music_.Play(music->file);
        track_volume_.Set(127.0f, seconds);
    }
    ApplyMusicVolume();
}


void AudioManager::AddMusic(const AudioManager::Music& music){
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    for (
      std::list<AudioManager::Music>::iterator it = music_list_.begin();
      it != music_list_.end();
      ++ it
    ){
        if (it->name == music.name){
            LOG_ERROR("Music with name '" + music.name + "' already exists.");
            return;
        }
    }
    music_list_.push_back(music);
}

void AudioManager::AddSound(const AudioManager::Sound& sound){
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    for (
      std::list<AudioManager::Sound>::iterator it = sound_list_.begin();
      it != sound_list_.end();
      ++ it
    ){
        if (it->name == sound.name){
            LOG_ERROR("Sound with name '" + sound.name + "' already exists.");
            return;
        }
    }
    sound_list_.push_back(sound);
}

AudioManager::Music* AudioManager::GetMusic(const Ogre::String& name){
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    for (auto it = music_list_.begin(); it != music_list_.end(); ++ it)
        if (it->name == name) return &(*it);
    return nullptr;
}

AudioManager::Sound* AudioManager::GetSound(const Ogre::String& name){
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    for (auto it = sound_list_.begin(); it != sound_list_.end(); ++ it){
        if (boost::algorithm::to_lower_copy(it->name) == boost::algorithm::to_lower_copy(name))
            return &(*it);
        if (it->name.find("|") != std::string::npos){
            std::vector<std::string> names;
            boost::split(
              names, boost::algorithm::to_lower_copy(it->name),
              boost::is_any_of("|"), boost::token_compress_on
            );
            for (int n = 0; n < names.size(); n ++)
                if (names[n] == boost::algorithm::to_lower_copy(name)) return &(*it);
        }
    }
    return nullptr;
}

void AudioManager::AddTrack(const int id, const int track_id){
    if (id >= 0 && id < 255) tracks_[id] = track_id;
}

int AudioManager::ScriptGetTrack(int id){
    if (tracks_.count(id) == 0) return -1;
    else return tracks_[id];
}

int AudioManager::ScriptGetBattleTrack(){return battle_track_;}

void AudioManager::ScriptSetBattleTrack(int track){battle_track_ = track;}

void AudioManager::UpdateField(){
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    UpdateRamps();
    UpdateChannels();
    music_.Update();
    fx_.Update();
    loop_fx_.Update();
    movie_.Update();
}

void AudioManager::UpdateBattle(){
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    UpdateRamps();
    UpdateChannels();
    battle_music_.Update();
    // The music of the field goes on in a battle that starts with it locked: it has no battle music.
    if (!battle_music_.IsPlaying()) music_.Update();
    fx_.Update();
    movie_.Update();
}

void AudioManager::UpdateWorld(){UpdateField();}

void AudioManager::ScriptPlayChannelSound(const char* name, const int channel, const int pan){
    if (!initialized_ || channel < 1 || channel > CHANNELS) return;
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    AudioManager::Sound* sound = GetSound(Ogre::String(name));
    if (sound == nullptr){
        LOG_ERROR("No sound found with name \"" + Ogre::String(name) + "\".");
        return;
    }
    Channel& target = *channels_[channel - 1];
    // The same sound starts again.
    target.player.Stop();
    target.pan.Set(static_cast<float>(pan));
    ApplyChannel(target);
    // Some sounds loop (audio.fmt) until the channel gets another sound or is stopped.
    target.player.SetLoop(sound->loop);
    target.player.Play(sound->file);
}

void AudioManager::ScriptStopChannel(const int channel){
    if (!initialized_ || channel < 1 || channel > CHANNELS) return;
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    channels_[channel - 1]->player.Stop();
}

void AudioManager::ScriptSetChannelVolume(
  const int channel, const int volume, const float seconds
){
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    for (int i = 1; i <= CHANNELS; ++ i){
        if (channel != 0 && channel != i) continue;
        channels_[i - 1]->volume.Set(static_cast<float>(std::max(0, std::min(127, volume))), seconds);
        ApplyChannel(*channels_[i - 1]);
    }
}

void AudioManager::ScriptSetChannelPan(const int channel, const int pan, const float seconds){
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    for (int i = 1; i <= CHANNELS; ++ i){
        if (channel != 0 && channel != i) continue;
        channels_[i - 1]->pan.Set(static_cast<float>(pan), seconds);
        ApplyChannel(*channels_[i - 1]);
    }
}

void AudioManager::ScriptSetChannelPitch(const int channel, const int pitch, const float seconds){
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    for (int i = 1; i <= CHANNELS; ++ i){
        if (channel != 0 && channel != i) continue;
        channels_[i - 1]->pitch.Set(static_cast<float>(pitch), seconds);
        ApplyChannel(*channels_[i - 1]);
    }
}

void AudioManager::ScriptSetTrackVolume(const int volume, const float seconds){
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    track_volume_.Set(static_cast<float>(std::max(0, std::min(127, volume))), seconds);
    ApplyMusicVolume();
}

void AudioManager::ScriptStopSounds(){
    if (!initialized_) return;
    boost::recursive_mutex::scoped_lock lock(update_mutex_);
    for (auto& channel : channels_) channel->player.Stop();
    fx_.Stop();
    loop_fx_.Stop();
}

void AudioManager::ApplyChannel(Channel& channel){
    channel.player.SetGain(sound_volume_ * AudioMix::Gain(channel.volume.Get()));
    channel.player.SetPitchAndPan(
      AudioMix::Pitch(channel.pitch.Get()), AudioMix::Pan(channel.pan.Get())
    );
}

void AudioManager::ApplyMusicVolume(){
    music_.SetGain(music_volume_ * music_scale_ * AudioMix::Gain(track_volume_.Get()));
}

void AudioManager::UpdateRamps(){
    const float delta = Timer::getSingleton().GetGameTimeDelta();
    for (auto& channel : channels_){
        bool changed = channel->volume.Update(delta);
        changed = channel->pan.Update(delta) || changed;
        changed = channel->pitch.Update(delta) || changed;
        if (changed) ApplyChannel(*channel);
    }
    if (track_volume_.Update(delta)) ApplyMusicVolume();
    // A change of music with a fade: the new music starts when the old one has faded out, at the
    // same volume, and fades in. A battle that starts meanwhile leaves it for when it ends.
    if (!pending_music_.empty() && !track_volume_.IsMoving() && module_ != Module::BATTLE){
        AudioManager::Music* music = GetMusic(pending_music_);
        pending_music_.clear();
        if (music != nullptr){
            LOG_TRIVIAL("Music '" + music->name + "' fades in, '" + music->file + "'.");
            music_.SetLoop(music->loop);
            music_.Play(music->file);
            track_volume_.Set(127.0f, pending_music_seconds_);
            ApplyMusicVolume();
        }
    }
}

void AudioManager::UpdateChannels(){
    for (auto& channel : channels_) channel->player.Update();
}

AudioManager::Player::Player(boost::recursive_mutex* mutex):
  loop_(-1.0), vorbis_info_(nullptr), vorbis_section_(0),
  stream_finished_(false), update_mutex_(mutex), source_(0), file_()
{
    buffer_ = new char[1024 * 96];
}

AudioManager::Player::~Player(){Stop();}

void AudioManager::Player::Pause(){
    boost::recursive_mutex::scoped_lock lock(*update_mutex_);
    alSourcePause(source_);
}

void AudioManager::Player::Resume(){
    if (!alIsSource(source_)){
        LOG_WARNING("AudioManager::Player: Resume called but no track was paused.");
        return;
    }
    alSourcePlay(source_);
}

void AudioManager::Player::Play(const Ogre::String &file){
    boost::recursive_mutex::scoped_lock lock(*update_mutex_);


    // If the same track is already playing, don't restart.
    if (file_ == file) return;
    // Another track is playing: stop it first, or it would keep playing with no way to stop it.
    if (!file_.empty()) Stop();

    // Open vorbis file.
    if (ov_fopen(const_cast<char*>(file.c_str()), &vorbis_file_)){
        LOG_ERROR("Can't play file \"" + file + "\".");
        return;
    }
    file_ = file;
    // Get file info.
    vorbis_info_ = ov_info(&vorbis_file_, -1.0f);
    // Create sound source
    alGenSources(1, &source_);
    // Create buffers
    ALuint buffers[channel_buffer_number_];
    alGenBuffers(channel_buffer_number_, buffers);
    // Set source parameters
    alSourcei(source_, AL_LOOPING, AL_FALSE);
    alSourcef(source_, AL_GAIN, gain_);
    ApplyPitchAndPan();
    // Fill buffers
    for (int i = 0; i < channel_buffer_number_; ++ i){
        ALsizei buffer_size = FillBuffer();
        if (buffer_size){
            alBufferData(
              buffers[i], vorbis_info_->channels == 1 ? AL_FORMAT_MONO16 : AL_FORMAT_STEREO16,
              //static_cast<const ALvoid*>(AudioManager::getSingleton().buffer_),
              static_cast<const ALvoid*>(buffer_),
              static_cast<ALsizei>(buffer_size), static_cast<ALsizei>(vorbis_info_->rate)
            );
            alSourceQueueBuffers(source_, 1, &buffers[i]);
        }
        else{
            stream_finished_ = true;
            alDeleteBuffers(1, &buffers[i]);
        }
    }
    // Start playback
    alSourcePlay(source_);
}

void AudioManager::Player::SetGain(const float gain){
    boost::recursive_mutex::scoped_lock lock(*update_mutex_);
    gain_ = std::max(0.0f, std::min(1.0f, gain));
    if (!file_.empty() && alIsSource(source_)) alSourcef(source_, AL_GAIN, gain_);
}

void AudioManager::Player::SetPitchAndPan(const float pitch, const float pan){
    boost::recursive_mutex::scoped_lock lock(*update_mutex_);
    pitch_ = pitch;
    pan_ = pan;
    if (!file_.empty() && alIsSource(source_)) ApplyPitchAndPan();
}

void AudioManager::Player::ApplyPitchAndPan(){
    alSourcef(source_, AL_PITCH, pitch_);
    // The source is placed around the listener, at the same distance from every side.
    alSourcei(source_, AL_SOURCE_RELATIVE, AL_TRUE);
    alSource3f(source_, AL_POSITION, pan_, 0.0f, -std::sqrt(1.0f - pan_ * pan_));
}

void AudioManager::Player::Stop(){
    boost::recursive_mutex::scoped_lock lock(*update_mutex_);
    // Nothing to stop if there is no track. The id of a source that was deleted can be given to
    // another player, so checking if it is a source is not enough: it would delete the source of
    // the other player and free the vorbis file a second time.
    if (file_.empty() || !alIsSource(source_)) return;
    // Stop source
    alSourceStop(source_);
    // Get source buffers
    int queued_count = 0;
    alGetSourcei(source_, AL_BUFFERS_QUEUED, &queued_count);
    // Dequeue and delete buffers
    for(int i = 0; i < queued_count; ++ i){
        ALuint buffer_id;
        alSourceUnqueueBuffers(source_, 1, &buffer_id);
        alDeleteBuffers(1, &buffer_id);
    }
    // Delete source
    alDeleteSources(1, &source_);
    // Cleanup
    ov_clear(&vorbis_file_);
    stream_finished_ = false;
    file_ = "";
    source_ = 0;
}

void AudioManager::Player::SetLoop(const float loop){
    boost::recursive_mutex::scoped_lock lock(*update_mutex_);
    loop_ = loop;
}

void AudioManager::Player::Update(){
    // A player with no track has no source. Its old id may belong to another player by now.
    if (file_.empty()) return;
    // Try to fill processed buffers
    int processed = 0;
    alGetSourcei(source_, AL_BUFFERS_PROCESSED, &processed);
    for(int i = 0; i < processed; ++i){
        // Try to fill buffer
        ALsizei buffer_size = FillBuffer();
        if (buffer_size){
            ALuint buffer_id;
            alSourceUnqueueBuffers(source_, 1, &buffer_id);
            alBufferData(
              buffer_id, vorbis_info_->channels == 1 ? AL_FORMAT_MONO16 : AL_FORMAT_STEREO16,
              //static_cast<const ALvoid*>(AudioManager::getSingleton().buffer_),
              static_cast<const ALvoid*>(buffer_),
              static_cast<ALsizei>(buffer_size), static_cast<ALsizei>(vorbis_info_->rate)
            );
            alSourceQueueBuffers(source_, 1, &buffer_id);
        }
        // Finished reading stream
        else{
            stream_finished_ = true;
            break;
        }
    }

    if (stream_finished_ && loop_ < 0){
        Stop();
    }

    // Manage source state
    alGetSourcei(source_, AL_BUFFERS_PROCESSED, &processed);
    int queued = 0;
    alGetSourcei(source_, AL_BUFFERS_QUEUED, &queued);
    if (stream_finished_ && processed == queued) Stop();
    else{
        ALenum source_state = AL_NONE;
        alGetSourcei(source_, AL_SOURCE_STATE, &source_state);
        if (source_state == AL_STOPPED) alSourcePlay(source_);
    }
}

ALsizei AudioManager::Player::FillBuffer(){
    ALsizei read = 0;
    if (stream_finished_) return read;
    //char *&buffer = AudioManager::getSingleton().buffer_;
    char *&buffer = buffer_;
    bool finished = false;
    do{
        long result = ov_read(
          &vorbis_file_, buffer + read, channel_buffer_size_ - read, 0, 2, 1, &vorbis_section_
        );

        switch(result){
            // Error
            case OV_HOLE:
            case OV_EBADLINK:
            case OV_EINVAL:
                finished = true;
                break;

            // End of stream
            case 0:
                // If there isn't loop point or can't seek
                if (loop_ < 0.0f || ov_time_seek(&vorbis_file_, loop_)) finished = true;
                break;
            // Readed "result" bytes
            default:
                read += result;
                if (read == channel_buffer_size_) finished = true;
        }
    }
    while (finished == false);
    return read;
}

bool AudioManager::Player::IsPlaying(){
    boost::recursive_mutex::scoped_lock lock(*update_mutex_);
    return !file_.empty();
}

float AudioManager::Player::GetPosition(){
    boost::recursive_mutex::scoped_lock lock(*update_mutex_);
    int play_offset = 0;
    alGetSourcei(source_, AL_SAMPLE_OFFSET, &play_offset);
    return (
      ov_pcm_tell(&vorbis_file_)
      - (
        channel_buffer_number_ * channel_buffer_size_ / vorbis_info_->channels / sizeof(int16_t)
        - play_offset
      )
    ) * 1000 / vorbis_info_->rate;
}
