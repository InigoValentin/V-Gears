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
#include <functional>
#include <vector>

namespace VGears{

    /**
     * The enemy ships of the submarine minigame: each one goes towards a point of the stage and, when it is near, to
     * the next one, the way the game does it (0x782d80 aims, 0x783242 turns, moves and changes the point).
     *
     * Positions are in 1/4096 of a unit (a cell of the map is 64 units), angles in 1/4096 of a turn, and the depth
     * grows downwards, as for the ship of the player.
     */
    class SubmarineEnemies{

        public:

            /** A point of the stage that the enemies go through. */
            struct Node{
                /** In cells (x, depth, z). */
                std::array<int, 3> cell{};
                /** The distance in units at which the enemy goes on to the next point. */
                int radius = 0;
                /** The number of the next point, from 0. */
                int next = 0;
            };

            struct Enemy{
                int model = 0;
                std::array<int, 3> position{};
                int pitch = 0;
                int yaw = 0;
                int speed = 0;
                int target_speed = 0;
                int node = 0;
                int health = 0;
                /** The health without the stop at zero: the game lets it go under (0x79343f), and the score uses it. */
                int raw_health = 0;
                /** False when it has left the area of the game: it stays where it is. */
                bool moving = true;
                /** The distance to the ship in units, and if it is near enough to be locked (0x783b11, 0x7841c9). */
                int distance = 0;
                bool in_range = false;
                /** True when it is in front of the ship, within the cone of the lock (the flag 4 of 0x34, 0x783c8e). */
                bool in_front = true;
                /** What the sonar made of it (Lock) and the frames that it stays so (0x38 and 0x3c of its record). */
                int lock = 0;
                int lock_timer = 0;
                /** True when its health ran out: nothing can lock it, it doesn't move or shoot any more. */
                bool destroyed = false;
                /**
                 * After its health ran out it sinks to the floor, tilting its nose down and rolling over (0x783666 to
                 * 0x78379a), and it is gone when it reaches it. The roll is in 1/4096 of a turn, and the direction is
                 * the last one that it moved in, in 1/4096.
                 */
                bool sinking = false;
                bool gone = false;
                int roll = 0;
                std::array<int, 3> direction{};
                /** The frames that each of its four launchers needs to be charged (0 is charged). */
                std::array<int, 4> waits{};
            };

            /**
             * The states of an enemy for the sonar and the lock, with the numbers of the game (0x7841c6 to 0x7843b8
             * and 0x7844a8): the pulse reaches it (PING) and passes on (FADING); a second pulse in time makes it
             * LOCKABLE, and the nearest of those is LOCKED.
             */
            enum Lock{NONE = 0, PING = 0x100, FADING = 0x200, LOCKABLE = 0x400, LOCKED = 0x800};

            /**
             * The sonar: a pulse that grows from the ship by a speed each frame until its radius is the range plus
             * the window, and starts again (0x7743ef, 0x7908a4). An enemy is hit when the radius is at most the
             * window beyond its distance. In units; the numbers come from the table of the camera of the game.
             */
            void SetSonar(const int range, const int window, const int speed){
                range_ = range;
                window_ = window;
                speed_ = speed;
            }

            /** The frames that a launcher of an enemy needs to charge, and how far its shots go, in units. */
            void SetLaunchers(const int recharge, const int reach){
                recharge_ = recharge;
                reach_ = reach;
            }

            /**
             * The cones, as the cosines of the angles in 1/4096: the one in front of the ship in which an enemy can be
             * locked (0x9786d8, 2560 which is 51 degrees) and the one of the heading of an enemy in which it shoots at the
             * ship (0x9786dc, 2896 which is 45 degrees). Without the first, every enemy is in front.
             */
            void SetCones(const int front, const int aim){
                front_cone_ = front;
                aim_cone_ = aim;
            }

            /**
             * Tells if an enemy wants to shoot (0x783d40 to 0x783e1d): the sonar has shown it, it is within the
             * reach, it looks at the ship within 45 degrees and one of its launchers is charged. Doesn't charge or
             * spend anything.
             */
            bool Shoots(const size_t enemy, const std::array<int, 3>& ship) const;

            /** An enemy fired: its first charged launcher needs to charge again. */
            void Fired(const size_t enemy);

            /** Sets the points of the stage. */
            void SetNodes(const std::vector<Node>& nodes){nodes_ = nodes;}

            /** Adds an enemy; the position is in cells and the speeds are raw, as in the records of the stage. */
            void Add(const int model, const std::array<int, 3>& cell, const int pitch, const int yaw, const int speed,
              const int target_speed, const int node, const int health);

            void Clear(){
                enemies_.clear();
                total_health_ = 0;
            }

            /**
             * One frame of the movement (the game runs at 30 a second). The floor gives the depth in 1/4096 of a unit
             * under a point (x, z), where the enemies that are sinking stop; without it they sink for ever.
             */
            void Step(const std::function<int(int, int)>& floor = nullptr);

            /**
             * One frame of the sonar and the lock, with the position of the ship (1/4096 of a unit) and the direction
             * that it looks in (1/4096, the length is 4096), which says which enemies are in front of it. Without the
             * direction, all of them are.
             */
            void Sonar(const std::array<int, 3>& ship, const std::array<int, 3>* front = nullptr);

            /** Takes health from an enemy (a torpedo takes 0x200); it is destroyed when it has none. */
            void Damage(const size_t enemy, const int amount);

            /**
             * The conditions of a mission that is won (0x774a82 and 0x774a6f): every enemy is destroyed (sunk or
             * sinking), or, in the story, the first one is (the big ship of the stage, the first record of it).
             */
            bool AllDown() const;
            bool FirstDown() const;

            /** The enemies of the stage, and how many of them are destroyed (sunk or sinking): the numbers of TARGET. */
            int Count() const{return static_cast<int>(enemies_.size());}
            int CountDown() const;

            /**
             * The parts of the score (0x789485): the health that all the enemies had at the start, and the health that
             * the ones that have not sunk to the floor have now (a sunk one has none).
             */
            int TotalHealth() const{return total_health_;}
            int RemainingHealth() const;

            /** The enemy that is locked, or -1. */
            int Locked() const;

            /** The radius of the pulse in units, and if there is one. */
            int PulseRadius() const{return radius_;}

            /** The pulses that started since the last time that it was asked: the game plays a sound for each (0x774424). */
            int TakePulses(){const int pulses = pulses_; pulses_ = 0; return pulses;}

            /** How far the sonar reaches, and how far behind its pulse things stay shown, in units. */
            int Range() const{return range_;}
            int Window() const{return window_;}

            const std::vector<Enemy>& Get() const{return enemies_;}

        private:

            std::vector<Node> nodes_;
            std::vector<Enemy> enemies_;
            int range_ = 0;
            int window_ = 0;
            int speed_ = 0;
            int total_health_ = 0;
            int radius_ = 0;
            int pulses_ = 0;
            int recharge_ = 0;
            int reach_ = 0;
            int front_cone_ = 0;
            int aim_cone_ = 2896;
    };
}
