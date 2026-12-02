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
#include <set>
#include "installer/tables/FF7Data.h"


BOOST_AUTO_TEST_CASE(TestFF7DataFile){
    BOOST_CHECK(FF7Data::GetEnemyModelId(0) == "aa");
    BOOST_CHECK(FF7Data::GetEnemyModelId(19) == "at");
    BOOST_CHECK(FF7Data::GetEnemyModelId(25) == "az");
    BOOST_CHECK(FF7Data::GetEnemyModelId(26) == "ba");
    BOOST_CHECK(FF7Data::GetEnemyModelId(650) == "");
    BOOST_CHECK(FF7Data::GetEnemyModelId(30000) == "");
}


BOOST_AUTO_TEST_CASE(TestFF7DataEnemyIdsAndModelIdsAgree){
    // The id of the model is two letters made from the id of the enemy, and the long name of the enemy starts with
    // them. The info of the model gives back the same enemy.
    int found = 0;
    for (unsigned int id = 0; id < 700; ++ id){
        const std::string model = FF7Data::GetEnemyModelFromEnemyId(id);
        if (model.empty()) continue;
        ++ found;
        const std::string letters = FF7Data::GetEnemyModelId(id);
        BOOST_REQUIRE_EQUAL(letters.size(), 2u);
        BOOST_CHECK_MESSAGE(model.substr(0, 2) == letters, "enemy " << id << ": " << model << " vs " << letters);
        const FF7Data::BattleModelInfo info = FF7Data::GetBattleModelInfo(letters);
        BOOST_CHECK_MESSAGE(info.is_enemy, "enemy " << id << " is not an enemy model");
        BOOST_CHECK_MESSAGE(info.numeric_id == static_cast<int>(id), "enemy " << id << " has the id " << info.numeric_id);
        BOOST_CHECK_EQUAL(info.alphanumeric_id, letters);
        BOOST_CHECK(!info.name.empty());
    }
    // The game has 4 groups of enemies and many more than a hundred.
    BOOST_CHECK(found > 200);
}

BOOST_AUTO_TEST_CASE(TestFF7DataModelIdsAreUnique){
    std::set<std::string> names;
    for (unsigned int id = 0; id < 700; ++ id){
        const std::string model = FF7Data::GetEnemyModelFromEnemyId(id);
        if (model.empty()) continue;
        BOOST_CHECK_MESSAGE(names.insert(model).second, "the model " << model << " is repeated");
    }
}

BOOST_AUTO_TEST_CASE(TestFF7DataEnemyModelIdLimits){
    BOOST_CHECK_EQUAL(FF7Data::GetEnemyModelId(0), "aa");
    BOOST_CHECK_EQUAL(FF7Data::GetEnemyModelId(1), "ab");
    BOOST_CHECK_EQUAL(FF7Data::GetEnemyModelId(26), "ba");
    BOOST_CHECK_EQUAL(FF7Data::GetEnemyModelId(25 * 26 - 1), "yz");
    BOOST_CHECK_EQUAL(FF7Data::GetEnemyModelId(25 * 26), "");
    BOOST_CHECK_EQUAL(FF7Data::GetEnemyModelFromEnemyId(0), "aa_unused_pyramid");
    BOOST_CHECK_EQUAL(FF7Data::GetEnemyModelFromEnemyId(10), "ak_diamond_weapon");
    BOOST_CHECK_EQUAL(FF7Data::GetEnemyModelFromEnemyId(99999), "");
}

BOOST_AUTO_TEST_CASE(TestFF7DataBattleModelInfoFormats){
    const FF7Data::BattleModelInfo plain = FF7Data::GetBattleModelInfo("aa");
    BOOST_CHECK_EQUAL(plain.numeric_id, 0);
    BOOST_CHECK_EQUAL(plain.name, "Unused Pyramid");
    BOOST_CHECK_EQUAL(plain.name_normal, "unused_pyramid");
    BOOST_CHECK(plain.is_enemy);
    BOOST_CHECK(!plain.is_player);
    // Case does not matter, and the btl_ prefix is accepted.
    BOOST_CHECK_EQUAL(FF7Data::GetBattleModelInfo("AA").numeric_id, 0);
    BOOST_CHECK_EQUAL(FF7Data::GetBattleModelInfo("btl_aa").numeric_id, 0);
    BOOST_CHECK_EQUAL(FF7Data::GetBattleModelInfo("BTL_AA").numeric_id, 0);
    // More than 4 letters (after the prefix) only count the first two.
    BOOST_CHECK_EQUAL(FF7Data::GetBattleModelInfo("aaaaaa").alphanumeric_id, "aa");
}

BOOST_AUTO_TEST_CASE(TestFF7DataBattleModelInfoOfUnknownModelsIsEmpty){
    const FF7Data::BattleModelInfo none = FF7Data::GetBattleModelInfo("");
    BOOST_CHECK_EQUAL(none.numeric_id, -1);
    BOOST_CHECK(none.alphanumeric_id.empty());
    BOOST_CHECK(!none.is_enemy && !none.is_player && !none.is_scene);
    BOOST_CHECK_EQUAL(FF7Data::GetBattleModelInfo("x").numeric_id, -1);
    // A model that does not exist keeps its letters but has no id.
    const FF7Data::BattleModelInfo unknown = FF7Data::GetBattleModelInfo("zz");
    BOOST_CHECK_EQUAL(unknown.numeric_id, -1);
    BOOST_CHECK_EQUAL(unknown.alphanumeric_id, "zz");
}

BOOST_AUTO_TEST_CASE(TestFF7DataCharacterIds){
    BOOST_CHECK_EQUAL(int(FF7Data::CHAR_ID::CLOUD), 0);
    BOOST_CHECK_EQUAL(int(FF7Data::CHAR_ID::VINCENT), 7);
    BOOST_CHECK_EQUAL(int(FF7Data::CHAR_ID::CHOCOBO), 11);
}

BOOST_AUTO_TEST_CASE(TestFF7DataSpellModelInfo){
    const FF7Data::SpellModelInfo info = FF7Data::GetSpellModelInfo("AB");
    BOOST_CHECK_EQUAL(info.alphanumeric_id, "ab");
    BOOST_CHECK_EQUAL(info.name_normal, "ab");
}
