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

#include "installer/effects/SpriteFile.h"
#include <algorithm>
#include <stdexcept>

namespace{

    constexpr size_t HEADER_SIZE = 8;
    constexpr size_t FRAME_HEADER_SIZE = 4;
    constexpr size_t QUAD_SIZE = 20;
}

SpriteFile::SpriteFile(const std::vector<uint8_t>& data){
    const auto read16 = [&](size_t at){return static_cast<uint16_t>(data[at] | (data[at + 1] << 8));};
    const auto read_signed = [&](size_t at){return static_cast<int>(static_cast<int16_t>(read16(at)));};
    const auto read32 = [&](size_t at){return read16(at) | (static_cast<uint32_t>(read16(at + 2)) << 16);};
    // "#" and a space, then the number of frames at 4.
    if (data.size() < HEADER_SIZE || data[0] != 0x23 || data[1] != 0x20)
        throw std::runtime_error("Not a sprite file.");
    const uint32_t count = read32(4);
    size_t at = HEADER_SIZE;
    // Each frame has two numbers, the second is the number of quads, and then the quads.
    for (uint32_t i = 0; i < count; i ++){
        if (data.size() - at < FRAME_HEADER_SIZE) throw std::runtime_error("The sprite file is truncated.");
        const int quads = read_signed(at + 2);
        at += FRAME_HEADER_SIZE;
        if (quads < 0 || static_cast<size_t>(quads) > (data.size() - at) / QUAD_SIZE)
            throw std::runtime_error("The sprite file is truncated.");
        Frame frame;
        for (int q = 0; q < quads; q ++, at += QUAD_SIZE){
            const Quad quad{
              read32(at), read_signed(at + 4), read_signed(at + 6), read_signed(at + 8), read_signed(at + 10),
              read16(at + 12), read16(at + 14), data[at + 16], data[at + 18]
            };
            if (pages_.size() < MAX_PAGES && std::find(pages_.begin(), pages_.end(), quad.page) == pages_.end())
                pages_.push_back(quad.page);
            frame.push_back(quad);
        }
        frames_.push_back(frame);
    }
    if (at != data.size() || frames_.empty()) throw std::runtime_error("The sprite file has an unknown layout.");
}
