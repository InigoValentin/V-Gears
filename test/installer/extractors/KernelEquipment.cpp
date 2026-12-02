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
    const int WEAPON_DATA = 5;
    const int ARMOR_DATA = 6;
    const int ACCESSORY_DATA = 7;
    const int WEAPON_DESCRIPTIONS = 12;
    const int ARMOR_DESCRIPTIONS = 13;
    const int ACCESSORY_DESCRIPTIONS = 14;
    const int WEAPON_NAMES = 20;
    const int ARMOR_NAMES = 21;
    const int ACCESSORY_NAMES = 22;

    bool Has(const std::string& text, const std::string& part){return text.find(part) != std::string::npos;}

    void Put8(Bytes& b, const unsigned value){b.push_back(static_cast<unsigned char>(value));}

    // A weapon of 44 bytes.
    Bytes Weapon(const unsigned damage, const unsigned power, const unsigned growth, const unsigned model, const unsigned equip,
      const unsigned element, const unsigned restrict){
        Bytes b;
        Put8(b, 0x01); Put8(b, 0); Put8(b, damage); Put8(b, 0);
        Put8(b, power); Put8(b, 0); Put8(b, growth); Put8(b, 5);
        Put8(b, 90); Put8(b, model); Put8(b, 0); Put8(b, 0);
        Put16(b, 0x33);
        Put16(b, equip);
        Put16(b, element);
        Put16(b, 0);
        for (const unsigned stat : {0x00u, 0xFFu, 0xFFu, 0xFFu}) Put8(b, stat);       // The first stat bonus is the strength.
        for (const unsigned bonus : {5u, 0u, 0u, 0u}) Put8(b, bonus);
        for (const unsigned slot : {0x01u, 0x02u, 0x00u, 0x05u, 0x00u, 0x00u, 0x00u, 0x00u}) Put8(b, slot);
        Put8(b, 11); Put8(b, 12); Put8(b, 13); Put8(b, 14);
        Put16(b, 0);
        Put16(b, restrict);
        return b;
    }

    // An armor of 36 bytes.
    Bytes Armor(const unsigned mode, const unsigned defense, const unsigned growth, const unsigned equip, const unsigned element,
      const unsigned status){
        Bytes b;
        Put8(b, 0); Put8(b, mode); Put8(b, defense); Put8(b, defense + 1); Put8(b, 6); Put8(b, 7); Put8(b, status);
        Put16(b, 0);
        for (const unsigned slot : {0x01u, 0x01u, 0x02u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u}) Put8(b, slot);
        Put8(b, growth);
        Put16(b, equip);
        Put16(b, element);
        Put16(b, 0);
        for (const unsigned stat : {0x01u, 0xFFu, 0xFFu, 0xFFu}) Put8(b, stat);
        for (const unsigned bonus : {3u, 0u, 0u, 0u}) Put8(b, bonus);
        Put16(b, 0);
        Put16(b, 0);
        return b;
    }

    // An accessory of 16 bytes.
    Bytes Accessory(const unsigned mode, const unsigned effect, const unsigned element, const unsigned status, const unsigned equip){
        Bytes b;
        Put8(b, 0x02); Put8(b, 0xFF); Put8(b, 4); Put8(b, 0);
        Put8(b, mode); Put8(b, effect);
        Put16(b, element);
        Put32(b, status);
        Put16(b, equip);
        Put16(b, 0);
        return b;
    }

    std::vector<std::string> Names(const std::string& prefix, const size_t named, const size_t total){
        std::vector<std::string> texts;
        for (size_t i = 0; i < total; ++ i) texts.push_back(i < named ? prefix + std::to_string(i) : "");
        return texts;
    }

    Bytes Concatenate(const std::vector<Bytes>& parts){
        Bytes all;
        for (const Bytes& part : parts) all.insert(all.end(), part.begin(), part.end());
        return all;
    }

}

