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

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <sstream>
#include "formats/FF7NameLookup.h"
#include "installer/extractors/KernelDataInstaller.h"
#include "installer/extractors/KernelDataParts.h"

using namespace KernelData;

int KernelDataInstaller::ReadCharacters(){

    // TODO: Do something about young Cloud and Sephiroth.

    // Empty the item list
    characters_.clear();

    File characters_file = kernel_.ExtractGZip(KERNEL_BATTLE_AND_GROWTH_DATA);
    int character_count = 0;

    for (int i = 0; i < 11; i ++){ // 11 characters

        CharacterData data;

        // Read data from the item data section.
        data.curve_str = characters_file.readU8();
        data.curve_vit = characters_file.readU8();
        data.curve_mag = characters_file.readU8();
        data.curve_spr = characters_file.readU8();
        data.curve_dex = characters_file.readU8();
        data.curve_lck = characters_file.readU8();
        data.curve_hp = characters_file.readU8();
        data.curve_mp = characters_file.readU8();
        data.curve_exp = characters_file.readU8();
        data.unused_0 = characters_file.readU8();
        data.initial_level = characters_file.readU8();
        data.unused_1 = characters_file.readU8();
        data.limit_1_1 = characters_file.readU8();
        data.limit_1_2 = characters_file.readU8();
        data.limit_1_3 = characters_file.readU8();
        data.limit_2_1 = characters_file.readU8();
        data.limit_2_2 = characters_file.readU8();
        data.limit_2_3 = characters_file.readU8();
        data.limit_3_1 = characters_file.readU8();
        data.limit_3_2 = characters_file.readU8();
        data.limit_3_3 = characters_file.readU8();
        data.limit_4_1 = characters_file.readU8();
        data.limit_4_2 = characters_file.readU8();
        data.limit_4_3 = characters_file.readU8();
        data.limit_2_kills = characters_file.readU16LE();
        data.limit_3_kills = characters_file.readU16LE();
        data.limit_1_2_uses = characters_file.readU16LE();
        data.limit_1_3_uses = characters_file.readU16LE();
        data.limit_2_2_uses = characters_file.readU16LE();
        data.limit_2_3_uses = characters_file.readU16LE();
        data.limit_3_2_uses = characters_file.readU16LE();
        data.limit_3_3_uses = characters_file.readU16LE();
        data.limit_1_div = characters_file.readU32LE();
        data.limit_2_div = characters_file.readU32LE();
        data.limit_3_div = characters_file.readU32LE();
        data.limit_4_div = characters_file.readU32LE();

        // Derive data from the read data.
        data.id = i;
        data.name = VGears::NameLookup::CharName(i);

        // Add to the list of characters.
        characters_.push_back(data);
        character_count ++;
    }

    return character_count;
}

