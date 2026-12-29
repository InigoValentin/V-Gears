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
#include <cstdint>
#include <map>
#include <random>
#include <string>
#include <vector>
#include <OgreMatrix3.h>
#include <OgreQuaternion.h>
#include <OgreVector.h>
#include "modules/minigame/SnowboardCourse.h"

/**
 * The numbers of the riding, which the installer takes from the code of ff7.exe (installer/formats/SnowboardExe,
 * ride.constants of snowboard.lua). Speeds are in 256ths of a unit per frame, positions and velocities in
 * 4096ths of a unit, angles in 4096ths of a turn unless they are radians.
 */
#define VGEARS_SNOWBOARD_CONSTANTS(X) \
    X(stand_speed) X(jump_air) X(turn_speed) X(slow_turn) X(brake_buttons) X(brake_speed) X(push_speed) \
    X(follow_speed) X(follow_rate) X(sharp_turn_buttons) X(sharp_turn_extra) X(turn_target) X(turn_lean) \
    X(turn_lean_shift) X(turn_blend_shift) X(turn_count_shift) X(steer_air) X(steer_speed_shift) \
    X(steer_scale) X(steer_fade_air) X(steer_fade) X(steer_fade_shift) X(steer_angle_shift) \
    X(steer_drag_shift) X(steer_drag) X(steer_drag_out_shift) X(crash_shift) X(crash_turn) \
    X(big_jump_speed) X(big_jump_cell) X(big_jump_block) X(brake_shift) X(brake_turn) X(brake_step) \
    X(brake_blend_shift) X(brake_blend_offset) X(brake_friction) X(push_shift) X(push_force) \
    X(push_turn_shift) X(push_turn) X(push_stop_speed) X(side_keep_gold_saucer) X(side_keep_story) \
    X(side_wobble_range) X(side_wobble) X(side_random_mask) X(side_random_add) X(side_wobble_mask) \
    X(side_wobble_step) X(crash_keep) X(crash_fast) X(crash_variants) X(crash_hits) X(slide_friction) \
    X(slide_air) X(slide_slow) X(slide_shift) X(slide_stop) X(slide_wait) X(fall_spin) X(fall_time) \
    X(fall_slow) X(fall_spin_shift) X(recover_rate) X(slope_speed) X(gold_saucer_slope_boost) \
    X(ramp_cell) X(ramp_shift) X(air_drag_shift) X(air_drag_base) X(air_drag_min) X(speed_scale) \
    X(gravity) X(snap_block) X(bounce_stop_speed) X(bounce_slow) X(bounce_speed_1) X(bounce_speed_2) \
    X(bounce_angle_1) X(bounce_angle_2) X(bounce_stride) X(bounce_side_cells) X(bounce_side_cell) X(sound_bounce) X(sound_bounce_slow) X(sound_bounce_channel) \
    X(sound_loop_command) X(sound_loop_air) X(sound_loop_shift) X(sound_loop_cap) X(music_story) \
    X(music_gold_saucer) X(music_story_volume) \
    X(tilt_x_shift) X(tilt_z_shift) X(tilt_air) X(camera_follow_speed) X(camera_clamp) \
    X(camera_rate_shift) X(camera_rate_min) X(camera_jump_pitch) X(camera_air) X(camera_air_pitch) \
    X(camera_slope_pitch) X(camera_pitch_offset) X(camera_pitch_step) X(camera_height) \
    X(camera_distance) X(camera_fov) X(camera_start_yaw) X(camera_rider_lift) X(start_state) X(jump_speed) \
    X(goal_coast_state) X(goal_stop_state) X(turnaround_slow) X(turnaround_step) X(turnaround_max) \
    X(turnaround_window) X(turnaround_back) X(intro_length) X(intro_fade) X(intro_shift) X(intro_pitch_mul) \
    X(intro_pitch_sub) X(intro_yaw_shift) X(intro_yaw_base) X(intro_height_shift) X(intro_height_base) \
    X(intro_distance_mul) X(intro_distance_base) X(end_lift) X(end_wait) X(end_fade_in) X(end_fade_limit) \
    X(end_fade_out) X(end_jump_cell) X(end_jump_state)

namespace VGears{

    /**
     * How a rider goes down the snowboard course, as ff7.exe does it: the physics, the tracking of the block and
     * triangle the rider is on, the bounces off the edges, the states of the rider with their scripts and poses,
     * and the camera.
     *
     * Everything is in the frame of the PlayStation (y down), in its units, and steps at 30 frames per second.
     * The placements of the rider and its parts turn rows (a point p goes to p * M), as ff7.exe gives them to
     * the drawing; the turn of the camera is as ff7.exe builds it, and turns columns.
     */
    class SnowboardRide{

