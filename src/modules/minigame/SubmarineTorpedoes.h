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
#include "modules/minigame/SubmarineEnemies.h"

namespace VGears{

    /**
     * The torpedoes of the ship of the submarine minigame: four launchers that recharge, and sixteen torpedoes that
     * follow the enemy that is locked, the way ff7.exe does it (0x7952c4 fires, 0x7930f7 moves and 0x79268f steers).
     *
     * Positions are in 1/4096 of a unit and angles in 1/4096 of a turn, as for the ship; depth grows downwards.
     */
    class SubmarineTorpedoes{

        public:

            /** The states of a torpedo, with the numbers of the game. */
            enum State{FREE = 1, GUIDED = 2, STRAIGHT = 4, MINE = 8, TIMEOUT = 0x10, HIT = 0x20};

            /** The places that a torpedo remembers for its trail. */
            static const size_t HISTORY = 5;

            struct Torpedo{
                int state = FREE;
                std::array<int, 3> position{};
                int yaw = 0;
                int pitch = 0;
                int roll = 0;
                int speed = 0;
                int timer = 0;
                int target = -1;
                /** Where the target was when it was last seen: a torpedo that lost it goes on to that point. */
                std::array<int, 3> point{};
                /**
                 * The places the torpedo was at, the last first: the game keeps five of them, taken every few frames
                 * (0x79304d), and draws a ribbon through them. At the start they are all the place it was fired from.
                 */
                std::array<std::array<int, 3>, HISTORY> history{};
                /** The frames until the next place is taken. */
                int trail_wait = 0;
            };

            /** What the installer read: the place of the launchers (to the side and up), the recharge and the top speed. */
            struct Settings{
                int side = 0;
                int up = 0;
                int recharge = 0;
                int speed = 0;
                /** The health that a hit takes (0x79343f). */
                int damage = 0x200;
                /** The frames between two places of the trail (0x978ba8). */
                int trail_interval = 16;
            };

            /** The ship of the player, as the target of the shots of the enemies. */
            struct Player{
                std::array<int, 3> position{};
                bool alive = true;
                /** The health that the shots took since it was last cleared. */
                int damage = 0;
            };

            /** What else a frame of flight needs: the mines (true when a place blows one up) and the player. */
            struct Extras{
                std::function<bool(const std::array<int, 3>&)> mines;
                Player* player = nullptr;
            };

            /** The target of a shot of an enemy. */
            static const int PLAYER = -2;

            static const size_t COUNT = 16;
            static const size_t LAUNCHERS = 4;

            void SetUp(const Settings& settings);

            /** Back to the start: all the launchers charged and the torpedoes free. */
            void Clear();

            /**
             * The torpedoes that lost their target or ran out of time (0x7934d1 and 0x793550): each one takes 100 points
             * from the score.
             */
            int Misses() const{return misses_;}

            /**
             * The torpedoes that hit their target (0x79340a) and the ones that blew up a mine (0x79334a) since the last
             * time that they were asked, the numbers that the game plays a sound for.
             */
            int TakeHits(){const int hits = hits_; hits_ = 0; return hits;}
            int TakeMineHits(){const int hits = mine_hits_; mine_hits_ = 0; return hits;}

            /** One frame of the recharge of the launchers (0x78fa7d). */
            void Recharge();

            /**
             * Fires from the first charged launcher at an enemy, the way 0x7952c4 does: it needs a locked enemy, a
             * charged launcher and a free torpedo. The vectors are the right and the up of the ship, 4096 long, and
             * the speed is the one of the ship. Odd launchers are on the left.
             *
             * @return True if a torpedo was fired.
             */
            bool Fire(const std::array<int, 3>& position, const std::array<int, 3>& right, const std::array<int, 3>& up,
              const int yaw, const int pitch, const int roll, const int speed, const int target);

            /**
             * One frame of flight. The floor tells the depth of the floor, in 1/4096 of a unit, under a place; a
             * torpedo that hits an enemy takes health from it.
             */
            void Step(SubmarineEnemies& enemies, const std::function<int(int, int)>& floor, const Extras& extras);

            /** One frame of flight without mines or a player. */
            void Step(SubmarineEnemies& enemies, const std::function<int(int, int)>& floor){Step(enemies, floor, Extras());}

            /**
             * Fires a shot of an enemy at the player (0x783e16 to 0x783fb6): from the place of the enemy, with its
             * angles, and no launcher: it only needs a free torpedo.
             *
             * @return True if there was one.
             */
            bool FireShot(const std::array<int, 3>& position, const int yaw, const int pitch, const int roll, const int speed);

            const std::array<Torpedo, COUNT>& Get() const{return torpedoes_;}

            /** The number of launchers that are charged. */
            int Charged() const;

            /** The frames that a launcher needs to be charged (0 is charged), or 0 if the number is not one of a launcher. */
            int Wait(const size_t launcher) const{return launcher < LAUNCHERS ? waits_[launcher] : 0;}

        private:

            Settings settings_;
            std::array<Torpedo, COUNT> torpedoes_;
            /** The frames that each launcher needs to be charged; 0 is charged. */
            std::array<int, LAUNCHERS> waits_{};
            int misses_ = 0;
            int hits_ = 0;
            int mine_hits_ = 0;
    };
}
