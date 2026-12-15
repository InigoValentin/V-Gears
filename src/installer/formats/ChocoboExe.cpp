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

#include <cctype>
#include "installer/formats/ChocoboExe.h"

namespace ChocoboExe{

    namespace{

        const uint32_t CLASS_TABLE = 0x96baa0;
        /** The two "mov eax, number" of the function that returns the guide, for the long and the short track. */
        const uint32_t SPRINT_LONG = 0x7684f9;
        const uint32_t SPRINT_SHORT = 0x768500;
        const uint8_t MOV_EAX = 0xb8;
    }

    namespace{

        /** Where the list of the file names of the models starts (the first is CD.hrc) and the most it takes. */
        const uint32_t MODEL_LIST = 0x962808;
        const uint32_t MODEL_LIST_SIZE = 0x400;

        std::string Lower(std::string text){
            for (char& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            return text;
        }

        /** Reads the models: HRC names, each followed by its animations (the names of 2 letters). */
        std::vector<Model> ReadModels(const ExeImage& exe){
            std::vector<Model> models;
            for (const ExeImage::Section& section : exe.GetSections()){
                if (MODEL_LIST < section.address || MODEL_LIST + MODEL_LIST_SIZE > section.address + section.data.size())
                    continue;
                size_t position = MODEL_LIST - section.address;
                const size_t end = position + MODEL_LIST_SIZE;
                while (position < end){
                    std::string text;
                    while (position < end && section.data[position] != 0) text += static_cast<char>(section.data[position ++]);
                    while (position < end && section.data[position] == 0) ++ position;
                    if (text.find('\\') != std::string::npos){
                        // The paths are other models (of the effects): they have no place in the list.
                        if (text.find("ch_chr") != std::string::npos) break;
                        continue;
                    }
                    text = Lower(text);
                    if (text.size() == 6 && text.compare(2, 4, ".hrc") == 0){
                        Model model;
                        model.name = text.substr(0, 2);
                        models.push_back(model);
                    }
                    else if (text.size() == 6 && text.compare(2, 4, ".anm") == 0 && !models.empty())
                        models.back().animations.push_back(text.substr(0, 2));
                    else if (!models.empty()) break;
                }
            }
            return models;
        }
    }

    Tables Read(const ExeImage& exe){
        Tables tables;
        if ((exe.ReadDword(SPRINT_LONG) & 0xff) != MOV_EAX || (exe.ReadDword(SPRINT_SHORT) & 0xff) != MOV_EAX)
            return tables;
        tables.sprint_guide = {
          static_cast<int>(exe.ReadDword(SPRINT_LONG + 1)), static_cast<int>(exe.ReadDword(SPRINT_SHORT + 1))
        };
        for (int i = 0; i < CLASSES; ++ i){
            const uint32_t low = exe.ReadDword(CLASS_TABLE + i * 8);
            const uint32_t high = exe.ReadDword(CLASS_TABLE + i * 8 + 4);
            ClassStats stats;
            stats.dash_base = static_cast<int>(low & 0xffff);
            stats.dash_range = static_cast<int>(low >> 16);
            stats.run_base = static_cast<int>(high & 0xffff);
            stats.run_range = static_cast<int>(high >> 16);
            tables.classes.push_back(stats);
        }
        // A wrong version of the executable would give numbers that are no speeds.
        for (const ClassStats& stats : tables.classes)
            if (stats.dash_base < 1000 || stats.dash_base > 10000 || stats.run_base < 1000 || stats.run_base > 10000)
                return tables;
        tables.models = ReadModels(exe);
        tables.valid = tables.sprint_guide[0] > 0 && tables.sprint_guide[1] > 0 && !tables.models.empty();
        return tables;
    }
}
