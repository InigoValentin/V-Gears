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
#include <string>
#include <vector>
#include <Ogre.h>
#include "modules/minigame/SnowboardRide.h"

namespace VGears{

    /**
     * The objects of a course of the snowboard minigame (balloons, trees, flags, snowmen...), which the installer
     * takes from ff7.exe (game/minigame/snowboard/snowboard_objects.lua): where they are, what happens to the
     * rider who runs into them (0x731669 in the Gold Saucer, 0x73690a in the story), the balloons that the rider
     * takes, with their points, and the objects that go away once the rider has left their block.
     *
     * Everything is in the units of the PlayStation, with y down, as in SnowboardRide. Some objects move: see Move.
     * They tip over or fly off when hit, and some move by themselves, as recorded tracks.
     */
    class SnowboardCourseObjects{

        public:

            /** What the balloons do that don't give points. */
            enum Special{NONE, TIME_ATTACK, BOOST};

            /** What a reaction does: the object takes the hit alone, a crash by speed, a slow crash. */
            static const int ALONE = 0xff;
            static const int CRASH = 0x80;
            static const int SLOW_CRASH = 0x81;

            /**
             * What an object does frame by frame (see SnowboardObjects::Track): the change of its angles (4096ths of
             * a turn) and of its position (4096ths of a unit) from where it was when it began, the radius it is hit
             * with, whether it goes with the rider's block and whether it is drawn; and, for the objects that are
             * hit hard, what each unit of the velocity of the rider adds to the position.
             */
            struct Piece;

            struct Track{
                std::vector<int> angles;
                std::vector<int> position;
                std::vector<int> radius;
                std::vector<int> follows;
                std::vector<int> visible;
                std::vector<float> by_x;
                std::vector<float> by_z;
                /** The two models each frame, if they change. */
                std::vector<int> models;
                /** The sounds it makes: the frame and the number of each. */
                std::vector<int> sounds;
                /** The objects it makes (the pieces it breaks into). */
                std::vector<Piece> pieces;

                size_t Frames() const{return radius.size();}
            };

            /** An object made by a track, in its frame spawn, with its own track (see SnowboardObjects::Piece). */
            struct Piece{
                int spawn = 0;
                std::array<int, 2> models{};
                std::array<int, 3> angles{};
                std::array<int, 3> offset{};
                Track track;
            };

            /** How a kind of object moves by itself, when it is hit softly and when it is hit hard. */
            struct Motion{
                int period = 0;
                Track idle;
                Track soft;
                Track hard;
                Track hard_back;
                /** What it does when the rider comes closer than near_base + near_speed * speed (units). */
                Track near_track;
                float near_base = 0;
                float near_speed = 0;
            };

            struct Object{
                /** Its block, counted over all the tracks. */
                int block = 0;
                /** Whether it stays when the rider leaves its block (only in the Gold Saucer). */
                bool persistent = false;
                std::array<int, 2> models{};
                /** Where the rider hits it, in whole units. */
                std::array<int, 3> place{};
                /** Where it is made (4096ths of a unit), and the angles of its turn (4096ths of a turn). */
                std::array<int, 3> origin{};
                std::array<int, 3> angles{};
                /** Its motion in the motions, -1 if it has none. */
                int motion = -1;
                /** For a piece: the object that makes it, the track that makes it (1 soft, 2 hard, 3 near, 4 hard when going back) and its number. */
                int parent = -1;
                int variant = 0;
                int piece = 0;
                int radius = 0;
                int above = 0;
                int below = 0;
                /** The new state of the rider by speed (slow, fast) and height (low, high). */
                std::array<int, 4> reactions{};
                /** The code that moves it in ff7.exe. */
                uint32_t kind = 0;
                bool hidden = false;
                /** The count of the frames of its animation when it is made. */
                int counter = 0;
                /** For the balloons, their colour in the tints. */
                int tint = 0;
                /** Whether ff7.exe makes it in the time attack. */
                bool time_attack = false;
                /** Points for taking it, for the balloons. */
                int points = 0;
                /** The sound it makes when it is taken. */
                int sound = 0;
                Special special = NONE;
                /** Whether it is drawn, and where: a point p of its models is at p * rotation + position. */
                bool drawn = false;
                Ogre::Matrix3 rotation = Ogre::Matrix3::IDENTITY;
                Ogre::Vector3 position = Ogre::Vector3::ZERO;
            };

            /**
             * How the balloons move: each step, the count of their animation goes on; the frame is
             * (count >> frame_shift) & frame_mask, added to the first model and to the first texture, and they go up
             * and down by twice the sine of count << bob_shift, in 4096ths of a turn and of a unit. Their tint
             * colours their texture.
             */
            struct Balloons{
                uint32_t kind = 0;
                int first_model = 0;
                int frame_shift = 0;
                int frame_mask = 0;
                int bob_shift = 0;
                /** The materials of the frames, from the one of the models; none if they don't change. */
                std::vector<std::string> textures;
                /** The colours of the tints: alpha, red, green and blue bytes from the highest. */
                std::vector<uint32_t> tints;
            };

            struct Rules{
                int recover_frames = 0;
                int reach = 0;
                int fast_speed = 0;
                int crash_speed = 0;
                float slow_crash_factor = 0;
                float story_side_factor = 0;
                float gold_saucer_side_factor = 0;
            };

            void Clear();

            void SetRules(const Rules& rules){rules_ = rules;}

            /** Sets the first block of each track, counted over all the tracks. */
            void SetTrackStarts(const std::vector<int>& starts){track_starts_ = starts;}

