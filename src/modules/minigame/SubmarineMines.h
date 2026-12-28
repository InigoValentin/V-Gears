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
#include <functional>
#include <vector>

namespace VGears{

    /**
     * The mines of the submarine minigame. The game puts them in cells of the sea at random when a stage starts
     * (0x7958ff), and a mine blows up when the ship, or a torpedo, passes a little above it (0x78f730).
     *
     * Depths are in units (a cell of the map is 64 units), and grow downwards.
     */
    class SubmarineMines{

        public:

            struct Mine{
                int column = 0;
                int row = 0;
                /** The depth of the mine in units. */
                int depth = 0;
                bool destroyed = false;
            };

            /** A mine is hit when the ship is above it by less than this many units (0x78f78b). */
            static const int REACH = 64;

            void Clear();

            /**
             * Puts the mines the way 0x7958ff does: it goes over all the cells again and again, and a cell gets a
             * mine by a small chance if its floor is deeper than the surface, and it is not within two cells of the
             * start. A mine is between 512 and 1024 units deep, but never under the floor.
             *
             * @param columns Cells in a row of the map.
             * @param rows Cells in a column of the map.
             * @param floor The depth of the floor of a cell, in units.
             * @param surface The depth of the surface in units.
             * @param start The cell (column, row) where the ship starts.
             * @param count How many mines, at most 500.
             * @param seed For the random numbers.
             */
            void Place(const int columns, const int rows, const std::function<int(int, int)>& floor, const int surface,
              const std::array<int, 2>& start, const int count, const uint32_t seed);

            /**
             * Blows up the mine of a place, if there is one and the place is a little above it.
             *
             * @param position The place in 1/4096 of a unit (x, depth, z).
             * @return The number of the mine, or -1.
             */
            int Hit(const std::array<int, 3>& position);

            const std::vector<Mine>& Get() const{return mines_;}

        private:

            std::vector<Mine> mines_;
            int columns_ = 0;
            int rows_ = 0;
            /** The mine of each cell, or -1. */
            std::vector<int> cells_;
    };
}