void KernelDataInstaller::WriteCharacters(std::string file_name){
    std::fstream file;
    file.open(file_name, std::ios::out);
    if (!file) return;
    for (CharacterData character : characters_){
        file
          << "Game.Characters[" << character.id << "] = {\n"
          << "    id = " << character.id << ",\n"
          << "    name = \"" << character.name << "\",\n"
          << "    initial_level = \"" << static_cast<int>(character.initial_level) << "\",\n"
          << "    curves = {\n"
          << "        str = " << static_cast<int>(character.curve_str) << ",\n"
          << "        vit = " << static_cast<int>(character.curve_vit) << ",\n"
          << "        mag = " << static_cast<int>(character.curve_mag) << ",\n"
          << "        spr = " << static_cast<int>(character.curve_spr) << ",\n"
          << "        dex = " << static_cast<int>(character.curve_dex) << ",\n"
          << "        lck = " << static_cast<int>(character.curve_lck) << ",\n"
          << "        hp = " << static_cast<int>(character.curve_hp) << ",\n"
          << "        mp = " << static_cast<int>(character.curve_mp) << ",\n"
          << "        exp = " << static_cast<int>(character.curve_exp) << ",\n"
          << "    },\n"
          << "    limit_divisors = {" << character.limit_1_div << ", " << character.limit_2_div << ", "
          << character.limit_3_div << ", " << character.limit_4_div << "},\n"
          << "    limits = {\n"
          << "        [1] = {\n"
          << "            kills = 0,\n"
          << "            techniques = {\n"
          << "                [1] = {\n"
          << "                    command = " << static_cast<int>(character.limit_1_1) << ",\n"
          << "                    uses = 0\n"
          << "                },\n";
        if (character.limit_1_2 < 255){ // Some characters only have 1 limit per level.
            file
              << "                [2] = {\n"
              << "                    command = " << static_cast<int>(character.limit_1_2) << ",\n"
              << "                    uses = " << character.limit_1_2_uses << "\n"
              << "                },\n";
        }
        file
          << "            }\n"
          << "        },\n";
        // Limit level 2.
        if (character.limit_2_kills < 65535){
            file
              << "        [2] = {\n"
              << "            kills = " << character.limit_2_kills << ",\n"
              << "            techniques = {\n"
              << "                [1] = {\n"
              << "                    command = " << static_cast<int>(character.limit_2_1) << ",\n"
              << "                    uses = 0\n"
              << "                },\n";
            if (character.limit_2_2 < 255){ // Some characters only have 1 limit per level.
                file
                  << "                [2] = {\n"
                  << "                    command = "
                  << static_cast<int>(character.limit_2_2) << ",\n"
                  << "                    uses = " << character.limit_2_2_uses << "\n"
                  << "                },\n";
            }
            file
              << "            }\n"
              << "        },\n";
        }
        // Limit level 3.
        if (character.limit_3_kills < 65535){
            file
              << "        [3] = {\n"
              << "            kills = " << character.limit_3_kills << ",\n"
              << "            techniques = {\n"
              << "                [1] = {\n"
              << "                    command = " << static_cast<int>(character.limit_3_1) << ",\n"
              << "                    uses = 0\n"
              << "                },\n";
            if (character.limit_3_2 < 255){ // Some characters only have 1 limit per level.
                file
                  << "                [2] = {\n"
                  << "                    command = "
                  << static_cast<int>(character.limit_3_2) << ",\n"
                  << "                    uses = " << character.limit_3_2_uses << "\n"
                  << "                },\n";
            }
            file
              << "            }\n"
              << "        },\n";
        }
        // Limit level 4.
        if (character.limit_4_1 < 255){
            file
              << "        [4] = {\n"
              << "            kills = 0,\n"
              << "            techniques = {\n"
              << "                [1] = {\n"
              << "                    command = " << static_cast<int>(character.limit_4_1) << ",\n"
              << "                    uses = 0\n"
              << "                },\n"
              << "            }\n"
              << "        },\n";
        }
        file
          << "    }\n}\n";
    }
    WriteTransformations(file);
    WriteSlots(file);
    file.close();
}

