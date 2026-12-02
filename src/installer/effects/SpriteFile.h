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
#include <vector>

/**
 * A sprite file of the battle effects (.s, named .SPT by the game): frames made of quads of a sprite sheet.
 *
 * The layout comes from the code of ff7.exe that loads (0x69E796) and draws (0x5D1F6B) them.
 */
class SpriteFile{

    public:

        /**
         * A quad of a frame.
         */
        struct Quad{
            /** Bit 0 mirrors it horizontally, bit 1 vertically. The meaning of the others is not known. */
            uint32_t flags;
            /** Position of the corner, in units of 8 of the effect. */
            int x, y;
            /** Position in the texture, in pixels. */
            int u, v;
            /** Texture page: tells which texture of the effect it uses, and in bits 5 and 6 how it is blended. */
            uint16_t page;
            /** Palette: its row in the video memory of the original is in bits 6 to 15. */
            uint16_t clut;
            /** Size: pixels in the texture, and units of 8 of the effect. */
            int w, h;
        };

        using Frame = std::vector<Quad>;

        /**
         * Textures a sprite file can use.
         */
        static constexpr unsigned int MAX_PAGES = 4;

        /**
         * Reads a sprite file.
         *
         * @param[in] data Contents of the file.
         * @throws std::runtime_error if it isn't a sprite file.
         */
        explicit SpriteFile(const std::vector<uint8_t>& data);

        /**
         * @return The frames.
         */
        const std::vector<Frame>& GetFrames() const{return frames_;}

        /**
         * @return The texture pages, in the order they appear in the file: the game numbers the textures of the
         * effect that way. Only the first MAX_PAGES.
         */
        const std::vector<uint16_t>& GetPages() const{return pages_;}

    private:

        std::vector<Frame> frames_;

        std::vector<uint16_t> pages_;
};
