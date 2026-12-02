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

#pragma once

#include <string>
#include <utility>
#include <vector>
#include "common/TypeDefine.h"

/**
 * Builds an LGP archive in memory, for the tests of the code that reads the archives of the game.
 */
namespace LgpBuilder{

    typedef std::vector<u8> Bytes;

    inline void Put16(Bytes& b, unsigned v){b.push_back(v & 0xFF); b.push_back((v >> 8) & 0xFF);}

    inline void Put32(Bytes& b, unsigned v){Put16(b, v & 0xFFFF); Put16(b, v >> 16);}

    inline void PutText(Bytes& b, const std::string& text, size_t size){
        for (size_t i = 0; i < size; ++ i) b.push_back(i < text.size() ? static_cast<u8>(text[i]) : 0);
    }

    // An LGP archive with the files: header, file table, the lookup table, no conflicts, and then each file.
    inline Bytes Lgp(const std::vector<std::pair<std::string, std::string>>& files){
        size_t offset = 16 + 27 * files.size() + 30 * 30 * 4 + 2;
        Bytes lgp;
        Put16(lgp, 0);
        PutText(lgp, "SQUARESOFT", 10);
        Put32(lgp, static_cast<unsigned>(files.size()));
        for (const auto& file : files){
            PutText(lgp, file.first, 20);
            Put32(lgp, static_cast<unsigned>(offset));
            lgp.push_back(14);
            Put16(lgp, 0);
            offset += 24 + file.second.size();
        }
        lgp.resize(lgp.size() + 30 * 30 * 4, 0);
        Put16(lgp, 0);
        for (const auto& file : files){
            PutText(lgp, file.first, 20);
            Put32(lgp, static_cast<unsigned>(file.second.size()));
            lgp.insert(lgp.end(), file.second.begin(), file.second.end());
        }
        return lgp;
    }

}
