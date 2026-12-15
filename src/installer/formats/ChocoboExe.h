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
#include <string>
#include <vector>
#include "installer/effects/ExeImage.h"

/**
 * What the chocobo race takes from ff7.exe: the stats of the computer racers of each class of race (a table of
 * 8 bytes for each class at 0x96baa0) and the guide of each track where the racers stop being slowed down by their
 * rank (the constants of the function at 0x7684f0).
 */
namespace ChocoboExe{

    /** The dash and the run speed of the computer racers of a class: base and random range of each. */
    struct ClassStats{
        int dash_base = 0;
        int dash_range = 1;
        int run_base = 0;
        int run_range = 1;
    };

    /** A model of the race (an HRC file) and its animations (A files), in the order of the table of the code. */
    struct Model{
        /** Names in lower case, without extension. */
        std::string name;
        std::vector<std::string> animations;
    };

    struct Tables{
        /** The models and their animations, in the order of the code (a list of file names that has them in turn). */
        std::vector<Model> models;
        std::vector<ClassStats> classes;
        /** For the long track and the short one. */
        std::array<int, 2> sprint_guide{};
        bool valid = false;
    };

    /** The number of classes of race. */
    const int CLASSES = 4;

    /**
     * Reads the tables; the result is not valid if the executable is not the version the addresses are for.
     *
     * @param[in] exe The executable.
     */
    Tables Read(const ExeImage& exe);
}
