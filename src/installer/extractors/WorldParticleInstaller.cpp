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

#include "installer/extractors/WorldParticleInstaller.h"
#include <iostream>
#include <boost/filesystem.hpp>

namespace{

    /// Table of the types of particle: 4 bytes each, the first frame and if it lies on the ground.
    const uint32_t TYPES_ADDRESS = 0x95EC78;
    const unsigned int TYPE_COUNT = 60;
    /// Table of the frames, 12 bytes each, of which 9 are used.
    const uint32_t FRAMES_ADDRESS = 0x95ED68;
    const unsigned int FRAME_COUNT = 145;
    const unsigned int FRAME_SIZE = 12;
    const unsigned int FRAME_VALUES = 9;
}

WorldParticleInstaller::WorldParticleInstaller(const std::string& data_dir): data_dir_(data_dir){}

void WorldParticleInstaller::Install(const std::string& exe_path){
    ExeSections::Image image;
    std::unique_ptr<TiXmlElement> particles;
    if (ExeSections::LoadImage(exe_path, image)) particles = CreateParticles(image);
    if (!particles){
        std::cerr << "[WARNING] Can't read the particles of the world map from ff7.exe." << std::endl;
        return;
    }
    boost::filesystem::create_directories(data_dir_ + "world");
    TiXmlDocument doc;
    doc.LinkEndChild(new TiXmlDeclaration("1.0", "", ""));
    doc.LinkEndChild(particles.release());
    doc.SaveFile(data_dir_ + "world/particles.xml");
}

std::unique_ptr<TiXmlElement> WorldParticleInstaller::CreateParticles(const ExeSections::Image& image){
    const int64_t types = ExeSections::FileOffset(image.sections, TYPES_ADDRESS);
    const int64_t frames = ExeSections::FileOffset(image.sections, FRAMES_ADDRESS);
    if (types < 0 || frames < 0
      || types + TYPE_COUNT * 4 > static_cast<int64_t>(image.data.size())
      || frames + FRAME_COUNT * FRAME_SIZE > static_cast<int64_t>(image.data.size())) return nullptr;
    std::unique_ptr<TiXmlElement> root(new TiXmlElement("particles"));
    for (unsigned int i = 0; i < TYPE_COUNT; ++ i){
        std::unique_ptr<TiXmlElement> type(new TiXmlElement("type"));
        type->SetAttribute("frame", image.data[types + i * 4]);
        type->SetAttribute("flat", image.data[types + i * 4 + 1]);
        root->LinkEndChild(type.release());
    }
    for (unsigned int i = 0; i < FRAME_COUNT; ++ i){
        std::string values;
        for (unsigned int v = 0; v < FRAME_VALUES; ++ v){
            values += (v > 0 ? " " : "") + std::to_string(image.data[frames + i * FRAME_SIZE + v]);
        }
        std::unique_ptr<TiXmlElement> frame(new TiXmlElement("frame"));
        frame->SetAttribute("values", values);
        root->LinkEndChild(frame.release());
    }
    return root;
}
