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
     * that the triangle addresses. The textures that ff7.exe loads in another way (the balloons) aren't looked at, and
     * none is found if more than one texture has the place.
     *
     * @param[in] triangle A textured triangle.
     * @param[in] textures The textures, as ff7.exe lists them.
     * @return The texture and the places in it.
     */
    TextureCoordinates Locate(const TmdFile::Triangle& triangle, const std::vector<SnowboardExe::Texture>& textures);
}
