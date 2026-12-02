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

#include <OgreDataStream.h>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

/**
 * Helpers to build the binary data that the file parsers read, in the tests: the tests never use the files of the game.
 */
namespace BinaryData{

    typedef std::vector<uint8_t> Bytes;

    /** Adds a 16 bit value, little endian. */
    inline void Put16(Bytes& out, uint32_t value){
        out.push_back(static_cast<uint8_t>(value & 0xFF));
        out.push_back(static_cast<uint8_t>((value >> 8) & 0xFF));
    }

    /** Adds a 32 bit value, little endian. */
    inline void Put32(Bytes& out, uint32_t value){
        Put16(out, value & 0xFFFF);
        Put16(out, value >> 16);
    }

    /** Adds text in a field of a fixed size, padded with zeros (cut if it's longer). */
    inline void PutText(Bytes& out, const std::string& text, size_t size){
        for (size_t i = 0; i < size; ++ i) out.push_back(i < text.size() ? static_cast<uint8_t>(text[i]) : 0);
    }

    /** A memory stream with a copy of the data, to give to the parsers. */
    inline Ogre::DataStreamPtr Stream(const Bytes& data){
        Ogre::MemoryDataStream* stream = new Ogre::MemoryDataStream(data.size());
        if (!data.empty()) std::memcpy(stream->getPtr(), data.data(), data.size());
        return Ogre::DataStreamPtr(stream);
    }

}
