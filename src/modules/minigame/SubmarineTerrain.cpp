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
#include "modules/minigame/SubmarineTerrain.h"

namespace VGears{

    SubmarineTerrain::Vertex SubmarineTerrain::GetVertex(const int digit, const int column, const int row) const{
        Vertex vertex;
        vertex.x = static_cast<float>((column - CELLS / 2) * CELL + settings_.centre);
        // 0x798d01: the height is the digit in cells plus the top, in 12 bit fixed point.
        vertex.depth = static_cast<float>(((digit * CELL * 4096) + settings_.top) >> 12);
        vertex.z = static_cast<float>((CELLS / 2 - row) * CELL - settings_.centre);
        vertex.colour = {
          0, std::max(0, settings_.green_base - (digit << settings_.green_shift)),
          std::max(0, settings_.blue_base - settings_.blue_step * digit)
        };
        return vertex;
    }

    SubmarineTerrain::Window SubmarineTerrain::GetWindow(const int x, const int z) const{
        Window window;
        // The columns go with x and the rows against z (0x796340).
        const int column = ((x >> 12) + 0x800) >> 6;
        const int row = (CELLS - 1) - (((z >> 12) + 0x800) >> 6);
        const auto place = [this](const int centre){
            int first = std::max(0, centre - settings_.window_back);
            if (first + settings_.window > CELLS - 1) first = CELLS - 1 - settings_.window;
            return first;
        };
        window.column = place(column);
        window.row = place(row);
        return window;
    }

    std::vector<std::array<int, 3>> SubmarineTerrain::GetTriangles() const{
        std::vector<std::array<int, 3>> triangles;
        const int side = settings_.window + 1;
        for (int i = 0; i < settings_.window; ++ i){
            for (int j = 0; j < settings_.window; ++ j){
                const int a = i * side + j;
                const int b = a + 1;
                const int c = a + side;
                const int d = c + 1;
                triangles.push_back({a, b, c});
                triangles.push_back({c, b, d});
            }
        }
        return triangles;
    }
}
