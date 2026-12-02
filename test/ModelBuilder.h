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

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include "formats/texture/TexFile.h"

/**
 * Builds the files of a model of the game (skeleton, resource, polygons, texture and animation) with the data that a test
 * gives, so that the tests of the converters of models don't need the ones of the original game.
 */
namespace ModelBuilder{

    typedef std::vector<uint8_t> Bytes;

    inline void Put32(Bytes& b, const uint32_t value){for (int i = 0; i < 4; ++ i) b.push_back(static_cast<uint8_t>((value >> (8 * i)) & 0xFF));}

    inline void PutFloat(Bytes& b, const float value){
        uint32_t bits;
        std::memcpy(&bits, &value, 4);
        Put32(b, bits);
    }

    inline Bytes Text(const std::string& text){return Bytes(text.begin(), text.end());}

    /** A bone of a skeleton: its name, its parent and the names of its RSD files. */
    struct BoneDescription{
        std::string name;
        std::string parent;
        std::vector<std::string> rsd;
    };

    /** A skeleton (HRC). */
    inline Bytes Hrc(const std::string& skeleton, const std::vector<BoneDescription>& bones){
        std::string text = ":HEADER_BLOCK 2\n:SKELETON " + skeleton + "\n:BONES " + std::to_string(bones.size()) + "\n\n";
        for (const BoneDescription& bone : bones){
            text += bone.name + "\n" + bone.parent + "\n1.0\n" + std::to_string(bone.rsd.size());
            for (const std::string& rsd : bone.rsd) text += " " + rsd;
            text += "\n\n";
        }
        return Text(text);
    }

    /** A resource file (RSD) with the polygon file and the textures that it uses. */
    inline Bytes Rsd(const std::string& polygons, const std::vector<std::string>& textures){
        std::string text = "@RSD940102\nPLY=" + polygons + "\nMAT=" + polygons + ".MAT\nGRP=" + polygons + ".GRP\nNTEX="
          + std::to_string(textures.size()) + "\n";
        for (size_t i = 0; i < textures.size(); ++ i) text += "TEX[" + std::to_string(i) + "]=" + textures[i] + "\n";
        return Text(text);
    }

    /** A polygon file (P) with a group of one triangle, that uses the texture 0 if it is textured. */
    inline Bytes PolygonFile(const bool textured){
        Bytes b;
        const uint32_t vertices = 3, polygons = 1, groups = 1;
        uint32_t header[32] = {};
        header[0] = 1;
        header[3] = vertices;       // Vertices.
        header[4] = 1;              // Normals.
        header[6] = vertices;       // Texture coordinates.
        header[7] = vertices;       // Colours of the vertices.
        header[9] = polygons;
        header[13] = groups;
        for (uint32_t value : header) Put32(b, value);
        const float positions[3][3] = {{0, 0, 0}, {10, 0, 0}, {0, 10, 0}};
        for (const auto& position : positions) for (float c : position) PutFloat(b, c);
        for (float c : {0.0f, 0.0f, 1.0f}) PutFloat(b, c);                       // The normal.
        const float uv[3][2] = {{0, 0}, {1, 0}, {0, 1}};
        for (const auto& coordinate : uv) for (float c : coordinate) PutFloat(b, c);
        for (int i = 0; i < 3; ++ i) Put32(b, 0xFFFFFFFFu);                      // White vertices.
        Put32(b, 0xFFFFFFFFu);                                                   // And the colour of the polygon.
        // The definition of the polygon: 12 values of 16 bits (unknown, 3 vertices, 3 normals, 3 edges, 2 unknown).
        const uint16_t polygon[12] = {0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0};
        for (uint16_t value : polygon){b.push_back(value & 0xFF); b.push_back(static_cast<uint8_t>(value >> 8));}
        // The group: 14 values.
        const uint32_t group[14] = {0, 0, polygons, 0, vertices, 0, 0, 0, 0, 0, 0, 0, textured ? 1u : 0u, 0};
        for (uint32_t value : group) Put32(b, value);
        return b;
    }

    /** A TEX file of 2x2 pixels with a palette of 4 colours. */
    inline Bytes Texture(){
        struct Color{uint8_t b, g, r, a;};
        const std::vector<Color> palette = {{0, 0, 255, 255}, {0, 255, 0, 255}, {255, 0, 0, 255}, {255, 255, 255, 255}};
        VGears::TexFile::Header header;
        std::memset(&header, 0, sizeof(header));
        header.version = 1;
        header.image_data.width = 2;
        header.image_data.height = 2;
        header.palette_count = 1;
        header.palette_total_color_count = static_cast<int>(palette.size());
        header.palette_data.flag = 1;
        header.palette_data.colors_per_palette = static_cast<int>(palette.size());
        header.palette_data.total_color_count = static_cast<int>(palette.size());
        Bytes data(sizeof(header));
        std::memcpy(data.data(), &header, sizeof(header));
        for (const Color& c : palette){data.push_back(c.b); data.push_back(c.g); data.push_back(c.r); data.push_back(c.a);}
        for (uint8_t index : {0, 1, 2, 3}) data.push_back(index);
        return data;
    }

