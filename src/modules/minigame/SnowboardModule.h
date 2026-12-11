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

#include <string>
#include <vector>
#include <Ogre.h>
#include "modules/minigame/SnowboardCourse.h"
#include "modules/minigame/SnowboardRide.h"
#include "modules/minigame/SnowboardSky.h"

namespace VGears{

    /**
     * The snowboard minigame (minigames 2 and 6).
     *
     * The scripts give it the course of game/minigame/snowboard/snowboard.lua, how to ride it, and the rider, and
     * start it. Cloud then rides down the course as in ff7.exe (SnowboardRide), with its camera, and the
     * minigame is finished at the end of the course. Without the data of the ride (installed by an older
     * version), the course is only shown from a camera that goes down the middle of it.
     */
    class SnowboardModule : public Ogre::Singleton<SnowboardModule>, public Ogre::FrameListener{

        public:

            SnowboardModule() = default;
            ~SnowboardModule() override;

            /** Removes the course. */
            void Clear();

            /** Adds a block of the course; see SnowboardCourse::AddBlock. */
            bool AddBlock(
              const std::array<int, 4>& header, const std::vector<int>& points, const std::vector<int>& colours,
              const std::vector<int>& triangles
            ){
                return course_.AddBlock(header, points, colours, triangles);
            }

            /** Adds a track of the course; see SnowboardCourse::AddTrack. */
            bool AddTrack(
              const int previous, const int next_1, const int next_2, const std::vector<int>& blocks,
              const std::vector<int>& positions, const std::vector<int>& yaws, const std::vector<int>& scenery
            ){
                return course_.AddTrack(previous, next_1, next_2, blocks, positions, yaws, scenery);
            }

            /**
             * Sets the poles that stand on the blocks without scenery.
             *
             * @param model The model.
             * @param points The points of a block where they stand.
             */
            void SetPoles(const int model, const std::vector<int>& points){
                pole_ = model;
                pole_points_ = points;
            }

            /** Adds what the ride needs to a block; see SnowboardCourse::SetBlockRide. */
            bool SetBlockRide(const int block, const std::vector<int>& measures, const std::vector<int>& ground){
                return course_.SetBlockRide(block, measures, ground);
            }

            /** Adds what the ride needs to a track; see SnowboardCourse::SetTrackRide. */
            bool SetTrackRide(const int track, const std::vector<int>& flags, const bool closed){
                return course_.SetTrackRide(track, flags, closed);
            }

            /**
             * Sets a number of the ride.
             *
             * @return False if the ride has no number with the name.
             */
            bool SetRideConstant(const std::string& name, const float value){
                return ride_constants_.Set(name, value);
            }

            /** Sets the tables of the ride. */
            void SetRideTables(const SnowboardRide::Tables& tables){ride_tables_ = tables;}

            /**
             * Sets the rider.
             *
             * @param rider Its scripts and poses.
             * @param objects The model of each part.
             */
            void SetRider(const SnowboardRide::Rider& rider, const std::vector<int>& objects){
                rider_ = rider;
                rider_objects_ = objects;
            }

            /** Sets the sky the course is shown with. */
            void SetSky(const SnowboardSky::Settings& settings){sky_settings_ = settings;}

            /**
             * Shows the course.
             *
             * @param models The models of the version: "ev" for the story, "gs" for the Gold Saucer.
             * @return False if the course or its models are missing, and then nothing is shown.
             */
            bool Start(const std::string& models);

            /** Removes the course from the scene. */
            void Stop();

            bool IsFinished() const;

            bool frameStarted(const Ogre::FrameEvent& event) override;

        private:

            /** Builds the slope of a track, in pieces of a few blocks so that the camera leaves out the far ones. */
            void CreateSlope(const int track);

            /** Places the scenery of a track. */
            void CreateScenery(const int track);

            /** Removes the slope and the scenery. */
            void DestroyScene();

            Ogre::Entity* CreateModel(const int model, const Ogre::Vector3& position, const Ogre::Quaternion& turn);

            /** The middle of the slope, at a distance down a track in rows of points. */
            Ogre::Vector3 Middle(const int track, const float rows) const;

            void UpdateCamera();

            /** Creates the parts of the rider. */
            void CreateRider();

            /** Places the parts of the rider and the camera where the ride has them. */
            void UpdateRide();

            /** The buttons of the PlayStation the player holds. */
            static uint16_t ReadButtons();

            SnowboardCourse course_;
            SnowboardSky::Settings sky_settings_;
            SnowboardSky sky_;
            int pole_ = 0;
            std::vector<int> pole_points_;
            std::string models_;
            bool running_ = false;
            Ogre::SceneNode* root_ = nullptr;
            std::vector<Ogre::MovableObject*> objects_;
            int models_created_ = 0;
            /** Where the camera is: its track and how many rows down it. */
            int track_ = 0;
            float rows_ = 0;
            bool finished_ = false;
            Ogre::Vector3 camera_position_;
            Ogre::Quaternion camera_orientation_;
            Ogre::Radian camera_fov_;
            float far_clip_ = 0;
            float near_clip_ = 0;
            SnowboardRide::Constants ride_constants_;
            SnowboardRide::Tables ride_tables_;
            SnowboardRide::Rider rider_;
            std::vector<int> rider_objects_;
            SnowboardRide ride_;
            /** Whether the rider rides, or the course is only shown. */
            bool riding_ = false;
            /** Time not stepped yet. */
            float time_ = 0;
            std::vector<Ogre::SceneNode*> rider_nodes_;
    };
}