void KernelDataInstaller::WriteTransformations(std::ostream& file){
    const int FORM_COUNT = 4;
    // File offset of the code of ff7.exe from its address.
    const int CODE = 0x400C00;
    // Addresses of the calls that change a stat modifier, as "push mask, push percent", for each form.
    const std::vector<std::vector<int>> MODIFIERS = {
        {0x5df973, 0x5df983}, {0x5df9bc, 0x5df9cc, 0x5df9dc}, {0x5dfa08, 0x5dfa18}, {0x5dfa2a, 0x5dfa3a}
    };
    // Maximum HP: "imul eax, eax, N" and "mov ecx, M" of the first form, "shl ecx, 1" of the second.
    const int HP_MULTIPLY = 0x5df99f, HP_DIVIDE = 0x5df9a4, HP_DOUBLE = 0x5df9f8;
    const std::vector<std::string> STATS = {"str", "mag", "def", "mdef", "eva", "dex"};
    const std::vector<std::string> MODELS = {
        "sj_vincent_gallian_beast", "sk_vincent_death_gigas", "sl_vincent_hellmasker", "sm_vincent_chaos"
    };
    // Position of Vincent in the character AI of the battle and growth data, and first attack of the forms.
    const int VINCENT = 7, AI_OFFSET = 0x61C, CHARACTER_COUNT = 12, MAIN_SCRIPT = 1, FIRST_ATTACK = 190;

    std::string mods[FORM_COUNT];
    int multiply[FORM_COUNT] = {1, 1, 1, 1}, divide[FORM_COUNT] = {1, 1, 1, 1};
    try{
        File exe_file(exe_path_);
        const auto read = [&exe_file](const int address){
            exe_file.SetOffset(address - CODE);
            return exe_file.readU8();
        };
        const auto expect = [&read](const int address, const int value){
            if (read(address) != value) throw std::runtime_error("unexpected code");
        };
        for (int form = 0; form < FORM_COUNT; form ++){
            for (const int address : MODIFIERS[form]){
                expect(address, 0x6a);
                expect(address + 2, 0x6a);
                const int mask = read(address + 1);
                const int percent = static_cast<s8>(read(address + 3));
                for (size_t stat = 0; stat < STATS.size(); stat ++){
                    if ((mask & (1 << stat)) != 0) mods[form] += STATS[stat] + " = " + std::to_string(percent) + ", ";
                }
            }
        }
        expect(HP_MULTIPLY, 0x6b);
        multiply[0] = read(HP_MULTIPLY + 2);
        expect(HP_DIVIDE, 0xb9);
        divide[0] = read(HP_DIVIDE + 1);
        expect(HP_DOUBLE, 0xd1);
        expect(HP_DOUBLE + 1, 0xe1);
        multiply[1] = 2;
    }
    catch (...){
        std::cerr << "[WARNING] Can't read the forms of Vincent from ff7.exe." << std::endl;
        return;
    }

    // The character AI starts with the offset of the block of each character, and each block with the
    // offsets of its scripts, as the ones of the enemies.
    File data = kernel_.ExtractGZip(KERNEL_BATTLE_AND_GROWTH_DATA);
    std::vector<int> blocks;
    for (int i = 0; i < CHARACTER_COUNT; i ++){
        data.SetOffset(AI_OFFSET + i * 2);
        blocks.push_back(data.readU16LE());
    }
    if (blocks[VINCENT] == 0xFFFF) return;
    int end = static_cast<int>(data.GetFileSize()) - AI_OFFSET;
    for (const int block : blocks){
        if (block != 0xFFFF && block > blocks[VINCENT]) end = std::min(end, block);
    }
    data.SetOffset(AI_OFFSET + blocks[VINCENT] + MAIN_SCRIPT * 2);
    const int script = data.readU16LE();
    if (script == 0xFFFF) return;
    std::vector<int> code;
    data.SetOffset(AI_OFFSET + blocks[VINCENT] + script);
    for (int i = blocks[VINCENT] + script; i < end; i ++) code.push_back(data.readU8());
    while (!code.empty() && code.back() == 0xFF) code.pop_back();

    file << "-- The forms that Vincent turns into, by the modifier of the additional effect 3 of the limit.\n"
      << "Game.Transformations = {\n";
    for (int form = 0; form < FORM_COUNT; form ++){
        file << "    [" << form << "] = {model = \"" << MODELS[form] << "\", hp_multiply = " << multiply[form]
          << ", hp_divide = " << divide[form] << ", mods = {" << mods[form] << "}, attacks = {"
          << FIRST_ATTACK + form * 2 << ", " << FIRST_ATTACK + form * 2 + 1 << "}},\n";
    }
    file << "}\n-- AI script of the transformed character, from the kernel.\n"
      << "Game.TransformationAi = \"" << std::hex << std::setfill('0');
    for (const int byte : code) file << std::setw(2) << byte;
    file << std::dec << "\"\n";

    // The scripts of all the characters that have them: the ones that fight by themselves (Sephiroth in the flashbacks)
    // run the init (0) and main (1) ones like the enemies.
    file << "-- AI scripts of the characters, from the kernel, by character: init and main.\n"
      << "Game.CharacterAi = {\n";
    for (int character = 0; character < CHARACTER_COUNT; character ++){
        const int block = blocks[character];
        if (block == 0xFFFF) continue;
        int block_end = static_cast<int>(data.GetFileSize()) - AI_OFFSET;
        for (const int other : blocks){
            if (other != 0xFFFF && other > block) block_end = std::min(block_end, other);
        }
        std::vector<int> starts;
        for (int slot = 0; slot < 16; slot ++){
            data.SetOffset(AI_OFFSET + block + slot * 2);
            starts.push_back(data.readU16LE());
        }
        const char* const names[] = {"init", "main"};
        file << "    [" << character << "] = {";
        for (int slot = 0; slot < 2; slot ++){
            if (starts[slot] == 0xFFFF) continue;
            int script_end = block_end - block;
            for (const int other : starts){
                if (other != 0xFFFF && other > starts[slot]) script_end = std::min(script_end, other);
            }
            std::vector<int> script_code;
            data.SetOffset(AI_OFFSET + block + starts[slot]);
            for (int i = starts[slot]; i < script_end; i ++) script_code.push_back(data.readU8());
            // The scripts end with the padding, and the last block of the data goes on with other data after it.
            for (size_t i = 0; i + 4 <= script_code.size(); i ++){
                if (script_code[i] == 0xFF && script_code[i + 1] == 0xFF && script_code[i + 2] == 0xFF
                  && script_code[i + 3] == 0xFF){
                    script_code.resize(i);
                    break;
                }
            }
            while (!script_code.empty() && script_code.back() == 0xFF) script_code.pop_back();
            file << names[slot] << " = \"" << std::hex << std::setfill('0');
            for (const int byte : script_code) file << std::setw(2) << byte;
            file << std::dec << "\", ";
        }
        file << "},\n";
    }
    file << "}\n";
}

