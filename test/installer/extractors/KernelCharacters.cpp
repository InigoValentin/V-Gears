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

#include <boost/test/unit_test.hpp>
#include "DataFolder.h"
#include "KernelBuilder.h"
#include "TestLog.h"

using namespace KernelBuilder;

namespace{

    // The positions of the sections of KERNEL.BIN that this file uses.
    const int BATTLE_AND_GROWTH_DATA = 2;
    const int INITIALIZATION_DATA = 3;

    bool Has(const std::string& text, const std::string& part){return text.find(part) != std::string::npos;}

    void Put8(Bytes& b, const unsigned value){b.push_back(static_cast<unsigned char>(value));}

    // The data of a character of the battle section: 56 bytes.
    Bytes Growth(const unsigned level, const unsigned limit_2_kills, const unsigned limit_3_kills, const unsigned second_limit,
      const unsigned fourth_limit){
        Bytes b;
        for (unsigned i = 0; i < 9; ++ i) Put8(b, 10 + i);          // The curves.
        Put8(b, 0);
        Put8(b, level);
        Put8(b, 0);
        // The limits: three for each of the first three levels and one for the fourth.
        for (const unsigned limit : {1u, second_limit, 3u, 4u, second_limit, 6u, 7u, second_limit, 9u, fourth_limit, 255u, 255u}) Put8(b, limit);
        Put16(b, limit_2_kills);
        Put16(b, limit_3_kills);
        for (unsigned uses = 1; uses <= 6; ++ uses) Put16(b, uses * 100);
        for (unsigned divisor = 1; divisor <= 4; ++ divisor) Put32(b, divisor * 10);
        return b;
    }

    // A character of the savemap, 132 bytes.
    Bytes SaveCharacter(const unsigned id, const unsigned level, const std::string& name, const unsigned weapon, const unsigned armor,
      const unsigned accessory, const unsigned status, const unsigned row, const unsigned learned, const bool materia){
        Bytes b;
        Put8(b, id);
        Put8(b, level);
        for (unsigned stat = 0; stat < 6; ++ stat) Put8(b, 10 + stat);
        for (unsigned bonus = 0; bonus < 6; ++ bonus) Put8(b, bonus);
        Put8(b, 2);                                // The limit level.
        Put8(b, 77);                               // The limit bar.
        Bytes text = Encode(name);
        text.push_back(0xFF);
        text.resize(12, 0xFF);
        b.insert(b.end(), text.begin(), text.end());
        Put8(b, weapon); Put8(b, armor); Put8(b, accessory); Put8(b, status); Put8(b, row); Put8(b, 33);
        Put16(b, learned);
        Put16(b, 55);                              // Kills.
        Put16(b, 1); Put16(b, 2); Put16(b, 3);     // Uses.
        Put16(b, 400); Put16(b, 380); Put16(b, 90); Put16(b, 80);
        Put32(b, 0);
        Put16(b, 410); Put16(b, 95);
        Put32(b, 12345);
        for (int m = 0; m < 16; ++ m){
            const bool used = materia && (m == 0 || m == 8);
            Put8(b, used ? 5 + m : 0xFF);
            Put8(b, used ? 0x10 : 0xFF); Put8(b, used ? 0x01 : 0xFF); Put8(b, used ? 0x00 : 0xFF);
        }
        Put32(b, 777);
        return b;
    }

    Bytes Concatenate(const std::vector<Bytes>& parts){
        Bytes all;
        for (const Bytes& part : parts) all.insert(all.end(), part.begin(), part.end());
        return all;
    }

}

