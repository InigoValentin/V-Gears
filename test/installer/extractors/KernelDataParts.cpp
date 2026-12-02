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
#include <sstream>
#include "installer/extractors/KernelDataParts.h"

using namespace KernelData;

BOOST_AUTO_TEST_CASE(TestKernelPartsTargetBits){
    Target target;
    ReadTarget(0x00, target);
    BOOST_CHECK(!target.selection_enabled && !target.default_enemy && !target.default_multiple && !target.toggle_multiple);
    BOOST_CHECK(!target.fixed_row && !target.short_range && !target.all_rows && !target.random);
    ReadTarget(0xFF, target);
    BOOST_CHECK(target.selection_enabled && target.default_enemy && target.default_multiple && target.toggle_multiple);
    BOOST_CHECK(target.fixed_row && target.short_range && target.all_rows && target.random);
    // Each bit is one field.
    ReadTarget(0x04, target);
    BOOST_CHECK(target.default_multiple);
    BOOST_CHECK(!target.selection_enabled && !target.default_enemy && !target.toggle_multiple && !target.random);
    ReadTarget(0x80, target);
    BOOST_CHECK(target.random);
    BOOST_CHECK(!target.default_multiple);
}

BOOST_AUTO_TEST_CASE(TestKernelPartsElements){
    std::vector<int> elements;
    ReadElements(0, elements);
    BOOST_CHECK(elements.empty());
    ReadElements((1 << FIRE) | (1 << BOLT) | (1 << HIDDEN), elements);
    BOOST_REQUIRE_EQUAL(elements.size(), 3u);
    BOOST_CHECK_EQUAL(elements[0], int(FIRE));
    BOOST_CHECK_EQUAL(elements[1], int(BOLT));
    BOOST_CHECK_EQUAL(elements[2], int(HIDDEN));
}

BOOST_AUTO_TEST_CASE(TestKernelPartsAllElementsMeansNoElement){
    // In KERNEL.BIN the records without an element have all of them marked.
    std::vector<int> elements;
    ReadElements(0xFFFF, elements);
    BOOST_CHECK(elements.empty());
    // 15 of the 16 are a real list.
    std::vector<int> almost;
    ReadElements(0x7FFF, almost);
    BOOST_CHECK_EQUAL(almost.size(), 15u);
}

BOOST_AUTO_TEST_CASE(TestKernelPartsStatuses){
    std::vector<int> statuses;
    ReadStatuses(0, statuses);
    BOOST_CHECK(statuses.empty());
    ReadStatuses((1u << DEATH) | (1u << 5) | (1u << IMPRISONED), statuses);
    BOOST_REQUIRE_EQUAL(statuses.size(), 3u);
    BOOST_CHECK_EQUAL(statuses[0], int(DEATH));
    BOOST_CHECK_EQUAL(statuses[1], 5);
    BOOST_CHECK_EQUAL(statuses[2], int(IMPRISONED));
}

BOOST_AUTO_TEST_CASE(TestKernelPartsStatusEffectModes){
    StatusEffect inflict;
    ReadStatusEffect(0x20, 0x4, inflict);
    BOOST_CHECK_EQUAL(inflict.chance, 0x20);
    BOOST_CHECK_EQUAL(int(inflict.mode), int(INFLICT));
    BOOST_REQUIRE_EQUAL(inflict.status.size(), 1u);
    BOOST_CHECK_EQUAL(inflict.status[0], 2);
    StatusEffect cure;
    ReadStatusEffect(0x40 | 63, 0x1, cure);
    BOOST_CHECK_EQUAL(cure.chance, 63);
    BOOST_CHECK_EQUAL(int(cure.mode), int(CURE));
    StatusEffect toggle;
    ReadStatusEffect(0x80 | 10, 0x1, toggle);
    BOOST_CHECK_EQUAL(toggle.chance, 10);
    BOOST_CHECK_EQUAL(int(toggle.mode), int(TOGGLE));
    // The toggle bit wins over the cure bit.
    StatusEffect both;
    ReadStatusEffect(0xC0 | 1, 0x1, both);
    BOOST_CHECK_EQUAL(int(both.mode), int(TOGGLE));
}

BOOST_AUTO_TEST_CASE(TestKernelPartsStatusEffectWithoutStatuses){
    // The records that change no status have all of them marked and a chance of 255.
    StatusEffect none;
    ReadStatusEffect(0xFF, 0xFFFFFFFF, none);
    BOOST_CHECK(none.status.empty());
    // All the statuses with another chance is a real list of all of them.
    StatusEffect all;
    ReadStatusEffect(0x10, 0xFFFFFFFF, all);
    BOOST_CHECK(all.status.empty());
    StatusEffect chance;
    ReadStatusEffect(0xFF, 0x1, chance);
    BOOST_CHECK(chance.status.empty());
}

BOOST_AUTO_TEST_CASE(TestKernelPartsRestoreTypes){
    BOOST_CHECK_EQUAL(int(ReadRestoreType(0)), int(RESTORE_HP));
    BOOST_CHECK_EQUAL(int(ReadRestoreType(1)), int(RESTORE_MP));
    BOOST_CHECK_EQUAL(int(ReadRestoreType(2)), int(RESTORE_STATUS));
    BOOST_CHECK_EQUAL(int(ReadRestoreType(3)), int(RESTORE_NONE));
    BOOST_CHECK_EQUAL(int(ReadRestoreType(0xFF)), int(RESTORE_NONE));
}