void KernelDataInstaller::WriteSlots(std::ostream& file){
    const int REELS = 3, STRIP_LENGTH = 16, SYMBOLS = 6, LINES = 7;
    // File offsets of the code and of the data of ff7.exe from their addresses.
    const int CODE = 0x400C00, DATA = 0x402000;
    // Strips of the reels, and winning lines (a symbol for each reel). The first line summons.
    const int STRIPS = 0x910098, WINNING_LINES = 0x8f5278;
    // Code: "add ecx, N" with the attack of the lines and of the first summon, "mov byte [slip], N" with the
    // symbols a reel can slip, and the jump table with the chance to be lucky of each symbol of the first reel.
    const int ATTACK_BASE = 0x5df449, SUMMON_BASE = 0x5df4e1, SLIP = 0x6d86f6, CHANCES = 0x6d885c;
    // Transform: the instruction that reads the percents added to the averaged stats, and their address.
    const int RDATA = 0x401600, MERGE_CODE = 0x5df770, MERGE_PERCENTS = 0x7ad6b8, MERGE_STATS = 8;
    // And its effect: the instructions that set the frames Cait Sith grows for, and what its scale grows each one.
    const int GROW_FRAMES = 0x5d4200, GROW_STEP = 0x5d420f;
    const char* const MERGE_NAMES[] = {"str", "mag", "def", "mdef", "eva", "meva", "dex", "lck"};

    std::stringstream out;
    try{
        File exe_file(exe_path_);
        const auto read = [&exe_file](const int offset){
            exe_file.SetOffset(offset);
            return static_cast<int>(exe_file.readU8());
        };
        const auto code = [&read, CODE](const int address){return read(address - CODE);};
        const auto expect = [&code](const int address, const int value){
            if (code(address) != value) throw std::runtime_error("unexpected code");
        };
        const auto symbol = [&read, DATA, SYMBOLS](const int address){
            const int value = read(address - DATA);
            if (value >= SYMBOLS) throw std::runtime_error("unexpected symbol");
            return value;
        };
        expect(ATTACK_BASE, 0x83);
        expect(ATTACK_BASE + 1, 0xc1);
        const int base = code(ATTACK_BASE + 2);
        expect(SUMMON_BASE, 0x83);
        expect(SUMMON_BASE + 1, 0xc1);
        const int first_summon = code(SUMMON_BASE + 2);
        expect(SLIP, 0xc6);
        expect(SLIP + 1, 0x05);
        const int slip = code(SLIP + 6);

        out << "    strips = {\n";
        for (int reel = 0; reel < REELS; reel ++){
            out << "        {";
            for (int i = 0; i < STRIP_LENGTH; i ++) out << symbol(STRIPS + reel * STRIP_LENGTH + i) << ", ";
            out << "},\n";
        }
        out << "    },\n    lines = {\n";
        for (int line = 0; line < LINES; line ++){
            out << "        {symbols = {";
            for (int reel = 0; reel < REELS; reel ++) out << symbol(WINNING_LINES + line * REELS + reel) << ", ";
            out << "}, ";
            if (line == 0) out << "summon = true},\n";
            else out << "attack = " << base + line << "},\n";
        }
        out << "    },\n    other = " << base + LINES << ",\n    first_summon = " << first_summon
          << ",\n    slip = " << slip << ",\n";

        // Each case of the jump table either sets the flag, or does it if some bits of the frame counter are 0.
        out << "    chances = {";
        for (int i = 0; i < SYMBOLS; i ++){
            int target = 0;
            for (int byte = 3; byte >= 0; byte --) target = (target << 8) | code(CHANCES + i * 4 + byte);
            int one_in = 0;
            if (code(target) == 0xc6) one_in = 1;
            else if (code(target) == 0xa1 && code(target + 5) == 0x83) one_in = code(target + 7) + 1;
            else if (code(target) == 0x8b && code(target + 6) == 0x83) one_in = code(target + 8) + 1;
            else throw std::runtime_error("unexpected code");
            out << "[" << i << "] = " << one_in << ", ";
        }
        out << "},\n";

        // movsx eax, byte [edx + MERGE_PERCENTS]
        expect(MERGE_CODE, 0x0f);
        expect(MERGE_CODE + 1, 0xbe);
        out << "    merge = {";
        for (int i = 0; i < MERGE_STATS; i ++){
            const int value = read(MERGE_PERCENTS + i - RDATA);
            out << MERGE_NAMES[i] << " = " << (value > 127 ? value - 256 : value) << ", ";
        }
        out << "},\n";

        // mov word [register + address], value
        for (const int address : {GROW_FRAMES, GROW_STEP}){
            expect(address, 0x66);
            expect(address + 1, 0xc7);
        }
        const auto value = [&code](const int address){return code(address + 7) | (code(address + 8) << 8);};
        out << "    grow = {frames = " << value(GROW_FRAMES) << ", step = " << value(GROW_STEP) << "},\n";
    }
    catch (...){
        std::cerr << "[WARNING] Can't read the reels of Cait Sith from ff7.exe." << std::endl;
        return;
    }
    file << "-- The reels of the Slots of Cait Sith: the strips, the winning lines with their attacks, the attack of\n"
      << "-- any other line, the symbols a reel can slip, and the chances (one in N) of being lucky by the symbol\n"
      << "-- of the first reel. merge: the percents that Transform adds to the averaged stats of the party.\n"
      << "-- grow: the frames Cait Sith grows for with it, and what its scale (4096 is normal) grows each frame.\n"
      << "Game.CaitSithSlots = {\n" << out.str() << "}\n";
}

