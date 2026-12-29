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
#include <OgreColourValue.h>
#include <OgreImage.h>
#include "installer/extractors/ArenaInstaller.h"

ArenaInstaller::ArenaInstaller(const std::string& data_dir): data_dir_(data_dir){}

void ArenaInstaller::Install(const ArenaData::Data& data){
    try{
        boost::filesystem::create_directories(data_dir_ + "battle/");
        boost::filesystem::create_directories(data_dir_ + "ui/images/arena/");
        std::ofstream script(data_dir_ + "battle/arena.lua");
        script << ArenaData::ToLua(data);
        if (!script) std::cerr << "[ERROR] Could not write arena.lua" << std::endl;
        const size_t side = ArenaData::SYMBOL_SIZE;
        for (size_t symbol = 0; symbol < data.pictures.size(); ++ symbol){
            Ogre::Image image(Ogre::PF_R8G8B8A8_UINT, side, side);
            image.setTo(Ogre::ColourValue::ZERO);
            const std::vector<uint8_t>& picture = data.pictures[symbol];
            for (size_t y = 0; y < side; ++ y){
                for (size_t x = 0; x < side; ++ x){
                    const uint8_t* pixel = &picture[(y * side + x) * 4];
                    image.setColourAt(
                      Ogre::ColourValue(pixel[0] / 255.0f, pixel[1] / 255.0f, pixel[2] / 255.0f, pixel[3] / 255.0f), x, y, 0
                    );
                }
            }
            char name[16];
            snprintf(name, sizeof(name), "symbol_%02d", static_cast<int>(symbol));
            image.save(data_dir_ + "ui/images/arena/" + name + ".png");
        }
    }
    catch (const std::exception& ex){
        std::cerr << "[ERROR] Converting the arena: " << ex.what() << std::endl;
    }
}
