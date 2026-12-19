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
#include <random>
#include <vector>

namespace VGears{

    /**
     * The movement of the racers of the chocobo race, without graphics.
     *
     * It follows the code of ff7.exe that moves the six chocobos (one update for each racer on each tick of 30
     * ticks per second). The racers run along the guides of the track; each has a lateral position, from 0 (the
     * right side of the track) to 256 (the left side), and a speed that depends on its stats, its stamina and the
     * map of the track. The speeds are in 4096ths of a unit per 64 ticks, headings in 4096ths of a turn. The
     * numbers that the installer reads from the executable are given in the Config.
     */
    class ChocoboRace{

        public:

            static const int RACERS = 6;
            static const int TICKS_PER_SECOND = 30;

            /** A cross section of the track. */
            struct Guide{
                std::array<int, 3> left{};
                std::array<int, 3> right{};
                /** What happens when a racer passes this guide (0 for nothing). */
                int event = 0;
                /** The terrain of the place: the racers with the same terrain bits as this are slowed down. */
                int terrain_mask = 0;
                /** For each skill level, the lane that the computer racers prefer (0 to 255). */
                std::array<uint8_t, 4> lane{};
                /** For each skill level, the change of the speed in this place, in 1024ths. */
                std::array<int8_t, 4> speed_change{};
            };

            /** The stats of the computer racers of a class: the dash and the run speed, base and random range. */
            struct ClassStats{
                int dash_base = 0;
                int dash_range = 1;
                int run_base = 0;
                int run_range = 1;
            };

            /** What the installer takes from the data and the executable. */
            struct Config{
                std::vector<Guide> guides;
                std::vector<ClassStats> classes;
                /** The place of the track, in guides, where the racers are not slowed down by their rank. */
                int sprint_guide = 0;
                /** The class of the opponents. */
                int race_class = 0;
            };

            /** The stats of the chocobo of the player. */
            struct PlayerStats{
                int dash_speed = 3000;
                int run_speed = 2200;
                int response = 50;
                int handling = 50;
                int cunning = 50;
                int type = 0;
                int terrain = 0;
                /** The colour of the chocobo: 0 yellow, 1 green, 2 blue, 3 black, 4 gold. */
                int colour = 0;
                int stamina = 3200;
            };

            /** The buttons of the player. */
            struct Input{
                bool left = false;
                bool right = false;
                bool accelerate = false;
                bool brake = false;
                bool turbo = false;
            };

            struct Racer{
                /** The guide the racer has passed last, and the next one. */
                int guide = 0;
                int next = 1;
                /** The position, in units. */
                std::array<int, 3> position{};
                /** The heading and the heading it turns to. */
                int heading = 0;
                int target_heading = 0;
                std::array<int, 2> accumulator{};
                int forward_speed = 0;
                int speed = 0;
                int target_speed = 0;
                int max_speed = 0;
                int dash_speed = 0;
                int response = 0;
                int handling = 0;
                int cunning = 0;
                int level = 0;
                int steer = 0;
                int type = 0;
                int ai_style = 0;
                /** The type of the racer that gives the tint of its model, 0 to 3 (random). */
                int colour = 0;
                /** The colour of the chocobo of the player (see PlayerStats::colour); -1 for the others. */
                int body = -1;
                int terrain = 0;
                int stamina = 0;
                int max_stamina = 0;
                int command = 0;
                int turbo_timer = 0;
                int lateral = 128;
                /** Ticks until the racer can make the sound of a bump again, below 0 when it can. */
                int bump_timer = -1;
                /** How many bumps with other racers made a sound. */
                int bumps = 0;
                int place = 0;
                bool finished = false;
                bool tired = false;
                bool human = false;
            };

            ChocoboRace(const Config& config, const uint32_t seed);

            /** Sets the racer of the player (index 0) with its stats. */
            void SetPlayer(const PlayerStats& stats);

            /** Moves every racer one tick. */
            void Tick(const Input& input);

            const Racer& GetRacer(const int index) const{return racers_[index];}
            int Ticks() const{return ticks_;}
            bool HasPlayer() const{return has_player_;}
            /** The place of a racer from 1, or 0 if it didn't finish yet. */
            int Place(const int index) const{return racers_[index].finished ? racers_[index].place : 0;}
            /** True when the player has finished. */
            bool PlayerFinished() const{return has_player_ && racers_[0].finished;}
            /** True when all the racers have finished. */
            bool AllFinished() const;
            /** The position of a point of the track at a lateral position, as the race has it. */
            std::array<int, 3> TrackPoint(const int guide, const int lateral) const;

            /** @return The number of guides of the track. */
            int GuideCount() const{return static_cast<int>(config_.guides.size());}
            /** The rank of each racer now, 1 for the first. */
            std::array<int, RACERS> Ranks() const;

        private:

            int Random(){return static_cast<int>(random_() >> 1 & 0x7fff);}
            void SetAi(Racer& racer, const int index);
            void Update(const int index, const Input& input);
            void Move(Racer& racer);
            void Collide(const int index);
            int Wrap(const int guide) const;

            Config config_;
            std::mt19937 random_;
            std::array<Racer, RACERS> racers_;
            bool has_player_ = false;
            int ticks_ = 0;
            int finished_count_ = 0;
    };
}
