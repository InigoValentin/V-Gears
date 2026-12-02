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
#include "WorldEncounterInstaller.h"

namespace{

    /**
     * Size of the data before the records of the encounters.
     */
    const unsigned int HEADER_SIZE = 0xA0;

    /**
     * Number of battles with Yuffie at the start of the header: a level and a battle, 16 bits each.
     */
    const unsigned int YUFFIE_COUNT = 8;

    /**
     * Where the ratings of the Chocobos start in the header (before them, the battles with Yuffie), and how
     * many there are: a battle and a rating, 16 bits each.
     */
    const unsigned int CHOCOBO_OFFSET = 0x20;
    const unsigned int CHOCOBO_COUNT = 32;

    /**
     * Number of records of encounters.
     */
    const unsigned int RECORD_COUNT = 64;

    /**
     * Size of a record of encounters.
     */
    const unsigned int RECORD_SIZE = 32;

    /**
     * Walkability types that select each of the 4 terrain groups of every region. This table is
     * in the executable of the game, not in the data files. The region of a triangle is
     * (location & 0x1F), and a region over 15 is 15.
     */
    const unsigned int TERRAIN_TYPES[16][4] = {
      {0, 9, 0, 17}, {0, 0, 0, 17}, {0, 9, 1, 17}, {0, 20, 0, 17},
      {0, 9, 8, 17}, {0, 0, 25, 17}, {0, 9, 19, 17}, {0, 0, 1, 17},
      {0, 0, 1, 17}, {0, 9, 14, 17}, {0, 9, 25, 17}, {0, 10, 9, 17},
      {0, 9, 25, 17}, {0, 0, 8, 11}, {0, 0, 8, 0}, {0, 0, 1, 0}
    };
}

WorldEncounterInstaller::WorldEncounterInstaller(const std::string& data_dir): data_dir_(data_dir){}

void WorldEncounterInstaller::Install(const std::vector<u8>& data){
    std::unique_ptr<TiXmlElement> encounters = CreateEncounters(data);
    if (!encounters){
        std::cerr << "ENC_W.BIN has an unexpected size." << std::endl;
        return;
    }
    boost::filesystem::create_directories(data_dir_ + "world");
    TiXmlDocument doc;
    doc.LinkEndChild(new TiXmlDeclaration("1.0", "", ""));
    doc.LinkEndChild(encounters.release());
    doc.SaveFile(data_dir_ + "world/world_encounters.xml");
}

std::unique_ptr<TiXmlElement> WorldEncounterInstaller::CreateEncounters(const std::vector<u8>& data){
    if (data.size() < HEADER_SIZE + RECORD_COUNT * RECORD_SIZE) return nullptr;
    std::unique_ptr<TiXmlElement> root(new TiXmlElement("world_encounters"));
    for (unsigned int region = 0; region < 16; ++ region){
        for (unsigned int group = 0; group < 4; ++ group){
            const unsigned int offset = HEADER_SIZE + (region * 4 + group) * RECORD_SIZE;
            std::unique_ptr<TiXmlElement> record(new TiXmlElement("record"));
            record->SetAttribute("region", region);
            record->SetAttribute("terrain", TERRAIN_TYPES[region][group]);
            record->SetAttribute("enabled", data[offset] & 0x01);
            record->SetAttribute("rate", data[offset + 1]);
            std::string words;
            for (unsigned int w = 1; w < 16; ++ w){
                const unsigned int word = data[offset + w * 2] | (data[offset + w * 2 + 1] << 8);
                words += (w > 1 ? " " : "") + std::to_string(word);
            }
            record->SetAttribute("words", words);
            root->LinkEndChild(record.release());
        }
    }
    // The first table of the header: the battles with Yuffie, by the level of Cloud (the battle of the first
    // entry whose level isn't under his).
    for (unsigned int entry = 0; entry < YUFFIE_COUNT; ++ entry){
        std::unique_ptr<TiXmlElement> yuffie(new TiXmlElement("yuffie"));
        yuffie->SetAttribute("level", data[entry * 4] | (data[entry * 4 + 1] << 8));
        yuffie->SetAttribute("battle", (data[entry * 4 + 2] | (data[entry * 4 + 3] << 8)) & 0x3FF);
        root->LinkEndChild(yuffie.release());
    }
    // The second table of the header: the rating of the Chocobo of the battles that have one, a number from
    // which the game works out what the Chocobo is like.
    for (unsigned int entry = 0; entry < CHOCOBO_COUNT; ++ entry){
        const unsigned int offset = CHOCOBO_OFFSET + entry * 4;
        const unsigned int battle = data[offset] | (data[offset + 1] << 8);
        if (battle == 0 || battle >= 1024) continue;
        std::unique_ptr<TiXmlElement> chocobo(new TiXmlElement("chocobo"));
        chocobo->SetAttribute("battle", battle);
        chocobo->SetAttribute("rating", data[offset + 2] | (data[offset + 3] << 8));
        root->LinkEndChild(chocobo.release());
    }
    return root;
}
