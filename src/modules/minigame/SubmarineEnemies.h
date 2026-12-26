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
                /** False when it has left the area of the game: it stays where it is. */
                bool moving = true;
            };

            /** Sets the points of the stage. */
            void SetNodes(const std::vector<Node>& nodes){nodes_ = nodes;}

            /** Adds an enemy; the position is in cells and the speeds are raw, as in the records of the stage. */
            void Add(const int model, const std::array<int, 3>& cell, const int pitch, const int yaw, const int speed,
              const int target_speed, const int node, const int health);

            void Clear(){enemies_.clear();}

            /** One frame (the game runs at 30 a second). */
            void Step();

            const std::vector<Enemy>& Get() const{return enemies_;}

        private:

            std::vector<Node> nodes_;
            std::vector<Enemy> enemies_;
    };
}
