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
#include <vector>

/**
 * A model in the TMD format of the PlayStation, as the snowboard minigame has them (snowboard-us.lgp).
 *
 * A TMD file is a list of objects, each one with its vertices and its polygons. The coordinates are the ones of the
 * PlayStation: x to the right, y down and z away from the viewer. A textured polygon addresses its texture in the
 * video memory of the PlayStation, by a texture page and the place of its palette.
 *
 * Only the polygons that the files of the game use are read: triangles that aren't lit, either with a colour for
 * each vertex or with a texture.
 */
class TmdFile{

    public:

        struct Vertex{
            int16_t x = 0;
            int16_t y = 0;
            int16_t z = 0;
        };

        struct Colour{
            uint8_t r = 0;
            uint8_t g = 0;
            uint8_t b = 0;
        };

        struct Triangle{
            /** Indices of its vertices in its object, in the order of the file. */
            std::array<uint16_t, 3> vertices{};
            /** The colour of each vertex. A textured triangle has one, which isn't applied to the texture. */
            std::array<Colour, 3> colours{};
            bool textured = false;
            /** The place of each vertex in the texture page, in pixels of the texture. */
            std::array<uint8_t, 3> u{};
            std::array<uint8_t, 3> v{};
            /** The texture page and the place of the palette, as the PlayStation has them (TSB and CBA). */
            uint16_t page = 0;
            uint16_t palette = 0;

            /** Horizontal place of the texture page in the video memory, in its units of 16 bits. */
            int PageX() const{return (page & 0xF) * 64;}
            int PageY() const{return ((page >> 4) & 1) * 256;}
            /** Bits of each pixel of the texture: 4, 8 or 16. */
            int Bits() const{return 4 << ((page >> 7) & 3);}
        };

        struct Object{
            std::vector<Vertex> vertices;
            std::vector<Triangle> triangles;
        };

        /**
         * Reads a file.
         *
         * @param[in] data The file.
         * @throws std::runtime_error If it isn't a TMD file, or has polygons of a kind that isn't read.
         */
        explicit TmdFile(const std::vector<uint8_t>& data);

        const std::vector<Object>& GetObjects() const{return objects_;}

    private:

        std::vector<Object> objects_;
};