void KernelDataInstaller::WriteMagicOrder(std::string file_name){
    // A byte for each spell (attacks 0 to 53) in the battle and growth data: the group it belongs
    // to (restore, attack, indirect and the rest) in the three high bits, and its position in the
    // group in the others. ff7.exe builds the magic lists with it (0x5dd670).
    const int TABLE_OFFSET = 0x0F5C;
    const int SPELL_COUNT = 54;
    std::fstream file;
    file.open(file_name, std::ios::out);
    if (!file) return;
    File data = kernel_.ExtractGZip(KERNEL_BATTLE_AND_GROWTH_DATA);
    data.SetOffset(TABLE_OFFSET);
    file << "-- Group (0: restore, 1: attack, 2: indirect, 3: others) and position in it of each\n"
      << "-- spell, by attack ID, for the orders of the magic menu.\n"
      << "Game.MagicOrder = {\n";
    for (int id = 0; id < SPELL_COUNT; id ++){
        const u8 value = data.readU8();
        if (value == 0xFF) continue;
        file << "    [" << id << "] = {group = " << (value >> 5) << ", position = " << (value & 0x1F) << "},\n";
    }
    file << "}\n";
}

void KernelDataInstaller::ReadGrowth(){

    File growth_file = kernel_.ExtractGZip(KERNEL_BATTLE_AND_GROWTH_DATA);
    growth_file.SetOffset(0x01F8); //Skip character data.

    for (int i = 0; i < 12; i ++) growth_.bonus_stat[i] = growth_file.readU8();
    for (int i = 0; i < 12; i ++) growth_.bonus_hp[i] = growth_file.readU8();
    for (int i = 0; i < 12; i ++) growth_.bonus_mp[i] = growth_file.readU8();
    for (int i = 0; i < 64; i ++){
        growth_.curves[i].id = i;
        if (i < 37) growth_.curves[i].type = CURVE_PRIMARY;
        else if (i >=37 && i < 46) growth_.curves[i].type = CURVE_HP;
        else if (i >=46 && i < 55) growth_.curves[i].type = CURVE_MP;
        else growth_.curves[i].type = CURVE_EXP;
        for (int j = 0; j < 8; j ++){
            growth_.curves[i].gradient[j] = growth_file.readU8();
            growth_.curves[i].base[j] = static_cast<s8>(growth_file.readU8());
        }
    }
}

