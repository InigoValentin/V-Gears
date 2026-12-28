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

#include <algorithm>
#include <array>
#include <random>
#include <set>
#include <string>
#include <vector>

/** The numbers of the rules, which the installer takes from ff7.exe (installer/formats/HighwayExe). */
#define VGEARS_HIGHWAY_RULES(X) \
    X(road_speed) X(health_full) X(first_spawn_frame) X(spawn_chance) X(spawn_x_left) \
    X(spawn_x_middle) X(spawn_x_right) X(spawn_z) X(enemy_health_0) X(enemy_health_1) \
    X(enemy_health_2) X(player_start_z) X(player_max_z) X(player_min_z) X(player_first) \
    X(player_second) X(player_first_radius) X(player_second_radius) X(tilt_step) X(tilt_return) \
    X(truck_start_z) X(truck_max_z) X(truck_min_z) X(truck_burst_chance) X(truck_push) \
    X(truck_first) X(truck_second) X(truck_first_radius) X(truck_second_radius) \
    X(truck_burst_frames) X(enemy_max_z) X(enemy_min_z) X(enemy_first) X(enemy_second) \
    X(enemy_first_radius) X(enemy_second_radius) X(ball_start_x) X(ball_start_z) X(ball_max_z) \
    X(ball_min_z) X(ball_first) X(ball_second) X(ball_first_radius) X(ball_second_radius) \
    X(ball_chance) X(ball_push) X(ball_frames) X(ball_margin) X(road_margin) X(tilt_max) \
    X(player_push) X(friction_shift) X(friction_divisor) X(lean_dead) X(lean_return) X(lean_max) \
    X(lean_widening_shift) X(swing_frames) X(right_hit_before) X(right_hit_after) X(left_hit_after) \
    X(left_hit_before) X(sword_reach) X(right_angle_below) X(right_angle_above) X(left_angle_above) \
    X(left_angle_below) X(sword_damage) X(tilt_dead) X(tilt_shift) X(lean_shift) X(lean_center) \
    X(lean_first_frame) X(lean_last_frame) X(bump_speed) X(falling_damage) X(damage_cloud) \
    X(bump_damage) X(ball_damage) X(score_enemy) X(dying_frames) X(hit_frames) X(score_truck_hit) \
    X(damage_truck) X(corner_0) X(corner_1) X(corner_2) X(corner_3) X(fall_acceleration) \
    X(leaving_speed) X(leaving_z) X(enemy_speed_0) X(flee_distance) X(flee_speed) X(return_speed) \
    X(enemy_speed_1) X(enemy_speed_2) X(swerve_chance) X(swerve_frames) X(swerve_angle) X(road_edge) \
    X(barrier_height) X(rider_ahead) X(segment_length) X(road_drawn) X(road_end_tile) \
    X(eye_height) X(target_height) X(lateral_times) X(lateral_over) X(lift_distance) \
    X(rear_z) X(roadside_x) X(roadside_height) X(roadside_far) X(roadside_near) \
    X(intro_path) X(intro_speed) X(hit_path) X(hit_speed) X(story_camera_path) \
    X(story_camera_speed) X(story_cloud_path) X(story_truck_path) X(story_ball_path) \
    X(story_cloud_x) X(story_cloud_z) X(story_truck_x) X(story_truck_z) \
    X(story_ball_x) X(story_ball_z) X(story_brake_after) X(story_brake) \
    X(story_frames) X(arcade_camera_path) X(arcade_camera_speed) \
    X(arcade_brake_after) X(arcade_brake) X(arcade_jump_frame) X(arcade_cloud_back) \
    X(arcade_truck_forward) X(arcade_frames) X(arcade_cloud_pose) \
    X(arcade_truck_pose) X(story_cloud_pose) X(story_truck_pose) \
    X(cloud_pose_length) X(truck_pose_length) X(cloud_pose_animation) \
    X(truck_pose_animation) X(drift_x) X(drift_z) X(steer_min) X(steer_max) \
    X(sound_motor_ball) X(sound_brake) X(sound_defeat) X(story_brake_sound) \
    X(sound_bike_loop) X(sound_enemy_loop) X(sound_distance_max) X(sound_silence_arcade) \
    X(sound_silence_story) X(sound_fade_arcade) X(sound_fade_story) X(sound_fade_time) \
    X(sound_swing) X(sound_swing_lock) X(sound_hit) X(sound_hit_lock) X(sound_collision) \
    X(sound_collision_lock) X(sound_collision_volume) X(sound_defeat_lock) X(sound_pop) \
    X(sound_pop_chance) X(sound_pop_wait) \
    X(road_prebuilt)

namespace VGears{