BOOST_AUTO_TEST_CASE(TestKernelWeaponsHaveStatsSlotsUsersAndSounds){
    TestLog::Ensure();
    Files files;
    files.Kernel({{WEAPON_DATA, Concatenate({Weapon(0x42, 12, 2, 0x31, 0x0003, 0x0002, 0x0000), Weapon(0x00, 3, 9, 0x00, 0, 0xFFFF, 0x000F)})},
      {WEAPON_DESCRIPTIONS, TextSection(Names("Weapon description ", 2, 3))}, {WEAPON_NAMES, TextSection(Names("Sword", 2, 3))}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    BOOST_CHECK_EQUAL(installer.ReadWeapons(), 2);
    installer.WriteWeapons(files.Output("weapons.lua"));
    const std::string lua = files.Read("weapons.lua");
    // The weapons are the items from 128 on.
    BOOST_CHECK(Has(lua, "Game.Items[128] = {\n    type = Inventory.ITEM_TYPE.WEAPON,\n    id = 128,"));
    BOOST_CHECK(Has(lua, "name = \"Sword0\""));
    BOOST_CHECK(Has(lua, "camera = 51"));
    BOOST_CHECK(Has(lua, "sound = 11,\n    sound_critical = 12,\n    sound_miss = 13"));
    BOOST_CHECK(Has(lua, "effect = 14"));
    BOOST_CHECK(Has(lua, "dmg_formula = 4"));
    BOOST_CHECK(Has(lua, "dmg_modifier = 2"));
    BOOST_CHECK(Has(lua, "power = 12"));
    BOOST_CHECK(Has(lua, "growth = 2"));
    // The model is the low nybble and the animation the high one.
    BOOST_CHECK(Has(lua, "model = 1,\n    animation = 3,"));
    BOOST_CHECK(Has(lua, "slots = {"));
    BOOST_CHECK(Has(lua, "users = {0, 1, }"));
    BOOST_CHECK(Has(lua, "elements = {1, }"));
    BOOST_CHECK(Has(lua, "stats = {\n        str = 5,\n    },"));
    // A growth that does not exist is the normal one, and the restrictions are bits.
    BOOST_CHECK(Has(lua, "Game.Items[129]"));
    BOOST_CHECK(Has(lua, "growth = 1,"));
    BOOST_CHECK(Has(lua, "sell = 0,\n    battle = 0,\n    menu = 0,\n    throw = 0,"));
}

BOOST_AUTO_TEST_CASE(TestKernelArmorsHaveDefenseEvasionAndElements){
    Files files;
    files.Kernel({{ARMOR_DATA, Concatenate({Armor(0x01, 10, 2, 0x0001, 0x0004, 0x07), Armor(0xFF, 20, 5, 0x0400, 0xFFFF, 0xFF)})},
      {ARMOR_DESCRIPTIONS, TextSection(Names("Armor description ", 2, 3))}, {ARMOR_NAMES, TextSection(Names("Bangle", 2, 3))}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    BOOST_CHECK_EQUAL(installer.ReadArmors(), 2);
    installer.WriteArmors(files.Output("armors.lua"));
    const std::string lua = files.Read("armors.lua");
    BOOST_CHECK(Has(lua, "Game.Items[256] = {\n    type = Inventory.ITEM_TYPE.ARMOR,\n    id = 256,"));
    BOOST_CHECK(Has(lua, "defense = {physical = 10, magical = 11},"));
    BOOST_CHECK(Has(lua, "evasion = {physical = 6, magical = 7},"));
    BOOST_CHECK(Has(lua, "growth = 2,"));
    BOOST_CHECK(Has(lua, "status = {7},"));
    BOOST_CHECK(Has(lua, "{id = 2, mode = 1},"));
    BOOST_CHECK(Has(lua, "users = {0, }"));
    // The armor with the mode 255 has no elements, no status, and an unknown growth is the normal one.
    BOOST_CHECK(Has(lua, "Game.Items[257]"));
    BOOST_CHECK(Has(lua, "status = {},\n    elements = {},"));
    BOOST_CHECK(Has(lua, "users = {10, }"));
}

BOOST_AUTO_TEST_CASE(TestKernelAccessoriesHaveEffectsStatusesAndElements){
    Files files;
    files.Kernel({{ACCESSORY_DATA, Concatenate({Accessory(0x00, 3, 0x0008, 0x00000011, 0x0007), Accessory(0xFF, 0xFF, 0xFFFF, 0, 0)})},
      {ACCESSORY_DESCRIPTIONS, TextSection(Names("Accessory description ", 2, 3))}, {ACCESSORY_NAMES, TextSection(Names("Ring", 2, 3))}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    BOOST_CHECK_EQUAL(installer.ReadAccessories(), 2);
    installer.WriteAccessories(files.Output("accessories.lua"));
    const std::string lua = files.Read("accessories.lua");
    BOOST_CHECK(Has(lua, "Game.Items[288] = {\n    type = Inventory.ITEM_TYPE.ACCESSORY,\n    id = 288,"));
    BOOST_CHECK(Has(lua, "special_effect = {3},"));
    BOOST_CHECK(Has(lua, "{id = 3, mode = 0},"));
    BOOST_CHECK(Has(lua, "users = {0, 1, 2, }"));
    // The second has no effect and no elements.
    BOOST_CHECK(Has(lua, "special_effect = {},"));
    BOOST_CHECK(Has(lua, "elements = {},"));
}

BOOST_AUTO_TEST_CASE(TestKernelEquipmentStopsAtTheFirstWithoutName){
    Files files;
    files.Kernel({{WEAPON_DATA, Weapon(0, 0, 0, 0, 0, 0, 0)}, {WEAPON_DESCRIPTIONS, TextSection({""})}, {WEAPON_NAMES, TextSection({""})},
      {ARMOR_DATA, Armor(0, 0, 0, 0, 0, 0)}, {ARMOR_DESCRIPTIONS, TextSection({""})}, {ARMOR_NAMES, TextSection({""})},
      {ACCESSORY_DATA, Accessory(0, 0, 0, 0, 0)}, {ACCESSORY_DESCRIPTIONS, TextSection({""})}, {ACCESSORY_NAMES, TextSection({""})}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    BOOST_CHECK_EQUAL(installer.ReadWeapons(), 0);
    BOOST_CHECK_EQUAL(installer.ReadArmors(), 0);
    BOOST_CHECK_EQUAL(installer.ReadAccessories(), 0);
}
