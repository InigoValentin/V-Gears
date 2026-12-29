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

#include <sstream>
#include <stdexcept>
#include "installer/formats/ArenaData.h"
#include "installer/formats/BinGZipFile.h"

namespace{

    /** Texts of the arena (32 bytes each): "Earned Battle Points", "Then, go for it!" and the handicaps. */
    const uint32_t TEXT_EARNED = 0x9102a8;
    const uint32_t TEXT_GO_FOR_IT = 0x9102c8;
    const uint32_t TEXT_HANDICAPS = 0x9102e8;
    const uint32_t TEXT_SIZE = 32;

    /** The palette of each symbol, one byte each. */
    const uint32_t PALETTES = 0x910230;

    /** The TIM of the pictures and the reels are the first two files of CO.BIN. */
    const u32 FILE_PICTURES = 0;
    const u32 FILE_REELS = 1;

    uint8_t ReadByte(const ExeImage& exe, const uint32_t address){
        for (const ExeImage::Section& section : exe.GetSections()){
            if (address >= section.address && address - section.address < section.data.size())
                return section.data[address - section.address];
        }
        throw std::runtime_error("ff7.exe doesn't have the tables of the arena");
    }

    /** Reads a text in the encoding of the game, without the spaces that centre it. */
    std::string ReadText(const ExeImage& exe, const uint32_t address){
        std::string text;
        for (uint32_t i = 0; i < TEXT_SIZE; ++ i){
            const uint8_t code = ReadByte(exe, address + i);
            if (code == 0xFF) break;
            text += code < 0x5F ? static_cast<char>(code + 0x20) : '?';
        }
        const size_t first = text.find_first_not_of(' ');
        if (first == std::string::npos) return "";
        return text.substr(first, text.find_last_not_of(' ') - first + 1);
    }

    /** The colour of a PSX 16 bit pixel, as RGBA. Black is the hole. */
    void Colour(const uint16_t value, uint8_t* out){
        out[0] = static_cast<uint8_t>((value & 31) * 255 / 31);
        out[1] = static_cast<uint8_t>(((value >> 5) & 31) * 255 / 31);
        out[2] = static_cast<uint8_t>(((value >> 10) & 31) * 255 / 31);
        out[3] = value == 0 ? 0 : 255;
    }
}

namespace ArenaData{

    Data ReadExe(const ExeImage& exe){
        Data data;
        data.earned_points = ReadText(exe, TEXT_EARNED);
        data.go_for_it = ReadText(exe, TEXT_GO_FOR_IT);
        for (size_t i = 0; i < SYMBOLS; ++ i){
            data.handicaps.push_back(ReadText(exe, TEXT_HANDICAPS + TEXT_SIZE * static_cast<uint32_t>(i)));
            data.palettes.push_back(ReadByte(exe, PALETTES + static_cast<uint32_t>(i)));
        }
        return data;
    }

