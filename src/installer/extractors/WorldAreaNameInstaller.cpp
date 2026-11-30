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

#include "WorldAreaNameInstaller.h"
#include <fstream>
#include <iostream>
#include <boost/filesystem.hpp>
#include "installer/tables/Characters.h"

const size_t WorldAreaNameInstaller::AREA_COUNT = 20;

WorldAreaNameInstaller::WorldAreaNameInstaller(const std::string& data_dir): data_dir_(data_dir){}

std::vector<std::string> WorldAreaNameInstaller::ReadNames(const std::vector<u8>& messages){
    const auto read_word = [&messages](const size_t position){
        return static_cast<size_t>(messages[position] | (messages[position + 1] << 8));
    };
    std::vector<std::string> names;
    if (messages.size() < 2 + AREA_COUNT * 2 || read_word(0) < AREA_COUNT) return names;
    for (size_t area = 0; area < AREA_COUNT; ++ area){
        std::string name;
        size_t position = read_word(2 + area * 2);
        for (; position < messages.size() && messages[position] != 0xFF; ++ position){
            name += ENGLISH_CHARS[messages[position]];
        }
        if (position >= messages.size()) return std::vector<std::string>();
        names.push_back(name);
    }
    return names;
}

void WorldAreaNameInstaller::Install(const std::vector<u8>& messages){
    const std::vector<std::string> names = ReadNames(messages);
    if (names.empty()){
        std::cerr << "[ERROR] The names of the areas of the world map could not be read." << std::endl;
        return;
    }
    boost::filesystem::create_directories(data_dir_ + "world/scripts");
    std::ofstream file(data_dir_ + "world/scripts/world_area_names.lua");
    file << "-- Names of the areas of the world map, by the region of the terrain.\n";
    file << "WorldAreaNames = {\n";
    for (size_t area = 0; area < names.size(); ++ area){
        file << "    [" << area << "] = \"";
        for (const char letter : names[area]){
            if (letter == '"' || letter == '\\') file << '\\';
            file << letter;
        }
        file << "\",\n";
    }
    file << "}\n";
}
