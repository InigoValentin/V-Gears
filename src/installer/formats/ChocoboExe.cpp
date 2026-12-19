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

#include <cmath>
#include <cstring>
#include <cctype>
#include "installer/formats/ChocoboExe.h"

namespace ChocoboExe{

    namespace{

        std::string Lower(std::string text){
            for (char& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            return text;
        }
    }

    namespace{

        const uint32_t CLASS_TABLE = 0x96baa0;
        /**
         * The setup of the screen of the race (0x761d55): push of the half of the height, push of the centre of the
         * width and push of the projection distance, as the geometry offset and screen of the original library.
         */
        const uint32_t SCREEN_HALF_HEIGHT = 0x761d55;
        const uint32_t SCREEN_CENTRE_X = 0x761d57;
        const uint32_t SCREEN_DISTANCE = 0x761d64;
        /** The presets of the camera, 6 bytes each (three words), and the "mov [0xe62634], preset" that picks the one of the race. */
        const uint32_t CAMERA_TABLE = 0x96b7c8;
        const uint32_t CAMERA_PRESET = 0x761bd7;
        /** The two "mov eax, number" of the function that returns the guide, for the long and the short track. */
        const uint32_t SPRINT_LONG = 0x7684f9;
        const uint32_t SPRINT_SHORT = 0x768500;
        const uint8_t MOV_EAX = 0xb8;
    }

    namespace{

        /**
         * The operands of the code that loads the images of the scenery (0x765b02): the number of images of each
         * track ("mov [0xe63f6c], n"), the table that gives each sprite its image ("mov [0xe63f68], table") and the
         * list of names of the images of the high resolution ("mov [ebp-0x88], list").
         */
        const uint32_t IMAGES_LONG = 0x765b12;
        const uint32_t IMAGES_SHORT = 0x765bd3;
        const uint32_t TABLE_LONG = 0x765bc4;
        const uint32_t TABLE_SHORT = 0x765c8d;
        const uint32_t NAMES_LONG = 0x765b4f;
        const uint32_t NAMES_SHORT = 0x765c10;
        /** The sprites that a table has. */
        const int SCENERY_SPRITES = 256;

        /** Reads a text that ends with a zero from the executable. */
        bool ReadText(const ExeImage& exe, const uint32_t address, std::string& text){
            for (const ExeImage::Section& section : exe.GetSections()){
                if (address < section.address || address >= section.address + section.data.size()) continue;
                text.clear();
                for (size_t i = address - section.address; i < section.data.size() && text.size() < 40; ++ i){
                    if (section.data[i] == 0) return !text.empty();
                    text += static_cast<char>(section.data[i]);
                }
            }
            return false;
        }

        bool ReadScenery(const ExeImage& exe, const uint32_t images, const uint32_t table, const uint32_t names, Scenery& scenery){
            const uint32_t count = exe.ReadDword(images);
            if (count == 0 || count > 64) return false;
            const uint32_t slots = exe.ReadDword(table);
            const uint32_t list = exe.ReadDword(names);
            for (uint32_t i = 0; i < count; ++ i){
                std::string name;
                if (!ReadText(exe, exe.ReadDword(list + i * 4), name)) return false;
                const size_t dot = name.rfind('.');
                if (dot == std::string::npos || Lower(name.substr(dot)) != ".tim") return false;
                scenery.images.push_back(Lower(name.substr(0, dot)));
            }
            for (int i = 0; i < SCENERY_SPRITES; ++ i){
                const uint32_t slot = exe.ReadDword(slots + i * 4);
                // The table of the short track has 90 entries and then other data of the executable.
                if (slot >= count) break;
                scenery.image_of.push_back(static_cast<int>(slot));
            }
            return !scenery.image_of.empty();
        }
    }

    namespace{

        /** Where the list of the file names of the models starts (the first is CD.hrc) and the most it takes. */
        const uint32_t MODEL_LIST = 0x962808;
        const uint32_t MODEL_LIST_SIZE = 0x400;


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

    namespace{

        /** The jump table of the switch that sets the tint of a racer by its type, and the divisor of the tint. */
        const uint32_t TINT_JUMPS = 0x769627;
        const uint32_t TINT_DIVISOR = 0x7ade08;
        const uint32_t TINT_CODE_START = 0x769339;
        const uint32_t TINT_CODE_END = 0x76960c;

