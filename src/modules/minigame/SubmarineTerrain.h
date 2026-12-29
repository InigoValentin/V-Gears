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
#include <vector>

namespace VGears{

    /**
     * The terrain of the submarine minigame, as ff7.exe draws it.
     *
     * The game makes a vertex for each cell of the map (0x798d01) at the centre of the cell, with the height and the
     * colour that its digit gives, and draws the quads between the vertices of a window of cells around the ship
     * (0x796340), so the floor is a smooth surface and not columns. Depths are in units (a cell is 64 units) and
     * grow downwards; the colours go from blue to dark blue the deeper the floor is.
     */
    class SubmarineTerrain{

        public:

            /** The numbers that the installer reads from the executable. */
            struct Settings{
                /** The height of a floor of digit 0, in 12 bit fixed point. */
                int top = 0;
                int blue_base = 0;
                int blue_step = 0;
                int green_base = 0;
                int green_shift = 0;
                /** The offset to the centre of a cell, in units. */
                int centre = 0;
                /** How many cells the window has before the ship and in all. */
                int window_back = 0;
                int window = 0;
            };

            struct Vertex{
                /** In units: x to the east, the depth down, z to the north (as the executable has it). */
                float x = 0;
                float depth = 0;
                float z = 0;
                /** The colour, from 0 to 255. */
                std::array<int, 3> colour{0, 0, 0};
            };

            /** The first column and row of the window. The window has window + 1 vertices in each direction. */
            struct Window{
                int column = 0;
                int row = 0;
            };

            /** The cells in each direction of the map. */
            static constexpr int CELLS = 64;

            /** A cell of the map in units. */
            static constexpr int CELL = 64;

            void SetUp(const Settings& settings){settings_ = settings;}

            /**
             * The vertex of a cell (0x798d01).
             *
             * @param digit The digit of the map in the cell, from 0 to 9.
             * @param column The column of the cell.
             * @param row The row of the cell, from the north.
             */
            Vertex GetVertex(int digit, int column, int row) const;

            /**
             * The window of cells that is drawn when the ship is at a position (0x796340). It follows the ship, and
             * is moved to stay inside of the map.
             *
             * @param x The east position of the ship, in 12 bit fixed point.
             * @param z The north position of the ship, in 12 bit fixed point.
             */
            Window GetWindow(int x, int z) const;

            /**
             * The triangles of the window, as indices of a grid of window + 1 by window + 1 vertices, row by row
             * from the first one: for each cell the triangle of its corner, its right and its lower neighbours, and
             * then the one of the lower, the right and the lower right corners.
             */
            std::vector<std::array<int, 3>> GetTriangles() const;

            int GetWindowSize() const{return settings_.window;}

        private:

            Settings settings_;
    };
}