BOOST_AUTO_TEST_CASE(TestKernelCharactersHaveCurvesLevelsAndLimits){
    TestLog::Ensure();
    // The names of the characters come from the metadata of the game.
    InDataFolder data_folder;
    Files files;
    Bytes data;
    for (int i = 0; i < 11; ++ i){
        // The character 1 has only a limit for each level, and no third level; the character 2 has no fourth limit.
        const Bytes character = Growth(i == 0 ? 5 : 1, i == 1 ? 65535 : 100, i == 1 ? 65535 : 200, i == 1 ? 255 : 2, i == 2 ? 255 : 8);
        data.insert(data.end(), character.begin(), character.end());
    }
    files.Kernel({{BATTLE_AND_GROWTH_DATA, data}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    BOOST_CHECK_EQUAL(installer.ReadCharacters(), 11);
    installer.WriteCharacters(files.Output("characters.lua"));
    const std::string lua = files.Read("characters.lua");
    BOOST_CHECK(Has(lua, "Game.Characters[0] = {\n    id = 0,\n    name = \"Cloud\","));
    BOOST_CHECK(Has(lua, "initial_level = \"5\""));
    BOOST_CHECK(Has(lua, "str = 10,\n        vit = 11,\n        mag = 12,"));
    BOOST_CHECK(Has(lua, "exp = 18,"));
    BOOST_CHECK(Has(lua, "limit_divisors = {10, 20, 30, 40},"));
    BOOST_CHECK(Has(lua, "kills = 100,"));
    BOOST_CHECK(Has(lua, "kills = 200,"));
    BOOST_CHECK(Has(lua, "uses = 100\n"));
    BOOST_CHECK(Has(lua, "[4] = {\n            kills = 0,"));
    BOOST_CHECK(Has(lua, "Game.Characters[10]"));
    BOOST_CHECK(Has(lua, "Game.Characters[1] = {"));
}

BOOST_AUTO_TEST_CASE(TestKernelMagicOrderIsAByteForEachSpell){
    Files files;
    Bytes data(0x1000, 0xFF);
    data[0x0F5C] = (2 << 5) | 3;
    data[0x0F5C + 1] = 0xFF;
    data[0x0F5C + 2] = (1 << 5) | 7;
    files.Kernel({{BATTLE_AND_GROWTH_DATA, data}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    installer.WriteMagicOrder(files.Output("order.lua"));
    const std::string lua = files.Read("order.lua");
    BOOST_CHECK(Has(lua, "[0] = {group = 2, position = 3},"));
    BOOST_CHECK(!Has(lua, "[1] ="));
    BOOST_CHECK(Has(lua, "[2] = {group = 1, position = 7},"));
}

BOOST_AUTO_TEST_CASE(TestKernelGrowthHasTheBonusesAndTheCurves){
    Files files;
    Bytes data(0x1000, 0);
    for (int i = 0; i < 12; ++ i){
        data[0x1F8 + i] = static_cast<unsigned char>(1 + i);
        data[0x1F8 + 12 + i] = static_cast<unsigned char>(20 + i);
        data[0x1F8 + 24 + i] = static_cast<unsigned char>(40 + i);
    }
    // The curve 5: gradient 3 and base -2 in its first point.
    data[0x1F8 + 36 + 5 * 16] = 3;
    data[0x1F8 + 36 + 5 * 16 + 1] = 0xFE;
    files.Kernel({{BATTLE_AND_GROWTH_DATA, data}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    installer.ReadGrowth();
    installer.WriteGrowth(files.Output("growth.lua"));
    const std::string lua = files.Read("growth.lua");
    BOOST_CHECK(Has(lua, "Game.Growth.bonus.primary = {[0] = 1, [1] = 2,"));
    BOOST_CHECK(Has(lua, "Game.Growth.bonus.hp = {[0] = 20,"));
    BOOST_CHECK(Has(lua, "Game.Growth.bonus.mp = {[0] = 40,"));
    BOOST_CHECK(Has(lua, "Game.Growth.curves[5] = {\n    [0] = {gradient = 3, base = -2},"));
    BOOST_CHECK(Has(lua, "Game.Growth.curves[63] = {"));
}

BOOST_AUTO_TEST_CASE(TestKernelInitialSaveMapHasNineCharactersWithTheirItems){
    Files files;
    std::vector<Bytes> characters;
    for (unsigned i = 0; i < 9; ++ i)
        characters.push_back(SaveCharacter(i, 10 + i, i == 0 ? "Cloud" : "Other", 3, 4, i == 0 ? 5 : 0xFF, i == 0 ? 0x10 : (i == 1 ? 0x20 : 0), i == 0 ? 0xFE : 0, 0x0001 | 0x0010 | 0x0200, i == 0));
    files.Kernel({{INITIALIZATION_DATA, Concatenate(characters)}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    installer.ReadInitialSaveMap();
    installer.WriteInitialSaveMap(files.Output("initial.lua"));
    const std::string lua = files.Read("initial.lua");
    BOOST_CHECK(Has(lua, "Characters[0] = {\n    char_id = 0,\n    name = \"Cloud\","));
    BOOST_CHECK(Has(lua, "level = 10,"));
    BOOST_CHECK(Has(lua, "kills = 55,"));
    BOOST_CHECK(Has(lua, "back_row = true,"));
    BOOST_CHECK(Has(lua, "exp = 12345,"));
    BOOST_CHECK(Has(lua, "exp_to_next = 777,"));
    BOOST_CHECK(Has(lua, "str = {base = 10, bonus = 0, total = 10},"));
    BOOST_CHECK(Has(lua, "hp = {current = 400, base = 380, max = 410},"));
    BOOST_CHECK(Has(lua, "bar = 77,"));
    BOOST_CHECK(Has(lua, "[1] = {[1] = true, [2] = false},"));
    BOOST_CHECK(Has(lua, "[2] = {[1] = false, [2] = true},"));
    BOOST_CHECK(Has(lua, "[4] = {[1] = true, [2] = false}"));
    BOOST_CHECK(Has(lua, "weapon = {\n        id = 131,"));
    BOOST_CHECK(Has(lua, "armor = {\n        id = 260,"));
    BOOST_CHECK(Has(lua, "accessory = 293,"));
    BOOST_CHECK(Has(lua, "accessory = nil,"));
    BOOST_CHECK(Has(lua, "[0] = {id = 5, ap = 272},"));
    BOOST_CHECK(Has(lua, "Characters.recalculate_stats(8)"));
    // The characters that are not recruited by this save have nothing of Cait Sith and Vincent.
    BOOST_CHECK(!Has(lua, "Game.RecruitRecords"));
}

BOOST_AUTO_TEST_CASE(TestKernelRecruitRecordsAreFoundInTheExecutableByTheirContents){
    Files files;
    std::vector<Bytes> characters;
    for (unsigned i = 0; i < 9; ++ i) characters.push_back(SaveCharacter(i, 5, "Name", 3, 4, 0xFF, 0, 0, 0, false));
    files.Kernel({{INITIALIZATION_DATA, Concatenate(characters)}});
    // Cait Sith (6) and Vincent (7), with weapons of their own and valid names, somewhere in the executable.
    const Bytes records = Concatenate({SaveCharacter(6, 21, "Cait Sith", 105, 4, 0xFF, 0, 0, 0, false), SaveCharacter(7, 22, "Vincent", 118, 4, 0xFF, 0, 0, 0, false)});
    files.Exe({{0x300, records}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    installer.ReadInitialSaveMap();
    installer.ReadRecruitRecords(files.ExePath());
    installer.WriteInitialSaveMap(files.Output("initial.lua"));
    const std::string lua = files.Read("initial.lua");
    BOOST_CHECK(Has(lua, "Game.RecruitRecords[6] = {\n    char_id = 6,\n    name = \"Cait Sith\","));
    BOOST_CHECK(Has(lua, "Game.RecruitRecords[7] = {\n    char_id = 7,\n    name = \"Vincent\","));
    BOOST_CHECK(Has(lua, "id = 233,"));
}

BOOST_AUTO_TEST_CASE(TestKernelRecruitRecordsThatAreNotInTheExecutableAreNotWritten){
    Files files;
    files.Exe({{0x300, Bytes(600, 1)}});
    files.Kernel({{INITIALIZATION_DATA, Bytes(9 * 132, 0)}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    installer.ReadInitialSaveMap();
    installer.ReadRecruitRecords(files.ExePath());
    installer.WriteInitialSaveMap(files.Output("initial.lua"));
    BOOST_CHECK(!Has(files.Read("initial.lua"), "RecruitRecords"));
}
