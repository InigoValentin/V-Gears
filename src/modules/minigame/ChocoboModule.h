/*
 * Copyright (C) 2026 The V-Gears Team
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

#include <array>
#include <memory>
#include <string>
#include <vector>
#include <Ogre.h>
#include "modules/minigame/ChocoboRace.h"

namespace VGears{

    /**
     * The chocobo race (minigame 1).
     *
     * The scripts give it the guides of the tracks (game/minigame/chocobo/chocobo.lua) and start a track, the long
     * or the short one. It draws the track and its sky, which the installer converts to meshes. It can show the
     * track from a camera that goes along it, or run the race (ChocoboRace) with a camera behind the chocobo of
     * the player. The chocobos are boxes until their models are converted.
     */
    class ChocoboModule : public Ogre::Singleton<ChocoboModule>, public Ogre::FrameListener{

        public:

            /** The models of the racers: the chocobo and its rider, with the names of their animations. */
            struct RacerModels{
                std::string chocobo;
                std::string player_rider;
                std::string opponent_rider;
                /** The animations of each model: run, turbo, win, draw, lose and tired. */
                std::array<std::vector<std::string>, 3> animations;
                /** The tint of each of the 4 types of racer, red, green and blue from 0 to 1. */
                std::array<std::array<float, 3>, 4> tints{};
                /** The tint of the model of each of the 6 racers, and of the player for each colour of its chocobo. */
                std::array<std::array<float, 3>, 6> racer_tints{};
                std::array<std::array<float, 3>, 5> player_tints{};
                float scale = 5;
                /** Where the rider is on the chocobo, in units of the model. */
                Ogre::Vector3 rider_offset = Ogre::Vector3::ZERO;
            };

            ChocoboModule() = default;
            ~ChocoboModule() override;

            /** Forgets the guides. */
            void Clear();

            /**
             * Adds a guide to a track.
             *
             * @param track 0 the long track, 1 the short track.
             * @param guide The guide, as the file of the game has it.
             */
            void AddGuide(const int track, const ChocoboRace::Guide& guide);

            /**
             * Adds an object of the scenery to a track: an image that faces the camera.
             *
             * @param track 0 the long track, 1 the short track.
             * @param position The center, as the file of the game has it (y down).
             * @param width The width in the world (the sign is not used).
             * @param height The height in the world.
             * @param image The name of the image, as the installer wrote it.
             */
            void AddScenery(
              const int track, const std::array<int, 3>& position, const int width, const int height,
              const std::string& image
            );

            /** Sets where the racers stop being slowed down by their rank, for a track. */
            void SetSprintGuide(const int track, const int guide);

            /** Sets the vertical field of view of the camera of the race, in degrees (0 keeps the one of the game). */
            void SetCameraFov(const float degrees){camera_fov_race_ = degrees;}

            /** Sets the numbers of the chase camera of the race (see ChocoboExe::Tables). */
            void SetChaseCamera(const int height, const int look, const int shift){
                chase_height_ = height; chase_look_ = look; chase_shift_ = shift;
            }

            /** Adds the stats of the computer racers of a class of race. */
            void AddClass(const ChocoboRace::ClassStats& stats){classes_.push_back(stats);}

            /** Shows a track; false if it has no guides or no meshes. */
            bool Start(const int track);

            /**
             * Starts a race on a track, with the camera behind the chocobo of the player.
             *
             * @param track 0 the long track, 1 the short track.
             * @param player The chocobo of the player.
             * @param race_class The class of the opponents.
             * @param seed The seed of the random numbers.
             * @param models The models of the racers; the boxes are drawn for the ones that are not there.
             * @param spectator True if the player does not ride: the six racers are the computer's and the camera
             * follows the leader.
             * @return False if the track can't be shown.
             */
            bool StartRace(
              const int track, const ChocoboRace::PlayerStats& player, const int race_class, const int seed,
              const RacerModels& models, const bool spectator = false
            );

            /**
             * Shows the models of the race in a grid, for a look at them; Stop removes them.
             *
             * @param names The names of the models (chocobo_NAME.mesh of the race, without prefix and extension).
             * @param animation The name of an animation to play on all of them, empty for none.
             */
            bool Preview(const std::vector<std::string>& names, const std::string& animation);

            /**
             * Shows the model of a racer in a part of the screen, over everything else, with its own camera (the
             * picture in the screen where who watches the race bets).
             *
             * @param racer The racer, from 0.
             * @param left Left side of the part, as a fraction of the game screen.
             * @param top Top side of the part, as a fraction of the game screen.
             * @param width Width of the part, as a fraction of the game screen.
             * @param height Height of the part, as a fraction of the game screen.
             */
            void ShowRacer(int racer, float left, float top, float width, float height);

            /** Hides the model of ShowRacer. */
            void HideRacer();

            /** Removes the track and gives the camera back. */
            void Stop();

            bool IsRunning() const{return running_;}

            /** The place of the player from 1 once it has finished, 0 before. */
            int GetPlayerPlace() const{return race_ ? race_->Place(0) : 0;}

            /**
             * The racers that came first and second, from 0 (the player is 0), once both have crossed the line.
             *
             * @param[out] first The racer that came first.
             * @param[out] second The racer that came second.
             * @return False if they have not both finished.
             */
            bool GetTopTwo(int& first, int& second) const;

            /** True when the player has crossed the line. */
            bool IsPlayerFinished() const{return race_ && race_->PlayerFinished();}

            /** While frozen the race waits (for the count to start) and the clock goes on. */
            void SetFrozen(const bool frozen){frozen_ = frozen;}

            /** The ticks since the race was started, also while it is frozen. */
            int GetClock() const{return clock_;}

            /** The seconds of the race. */
            float GetRaceTime() const{return race_ ? race_->Ticks() / static_cast<float>(ChocoboRace::TICKS_PER_SECOND) : 0;}

            /** The place of the player now, from 1. */
            int GetPlayerRank() const{return race_ ? race_->Ranks()[0] : 0;}
            /** How many bumps between racers made a sound so far, to play the sound when it grows. */
            int GetBumps() const{
                int bumps = 0;
                if (race_) for (int i = 0; i < ChocoboRace::RACERS; ++ i) bumps += race_->GetRacer(i).bumps;
                return bumps;
            }

            /** How many bumps of the player with other racers made a sound so far. */
            int GetPlayerBumps() const{return race_ ? race_->GetRacer(0).bumps : 0;}
            /** Where the player is across the track, from 0 to 256. */
            int GetPlayerLateral() const{return race_ ? race_->GetRacer(0).lateral : 128;}
            /** How far in front of the camera the chocobo of the player is, in units of the track (0x662b3d). */
            int GetPlayerDepth() const;

            /** The race being run, null when there is none. */
            const ChocoboRace* GetRace() const{return race_.get();}

            /** The stamina and the speed of the player, for the interface. */
            int GetPlayerStamina() const{return race_ ? race_->GetRacer(0).stamina : 0;}

            bool frameStarted(const Ogre::FrameEvent& event) override;

        private:

            /** The point of the engine of a point of the file. */
            static Ogre::Vector3 ToEngine(const std::array<int, 3>& point);

            /** The direction of a heading of the race, in the engine. */
            static Ogre::Vector3 HeadingToEngine(const int heading);

            /** Puts the camera at a place of the track, in guides from the first. */
            void UpdateCamera();

            /** Creates the billboards of the scenery of the track that is being shown. */
            void ShowScenery(const int track);

            /** Draws a track and takes the camera. */
            bool Show(const int track);

            /** Plays the animation of a racer that fits what it is doing, and moves it on. */
            void Animate(const int index, const float seconds);

            /** Puts the camera behind the chocobo of the player and moves the boxes. */
            void UpdateRace();

            /** Gives the materials of a chocobo a tint added to their colours (red, green and blue, from -1 to 1). */
            static void Tint(Ogre::Entity* entity, const std::array<float, 3>& tint);

            std::array<std::vector<ChocoboRace::Guide>, 2> guides_;

            /** An object of the scenery. */
            struct Scenery{
                std::array<int, 3> position;
                int width;
                int height;
                std::string image;
                bool turned;
            };

            /** The objects of the scenery of each track. */
            std::array<std::vector<Scenery>, 2> scenery_;

            /** The names of the sets of billboards of the track that is shown. */
            std::vector<std::string> billboard_sets_;
            std::array<int, 2> sprint_{};
            std::vector<ChocoboRace::ClassStats> classes_;
            std::unique_ptr<ChocoboRace> race_;
            std::array<Ogre::SceneNode*, ChocoboRace::RACERS> racer_nodes_{};
            /** The entities of the racers (chocobo, rider) that have a skeleton, and what they are playing. */
            struct Animated{
                Ogre::Entity* entity = nullptr;
                int model = 0;
                int playing = -1;
            };
            std::array<std::array<Animated, 2>, ChocoboRace::RACERS> animated_{};
            RacerModels models_;
            /** True if the player only watches the race. */
            bool spectator_ = false;
            float frame_seconds_ = 0;
            float race_time_ = 0;
            bool frozen_ = false;
            bool preview_ = false;
            /** The model that ShowRacer shows, its camera and its viewport. */
            Ogre::Entity* view_entity_ = nullptr;
            Ogre::SceneNode* view_node_ = nullptr;
            Ogre::Camera* view_camera_ = nullptr;
            Ogre::Viewport* view_viewport_ = nullptr;
            Ogre::AnimationState* view_animation_ = nullptr;
            std::vector<Ogre::AnimationState*> preview_animations_;
            int clock_ = 0;
            int track_ = 0;
            bool running_ = false;
            float position_ = 0;
            Ogre::SceneNode* root_ = nullptr;
            Ogre::SceneNode* sky_node_ = nullptr;

            /** The direction of the track that the camera looks at, smoothed; (0, 0, 0) until the first frame. */
            Ogre::Vector3 camera_forward_ = Ogre::Vector3::ZERO;
            /** The chase camera: the numbers from the data, and what is smoothed between frames. */
            int chase_height_ = 0;
            int chase_look_ = 0;
            int chase_shift_ = 0;
            bool chase_started_ = false;
            /** The updates (30 each second) since the player finished the race, for the camera that goes around the chocobo. */
            float finish_ticks_ = 0.0f;
            Ogre::Vector3 chase_eye_ = Ogre::Vector3::ZERO;
            Ogre::Vector3 chase_eye_target_ = Ogre::Vector3::ZERO;
            Ogre::Vector3 chase_look_at_ = Ogre::Vector3::ZERO;
            Ogre::Vector3 chase_look_target_ = Ogre::Vector3::ZERO;
            float chase_ground_ = 0;
            Ogre::Vector3 camera_position_;
            Ogre::Quaternion camera_orientation_;
            Ogre::Radian camera_fov_;
            /** The field of view of the race in degrees, 0 if the data has none. */
            float camera_fov_race_ = 0;
            float far_clip_ = 0;
            float near_clip_ = 0;
    };
}
