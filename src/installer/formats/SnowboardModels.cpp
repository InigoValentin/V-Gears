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

#include "installer/formats/SnowboardModels.h"

namespace SnowboardModels{

    namespace{

        /** Bits of the units of the video memory, by which places across are measured. */
        const int UNIT_BITS = 16;

        bool Contains(const SnowboardExe::Texture& texture, const TmdFile::Triangle& triangle){
            if (texture.special || texture.bits != triangle.Bits()) return false;
            const int pixels = UNIT_BITS / texture.bits;
            for (size_t i = 0; i < 3; ++ i){
                // Each unit of the video memory has some pixels of the texture.
                const int x = triangle.PageX() * pixels + triangle.u[i];
                const int y = triangle.PageY() + triangle.v[i];
                if (x < texture.x * pixels || x >= (texture.x + texture.width) * pixels) return false;
                if (y < texture.y || y >= texture.y + texture.height) return false;
            }
            return true;
        }
    }

    TextureCoordinates Locate(const TmdFile::Triangle& triangle, const std::vector<SnowboardExe::Texture>& textures){
        TextureCoordinates result;
        for (size_t t = 0; t < textures.size(); ++ t){
            if (!Contains(textures[t], triangle)) continue;
            // Two textures that have the place can't be told apart.
            if (result.texture >= 0) return {};
            result.texture = static_cast<int>(t);
        }
        if (result.texture < 0) return result;
        const SnowboardExe::Texture& texture = textures[result.texture];
        const int pixels = UNIT_BITS / texture.bits;
        for (size_t i = 0; i < 3; ++ i){
            result.x[i] = (triangle.PageX() - texture.x) * pixels + triangle.u[i];
            result.y[i] = triangle.PageY() - texture.y + triangle.v[i];
        }
        return result;
    }
}