    /** An animation (A) with the frames and the rotations of the bones. */
    inline Bytes Animation(const uint32_t frames, const uint32_t bones){
        Bytes data;
        Put32(data, 1);
        Put32(data, frames);
        Put32(data, bones);
        Put32(data, 0);
        for (int i = 0; i < 5; ++ i) Put32(data, 0);
        for (uint32_t frame = 0; frame < frames; ++ frame){
            for (int i = 0; i < 3; ++ i) PutFloat(data, static_cast<float>(frame));
            for (int i = 0; i < 3; ++ i) PutFloat(data, static_cast<float>(frame) * 2);
            for (uint32_t bone = 0; bone < bones; ++ bone) for (int i = 0; i < 3; ++ i) PutFloat(data, static_cast<float>(bone * 10 + i));
        }
        return data;
    }


    /**
     * A skeleton compiled, as the battle models and the spells have it: 12 bytes of header, the number of bones and, at the
     * end, the bones (parent, length and offset of the polygon file; 0 if the bone has none). The first bone has no parent.
     */
    inline Bytes CompiledHrc(const uint32_t bones){
        Bytes data;
        for (int i = 0; i < 3; ++ i) Put32(data, 0);
        Put32(data, bones);
        for (uint32_t bone = 0; bone < bones; ++ bone){
            Put32(data, bone == 0 ? 0xFFFFFFFFu : bone - 1);
            PutFloat(data, -10.0f);
            Put32(data, 4);
        }
        return data;
    }

    /**
     * The animations of a battle model (DA): a count and, for each one, the bones, the frames, the size of its data, a
     * duplicate, the key and the bits of the frames. The first frame has the offset of the root (16 bits each) and the
     * rotations of the bones (12 bits each); the next ones have the changes, which here are all zero (1 bit for a rotation, 8
     * for an offset).
     */
    inline Bytes BattleAnimations(const uint32_t animations, const uint32_t bones, const uint32_t frames){
        std::vector<bool> bits;
        const size_t first = 48 + 36 * bones, next = 24 + 9 * bones;
        bits.assign(first + next * (frames - 1), false);
        Bytes stream((bits.size() + 7) / 8, 0);
        Bytes data;
        Put32(data, animations);
        for (uint32_t i = 0; i < animations; ++ i){
            const uint32_t size = static_cast<uint32_t>(stream.size()) + 5; // The next animation starts 12 bytes after its start + size.
            Put32(data, bones);
            Put32(data, frames);
            Put32(data, size);
            Put32(data, 0);
            data.push_back(0);
            data.insert(data.end(), stream.begin(), stream.end());
        }
        return data;
    }

    /** The scripts of the animations of a battle model: a header, the table of offsets and scripts that just return. */
    inline Bytes BattleScript(const bool party){
        Bytes data(0x68, 0);
        const uint32_t scripts = party ? 74 : 32, start = 0x68 + scripts * 4;
        for (uint32_t i = 0; i < scripts; ++ i) Put32(data, start);
        data.push_back(0xFF);
        return data;
    }

    /**
     * A TEX file with several palettes: each one has the given number of colours, and the pixel (x, y) uses the colour
     * (x + y) of the palette. The colours differ in each palette.
     */
    inline Bytes Palettised(const uint32_t width, const uint32_t height, const uint32_t palettes, const uint32_t colours){
        VGears::TexFile::Header header;
        std::memset(&header, 0, sizeof(header));
        header.version = 1;
        header.image_data.width = static_cast<int>(width);
        header.image_data.height = static_cast<int>(height);
        header.palette_count = static_cast<int>(palettes);
        header.palette_total_color_count = static_cast<int>(colours);
        header.palette_data.flag = 1;
        header.palette_data.total_color_count = static_cast<int>(palettes * colours);
        header.palette_data.colors_per_palette = static_cast<int>(colours);
        Bytes data(sizeof(header));
        std::memcpy(data.data(), &header, sizeof(header));
        for (uint32_t palette = 0; palette < palettes; ++ palette){
            for (uint32_t colour = 0; colour < colours; ++ colour){
                data.push_back(static_cast<uint8_t>(colour * 16));
                data.push_back(static_cast<uint8_t>(palette * 16));
                data.push_back(static_cast<uint8_t>(255 - colour));
                data.push_back(255);
            }
        }
        for (uint32_t y = 0; y < height; ++ y) for (uint32_t x = 0; x < width; ++ x) data.push_back(static_cast<uint8_t>((x + y) % colours));
        return data;
    }
}