void KernelDataInstaller::WriteGrowth(std::string file_name){
    std::fstream file;
    file.open(file_name, std::ios::out);
    if (!file) return;
    file << "Game.Growth.bonus.primary = {";
    for (int i = 0; i < 12; i ++) file << "[" << i << "] = " << static_cast<int>(growth_.bonus_stat[i]) << ", ";
    file << "}\nGame.Growth.bonus.hp = {";
    for (int i = 0; i < 12; i ++) file << "[" << i << "] = " << static_cast<int>(growth_.bonus_hp[i]) << ", ";
    file << "}\nGame.Growth.bonus.mp = {";
    for (int i = 0; i < 12; i ++) file << "[" << i << "] = " << static_cast<int>(growth_.bonus_mp[i]) << ", ";
    file << "}\n";
    for (int i = 0; i < 64; i ++){
        file << "Game.Growth.curves[" << i << "] = {\n";
        for (int j = 0; j < 8; j ++){
            file << "    [" << j << "] = {gradient = " << static_cast<int>(growth_.curves[i].gradient[j])
              << ", base = " << static_cast<int>(growth_.curves[i].base[j]) << "},\n";
        }
        file << "}\n";
    }

    file.close();
}

void KernelDataInstaller::ReadInitialSaveMap(){

    File savemap_file = kernel_.ExtractGZip(KERNEL_INITIALIZATION_DATA);
    // The initial savemap in KERNEL.BIN startas at 0x0054, directly into Cloud's level.
    // It skips the header (PC and PSX, checksum, preview data and window colour).
    for (int i = 0; i < 9; i ++) ReadSaveMapCharacter(savemap_file, savemap_.characters[i]);
    // The initial savemap ends up after character data, end now.
}

void KernelDataInstaller::ReadSaveMapCharacter(File& savemap_file, SaveMap::Character& character){
    character.identifier = savemap_file.readU8();
    character.level = savemap_file.readU8();
    character.str = savemap_file.readU8();
    character.vit = savemap_file.readU8();
    character.mag = savemap_file.readU8();
    character.spr = savemap_file.readU8();
    character.dex = savemap_file.readU8();
    character.lck = savemap_file.readU8();
    character.str_bonus = savemap_file.readU8();
    character.vit_bonus = savemap_file.readU8();
    character.mag_bonus = savemap_file.readU8();
    character.spr_bonus = savemap_file.readU8();
    character.dex_bonus = savemap_file.readU8();
    character.lck_bonus = savemap_file.readU8();
    character.limit_level = savemap_file.readU8();
    character.limit_bar = savemap_file.readU8();
    bool name_end = false;
    character.name = "";
    for (int j = 0; j < 12; j ++){
        character.name_raw[j] = savemap_file.readU8();
        if (name_end == false){
            if (character.name_raw[j] != 0XFF){
                character.name += ENGLISH_CHARS[character.name_raw[j]];
            }
            else name_end = true;
        }
    }
    character.weapon = savemap_file.readU8();
    character.armor = savemap_file.readU8();
    character.accessory = savemap_file.readU8();
    character.status_raw = savemap_file.readU8();
    if (character.status_raw == (character.status_raw | 0x10)){
        character.sadness = true;
        character.fury = false;
    }
    else if (character.status_raw == (character.status_raw | 0x20)){
        character.sadness = false;
        character.fury = true;
    }
    else{
        character.sadness = false;
        character.fury = false;
    }
    character.row_raw = savemap_file.readU8();
    if (character.row_raw == 0xFE) character.back_row = true;
    else character.back_row = false;
    character.level_progress = savemap_file.readU8();
    character.learned_limits_raw = savemap_file.readU16LE();
    for (int j = 0; j < 4; j ++){
        character.limits_learned[j][0] = false;
        character.limits_learned[j][1] = false;
    }
    if (character.learned_limits_raw == (character.learned_limits_raw | 0x0001))
        character.limits_learned[0][0] = true;
    if (character.learned_limits_raw == (character.learned_limits_raw | 0x0002))
        character.limits_learned[0][1] = true;
    if (character.learned_limits_raw == (character.learned_limits_raw | 0x0008))
        character.limits_learned[1][0] = true;
    if (character.learned_limits_raw == (character.learned_limits_raw | 0x0010))
        character.limits_learned[1][1] = true;
    if (character.learned_limits_raw == (character.learned_limits_raw | 0x0040))
        character.limits_learned[2][0] = true;
    if (character.learned_limits_raw == (character.learned_limits_raw | 0x0080))
        character.limits_learned[2][1] = true;
    if (character.learned_limits_raw == (character.learned_limits_raw | 0x0200))
        character.limits_learned[3][0] = true;
    character.kills = savemap_file.readU16LE();
    character.limit_uses[0] = savemap_file.readU16LE();
    character.limit_uses[1] = savemap_file.readU16LE();
    character.limit_uses[2] = savemap_file.readU16LE();
    character.hp = savemap_file.readU16LE();
    character.base_hp = savemap_file.readU16LE();
    character.mp = savemap_file.readU16LE();
    character.base_mp = savemap_file.readU16LE();
    character.unknown = savemap_file.readU32LE();
    character.max_hp = savemap_file.readU16LE();
    character.max_mp = savemap_file.readU16LE();
    character.exp = savemap_file.readU32LE();
    for (int m = 0; m < 8; m ++){
        character.weapon_materia[m].id = savemap_file.readU8();
        // TODO: Identify Enemy Skill, do special treatment
        character.weapon_materia[m].ap = ReadU24(savemap_file); // WARNING: AP has only three bytes.
    }
    for (int m = 0; m < 8; m ++){
        character.armor_materia[m].id = savemap_file.readU8();
        // TODO: Identify Enemy Skill, do special treatment
        character.armor_materia[m].ap = ReadU24(savemap_file); // WARNING: AP has only three bytes.
    }
    character.exp_to_next = savemap_file.readU32LE();
}

