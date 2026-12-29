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

#include <algorithm>
#include <random>
#include "modules/minigame/SubmarineMines.h"
#include "modules/minigame/SubmarineShip.h"

namespace VGears{

    namespace{

        /** The most mines (0x773bed). */
        const int MAX_MINES = 500;
        /** A cell gets a mine if a random number of 15 bits is under this (0x7959f7). */
        const int CHANCE = 0x7f;
        /** The deepest a mine goes, and what each step of the random number takes from it (0x795a28). */
        const int DEEPEST = 0x400;
        const int STEP = 64;
        /** The cells around the start that have no mines (0x7959b9 to 0x7959cb). */
        const int FREE_CELLS = 2;
    }

    void SubmarineMines::Clear(){
        mines_.clear();
        cells_.clear();
        columns_ = 0;
        rows_ = 0;
    }

    void SubmarineMines::Place(const int columns, const int rows, const std::function<int(int, int)>& floor,
      const int surface, const std::array<int, 2>& start, const int count, const uint32_t seed){
        Clear();
        columns_ = columns;
        rows_ = rows;
        cells_.assign(static_cast<size_t>(std::max(0, columns) * std::max(0, rows)), -1);
        std::mt19937 random(seed);
        int left = std::min(count, MAX_MINES);
        while (left > 0){
            bool free_cell = false;
            for (int row = 0; row < rows && left > 0; ++ row){
                for (int column = 0; column < columns && left > 0; ++ column){
                    if (cells_[static_cast<size_t>(row * columns + column)] >= 0) continue;
                    free_cell = true;
                    if (std::abs(column - start[0]) <= FREE_CELLS && std::abs(row - start[1]) <= FREE_CELLS) continue;
                    const int bottom = floor(column, row);
                    if (bottom <= surface) continue;
                    if (static_cast<int>(random() & 0x7fff) >= CHANCE) continue;
                    Mine mine;
                    mine.column = column;
                    mine.row = row;
                    mine.depth = std::max(0, DEEPEST - static_cast<int>((random() & 0x7fff) * 8 / 0x7fff) * STEP);
                    mine.depth = std::min(mine.depth, bottom);
                    cells_[static_cast<size_t>(row * columns + column)] = static_cast<int>(mines_.size());
                    mines_.push_back(mine);
                    -- left;
                }
            }
            // A pass that found no cell without a mine can't place more.
            if (!free_cell) break;
        }
    }

    int SubmarineMines::Hit(const std::array<int, 3>& position){
        const std::array<int, 2> cell = SubmarineShip::Cell(position[0], position[2]);
        if (cell[0] < 0 || cell[0] >= columns_ || cell[1] < 0 || cell[1] >= rows_) return -1;
        const int number = cells_[static_cast<size_t>(cell[1] * columns_ + cell[0])];
        if (number < 0) return -1;
        Mine& mine = mines_[static_cast<size_t>(number)];
        if (mine.destroyed) return -1;
        // The ship above the mine by less than 64 units (0x78f78b to 0x78f797).
        const int difference = (position[1] >> 12) - mine.depth;
        if (difference <= -REACH || difference >= 0) return -1;
        mine.destroyed = true;
        return number;
    }
}
