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
#include <vector>
#include "installer/effects/ExeImage.h"

/**
 * The panels, gauges and texts that ff7.exe draws over the submarine minigame (0x785650), recorded by running the
 * code that draws them with the sprite table that 0x789705 fills.
 *
 * ff7.exe draws every picture from a texture of 512 x 512 that is kept as four of 256 x 256 (hud a, b, c and d, the
 * top left, top right, bottom left and bottom right quarters), on a screen of 640 x 480. A picture that crosses a
 * quarter is recorded as several pieces, each in one page.
 */
namespace SubmarineHud{

    struct Piece{
        /** The number of the picture in the order that ff7.exe draws them, from 0 (a picture can give several pieces). */
        int index = 0;
        /** The quarter of the texture: 0 to 3 for hud a, b, c and d (or text a, b, c and d). */
        int page = 0;
        /** The texture the picture is taken from: 0 for the one of the panels (hud) and 1 for the one of the texts. */
        int texture = 0;
        /** 0 for a picture that is always drawn, or the bit of the flags of ff7.exe (0xe65d40) that makes it draw. */
        int flag = 0;
        /** Where it goes on the screen of 640 x 480, and its size there. */
        int x = 0;
        int y = 0;
        int width = 0;
        int height = 0;
        /** The part of the page, in its pixels. */
        int u = 0;
        int v = 0;
        /** What ff7.exe passes as the mode of the picture. */
        int mode = 0;
        /**
         * The mode when the answer "no" is the chosen one in the question to quit (the one above is for "yes"), or -1
         * when it doesn't change. The code of 0x7878xx draws the one that is not chosen with the dark palette.
         */
        int mode_no = -1;
        /** ARGB of the four corners; 0x80 in a channel is the colour of the texture. */
        std::array<uint32_t, 4> colours{};
    };

    /**
     * The pictures of the stage in the state it starts: the ship stopped, with its health full, and then the ones that
     * ff7.exe adds for each bit of the flags of the panels (the windows of the texts and of the help).
     */
    std::vector<Piece> Read(const ExeImage& exe);

    /** The pieces as a Lua table, "hud = {...}", to be put in the table of the data of the minigame. */
    std::string ToLua(const std::vector<Piece>& pieces);
}