        public:

            /** Frames per second of the riding. */
            static const int FRAME_RATE = 30;

            /** Buttons, as the bits of the pad of the PlayStation, which ff7.exe uses. */
            enum Button : uint16_t{
                L2 = 0x1, R2 = 0x2, L1 = 0x4, R1 = 0x8, TRIANGLE = 0x10, CIRCLE = 0x20, CROSS = 0x40,
                SQUARE = 0x80, START = 0x800, UP = 0x1000, RIGHT = 0x2000, DOWN = 0x4000, LEFT = 0x8000
            };

            struct Constants{
#define VGEARS_SNOWBOARD_CONSTANT_MEMBER(name) float name = 0;
                VGEARS_SNOWBOARD_CONSTANTS(VGEARS_SNOWBOARD_CONSTANT_MEMBER)
#undef VGEARS_SNOWBOARD_CONSTANT_MEMBER

                /** @return False if there is no constant with the name. */
                bool Set(const std::string& name, const float value);

                /** Whether all of them have been set. */
                bool IsComplete() const{return set_.size() == Names().size();}

                static const std::vector<std::string>& Names();

                private:

                    std::vector<std::string> set_;
            };

            /** The tables of the riding. */
            struct Tables{
                /** What happens in each region of a block, by kind of block (16 per kind). */
                std::vector<int> regions;
                /** The state a bounce leads to, per state (bounce_stride per state). */
                std::vector<int> bounces;
                /** The sound of the loop of the surface per state, 0 for none. */
                std::vector<int> sounds;
                /** How the camera turns, per state. */
                std::vector<int> camera_modes;
                /** The buttons the scripts wait for. */
                std::vector<int> script_buttons;
                /**
                 * Per state, what the goal of the Gold Saucer makes of it (0x71adcf): -1 nothing, 0 the state
                 * that coasts, 1 the state that stops.
                 */
                std::vector<int> goal_states;
                /** The turn from a rider to its models, by rows. */
                std::array<float, 9> base{};
            };

            /** Where a part of a rider is in a pose: a point p of it is at p * rotation + position. */
            struct Placement{
                Ogre::Matrix3 rotation = Ogre::Matrix3::IDENTITY;
                Ogre::Vector3 position = Ogre::Vector3::ZERO;
            };

            /** A rider: its scripts, its poses, and the five poses the code of the states uses. */
            struct Rider{
                /** Per state, four bytes per instruction (operation and three arguments). */
                std::vector<std::vector<std::array<int, 4>>> scripts;
                /** Per pose, per part. */
                std::vector<std::vector<Placement>> poses;
                std::array<int, 5> state_poses{};
            };

            /**
             * Sets up the ride.
             *
             * @param course The course, which must stay as it is while the ride is used.
             * @param tables The tables.
             * @param constants The constants.
             * @param rider The rider.
             * @param story True for the story, false for the Gold Saucer.
             * @return False if something is missing, and then the ride can't start.
             */
            bool SetUp(
              const SnowboardCourse& course, const Tables& tables, const Constants& constants, const Rider& rider,
              const bool story
            );

            /** Puts the rider at the start, in the start state. */
            void Start(const unsigned int seed = 0);

            /**
             * Goes a frame forward.
             *
             * @param buttons The buttons held, as Button bits.
             */
            void Step(const uint16_t buttons);

            /**
             * The rider runs into an object (0x731669): it goes back where it was at the start of the step, its
             * speed along the ground is multiplied, and it changes to a state.
             *
             * @param state The new state, or a negative number to keep the state.
             * @param keep What the speed along the ground is multiplied by.
             */
            void HitObject(const int state, const float keep);

            /**
             * Sets whether the slope pulls harder (in the Gold Saucer, after a balloon that does it: 0x72ded8).
             */
            void SetBoost(const bool boost){boost_ = boost;}

            /**
             * Whether the story is over: the rider went off the end of the course, and the screen faded to white and
             * then to black (0x71a924, 0x71aa0b). Never in the Gold Saucer.
             */
            bool IsFinished() const{return finished_;}

            /** Whether the rider went off the end of the course of the story (0xdc92b4). */
            bool IsTrackEnd() const{return track_end_;}

            /**
             * The fade of the end of the story, from 0 to 255: white over the picture with that opacity, and then
             * (when {@see IsEndFadeGrey}) the picture covered with that grey, from white to black.
             */
            int GetEndFade() const{return end_fade_;}

            /** Whether the end of the story is in the fade from white to black. */
            bool IsEndFadeGrey() const{return end_grey_;}