    /**
     * The rules of the motorbike chase, without anything that draws it or reads the keyboard.
     *
     * Cloud rides his bike around the truck of the party and keeps the soldiers on bikes away from it with
     * his sword. Positions are in the units of ff7.exe, in a plane that moves with the road: x to the
     * right of its middle, z forward.
     *
     * The rules follow ff7.exe: spawns (0x653630, 0x6536ce), movement (0x65399d), steering of the enemies
     * (0x656350), the Motor Ball (0x65416f), the sword (0x65456d), damage (0x6560f0, 0x656280, 0x651314)
     * and collisions (0x655a0e, 0x655e31). Their numbers are not here: they come from the installed data
     * (see Rules). The shape of the road changes nothing of the rules, see HighwayRoad.
     */
    class HighwayGame{

        public:

            /** Updates per second: the limit that the FFNx driver sets, ff7.exe has none for the chase. */
            static const int FRAME_RATE = 30;

            /** Characters with health: Cloud, Barret, Tifa, Aerith and Red XIII (character IDs 0 to 4). */
            static const int CHARACTER_COUNT = 5;
            /** Enemies there can be at once. */
            static const int ENEMY_SLOTS = 3;
            static const int ENEMY_KINDS = 3;

            /**
             * The numbers of the rules, as ff7.exe has them: positions of things and speeds in 256ths of a
             * unit, angles in 4096ths of a turn.
             */
            struct Rules{
#define VGEARS_HIGHWAY_RULE_MEMBER(name) int name = 0;
                VGEARS_HIGHWAY_RULES(VGEARS_HIGHWAY_RULE_MEMBER)
#undef VGEARS_HIGHWAY_RULE_MEMBER

                /**
                 * Sets a rule by its name.
                 *
                 * @return False if there is no rule of that name.
                 */
                bool Set(const std::string& rule, const int value);

                /** Whether all the rules have been set. */
                bool IsComplete() const;

                /** The names of all the rules. */
                static const std::vector<std::string>& Names();

                private:
                    std::set<std::string> set_;
            };

            /** What the game data says of one version of the chase. */
            struct Course{
                /** Units of road it lasts. */
                int duration = 0;
                /** Units of road after which no more enemies come and those there are leave. */
                int enemies_leave = 0;
                /** Units of road after which the Motor Ball shows up, 0 if it never does. */
                int motor_ball = 0;
                /** Width of the road. */
                int road_width = 0;
                /**
                 * Units of road after which the ending starts. With 0 there is none, and the chase ends after
                 * its duration.
                 */
                int ending = 0;
                /** Units of road after which Cloud is taken to a side of the road, 0 if he never is. */
                int steer = 0;
                /** Whether it is the arcade version, whose ending is its own. */
                bool arcade = false;
                /** The recorded paths of ff7.exe, numbered from 0: three numbers (x, y and z) per frame. */
                std::vector<std::vector<int>> paths;
            };

            /** What happened in the last step. */
            struct Events{
                bool ending_started = false;
                bool ball_appeared = false;
                bool enemy_defeated = false;
                /** An enemy was defeated while others were left, which the camera shows. */
                bool enemy_defeated_among_others = false;
                bool braked = false;
                /** The brakes of the ending stop sounding. */
                bool silenced = false;
                /** The sounds of the ending start to fade out. */
                bool faded = false;
                /** The sword is in the part of the swing that hits. */
                bool swing_window = false;
                /** The sword reached an enemy. */
                bool sword_hit = false;
                /** Cloud or the truck ran into an enemy or the Motor Ball. */
                bool collided = false;
            };

            /** Buttons held during a frame. */
            struct Controls{
                bool left = false;
                bool right = false;
                bool forward = false;
                bool back = false;
                bool slash_left = false;
                bool slash_right = false;
            };

            /** Something that rides on the road. */
            struct Body{
                float x = 0;
                float z = 0;
                float speed_x = 0;
                float speed_z = 0;
            };

            enum EnemyState{RIDING, HIT, DYING};

            struct Enemy : public Body{
                int id = 0;
                /** Place it takes, from 0 to ENEMY_SLOTS - 1. */
                int slot = 0;
                /** 0 keeps away from the sword, 1 is the toughest, 2 goes for Cloud at times. */
                int kind = 0;
                int health = 0;
                EnemyState state = RIDING;
                /** Frames left of the current state, if it isn't riding. */
                int timer = 0;
                /** Speed at which a dying one drops back. */
                float fall_speed = 0;
                /** Frames left going for Cloud. */
                int chase_timer = 0;
                /** Where it is steering to, in radians from the right of the road towards the front. */
                float heading = 0;
                bool leaving = false;
            };

            /**
             * Starts a game.
             *
             * @param[in] rules The numbers of the rules, all of them.
             * @param[in] course What the game data says of the chase.
             * @param[in] seed Seed of the random numbers.
             */
            void Start(const Rules& rules, const Course& course, const unsigned int seed = 1);

            /** Advances the game one frame. Does nothing once it has ended. */
            void Step(const Controls& controls);

            /** Whether enemies come by themselves, which they do unless this is called. */
            void SetRandomSpawns(const bool enabled){random_spawns_ = enabled;}

