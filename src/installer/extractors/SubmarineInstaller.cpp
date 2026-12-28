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
                const std::string stem = name.substr(0, name.size() - TEXTURE_EXTENSION.size());
                const std::string base = ImageDir() + "submarine_" + stem;
                texture.SavePng(base + ".png", 0);
                // The pictures say which of the palettes of the texture they use (the colours of the panels and of
                // the texts change with it), so the quarters of the textures are saved with all of them: the first
                // is the plain name and the others have _p and its number.
                const bool quarter =
                  (stem.size() == 4 && stem.compare(0, 3, "hud") == 0) || (stem.size() == 5 && stem.compare(0, 4, "text") == 0);
                if (quarter) for (unsigned int palette = 1; palette < texture.GetPaletteCount(); ++ palette){
                    texture.SavePng(base + "_p" + std::to_string(palette) + ".png", palette);
                }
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
