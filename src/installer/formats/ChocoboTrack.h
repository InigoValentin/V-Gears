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

/**
 * The tracks of the chocobo race (chocobo.wat of data/minigame/chocobo.lgp).
 *
 * The file has two tracks, one after the other: the long one and the short one. Each is a run of sections, most of
 * them with a tag (a letter for the track, L or S, and a name) and the number of records as a 16 bit number:
 *
 * - The number of guides, and the guides: two points (x, y, z and a padding, 16 bits each), the left and the right
 *   side of the track, and 8 more bytes.
 * - GUIDE (tag only), the same number of 8 byte entries of the map of the track (the lanes of the racers).
 * - MAPPOINTE and a number: that many 16 bit numbers. MAPTABLE and a number: that many 32 bit numbers.
 * - DOMEG3 and a number: the polygons of the sky, 36 bytes each.
 * - DG3 and a number: triangles of 28 bytes: three vertices of 8 bytes (x, y, z, and two bytes of colour), the
 *   colour of the first vertex (red, green, blue) and the code of the polygon of the PlayStation (0x30, or 0x32
 *   if it is translucent). The number is the capacity: the file has the triangles first, and after them what was
 *   in the memory of the tool that wrote it. The polygons have no texture: each vertex has its colour, and the
 *   race (ff7.exe, 0x7630b4) takes them from the bytes of the record: the first vertex from bytes 24 to 26, the
 *   second from bytes 6, 7 and 14, the third from bytes 22, 23 and 15.
 * - DG4 and a number: quads of 40 bytes: four vertices of 8 bytes, eight bytes of colour and the code (0x38, or
 *   0x3a if it is translucent). The colours of the vertices (ff7.exe, 0x7632c4) are the bytes 36 to 38, 22, 23 and
 *   15, 30, 31 and 35, and 32 to 34.
 * - SPRITE and a number: the sprites of the scenery, 40 bytes each.
 *
 * The coordinates are the ones of the PlayStation, with y down; the tracks are within 20000 units of the origin.
 */
namespace ChocoboTrack{

    /** A triangle or a quad of the track. */
    struct Polygon{
        /** The vertices (x, y, z); only the first three are used by a triangle. */
        std::array<std::array<int16_t, 3>, 4> vertices{};
        /** The colour of the polygon, the one of its first vertex. */
        std::array<uint8_t, 3> colour{};
        /** The colours of the vertices (red, green, blue); only the first three are used by a triangle. */
        std::array<std::array<uint8_t, 3>, 4> colours{};
        bool quad = false;
        bool translucent = false;
    };

    /** A cross section of the track. */
    struct Guide{
        std::array<int16_t, 3> left{};
        std::array<int16_t, 3> right{};
        /** The bytes after the points. */
        std::array<uint8_t, 8> extra{};
    };

    struct Track{
        std::vector<Guide> guides;
        /**
         * The map of the track, 8 bytes for each guide: for each of the four skill levels, the lane (0 to 255) that the
         * computer racers prefer, and then the change of the speed there (signed, in 1024ths).
         */
        std::vector<std::array<uint8_t, 8>> lanes;
        std::vector<Polygon> polygons;
        /** The sky. */
        std::vector<Polygon> dome;
        /** The 40 bytes of each sprite of the scenery. */
        std::vector<std::array<uint8_t, 40>> sprites;
    };

    /**
     * Reads the tracks of the file.
     *
     * @param[in] data The file.
     * @return The long track and the short one.
     * @throw std::runtime_error If the file is not what it is expected to be.
     */
    std::array<Track, 2> Read(const std::vector<uint8_t>& data);
}
