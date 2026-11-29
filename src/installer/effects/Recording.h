/*
 * V-Gears
 * Copyright (C) 2022 V-Gears Team
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include "installer/effects/SpriteFile.h"

/**
 * What an effect does, tick by tick, on one target.
 *
 * Nothing in it depends on where the target is or on its size: places are given from points of the target, and
 * numbers that change with its size say how much.
 */
struct Recording{

    /**
     * A file loaded by the effect.
     */
    struct Resource{
        std::string folder;
        std::vector<std::string> files;
        /** Size given by the effect, models are scaled by it. */
        unsigned int scale;
    };

    /**
     * A number that depends on the size of the target: base + per_extent * size.
     */
    struct Value{
        double base;
        double per_extent;
    };

    /**
     * A place near the target, in units of the original game (y goes down).
     */
    struct Place{
        enum class Anchor{
            /** The position of the target. Its height is the one of the ground. */
            TARGET,
            /** The point index of the model of the target, modulo the number of points. */
            POINT,
            /** The point that the model of the target has at the position index of its list for the cameras. */
            MODEL_POINT
        };
        struct Source{
            Anchor anchor;
            unsigned int index;
        };
        /** Where the position on the ground (x and z) comes from. */
        Source ground;
        /** Where the height (y) comes from. */
        Source height;
        /** Part of the height of that point used: 0.5 is halfway between the ground and the point. */
        double height_weight;
        /** From there. */
        std::array<Value, 3> offset;
    };

    /**
     * How something is drawn: where it is, and how it is turned and scaled.
     */
    struct Drawing{
        unsigned int tick;
        Place place;
        /** Movement along the view. Negative is toward the camera. */
        Value depth;
        /** Rotation and scale, 3 by 3, by rows: 4096 is 1. */
        std::array<Value, 9> matrix;
        /**
         * True if the matrix is relative to the camera (x to the right, y down and z forward), false if it is
         * relative to the scene.
         */
        bool facing;
    };

    /**
     * A sprite drawn in a tick.
     */
    struct Sprite : Drawing{
        /** True if it's one quad given by the effect, with no sprite file. */
        bool square;
        /** The quad of a square. */
        SpriteFile::Quad quad;
        /** Index of the resource with the frames, if it isn't a square. */
        unsigned int animation;
        /** Index of the resource with the texture. */
        unsigned int texture;
        /** Resources with the textures of the pages of the sprite file, in order. Empty if the effect gives none. */
        std::vector<unsigned int> pages;
        /** Palette the effect asks for, -1 to use the ones of the sprite file. */
        int palette;
        /** Frame of the animation. */
        unsigned int frame;
        /** Colour and drawing code, as given to the drawing function. */
        uint32_t colour;
    };

    /**
     * A model drawn in a tick.
     */
    struct Model : Drawing{
        /** Index of the resource of the model. */
        unsigned int resource;
        /** Brightness, from 0 to 255 (full). */
        unsigned int brightness;
        /** Texture page: bit 0 chooses the texture, bits 5 and 6 how it is blended. */
        uint16_t page;
        /** Movement of the texture: u in the low byte, v in the high one. */
        uint16_t scroll;
        /** Palette the effect asks for, -1 to use the first one. */
        int palette;
    };

    /**
     * A colour put over the whole screen in a tick.
     */
    struct Flash{
        unsigned int tick;
        uint8_t red, green, blue;
        /** 1 adds the colour, 2 subtracts it. */
        unsigned int blend;
    };

    /**
     * A command for the sound system.
     */
    struct Sound{
        unsigned int tick;
        uint32_t command;
        uint32_t first;
        uint32_t second;
    };

    /** Number of ticks until the effect ends. */
    unsigned int ticks = 0;
    std::vector<Resource> resources;
    std::vector<Sprite> sprites;
    std::vector<Model> models;
    std::vector<Flash> flashes;
    /** Ticks when the effect hits the target. */
    std::vector<unsigned int> hits;
    std::vector<Sound> sounds;
};
