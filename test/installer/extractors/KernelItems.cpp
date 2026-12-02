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
    const int ITEM_DATA = 4;
    const int ITEM_DESCRIPTIONS = 11;
    const int KEY_ITEM_DESCRIPTIONS = 16;
    const int ITEM_NAMES = 19;
    const int KEY_ITEM_NAMES = 24;

    bool Has(const std::string& text, const std::string& part){return text.find(part) != std::string::npos;}

    // The record of an item of 28 bytes.
    Bytes Item(const unsigned camera, const unsigned restrict, const unsigned target, const unsigned effect,
      const unsigned damage, const unsigned power, const unsigned condition, const unsigned element){
        Bytes b;
        Put32(b, 0);
        Put32(b, 0);
        Put16(b, camera);
        Put16(b, restrict);
        b.push_back(static_cast<unsigned char>(target));
        b.push_back(static_cast<unsigned char>(effect));
        b.push_back(static_cast<unsigned char>(damage));
        b.push_back(static_cast<unsigned char>(power));
        b.push_back(static_cast<unsigned char>(condition));
        b.push_back(0xFF);      // No status change.
        b.push_back(0);
        b.push_back(0);
        Put32(b, 0);
        Put16(b, element);
        Put16(b, 0);
        return b;
    }

}

BOOST_AUTO_TEST_CASE(TestKernelItemsAreReadUntilTheFirstWithoutName){
    TestLog::Ensure();
    Files files;
    Bytes records = Item(0x10, 0x0007, 0x01, 5, 0x32, 100, 1, 0x0001);
    const Bytes second = Item(0x20, 0x0000, 0x00, 6, 0x00, 7, 0, 0xFFFF);
    records.insert(records.end(), second.begin(), second.end());
    // The third name is empty: the list ends there.
    files.Kernel({{ITEM_DATA, records}, {ITEM_DESCRIPTIONS, TextSection({"Restores HP", "Dull", ""})},
      {ITEM_NAMES, TextSection({"Potion", "Ether", ""})}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    BOOST_CHECK_EQUAL(installer.ReadItems(), 2);
    installer.WriteItems(files.Output("items.lua"));
    const std::string lua = files.Read("items.lua");
    BOOST_CHECK(Has(lua, "Game.Items[0] = {"));
    BOOST_CHECK(Has(lua, "Game.Items[1] = {"));
    BOOST_CHECK(!Has(lua, "Game.Items[2]"));
    BOOST_CHECK(Has(lua, "name = \"Potion\""));
    BOOST_CHECK(Has(lua, "description = \"Restores HP\""));
    BOOST_CHECK(Has(lua, "camera = 16"));
    BOOST_CHECK(Has(lua, "power = 100"));
    BOOST_CHECK(Has(lua, "effect = 5"));
    // The damage byte has the formula in the high nybble and the modifier in the low one.
    BOOST_CHECK(Has(lua, "dmg_formula = 3"));
    BOOST_CHECK(Has(lua, "dmg_modifier = 2"));
    BOOST_CHECK(Has(lua, "target = {selectable = 1"));
    BOOST_CHECK(Has(lua, "price = 50"));
}

BOOST_AUTO_TEST_CASE(TestKernelItemsWithoutNamesAreNone){
    Files files;
    files.Kernel({{ITEM_DATA, Item(0, 0, 0, 0, 0, 0, 0, 0)}, {ITEM_DESCRIPTIONS, TextSection({""})}, {ITEM_NAMES, TextSection({""})}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    BOOST_CHECK_EQUAL(installer.ReadItems(), 0);
    installer.WriteItems(files.Output("items.lua"));
    BOOST_CHECK(files.Read("items.lua").empty());
}

BOOST_AUTO_TEST_CASE(TestKernelPricesComeFromTheExecutable){
    Files files;
    Bytes first, materia;
    for (int i = 0; i < 320; ++ i) Put32(first, 10 + i);
    for (int i = 0; i < 96; ++ i) Put32(materia, 1000 + i);
    files.Exe({{0x00514518, first}, {0x00514B18, materia}});
    files.Kernel({{ITEM_DATA, Item(0, 0, 0, 0, 0, 0, 0, 0)}, {ITEM_DESCRIPTIONS, TextSection({"x", ""})}, {ITEM_NAMES, TextSection({"Item", ""})}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    installer.ReadPrices();
    installer.ReadItems();
    installer.WriteItems(files.Output("items.lua"));
    BOOST_CHECK(Has(files.Read("items.lua"), "price = 10,"));
}

BOOST_AUTO_TEST_CASE(TestKernelKeyItemsHaveNamesAndDescriptions){
    Files files;
    files.Kernel({{KEY_ITEM_DESCRIPTIONS, TextSection({"A card", "A key", ""})}, {KEY_ITEM_NAMES, TextSection({"Member Card", "Basement Key", ""})}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    BOOST_CHECK_EQUAL(installer.ReadKeyItems(), 2);
    installer.WriteKeyItems(files.Output("key.lua"));
    const std::string lua = files.Read("key.lua");
    BOOST_CHECK(Has(lua, "Game.Key_Items[0] = {"));
    BOOST_CHECK(Has(lua, "name = \"Member Card\""));
    BOOST_CHECK(Has(lua, "description = \"A key\""));
}

BOOST_AUTO_TEST_CASE(TestKernelShopsComeFromTheExecutable){
    Files files;
    Bytes shop;
    // The shop 0: type 2 with two entries, an item (index 5) and a materia (id 9).
    Put16(shop, 2);
    Put16(shop, 2);
    Put32(shop, 0); Put32(shop, 5);
    Put32(shop, 1); Put32(shop, 9);
    for (int i = 2; i < 10; ++ i){Put32(shop, 0); Put32(shop, 4242);}
    files.Exe({{0x00512AD8, shop}});
    files.Kernel({{ITEM_NAMES, TextSection({""})}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    installer.WriteShops(files.Output("shops.lua"));
    const std::string lua = files.Read("shops.lua");
    BOOST_CHECK(Has(lua, "Game.Shops[0] = {\n    type = 2,"));
    BOOST_CHECK(Has(lua, "{false, 5},"));
    BOOST_CHECK(Has(lua, "{true, 9},"));
    // Only the entries that the shop says it has.
    BOOST_CHECK(!Has(lua, "4242"));
    BOOST_CHECK(Has(lua, "Game.Shops[79]"));
}

BOOST_AUTO_TEST_CASE(TestKernelStealValuesAreOneByteForEachMateria){
    Files files;
    Bytes values;
    for (int i = 0; i < 96; ++ i) values.push_back(static_cast<unsigned char>(i));
    files.Exe({{0x00510E88, values}});
    files.Kernel({{ITEM_NAMES, TextSection({""})}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    installer.WriteMateriaStealValues(files.Output("steal.lua"));
    const std::string lua = files.Read("steal.lua");
    BOOST_CHECK(Has(lua, "[0] = 0,"));
    BOOST_CHECK(Has(lua, "[95] = 95,"));
}

BOOST_AUTO_TEST_CASE(TestKernelLimitManualMessagesAreTextsOfTheExecutable){
    Files files;
    Bytes texts(34 * 25, 0xFF);
    // The first text: "Hi" and the ellipsis; the rest are empty (their first byte is the end mark).
    const Bytes hi = Encode("Hi");
    std::copy(hi.begin(), hi.end(), texts.begin());
    texts[hi.size()] = 0xA9;
    texts[hi.size() + 1] = 0xFF;
    files.Exe({{0x005108B0, texts}});
    files.Kernel({{ITEM_NAMES, TextSection({""})}});
    KernelDataInstaller installer(files.KernelPath(), files.ExePath());
    installer.WriteLimitManualMessages(files.Output("manuals.lua"));
    const std::string lua = files.Read("manuals.lua");
    BOOST_CHECK(Has(lua, "Game.LimitManualMessages[0] = {\n    learned = \"Hi...\","));
    BOOST_CHECK(Has(lua, "Game.LimitManualMessages[6] = {"));
    BOOST_CHECK(Has(lua, "Game.LimitManualMessages[8] = {"));
}
