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

#include <fstream>
#include <iostream>
#include <boost/filesystem.hpp>
#include "installer/extractors/SubmarineInstaller.h"
#include "installer/formats/TexFile.h"

namespace{

    const std::string TEXTURE_EXTENSION = ".tex";
}

SubmarineInstaller::SubmarineInstaller(const std::string& data_dir): data_dir_(data_dir){}

std::string SubmarineInstaller::OutputDir() const{return data_dir_ + "minigame/submarine/";}

void SubmarineInstaller::Install(WorldArchive& archive, const SubmarineExe::Tables& exe){
    try{
        boost::filesystem::create_directories(OutputDir());
        for (const VGears::LGPArchive::FileEntry& entry : archive.Entries()){
            const std::string name = WorldArchive::LowerName(entry);
            if (name.size() <= TEXTURE_EXTENSION.size() || !archive.Contains(entry)) continue;
            if (name.compare(name.size() - TEXTURE_EXTENSION.size(), TEXTURE_EXTENSION.size(), TEXTURE_EXTENSION) != 0) continue;
            try{
                TexFile texture(archive.Open(entry));
                // The black of the pictures is the hole of the original.
                texture.ApplyColourKey();
                texture.SavePng(OutputDir() + "submarine_" + name.substr(0, name.size() - TEXTURE_EXTENSION.size()) + ".png", 0);
            }
            catch (const std::exception& ex){
                std::cerr << "[ERROR] Submarine texture " << name << ": " << ex.what() << std::endl;
            }
        }
        std::ofstream script(OutputDir() + "submarine.lua");
        script << SubmarineExe::ToLua(exe);
        if (!script) std::cerr << "[ERROR] Could not write submarine.lua" << std::endl;
    }
    catch (const std::exception& ex){
        std::cerr << "[ERROR] Converting the submarine minigame: " << ex.what() << std::endl;
    }
}