            /**
             * Whether the rider has passed the goal of the Gold Saucer. After it, the buttons do nothing, and the
             * rider coasts, turns around and stops (0x71adcf).
             */
            bool IsPastGoal() const{return goal_;}

            /** Whether the rider has stopped after the goal of the Gold Saucer. */
            bool IsStopped() const{return stopped_;}

            /** Changes the state of the rider (as ff7.exe does when it shows the result of a race). */
            void ChangeState(const int state){SetState(state);}

            int GetState() const{return state_;}
            int GetTrack() const{return track_;}
            int GetBlock() const{return block_;}
            int GetCell() const{return cell_;}
            int GetSpeed() const{return speed_;}
            /**
             * The sound that the loop of the surface plays (0x722a64): the one of the state of the rider, and none while
             * it is in the air. It is the number of the sound of ff7.exe, counted from 1, and 0 for none.
             */
            int GetLoopSound() const;
            /** The volume of the loop of the surface: the speed over a power of 2, up to a limit. */
            int GetLoopVolume() const;
            /** @return The sounds that the bounces have made since the last call (0x722935), which are cleared. */
            std::vector<int> TakeSounds(){
                std::vector<int> sounds;
                sounds.swap(sounds_);
                return sounds;
            }
            /** The velocity, in 4096ths of a unit for each frame, as ff7.exe keeps it (y down). */
            Ogre::Vector3 GetVelocity() const{return velocity_;}
            int GetHits() const{return hits_;}
            /** Frames the rider has been in its state. */
            int GetFrames() const{return frames_;}

            /** The frame of the fly-in of the camera at the start (0x719c95); the camera is its own after it ends. */
            int GetIntroFrame() const{return intro_;}

            /** Whether the camera is still flying in. */
            bool IsFlyingIn() const;

            /** Ends the fly-in of the camera at once (START, 0x719c95). */
            void SkipIntro(){if (IsFlyingIn()) intro_ = constants_.intro_length - 1;}
            /** The position in whole units, as ff7.exe takes it for the hits of the objects. */
            std::array<int, 3> GetUnits() const;
            bool IsInAir() const{return air_ > 0;}
            /** Where the rider faces, in radians. */
            float GetHeading() const{return heading_;}
            /** Which way the track goes where the rider is, in units of a turn. */
            int GetTrackHeading() const{return track_heading_;}
            /** Where the rider is across and along the block it is on. */
            int GetLocalX() const{return local_x_;}
            int GetLocalZ() const{return local_z_;}

            /** Where the rider is, in units. */
            Ogre::Vector3 GetPosition() const{return position_ / UNIT;}

            /** The turn of the rider, by rows, and where it is: the world matrix of ff7.exe. */
            Placement GetWorld() const;

            /** Where each part of the rider is in the world, for the pose it is in. */
            std::vector<Placement> GetParts() const;

            /** The camera: the point it looks at and its turn, view = turn * (p - target) + offset (0x71ec16:
             * ff7.exe gives the view the transpose of the turn, 0x67b8f1). */
            Ogre::Vector3 GetCameraTarget() const{return camera_target_;}
            Ogre::Matrix3 GetCameraTurn() const;
            Ogre::Vector3 GetCameraOffset() const;

            /**
             * Retrieves the field of view of the camera, up and down, in degrees (0x71910a), or 0 if the data has none
             * (installed by an older version).
             */
            float GetCameraFov() const{return constants_.camera_fov;}
            /** Where the camera is. */
            Ogre::Vector3 GetCameraPosition() const;

            /** Fixed point of the positions and velocities. */
            static constexpr float UNIT = 4096.0f;

        private:

            /** What the tracking of a step works on (the structure ff7.exe passes to its handlers). */
            struct Tracking{
                int track = 0;
                int block = 0;
                int cell = -1;
                int ground = 0;
                int x = 0;
                int z = 0;
                int local_x = 0;
                int local_z = 0;
            };

            const SnowboardCourse::Block& BlockAt(const int track, const int block) const;
            const SnowboardCourse::Placement& PlacementAt(const int track, const int block) const;
            int BlockFlags(const int track, const int block) const;

            void SetState(const int state);

            void PlayerUpdate();
            void UpdateNormal();
            void MoveHorizontally();
            void Track();
            void Local(Tracking& tracking) const;
            int FindCell(const SnowboardCourse::Block& block, const int x, const int z, int& ground) const;
            int Handle(const int region, Tracking& tracking);
            int NextBlock(Tracking& tracking);
            int EnterTrack(Tracking& tracking);
            void Accept(const Tracking& tracking, const bool block, const bool track);
            void Bounce(const int code);
            int Mirror(const int code);
            void PickBounceState(const int angle);
            void UpdateCurve();
            void UpdateCameraTarget();
            void UpdateCamera();
            void UpdateGround();
            void MoveVertically();
            void UpdateTiltTargets();
            void SmoothTilt();

