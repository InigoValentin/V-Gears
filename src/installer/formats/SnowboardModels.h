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
#include <vector>
#include "installer/formats/SnowboardExe.h"
#include "installer/formats/TmdFile.h"

/**
 * How the polygons of the models of the snowboard minigame find their textures.
 */
namespace SnowboardModels{

    /** Where a textured triangle takes its texture from. */
    struct TextureCoordinates{
        /** The texture, in the list of ff7.exe; -1 if none is found. */
        int texture = -1;
        /** The place of each vertex in the texture, in its pixels. */
        std::array<int, 3> x{};
        std::array<int, 3> y{};
    };

    /**
     * Finds the texture of a triangle: the one whose place in the video memory of the PlayStation has the place
     * that the triangle addresses. Of the textures that ff7.exe loads in another way (the balloons), which share
     * their place, the first is found; of others, none is found if more than one has the place.
     *
     * @param[in] triangle A textured triangle.
     * @param[in] textures The textures, as ff7.exe lists them.
     * @return The texture and the places in it.
     */
    TextureCoordinates Locate(const TmdFile::Triangle& triangle, const std::vector<SnowboardExe::Texture>& textures);

    /**
     * The places of the vertices of a textured triangle in its texture, from 0 to 1, as ff7.exe gives them to the
     * drawing (0x728c33).
     *
     * @param[in] triangle The triangle.
     * @param[in] place Its texture and places, from Locate.
     * @param[in] textures The textures, as ff7.exe lists them.
     * @param[in] places How ff7.exe takes the places that aren't in the video memory.
     * @param[in] width The width of the texture, in pixels.
     * @param[in] height The height of the texture, in pixels.
     * @param[in] gold_saucer True for the models of the Gold Saucer.
     * @return The place across and down of each vertex.
     */
    std::array<std::array<float, 2>, 3> Normalise(
      const TmdFile::Triangle& triangle, const TextureCoordinates& place,
      const std::vector<SnowboardExe::Texture>& textures, const SnowboardExe::Places& places, const int width,
      const int height, const bool gold_saucer
    );
}
