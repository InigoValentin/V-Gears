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

#include <iostream>
#include <boost/filesystem.hpp>
#include "FieldTextWriter.h"
#include "WorldTextInstaller.h"

WorldTextInstaller::WorldTextInstaller(const std::string& data_dir): data_dir_(data_dir){}

void WorldTextInstaller::Install(const std::vector<u8>& messages){
    if (messages.size() < 2){
        std::cerr << "[WARNING] The texts of the world map are not valid." << std::endl;
        return;
    }
    // The file is the same as the dialog table of a field, which the writer reads from a section
    // with the offset of the table at the byte 4.
    std::vector<u8> section = {0, 0, 0, 0, 6, 0};
    section.insert(section.end(), messages.begin(), messages.end());
    boost::filesystem::create_directories(data_dir_ + "world");
    FieldTextWriter writer;
    writer.Begin(data_dir_ + "world/texts.xml");
    writer.Write(section, "world");
    writer.End();
}
