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
    const int MATERIA_DATA = 8;
    const int MATERIA_DESCRIPTIONS = 15;
    const int MATERIA_NAMES = 23;

    bool Has(const std::string& text, const std::string& part){return text.find(part) != std::string::npos;}

    struct Record{
        unsigned type_raw = 0;
        unsigned stat = 0;
        unsigned status = 0;
        unsigned element = 0xFF;
        unsigned ap[4] = {1, 2, 3, 65535};
        unsigned attribute[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    };

    // The 96 materia, where the first ones are the given and have a name.
    void Install(Files& files, const std::vector<Record>& records){
        Bytes data;
        std::vector<std::string> names, descriptions;
        for (int i = 0; i < 96; ++ i){
            const Record record = i < static_cast<int>(records.size()) ? records[i] : Record();
            for (int a = 0; a < 4; ++ a) Put16(data, record.ap[a]);
            data.push_back(static_cast<unsigned char>(record.stat));
            data.push_back(static_cast<unsigned char>(record.status & 0xFF));
            data.push_back(static_cast<unsigned char>((record.status >> 8) & 0xFF));
            data.push_back(static_cast<unsigned char>((record.status >> 16) & 0xFF));
            data.push_back(static_cast<unsigned char>(record.element));
            data.push_back(static_cast<unsigned char>(record.type_raw));
            for (int a = 0; a < 6; ++ a) data.push_back(static_cast<unsigned char>(record.attribute[a]));
            names.push_back(i < static_cast<int>(records.size()) ? "Materia" + std::to_string(i) : "");
            descriptions.push_back(i < static_cast<int>(records.size()) ? "Description" + std::to_string(i) : "");
        }
        files.Kernel({{MATERIA_DATA, data}, {MATERIA_DESCRIPTIONS, TextSection(descriptions)}, {MATERIA_NAMES, TextSection(names)}});
    }

}

BOOST_AUTO_TEST_CASE(TestKernelMateriaHaveNamesLevelsStatsAndElements){
    TestLog::Ensure();
    Files files;
    Record fire;
    fire.type_raw = 0x09;              // Magic materia (the colour of the materia is the lower nybble).
    fire.stat = 0x0B;                  // Mag +1, hp -2, mp +2, str -1.
    fire.status = 0x000005;
    fire.element = 3;
    fire.attribute[0] = 7;
    fire.attribute[1] = 8;
    Install(files, {fire});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    BOOST_CHECK_EQUAL(installer.ReadMateria(), 1);
    installer.WriteMateria(files.Output("materia.lua"));
    const std::string lua = files.Read("materia.lua");
    BOOST_CHECK(Has(lua, "Game.Materia[0] = {\n    price = 50,"));
    BOOST_CHECK(Has(lua, "name = \"Materia0\""));
    BOOST_CHECK(Has(lua, "description = \"Description0\""));
    // The levels: the points are in hundreds, and the 65535 means no more levels.
    BOOST_CHECK(Has(lua, "levels_ap = {[1] = 0, [2] = 100, [3] = 200, [4] = 300, }"));
    BOOST_CHECK(Has(lua, "elements = {3}"));
    BOOST_CHECK(Has(lua, "str = -1,"));
    BOOST_CHECK(Has(lua, "mag = 1,"));
    BOOST_CHECK(Has(lua, "hp = -2,"));
    BOOST_CHECK(Has(lua, "mp = 2,"));
    BOOST_CHECK(Has(lua, "magic = {\n        [1] = 7, -- \n        [2] = 8, -- \n    }"));
}

BOOST_AUTO_TEST_CASE(TestKernelMateriaWithoutElementOrStatsAndWithAllTheLevels){
    Files files;
    Record plain;
    plain.type_raw = 0x00;
    plain.ap[3] = 5;
    Install(files, {plain});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    installer.ReadMateria();
    installer.WriteMateria(files.Output("materia.lua"));
    const std::string lua = files.Read("materia.lua");
    BOOST_CHECK(Has(lua, "[5] = 500, }"));
    BOOST_CHECK(Has(lua, "elements = {}"));
    BOOST_CHECK(Has(lua, "stats = {},"));
}

BOOST_AUTO_TEST_CASE(TestKernelSummonMateriaHaveTheSummonAndTheTimesOfEachLevel){
    Files files;
    Record summon;
    summon.type_raw = 0x0B;
    summon.attribute[0] = 2;
    summon.attribute[1] = 1;
    summon.attribute[2] = 2;
    Install(files, {summon});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    installer.ReadMateria();
    installer.WriteMateria(files.Output("materia.lua"));
    BOOST_CHECK(Has(files.Read("materia.lua"), "summon = 2, -- "));
    BOOST_CHECK(Has(files.Read("materia.lua"), "times = {[1] = 1, [2] = 2, [3] = 255, [4] = 255, [5] = 255, }"));
}