            void RunState();
            void ResetScript();
            void RunScript();
            bool RunOperation(const std::array<int, 4>& operation);
            int PickJump() const;
            void Steer(int turn);
            bool Crashes() const;
            void FollowHeading();
            void Slide();
            void Fall();
            void Riding();
            void Turning(const bool entered, const bool right);
            void Pushing(const bool entered);
            void SideHit(const bool entered);
            void Crash(const bool entered);
            void Tumble(const bool entered);
            void Recovering(const bool entered);
            void Standing(const bool entered);
            void Braking(const bool entered);
            void Coast();

            /** The frames of the story after the goal (0x71a855, 0x71a924, 0x71aa0b). */
            void StepEnd();
            void TurnAround();
            void Falling(const bool entered, const bool right);
            void Starting();

            void StartPose(const int pose, const int frames, const int easing);
            void SetStartPose(const int pose);
            void Blend(const int from, const int to, const float amount);
            void AdvancePose();

            static Ogre::Vector3 Rotate(const Ogre::Vector3& vector, const float angle);

            const SnowboardCourse* course_ = nullptr;
            Tables tables_;
            Constants constants_;
            Rider rider_;
            bool story_ = true;
            bool ready_ = false;
            std::mt19937 random_;

            uint16_t held_ = 0;
            uint16_t pressed_ = 0;
            bool finished_ = false;
            bool track_end_ = false;
            /** The state of the end of the story (0x71a924): the rider flies off the course and the fade comes. */
            bool end_started_ = false;
            bool end_grey_ = false;
            int end_frames_ = 0;
            int end_fade_ = 0;
            bool goal_ = false;
            bool stopped_ = false;

            int track_ = 0;
            int block_ = 0;
            int cell_ = -1;
            int ground_flags_ = 0;
            int local_x_ = 0;
            int local_z_ = 0;
            /** The heading of the track where the rider is, the turn of the block, and the curve in it. */
            int track_heading_ = 0;
            int block_yaw_ = 0;
            int curve_ = 0;

            Ogre::Vector3 position_ = Ogre::Vector3::ZERO;
            Ogre::Vector3 previous_ = Ogre::Vector3::ZERO;
            /** Where the rider was at the start of the step. */
            Ogre::Vector3 step_start_ = Ogre::Vector3::ZERO;
            int step_start_track_ = 0;
            int step_start_block_ = 0;
            int step_start_cell_ = -1;
            bool boost_ = false;
            /** The sounds that the bounces have made, until they are taken. */
            std::vector<int> sounds_;
            Ogre::Vector3 velocity_ = Ogre::Vector3::ZERO;
            Ogre::Vector3 normal_ = Ogre::Vector3::ZERO;
            float ground_ = 0;
            float fall_ = 0;
            int air_ = 0;
            int speed_ = 0;
            float heading_ = 0;
            float lean_ = 0;
            int accel_shift_ = 0;
            int turn_ = 0;
            int turn_count_ = 0;
            int wobble_ = 0;
            int spin_ = 0;
            int fall_time_ = 0;
            int state_ = 0;
            bool entered_ = false;
            int frames_ = 0;
            int intro_ = 0;
            bool frozen_ = false;
            int hits_ = 0;
            float tilt_target_x_ = 0;
            float tilt_target_z_ = 0;
            float tilt_x_ = 0;
            float tilt_z_ = 0;

            float camera_pitch_ = 0;
            float camera_yaw_ = 0;
            Ogre::Vector3 camera_target_ = Ogre::Vector3::ZERO;

            int pc_ = 0;
            int depth_ = 0;
            std::array<int, 4> loop_start_{};
            std::array<int, 4> loop_count_{};
            std::array<bool, 4> armed_{};
            std::array<bool, 4> fired_{};
            std::array<int, 4> event_target_{};
            int branch_ = 0;
            int crash_branch_ = 0;
            int push_frames_ = 0;
            int step_count_ = 0;

            struct PartPose{
                Ogre::Quaternion turn = Ogre::Quaternion::IDENTITY;
                Ogre::Vector3 position = Ogre::Vector3::ZERO;
            };
            std::vector<PartPose> pose_;
            std::vector<PartPose> pose_start_;
            std::vector<PartPose> pose_target_;
            float pose_left_ = 0;
            float pose_frames_ = 0;
            int easing_ = 0;
    };
}
