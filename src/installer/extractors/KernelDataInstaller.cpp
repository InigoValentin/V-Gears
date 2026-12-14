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

#include <fstream>
#include <iostream>
#include "installer/formats/DiskImage.h"
#include "installer/effects/ExeImage.h"
#include "installer/extractors/KernelDataInstaller.h"

KernelDataInstaller::KernelDataInstaller(DiskImage& disk_image):
  KernelDataInstaller(*disk_image.filePath("data/kernel/KERNEL.BIN"), *disk_image.filePath("ff7.exe"))
{}

KernelDataInstaller::KernelDataInstaller(const std::string& kernel_path, const std::string& exe_path):
  kernel_(kernel_path), exe_path_(exe_path)
{
    for (int i = 0; i < 416; i ++) prices_[i] = 50;
}

KernelDataInstaller::~KernelDataInstaller(){}

void KernelDataInstaller::ReadPrices(){
    File exe_file(exe_path_);
    exe_file.SetOffset(0x00514518); // Items, weapons, armors, accessories start here
    for (int i = 0; i < 320; i ++) prices_[i] = exe_file.readU32LE();
    exe_file.SetOffset(0x00514B18); // Materias start here
    for (int i = 320; i < 416; i ++) prices_[i] = exe_file.readU32LE();
}

void KernelDataInstaller::WriteBattleRules(std::string file_name){
    // 0x5da1ee takes away from the targets of a party member the enemies in a far row, if the attack has
    // one of some elements (the melee ones) or is Steal, and the member doesn't have Long Range. The
    // elements are in "and ecx, imm32" and the row in "cmp ecx, imm8".
    const uint32_t ELEMENTS_INSTRUCTION = 0x005DA21C;
    const uint32_t ROW_INSTRUCTION = 0x005DA267;
    std::fstream file;
    file.open(file_name, std::ios::out);
    if (!file) return;
    file << "-- Melee attacks (with one of these elements, a bit each) don't reach the enemies from far_row on.\n"
      << "Game.BattleRules = {}\n";
    const ExeImage exe(exe_path_);
    const uint32_t elements = exe.ReadDword(ELEMENTS_INSTRUCTION);
    const uint32_t row = exe.ReadDword(ROW_INSTRUCTION);
    // The opcodes: another version of the game has other code there.
    if ((elements & 0xFFFF) != 0xE181 || (row & 0xFFFF) != 0xF983){
        std::cerr << "ff7.exe doesn't have the reach rule of the battles, it won't be used." << std::endl;
        return;
    }
    file << "Game.BattleRules.far_row = " << ((row >> 16) & 0xFF) << "\n"
      << "Game.BattleRules.melee_elements = " << exe.ReadDword(ELEMENTS_INSTRUCTION + 2) << "\n";
}

void KernelDataInstaller::WriteShops(std::string file_name){
    // Shop inventories are a table of 80 records of 84 bytes in ff7.exe: u16 type, u16 number of
    // entries, and 10 entries of u32 kind (0: item, weapon, armor or accessory; 1: materia) and u32
    // index (the index of the item as in the prices table, or the ID of the materia).
    const int SHOP_TABLE_OFFSET = 0x00512AD8;
    const int SHOP_COUNT = 80;
    std::fstream file;
    file.open(file_name, std::ios::out);
    if (!file) return;
    File exe_file(exe_path_);
    file << "-- Inventory of each shop. Prices are the ones of the items and the materia.\n"
      << "-- type: kind of shop (1: weapons, 2: items, 3: materia...). Entries are {materia, id}.\n"
      << "Game.Shops = {}\n";
    for (int s = 0; s < SHOP_COUNT; s ++){
        exe_file.SetOffset(SHOP_TABLE_OFFSET + s * 84);
        u16 type = exe_file.readU16LE();
        u16 count = exe_file.readU16LE();
        file << "Game.Shops[" << s << "] = {\n    type = " << type << ",\n    items = {";
        for (int i = 0; i < 10; i ++){
            u32 kind = exe_file.readU32LE();
            u32 index = exe_file.readU32LE();
            if (i >= count) continue;
            file << "\n        {" << (kind == 1 ? "true" : "false") << ", " << index << "},";
        }
        file << "\n    }\n}\n";
    }
}

void KernelDataInstaller::WriteLimitManualMessages(std::string file_name){
    // Texts of 34 bytes, ending in 0xFF, in the order of the manuals (items 87 to 94): for the
    // owner of each one, what it says when it learns the limit, when it can't yet, and when the
    // manual of another character is used on it. After them, the last one for Cait Sith, who has
    // no manual.
    const int TABLE_OFFSET = 0x005108B0;
    const int TEXT_SIZE = 34;
    const int OWNERS[] = {0, 1, 2, 3, 4, 5, 7, 8};
    const int MANUAL_COUNT = 8;
    const int CAIT_SITH = 6;
    const u8 ELLIPSIS = 0xA9;
    std::fstream file;
    file.open(file_name, std::ios::out);
    if (!file) return;
    File exe_file(exe_path_);
    auto read_text = [&](const int index){
        exe_file.SetOffset(TABLE_OFFSET + index * TEXT_SIZE);
        std::string text;
        for (int i = 0; i < TEXT_SIZE; i ++){
            const u8 character = exe_file.readU8();
            if (character == 0xFF) break;
            if (character == ELLIPSIS) text += "...";
            else if (ENGLISH_CHARS[character] == '"') text += '\'';
            else if (ENGLISH_CHARS[character] != 0) text += ENGLISH_CHARS[character];
        }
        return text;
    };
    file << "-- What each character (by ID) says when a manual of the last limit breaks is used.\n"
      << "Game.LimitManualMessages = {}\n";
    for (int m = 0; m < MANUAL_COUNT; m ++){
        file << "Game.LimitManualMessages[" << OWNERS[m] << "] = {\n"
          << "    learned = \"" << read_text(m * 3) << "\",\n"
          << "    not_ready = \"" << read_text(m * 3 + 1) << "\",\n"
          << "    other = \"" << read_text(m * 3 + 2) << "\",\n"
          << "}\n";
    }
    file << "Game.LimitManualMessages[" << CAIT_SITH << "] = {\n"
      << "    other = \"" << read_text(MANUAL_COUNT * 3) << "\",\n"
      << "}\n";
}

void KernelDataInstaller::WriteMateriaStealValues(std::string file_name){
    // A byte for each materia ID: the higher, the sooner it is stolen.
    const int TABLE_OFFSET = 0x00510E88;
    const int MATERIA_COUNT = 96;
    std::fstream file;
    file.open(file_name, std::ios::out);
    if (!file) return;
    File exe_file(exe_path_);
    exe_file.SetOffset(TABLE_OFFSET);
    file << "-- How valuable each materia is (by ID) when they are stolen: the highest are taken.\n"
      << "Game.MateriaStealValues = {\n";
    for (int id = 0; id < MATERIA_COUNT; id ++)
        file << "    [" << id << "] = " << static_cast<int>(exe_file.readU8()) << ",\n";
    file << "}\n";
}

