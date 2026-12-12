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
#include <map>
#include <string>
#include <utility>
#include <vector>
#include "installer/effects/ExeImage.h"

/**
 * The pictures that ff7.exe draws over the motorbike chase: in the story, the portraits and the health bars of the
 * characters; in the arcade version, the score and the best score.
 *
 * They are recorded by running the code of ff7.exe that draws them, which places every picture in a screen of
 * 320 x 240 and takes it from a part of a texture of the archive of the chase, in its pixels.
 */
namespace HighwayHud{

    /** A picture, as ff7.exe asks to draw it. */
    struct Sprite{
        /** Its texture, in the list of the version of the chase it is drawn in. */
        int texture = 0;
        float x = 0;
        float y = 0;
        float width = 0;
        float height = 0;
        /** The part of the texture, in its pixels. */
        float u = 0;
        float v = 0;
        float u_size = 0;
        float v_size = 0;
        /** ARGB; 0x80 in a channel is the colour of the texture. */
        uint32_t colour = 0;
    };

    /** The portrait and the health bar of a character. */
    struct Gauge{
        /** The portrait with the eyes open, then the ones drawn while blinking. */
        std::vector<Sprite> faces;
        /** The colour of the portrait when there is no health left. */
        uint32_t dead_colour = 0;
        Sprite frame;
        /** The bar at full health. */
        Sprite bar;
        /** The colours of the bar each frame after a hit, until it is drawn as usual again. */
        std::vector<uint32_t> flash_colours;
    };

    /** A number drawn with pictures of digits, after a banner. */
    struct Counter{
        Sprite banner;
        /** The places of the digits, from the first one, drawing a 0. */
        std::vector<Sprite> places;
        /** The part of the texture of each digit. */
        std::array<std::pair<float, float>, 10> digits{};
    };

    struct Hud{
        /** The names of the textures, by their number, in each version of the chase. */
        std::vector<std::string> story_textures;
        std::vector<std::string> arcade_textures;
        /** By the number of the character in the chase. */
        std::vector<Gauge> gauges;
        /** Health that fills a bar, as ff7.exe measures it. */
        int bar_length = 0;
        Counter best;
        Counter score;
        /** A character with eyes open blinks one frame in so many, if it has more health than this. */
        int blink_chance = 0;
        int blink_health = 0;
        /** The flash of a bar that is hit, and how much it fades each frame. */
        int flash = 0;
        int flash_fade = 0;
    };

    /**
     * Records the pictures.
     *
     * @param[in] exe ff7.exe, of the version that HighwayExe knows.
     * @return The pictures.
     * @throws std::runtime_error If the code doesn't run.
     */
    Hud Read(const ExeImage& exe);

    /**
     * Writes the pictures as a Lua table.
     *
     * @param[in] hud The pictures.
     * @param[in] sizes The width and the height of each texture, by its name.
     * @param[in] images Path of the images of the textures, to which their names and ".png" are added.
     * @return The table, without a name.
     */
    std::string ToLua(
      const Hud& hud, const std::map<std::string, std::pair<int, int>>& sizes, const std::string& images
    );
}