BOOST_AUTO_TEST_CASE(TestKernelPartsUsers){
    std::vector<u8> users;
    ReadUsers(0, users);
    BOOST_CHECK(users.empty());
    ReadUsers((1 << 0) | (1 << 3) | (1 << 10), users);
    BOOST_REQUIRE_EQUAL(users.size(), 3u);
    BOOST_CHECK_EQUAL(users[0], 0);
    BOOST_CHECK_EQUAL(users[1], 3);
    BOOST_CHECK_EQUAL(users[2], 10);
    // The characters are 0 to 10: the other bits are not users.
    std::vector<u8> extra;
    ReadUsers(0xFFFF, extra);
    BOOST_CHECK_EQUAL(extra.size(), 11u);
}

BOOST_AUTO_TEST_CASE(TestKernelPartsStatBonuses){
    // A stat of 0xFF is not used, and a bonus of 0 gives nothing.
    const u8 stats[] = {0, 3, 0xFF, 5};
    const u8 amounts[] = {10, 0, 7, 2};
    std::vector<StatBonus> bonuses;
    ReadStatBonuses(stats, amounts, 4, bonuses);
    BOOST_REQUIRE_EQUAL(bonuses.size(), 2u);
    BOOST_CHECK_EQUAL(bonuses[0].stat, 0);
    BOOST_CHECK_EQUAL(bonuses[0].bonus, 10);
    BOOST_CHECK_EQUAL(bonuses[1].stat, 5);
    BOOST_CHECK_EQUAL(bonuses[1].bonus, 2);
    // Only the first stats are read.
    std::vector<StatBonus> first;
    ReadStatBonuses(stats, amounts, 1, first);
    BOOST_CHECK_EQUAL(first.size(), 1u);
}

BOOST_AUTO_TEST_CASE(TestKernelPartsMateriaSlots){
    // 1 and 5 are slots that are not linked, 2, 3, 6 and 7 are linked, and the others (0 is none, 4 is a link) are not
    // slots.
    const u8 raw[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    std::vector<u8> slots;
    ReadMateriaSlots(raw, slots);
    BOOST_REQUIRE_EQUAL(slots.size(), 6u);
    BOOST_CHECK_EQUAL(slots[0], SLOT_UNLINKED);
    BOOST_CHECK_EQUAL(slots[1], SLOT_LINKED);
    BOOST_CHECK_EQUAL(slots[2], SLOT_LINKED);
    BOOST_CHECK_EQUAL(slots[3], SLOT_UNLINKED);
    BOOST_CHECK_EQUAL(slots[4], SLOT_LINKED);
    BOOST_CHECK_EQUAL(slots[5], SLOT_LINKED);
    const u8 none[8] = {};
    std::vector<u8> empty;
    ReadMateriaSlots(none, empty);
    BOOST_CHECK(empty.empty());
}

BOOST_AUTO_TEST_CASE(TestKernelPartsRestrictions){
    struct Data{unsigned restrict_raw; bool sellable, useable_battle, useable_menu, throwable;};
    Data data = {0, false, false, false, false};
    ReadRestrictions(data);
    BOOST_CHECK(data.sellable && data.useable_battle && data.useable_menu && data.throwable);
    data.restrict_raw = 0x0F;
    ReadRestrictions(data);
    BOOST_CHECK(!data.sellable && !data.useable_battle && !data.useable_menu && !data.throwable);
    // Each bit takes away one thing: 1 selling, 2 the use in battle, 4 the use in the menu and 8 throwing.
    data.restrict_raw = 0x02;
    ReadRestrictions(data);
    BOOST_CHECK(data.sellable && !data.useable_battle && data.useable_menu && data.throwable);
}

BOOST_AUTO_TEST_CASE(TestKernelPartsWriteTarget){
    Target target;
    ReadTarget(0x81, target);
    std::ostringstream out;
    WriteTarget(out, target);
    BOOST_CHECK_EQUAL(
      out.str(),
      "    target = {selectable = 1, default_enemy = 0, default_multiple = 0, toggle_multiple = 0, fixed_row = 0, "
      "short_range = 0, all_rows = 0, random = 1},\n"
    );
}

BOOST_AUTO_TEST_CASE(TestKernelPartsWriteStatBonuses){
    std::ostringstream none;
    WriteStatBonuses(none, std::vector<StatBonus>());
    BOOST_CHECK_EQUAL(none.str(), "    stats = {},\n");
    const u8 stats[] = {0, 4};
    const u8 amounts[] = {3, 5};
    std::vector<StatBonus> bonuses;
    ReadStatBonuses(stats, amounts, 2, bonuses);
    std::ostringstream out;
    WriteStatBonuses(out, bonuses);
    BOOST_CHECK_EQUAL(out.str(), "    stats = {\n        str = 3,\n        dex = 5,\n    },\n");
}

BOOST_AUTO_TEST_CASE(TestKernelPartsBasicStatNames){
    const char* names[] = {"str", "vit", "mag", "spr", "dex", "lck"};
    for (int i = 0; i < 6; ++ i) BOOST_CHECK_EQUAL(GetBasicStatName(i), names[i]);
    BOOST_CHECK_EQUAL(GetBasicStatName(6), "stat");
    BOOST_CHECK_EQUAL(GetBasicStatName(-1), "stat");
}
