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
#include "KernelBuilder.h"
#include "TestLog.h"

using namespace KernelBuilder;

namespace{

    // The positions of the sections of KERNEL.BIN that this file uses.
    const int COMMAND_DATA = 0;
    const int ATTACK_DATA = 1;
    const int COMMAND_DESCRIPTIONS = 9;
    const int ATTACK_DESCRIPTIONS = 10;
    const int COMMAND_NAMES = 17;
    const int ATTACK_NAMES = 18;
    const int SUMMON_NAMES = 26;

    bool Has(const std::string& text, const std::string& part){return text.find(part) != std::string::npos;}

    // The names of n texts: "<prefix>0", "<prefix>1"... and then empty.
    std::vector<std::string> Texts(const std::string& prefix, const size_t named, const size_t total){
        std::vector<std::string> texts;
        for (size_t i = 0; i < total; ++ i) texts.push_back(i < named ? prefix + std::to_string(i) : "");
        return texts;
    }

    // An attack record of 28 bytes.
    Bytes Attack(const unsigned accuracy, const unsigned mp, const unsigned target, const unsigned damage, const unsigned power,
      const unsigned element, const unsigned status_change = 0xFF, const unsigned status = 0){
        Bytes b;
        b.push_back(static_cast<unsigned char>(accuracy));
        b.push_back(3);                  // Impact effect.
        b.push_back(4);                  // Hurt animation.
        b.push_back(0);
        Put16(b, mp);
        Put16(b, 9);                     // Sound.
        Put16(b, 0x11);                  // Camera for one target.
        Put16(b, 0x22);                  // And for several.
        b.push_back(static_cast<unsigned char>(target));
        b.push_back(8);                  // Effect.
        b.push_back(static_cast<unsigned char>(damage));
        b.push_back(static_cast<unsigned char>(power));
        b.push_back(0);
        b.push_back(static_cast<unsigned char>(status_change));
        b.push_back(0);
        b.push_back(0);
        Put32(b, status);
        Put16(b, element);
        Put16(b, 0);
        return b;
    }

}

