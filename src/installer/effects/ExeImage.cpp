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
#include "ExeImage.h"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace{

    /**
     * Biggest address space accepted for the executable.
     */
    constexpr uint32_t MAX_ADDRESS = 0x04000000;

    uint32_t Read(const std::vector<uint8_t>& data, size_t offset, size_t bytes){
        if (offset + bytes > data.size()) throw std::runtime_error("The executable is truncated.");
        uint32_t value = 0;
        for (size_t i = 0; i < bytes; i ++) value |= static_cast<uint32_t>(data[offset + i]) << (8 * i);
        return value;
    }
}

ExeImage::ExeImage(const std::string& path){
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("Can't open " + path);
    const std::vector<uint8_t> data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (Read(data, 0, 2) != 0x5A4D) throw std::runtime_error("Not an executable: " + path);
    const size_t pe = Read(data, 0x3C, 4);
    if (Read(data, pe, 4) != 0x00004550) throw std::runtime_error("Not a Windows executable: " + path);
    const uint32_t count = Read(data, pe + 6, 2);
    const size_t optional = pe + 24;
    if (Read(data, optional, 2) != 0x010B) throw std::runtime_error("Not a 32 bit executable: " + path);
    const uint32_t base = Read(data, optional + 28, 4);
    size_t header = optional + Read(data, pe + 20, 2);
    for (uint32_t i = 0; i < count; i ++, header += 40){
        const uint32_t virtual_size = Read(data, header + 8, 4);
        const uint32_t address = base + Read(data, header + 12, 4);
        const uint32_t raw_size = Read(data, header + 16, 4);
        const uint32_t raw_offset = Read(data, header + 20, 4);
        const uint32_t size = std::max(virtual_size, raw_size);
        if (size == 0) continue;
        if (address >= MAX_ADDRESS || size > MAX_ADDRESS - address)
            throw std::runtime_error("Invalid section in " + path);
        if (raw_offset > data.size() || raw_size > data.size() - raw_offset)
            throw std::runtime_error("The executable is truncated.");
        Section section{address, std::vector<uint8_t>(size, 0)};
        std::copy_n(data.begin() + raw_offset, raw_size, section.data.begin());
        sections_.push_back(std::move(section));
    }
    if (sections_.empty()) throw std::runtime_error("No sections in " + path);
}

uint32_t ExeImage::ReadDword(uint32_t address) const{
    for (const Section& section : sections_){
        if (address < section.address || address - section.address + 4 > section.data.size()) continue;
        return Read(section.data, address - section.address, 4);
    }
    return 0;
}
