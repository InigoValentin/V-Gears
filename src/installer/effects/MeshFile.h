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
#include <vector>

/**
 * A model of the original game (.p): triangles in groups that share a texture.
 *
 * Only what is needed to draw the effects is read. The layout is the one of VGears::PFileSerializer.
 */
class MeshFile{

    public:

        /**
         * A corner of a triangle.
         */
        struct Vertex{
            std::array<float, 3> position;
            /** Place in the texture, from 0 to 1. Zeros without texture. */
            std::array<float, 2> uv;
            uint8_t red, green, blue;
        };

        struct Group{
            /** True if it has a texture. */
            bool textured;
            /** Number of the texture in the list of the model. */
            uint32_t texture;
            /** Three for each triangle. */
            std::vector<Vertex> vertices;
        };

        /**
         * Reads a model.
         *
         * @param[in] data Contents of the file.
         * @throws std::runtime_error if it isn't a valid model.
         */
        explicit MeshFile(const std::vector<uint8_t>& data);

        /**
         * @return The groups.
         */
        const std::vector<Group>& GetGroups() const{return groups_;}

    private:

        std::vector<Group> groups_;
};