void KernelDataInstaller::ReadRecruitRecords(const std::string& exe_path){
    recruit_records_found_ = false;
    std::ifstream exe(exe_path, std::ios::binary);
    const std::vector<u8> data(
      (std::istreambuf_iterator<char>(exe)), std::istreambuf_iterator<char>()
    );
    // The data of Cait Sith and Vincent are two character records like the ones of the savemap, one
    // after the other (at 0x9138d0 in the 1998 build). They are found by their contents: the
    // character IDs 6 and 7, valid levels, weapons of each one and names that end.
    const size_t size = 0x84;
    for (size_t offset = 0; offset + 2 * size <= data.size(); offset ++){
        bool found = true;
        for (int r = 0; r < 2 && found; r ++){
            const u8* record = &data[offset + r * size];
            const int first_weapon = r == 0 ? 101 : 114;
            const int last_weapon = r == 0 ? 113 : 127;
            found = record[0] == 6 + r && record[1] >= 1 && record[1] <= 99
              && record[0x1C] >= first_weapon && record[0x1C] <= last_weapon
              && std::find(record + 0x10, record + 0x1C, 0xFF) != record + 0x1C;
        }
        if (!found) continue;
        File records(&data[offset], 0, 2 * size);
        for (int r = 0; r < 2; r ++) ReadSaveMapCharacter(records, recruit_records_[r]);
        recruit_records_found_ = true;
        return;
    }
    std::cerr << "[WARNING] Can't find the data of Cait Sith and Vincent in ff7.exe." << std::endl;
}

void KernelDataInstaller::WriteInitialSaveMap(std::string file_name){
    // The initial save map only contains character data.
    std::fstream file;
    file.open(file_name, std::ios::out);
    if (!file) return;
    for (int c = 0; c < 9; c ++){
        file << "Characters[" << c << "] = ";
        WriteSaveMapCharacter(file, savemap_.characters[c]);
        file << "Characters.recalculate_stats(" << c << ")\n\n";
    }
    if (recruit_records_found_){
        file << "-- Data that Cait Sith and Vincent get when they join, from ff7.exe.\n"
          << "Game.RecruitRecords = {}\n";
        for (int r = 0; r < 2; r ++){
            file << "Game.RecruitRecords[" << 6 + r << "] = ";
            WriteSaveMapCharacter(file, recruit_records_[r]);
        }
    }
    file.close();
}