            /**
             * Puts an enemy on the road.
             *
             * @param[in] slot A free place, from 0 to ENEMY_SLOTS - 1.
             * @param[in] kind Kind of enemy, from 0 to ENEMY_KINDS - 1.
             * @param[in] x Position across the road.
             * @param[in] z Position along the road.
             * @return False if the place is taken.
             */
            bool AddEnemy(const int slot, const int kind, const float x, const float z);

            bool IsFinished() const{
                return course_.ending > 0 ? ending_over_ : GetDistance() >= course_.duration;
            }
            /** Units of road gone by. */
            int GetDistance() const{return static_cast<int>(travelled_ / 256);}
            bool IsEnding() const{return ending_;}
            /** Game units the road advances each frame, which in the ending slows down to a stop. */
            int GetSpeed() const{return speed_;}
            const Events& GetEvents() const{return events_;}
            /** The frame of the animation of Cloud posing, or -1 if he doesn't. */
            int GetCloudPose() const{
                return cloud_pose_ == 0 ? -1 : std::max(0, rules_.cloud_pose_length - cloud_pose_);
            }
            /** The frame of the animation of the passengers of the truck posing, or -1 if they don't. */
            int GetTruckPose() const{
                return truck_pose_ == 0 ? -1 : std::max(0, rules_.truck_pose_length - truck_pose_);
            }
            /** Units of road gone by during an ending. */
            static int EndingLength(const Rules& rules, const bool arcade);
            int GetFrame() const{return frame_;}
            /** Game units of road gone by. */
            float GetRoadPosition() const{return static_cast<float>(travelled_);}
            int GetDuration() const{return course_.duration;}
            int GetScore() const{return score_;}
            int GetHealth(const int character) const;
            /** The farthest from the middle of the road anything gets. */
            float GetRoadLimit() const{return course_.road_width / 2.0f - rules_.road_margin;}
            const Body& GetPlayer() const{return player_;}
            const Body& GetTruck() const{return truck_;}
            /** The Motor Ball, or null while it hasn't shown up. */
            const Body* GetMotorBall() const{return ball_active_ ? &ball_ : nullptr;}
            /**
             * The frame of the animation of Cloud steering, from lean_first_frame to lean_last_frame, or -1
             * if he rides upright or is swinging.
             */
            int GetLeanFrame() const;
            /** Side of the swing being done: -1 left, 1 right, 0 none. */
            int GetSwingSide() const{return swing_ > 0 ? -1 : (swing_ < 0 ? 1 : 0);}
            /** How much of the swing is done, from 0 to 1. */
            float GetSwingProgress() const{
                if (rules_.swing_frames == 0) return 0;
                return 1.0f - static_cast<float>(swing_ < 0 ? -swing_ : swing_) / rules_.swing_frames;
            }
            const std::vector<Enemy>& GetEnemies() const{return enemies_;}
            const Rules& GetRules() const{return rules_;}

        private:

            /** A body following a recorded path in the ending. */
            struct Scripted{
                int path = -1;
                int frame = 0;
                float x = 0;
                float z = 0;
            };

            void StartEnding();
            void UpdateEnding();
            /** Moves a body along its path. @return True in the frame the path ends. */
            bool Follow(Scripted& script, Body& body);
            void Spawn();
            void MovePlayer(const Controls& controls);
            void MoveTruck();
            void MoveBall();
            void SteerEnemy(Enemy& enemy);
            void UpdateSword();
            void UpdateEnemyStates();
            void KeepOnRoad();
            void Collide();
            void HitEnemy(Enemy& enemy, const int amount);
            void HitTruck(const float angle);
            void Damage(const int character, const int amount);
            /** A random number from 0 to limit - 1. */
            int Random(const int limit){return static_cast<int>(random_() % limit);}

            Rules rules_;
            Course course_;
            Body player_;
            Body truck_;
            Body ball_;
            bool ball_active_ = false;
            int ball_timer_ = 0;
            float ball_heading_ = 0;
            /** How fast Cloud is tipping to a side, in the units of ff7.exe. */
            int tilt_ = 0;
            std::vector<Enemy> enemies_;
            std::array<int, CHARACTER_COUNT> health_{};
            std::mt19937 random_;
            bool random_spawns_ = true;
            int next_id_ = 0;
            int frame_ = 0;
            /** Game units of road gone by. */
            long long travelled_ = 0;
            int speed_ = 0;
            Events events_;
            bool ending_ = false;
            bool ending_over_ = false;
            int ending_frame_ = 0;
            int cloud_pose_ = 0;
            int truck_pose_ = 0;
            Scripted player_script_;
            Scripted truck_script_;
            Scripted ball_script_;
            int score_ = 0;
            /** Frames left of the swing: positive to the left, negative to the right. */
            int swing_ = 0;
            /** How much Cloud leans into his steering, which widens him. */
            float lean_ = 0;
            int truck_timer_ = 0;
            float truck_heading_ = 0;
    };
}
