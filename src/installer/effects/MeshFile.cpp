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

#include "installer/effects/MeshFile.h"
#include <cstring>
#include <stdexcept>

namespace{

    constexpr size_t HEADER_SIZE = 128;
    constexpr size_t POLYGON_SIZE = 24;
    constexpr size_t MATERIAL_SIZE = 100;
    constexpr size_t GROUP_SIZE = 56;

    /** Biggest number of elements accepted in a list, so the sizes can't overflow. */
    constexpr uint32_t MAX_COUNT = 100000;
}

MeshFile::MeshFile(const std::vector<uint8_t>& data){
    const auto require = [&](size_t at, size_t size){
        if (at > data.size() || size > data.size() - at) throw std::runtime_error("Invalid model file.");
    };
    const auto read16 = [&](size_t at){
        require(at, 2);
        return static_cast<uint32_t>(data[at] | (data[at + 1] << 8));
    };
    const auto read32 = [&](size_t at){return read16(at) | (read16(at + 2) << 16);};
    const auto read_float = [&](size_t at){
        const uint32_t bits = read32(at);
        float value;
        std::memcpy(&value, &bits, sizeof(value));
        return value;
    };
    const auto count = [&](unsigned int field){
        const uint32_t value = read32(4 * field);
        if (value > MAX_COUNT) throw std::runtime_error("Invalid model file.");
        return value;
    };
    const uint32_t vertices = count(3), normals = count(4), unknown = count(5), coordinates = count(6);
    const uint32_t colours = count(7), edges = count(8), polygons = count(9), materials = count(12);
    const uint32_t groups = count(13);

    // The lists follow the header, one after the other.
    const size_t vertex_list = HEADER_SIZE;
    const size_t coordinate_list = vertex_list + 12 * (static_cast<size_t>(vertices) + normals + unknown);
    const size_t colour_list = coordinate_list + 8 * static_cast<size_t>(coordinates);
    const size_t polygon_list = colour_list + 4 * (static_cast<size_t>(colours) + polygons + edges);
    const size_t group_list = polygon_list + POLYGON_SIZE * polygons + MATERIAL_SIZE * materials;
    require(group_list, GROUP_SIZE * groups);

    for (uint32_t g = 0; g < groups; g ++){
        const size_t at = group_list + GROUP_SIZE * g;
        const uint32_t first_polygon = read32(at + 4), polygon_count = read32(at + 8);
        const uint32_t first_vertex = read32(at + 12), first_coordinate = read32(at + 44);
        Group group{read32(at + 48) != 0, read32(at + 52), {}};
        if (first_polygon > polygons || polygon_count > polygons - first_polygon)
            throw std::runtime_error("Invalid group in a model file.");
        for (uint32_t p = first_polygon; p < first_polygon + polygon_count; p ++){
            for (unsigned int corner = 0; corner < 3; corner ++){
                const uint32_t index = read16(polygon_list + POLYGON_SIZE * p + 2 + 2 * corner);
                const uint64_t v = static_cast<uint64_t>(first_vertex) + index;
                const uint64_t t = static_cast<uint64_t>(first_coordinate) + index;
                if (v >= vertices || v >= colours || (group.textured && t >= coordinates))
                    throw std::runtime_error("Invalid vertex in a model file.");
                Vertex vertex{};
                for (unsigned int i = 0; i < 3; i ++) vertex.position[i] = read_float(vertex_list + 12 * v + 4 * i);
                if (group.textured){
                    for (unsigned int i = 0; i < 2; i ++) vertex.uv[i] = read_float(coordinate_list + 8 * t + 4 * i);
                }
                // Colours are stored as blue, green, red and alpha.
                const uint32_t colour = read32(colour_list + 4 * v);
                vertex.blue = colour & 0xFF;
                vertex.green = (colour >> 8) & 0xFF;
                vertex.red = (colour >> 16) & 0xFF;
                group.vertices.push_back(vertex);
            }
        }
        groups_.push_back(group);
    }
}
