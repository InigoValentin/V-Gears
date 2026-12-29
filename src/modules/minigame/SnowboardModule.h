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

#include <map>
#include <string>
#include <vector>
#include <Ogre.h>
#include "modules/minigame/SnowboardCourse.h"
#include "modules/minigame/SnowboardCourseObjects.h"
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
            bool SetTrackRide(
              const int track, const std::vector<int>& flags, const bool closed, const std::vector<int>& ahead
            ){
                return course_.SetTrackRide(track, flags, closed, ahead);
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

            /**
             * Sets the objects of the course (SnowboardObjects of snowboard_objects.lua); after the course, as
             * clearing the course clears them.
             */
            void SetObjects(
              const SnowboardCourseObjects::Rules& rules, const std::vector<int>& track_starts,
              const std::vector<SnowboardCourseObjects::Object>& objects, const SnowboardCourseObjects::Balloons& balloons,
              const std::map<int, int>& gates, const std::vector<SnowboardCourseObjects::Motion>& motions
            );

            /**
             * Starts the race again on the course shown, as it was at the start.
             *
             * @return False if no race is shown.
             */
            bool Restart();

            /** Whether the rider has passed the goal of the Gold Saucer (and the buttons do nothing). */
            bool IsPastGoal() const{return riding_ && ride_.IsPastGoal();}

            /** Whether the rider has stopped after the goal of the Gold Saucer. */
            bool IsStopped() const{return riding_ && ride_.IsStopped();}

            /** Changes the state of the rider, which shows the result of a race (0x719e98). */
            void SetRiderState(const int state){if (riding_) ride_.ChangeState(state);}

            /** Stops or goes on with the ride and its time, as the pause of ff7.exe (0x71af7f). */
            void SetPaused(const bool paused){paused_ = paused;}

            bool IsFlyingIn() const{return ride_.IsFlyingIn();}

            void SkipIntro(){ride_.SkipIntro();}

            /** The course whose time runs or ran in the Gold Saucer, from 1; 0 before a gate. */
            int GetCourse() const{return timed_course_;}

            /** The points of the balloons the rider has taken. */
            int GetPoints() const{return course_objects_.GetPoints();}

            /** The hits that the rider took (side hits, crashes...), which take away from its form. */
            int GetHits() const{return riding_ ? ride_.GetHits() : 0;}

            /** Whether a balloon has started the time attack (in the Gold Saucer). */
            bool IsTimeAttack() const{return course_objects_.IsTimeAttack();}

            /** Sets the sky the course is shown with. */
            void SetSky(const SnowboardSky::Settings& settings){sky_settings_ = settings;}

            /** Makes the materials of the course take the colours of the vertices of the meshes. */
            static void UseVertexColours();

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

            /**
             * The time of the race, in thousandths of a second: the real time that went by while it was timed and
             * not paused, as ff7.exe counts it (0x723280), up to its highest.
             */
            int GetTime() const{return static_cast<int>(race_time_);}

            /** Whether the time of the race goes on. */
            bool IsTiming() const{return timing_;}

            /** The speed of the rider, in 256ths of a unit per frame. */
            int GetSpeed() const{return riding_ ? ride_.GetSpeed() : 0;}

            /** How many frames of the ride went by. */
            int GetFrame() const{return frame_;}

            bool frameStarted(const Ogre::FrameEvent& event) override;

        private:

            /** Builds the slope of a track, in pieces of a few blocks so that the camera leaves out the far ones. */
            void CreateSlope(const int track);

            /** Places the scenery of a track. */
            void CreateScenery(const int track);

            /** Removes the slope and the scenery. */
            void DestroyScene();

            /** Creates a model of the version, not placed yet. */
            Ogre::Entity* CreateEntity(const int model);

            Ogre::Entity* CreateModel(const int model, const Ogre::Vector3& position, const Ogre::Quaternion& turn);

            /** The middle of the slope, at a distance down a track in rows of points. */
            Ogre::Vector3 Middle(const int track, const float rows) const;

            void UpdateCamera();

            /** Creates the objects of the course that are drawn. */
            void CreateObjects();

            /**
             * The material of a balloon, coloured by its tint, which is made the first time.
             *
             * @param material The material of its texture.
             * @param tint Alpha, red, green and blue bytes, from the highest.
             */
            static std::string TintedMaterial(const std::string& material, const uint32_t tint);

            /** Shows the objects of the course that are there. */
            void UpdateObjects();

            /** The last block whose objects ff7.exe has made, counted over all the tracks. */
            int LastMadeBlock() const;

            /** Creates the parts of the rider. */
            void CreateRider();

            /** Places the parts of the rider and the camera where the ride has them. */
            void UpdateRide();
            /** Plays the sounds of the ride: the loop of the surface (0x722a64) and the bounces (0x722935). */
            void UpdateSounds();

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
            SnowboardCourseObjects course_objects_;
            /** The scene nodes of the objects of the course, or null for the ones that aren't drawn. */
            std::vector<Ogre::SceneNode*> object_nodes_;
            /** For the balloons, a model for each frame of their animation. */
            std::vector<std::vector<Ogre::Entity*>> object_frames_;
            /** The models an object may have (they change as it breaks) and their entities. */
            std::vector<std::vector<std::pair<int, Ogre::Entity*>>> object_models_;
            /** Whether the rider rides, or the course is only shown. */
            bool riding_ = false;
            /** The sound of the loop of the surface that plays (0 for none), and its volume (-1 before it is set). */
            int loop_sound_ = 0;
            int loop_volume_ = -1;
            /** Time not stepped yet. */
            float time_ = 0;
            /** The time of the race, in thousandths of a second, and whether it goes on. */
            double race_time_ = 0;
            bool timing_ = false;
            bool paused_ = false;
            /** The course timed in the Gold Saucer, from 1, set by its gate. */
            int timed_course_ = 0;
            int frame_ = 0;
            /** The highest time ff7.exe shows, 99'59"999. */
            static constexpr double MAX_RACE_TIME = 5999999;
            std::vector<Ogre::SceneNode*> rider_nodes_;
    };
}