    void ReadCoBin(const std::string& path, Data& data){
        BinGZipFile archive(path);
        // The pictures: a TIM of 4 bits per pixel, with 16 palettes of 16 colours, 5 symbols in a row.
        File tim = archive.ExtractGZip(FILE_PICTURES);
        // The first flags are the bits per pixel (0 is 4) and the bit 3 says that there is a palette.
        if (tim.GetFileSize() < 20 || tim.GetU32LE(0) != 0x10 || (tim.GetU32LE(4) & 3) != 0 || (tim.GetU32LE(4) & 8) == 0)
            throw std::runtime_error("The pictures of CO.BIN aren't a TIM with 4 bits per pixel and a palette");
        u32 offset = 8;
        const u32 palette_size = tim.GetU32LE(offset);
        const u16 palette_width = tim.GetU16LE(offset + 8);
        const u16 palette_count = tim.GetU16LE(offset + 10);
        if (palette_width != 16) throw std::runtime_error("The palettes of CO.BIN don't have 16 colours");
        const u32 palette_data = offset + 12;
        offset += palette_size;
        const u16 words = tim.GetU16LE(offset + 8);
        const u16 height = tim.GetU16LE(offset + 10);
        const u32 pixels = offset + 12;
        const size_t width = static_cast<size_t>(words) * 4;
        if (width < 5 * SYMBOL_SIZE || height < 5 * SYMBOL_SIZE || tim.GetFileSize() < pixels + words * 2u * height)
            throw std::runtime_error("The pictures of CO.BIN are too small");
        data.pictures.clear();
        for (size_t symbol = 0; symbol < SYMBOLS; ++ symbol){
            const uint8_t palette = symbol < data.palettes.size() ? data.palettes[symbol] : 0;
            if (palette >= palette_count) throw std::runtime_error("A symbol of CO.BIN uses a palette that isn't there");
            std::vector<uint8_t> picture(SYMBOL_SIZE * SYMBOL_SIZE * 4, 0);
            // Symbol n is at column n % 5, row n / 5.
            const size_t left = symbol % 5 * SYMBOL_SIZE;
            const size_t top = symbol / 5 * SYMBOL_SIZE;
            for (size_t y = 0; y < SYMBOL_SIZE; ++ y){
                for (size_t x = 0; x < SYMBOL_SIZE; ++ x){
                    const size_t pixel = (top + y) * width + left + x;
                    const uint8_t byte = tim.GetU8(pixels + static_cast<u32>(pixel / 2));
                    const uint8_t index = (pixel & 1) ? byte >> 4 : byte & 15;
                    Colour(tim.GetU16LE(palette_data + 2 * (palette * 16u + index)), &picture[(y * SYMBOL_SIZE + x) * 4]);
                }
            }
            data.pictures.push_back(picture);
        }
        // The reels: dwords with the symbol in the high byte and the points in the rest.
        File reels = archive.ExtractGZip(FILE_REELS);
        const size_t count = SETS * ROWS * REELS;
        if (reels.GetFileSize() < count * 4) throw std::runtime_error("The reels of CO.BIN are too short");
        data.reels.clear();
        for (size_t i = 0; i < count; ++ i){
            const u32 value = reels.GetU32LE(static_cast<u32>(i * 4));
            Cell cell;
            cell.symbol = static_cast<uint8_t>(value >> 24);
            cell.points = value & 0xFFFFFF;
            if (cell.symbol >= SYMBOLS) throw std::runtime_error("A reel of CO.BIN has a symbol that doesn't exist");
            data.reels.push_back(cell);
        }
    }

    std::string ToLua(const Data& data){
        std::ostringstream out;
        out << "-- The reels of the arena of the battle square, from ff7.exe and CO.BIN.\n"
          "-- Symbols are numbered from 0 and each one has a handicap or bonus text (symbol 11 never comes up).\n"
          "-- A set has three rows of seven reels (one for each pair of battles): {symbol, battle points}.\n"
          "ArenaData = {\n";
        out << "    go_for_it = \"" << data.go_for_it << "\",\n    earned_points = \"" << data.earned_points << "\",\n";
        out << "    handicaps = {\n";
        for (const std::string& text : data.handicaps) out << "        \"" << text << "\",\n";
        out << "    },\n    palettes = {";
        for (size_t i = 0; i < data.palettes.size(); ++ i) out << (i == 0 ? "" : ", ") << static_cast<int>(data.palettes[i]);
        out << "},\n    sets = {\n";
        for (size_t set = 0; set < data.reels.size() / (ROWS * REELS); ++ set){
            out << "        {\n";
            for (size_t row = 0; row < ROWS; ++ row){
                out << "            {";
                for (size_t reel = 0; reel < REELS; ++ reel){
                    const Cell& cell = data.reels[(set * ROWS + row) * REELS + reel];
                    out << (reel == 0 ? "" : ", ") << "{" << static_cast<int>(cell.symbol) << ", " << cell.points << "}";
                }
                out << "},\n";
            }
            out << "        },\n";
        }
        out << "    },\n}\n";
        return out.str();
    }
}