            void Add(const Object& object){objects_.push_back(object);}

            void SetBalloons(const Balloons& balloons){balloons_ = balloons;}

            void SetMotions(const std::vector<Motion>& motions){motions_ = motions;}

            /** Adds the pieces that the tracks of the objects make, once all the objects and motions are set. */
            void MakePieces();

            /** @return All the models an object may have, the ones it is made with and the ones its tracks give it. */
            std::vector<int> GetAllModels(const size_t object) const;

            /** @return The two models an object has now. */
            std::array<int, 2> GetModels(const size_t object) const{return live_[object].models;}

            /**
             * Sets the gates of the Gold Saucer: the time of a course starts when the rider reaches its gate and
             * the time isn't running (0x72e8d9 and the others).
             *
             * @param gates The course (from 1) that each block starts, by block counted over all the tracks.
             */
            void SetGates(const std::map<int, int>& gates){gates_ = gates;}

            /**
             * @param block A block, counted over all the tracks.
             * @return The course whose time the block starts, 0 for none.
             */
            int GetGate(const int block) const{
                const auto gate = gates_.find(block);
                return gate == gates_.end() ? 0 : gate->second;
            }

            const Balloons& GetBalloons() const{return balloons_;}

            /** @return Whether an object is a balloon. */
            bool IsBalloon(const size_t object) const{
                return balloons_.kind != 0 && objects_[object].kind == balloons_.kind;
            }

            /** @return The frame of the animation of a balloon. */
            int GetFrame(const size_t object) const{return frames_[object];}

            /** @return How far a balloon has gone down (y down) from where it was made, in units. */
            float GetRise(const size_t object) const{return rises_[object] / 4096.0f;}

            const std::vector<Object>& GetObjects() const{return objects_;}

            /**
             * Starts a race: every object is there again.
             *
             * @param story True for the story, false for the Gold Saucer.
             */
            void Start(const bool story);

            /**
             * Runs after a step of the ride: the objects behind the rider go away, the balloons hit in the step
             * before are taken, and the rider runs into the objects of its block.
             *
             * @param ride The ride.
             * @param last_made The last block whose objects ff7.exe has made (it makes the objects of the blocks
             * it draws), counted over all the tracks.
             */
            void Step(SnowboardRide& ride, const int last_made);

            /** @return Whether an object is drawn now (the ones that go away blink). */
            bool IsVisible(const size_t object) const{return live_[object].visible;}

            /** @return Whether an object has moved from where it was made. */
            bool HasMoved(const size_t object) const{return live_[object].moved;}

            /** @return The turn of an object that has moved, by rows as the recorded rotation of the object. */
            Ogre::Matrix3 GetRotation(const size_t object) const;

            /** @return Where an object that has moved is drawn (as the recorded position of the object). */
            Ogre::Vector3 GetPosition(const size_t object) const;

            /** @return The sounds made since the last call, which are cleared. */
            std::vector<int> TakeSounds(){
                std::vector<int> sounds;
                sounds.swap(sounds_);
                return sounds;
            }

            /** @return Whether an object is there. */
            bool IsThere(const size_t object) const{return there_[object];}

            /** @return The points of the balloons taken. */
            int GetPoints() const{return points_;}

            /** @return Whether a balloon has started the time attack. */
            bool IsTimeAttack() const{return time_attack_;}

            /** @return The block of the ride, counted over all the tracks, or -1. */
            int GlobalBlock(const int track, const int block) const;

        private:

            void Hit(SnowboardRide& ride, const Object& object, const bool high);

            /** What an object that moves does in a step (the code that ff7.exe runs for it). */
            void Move(const size_t object, const int current, const SnowboardRide& ride);

            /** The track a variant of the track of an object is (1 soft, 2 hard, 3 near, 4 hard going back). */
            const Track& VariantTrack(const Motion& motion, const int variant) const;

            /** Makes the pieces of the track of an object that are made by the frame. */
            void Spawn(const size_t object, const int variant, const int frame, const bool all);

            /** Plays a frame of a piece. */
            void MovePiece(const size_t index, const int current);

            /** What an object has now. */
            struct Live{
                int block = 0;
                int radius = 0;
                std::array<int, 3> angles{};
                std::array<int, 3> position{};
                std::array<int, 3> base_angles{};
                std::array<int, 3> base_position{};
                bool visible = true;
                bool moved = false;
                bool hard = false;
                bool back = false;
                float velocity_x = 0;
                float velocity_z = 0;
                /** The track it is on: 0 none (it may move by itself), 1 soft, 2 hard, 3 near. */
                int track = 0;
                int frame = 0;
                int idle_frame = 0;
                std::array<int, 2> models{};
                /** For a piece: whether it has been made. */
                bool armed = false;
            };


            /** Moves a balloon (0x72ded8, 0x7326c3). */
            void Animate(const size_t object);

            Rules rules_;
            Balloons balloons_;
            std::vector<int> track_starts_;
            std::map<int, int> gates_;
            std::vector<int> counters_;
            std::vector<int> frames_;
            std::vector<int> rises_;
            std::vector<Object> objects_;
            std::vector<bool> there_;
            std::vector<bool> hit_;
            std::vector<int> sounds_;
            /** The pieces of each object, among the objects. */
            std::vector<std::vector<size_t>> pieces_;
            std::vector<Live> live_;
            std::vector<Motion> motions_;
            bool story_ = true;
            int points_ = 0;
            bool time_attack_ = false;
    };
}