void KernelDataInstaller::WriteSaveMapCharacter(
  std::ostream& file, const SaveMap::Character& character
){
    int total_count; // Utility to count in loops.
    file
      << "{\n"
      << "    char_id = " << static_cast<int>(character.identifier) << ",\n"
      << "    name = \"" << character.name << "\",\n"
      << "    enabled = false,\n"
      << "    locked = false,\n"
      << "    level = " << static_cast<int>(character.level) << ",\n"
      << "    kills = " << character.kills << ",\n"
      << "    back_row = " << (character.back_row ? "true" : "false") << ",\n"
      << "    exp = " << character.exp << ",\n"
      << "    exp_to_next = " << character.exp_to_next << ",\n"
      << "    stats = {\n"
      << "        str = {base = " << static_cast<int>(character.str)
      << ", bonus = " << static_cast<int>(character.str_bonus)
      << ", total = " << static_cast<int>(character.str + character.str_bonus) << "},\n"
      << "        vit = {base = " << static_cast<int>(character.vit)
      << ", bonus = " << static_cast<int>(character.vit_bonus)
      << ", total = " << static_cast<int>(character.vit + character.vit_bonus) << "},\n"
      << "        mag = {base = " << static_cast<int>(character.mag)
      << ", bonus = " << static_cast<int>(character.mag_bonus)
      << ", total = " << static_cast<int>(character.mag + character.mag_bonus) << "},\n"
      << "        spr = {base = " << static_cast<int>(character.spr)
      << ", bonus = " << static_cast<int>(character.spr_bonus)
      << ", total = " << static_cast<int>(character.spr + character.spr_bonus) << "},\n"
      << "        dex = {base = " << static_cast<int>(character.dex)
      << ", bonus = " << static_cast<int>(character.dex_bonus)
      << ", total = " << static_cast<int>(character.dex + character.dex_bonus) << "},\n"
      << "        lck = {base = " << static_cast<int>(character.lck)
      << ", bonus = " << static_cast<int>(character.lck_bonus)
      << ", total = " << static_cast<int>(character.lck + character.lck_bonus) << "},\n"
      << "        hp = {current = " << character.hp  << ", base = " << character.base_hp
      << ", max = " << character.max_hp << "},\n"
      << "        mp = {current = " << character.mp  << ", base = " << character.base_mp
      << ", max = " << character.max_mp << "},\n"
      << "        atk = 0,\n"
      << "        acc = 0,\n"
      << "        def = 0,\n"
      << "        eva = 0,\n"
      << "        matk = 0,\n"
      << "        mdef = 0,\n"
      << "        meva = 0\n"
      << "    },\n"
      << "    limit = {\n"
      << "        current = " << static_cast<int>(character.limit_level) << ",\n"
      << "        bar = " << static_cast<int>(character.limit_bar) << ",\n"
      << "        learned = {\n"
      << "            [1] = {[1] = " << (character.limits_learned[0][0] == 1 ? "true" : "false")
      << ", [2] = " << (character.limits_learned[0][1] == 1 ? "true" : "false") << "},\n"
      << "            [2] = {[1] = " << (character.limits_learned[1][0] == 1 ? "true" : "false")
      << ", [2] = " << (character.limits_learned[1][1] == 1 ? "true" : "false") << "},\n"
      << "            [3] = {[1] = " << (character.limits_learned[2][0] == 1 ? "true" : "false")
      << ", [2] = " << (character.limits_learned[2][1] == 1 ? "true" : "false") << "},\n"
      << "            [4] = {[1] = " << (character.limits_learned[3][0] == 1 ? "true" : "false")
      << ", [2] = " << (character.limits_learned[3][1] == 1 ? "true" : "false") << "}\n"
      << "        },\n"
      << "        uses = {[1] = " << character.limit_uses[0] << ", [2] = "
      << character.limit_uses[1] << ", [3] = " << character.limit_uses[2] << ", [4] = 0}\n"
      << "    },\n"
      << "    weapon = {\n"
      << "        id = " << static_cast<int>(character.weapon) + 128 << ",\n"
      << "        materia = {";
    total_count = 0;
    for (int m = 0; m < 8; m ++){
        if (character.weapon_materia[m].id < 255){
            total_count ++;
            file << "\n            [" << m << "] = {id = "
              << static_cast<int>(character.weapon_materia[m].id) << ", ap = "
              << character.weapon_materia[m].ap << "},";
        }
    }
    if (total_count > 0) file << "\n        }\n    },\n";
    else file << "}\n    },\n";
    file
      << "    armor = {\n"
      << "        id = " << static_cast<int>(character.armor) + 256 << ",\n"
      << "        materia = {";
    total_count = 0;
    for (int m = 0; m < 8; m ++){
        if (character.armor_materia[m].id < 255){
            total_count ++;
            file << "\n            [" << m << "] = {id = "
              << static_cast<int>(character.armor_materia[m].id) << ", ap = "
              << character.armor_materia[m].ap << "},";
        }
    }
    if (total_count > 0) file << "\n        }\n    },\n";
    else file << "}\n    },\n";
    file << "    accessory = ";
    if (character.accessory < 0xFF) file << static_cast<int>(character.accessory) + 288;
    else file << "nil";
    file << ",\n    status = {";
    if (character.fury) file << FURY;
    if (character.sadness) file << SADNESS;
    file << "}\n}\n";
}
