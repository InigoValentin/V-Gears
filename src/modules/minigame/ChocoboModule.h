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
#include <string>
#include <vector>
#include <Ogre.h>

namespace VGears{

    /**
     * The chocobo race (minigame 1).
     *
     * The scripts give it the guides of the tracks (game/minigame/chocobo/chocobo.lua) and start a track, the long
     * or the short one. It draws the track and its sky, which the installer converts to meshes, and moves the
     * camera along the guides. The race itself is not implemented yet.
     */
    class ChocoboModule : public Ogre::Singleton<ChocoboModule>, public Ogre::FrameListener{

        public:

            ChocoboModule() = default;
            ~ChocoboModule() override;

            /** Forgets the guides. */
            void Clear();

            /**
             * Adds a guide to a track.
             *
             * @param track 0 the long track, 1 the short track.
             * @param left The left side of the track at this place, as the file of the game has it.
             * @param right The right side.
             */
            void AddGuide(const int track, const std::array<int, 3>& left, const std::array<int, 3>& right);

            /** Shows a track; false if it has no guides or no meshes. */
            bool Start(const int track);

            /** Removes the track and gives the camera back. */
            void Stop();

            bool IsRunning() const{return running_;}

            bool frameStarted(const Ogre::FrameEvent& event) override;

        private:

            /** The point of the engine of a point of the file. */
            static Ogre::Vector3 ToEngine(const std::array<int, 3>& point);

            /** Puts the camera at a place of the track, in guides from the first. */
            void UpdateCamera();

            std::array<std::vector<std::array<std::array<int, 3>, 2>>, 2> guides_;
            int track_ = 0;
            bool running_ = false;
            float position_ = 0;
            Ogre::SceneNode* root_ = nullptr;
            Ogre::SceneNode* sky_node_ = nullptr;
            Ogre::Vector3 camera_position_;
            Ogre::Quaternion camera_orientation_;
            Ogre::Radian camera_fov_;
            float far_clip_ = 0;
            float near_clip_ = 0;
    };
}
