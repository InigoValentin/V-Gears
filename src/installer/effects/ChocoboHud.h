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

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>
#include "installer/effects/ExeImage.h"

/**
 * The pictures that ff7.exe draws over the chocobo race: the heads of the racers in the order of the race, with the
 * number of each, the crowns of the first two, the map with a dot for each racer, and, when the player steers the
 * chocobo, the stamina and a label.
 *
 * They are recorded by running the code of ff7.exe that draws them (and the code that loads their textures), which
 * places every picture in a screen of 320 x 240 and takes it from a part of a texture of the archive of the race.
 */
namespace ChocoboHud{

    /** A picture, as ff7.exe asks to draw it. */
    struct Sprite{
        /** The slot of its texture, in the list of the textures that the race loads. */
        int slot = 0;
        /** True for a rectangle of one colour, which has no texture. */
        bool plain = false;
        float x = 0;
        float y = 0;
        float width = 0;
        float height = 0;
        /** The part of the texture, as fractions of it. */
        float u = 0;
        float v = 0;
        float u_size = 0;
        float v_size = 0;
        /** RGB, 0xff being the full intensity; only for the plain rectangles. */
        uint32_t colour = 0;
        /** The palette of the texture that the picture is drawn with. */
        int palette = 0;
        /** For the pictures that are tinted when they are drawn: red, green and blue from 0 to 1. */
        bool tinted = false;
        float tint[3] = {1, 1, 1};
    };

    /** A line of text that the race writes with its own font, as it asks to draw it. */
    struct Text{
        std::string text;
        /** The colour of the font, as a number of the code. */
        int colour = 0;
        float x = 0;
        float y = 0;
    };

    /** What is drawn in a moment of the race, in the order of drawing. */
    struct Scene{
        std::vector<Sprite> sprites;
        std::vector<Text> texts;
    };

    struct Hud{
        /** The names of the textures that the race loads (without extension, lowercase), by slot. */
        std::map<int, std::string> textures;
        /**
         * The racers 0 (the player) to 5 are drawn in the places 1 to 6 of the race. The automatic scene is the race
         * when the player doesn't steer; the others are the race when the player steers (manual), at the beginning,
         * with no stamina left, tired (the picture of the stamina is the other one of the two it flickers between),
         * in the part of the flicker of the map where the dot of the player has its full colour, and with the
         * chocobo of the player going on its own (the label is another one), and with all of them in.
         */
        Scene automatic;
        Scene manual;
        Scene manual_empty;
        Scene manual_tired;
        Scene manual_flash;
        Scene manual_sequence;
        /** The race when every racer has finished: the racer of the place N (from 0) is drawn in it as the N + 1th. */
        Scene manual_finished;
        /**
         * The palette of the heads of each racer (0 is the player) when the player doesn't steer, and the palette of the
         * head of the player for each colour of its chocobo (yellow, green, blue, black and gold) when it does.
         */
        std::vector<int> palettes;
        std::vector<int> player_palettes;
        /**
         * The board where who watches a race bets: for each of its 15 cells, in the order of the board (the 5 of the
         * first row from the left, then the next row...), the background of the cell and then the picture that says
         * which racers it is for.
         */
        Scene board;
        /**
         * What a cell with a bet has: the tile that replaces the one of the cell and then the badge of each of the
         * three bets, over it, all of them placed in the first cell.
         */
        Scene board_marked;
        /** The tile of the cell that won and the badges over it, like the marked ones. */
        Scene board_winner;
        /**
         * After the race the board has a column on its right with the racers in the order they came in. These are the
         * pictures of the numbers of the 6 racers, and the places of the 6 rows (the first has the place of the first
         * racer).
         */
        Scene board_numbers;
        Scene board_places;
        /** The screen around the board: its background, panels and texts, and then the pictures of the racer numbers. */
        Scene board_screen;
        Scene board_digits;
        /** The pictures of the digits 0 to 9 that the screen of the bets writes its numbers with. */
        Scene board_font;
        /** The screen of the results of a race, with the board: the pictures and the texts of the prizes. */
        Scene board_results;
        /** The picture of each racer number (from 1) in the title of the results, where the first of the two goes. */
        Scene board_pair_numbers;
        /** The racers of the scenes are at these places of the track (x and z of the exe), 1 to 5 times these. */
        int step_x = 0;
        int step_z = 0;
    };

    /**
     * Records the pictures of the race of a class: each class has its own textures (its own colours and styles).
     *
     * @param[in] exe The program.
     * @param[in] race_class The class of the race, 0 to 3.
     */
    Hud Read(const ExeImage& exe, unsigned int race_class);

    /**
     * The text of the table that the scripts read.
     *
     * @param[in] hud What Read returned.
     * @param[in] sizes The size in pixels of each texture, by name.
     * @param[in] images Folder of the images, relative to the one of the interface, with a slash at the end.
     */
    std::string ToLua(const Hud& hud, const std::map<std::string, std::pair<int, int>>& sizes, const std::string& images);
}