BOOST_AUTO_TEST_CASE(TestKernelCommandsAreThe32OfTheKernelAndTheEmptyOnesAreSkipped){
    TestLog::Ensure();
    Files files;
    Bytes data;
    for (int i = 0; i < 32; ++ i){
        // The cursor action of the command: 1 is the magic menu, 3 the items.
        data.push_back(i == 0 ? 0 : (i == 1 ? 1 : 3));
        data.push_back(i == 1 ? 0x05 : 0x00);   // Target: selection enabled and the default for several is inverted.
        Put16(data, 0);
        Put16(data, 0x30 + i);
        Put16(data, 0x40 + i);
    }
    files.Kernel({{COMMAND_DATA, data}, {COMMAND_DESCRIPTIONS, TextSection(Texts("desc", 2, 32))},
      {COMMAND_NAMES, TextSection(Texts("Command", 2, 32))}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    BOOST_CHECK_EQUAL(installer.ReadCommands(), 2);
    installer.WriteCommands(files.Output("commands.lua"));
    const std::string lua = files.Read("commands.lua");
    BOOST_CHECK(Has(lua, "Game.Commands[0] = {\n    name = \"Command0\""));
    BOOST_CHECK(Has(lua, "menu = Battle.Menu.NONE"));
    BOOST_CHECK(Has(lua, "menu = Battle.Menu.MAGIC"));
    BOOST_CHECK(Has(lua, "camera = {single = 49, multiple = 65}"));
    BOOST_CHECK(!Has(lua, "Game.Commands[2]"));
}

BOOST_AUTO_TEST_CASE(TestKernelCommandsWithEveryKindOfCursor){
    Files files;
    Bytes data;
    for (int i = 0; i < 32; ++ i){
        data.push_back(static_cast<unsigned char>(i < 14 ? i : 200));
        data.push_back(0xFF);
        Put16(data, 0);
        Put16(data, 0);
        Put16(data, 0);
    }
    files.Kernel({{COMMAND_DATA, data}, {COMMAND_DESCRIPTIONS, TextSection(Texts("d", 32, 32))}, {COMMAND_NAMES, TextSection(Texts("c", 32, 32))}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    BOOST_CHECK_EQUAL(installer.ReadCommands(), 32);
    installer.WriteCommands(files.Output("commands.lua"));
    const std::string lua = files.Read("commands.lua");
    for (const char* menu : {"NONE", "MAGIC", "SUMMON", "ITEM", "E_SKILL", "THROW", "LIMIT", "TARGET", "W_MAGIC", "W_SUMMON", "W_ITEM", "COIN"})
        BOOST_CHECK_MESSAGE(Has(lua, std::string("menu = Battle.Menu.") + menu), menu);
}

BOOST_AUTO_TEST_CASE(TestKernelAttacksHaveTheirDataNamesAndDescriptions){
    Files files;
    Bytes data;
    const Bytes fire = Attack(100, 4, 0x01, 0x21, 20, 0x0001);
    const Bytes cure = Attack(255, 5, 0x03, 0x30, 30, 0xFFFF, 0x40 | 3, 0x2);
    data.insert(data.end(), fire.begin(), fire.end());
    data.insert(data.end(), cure.begin(), cure.end());
    data.resize(128 * 28, 0);
    std::vector<std::string> names = Texts("Attack", 2, 256);
    std::vector<std::string> descriptions = Texts("Description", 2, 256);
    // The limits have a code before the name, that is not a letter.
    names[130] = "%%Braver";
    descriptions[130] = "** Cut";
    names[131] = "%%%";
    files.Kernel({{ATTACK_DATA, data}, {ATTACK_DESCRIPTIONS, TextSection(descriptions)}, {ATTACK_NAMES, TextSection(names)}});
    files.Exe({{0x910d94 - 0x7b0000 + 0x3ae000, Bytes(56 * 0x1c, 0)}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    BOOST_CHECK_EQUAL(installer.ReadAttacks(), 192);
    installer.WriteAttacks(files.Output("attacks.lua"));
    const std::string lua = files.Read("attacks.lua");
    BOOST_CHECK(Has(lua, "Game.Attacks[0] = {\n    name = \"Attack0\",\n    description = \"Description0\""));
    BOOST_CHECK(Has(lua, "accuracy = 100"));
    BOOST_CHECK(Has(lua, "impact_effect = 3"));
    BOOST_CHECK(Has(lua, "mp = 4"));
    BOOST_CHECK(Has(lua, "camera = {single = 17, multiple = 34}"));
    BOOST_CHECK(Has(lua, "dmg_formula = 2"));
    BOOST_CHECK(Has(lua, "dmg_modifier = 1"));
    BOOST_CHECK(Has(lua, "power = 20"));
    // The second one cures a status with a chance of 3.
    BOOST_CHECK(Has(lua, "Game.Attacks[1]"));
    BOOST_CHECK(Has(lua, "chance = 3"));
    // The limits that the characters use are read from the executable, with the letters of the name.
    BOOST_CHECK(Has(lua, "Game.Attacks[130] = {\n    name = \"Braver\",\n    description = \"Cut\""));
    // The ones between those and the attacks of the forms of Vincent (190 to 197) are only names, without data.
    BOOST_CHECK(Has(lua, "Game.Attacks[184] = {\n    name = \"\""));
}

BOOST_AUTO_TEST_CASE(TestKernelAttacksAfterTheLimitsOfTheExecutableAreOnlyNames){
    Files files;
    files.Kernel({{ATTACK_DATA, Bytes(128 * 28, 0)}, {ATTACK_DESCRIPTIONS, TextSection(Texts("d", 256, 256))}, {ATTACK_NAMES, TextSection(Texts("Name", 256, 256))}});
    // The executable is not there (an empty file is read as zeros): the 56 limits of the characters and the 8 attacks of the forms are read as attacks.
    KernelDataInstaller installer(files.KernelPath(), files.Output("missing.exe"));
    BOOST_CHECK_EQUAL(installer.ReadAttacks(), 192);
    installer.WriteAttacks(files.Output("attacks.lua"));
    const std::string lua = files.Read("attacks.lua");
    BOOST_CHECK(Has(lua, "Game.Attacks[200] = {\n    name = \"Name200\",\n    description = \"d200\"\n}"));
}

BOOST_AUTO_TEST_CASE(TestKernelSummonNamesAreReadUntilTheFirstEmpty){
    Files files;
    files.Kernel({{SUMMON_NAMES, TextSection({"Choco/Mog", "Shiva", "", "Ifrit"})}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    BOOST_CHECK_EQUAL(installer.ReadSummonNames(), 2);
    installer.WriteSummonNames(files.Output("summons.lua"));
    BOOST_CHECK_EQUAL(files.Read("summons.lua"), "Game.Summon_Names[0] = {\"Choco/Mog\"}\nGame.Summon_Names[1] = {\"Shiva\"}\n");
}
