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

std::string SubmarineInstaller::ImageDir() const{return data_dir_ + "ui/images/submarine/";}

void SubmarineInstaller::Install(
  WorldArchive& archive, const SubmarineExe::Tables& exe, const std::vector<SubmarineHud::Piece>& hud
){
    try{
        boost::filesystem::create_directories(OutputDir());
        boost::filesystem::create_directories(ImageDir());
        for (const VGears::LGPArchive::FileEntry& entry : archive.Entries()){
            const std::string name = WorldArchive::LowerName(entry);
            if (name.size() <= TEXTURE_EXTENSION.size() || !archive.Contains(entry)) continue;
            if (name.compare(name.size() - TEXTURE_EXTENSION.size(), TEXTURE_EXTENSION.size(), TEXTURE_EXTENSION) != 0) continue;
            try{
                TexFile texture(archive.Open(entry));
                // The black of the pictures is the hole of the original.
                texture.ApplyColourKey();
                texture.SavePng(ImageDir() + "submarine_" + name.substr(0, name.size() - TEXTURE_EXTENSION.size()) + ".png", 0);
            }
            catch (const std::exception& ex){
                std::cerr << "[ERROR] Submarine texture " << name << ": " << ex.what() << std::endl;
            }
        }
        std::ofstream script(OutputDir() + "submarine.lua");
        std::string text = SubmarineExe::ToLua(exe);
        if (!hud.empty()){
            // The pictures go at the end of the table of the data.
            const size_t end = text.rfind("}");
            if (end != std::string::npos) text.insert(end, SubmarineHud::ToLua(hud));
        }
        script << text;
        if (!script) std::cerr << "[ERROR] Could not write submarine.lua" << std::endl;
    }
    catch (const std::exception& ex){
        std::cerr << "[ERROR] Converting the submarine minigame: " << ex.what() << std::endl;
    }
}
