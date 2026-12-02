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

#pragma once

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>
#include "BinaryData.h"

/**
 * Builds a field of the game (the file of flevel.lgp) with its nine sections, so the installers can read it.
 */
namespace FieldBuilder{

    using BinaryData::Bytes;

    /** The section of the script: one entity ("Door") with a script that only returns, and the given instructions. */
    inline Bytes Script(const Bytes& instructions = Bytes()){
        Bytes script(104, 0);
        script[0] = 0x02; script[1] = 0x05; script[2] = 1; script[9] = 2;
        script[32] = 'D'; script[33] = 'o'; script[34] = 'o'; script[35] = 'r';
        for (size_t i = 0; i < 32; ++ i) script[40 + i * 2] = 104;
        script.insert(script.end(), instructions.begin(), instructions.end());
        script.push_back(0);
        script[4] = static_cast<uint8_t>(script.size());
        script[5] = static_cast<uint8_t>(script.size() >> 8);
        return script;
    }

    /** The triggers: the gateway 0 goes to the given field, and the others are not used. */
    inline Bytes Triggers(const unsigned destination){
        Bytes d(56, 0);
        for (int g = 0; g < 12; ++ g){
            Bytes gateway(24, 0);
            const unsigned field = g == 0 ? destination : 32767;
            gateway[18] = field & 0xFF; gateway[19] = (field >> 8) & 0xFF;
            d.insert(d.end(), gateway.begin(), gateway.end());
        }
        d.insert(d.end(), 12 * 16 + 12 + 12 * 16, 0);
        return d;
    }

    /** The walkmesh: one triangle. */
    inline Bytes Walkmesh(){
        Bytes d;
        BinaryData::Put32(d, 1);
        const int vertices[9] = {100, 0, 0, 0, 100, 0, 0, 0, 100};
        for (int v = 0; v < 3; ++ v){
            for (int c = 0; c < 3; ++ c) BinaryData::Put16(d, static_cast<uint16_t>(vertices[v * 3 + c]));
            BinaryData::Put16(d, 0);
        }
        BinaryData::Put16(d, 1); BinaryData::Put16(d, 2); BinaryData::Put16(d, 3);
        return d;
    }

    /** The background: one enabled layer and no sprites. */
    inline Bytes Background(){
        Bytes d;
        BinaryData::Put16(d, 0); BinaryData::Put16(d, 1);
        d.push_back(1);
        BinaryData::PutText(d, "PALETTE", 7);
        d.insert(d.end(), 20, 0);
        BinaryData::Put16(d, 0); BinaryData::Put16(d, 0);
        BinaryData::PutText(d, "BACK", 4);
        BinaryData::Put16(d, 320); BinaryData::Put16(d, 240); BinaryData::Put16(d, 0); BinaryData::Put16(d, 0);
        BinaryData::Put16(d, 0); BinaryData::Put16(d, 0);
        for (int layer = 1; layer < 4; ++ layer) d.push_back(0);
        BinaryData::PutText(d, "TEXTURE", 7);
        for (int page = 0; page < 42; ++ page) BinaryData::Put16(d, 0);
        BinaryData::PutText(d, "END", 3);
        return d;
    }

    /** A field with the nine sections. */
    inline Bytes Field(const Bytes& script, const Bytes& triggers){
        Bytes camera(0x26, 0);
        Bytes models;
        BinaryData::Put16(models, 0); BinaryData::Put16(models, 0); BinaryData::Put16(models, 512);
        Bytes palette;
        BinaryData::Put32(palette, 10);
        for (int i = 0; i < 4; ++ i) BinaryData::Put16(palette, 0);
        const std::vector<Bytes> sections = {script, camera, models, palette, Walkmesh(), Bytes(), Bytes(), triggers, Background()};
        Bytes file;
        BinaryData::Put16(file, 0);
        BinaryData::Put32(file, 9);
        size_t offset = 2 + 4 + 9 * 4;
        for (const Bytes& section : sections){
            BinaryData::Put32(file, static_cast<uint32_t>(offset));
            offset += 4 + section.size();
        }
        for (const Bytes& section : sections){
            BinaryData::Put32(file, static_cast<uint32_t>(section.size()));
            file.insert(file.end(), section.begin(), section.end());
        }
        BinaryData::PutText(file, "FINAL FANTASY7", 14);
        return file;
    }

    /** The data as the files of the fields have it: the size, and the LZS data (here all literals: a flag of 0xFF for each 8). */
    inline Bytes Lzs(const Bytes& payload){
        Bytes data;
        for (size_t i = 0; i < payload.size(); i += 8){
            data.push_back(0xFF);
            const size_t end = std::min(payload.size(), i + 8);
            data.insert(data.end(), payload.begin() + i, payload.begin() + end);
        }
        Bytes file;
        BinaryData::Put32(file, static_cast<uint32_t>(data.size()));
        file.insert(file.end(), data.begin(), data.end());
        return file;
    }

}