BOOST_AUTO_TEST_CASE(TestKernelCommandMateria){
    Files files;
    Record replace;
    replace.type_raw = 0x02;
    replace.attribute[0] = 5;
    Record w;
    w.type_raw = 0x03;
    w.attribute[0] = 21;
    Record normal;
    normal.type_raw = 0x06;
    normal.attribute[0] = 7;
    Record e_skill;
    e_skill.type_raw = 0x07;
    e_skill.attribute[0] = 6;
    Record master;
    master.type_raw = 0x08;
    Install(files, {replace, w, normal, e_skill, master});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    installer.ReadMateria();
    installer.WriteMateria(files.Output("materia.lua"));
    const std::string lua = files.Read("materia.lua");
    BOOST_CHECK(Has(lua, "command = {\n        [1] = 5, -- \n    },\n    command_replace = 1 -- Attack"));
    BOOST_CHECK(Has(lua, "command_replace = 2 -- "));
    BOOST_CHECK(Has(lua, "[1] = 7, -- \n    }\n"));
    BOOST_CHECK(Has(lua, "Game.Materia[4]"));
}

BOOST_AUTO_TEST_CASE(TestKernelSupportMateriaNameTheirLink){
    const std::vector<std::pair<unsigned, std::string>> links = {
      {0x51, "ALL"}, {0x54, "COMMAND_COUNTER"}, {0x55, "MAGIC_COUNTER"}, {0x56, "SNEAK_ATTACK"}, {0x57, "FINAL_ATTACK"},
      {0x58, "MP_TURBO"}, {0x59, "MP_ABSORB"}, {0x5A, "HP_ABSORB"}, {0x5C, "ADDED_CUT"}, {0x5D, "STEAL_AS_WELL"},
      {0x5E, "ELEMENTAL"}, {0x5F, "ADDED_EFFECT"}, {0x63, "QUADRA_MAGIC"}
    };
    Files files;
    std::vector<Record> records;
    for (const auto& link : links){
        Record support;
        support.type_raw = 0x05;
        support.attribute[0] = link.first;
        support.attribute[1] = 4;
        records.push_back(support);
    }
    Record unknown;
    unknown.type_raw = 0x05;
    unknown.attribute[0] = 0x01;
    records.push_back(unknown);
    Install(files, records);
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    installer.ReadMateria();
    installer.WriteMateria(files.Output("materia.lua"));
    const std::string lua = files.Read("materia.lua");
    for (const auto& link : links)
        BOOST_CHECK_MESSAGE(Has(lua, "id = Materia.LINK." + link.second + ","), link.second);
    BOOST_CHECK(Has(lua, "id = nil,"));
    BOOST_CHECK(Has(lua, "param = {[1] = 4, }"));
}

BOOST_AUTO_TEST_CASE(TestKernelIndependentMateriaNameTheirAbility){
    struct Ability{unsigned sub_type; unsigned attribute; const char* name;};
    const std::vector<Ability> abilities = {
      {0x00, 0x02, "MAG_PLUS"}, {0x00, 0x04, "DEX_PLUS"}, {0x00, 0x05, "LCK_PLUS"}, {0x00, 0x08, "HP_PLUS"}, {0x00, 0x09, "MP_PLUS"},
      {0x00, 0x0A, "EXP_PLUS"}, {0x00, 0x0B, "COVER"}, {0x00, 0x0C, "UNDERWATER"}, {0x00, 0x50, "LONG_RANGE"},
      {0x00, 0x53, "COUNTER_ATTACK"}, {0x00, 0x62, "HP_MP"}, {0x01, 0x00, "MONEY_PLUS"}, {0x01, 0x03, "PREEMPTIVE"},
      {0x04, 0x00, "MEGA_ALL"}
    };
    Files files;
    std::vector<Record> records;
    const auto add = [&records](const Ability& ability){
        Record record;
        record.type_raw = ability.sub_type;
        record.attribute[0] = ability.attribute;
        records.push_back(record);
    };
    // The encounter materia are known by their position: 7, 8 and 9, so the others go around them.
    for (size_t i = 0; i < 7; ++ i) add(abilities[i]);
    for (int i = 0; i < 3; ++ i) add(Ability{0x01, 0x01, ""});
    for (size_t i = 7; i < abilities.size(); ++ i) add(abilities[i]);
    Record unknown;
    unknown.type_raw = 0x0F;
    records.push_back(unknown);
    Install(files, records);
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    installer.ReadMateria();
    installer.WriteMateria(files.Output("materia.lua"));
    const std::string lua = files.Read("materia.lua");
    for (const Ability& ability : abilities)
        BOOST_CHECK_MESSAGE(Has(lua, std::string("id = Materia.ABILITY.") + ability.name + ","), ability.name);
    BOOST_CHECK(Has(lua, "id = Materia.ABILITY.ENCOUNTER_DOWN,"));
    BOOST_CHECK(Has(lua, "id = Materia.ABILITY.ENCOUNTER_UP,"));
    BOOST_CHECK(Has(lua, "id = Materia.ABILITY.ENCOUNTER_CHOCOBO,"));
    BOOST_CHECK(Has(lua, "id = nil,"));
}

BOOST_AUTO_TEST_CASE(TestKernelMateriaThatPointToNamesThatDoNotExistHaveNoComment){
    Files files;
    Record w;
    w.type_raw = 0x03;
    w.attribute[0] = 5;           // Minus 19 is not a command.
    Record magic;
    magic.type_raw = 0x09;
    magic.attribute[0] = 250;     // The table of the names of the attacks has 256 places.
    Install(files, {w, magic});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    installer.ReadMateria();
    installer.WriteMateria(files.Output("materia.lua"));
    const std::string lua = files.Read("materia.lua");
    BOOST_CHECK(Has(lua, "command_replace = -14 -- \n"));
    BOOST_CHECK(Has(lua, "[1] = 250, -- \n"));
}