        /** Reads the tints: each case of the switch stores a byte for red, green and blue into the model. */
        std::vector<Tint> ReadTints(const ExeImage& exe){
            std::vector<Tint> tints;
            for (int type = 0; type < 4; ++ type){
                const uint32_t start = exe.ReadDword(TINT_JUMPS + type * 4);
                if (start < TINT_CODE_START || start >= TINT_CODE_END) return {};
                Tint tint;
                int found = 0;
                for (uint32_t address = start; address < start + 0x80 && found < 3; ++ address){
                    // mov BYTE PTR [reg + 6, 7 or 8], number
                    const uint32_t code = exe.ReadDword(address);
                    const uint32_t modrm = (code >> 8) & 0xff;
                    const uint32_t offset = (code >> 16) & 0xff;
                    if ((code & 0xff) != 0xc6 || modrm < 0x40 || modrm > 0x47 || offset < 6 || offset > 8) continue;
                    const int value = static_cast<int>(code >> 24);
                    if (offset == 6) tint.red = value;
                    else if (offset == 7) tint.green = value;
                    else tint.blue = value;
                    ++ found;
                }
                if (found < 3) return {};
                tints.push_back(tint);
            }
            return tints;
        }
    }

    namespace{

        /** The tints of the models of the racers by their place, and the ones of the player by the colour of its chocobo. */
        const uint32_t RACER_TINTS = 0x95f7b0;
        const uint32_t PLAYER_TINTS = 0x95f7c8;
        const int RACERS = 6;
        const int PLAYER_COLOURS = 5;

        /** Reads a table of tints: a dword for each, with a signed byte for red, green and blue. */
        std::vector<Tint> ReadTintTable(const ExeImage& exe, const uint32_t address, const int count){
            std::vector<Tint> tints;
            for (int i = 0; i < count; ++ i){
                const uint32_t value = exe.ReadDword(address + i * 4);
                Tint tint;
                tint.red = static_cast<int8_t>(value & 0xff);
                tint.green = static_cast<int8_t>((value >> 8) & 0xff);
                tint.blue = static_cast<int8_t>((value >> 16) & 0xff);
                tints.push_back(tint);
            }
            return tints;
        }
    }

    namespace{

        const uint32_t BOARD_CLASS_JUMPS = 0x76df94;
        const uint32_t PAIR_CELLS = 0x96cb30;
        const uint32_t PRIZE_NUMBERS = 0x96d220;
        const uint32_t COSTS = 0x96bb00;
        const uint32_t LATE_PROGRESS = 0x761b16;
        const uint32_t RACER_NAMES = 0x96e318;
        const int NAMES = 45;
        const int NAME_SIZE = 7;
        const int PAIRS = 15;
        const int PRIZES = 24;

