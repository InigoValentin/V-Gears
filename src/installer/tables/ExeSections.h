/*
 * Copyright (C) 2022 The V-Gears Team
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

#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

/**
 * Reads the sections of ff7.exe, to find its data from the addresses it has in memory.
 */
namespace ExeSections{

    /**
     * Sections of the executable.
     */
    struct Section{
        uint32_t address; ///< Address in memory.
        uint32_t size; ///< Size in memory.
        uint32_t file_offset; ///< Position in the file.
        uint32_t file_size; ///< Size in the file.
        bool code; ///< True if it has code.
    };

    /**
     * Reads a value, little endian.
     */
    template<typename T> inline T Read(const std::vector<uint8_t>& data, const size_t offset){
        T value = 0;
        if (offset + sizeof(T) <= data.size()) std::memcpy(&value, &data[offset], sizeof(T));
        return value;
    }

    /**
     * Gets the position in the file of an address in memory.
     *
     * @return -1 if the address is not in any section.
     */
    inline int64_t FileOffset(const std::vector<Section>& sections, const uint32_t address){
        for (const Section& s : sections){
            if (address >= s.address && address < s.address + s.file_size){
                return static_cast<int64_t>(s.file_offset) + (address - s.address);
            }
        }
        return -1;
    }

    /**
     * The executable loaded in memory: its bytes, sections and the first one with code.
     */
    struct Image{
        std::vector<uint8_t> data;
        std::vector<Section> sections;
        Section code = {0, 0, 0, 0, false};
    };

    /**
     * Reads the executable and its sections.
     *
     * @param[in] path Path to ff7.exe.
     * @param[out] image The executable.
     * @return False if the file couldn't be read or it isn't a 32 bit executable.
     */
    inline bool LoadImage(const std::string& path, Image& image){
        image = Image();
        std::ifstream file(path, std::ios::binary);
        if (!file) return false;
        image.data.assign((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        const std::vector<uint8_t>& data = image.data;
        if (data.size() < 0x100 || data[0] != 'M' || data[1] != 'Z') return false;
        const uint32_t pe = Read<uint32_t>(data, 0x3c);
        if (Read<uint32_t>(data, pe) != 0x00004550 || Read<uint16_t>(data, pe + 4) != 0x14c) return false;
        const uint16_t section_count = Read<uint16_t>(data, pe + 6);
        const uint16_t optional_size = Read<uint16_t>(data, pe + 20);
        const uint32_t image_base = Read<uint32_t>(data, pe + 24 + 28);
        for (uint16_t i = 0; i < section_count; ++ i){
            const size_t h = pe + 24 + optional_size + 40 * i;
            Section s;
            s.size = Read<uint32_t>(data, h + 8);
            s.address = image_base + Read<uint32_t>(data, h + 12);
            s.file_size = Read<uint32_t>(data, h + 16);
            s.file_offset = Read<uint32_t>(data, h + 20);
            s.code = (Read<uint32_t>(data, h + 36) & 0x20) != 0;
            if (s.file_offset + s.file_size > data.size()) return false;
            image.sections.push_back(s);
            if (s.code && image.code.file_size == 0) image.code = s;
        }
        return image.code.file_size >= 0x1000;
    }

}
