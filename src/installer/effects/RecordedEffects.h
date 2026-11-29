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

#include <cstdint>
#include <map>
#include <ostream>
#include <string>
#include <vector>
#include "installer/effects/Recording.h"

/**
 * The files of the game used by the recorded effects.
 *
 * Folders and names are the ones the effects ask for, like "MAGIC/FIRE" and "FIRE00.TIM".
 */
class EffectAssets{

    public:

        /**
         * Data of a texture.
         */
        struct Texture{
            unsigned int width;
            unsigned int height;
            /** Number of palettes. */
            unsigned int palettes;
            /** Row of the first palette in the video memory of the original. */
            unsigned int palette_row;
        };

        virtual ~EffectAssets() = default;

        /**
         * @param[in] name A sprite file (.SPT), a model description (.RSD) or a model (.PLY).
         * @return The contents of the file.
         * @throws std::runtime_error if there is no such file.
         */
        virtual std::vector<uint8_t> ReadFile(const std::string& folder, const std::string& name) = 0;

        /**
         * @return The data of a texture.
         * @throws std::runtime_error if there is no such texture.
         */
        virtual Texture ReadTexture(const std::string& folder, const std::string& name) = 0;

        /**
         * Saves a texture with one of its palettes as an image the game can use.
         *
         * @return The name of the image.
         * @throws std::runtime_error if it can't be saved.
         */
        virtual std::string SaveImage(const std::string& folder, const std::string& name, unsigned int palette) = 0;
};

/**
 * Writes recorded effects as Lua, one file each, with everything needed to draw them.
 */
namespace RecordedEffects{

    /**
     * Writes the comment at the start of a file of an effect.
     *
     * @param[out] out Where to write.
     */
    void WriteHeader(std::ostream& out);

    /**
     * Writes one effect, as a Lua table that the file returns, and saves the images it uses.
     *
     * @param[out] out Where to write. Nothing is written if there is an error.
     * @param[in] recording The recording.
     * @param[in,out] assets The files of the game.
     * @throws std::runtime_error if a file is missing or isn't valid.
     */
    void WriteEffect(std::ostream& out, const Recording& recording, EffectAssets& assets);
}
