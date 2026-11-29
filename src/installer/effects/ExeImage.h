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
#include <string>
#include <utility>
#include <vector>

/**
 * The sections of a 32 bit Windows executable, as they are loaded in memory.
 */
class ExeImage{

    public:

        /**
         * A section of the executable.
         */
        struct Section{

            /**
             * Address where it is loaded.
             */
            uint32_t address;

            /**
             * Its contents, with the size it takes in memory.
             */
            std::vector<uint8_t> data;
        };

        /**
         * Reads an executable.
         *
         * @param[in] path Path of the file.
         * @throws std::runtime_error if it can't be read or it isn't a valid executable.
         */
        explicit ExeImage(const std::string& path);

        /**
         * Makes an image from sections already in memory.
         *
         * @param[in] sections The sections.
         */
        explicit ExeImage(std::vector<Section> sections): sections_(std::move(sections)){}

        /**
         * @return The sections.
         */
        const std::vector<Section>& GetSections() const{return sections_;}

        /**
         * Reads a 32 bit number.
         *
         * @param[in] address Address in memory.
         * @return The number, 0 if the address isn't in a section.
         */
        uint32_t ReadDword(uint32_t address) const;

    private:

        /**
         * The sections.
         */
        std::vector<Section> sections_;
};