        /** Reads the board of prizes: the tables of each class, the cells of the pairs and the numbers of the prizes. */
        bool ReadBoard(const ExeImage& exe, Board& board){
            for (int c = 0; c < CLASSES; ++ c){
                // The class picks a table with mov DWORD PTR ds:0xe651e0, table.
                const uint32_t code = exe.ReadDword(exe.ReadDword(BOARD_CLASS_JUMPS + c * 4));
                if (code != 0x51e005c7) return false;
                const uint32_t table = exe.ReadDword(exe.ReadDword(BOARD_CLASS_JUMPS + c * 4) + 6);
                const uint32_t count = exe.ReadDword(table);
                if (count < 3 || count > 64) return false;
                std::vector<PrizeEntry> entries;
                for (uint32_t i = 0; i < count; ++ i){
                    const uint32_t value = exe.ReadDword(table + 4 + i * 4);
                    PrizeEntry entry;
                    entry.id = static_cast<int8_t>(value & 0xff);
                    entry.late = ((value >> 8) & 0xff) != 0;
                    entry.amount = static_cast<int>((value >> 16) & 0xff);
                    entry.special = (value >> 24) != 0;
                    entries.push_back(entry);
                }
                board.prize_tables.push_back(entries);
            }
            for (int i = 0; i < PAIRS; ++ i){
                const uint32_t low = exe.ReadDword(PAIR_CELLS + i * 8);
                const uint32_t high = exe.ReadDword(PAIR_CELLS + i * 8 + 4);
                PairCell cell;
                cell.first = static_cast<int16_t>(low & 0xffff);
                cell.second = static_cast<int16_t>(low >> 16);
                cell.row = static_cast<int16_t>(high & 0xffff);
                cell.column = static_cast<int16_t>(high >> 16);
                if (cell.first < 0 || cell.second > 5 || cell.first >= cell.second || cell.row < 0 || cell.row > 4
                    || cell.column < 0 || cell.column > 2) return false;
                board.pair_cells.push_back(cell);
            }
            for (int i = 0; i < PRIZES; ++ i) board.prize_numbers.push_back(static_cast<int>(exe.ReadDword(PRIZE_NUMBERS + i * 4) & 0xff));
            for (int c = 0; c < CLASSES; ++ c){
                std::array<int, 4> cost{};
                for (int k = 0; k < 4; ++ k) cost[k] = static_cast<int>(exe.ReadDword(COSTS + c * 16 + k * 4));
                board.costs.push_back(cost);
            }
            // The names of the racers: 6 letters at most, each one the code of the letter in ASCII less 0x20.
            for (int i = 0; i < NAMES; ++ i){
                std::string name;
                for (int k = 0; k < NAME_SIZE - 1; ++ k){
                    const uint32_t address = RACER_NAMES + i * NAME_SIZE + k;
                    const uint8_t code = static_cast<uint8_t>(exe.ReadDword(address & ~3u) >> ((address & 3u) * 8));
                    if (code == 0 || code > 0x5e) break;
                    name += static_cast<char>(code + 0x20);
                }
                if (name.empty()) return false;
                board.names.push_back(name);
            }
            // cmp eax, progress
            if ((exe.ReadDword(LATE_PROGRESS) & 0xff) != 0x3d) return false;
            board.late_progress = static_cast<int>(exe.ReadDword(LATE_PROGRESS + 1));
            return true;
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
        // The scenery is optional: without it the tracks have no objects.
        if (!ReadScenery(exe, IMAGES_LONG, TABLE_LONG, NAMES_LONG, tables.scenery[0])) tables.scenery[0] = Scenery();
        if (!ReadScenery(exe, IMAGES_SHORT, TABLE_SHORT, NAMES_SHORT, tables.scenery[1])) tables.scenery[1] = Scenery();
        // The field of view: the projection distance and the half of the height of the screen.
        if ((exe.ReadDword(SCREEN_HALF_HEIGHT) & 0xff) == 0x6a && (exe.ReadDword(SCREEN_CENTRE_X) & 0xff) == 0x68
            && (exe.ReadDword(SCREEN_DISTANCE) & 0xff) == 0x68){
            const float half = static_cast<float>((exe.ReadDword(SCREEN_HALF_HEIGHT) >> 8) & 0xff);
            const float distance = static_cast<float>(exe.ReadDword(SCREEN_DISTANCE + 1));
            if (half > 0 && distance > 0) tables.camera_fov = 2.0f * std::atan(half / distance) * 180.0f / 3.14159265f;
        }
        // The chase camera: the preset that the race starts with.
        if ((exe.ReadDword(CAMERA_PRESET) & 0xffff) == 0x05c7){
            const uint32_t preset = exe.ReadDword(CAMERA_PRESET + 6);
            if (preset < 4){
                const uint32_t low = exe.ReadDword(CAMERA_TABLE + preset * 6);
                const uint32_t high = exe.ReadDword(CAMERA_TABLE + preset * 6 + 2);
                tables.camera_height = static_cast<int16_t>(low & 0xffff);
                tables.camera_look = static_cast<int16_t>(high & 0xffff);
                tables.camera_shift = static_cast<int16_t>(high >> 16);
            }
        }
        tables.models = ReadModels(exe);
        tables.tints = ReadTints(exe);
        tables.racer_tints = ReadTintTable(exe, RACER_TINTS, RACERS);
        tables.player_tints = ReadTintTable(exe, PLAYER_TINTS, PLAYER_COLOURS);
        if (!ReadBoard(exe, tables.board)) return tables;
        const uint32_t divisor = exe.ReadDword(TINT_DIVISOR);
        std::memcpy(&tables.tint_divisor, &divisor, 4);
        tables.valid = tables.sprint_guide[0] > 0 && tables.sprint_guide[1] > 0 && !tables.models.empty() && tables.tints.size() == 4
          && tables.tint_divisor >= 1.0f && tables.tint_divisor < 100000.0f;
        return tables;
    }
}
