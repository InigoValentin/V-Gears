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
#include <string>
#include <utility>
#include <vector>
#include "installer/effects/ExeImage.h"

/**
 * What the submarine minigame takes from ff7.exe.
 *
 * The minigame (MINIGAME 4) has models of ships, in records of 16 bytes (a pointer to the points, one to the
 * triangles, one to the colours, and the number of triangles plus one), and six stages. Each one has two maps of 64 by 64 cells, a table of 128 entries
 * of 32 bytes (the points that the enemies go through) and a table of parameters, and all of them share a table
 * of types. The mines are small meshes in the executable. The meaning of most numbers is not known yet, so they
 * are kept as they are.
 */
namespace SubmarineExe{

    /** Cells on each side of a map, stages, entries of the table of points and of the table of types. */
    const size_t MAP_SIDE = 64;
    const size_t STAGES = 6;
    const size_t POINTS = 128;
    const size_t TYPES = 128;
    /** Numbers in an entry of the points or the types, and in the parameters of a stage. */
    const size_t ENTRY_NUMBERS = 8;
    const size_t PARAMETER_NUMBERS = 512;
    /** Gears of the ship (the speeds table has one more at each end, that are not used) and values of a control. */
    const size_t SPEEDS = 19;
    const size_t RESPONSES = 33;

    /**
     * An entry of the table of points. The first three numbers are a position in cells, the sixth looks like a
     * speed (24576, 20480 in the first stage) and the seventh is the number of the next entry, so the points make
     * rings. The rest are 0 or 128.
     */
    typedef std::array<int32_t, ENTRY_NUMBERS> Entry;

    struct Stage{
        /** The two maps, with MAP_SIDE rows of MAP_SIDE digits (0 to 8). */
        std::vector<std::string> map_a;
        std::vector<std::string> map_b;
        /** The table of points, up to its last entry that is not all zeros. */
        std::vector<Entry> points;
        /** The parameters of the stage. */
        std::array<int32_t, PARAMETER_NUMBERS> parameters{};
    };

    /** The mesh of the mines: an octahedron, with four numbers for each triangle that are not understood yet. */
    struct Mesh{
        std::vector<std::array<int, 3>> vertices;
        std::vector<std::array<int, 3>> triangles;
        /**
         * The four bytes of a word for each triangle: 255, 0 or 128, 128 in the first two, which look like texture
         * coordinates.
         */
        std::vector<std::array<int, 4>> extra;
    };

    /**
     * A model of a ship: points of 3 shorts, triangles that index them, and three colours (red, green, blue) for
     * each triangle, one for each corner. Several models share the points and the triangles and have other colours.
     */
    struct Model{
        std::vector<std::array<int, 3>> vertices;
        std::vector<std::array<int, 3>> triangles;
        std::vector<std::array<std::array<int, 3>, 3>> colours;
    };

    /**
     * What the player's ship needs to be driven (the control at 0x78e730 and the movement at 0x78f376): the speed of
     * each gear, the four tables that turn a control (-16 to 16) into an angle, and a list of numbers that the code
     * has in instructions. The names are the ones the engine looks for.
     */
    struct Ship{
        std::vector<int> speeds;
        std::array<std::vector<int>, 4> responses;
        std::vector<std::pair<std::string, int>> constants;
    };

    struct Tables{
        std::vector<Stage> stages;
        std::vector<Model> models;
        Ship ship;
        std::vector<Entry> types;
        Mesh mine;
    };

    /**
     * Whether the code of the minigame is the one the places of the tables are for.
     */
    bool IsKnownVersion(const ExeImage& exe);

    /**
     * Reads the tables, without checking the version.
     *
     * @throws std::runtime_error If the executable doesn't have them.
     */
    Tables ReadTables(const ExeImage& exe);

    /**
     * Reads the tables of a known version.
     *
     * @throws std::runtime_error If the version is not known or the executable doesn't have the tables.
     */
    Tables Read(const ExeImage& exe);

    /**
     * Writes the tables as a Lua script that sets SubmarineData. Stages, points and types are numbered from 0, as
     * ff7.exe numbers them, and the maps are lists of rows.
     */
    std::string ToLua(const Tables& tables);
}
