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
 * 8 bytes for each class at 0x96baa0) and the colour tint of each of the four types of racer (the switch at 0x76933d), the board of prizes (0x76d45e) and the guide of each track where the racers stop being slowed down by their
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

    /** The tint of a type of chocobo: the red, green and blue (to be divided by the divisor of the tables). */
    struct Tint{
        int red = 0;
        int green = 0;
        int blue = 0;
    };

    /** An entry of a table of prizes: the prize, and the rules that the board follows when it picks it. */
    struct PrizeEntry{
        /** The prize, which the table of the prizes turns into the number that the fields get. */
        int id = 0;
        /** True if the prize is only given when the story has gone far enough. */
        bool late = false;
        /** The number of the prize (what the table says after the late flag; the board does not use it). */
        int amount = 0;
        /** True if the prize is a special one: a board has one at most. */
        bool special = false;
    };

    /** The cell of the board of prizes of a pair of racers (the racers go from 0, the first is the lower). */
    struct PairCell{
        int first = 0;
        int second = 0;
        int row = 0;
        int column = 0;
    };

    /** The board of prizes: three prizes are picked from a table by the class of the race and mixed on 15 cells. */
    struct Board{
        /** The table of each class of race. */
        std::vector<std::vector<PrizeEntry>> prize_tables;
        /** The cells of the 15 pairs of racers. */
        std::vector<PairCell> pair_cells;
        /** What each prize is for the fields (Banks[11][28]). */
        std::vector<int> prize_numbers;
        /** The cost of marking 0 to 3 cells, by class of race. */
        std::vector<std::array<int, 4>> costs;
        /** The progress of the story that the late prizes need (Banks[2][0]). */
        int late_progress = 0;
        /** The names of the computer racers. */
        std::vector<std::string> names;
    };

    /** The images of the scenery of a track: which image each sprite of the track has. */
    struct Scenery{
        /** For each sprite of the track, the number of its image. */
        std::vector<int> image_of;
        /** The name of each image (a file of the archive, in lower case, without extension). */
        std::vector<std::string> images;
    };

    struct Tables{
        /** The models and their animations, in the order of the code (a list of file names that has them in turn). */
        std::vector<Model> models;
        std::vector<ClassStats> classes;
        /** The tints of the 4 types of racer, and the number the tint is divided by. */
        std::vector<Tint> tints;
        /**
         * The tint that the model of each of the 6 racers gets (signed, over the same divisor), and the one of the
         * model of the player for each of the 5 colours of its chocobo: yellow, green, blue, black and gold.
         */
        std::vector<Tint> racer_tints;
        std::vector<Tint> player_tints;
        Board board;
        float tint_divisor = 256.0f;
        /** For the long track and the short one. */
        std::array<int, 2> sprint_guide{};
        /** The vertical field of view of the race, in degrees, from the projection of its screen. */
        float camera_fov = 0;
        /** The chase camera (preset of 0x96b7c8): height of the eye over the ground, height of the point it looks at over the racer, and the shift that divides the distance behind (4096 >> shift). */
        int camera_height = 0;
        int camera_look = 0;
        int camera_shift = 0;
        /** The scenery of the long track and of the short one. */
        std::array<Scenery, 2> scenery;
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
